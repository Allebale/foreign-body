# Pictures of meshes (moderngl): soups of (positions, colours), each with a frame
import moderngl, numpy as np, math
from PIL import Image
ctx = moderngl.create_context(standalone=True, backend='egl')
prog = ctx.program(vertex_shader='#version 330\nin vec3 p; in vec3 c; in vec2 t; uniform mat4 M; out vec3 co; out vec2 uv; out float d; void main(){gl_Position=M*vec4(p,1);co=c;uv=t;d=gl_Position.w;}',
    fragment_shader='#version 330\nin vec3 co; in vec2 uv; in float d; uniform sampler2D s; uniform vec3 fc; uniform float fog; uniform float cut; out vec4 o; void main(){vec4 a=texture(s,uv); if(a.a<cut) discard; o=vec4(mix(a.rgb*co,fc,1-exp(-d/fog)),1);}')
white = ctx.texture((1, 1), 4, b'\xff' * 4); _t = {}
def tex(k, im=None):
    if k is None: return white
    if k not in _t: t = ctx.texture(im.size, 4, im.convert('RGBA').tobytes()); t.build_mipmaps(); t.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR); t.anisotropy = 8; _t[k] = t
    return _t[k]
class Batch:
    def __init__(s, P, C, U=None, t=None, two=False):
        P = np.asarray(P, 'f4').reshape(-1, 3); C = np.broadcast_to(np.asarray(C, 'f4').reshape(-1, 3), P.shape); U = np.zeros((len(P), 2), 'f4') if U is None else np.asarray(U, 'f4').reshape(-1, 2); a = np.concatenate([P, C, U], 1).astype('f4')
        s.v = ctx.vertex_array(prog, [(ctx.buffer(a.tobytes()), '3f 3f 2f', 'p', 'c', 't')]); s.t = t or white; s.two = two
def look(e, a, up=(0, 1, 0)):
    e = np.array(e, float); f = np.array(a, float) - e; f /= np.linalg.norm(f); r = np.cross(f, up); r /= np.linalg.norm(r); u = np.cross(r, f); m = np.eye(4); m[0, :3] = r; m[1, :3] = u; m[2, :3] = -f; m[:3, 3] = -m[:3, :3] @ e; return m
def persp(fov, asp, n, f): t = 1 / math.tan(math.radians(fov) / 2); m = np.zeros((4, 4)); m[0, 0] = t / asp; m[1, 1] = t; m[2, 2] = (f + n) / (n - f); m[2, 3] = 2 * f * n / (n - f); m[3, 2] = -1; return m
def shot(bs, eye, at, size=(960, 600), fov=60, bg=(.05, .01, .01), fog=1e9, near=15, far=90000):
    f = ctx.simple_framebuffer(size); ms = ctx.framebuffer([ctx.renderbuffer(size, 4, samples=4)], ctx.depth_renderbuffer(size, samples=4)); ms.use(); ctx.enable(moderngl.DEPTH_TEST); ms.clear(*bg, 1)
    prog['M'].write((persp(fov, size[0] / size[1], near, far) @ look(eye, at)).T.astype('f4').tobytes()); prog['fc'] = tuple(bg); prog['fog'] = fog
    for b in bs:
        (ctx.disable if b.two else ctx.enable)(moderngl.CULL_FACE); prog['cut'] = .4 if b.two else 0.; b.t.use(0); b.v.render()
    ctx.copy_framebuffer(f, ms); im = Image.frombytes('RGB', size, f.read(components=3)).transpose(Image.FLIP_TOP_BOTTOM); ms.release(); f.release(); return im
def frame(at=(0, 0, 0), yaw=0, pitch=0, roll=0, s=1.):  # as toyFrame: pitch about x, roll about z, then yaw
    cy, sy, cp, sp, cr, sr = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch), math.cos(roll), math.sin(roll)
    X = np.array([[1, 0, 0], [0, cp, -sp], [0, sp, cp]]); Z = np.array([[cr, -sr, 0], [sr, cr, 0], [0, 0, 1]]); Y = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]); m = np.eye(4); m[:3, :3] = Y @ Z @ X * s; m[:3, 3] = at; return m
def put(m, F): return m.P[m.I].reshape(-1, 3) @ F[:3, :3].T + F[:3, 3], m.C[m.I].reshape(-1, 3)

# Pictures of what tests/play.cpp drew, in the level: python3 recs.py out.png name ...
import sys, struct, numpy as np
from PIL import Image
import walk, pickle
from view import *
import moderngl
D = pickle.load(open('/tmp/body/built.pkl', 'rb')); base = walk.batches(D); T = {k: Image.frombytes('RGBA', (64, 64), open('/tmp/body/tex%d.rgba' % k, 'rb').read()) for k in range(1, 9) if __import__("os").path.exists("/tmp/body/tex%d.rgba" % k)}
add = ctx.program(vertex_shader='#version 330\nin vec3 p; in vec4 c; in vec2 t; uniform mat4 M; out vec4 co; out vec2 uv; void main(){gl_Position=M*vec4(p,1);co=c;uv=t;}', fragment_shader='#version 330\nin vec4 co; in vec2 uv; uniform sampler2D s; out vec4 o; void main(){o=texture(s,uv)*co;}')
def draw(name, size=(960, 600)):
    d = open('/tmp/body/rec/%s.rec' % name, 'rb').read(); e = np.frombuffer(d, 'f4', 3).copy(); a = np.frombuffer(d, 'f4', 3, 12).copy(); o = 24; P, C, G, S = [], [], [], []; z = np.array([0, 4500., 13000.])
    while o < len(d):
        t, n = struct.unpack_from('<2i', d, o); o += 8
        if t == 0:
            F = np.frombuffer(d, 'f4', 12, o).reshape(3, 4); o += 48; q = np.frombuffer(d, np.dtype([('p', '3f4'), ('c', '4u1')]), n, o); o += 16 * n; P.append(q['p'] @ F[:, :3].T + F[:, 3] + z); C.append(q['c'][:, :3] / 255)
        else: q = np.frombuffer(d, np.dtype([('p', '3f4'), ('u', '2f4'), ('c', '4u1')]), n, o); o += 24 * n; (S if t == 3 else G).append((t, q))
    bs = base + ([Batch(np.concatenate(P), np.concatenate(C), None, None, True)] if P else [])
    bs = bs + [Batch(q['p'] + z, q['c'][:, :3] / 255., q['u'], tex('fluid', T[3]), False) for t, q in S]
    f = ctx.simple_framebuffer(size); ms = ctx.framebuffer([ctx.renderbuffer(size, 4, samples=4)], ctx.depth_renderbuffer(size, samples=4)); ms.use(); ctx.enable(moderngl.DEPTH_TEST); ms.clear(.10, .03, .035, 1); M = (persp(72, size[0] / size[1], 15, 90000) @ look(e + z, a + z)).T.astype('f4').tobytes()
    prog['M'].write(M); prog['fc'] = (.10, .03, .035); prog['fog'] = 16000
    for b in bs: (ctx.disable if b.two else ctx.enable)(moderngl.CULL_FACE); prog['cut'] = .4 if b.two and b.t is not white else 0.; b.t.use(0); b.v.render()
    ctx.disable(moderngl.CULL_FACE); ctx.enable(moderngl.BLEND); ctx.blend_func = moderngl.SRC_ALPHA, moderngl.ONE; ms.depth_mask = False; add['M'].write(M)
    for t, q in G: v = np.zeros(len(q), dtype=[('p', '3f4'), ('c', '4f4'), ('u', '2f4')]); v['p'] = q['p'] + z; v['c'] = q['c'] / 255.; v['u'] = q['u']; tex('rec%d' % t, T[t]).use(0); ctx.vertex_array(add, [(ctx.buffer(v.tobytes()), '3f 4f 2f', 'p', 'c', 't')]).render()
    ctx.disable(moderngl.BLEND); ms.depth_mask = True; ctx.copy_framebuffer(f, ms); return Image.frombytes('RGB', size, f.read(components=3)).transpose(Image.FLIP_TOP_BOTTOM)
if __name__ == '__main__':
    n = sys.argv[2:]; W = Image.new('RGB', (1920, 600 * -(-len(n) // 2)))
    for i, k in enumerate(n): W.paste(draw(k), (i % 2 * 960, i // 2 * 600))
    W.save(sys.argv[1])

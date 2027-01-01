// The mod in a made-up game on the level's own ground: g++ -std=c++11 -O2 -Isdk/include tests/play.cpp -o /tmp/body/play && /tmp/body/play ground.bin outdir
#define private public
#include "../src/body.cpp"
#undef private
#include <assert.h>
#include <map>
static std::vector<float> G; // 9 a triangle
static std::map<long long, std::vector<int> > grid;
static const float kCell = 600;
static long long key(int x, int z) { return ((long long)x << 32) ^ (unsigned)z; }
static void loadGround(const char* p)
{
	FILE* f = fopen(p, "rb"); assert(f); fseek(f, 0, SEEK_END); G.resize(ftell(f) / 4); rewind(f); size_t n = fread(G.data(), 4, G.size(), f); assert(n == G.size()); fclose(f);
	for (size_t i = 0; i < G.size() / 9; i++) {
		const float* t = &G[i * 9]; float a = fminf(t[0], fminf(t[3], t[6])), b = fmaxf(t[0], fmaxf(t[3], t[6])), c = fminf(t[2], fminf(t[5], t[8])), d = fmaxf(t[2], fmaxf(t[5], t[8]));
		for (int x = (int)floorf(a / kCell); x <= (int)floorf(b / kCell); x++) for (int z = (int)floorf(c / kCell); z <= (int)floorf(d / kCell); z++) grid[key(x, z)].push_back((int)i);
	}
}
static bool hitTri(const float* t, V a, V d, float* u) // both ways
{
	const V p = v(t[0], t[1], t[2]), e1 = v(t[3], t[4], t[5]) - p, e2 = v(t[6], t[7], t[8]) - p, h = cross(d, e2); const float k = dot(e1, h); if (fabsf(k) < 1e-6f) return false;
	const V s = a - p; const float m = dot(s, h) / k; if (m < 0 || m > 1) return false; const V q = cross(s, e1); const float n = dot(d, q) / k; if (n < 0 || m + n > 1) return false; *u = dot(e2, q) / k; return *u >= 0 && *u <= 1;
}
static ForeignBody* mod; static SmsPlayer mario_; static double clk = 100; static int hurts, burns, clips; static std::map<std::string, SmsVec3> objs; static V shineAt;
struct Box { V h, c; bool on; }; static std::vector<Box> boxes; static bool solidBodies = false;
static bool slab(const Box& q, V a, V d, float* u) { float t0 = 0, t1 = 1; const float A[3] = {a.x - q.c.x, a.y - q.c.y, a.z - q.c.z}, D[3] = {d.x, d.y, d.z}, H[3] = {q.h.x, q.h.y, q.h.z}; for (int i = 0; i < 3; i++) { if (fabsf(D[i]) < 1e-6f) { if (fabsf(A[i]) > H[i]) return false; continue; } float p = (-H[i] - A[i]) / D[i], r = (H[i] - A[i]) / D[i]; if (p > r) std::swap(p, r); t0 = fmaxf(t0, p), t1 = fminf(t1, r); if (t0 > t1) return false; } if (t0 <= 0) return false; *u = t0; return true; }
static bool cast(V a, V b, V* out, bool doors = true)
{
	const V d = b - a; float best = 2, u; const int n = (int)(sqrtf(d.x * d.x + d.z * d.z) / (kCell * 0.45f)) + 1; long long last = (long long)1 << 62;
	for (int i = 0; i <= n; i++) { const V q = a + d * ((float)i / n); const long long k = key((int)floorf(q.x / kCell), (int)floorf(q.z / kCell)); if (k == last) continue; last = k; std::map<long long, std::vector<int> >::iterator it = grid.find(k); if (it != grid.end()) for (size_t j = 0; j < it->second.size(); j++) if (hitTri(&G[it->second[j] * 9], a, d, &u) && u < best) best = u; }
	if (solidBodies) for (size_t i = 0; i < boxes.size(); i++) if (boxes[i].on && slab(boxes[i], a, d, &u) && u < best) best = u;
	(void)doors; if (best > 1) return false; *out = a + d * best; return true;
}
static int g_ray(const SmsVec3* a, const SmsVec3* b, SmsVec3* h) { V q; if (!cast(v(*a), v(*b), &q)) return 0; *h = s3(q); return 1; }
static int g_ground(const SmsVec3* p, SmsGround* g) { V q; const V a = v(*p); g->floor = cast(a, a - v(0, 9000, 0), &q) ? q.y : -32768; g->floor_type = 0; return 1; }
static int g_walls(const SmsVec3* a, float r, SmsVec3* o, SmsVec3*) { V q = v(*a), h; int n = 0; for (int i = 0; i < 12; i++) { const V d = v(sinf(i * 0.5236f), 0, cosf(i * 0.5236f)); if (cast(q, q + d * r, &h)) { q = q - d * (r - len(h - q)); n++; } } *o = s3(q); return n; }
static SmsObject g_find(const char* n) { std::map<std::string, SmsVec3>::iterator i = objs.find(n); return i == objs.end() ? 0 : (SmsObject)&i->second; }
static int g_setpos(SmsObject, const SmsVec3* p) { shineAt = v(*p); return 1; }
static int p_get(SmsPlayer* o) { *o = mario_; return 1; }
static int p_pos(const SmsVec3* a) { mario_.position = *a; return 1; }
static int p_vel(const SmsVec3* a) { mario_.velocity = *a; return 1; }
static int p_f(float) { return 1; }
static int p_yaw(float y) { mario_.yaw = y; return 1; }
static int p_health(int h) { mario_.health = h; return 1; }
static int p_water(int h) { mario_.water = h; return 1; }
static bool god; static int p_hurt(int n) { hurts += n; if (!god) mario_.health -= n; return 1; }
static std::vector<std::vector<SmsCorner> > meshes; static FILE* rec;
static SmsMesh m_create(SmsMod*, const SmsCorner* c, int n) { meshes.push_back(std::vector<SmsCorner>(c, c + n)); return (SmsMesh)(uintptr_t)meshes.size(); }
static int alive; static void m_destroy(SmsMod*, SmsMesh m) { assert(m && m <= meshes.size() && !meshes[m - 1].empty()); std::vector<SmsCorner>().swap(meshes[m - 1]); }
static long drawn; static int draws; static int m_draw(SmsMesh m, int, int, const float f[3][4]) { for (int i = 0; i < 12; i++) assert(f[i / 4][i % 4] == f[i / 4][i % 4]); draws++; const std::vector<SmsCorner>& c = meshes[(uintptr_t)m - 1]; drawn += (long)c.size() / 3; if (rec) { int h[2] = {0, (int)c.size()}; fwrite(h, 4, 2, rec); fwrite(f, 4, 12, rec); fwrite(c.data(), 16, c.size(), rec); } return 1; }
static int texs; static SmsTexture m_tex(SmsMod*, const uint8_t* px, int w, int h) { char n[64]; texs++; snprintf(n, sizeof n, "/tmp/body/tex%d.rgba", texs); FILE* f = fopen(n, "wb"); fwrite(px, 4, w * h, f); fclose(f); return (SmsTexture)(uintptr_t)texs; }
static void m_texgone(SmsMod*, SmsTexture) {}
static int m_drawt(const SmsTexCorner* c, int n, SmsTexture t, int) { if (rec) { int h[2] = {(int)(uintptr_t)t, n}; fwrite(h, 4, 2, rec); fwrite(c, 24, n, rec); } return 1; }
static SmsBody b_create(SmsMod*, const SmsVec3* c, int n, uint32_t) { Box b = {v(0, 0, 0), v(0, 0, 0), false}; for (int i = 0; i < n * 3; i++) b.h.x = fmaxf(b.h.x, c[i].x), b.h.y = fmaxf(b.h.y, c[i].y), b.h.z = fmaxf(b.h.z, c[i].z); boxes.push_back(b); return (SmsBody)(uintptr_t)boxes.size(); }
static int b_place(SmsBody b, const float m[3][4]) { Box& q = boxes[(uintptr_t)b - 1]; q.c = v(m[0][3], m[1][3], m[2][3]), q.on = true; return 1; }
static int b_hide(SmsBody b) { boxes[(uintptr_t)b - 1].on = false; return 1; }
static SmsBody standsOn; static int b_standing(SmsBody b, int) { return solidBodies && standsOn == b; }
static void c_log(SmsMod*, int, const char* f, ...) { va_list a; va_start(a, f); printf("   log: "); vprintf(f, a); puts(""); va_end(a); }
static double c_time() { return clk; }
struct Sub { uint32_t type; SmsEventFn fn; void* user; }; static std::vector<Sub> subs; static std::map<std::string, uint32_t> evs;
static int c_sub(SmsMod*, uint32_t t, SmsEventFn f, void* u, int) { Sub s = {t, f, u}; subs.push_back(s); return (int)subs.size(); }
static uint32_t c_event(const char* n) { if (!evs.count(n)) { const uint32_t k = 5000 + (uint32_t)evs.size(); evs[n] = k; } return evs[n]; }
static uint32_t onlyMask; static int bursts, gibsN;
static int fire(uint32_t t, void* d, uint32_t n) { SmsEvent e; memset(&e, 0, sizeof e); e.type = t, e.data = d, e.size = n; for (size_t i = 0; i < subs.size(); i++) if (subs[i].type == t) subs[i].fn(0, &e, subs[i].user); return 1; }
static int c_emit(SmsMod*, uint32_t t, void* d, uint32_t n) { if (t == evs["fludd-weapons.only"]) onlyMask = ((uint32_t*)d)[1]; if (t == evs["brutal-mario.burst"]) bursts++, gibsN += ((ForeignBody::Burst*)d)->gibs; return fire(t, d, n); }
static const char* c_dir(SmsMod*) { return "mod"; }
static int cf_int(SmsMod*, const char*, int d) { return d; }
static void cf_add(SmsMod*, const SmsOption* o) { assert(strlen(o->label) <= 80); }
static void a_at(uint32_t, const SmsVec3*) { clips++; } static void a_sys(uint32_t) { clips++; }
static std::map<int, int> clipSizes; static int a_clip(const int16_t* p, int n, int rate, float v) { assert(p && n > 0 && rate > 8000 && rate < 60000 && v >= 0 && v < 3); clipSizes[n]++; return 1; }
static std::string musicWas; static int a_music(const int16_t* p, int n, int, int loop, float v) { static int lastN = -1; if (n != lastN) printf("   %.0f music: %s at %.2f\n", clk, !p ? "stopped" : (std::to_string(n / 48000) + " s, loop " + std::to_string(loop / 48000)).c_str(), v), lastN = n; return 1; }
static void d_canvas(float* w, float* h) { *w = 640, *h = 448; } static float d_text(float, float, float, SmsColor, int, const char* s) { static std::string last; if (last != s && s[0] > '9') printf("   says: %s\n", s), last = s; return 0; } static void d_rect(float, float, float, float, SmsColor) {} static void d_grad(float, float, float, float, SmsColor, SmsColor) {}
static void step(float secs, bool aim, float dps) // `aim`: he shoots what is nearest and seen, dps small enemies' worth a second
{
	for (int i = 0; i < (int)(secs * 60); i++) {
		clk += 1 / 60.0; mario_.velocity.y = 0; if (mario_.health < 1) mario_.health = 1;
		fire(SMS_EV_TICK, 0, 0);
		if (aim && (int)(clk * 60) % 180 == 0) { // he goes where they are
			float d = 1e9f; V at = v(0, 0, 0); for (size_t k = 0; k < mod->enemies.size(); k++) if (mod->enemies[k].fight == mod->fight && (mod->fight >= 0 || len(mod->enemies[k].at - mod->mario) < 2600) && len(mod->enemies[k].at - mod->mario) < d) d = len(mod->enemies[k].at - mod->mario), at = mod->enemies[k].at;
			float y; for (int k = 0; k < 12 && d < 1e8f; k++) { const float a = clk + k * 0.52f; const V q = v(at.x + 450 * sinf(a), at.y + 60, at.z + 450 * cosf(a)); const float g = mod->floorAt(q); V h; if (fabsf(g - at.y) < 200 && !cast(q, at + v(0, 60, 0), &h) && !(mod->inPool(q, &y) && g < y)) { mario_.position.x = q.x, mario_.position.y = g, mario_.position.z = q.z; break; } }
		}
		if (aim && i % 6 == 0) { const V e = v(mario_.position) + v(0, 130, 0); V best = v(0, 0, 0), h; float d = 1e9f;
			for (size_t k = 0; k < mod->enemies.size(); k++) { const Enemy& q = mod->enemies[k]; const V a = q.at + v(0, q.kind == PLATELET || q.kind == STAR ? 0 : 80, 0); if (q.rise <= 0 && len(a - e) < d && (!cast(e, a, &h) || len(h - a) < 150)) d = len(a - e), best = a; }
			if (mod->mother.state == 2 && d > 1500) best = mod->motherAt() + v(0, 1300, 0), d = len(best - e);
			if (d < 9000) { WeaponHits::Shot s; memset(&s, 0, sizeof s); s.size = sizeof s, s.from = s3(e), s.to = s3(e + norm(best - e) * (d + 200)), s.radius = 14, s.weapon = 4, s.share = dps / 10, s.dist = 1e9f; fire(evs["fludd-weapons.shot"], &s, sizeof s); if (s.hit) s.sure = 1, fire(evs["fludd-weapons.shot"], &s, sizeof s); } }
	}
}
static void who(int f) { for (size_t i = 0; i < mod->enemies.size(); i++) { const Enemy& e = mod->enemies[i]; if (e.fight == f) printf("   still: %s at %.0f %.0f %.0f hp %.2f (Mario %.0f %.0f %.0f) ground %.0f\n", kKinds[e.kind].name, e.at.x, e.at.y, e.at.z, e.hp, mario_.position.x, mario_.position.y, mario_.position.z, mod->floorAt(e.at)); } }
static void to(float x, float z, float up = 400) { V q; mario_.position.x = x, mario_.position.z = z; const V a = v(x, up, z); mario_.position.y = cast(a, a - v(0, 9000, 0), &q) ? q.y : up; mario_.floor = mario_.position; }
static const char* outDir;
static void shoot(const char* name, V e, V at, bool look = true)
{
	SmsEvDrawScene s; memset(&s, 0, sizeof s); const V f = norm(at - e), r = norm(cross(f, v(0, 1, 0))), u = cross(r, f); const V m[3] = {r, u, f * -1.0f}; for (int i = 0; i < 3; i++) s.view_mtx[i][0] = m[i].x, s.view_mtx[i][1] = m[i].y, s.view_mtx[i][2] = m[i].z; s.eye = s3(e); (void)look;
	char p[200]; snprintf(p, sizeof p, "%s/%s.rec", outDir, name); for (int i = 0; i < 4; i++) clk += 0.1, mod->now = clk, fire(SMS_EV_DRAW_SCENE, &s, sizeof s); rec = fopen(p, "wb"); fwrite(&e, 4, 3, rec); fwrite(&at, 4, 3, rec); drawn = 0, draws = 0; fire(SMS_EV_DRAW_SCENE, &s, sizeof s); fclose(rec), rec = 0; fire(SMS_EV_DRAW, 0, 0); printf("   picture %s: %d draws, %ld triangles\n", name, draws, drawn);
}
// where Mario can get to on foot (steps of 70, drops of 300) and with a plain jump (450 across, 190 up), all doors open
static bool wallFree(V q) { V h; for (int i = 0; i < 8; i++) { const V d = v(sinf(i * 0.785f), 0, cosf(i * 0.785f)) * 42.0f; if (cast(q + v(0, 95, 0), q + v(0, 95, 0) + d, &h) || cast(q + v(0, 150, 0), q + v(0, 150, 0) + d, &h)) return false; } return !cast(q + v(0, 80, 0), q + v(0, 185, 0), &h); }
static bool wet(V h) { for (int i = 0; i < POOLS; i++) { const PoolAt& l = kPools[i]; if (i == P_REFLUX || h.y < l.bottom) continue; if ((l.round ? (h.x - l.a) * (h.x - l.a) + (h.z - l.b) * (h.z - l.b) < l.c * l.c : h.x > l.a && h.z > l.b && h.x < l.c && h.z < l.d) && h.y < l.y + (i == P_STOMACH ? 100 : 0) + 35) return true; } return false; } // (the tide half way up)
static bool stand(float x, float z, float y, float up, float down, V* o) { V h; const V a = v(x, y + up, z); if (!cast(a, a - v(0, up + down, 0), &h)) return false; if (wet(h)) return false; *o = h; return wallFree(h); }
static int reach()
{
	const float S = 60; std::vector<V> todo; std::map<long long, std::vector<float> > seen; V o; assert(stand(0, -15980, -3700, 0, 900, &o)); todo.push_back(o); size_t jumps = 0;
	for (size_t i = 0; i < todo.size() && todo.size() < 400000; i++) { const V a = todo[i];
		for (int k = 0; k < 8; k++) for (int far_ = 0; far_ < 2; far_++) { const float A = k * 0.785398f; bool got = false;
			for (int n = far_ ? 3 : 1; n <= (far_ ? 10 : 1) && !got; n++) { const float x = roundf((a.x + (k == 1 || k == 2 || k == 3 ? 1 : k >= 5 ? -1 : 0) * n * S) / S) * S, z = roundf((a.z + (k == 0 || k == 1 || k == 7 ? 1 : k >= 3 && k <= 5 ? -1 : 0) * n * S) / S) * S; (void)A; if (n > 7 && (k & 1)) break;
				if (!stand(x, z, a.y, far_ ? 190 : 70, 300, &o)) continue; V h; if (far_ && (cast(a + v(0, 230, 0), v(x, a.y + 230, z), &h) || cast(a + v(0, 100, 0), a + v(0, 230, 0), &h))) break;
				got = true; std::vector<float>& s = seen[key((int)(x / S), (int)(z / S))]; bool old = false; for (size_t q = 0; q < s.size(); q++) old |= fabsf(s[q] - o.y) < 60; if (old) continue; s.push_back(o.y), todo.push_back(o), jumps += far_; } } }
	printf("%d places to stand reached\n", (int)todo.size()); int bad = 0;
	struct { const char* n; float x, y, z, r; } want[80]; int n = 0; static char names[80][24];
	for (size_t i = 0; i < sizeof kItems / sizeof kItems[0]; i++) { snprintf(names[n], 24, "item %d kind %d", (int)i, kItems[i].kind); want[n].n = names[n], want[n].x = kItems[i].x, want[n].y = kItems[i].y, want[n].z = kItems[i].z, want[n].r = kItems[i].kind < I_AMMO ? 260 : 110; n++; }
	for (size_t i = 0; i < sizeof kChecks / sizeof kChecks[0]; i++) { snprintf(names[n], 24, "check %d", (int)i); want[n].n = names[n], want[n].x = kChecks[i].x, want[n].y = kChecks[i].y, want[n].z = kChecks[i].z, want[n].r = 110; n++; }
	for (int i = 0; i < n; i++) { float d = 1e9f; V b = v(0, 0, 0); for (size_t k = 0; k < todo.size(); k++) { const V q = todo[k]; const float l = sqrtf((q.x - want[i].x) * (q.x - want[i].x) + (q.z - want[i].z) * (q.z - want[i].z)) + (fabsf(q.y + 60 - want[i].y) > 260 ? 5000 : 0); if (l < d) d = l, b = q; } if (d > want[i].r) printf("NOT reached: %s at %.0f %.0f %.0f, closest %.0f (%.0f %.0f %.0f)\n", want[i].n, want[i].x, want[i].y, want[i].z, d, b.x, b.y, b.z), bad++; }
	// can he get back from everywhere? (what only a drop led to)
	for (int i = 0; i < DOORS; i++) { float d = 1e9f; for (size_t k = 0; k < todo.size(); k++) if (fabsf(todo[k].y - kDoors[i].y) < 200) d = fminf(d, sqrtf(powf(todo[k].x - kDoors[i].x, 2) + powf(todo[k].z - kDoors[i].z, 2))); printf("door %d: %.0f away\n", i, d); }
	FILE* f = fopen("/tmp/body/reach.bin", "wb"); fwrite(todo.data(), 12, todo.size(), f); fclose(f); return bad;
}

// one of a kind close by: from in front of it, a little to its side
static void closeUp(int kind, const char* name, float d)
{
	for (size_t i = 0; i < mod->enemies.size(); i++) { const Enemy& e = mod->enemies[i]; if (e.kind != kind || e.rise > 0) continue;
		const float h = ForeignBody::flier(kind) ? 0 : kKinds[kind].height * 0.55f; const V at = e.at + v(0, h, 0); V h2; for (int k = 0; k < 12; k++) { const float a = e.yaw + (k & 1 ? 1 : -1) * (0.4f + (k / 2) * 0.35f); const V eye = at + v(sinf(a) * d, d * 0.18f, cosf(a) * d); if (!cast(at, eye, &h2) && !cast(eye, eye + (eye - at) * 0.1f, &h2)) { shoot(name, eye, at); return; } } }
	printf("   none for %s\n", name);
}
static V L(float x, float y, float z) { return v(x, y - 4500, z - 13000); } // the level's own numbers (tools/carve.py)
static void go(float x, float y, float z) { const V a = L(x, y, z); to(a.x, a.z, a.y); mario_.on_ground = 1; }
static void again() { fire(SMS_EV_PLAYER_DEATH, 0, 0); fire(SMS_EV_STAGE_LOADED, 0, 0); go(0, 700, -2980); step(0.1f, false, 0); fire(SMS_EV_STAGE_START, 0, 0); step(0.2f, false, 0); }
static float fightOut(int f, float dps, float most) { float t = 0; while (mod->fight == f && t < most) step(1, true, dps), t += 1; if (mod->fight >= 0) who(mod->fight); assert(mod->fight < 0); return t; }
// the game's coins: each counted, then its 100-coin Shine brought out (a crash in a level without one), then the mods told
static int coins_; static int g_coins() { return coins_; } static void g_flag(uint32_t id, int32_t n) { if (id == 0x40002) coins_ = n; }
static bool takeCoin(int worth) { coins_ += worth; const bool crash = coins_ >= 100 && coins_ - worth < 100; SmsEvItem e; memset(&e, 0, sizeof e); fire(SMS_EV_ITEM_COLLECTED, &e, sizeof e); return crash; }
static void coinTest() { for (int worth = 1; worth <= 10; worth++) { coins_ = 0; takeCoin(0); int after = 0; for (int i = 0; i < 260; i++) { assert(!takeCoin(worth)); if (coins_ >= 100) after++; } assert(after > 100); } coins_ = 0; takeCoin(0); coins_ = 70; takeCoin(1); assert(coins_ == 71); coins_ = 0; puts("the 100th coin: ok"); }
int main(int argc, char** argv)
{
	setbuf(stdout, 0); assert(argc > 2); loadGround(argv[1]); outDir = argv[2];
	if (argc > 3) return reach();
	static uint64_t mem[12][512]; struct { SmsApi a; const void* more[4]; } api; memset(&api, 0, sizeof api); api.a.size = sizeof api;
	SmsCoreApi* c = (SmsCoreApi*)mem[0]; SmsGameApi* g = (SmsGameApi*)mem[1]; SmsPlayerApi* p = (SmsPlayerApi*)mem[2]; SmsModelApi* m = (SmsModelApi*)mem[3]; SmsConfigApi* cf = (SmsConfigApi*)mem[4]; SmsWaterApi* w = (SmsWaterApi*)mem[5]; SmsAudioApi* au = (SmsAudioApi*)mem[6]; SmsDrawApi* d = (SmsDrawApi*)mem[7]; SmsBodiesApi* b = (SmsBodiesApi*)mem[8];
	c->size = sizeof *c, g->size = sizeof *g, p->size = sizeof *p, m->size = sizeof *m, cf->size = sizeof *cf, w->size = sizeof *w, au->size = sizeof *au, d->size = sizeof *d, b->size = sizeof *b, b->magic = SMS_BODIES_MAGIC;
	c->log = c_log, c->time = c_time, c->subscribe = c_sub, c->event_id = c_event, c->emit = c_emit, c->mod_dir = c_dir; g->ground = g_ground, g->ray = g_ray, g->out_of_walls = g_walls, g->find_object = g_find, g->object_set_position = g_setpos; g->coins = g_coins, g->flag_set = g_flag;
	p->get = p_get, p->set_position = p_pos, p->set_velocity = p_vel, p->set_yaw = p_yaw, p->set_forward_speed = p_f, p->set_health = p_health, p->set_water = p_water, p->hurt = p_hurt; m->destroy = m_destroy, m->create = m_create, m->draw = m_draw, m->texture_create = m_tex, m->draw_textured = m_drawt, m->texture_destroy = m_texgone; b->create = b_create, b->place = b_place, b->hide = b_hide, b->standing = b_standing;
	cf->get_int = cf_int, cf->add_option = (decltype(cf->add_option))cf_add; au->play_sound_at = a_at, au->play_system_sound = a_sys, au->play_clip = a_clip, au->play_music = a_music; d->canvas = d_canvas, d->text = d_text, d->rect = d_rect, d->rect_gradient = d_grad;
	api.a.core = c, api.a.game = g, api.a.player = p, api.a.models = m, api.a.config = cf, api.a.water = w, api.a.audio = au, api.a.draw = d; api.more[1] = b;
	mod = new ForeignBody(0, &api.a); assert(mod->load() == 0);
	mario_.size = sizeof mario_, mario_.valid = 1, mario_.health = mario_.max_health = 8, mario_.water = mario_.max_water = 10000, mario_.on_ground = 1;
	// another level: nothing of it
	fire(SMS_EV_STAGE_LOADED, 0, 0); step(2, false, 0); assert(!mod->here);
	objs["Foreign Body"] = SmsVec3(); objs["Body Shine"] = SmsVec3();
	go(0, 700, -2980); fire(SMS_EV_STAGE_LOADED, 0, 0); step(0.1f, false, 0); fire(SMS_EV_STAGE_START, 0, 0); step(1, false, 0); assert(mod->here && mod->haveMeshes && mod->enemies.size() > 60);
	coinTest();
	for (int i = 0; i < PARTS; i++) assert(mod->mesh[i][0][0] && mod->mesh[i][0][2]);
	god = true; step(6, false, 0); shoot("start", L(0, 520, -3150), L(0, 150, 0));
	// the tide: low and high, and its islets
	float lo = 1e9f, hi = -1e9f; for (int i = 0; i < 40; i++) { step(0.5f, false, 0); lo = fminf(lo, mod->poolY[P_STOMACH]), hi = fmaxf(hi, mod->poolY[P_STOMACH]); } printf("tide %.0f to %.0f\n", lo + 4500, hi + 4500); assert(lo + 4500 > -145 && hi + 4500 < 75 && hi - lo > 180);
	// he falls in: hurt, put back where he stood
	go(0, 700, -2980); step(0.2f, false, 0); V was = mod->safe; hurts = 0; mario_.on_ground = 0; { const V q = L(900, -400, -2400); mario_.position = s3(q); } step(0.05f, false, 0); printf("acid: hurts %d, back at %.0f %.0f\n", hurts, mario_.position.x, mario_.position.z); assert(hurts == 2 && fabsf(mario_.position.x - was.x) < 1); mario_.on_ground = 1;
	// on an islet the tide takes: put on dry ground, not back in it
	{ while (mod->poolY[P_STOMACH] + 4500 > -100) step(0.1f, false, 0); go(1350, 300, -1500); step(0.3f, false, 0); assert(fabsf(mod->safe.x - 1350) < 5); const double b0 = mod->burntAt; float q = 0; while (mod->burntAt == b0 && q < 17) step(0.1f, false, 0), q += 0.1f; assert(mod->burntAt != b0); float y; const bool in = mod->inPool(mod->mario, &y) && mod->mario.y < y + 30; printf("islet under after %.0f s, then at height %.0f\n", q, mod->mario.y + 4500); assert(!in); step(2, false, 0); hurts = 0; step(17, false, 0); assert(!hurts || mod->mario.y + 4500 > 100); }
	// the way on is shut till the first fight is won
	assert(mod->doorUp[D_CARDIA] == 0 && !mod->kept.weapons); go(0, 700, 3300); step(6, false, 0);
	go(0, 700, 0); step(0.3f, false, 0); assert(mod->kept.weapons == 1 && mod->fight == F_STOMACH && onlyMask == 0x204); step(3.0f, false, 0); shoot("stomachfight", L(-250, 420, -900), L(150, 180, 500)); closeUp(ANTIBODY, "antibody", 330);
	// a life lost in it: the gun kept, and the fight there again
	again(); assert(mod->kept.weapons == 1 && mod->fight < 0 && mod->doorUp[D_CARDIA] == 0); go(0, 700, 500); step(0.3f, false, 0); assert(mod->fight == F_STOMACH);
	// bound by antibodies: slowed, and a jump shakes one off
	{ int most = 0; for (int i = 0; i < 240 && most < 2; i++) step(0.1f, false, 0), most = (int)fmax(most, (double)mod->tags.size()); printf("bound by %d\n", most); assert(most >= 1); shoot("bound", v(mario_.position) + v(240, 170, 260), v(mario_.position) + v(0, 80, 0)); const size_t n = mod->tags.size(); mario_.on_ground = 0; step(0.05f, false, 0); mario_.on_ground = 1; step(0.02f, false, 0); assert(n && mod->tags.size() <= n); }
	printf("stomach fight %.0f s, hurts %d\n", fightOut(F_STOMACH, 1.6f, 150), hurts); step(2, false, 0); assert(mod->doorUp[D_CARDIA] > 0.9f);
	shoot("cardia", L(0, 760, 3150), L(0, 850, 4400));
	// the gullet: the reflux comes, catches him if he stands, and is over when he is out at the top
	go(0, 800, 4180); step(0.3f, false, 0); assert(mod->kept.check == C_GULLET); { const float a = kPi + 0.55f * 2 * kPi; go(960 * sinf(a), 560 + 900 * 0.55f + 200, 5400 + 960 * cosf(a)); } step(0.2f, false, 0); assert(mod->refluxOn); step(9, false, 0); shoot("reflux", v(mario_.position) + v(0, 330, 0), L(300, 700, 5900));
	hurts = 0; { float q = 0; while (!hurts && q < 30) step(0.1f, false, 0), q += 0.1f; printf("reflux at him after %.0f s more, now %.0f under him\n", q, mod->mario.y - mod->poolY[P_REFLUX]); assert(hurts && mod->mario.y - mod->poolY[P_REFLUX] > 300); }
	for (float t = 0.6f; t < 3.45f; t += 0.02f) { const float a = kPi + t * 2 * kPi; go(960 * sinf(a), 560 + 900 * t + 220, 5400 + 960 * cosf(a)); assert(fabsf(mario_.position.y + 4500 - 560 - 900 * t) < 60); step(0.12f, true, 3); } go(0, 3900, 6900); step(0.3f, false, 0); assert(!mod->refluxOn && mod->kept.reflux && mod->kept.check == C_ARTERY);
	step(2.5f, false, 0); shoot("artery", L(0, 3950, 6700), L(-900, 3950, 8000)); step(25, true, 3);
	// the valves: they beat; he is never shut inside one
	{ int open = 0, shut = 0; for (int i = 0; i < 80; i++) { step(0.1f, false, 0); open += mod->doorUp[D_VALVE1] > 0.95f, shut += mod->doorUp[D_VALVE1] < 0.05f; } printf("valve open %d shut %d of 80\n", open, shut); assert(open > 20 && shut > 15); while (mod->doorUp[D_VALVE1] < 0.95f) step(0.05f, false, 0); hurts = 0; while (mod->doorUp[D_VALVE1] > 0.76f) { go(-1200, 4000, 9160); mod->hurtAt = -100; step(1 / 60.0f, false, 0); } const float off = mario_.position.z + 13000 - 9150; printf("put out of the valve: %.0f from it, hurts %d\n", off, hurts); assert(fabsf(off) > 95 && hurts); }
	step(20, true, 3); shoot("valve", L(-1200, 3990, 8500), L(-1200, 4120, 9400));
	hurts = 0; go(0, 4100, 13000); step(4.5f, false, 0); assert(mod->fight == F_HEART && mod->doorShut(D_MITRAL) && mod->doorShut(D_PULMO)); shoot("heart", L(0, 4150, 12100), L(0, 4400, 14900)); closeUp(KILLER, "killer", 420); { float t = 0; bool big = false; while (mod->fight == F_HEART && t < 260) { step(1, true, 2.4f), t += 1; if (!big && mod->wave == 3 && mod->left(F_HEART) > 5) { step(2, false, 0); closeUp(MACRO, "macro", 560); closeUp(STAR, "star", 420); big = true; } if (mod->wave == 2) { static bool once; if (!once && mod->left(F_HEART) > 6) step(1.5f, false, 0), closeUp(NEUTRO, "neutro", 330), closeUp(PLATELET, "platelet", 260), once = true; } } printf("heart %.0f s, hurts %d\n", t, hurts); if (mod->fight >= 0) who(mod->fight); assert(mod->fight < 0); }
	step(2, false, 0); assert(mod->doorUp[D_PULMO] > 0.9f);
	// the lung: three nerves in any order, then it coughs
	go(0, 4100, 17100); step(0.3f, false, 0); assert(mod->kept.check == C_LUNG); go(0, 4900, 22900); step(1, false, 0); assert(mod->kept.check == C_TRUNK && mod->doorUp[D_CARINA] == 0); shoot("lung", L(100, 4900, 22500), L(-1800, 5000, 25200)); mario_.on_ground = 0; { const float z = mario_.position.z; float f = 0; for (int i = 0; i < 80; i++) { step(0.1f, false, 0); f = fmaxf(f, fabsf(mario_.position.z - z)); } printf("the breath moves him %.0f\n", f); assert(f > 60 && f < 400); } mario_.on_ground = 1;
	go(2600, 5200, 23900); step(1.5f, false, 0); assert(mod->kept.nerves == 2); again(); assert(mod->kept.nerves == 2 && fabsf(mario_.position.z + 13000 - 22900) < 60); go(-2650, 5100, 22100); step(0.5f, false, 0); go(-1750, 5250, 25050); step(0.5f, false, 0); assert(mod->kept.nerves == 7); step(2, false, 0); assert(mod->doorUp[D_CARINA] > 0.9f); shoot("carina", L(0, 5200, 26100), L(0, 5300, 27500));
	// the windpipe: the cough lifts him
	go(0, 5300, 27700); step(0.2f, false, 0); assert(mod->kept.check == C_WIND); go(0, 5300, 28250); { while (!mod->coughing()) step(0.1f, false, 0); mario_.on_ground = 0; shoot("cough", L(0, 5250, 27650), L(0, 7200, 28700)); const float y0 = mario_.position.y; float best = y0; for (int i = 0; i < 30 * 12; i++) { clk += 1 / 30.0; fire(SMS_EV_TICK, 0, 0); mario_.position.y += mario_.velocity.y; mario_.velocity.y -= 1.2f; const float gy = L(0, 5005, 0).y; if (mario_.position.y < gy) mario_.position.y = gy, mario_.velocity.y = 0; best = fmaxf(best, mario_.position.y); mario_.position.x = L(0, 0, 0).x, mario_.position.z = L(0, 0, 28250).z; } printf("the cough took him up %.0f\n", best - y0); assert(best - y0 > 1500); } mario_.on_ground = 1;
	go(0, 8800, 27350); step(0.3f, false, 0); assert(mod->kept.check == C_THROAT); hurts = 0; go(0, 8900, 24300); step(4.5f, false, 0); assert(mod->fight == F_THROAT); shoot("throat", L(0, 8850, 25900), L(0, 9200, 22500)); printf("throat %.0f s, hurts %d\n", fightOut(F_THROAT, 3, 320), hurts); step(2, false, 0); assert(mod->doorUp[D_CHOANA] > 0.9f && mod->doorUp[D_GLOTTIS] > 0.9f);
	go(0, 8900, 21000); step(0.3f, false, 0); assert(mod->kept.check == C_NOSE); go(700, 9600, 18700); step(3, false, 0); shoot("nose", L(700, 9520, 19000), L(1000, 9700, 16000)); step(20, true, 3); go(0, 9600, 14700); step(0.3f, false, 0); assert(mod->kept.check == C_END);
	hurts = 0; go(0, 9600, 11900); step(5.8f, false, 0); assert(mod->fight == F_NOSE && mod->mother.state == 2); shoot("mother", L(0, 9600, 12900), L(0, 10700, 8350)); bool sweep = false, slam = false, vol = false; { float t = 0; while (mod->mother.state == 2 && t < 400) { step(0.1f, true, 3); t += 0.1f; if (!vol && mod->balls.size() > 3) shoot("volley", v(mario_.position) + v(300, 330, 700), L(0, 10300, 8600)), vol = true; if (!sweep && mod->mother.sweep > 0.3f) shoot("sweep", L(1000, 10100, 12700), L(0, 9900, 8600)), sweep = true; if (!slam && mod->circles.size() && mod->circles[0].what == 0 && mod->circles[0].t > mod->circles[0].till * 0.93f) shoot("slam", v(mario_.position) + v(-900, 500, 1500), v(mario_.position) + v(0, 400, -900)), slam = true; } printf("the mother cell %.0f s, hurts %d\n", t, hurts); } assert(mod->mother.state == 3); step(3, false, 0); step(3, false, 0); assert(mod->mother.state == 4 && mod->fight < 0); shineAt = v(0, 0, 0); step(6, false, 0); assert(mod->sneezed && fabsf(shineAt.x - kPitX) < 1 && shineAt.y > kPitY); shoot("end", L(0, 9600, 12500), L(0, 10400, 8000)); { V h; assert(cast(shineAt, shineAt - v(0, 600, 0), &h)); }
	again(); printf("after a death: at %.0f %.0f %.0f, weapons %u\n", mario_.position.x, mario_.position.y + 4500, mario_.position.z + 13000, mod->kept.weapons); assert(fabsf(mario_.position.z + 13000 - 14700) < 60 && mod->doorUp[D_CARDIA] == 1);
	fire(SMS_EV_STAGE_LOADED, 0, 0); go(0, 700, -2980); step(0.1f, false, 0); assert(mod->kept.weapons == 0 && mod->kept.check == 0 && !mod->kept.reflux); objs.clear(); fire(SMS_EV_STAGE_LOADED, 0, 0); step(1, false, 0); assert(!mod->here);
	int all = 0; for (std::map<int, int>::iterator i = clipSizes.begin(); i != clipSizes.end(); ++i) all += i->second; printf("own sounds %d of %d kinds; bursts %d\nok\n", all, (int)clipSizes.size(), bursts);
}

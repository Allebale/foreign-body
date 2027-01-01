// Foreign Body: what lives in the level of that name (an invisible coin named "Foreign Body" in it). Mario was swallowed, and the body
// takes him for a virus: antibodies that bind him, killer cells, neutrophils, platelets, stars of five antibodies, macrophages and the
// mother cell; acid that comes and goes, a reflux, valves that beat, a lung that breathes, a cough and a sneeze. All of it is this mod's
// own drawing (mod/models/body.bin, tools/creatures.py); the places come from the level (src/level_data.h, tools/data.py).
// FLUDD Weapons hits them by its custom events (weapon_hits.h) and carries only the weapons found; Brutal Mario bleeds them.
#include <algorithm>
#include <sms_mod.hpp>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <map>
#include <string>
#include <vector>

#include "level_data.h"
#include "weapon_hits.h"
#include "voices.h"

namespace {
#include "models/rifle_model.inc"
#include "models/bazooka_model.inc"
#include "models/smg_model.inc"
#include "models/shotgun.inc"
#include "models/shotgun_pump.inc"

const float kPi = 3.14159265f;
struct V {
	float x, y, z;
};
inline V v(float x, float y, float z) { V r = {x, y, z}; return r; }
inline V v(const SmsVec3& p) { return v(p.x, p.y, p.z); }
inline V operator+(V a, V b) { return v(a.x + b.x, a.y + b.y, a.z + b.z); }
inline V operator-(V a, V b) { return v(a.x - b.x, a.y - b.y, a.z - b.z); }
inline V operator*(V a, float s) { return v(a.x * s, a.y * s, a.z * s); }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return v(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
inline float len(V a) { return sqrtf(dot(a, a)); }
inline V norm(V a) { const float l = len(a); return l > 1e-5f ? a * (1 / l) : v(0, 1, 0); }
inline SmsVec3 s3(V a) { SmsVec3 r = {a.x, a.y, a.z}; return r; }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float ease(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
inline float wrapped(float a) { while (a > kPi) a -= 2 * kPi; while (a < -kPi) a += 2 * kPi; return a; }
unsigned gSeed = 40961;
inline float frand() { gSeed = gSeed * 1664525u + 1013904223u; return (float)((gSeed >> 8) & 0xFFFFFF) / 16777216.0f; }
inline float frange(float a, float b) { return a + (b - a) * frand(); }

struct M { // a frame: rows x, y, z; the last column where it is
	float m[3][4];
};
M frameOf(V at, float yaw = 0, float pitch = 0, float roll = 0, float s = 1) // pitch about x, then roll about z, then yaw
{
	const float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
	const float a[3][3] = {{cr, -sr * cp, sr * sp}, {sr, cr * cp, -cr * sp}, {0, sp, cp}};
	M o;
	for (int j = 0; j < 3; j++) {
		o.m[0][j] = (cy * a[0][j] + sy * a[2][j]) * s;
		o.m[1][j] = a[1][j] * s;
		o.m[2][j] = (-sy * a[0][j] + cy * a[2][j]) * s;
	}
	o.m[0][3] = at.x, o.m[1][3] = at.y, o.m[2][3] = at.z;
	return o;
}
M operator*(const M& a, const M& b)
{
	M o;
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 4; j++)
			o.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + (j == 3 ? a.m[i][3] : 0);
	return o;
}
V through(const M& a, V p) { return v(a.m[0][0] * p.x + a.m[0][1] * p.y + a.m[0][2] * p.z + a.m[0][3], a.m[1][0] * p.x + a.m[1][1] * p.y + a.m[1][2] * p.z + a.m[1][3], a.m[2][0] * p.x + a.m[2][1] * p.y + a.m[2][2] * p.z + a.m[2][3]); }
M axes(V at, V x, V y, V z, float s)
{
	M o = {{{x.x * s, y.x * s, z.x * s, at.x}, {x.y * s, y.y * s, z.y * s, at.y}, {x.z * s, y.z * s, z.z * s, at.z}}};
	return o;
}
// a limb hanging along its own -y: that way along `way`, its front (z) towards `front`
M limb(V at, V way, V front, float s)
{
	const V y = norm(way) * -1.0f, x = norm(cross(y, front));
	return axes(at, x, y, cross(x, y), s);
}

#include "torn.h"

enum Part { tFold, tDrop, tRed, tNerve, yTrunk, yArm, yClaw, yThigh, yShin, kBody, kTent, nBody, nHead, nLeg, pDisc, pEye, sCore, sRay, mBody, mArm, mLeg,
            bBody, bEye, bArm, bHand, vRoot, vTip, vSac, PARTS };
const char* const kPartNames[PARTS] = {"tFold", "tDrop", "tRed", "tNerve", "yTrunk", "yArm", "yClaw", "yThigh", "yShin", "kBody", "kTent", "nBody", "nHead", "nLeg", "pDisc", "pEye", "sCore", "sRay", "mBody", "mArm", "mLeg",
                                       "bBody", "bEye", "bArm", "bHand", "vRoot", "vTip", "vSac"};
inline bool enemyPart(int p) { return p >= yTrunk && p <= mLeg; }
inline bool twoSided(int p) { return p == yArm || p == yClaw || p == yThigh || p == yShin || p == mArm || p == mLeg || p == bArm || p == bHand; }
struct KindOf {
	const char* name;
	float hp, speed, radius, height, wake;
	uint8_t r, g, b; // what it bleeds
};
const KindOf kKinds[KINDS] = {{"antibody", 1.0f, 350, 46, 205, 1700, 235, 170, 50}, {"killer cell", 2.2f, 240, 72, 255, 2600, 90, 130, 230}, {"neutrophil", 0.9f, 880, 62, 135, 2200, 235, 170, 200},
                              {"platelet", 0.8f, 720, 75, 90, 2400, 240, 180, 90}, {"star of antibodies", 3.5f, 260, 120, 140, 2600, 240, 150, 40}, {"macrophage", 10.0f, 210, 130, 330, 2200, 190, 150, 210}};

struct Enemy {
	int kind = 0, fight = -1;
	V at = v(0, 0, 0), vel = v(0, 0, 0), home = v(0, 0, 0), aim = v(0, 0, 0);
	float yaw = 0, hp = 1, phase = 0, act = 0, cool = 1, pain = 0, rise = 0, seen = 0, quick = 1, wet = 0, lost = 0; // lost: how long the last ones of a fight have been out of his sight
	double criedAt = 0, idleAt = 0;
	bool sighted = false;
	int doing = 0; // 0 about, 1 the attack (a macrophage: 1 its fists, 2 it spits, 3 it sucks him in)
	bool awake = false, struck = false, dead = false;
	unsigned id = 0;
	mutable double lookAt = 0, seenTill = 0; // (drawing it: hidden())
	mutable bool high = false;
};
struct Ball { // what is thrown: 0 what dissolves, 1 a young antibody
	V at, vel;
	float life, size;
	bool falls;
	int what;
};
struct Hand { // a feeler, or a blister
	float out = 0, away = 0, held = 0, cool = 0, phase = 0, hurt = 0;
	V tip = v(0, 0, 0);
};
struct Circle { // where something is about to strike the ground
	V at;
	float r, t, till;
	int what; // 0 a hand of the mother cell's, 1 something from above
};
struct Wave { // a ring going out along the ground
	V at;
	float r, speed, most;
	bool struck;
};
struct Spark {
	V at, vel;
	float life, most, size;
	uint8_t r, g, b;
};
struct Tag { // an antibody on him
	float a, y, till;
};

class ForeignBody : public sms::Mod {
public:
	ForeignBody(SmsMod* m, const SmsApi* a) : sms::Mod(m, a) {}

	SmsMesh mesh[PARTS][2][3]; // part, mirrored, how light
	torn::Corners skin[PARTS][2][3]; // the enemies' own corners (to tear pieces out of)
	SmsMesh gun[5];
	bool haveMeshes = false;
	SmsTexture soft = 0, ring = 0, fluid = 0;
	WeaponHits weapons;
	uint32_t onlyEvent = 0, burstEvent = 0, quietEvent = 0;

	bool here = false, looked = false, started = false;
	int looks = 0;
	double now = 0, clock = -1;
	float dt = 0;
	SmsPlayer p;
	V mario = v(0, 0, 0);

	// what is kept when a life is lost
	struct Kept {
		unsigned weapons, nerves, fights, doors; // doors: open for good
		int check;
		bool reflux;
	} kept;
	bool died = false, place = false;
	int sawWait = 0;
	std::vector<double> itemBack;

	std::vector<Enemy> enemies;
	std::vector<Ball> balls;
	std::vector<Hand> hands;
	std::vector<Circle> circles;
	std::vector<Wave> waves;
	std::vector<Spark> sparks;
	std::vector<Tag> tags;
	SmsBody doorBody[DOORS];
	float doorUp[DOORS]; // 1 open
	int fight = -1, wave = 0;
	double waveAt = 0;
	unsigned nextId = 1;
	double hurtAt = -100, burntAt = -100, messageTill = 0;
	std::string message;
	V safe = v(0, 0, 0);
	SmsObject shine = 0;
	double shineTill = 0;

	// the mother cell
	struct Mother {
		int state = 0; // 0 not yet, 1 rising, 2 fighting, 3 dying, 4 gone (then the sneeze)
		float t = 0, hp = 0, most = 0, cool = 2, yaw = 0, sweep = -1, pain = 0, adds = 12;
		int act = 0, volley = 0;
	} mother;

	const SmsBodiesApi* bodies = nullptr;
	bool hasBodies() const { return bodies != nullptr; }
	int option(const char* key, int d) const { return config().get_int(handle(), key, d); }
	// ---------------------------------------------------------------- voices and music (voices.h)
	Voices voices;
	BodyMusic music;
	double motherCried = 0;
	double fightTill = 0; // outside the locked fights too: till a while after the last enemy that saw him, hit him or was shot at
	size_t looking = 0;
	void fighting(float secs = 6) { fightTill = fmax(fightTill, now + secs); }
	enum Cry { SIGHT, IDLE, ATTACK, PAIN, DEATH };
	void cry(V at, const char* list, int rank, float reach = 3000, float loud = 1, float pitch = 1) { voices.say(now, list, len(at - mario), reach, rank, loud, pitch); }
	void cry(Enemy& e, int what)
	{
		static const char* const kCries[KINDS][5] = {
		    {"bspact", "bspwlk", "skepch", "plpain", "bspdth"},
		    {"cacsit", "keenpn", "firsht", "dmpain", "cacdth"},
		    {"sgtsit", "dmact", "sgtatk", "dmpain", "sgtdth"},
		    {"bspsit", "bspwlk", "bspsit", "plpain", "slop"},
		    {"vilsit", "vilact", "vilatk", "vipain", "vildth"},
		    {"mansit", "bgact", "manatk", "mnpain", "mandth"}};
		static const float kPitch[KINDS] = {1.35f, 0.8f, 1.25f, 1.5f, 0.6f, 0.62f}, kLoud[KINDS] = {0.75f, 1.0f, 0.9f, 0.75f, 1.0f, 1.2f};
		if (what != DEATH && now < e.criedAt)
			return;
		static const int kRank[5] = {2, 0, 2, 1, 3};
		if (voices.say(now, kCries[e.kind][what], len(e.at - mario), what == IDLE ? 1900.0f : 3600.0f, kRank[what], kLoud[e.kind] * (what == IDLE ? 0.6f : what == PAIN ? 0.8f : 1.0f), kPitch[e.kind]))
			e.criedAt = now + (what == PAIN ? 0.7 : 0.45);
	}
	void voicesTick()
	{
		voices.volume = option("voice_volume", 130) / 100.0f, voices.most = option("voice_most", 4);
		for (size_t i = 0; i < enemies.size(); i++) {
			Enemy& e = enemies[i];
			if (e.dead || !e.awake || e.rise > 0)
				continue;
			if (!e.sighted)
				e.sighted = true, e.idleAt = now + frange(3, 9), cry(e, SIGHT);
			else if (now > e.idleAt)
				e.idleAt = now + frange(4, 11), cry(e, IDLE);
		}
		for (int i = 0; i < 2 && !enemies.empty(); i++) { // two of them a tick: does it see him
			const Enemy& e = enemies[looking++ % enemies.size()];
			if (!e.dead && e.awake && e.rise <= 0 && len(e.at - mario) < 2600 && sees(e.at + v(0, flier(e.kind) ? 0 : 120, 0), mario + v(0, 90, 0)))
				fighting();
		}
		if (!option("music", 1) || !music.any()) {
			music.stop();
			return;
		}
		const int want = fight == F_NOSE || (mother.state >= 1 && mother.state <= 3) ? BodyMusic::BOSS : fight >= 0 || refluxOn || now < fightTill ? BodyMusic::FIGHT : BodyMusic::WALK;
		music.tick(want, option("music_volume", 65) / 100.0f * (want == BodyMusic::WALK ? 0.75f : 1.0f), dt);
		if (music.playing != BodyMusic::NONE && quietEvent) { // Brutal Mario's own music keeps still meanwhile
			uint32_t q = 4;
			core().emit(handle(), quietEvent, &q, sizeof q);
		}
	}
	// he shoots with one of Sunshine's own enemies about: a fight too
	void shotNear()
	{
		const SmsActorApi* a = SMS_API_HAS(&api(), actor) ? api().actor : nullptr;
		if (!a || !a->near || !game().object_type || now < shotLook)
			return;
		shotLook = now + 0.5;
		SmsObject o[256];
		const SmsVec3 c = s3(mario);
		const int there = a->near(&c, 2600, 0, o, 256), n = there < 256 ? there : 256; // (how many there are: may be more than fit)
		for (int i = 0; i < n; i++)
			if (game().object_type(o[i]) & SMS_ACTOR_ENEMY) {
				fighting();
				return;
			}
	}
	double shotLook = 0;
	void say(const char* text, float secs = 3.5f) { message = text, messageTill = now + secs; }

	// ---------------------------------------------------------------- models
	void loadMeshes()
	{
		haveMeshes = true;
		memset(mesh, 0, sizeof mesh), memset(gun, 0, sizeof gun);
		if (!loadMeshFile("/models/body.bin"))
			return;
		loadGuns();
	}
	bool loadMeshFile(const char* name)
	{
		FILE* f = fopen((std::string(core().mod_dir(handle())) + name).c_str(), "rb");
		char magic[4];
		uint32_t n = 0;
		if (!f || fread(magic, 1, 4, f) != 4 || memcmp(magic, "BODY", 4) || fread(&n, 4, 1, f) != 1) {
			warn("%s could not be read: it cannot be shown", name);
			if (f)
				fclose(f);
			return false;
		}
		std::vector<SmsCorner> c, w;
		for (uint32_t i = 0; i < n; i++) {
			char name[17] = {0};
			uint32_t tris[3];
			if (fread(name, 1, 16, f) != 16 || fread(tris, 4, 3, f) != 3)
				break;
			int part = -1;
			for (int k = 0; k < PARTS; k++)
				if (!strcmp(name, kPartNames[k]))
					part = k;
			for (int l = 0; l < 3; l++) {
				c.resize((size_t)tris[l] * 3);
				if (tris[l] > 100000 || fread(c.data(), 16, c.size(), f) != c.size())
					break;
				if (part < 0)
					continue;
				mesh[part][0][l] = api().models->create(handle(), c.data(), (int)c.size());
				skin[part][0][l] = enemyPart(part) ? c : torn::Corners();
				if (twoSided(part)) {
					w = c;
					for (size_t k = 0; k + 2 < w.size(); k += 3)
						std::swap(w[k + 1], w[k + 2]);
					for (size_t k = 0; k < w.size(); k++)
						w[k].x = -w[k].x;
					mesh[part][1][l] = api().models->create(handle(), w.data(), (int)w.size());
					skin[part][1][l] = enemyPart(part) ? w : torn::Corners();
				}
			}
		}
		fclose(f);
		return true;
	}
	void loadGuns()
	{
		std::vector<SmsCorner> c;
		struct Gun {
			const float* pos;
			const unsigned char* col;
			int n;
		};
		const Gun guns[5] = {{kSmgPos, kSmgCol, kSmgCorners}, {kShotgunPos, kShotgunCol, kShotgunCorners}, {kRiflePos, kRifleCol, kRifleCorners}, {kBazookaPos, kBazookaCol, kBazookaCorners}, {kShotgunPumpPos, kShotgunPumpCol, kShotgunPumpCorners}};
		for (int g = 0; g < 5; g++) {
			c.resize((size_t)guns[g].n);
			for (int i = 0; i < guns[g].n; i++) {
				const float* q         = guns[g].pos + i * 3;
				const unsigned char* k = guns[g].col + i * 4;
				c[i].x = q[0], c[i].y = q[1], c[i].z = q[2], c[i].r = k[0], c[i].g = k[1], c[i].b = k[2], c[i].a = 255;
			}
			gun[g] = api().models->create(handle(), c.data(), (int)c.size());
		}
		std::vector<uint8_t> px(64 * 64 * 4);
		for (int y = 0; y < 64; y++)
			for (int x = 0; x < 64; x++) {
				const float r = sqrtf((x - 31.5f) * (x - 31.5f) + (y - 31.5f) * (y - 31.5f)) / 32, a = clampf(1 - r, 0, 1);
				uint8_t* q = &px[(y * 64 + x) * 4];
				q[0] = q[1] = q[2] = 255, q[3] = (uint8_t)(255 * a * a * (3 - 2 * a));
			}
		soft = api().models->texture_create(handle(), px.data(), 64, 64);
		for (int y = 0; y < 64; y++)
			for (int x = 0; x < 64; x++) {
				const float dx = x - 31.5f, dy = y - 31.5f, r = sqrtf(dx * dx + dy * dy) / 32, a = atan2f(dy, dx);
				const float e = fmaxf(clampf(1 - fabsf(r - 0.86f - 0.05f * sinf(a * 7)) * 11, 0, 1), clampf(1 - fabsf(r - 0.3f) * 9, 0, 1) * 0.7f), star = 0;
				px[(y * 64 + x) * 4 + 3] = (uint8_t)(255 * clampf(fmaxf(e, star) + (r < 0.9f ? 0.16f : 0), 0, 1));
			}
		ring = api().models->texture_create(handle(), px.data(), 64, 64);
		// what lies in the pools: a skin of bubbles, tiling
		float bx[26], by[26], br[26];
		for (int i = 0; i < 26; i++)
			bx[i] = frand() * 64, by[i] = frand() * 64, br[i] = frange(2.5f, 8.5f);
		for (int y = 0; y < 64; y++)
			for (int x = 0; x < 64; x++) {
				float k = 0.70f + 0.10f * sinf(x * 2 * kPi / 64 + 2 * sinf(y * 2 * kPi / 64)) + 0.08f * sinf(y * 4 * kPi / 64 + sinf(x * 4 * kPi / 64));
				for (int i = 0; i < 26; i++) {
					const float dx = fabsf(fmodf(x - bx[i] + 96, 64) - 32), dy = fabsf(fmodf(y - by[i] + 96, 64) - 32), d = sqrtf(dx * dx + dy * dy) / br[i];
					if (d < 1)
						k = fmaxf(k, 0.66f + 0.36f * d * d * d);
					if (dx < 1.2f && dy < 1.2f)
						k = 1;
				}
				uint8_t* q = &px[(y * 64 + x) * 4];
				q[0] = q[1] = q[2] = (uint8_t)(255 * clampf(k, 0, 1)), q[3] = 255;
			}
		fluid = api().models->texture_create(handle(), px.data(), 64, 64);
	}
	int light = 0; // (the lighter ones of what is a way off: 1, 2)
	bool limp = false; // that pose hanging dead
	std::vector<torn::Piece>* caught = nullptr; // an enemy's pose taken down, not drawn (its body)
	void put(int part, const M& f, int mirrored = 0)
	{
		if (caught) {
			torn::Piece q;
			q.part = part, q.mirrored = mirrored, q.rel = q.limp = f, q.mesh = 0;
			caught->push_back(q);
			return;
		}
		if (const SmsMesh m = mesh[part][mirrored][light])
			api().models->draw(m, SMS_FRAME_WORLD, 0, f.m);
	}

	// ---------------------------------------------------------------- the ground and the walls
	float floorAt(V at, float up = 120)
	{
		SmsGround g;
		memset(&g, 0, sizeof g);
		g.size             = sizeof g;
		const SmsVec3 from = {at.x, at.y + up, at.z};
		return game().ground && game().ground(&from, &g) && g.floor > -20000 ? g.floor : at.y;
	}
	V outOfWalls(V at, float r)
	{
		const SmsVec3 a = s3(at);
		SmsVec3 o = a;
		if (game().out_of_walls)
			game().out_of_walls(&a, r, &o, nullptr);
		return v(o);
	}
	bool sees(V a, V b)
	{
		const SmsVec3 q = s3(a), r = s3(b);
		SmsVec3 h;
		return !game().ray || !game().ray(&q, &r, &h) || len(v(h) - b) < 90;
	}
	// ---------------------------------------------------------------- acid and slime
	float poolY[POOLS];
	bool inPool(V at, float* y, bool* slime = nullptr) const // he is over one (its height)
	{
		for (int i = 0; i < POOLS; i++) {
			const PoolAt& l = kPools[i];
			if (at.y < l.bottom || (i == P_REFLUX && !(poolY[i] > l.bottom)) || at.y > poolY[i] + 4500)
				continue;
			if (l.round ? (at.x - l.a) * (at.x - l.a) + (at.z - l.b) * (at.z - l.b) < l.c * l.c : at.x > l.a && at.z > l.b && at.x < l.c && at.z < l.d) {
				*y = poolY[i];
				if (slime)
					*slime = l.slime != 0;
				return true;
			}
		}
		return false;
	}
	bool refluxOn = false;
	float tide() const { return kPools[P_STOMACH].y + 210 * powf(0.5f + 0.5f * sinf((float)fmod(now, 1000.0) * 2 * kPi / 17), 1.6f); } // -140 to 70 in the level's own numbers
	bool inGullet(V at) const { return (at.x - kGulletX) * (at.x - kGulletX) + (at.z - kGulletZ) * (at.z - kGulletZ) < (kGulletR + 80) * (kGulletR + 80) && at.y > kGulletY - 200 && at.y < kGulletTop + 1200; }
	void poolsTick()
	{
		const float was      = poolY[P_STOMACH];
		poolY[P_STOMACH]     = tide();
		if (was < poolY[P_STOMACH] && gurgleAt < now && mario.y < kGulletY && fabsf(mario.z - (kPools[P_STOMACH].b + kPools[P_STOMACH].d) / 2) < 4200)
			gurgleAt = now + 17, cry(mario, "slop", 0, 1000, 0.7f, 0.45f);
		// the reflux: once he is on his way up the gullet, the acid comes after him
		float& y = poolY[P_REFLUX];
		if (!refluxOn) {
			y = fmaxf(kPools[P_REFLUX].bottom - 50, y - dt * 420);
			if (!kept.reflux && inGullet(mario) && mario.y > kGulletY + 380)
				refluxOn = true, y = kGulletY - 200, say("REFLUX! CLIMB!", 4), cry(mario, "bgact", 3, 1000, 1.1f, 0.5f);
			return;
		}
		y = fminf(kGulletTop - 130, y + dt * (mario.y - y > 950 ? 210.0f : 72.0f) * option("reflux", 100) / 100.0f);
		if (!inGullet(mario) && mario.y > kGulletTop - 300)
			refluxOn = false, kept.reflux = true, say("IT GOES DOWN AGAIN", 3);
		else if (!inGullet(mario) && mario.y < kGulletY + 380)
			refluxOn = false;
	}
	double gurgleAt = 0;

	// ---------------------------------------------------------------- what they bleed
	struct Burst { // Brutal Mario's (its "brutal-mario.burst"): blood, and gibs when `gibs`
		uint32_t size;
		SmsVec3 at, way;
		float radius, height, amount;
		int gibs, taken;
		uint8_t r, g, b, a;
	};
	void bleed(V at, V way, float radius, float height, float amount, bool gibs, int kind = -1)
	{
		Burst b;
		memset(&b, 0, sizeof b);
		b.size = sizeof b, b.at = s3(at), b.way = s3(way), b.radius = radius, b.height = height, b.amount = amount, b.gibs = gibs, b.a = 255;
		const KindOf* k = kind >= 0 ? &kKinds[kind] : nullptr; // (none: the body itself, or Mario)
		b.r = k ? k->r : 170, b.g = k ? k->g : 14, b.b = k ? k->b : 16;
		if (burstEvent)
			core().emit(handle(), burstEvent, &b, sizeof b);
		if (b.taken)
			return;
		for (int i = 0, n = (int)(amount * (gibs ? 26 : 7)); i < n; i++) // without it: a puff of its own
			spark(at + v(frange(-1, 1) * radius * 0.5f, height * frange(0.3f, 0.8f), frange(-1, 1) * radius * 0.5f), v(frange(-1, 1), frange(0.3f, 1.5f), frange(-1, 1)) * 330.0f + way * 200.0f, 0.8f, frange(10, 26), b.r, b.g, b.b);
	}
	void spark(V at, V vel, float life, float size, uint8_t r, uint8_t g, uint8_t b)
	{
		if (sparks.size() > 500)
			return;
		Spark s = {at, vel, life, life, size, r, g, b};
		sparks.push_back(s);
	}
	void splash(V at, float size, int n)
	{
		for (int i = 0; i < n; i++)
			spark(at, v(frange(-1, 1), frange(-0.2f, 1.2f), frange(-1, 1)) * (size * frange(2, 5)), frange(0.3f, 0.7f), size * frange(0.4f, 1), (uint8_t)frange(150, 230), 255, (uint8_t)frange(30, 110));
	}
	void hurtMario(V from, int points = 1, float push = 12)
	{
		if (now - hurtAt < 0.9 || p.invincible || !p.valid || p.health <= 0 || mother.state >= 3)
			return;
		hurtAt = now, fighting();
		if (player().size >= offsetof(SmsPlayerApi, hurt) + sizeof(void*) && player().hurt)
			player().hurt(points);
		V d = mario - from;
		d.y = 0, d = norm(d);
		SmsVec3 q = {p.velocity.x * 0.3f + d.x * push, fmaxf(p.velocity.y, 6), p.velocity.z * 0.3f + d.z * push};
		player().set_velocity(&q);
	}

	// ---------------------------------------------------------------- the enemies
	static bool flier(int kind) { return kind == PLATELET || kind == STAR; }
	Enemy& spawn(const SpawnAt& s, int inFight, bool rising)
	{
		Enemy e;
		e.kind = s.kind, e.fight = inFight, e.at = e.home = v(s.x, s.y + 5, s.z), e.id = nextId++;
		e.hp   = kKinds[s.kind].hp * (float)option("toughness", 100) / 100.0f;
		e.yaw  = inFight >= 0 ? atan2f(mario.x - s.x, mario.z - s.z) : frange(-kPi, kPi);
		e.quick = s.kind == ANTIBODY ? frange(0.8f, 1.45f) : frange(0.9f, 1.1f), e.phase = frange(0, 6), e.cool = frange(0.6f, 2.2f);
		e.rise = rising ? 1.0f : 0.0f, e.awake = inFight >= 0;
		if (flier(s.kind))
			e.at.y += s.kind == PLATELET ? 220 : 300;
		if (rising)
			splash(v(s.x, s.y + 20, s.z), 80, 12);
		enemies.push_back(e);
		return enemies.back();
	}
	// `hit` what killed it: its body falls with what the shots took torn out of it. None: it bursts, as by the Bazooka and in acid
	void kill(Enemy& e, V way, const WeaponHits::Taken* hit = nullptr)
	{
		const KindOf& k = kKinds[e.kind];
		e.dead          = true;
		const bool body = hit && hit->weapon != 3 && option("bodies", 5) > 0 && fall(e, way);
		bleed(e.at, way, k.radius, k.height, (body ? 0.45f : 1.0f) * (e.kind == MACRO ? 3.0f : e.kind == KILLER || e.kind == STAR ? 1.6f : 1.0f), !body, e.kind);
		cry(e, DEATH);
		if (body && hit->hits)
			bitten(torns.size() - 1, *hit);
	}

	// ---------------------------------------------------------------- their bodies (torn.h)
	std::vector<torn::Body> torns;
	unsigned nextBody = 0;
	void dropBody(size_t i)
	{
		for (size_t k = 0; k < torns[i].pieces.size(); k++)
			if (torns[i].pieces[k].mesh)
				api().models->destroy(handle(), torns[i].pieces[k].mesh);
		torns.erase(torns.begin() + (long)i);
	}
	void dropBodies()
	{
		while (!torns.empty())
			dropBody(torns.size() - 1);
	}
	void burstBody(size_t i)
	{
		const torn::Body b = torns[i];
		const KindOf& k    = kKinds[b.kind];
		if (len(b.p - mario) < 6000)
			bleed(b.p - v(0, fminf(b.r, 40), 0), v(0, 0.3f, 0), b.limb ? b.r : k.radius, b.limb ? b.r : fminf(k.height, 120), b.limb ? 0.35f : b.kind == MACRO ? 3.0f : 1.0f, true, b.kind), voices.say(now, "slop", len(b.p - mario), 2400, 1, b.limb ? 0.5f : 0.9f, frange(0.85f, 1.1f));
		dropBody(i);
	}
	// a piece's corners from the body's middle as it stood
	void cornersOf(const torn::Piece& q, int detail, torn::Corners& c) const
	{
		c = q.own.empty() ? skin[q.part][q.mirrored][detail] : q.own;
		for (size_t i = 0; i < c.size(); i++) {
			const V a = through(q.rel, torn::at(c[i]));
			c[i].x = a.x, c[i].y = a.y, c[i].z = a.z;
		}
	}
	static M backwards(const M& a)
	{
		const V x = v(a.m[0][0], a.m[1][0], a.m[2][0]), y = v(a.m[0][1], a.m[1][1], a.m[2][1]), z = v(a.m[0][2], a.m[1][2], a.m[2][2]), t = v(a.m[0][3], a.m[1][3], a.m[2][3]);
		const float d = dot(x, cross(y, z));
		const V q[3] = {cross(y, z) * (1 / d), cross(z, x) * (1 / d), cross(x, y) * (1 / d)};
		M o;
		for (int i = 0; i < 3; i++)
			o.m[i][0] = q[i].x, o.m[i][1] = q[i].y, o.m[i][2] = q[i].z, o.m[i][3] = -dot(q[i], t);
		return o;
	}
	void hullOf(torn::Body& b)
	{
		std::vector<V> all;
		for (size_t i = 0; i < b.pieces.size(); i++) {
			const torn::Corners& c = b.pieces[i].own.empty() ? skin[b.pieces[i].part][b.pieces[i].mirrored][2] : b.pieces[i].own;
			for (size_t k = 0; k < c.size(); k += c.size() / 260 + 1)
				all.push_back(through(b.pieces[i].limp, torn::at(c[k])));
		}
		b.hull.clear(), b.r = 1;
		for (int k = 0; k < 48 && !all.empty(); k++) { // the outermost each way
			const float y = 1 - (k + 0.5f) / 24, a = k * 2.39996f, q = sqrtf(1 - y * y);
			const V d  = v(q * cosf(a), y, q * sinf(a));
			size_t one = 0;
			for (size_t i = 1; i < all.size(); i++)
				if (dot(all[i], d) > dot(all[one], d))
					one = i;
			b.hull.push_back(all[one]), b.r = fmaxf(b.r, len(all[one]));
		}
	}
	bool fall(const Enemy& e, V way)
	{
		torn::Body b;
		caught = &b.pieces;
		drawEnemy(e);
		std::vector<torn::Piece> hang;
		caught = &hang, limp = true;
		drawEnemy(e);
		caught = nullptr, limp = false;
		if (b.pieces.empty())
			return false;
		std::vector<char> used(hang.size(), 0);
		for (size_t i = 0; i < b.pieces.size(); i++)
			for (size_t k = 0; k < hang.size(); k++)
				if (!used[k] && hang[k].part == b.pieces[i].part && hang[k].mirrored == b.pieces[i].mirrored) {
					b.pieces[i].limp = hang[k].rel, used[k] = 1;
					break;
				}
		const KindOf& k  = kKinds[e.kind];
		const bool flies = e.kind == PLATELET || e.kind == STAR;
		b.p = e.at + v(0, flies ? 0 : k.height * 0.5f, 0);
		for (size_t i = 0; i < b.pieces.size(); i++)
			for (int a = 0; a < 3; a++)
				b.pieces[i].rel.m[a][3] -= a == 0 ? b.p.x : a == 1 ? b.p.y : b.p.z, b.pieces[i].limp.m[a][3] -= a == 0 ? b.p.x : a == 1 ? b.p.y : b.p.z;
		const V f = v(sinf(e.yaw), 0, cosf(e.yaw)), s = v(cosf(e.yaw), 0, -sinf(e.yaw));
		V w = v(way.x, 0, way.z);
		w   = len(w) < 0.1f ? f * -1.0f : norm(w);
		if (e.kind == NEUTRO) // onto its side
			w = s * (dot(w, s) < 0 ? -1.0f : 1.0f);
		b.axis = norm(cross(v(0, 1, 0), w)), b.turn = 0, b.spin = e.kind == MACRO ? 0.8f : flies ? frange(2.0f, 4.0f) : frange(1.5f, 2.4f);
		b.vel  = w * (e.kind == MACRO ? 40.0f : frange(120, 230)) + v(0, e.kind == MACRO ? 0.0f : 130.0f, 0) + (flies ? e.vel * 0.4f : v(0, 0, 0));
		b.kind = e.kind, b.id = 0x400000u + (nextBody++ & 0xFFFF), b.down = b.limb = false;
		b.born = now, b.till = now + option("bodies", 5), b.bleedTill = 0, b.bleedAt = 0, b.hitAt = 0, b.bites = 0, b.wound = v(0, 0, 0);
		hullOf(b);
		while (torns.size() >= 10) // (the oldest makes room)
			burstBody(0);
		torns.push_back(b);
		return true;
	}
	// what the shots of one tick take out of body `i`
	void bitten(size_t i, const WeaponHits::Taken& w)
	{
		static const float kSize[KINDS] = {0.85f, 1.3f, 1.0f, 1.0f, 1.2f, 2.3f};
		const bool shotgun = w.weapon == 1;
		const float big    = kSize[torns[i].kind] * (w.weapon == 2 ? 23.0f : shotgun ? 25.0f : w.weapon == 10 ? 21.0f : w.weapon == 4 ? 15.0f : 12.0f);
		if (w.weapon > 4 && w.weapon < 10)
			return; // (goop)
		const unsigned id = torns[i].id;
		for (int k = 0; k < w.hits && k < 3; k++)
			for (i = 0; i < torns.size(); i++)
				if (torns[i].id == id) {
					tear(i, v(w.from[k]), v(w.to[k]), shotgun && k ? big * 0.55f : big);
					break;
				}
	}
	void tear(size_t i, V from, V to, float size)
	{
		torn::Body& b = torns[i];
		if (len(b.p - mario) > 4500 || len(to - from) < 0.01f)
			return;
		// the shot as the body stood
		const V way = norm(to - from), start = from - way * (b.r * 3) - b.p, a = b.turned(start, -b.turn), d = b.turned(way, -b.turn);
		std::vector<torn::Corners> c(b.pieces.size());
		const int detail = len(b.p - mario) < 520 ? 0 : 1;
		float best = -1, least = 1e9f;
		V in = v(0, 0, 0);
		for (size_t k = 0; k < c.size(); k++) {
			cornersOf(b.pieces[k], detail, c[k]);
			const float u = torn::meets(c[k], a, d);
			if (u >= 0 && (best < 0 || u < best))
				best = u;
		}
		if (best >= 0)
			in = a + d * best;
		else // just past it: what is closest to its way
			for (size_t k = 0; k < c.size(); k++)
				for (size_t j = 0; j < c[k].size(); j += 3) {
					const V q     = torn::at(c[k][j]), off = q - a;
					const float l = len(off - d * dot(off, d)) + dot(off, d) * 0.02f;
					if (l < least)
						least = l, in = q;
				}
		torn::Ball ball;
		ball.r = b.limb ? size * 0.8f : size, ball.c = in + d * (ball.r * 0.35f), ball.seed = frange(0, 6);
		std::vector<torn::Piece> kept, off;
		int torso = 0, took = 0;
		for (size_t k = 0; k < b.pieces.size(); k++) {
			torn::Piece& q   = b.pieces[k];
			const V joint    = v(q.rel.m[0][3], q.rel.m[1][3], q.rel.m[2][3]);
			const bool first = k == 0;
			if (torn::bite(c[k], ball)) {
				took++;
				q.own.swap(c[k]);
				float left = 0; // (how much of it is there: by its skin's extent, not its count)
				V lo = v(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
				for (size_t j = 0; j < q.own.size(); j++) {
					const V x = torn::at(q.own[j]);
					lo = v(fminf(lo.x, x.x), fminf(lo.y, x.y), fminf(lo.z, x.z)), hi = v(fmaxf(hi.x, x.x), fmaxf(hi.y, x.y), fmaxf(hi.z, x.z));
				}
				left = q.own.empty() ? 0 : len(hi - lo);
				if (q.mesh)
					api().models->destroy(handle(), q.mesh), q.mesh = 0;
				if (!first && left < ball.r * 0.9f)
					continue; // (nothing of it to speak of left)
				if (q.own.empty())
					continue;
				const M back = backwards(q.rel);
				for (size_t j = 0; j < q.own.size(); j++) {
					const V x = through(back, torn::at(q.own[j]));
					q.own[j].x = x.x, q.own[j].y = x.y, q.own[j].z = x.z;
				}
				q.mesh = api().models->create(handle(), q.own.data(), (int)q.own.size());
			}
			const bool goes = q.part == yClaw || q.part == yShin; // (with the arm or leg it hangs on)
			if (!first && !b.limb && q.part != pDisc && q.part != sCore && ((goes && !off.empty() && k && b.pieces[k - 1].part == (q.part == yShin ? yThigh : yArm) && off.back().part == b.pieces[k - 1].part && off.back().mirrored == q.mirrored) || len(joint - ball.c) < ball.r * 0.95f))
				off.push_back(q);
			else
				torso += first, kept.push_back(q);
		}
		b.pieces = kept, b.wound = in, b.bleedTill = now + 1.6, b.hitAt = now;
		b.bites += took > 0;
		const V place = b.p + b.turned(in);
		bleed(place - v(0, 15, 0), way * -0.6f + v(0, 0.4f, 0), size, 30, 0.35f, false, b.kind);
		b.vel = b.vel + way * (b.kind == MACRO ? 15.0f : 70.0f), b.spin += b.down ? 0 : 0.5f * dot(cross(v(0, 1, 0), way), b.axis);
		const torn::Body whole = b;
		if (b.pieces.empty() || b.bites >= (b.kind == MACRO ? 16 : b.limb ? 3 : 9) || (!torso && !b.limb)) {
			burstBody(i);
			if (off.empty())
				return;
		} else
			hullOf(b);
		// each arm, leg or head off goes its own way
		for (size_t k = 0; k < off.size();) {
			torn::Body l = whole;
			l.pieces.assign(1, off[k++]);
			if (k < off.size() && (off[k].part == yClaw || off[k].part == yShin))
				l.pieces.push_back(off[k++]);
			const V root = v(l.pieces[0].rel.m[0][3], l.pieces[0].rel.m[1][3], l.pieces[0].rel.m[2][3]);
			// from its own middle now, as the body lay
			torn::Corners all, one;
			for (size_t q = 0; q < l.pieces.size(); q++)
				cornersOf(l.pieces[q], 2, one), all.insert(all.end(), one.begin(), one.end());
			V lo = v(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
			for (size_t j = 0; j < all.size(); j++) {
				const V x = torn::at(all[j]);
				lo = v(fminf(lo.x, x.x), fminf(lo.y, x.y), fminf(lo.z, x.z)), hi = v(fmaxf(hi.x, x.x), fmaxf(hi.y, x.y), fmaxf(hi.z, x.z));
			}
			const V mid = (lo + hi) * 0.5f;
			M lie       = l.frame();
			lie.m[0][3] = lie.m[1][3] = lie.m[2][3] = 0;
			M shift = axes(mid * -1.0f, v(1, 0, 0), v(0, 1, 0), v(0, 0, 1), 1);
			const M to0 = lie * shift;
			for (size_t q = 0; q < l.pieces.size(); q++)
				l.pieces[q].rel = l.pieces[q].limp = to0 * l.pieces[q].rel;
			l.p = whole.p + whole.turned(mid), l.turn = 0, l.limb = true, l.down = false, l.bites = 0, l.id = 0x400000u + (nextBody++ & 0xFFFF);
			l.wound = through(to0, root), l.bleedTill = now + 1.2, l.till = fmax(whole.till, now + 2);
			const V side = v(frange(-1, 1), 0, frange(-1, 1));
			l.vel = way * frange(160, 330) + side * 140.0f + v(0, frange(260, 430), 0), l.axis = norm(cross(v(0, 1, 0), way + side) + v(0, 0.2f, 0)), l.spin = frange(5, 11);
			hullOf(l);
			while (torns.size() >= 14)
				burstBody(0);
			torns.push_back(l);
		}
	}
	void bodiesTick()
	{
		for (size_t i = 0; i < torns.size();) {
			torn::Body& b = torns[i];
			float burning;
			if (now > b.till || (inPool(b.p, &burning) && b.p.y + b.low(b.turn) < burning + 5) || b.p.y < -6500) {
				if (now <= b.till)
					splash(b.p, 70, 8);
				burstBody(i);
				continue;
			}
			if (now - b.born < 1.2) // going limp
				for (size_t k = 0; k < b.pieces.size(); k++)
					for (int a = 0; a < 12; a++)
						b.pieces[k].rel.m[a / 4][a % 4] += (b.pieces[k].limp.m[a / 4][a % 4] - b.pieces[k].rel.m[a / 4][a % 4]) * fminf(1, dt * 7);
			const float move = len(b.vel);
			if (!(b.down && move < 6 && fabsf(b.spin) < 0.05f)) {
				b.vel.y -= 1700 * dt;
				V q = b.p + b.vel * dt;
				if (move > 25) {
					const V o = outOfWalls(q, fminf(b.limb ? 14.0f : 45.0f, b.r * 0.5f));
					if (len(o - q) > 0.5f)
						b.vel.x *= 0.6f, b.vel.z *= 0.6f;
					q.x = o.x, q.z = o.z;
				}
				b.p = q;
				b.turn += b.spin * dt;
				const float low = b.low(b.turn), g = floorAt(b.p, 90);
				b.down = b.p.y + low <= g + 2;
				if (b.down) { // on it: it turns the way that lets its middle down, and comes to rest
					b.p.y = g - low;
					const float slope = (b.low(b.turn - 0.04f) - b.low(b.turn + 0.04f)) / 0.08f; // (its middle's height over the ground, by its turn)
					if (b.vel.y < -260)
						b.vel.y *= -0.28f, bleed(b.p + v(0, low, 0), v(0, 0.3f, 0), b.limb ? 12.0f : 40.0f, 20, b.limb ? 0.1f : 0.25f, false, b.kind);
					else
						b.vel.y = 0;
					const float slow = fmaxf(0, 1 - dt * 5);
					b.vel.x *= slow, b.vel.z *= slow;
					const float push = -slope * 1700 / (b.r * b.r * 1.3f + 1);
					if (push * b.spin < 0)
						b.spin *= fmaxf(0, 1 - dt * 9);
					b.spin = clampf(b.spin + push * dt, -9, 9) * fmaxf(0, 1 - dt * (now - b.born > 2.5 ? 6.0f : 1.6f));
					if (!b.limb && b.kind != PLATELET && b.kind != STAR && b.turn < 1.25f && now - b.born < 2.5) // it goes over, never back on its feet
						b.spin = fmaxf(b.spin, (b.kind == MACRO ? 0.7f : 1.3f) + b.turn * 2.2f);
					if (now - b.born > 3.5 && fabsf(b.spin) < 0.35f)
						b.spin = 0;
				}
			}
			if (now < b.bleedTill && now > b.bleedAt) {
				b.bleedAt = now + 0.16;
				bleed(b.p + b.turned(b.wound), norm(b.turned(b.wound)) * 0.5f + v(0, 0.5f, 0), 10, 16, 0.14f, false, b.kind);
			}
			// shot at again
			float lo = 0, hi = 0, wide = 10;
			for (size_t k = 0; k < b.hull.size(); k++) {
				const V q = b.turned(b.hull[k]);
				lo = fminf(lo, q.y), hi = fmaxf(hi, q.y), wide = fmaxf(wide, sqrtf(q.x * q.x + q.z * q.z));
			}
			const WeaponHits::Taken w = weapons.take(b.id, b.p.x, b.p.y, b.p.z, wide * 0.75f, lo, hi + 6, dt, now, 1e9f);
			const size_t n            = torns.size();
			const unsigned id         = b.id;
			if (w.hurt > 0 && w.weapon == 3) {
				burstBody(i);
				continue;
			}
			if (w.hits && now - b.born > 0.05)
				bitten(i, w);
			if (i < torns.size() && torns[i].id == id)
				i++;
			else if (n == 0)
				break;
		}
	}
	void drawBodies()
	{
		for (size_t i = 0; i < torns.size(); i++) {
			const torn::Body& b = torns[i];
			const float d       = len(b.p - mario);
			if (d > 5000 || offScreen(b.p, b.r + 40))
				continue;
			light     = d < 420 && fullOnes < 1 ? 0 : d < 700 ? 1 : 2;
			fullOnes += light == 0 && !b.limb;
			const M f = b.frame();
			for (size_t k = 0; k < b.pieces.size(); k++) {
				const torn::Piece& q = b.pieces[k];
				if (q.mesh)
					api().models->draw(q.mesh, SMS_FRAME_WORLD, 0, (f * q.rel).m);
				else if (q.own.empty())
					put(q.part, f * q.rel, q.mirrored);
			}
		}
	}
	int sprayed(V at, float r, float y0, float y1) // FLUDD's own water on it: how many drops (they go)
	{
		const SmsWaterApi* w = SMS_API_HAS(&api(), water) ? api().water : nullptr;
		int hits = 0;
		for (int i = 0, n = w && w->count && w->get ? w->count() : 0; i < n; i++) {
			SmsWaterDrop d;
			memset(&d, 0, sizeof d);
			d.size = sizeof d;
			if (!w->get(i, &d) || d.landed || d.tag || d.alive <= 0)
				continue;
			const float x = d.position.x - at.x, z = d.position.z - at.z, y = d.position.y - at.y;
			if (x * x + z * z < r * r && y > y0 && y < y1) {
				hits++, d.alive = 0;
				if (w->set)
					w->set(i, &d);
			}
		}
		return hits;
	}
	// one step of its way; false when it can't go on (a wall, an edge, lava)
	bool walk(Enemy& e, V to, float speed, float turn)
	{
		const float d = wrapped(atan2f(to.x - e.at.x, to.z - e.at.z) - e.yaw);
		e.yaw += d * fminf(1, dt * turn);
		if (fabsf(d) > 1.2f)
			speed *= 0.35f;
		const float r = kKinds[e.kind].radius;
		V want        = e.at + v(sinf(e.yaw), 0, cosf(e.yaw)) * (speed * dt);
		V q           = outOfWalls(want + v(0, 80, 0), r) - v(0, 80, 0);
		const V look  = q + v(sinf(e.yaw), 0, cosf(e.yaw)) * (r + 30);
		float y;
		const float g = floorAt(look + v(0, 60, 0));
		if (fabsf(g - e.at.y) > 150 || (inPool(look, &y) && g < y + 20))
			return false;
		const float moved = len(q - e.at);
		e.at.x = q.x, e.at.z = q.z;
		e.at.y += (floorAt(e.at) - e.at.y) * fminf(1, dt * 14);
		e.phase += moved * (e.kind == NEUTRO ? 0.016f : e.kind == MACRO ? 0.011f : 0.02f);
		return moved > speed * dt * 0.25f;
	}
	void fly(Enemy& e, V to, float speed, float turn)
	{
		const V d = to - e.at;
		e.vel     = e.vel + (norm(d) * fminf(speed, len(d) * 2.5f) - e.vel) * fminf(1, dt * turn);
		V q       = outOfWalls(e.at + e.vel * dt, kKinds[e.kind].radius);
		q.y       = fmaxf(q.y, floorAt(q) + 60);
		e.at      = q;
	}
	void enemyTick(Enemy& e, size_t index)
	{
		const KindOf& k = kKinds[e.kind];
		e.seen += dt, e.pain = fmaxf(0, e.pain - dt * 3), e.cool -= dt;
		if (e.rise > 0) {
			e.rise = fmaxf(0, e.rise - dt * 1.3f);
			return;
		}
		const V chest = mario + v(0, 90, 0);
		V to          = mario - e.at;
		const float up = to.y;
		to.y           = 0;
		const float d = len(to);
		// what hit it: guns, blades and fists; a stream of water washes it away slowly
		const bool flies = flier(e.kind);
		const float lo = flies ? -k.height * 0.7f : 0, hi = flies ? k.height * 0.7f : k.height;
		const WeaponHits::Taken w = weapons.take(e.id & 0xFFFFFFu, e.at.x, e.at.y, e.at.z, k.radius, lo, hi, dt, now, 1e9f);
		const int drops = sprayed(e.at, k.radius + 18, lo, hi);
		if (w.hit || drops) {
			fighting();
			if (w.hurt > 0) {
				e.hp -= w.hurt, e.pain = 1;
				if (e.hp > 0)
					cry(e, PAIN);
				bleed(e.at + v(0, (lo + hi) * 0.3f, 0), v(w.wayX, 0.2f, w.wayZ), k.radius, k.height, 0.5f, false, e.kind);
				if (e.kind != MACRO && e.kind != STAR)
					e.at = outOfWalls(e.at + v(w.wayX, 0, w.wayZ) * fminf(26, w.hurt * 40) + v(0, 80, 0), k.radius) - v(0, 80, 0);
			}
			e.hp -= drops * 0.03f, e.wet = drops ? 0.4f : e.wet;
			e.awake = true;
			if (e.hp <= 0) {
				kill(e, v(w.wayX, 0.3f, w.wayZ), &w);
				return;
			}
		}
		e.wet = fmaxf(0, e.wet - dt);
		float burning;
		if (!flies && inPool(e.at, &burning) && e.at.y < burning + 10) { // fallen in
			kill(e, v(0, 1, 0)), splash(e.at, 120, 14);
			return;
		}
		// jumped on (the small ones)
		if (e.kind != MACRO && e.kind != STAR && d < k.radius + 45 && up > k.height * 0.6f && up < k.height + 90 && p.velocity.y < 0) {
			SmsVec3 q = p.velocity;
			q.y       = 36;
			player().set_velocity(&q);
			e.hp -= 1.0f, e.pain = 1;
			if (e.hp <= 0) {
				kill(e, v(0, 0.2f, 0), &w);
				return;
			}
		}
		if (!e.awake) {
			if (d < k.wake + 500 * (float)tags.size() && fabsf(up) < 900 && (d < 500 || ((index + (int)(now * 6)) % 4 == 0 && sees(e.at + v(0, 120, 0), chest)))) {
				e.awake = true;
			} else
				return;
		}
		if (e.fight < 0 && (d > 5200 || fabsf(up) > 2600)) { // left behind
			e.awake = false;
			return;
		}
		const float haste = (float)option("speed", 100) / 100.0f * (e.wet > 0 ? 0.5f : 1.0f);
		// kept apart from the others
		for (size_t i = index % 3; i < enemies.size(); i += 3)
			if (i != index && !enemies[i].dead && enemies[i].rise <= 0) {
				V off   = e.at - enemies[i].at;
				off.y   = flies ? off.y : 0;
				const float l = len(off), r = k.radius + kKinds[enemies[i].kind].radius;
				if (l < r && l > 1)
					e.at = e.at + off * (fminf(1, dt * 8) * (r - l) / l);
			}
		switch (e.kind) {
		case ANTIBODY: // it runs at him and binds him
			if (e.doing) {
				e.act += dt * haste;
				e.yaw += wrapped(atan2f(to.x, to.z) - e.yaw) * fminf(1, dt * 5);
				if (e.act > 0.42f && !e.struck) {
					e.struck = true;
					if (d < 170 && fabsf(up) < 170) {
						if (bind()) {
							e.dead = true;
							return;
						}
						hurtMario(e.at);
					}
				}
				if (e.act > 0.95f)
					e.doing = 0, e.cool = frange(0.3f, 0.9f);
			} else if (d < 140 && fabsf(up) < 160 && e.cool <= 0)
				e.doing = 1, e.act = 0, e.struck = false, cry(e, ATTACK);
			else if (d > 100)
				walk(e, mario, k.speed * e.quick * haste, 4);
			break;
		case NEUTRO:
			if (e.doing) { // the leap
				e.act += dt;
				e.at = outOfWalls(e.at + e.vel * dt + v(0, 60, 0), 60) - v(0, 60, 0);
				e.vel.y -= 2600 * dt;
				const float g = floorAt(e.at);
				if (d < 120 && fabsf(up) < 150 && !e.struck)
					e.struck = true, hurtMario(e.at, 1, 16);
				if (e.at.y <= g && e.vel.y < 0) {
					float y;
					e.at.y = g, e.doing = 0, e.cool = frange(1.0f, 2.2f);
					if (inPool(e.at, &y) && g < y)
						kill(e, v(0, 1, 0));
				}
			} else if (d < 560 && d > 160 && e.cool <= 0 && fabsf(up) < 260 && fabsf(wrapped(atan2f(to.x, to.z) - e.yaw)) < 0.5f)
				e.doing = 1, e.act = 0, e.struck = false, e.vel = norm(to) * 1050.0f + v(0, 520 + fmaxf(0, up), 0), cry(e, ATTACK);
			else {
				const float a = e.cool > 0 ? 1.0f : 0.0f; // round him between leaps
				const V side  = v(to.z, 0, -to.x) * ((e.id & 1) ? 1.0f : -1.0f) * a;
				if (!walk(e, e.at + norm(to * (d > 420 || a == 0 ? 1.0f : -0.3f) + side) * 300.0f, k.speed * (a > 0 ? 0.7f : 1.0f) * haste, 6))
					e.yaw += dt * 5;
			}
			break;
		case KILLER: // keeps off, and throws what dissolves
			e.yaw += wrapped(atan2f(to.x, to.z) - e.yaw) * fminf(1, dt * 4);
			if (e.doing) {
				e.act += dt * haste;
				if (e.act > 0.8f && !e.struck) {
					e.struck      = true;
					const V from  = e.at + v(sinf(e.yaw) * 85, 250, cosf(e.yaw) * 85);
					const float t = len(chest - from) / 1300;
					const V lead  = chest + v(p.velocity.x, 0, p.velocity.z) * (30.0f * t * 0.55f);
					throwAt(from, lead, 1300, 46);
					if (e.hp < k.hp * 0.6f || tags.size() >= 2) // (marked: more of it)
						throwAt(from, lead + v(to.z, 0, -to.x) * 0.22f, 1200, 38), throwAt(from, lead - v(to.z, 0, -to.x) * 0.22f, 1200, 38);
				}
				if (e.act > 1.3f)
					e.doing = 0, e.cool = frange(1.3f, 2.6f);
			} else if (e.cool <= 0 && d < 3000 && sees(e.at + v(0, 200, 0), chest))
				e.doing = 1, e.act = 0, e.struck = false, cry(e, ATTACK);
			else {
				const V side    = v(to.z, 0, -to.x) * (sinf((float)now * 0.6f + (float)e.id) > 0 ? 1.0f : -1.0f);
				const float was = e.yaw;
				walk(e, e.at + norm(to * (d > 1300 ? 1.0f : d < 700 ? -1.0f : 0.0f) + side * 0.7f) * 300.0f, k.speed * haste, 9);
				e.yaw = was;
			}
			break;
		case PLATELET:
			e.yaw += wrapped(atan2f(e.doing ? e.vel.x : to.x, e.doing ? e.vel.z : to.z) - e.yaw) * fminf(1, dt * 7);
			if (e.doing) {
				e.act += dt;
				fly(e, e.aim, 1450 * haste, 5);
				if (d < 125 && fabsf(e.at.y - chest.y) < 130 && !e.struck)
					e.struck = true, hurtMario(e.at);
				if (e.act > 1.1f || e.struck || len(e.aim - e.at) < 110)
					e.doing = 0, e.cool = frange(1.4f, 3.0f);
			} else {
				const float a = (float)now * 0.9f * ((e.id & 1) ? 1.0f : -1.0f) + (float)e.id * 2.1f;
				fly(e, mario + v(sinf(a) * 620, 380 + 70 * sinf((float)now * 2 + (float)e.id), cosf(a) * 620), k.speed * haste, 3);
				if (e.cool <= 0 && d < 1100 && sees(e.at, chest))
					e.doing = 1, e.act = 0, e.struck = false, e.aim = chest + norm(chest - e.at) * 260.0f, cry(e, ATTACK);
			}
			break;
		case STAR:
			if (e.doing) { // it looks at him (a thin ray), then burns where it looks
				e.act += dt * haste;
				if (e.act < 0.95f)
					e.aim = e.aim + (chest - e.aim) * fminf(1, dt * 7);
				else if (e.act < 1.5f) {
					e.aim         = e.aim + (chest - e.aim) * fminf(1, dt * 0.9f);
					const V way   = norm(e.aim - e.at), off = chest - e.at;
					const float l = dot(off, way);
					if (l > 0 && len(off - way * l) < 85 && sees(e.at, chest))
						hurtMario(e.at);
				} else
					e.doing = 0, e.cool = frange(1.6f, 2.8f);
				e.vel = e.vel * (1 - fminf(1, dt * 4));
			} else {
				const float a = (float)now * 0.35f + (float)e.id * 1.9f;
				fly(e, mario + v(sinf(a) * 1050, 520, cosf(a) * 1050), k.speed * haste * 1.6f, 1.6f);
				if (e.cool <= 0 && d < 2600 && sees(e.at, chest))
					e.doing = 1, e.act = 0, e.aim = chest, cry(e, ATTACK);
			}
			break;
		case MACRO:
			if (e.doing == 1) { // both arms down: the ground heaves in a ring
				e.act += dt * haste;
				if (e.act > 0.85f && !e.struck) {
					e.struck = true;
					Wave q   = {e.at + v(sinf(e.yaw) * 150, 15, cosf(e.yaw) * 150), 40, 900, 1000, false};
					waves.push_back(q);
					cry(e.at, "barexp", 2, 4000, 1.0f, 0.6f), splash(q.at, 110, 14);
					if (d < 290 && fabsf(up) < 200)
						hurtMario(e.at, 2, 22);
				}
				if (e.act > 1.7f)
					e.doing = 0, e.cool = frange(1.0f, 2.0f);
			} else if (e.doing == 2) { // it brings up what it ate
				e.act += dt * haste;
				e.yaw += wrapped(atan2f(to.x, to.z) - e.yaw) * fminf(1, dt * 3);
				if (e.act > 0.6f && (int)((e.act - 0.6f) / 0.16f) != (int)((e.act - dt * haste - 0.6f) / 0.16f) && e.act < 1.5f)
					throwAt(e.at + v(sinf(e.yaw) * 120, 170, cosf(e.yaw) * 120), mario + v(frange(-190, 190), 0, frange(-190, 190)), 1000, 52, true);
				if (e.act > 1.9f)
					e.doing = 0, e.cool = frange(1.4f, 2.6f);
			} else if (e.doing == 3) { // its mouth wide: he is drawn in; what is marked with antibodies tastes best
				e.act += dt * haste;
				e.yaw += wrapped(atan2f(to.x, to.z) - e.yaw) * fminf(1, dt * 2);
				if (e.act > 0.45f && !e.struck && d < 900 && fabsf(up) < 260) {
					if (d > 90)
						drift(norm(to) * -(300.0f + 60.0f * tags.size()));
					if (d < 185)
						e.struck = true, tags.clear(), hurtMario(e.at, 2, 34), bleed(chest, norm(to), 40, 80, 1, false);
				}
				if (e.act > 2.1f || (e.struck && e.act > 0.9f))
					e.doing = 0, e.cool = frange(1.6f, 2.8f);
			} else {
				walk(e, mario, k.speed * haste * (e.hp < k.hp * 0.4f || tags.size() >= 2 ? 1.8f : 1.0f), 2.2f);
				if (e.cool <= 0 && d < 330 && fabsf(up) < 220)
					e.doing = 1, e.act = 0, e.struck = false, cry(e, ATTACK);
				else if (e.cool <= 0 && d < 1900 && d > 380 && sees(e.at + v(0, 200, 0), chest))
					e.doing = d < 850 && frand() < 0.5f ? 3 : 2, e.act = 0, e.struck = false, cry(e, ATTACK);
			}
			break;
		}
	}
	void throwAt(V from, V to, float speed, float size, bool falls = false, int what = 0)
	{
		Ball b;
		b.at = from, b.life = 5, b.size = size, b.falls = falls, b.what = what;
		const V d = to - from;
		if (falls) {
			const float t = clampf(len(d) / speed, 0.5f, 2.0f);
			b.vel         = v(d.x / t, d.y / t + 0.5f * 1400 * t, d.z / t);
		} else
			b.vel = norm(d) * speed;
		balls.push_back(b);
		cry(from, "slop", 1, 3400, 0.6f, what ? 1.7f : size > 60 ? 1.1f : 1.4f);
	}

	// ---------------------------------------------------------------- bound: antibodies on him. Each slows him and marks him; a jump shakes one off
	bool inAir = false;
	bool bind()
	{
		if (!option("tags", 1) || tags.size() >= 4 || p.invincible || now - hurtAt < 0.9)
			return false;
		Tag t = {frange(0, 2 * kPi), frange(28, 78), 9};
		tags.push_back(t), hurtAt = now - 0.5, fighting();
		cry(mario, "skepch claw", 3, 1000, 1, 1.3f);
		if (tags.size() == 1 && now > messageTill)
			say("IT HOLDS ON TO YOU. JUMP TO SHAKE IT OFF", 3);
		else if (tags.size() == 4 && now > messageTill)
			say("YOU ARE MARKED", 3);
		return true;
	}
	void tagsTick()
	{
		const bool landed = inAir && p.on_ground;
		inAir             = !p.on_ground;
		if (landed && !tags.empty()) {
			const V q = mario + v(sinf(tags.back().a) * 40, tags.back().y, cosf(tags.back().a) * 40);
			bleed(q, v(0, 0.5f, 0), 30, 50, 0.8f, true, ANTIBODY), cry(mario, "slop", 2, 1000, 0.7f, 1.4f), tags.pop_back();
		}
		for (size_t i = 0; i < tags.size();)
			if ((tags[i].till -= dt) <= 0) // it has had its fill
				tags.erase(tags.begin() + (long)i), now - hurtAt > 0.9 ? hurtMario(mario, 1, 0) : (void)0;
			else
				i++;
		const float most = 32.0f * (1 - 0.14f * (float)tags.size());
		if (!tags.empty() && p.on_ground && p.forward_speed > most)
			player().set_forward_speed(most);
	}
	// he is carried `by` a second: a current, the breath, a macrophage
	void drift(V by)
	{
		V q = mario + by * dt;
		const V o = outOfWalls(q + v(0, 60, 0), 45);
		q.x = o.x, q.z = o.z;
		if (p.on_ground) {
			const float g = floorAt(q);
			if (fabsf(g - mario.y) > 60) // (not over an edge)
				return;
			q.y = g;
		}
		const SmsVec3 a = s3(q);
		player().set_position(&a), mario = q;
	}

	void drawEnemy(const Enemy& e)
	{
		const KindOf& k = kKinds[e.kind];
		const float d   = len(e.at - mario);
		if (!caught && (d > 7000 || offScreen(e.at + v(0, k.height * 0.5f, 0), k.height * 0.8f + 60) || (d > 600 && hidden(e, k.height))))
			return;
		if (!caught) {
			light = d < 520 && fullOnes < (enemies.size() > 9 && !mother.state ? 1 : 2) ? 0 : d < 1500 && lightOnes < 7 ? 1 : 2;
			(light == 0 ? fullOnes : lightOnes)++;
		}
		const float t = (float)now, down = ease(e.rise) * (k.height + 40), flinch = 0.35f * e.pain, breath = sinf(t * 2.4f + (float)e.id);
		const V at    = e.at - v(0, down, 0);
		if (e.kind == ANTIBODY) { // a Y on two legs, its arms up and open till it strikes
			const float w = sinf(e.phase), bob = fabsf(cosf(e.phase)) * 6, hit = limp || !e.doing ? 0 : e.act < 0.42f ? -0.25f * ease(e.act / 0.3f) + 1.25f * ease((e.act - 0.3f) / 0.12f) : 1 - ease((e.act - 0.55f) / 0.35f);
			const M body = frameOf(at + v(0, bob, 0), e.yaw, (limp ? 0 : e.awake ? 0.16f : 0.03f) + 0.3f * hit - flinch, 0.10f * w + 0.05f * breath, 1.06f);
			put(yTrunk, body);
			for (int side = 0; side < 2; side++) {
				const float q = side ? -1.0f : 1.0f, jig = 0.16f * sinf(t * 3.3f + e.id + side * 2);
				const M u = body * frameOf(v(q * 29, 170, 0), 0, limp ? -0.2f : -1.45f * hit - 0.1f + jig, q * (limp ? 0.5f : 2.45f - 2.1f * fmaxf(0, hit) + 0.12f * breath), 1.1f);
				put(yArm, u, side), put(yClaw, u * frameOf(v(0, -36, 0), 0, -0.25f - 0.3f * hit, q * (0.35f - 0.7f * fmaxf(0, hit)), 1.05f), side);
				const float l = w * q * 0.7f;
				const M th = frameOf(at + v(0, bob, 0), e.yaw, 0, 0, 1.06f) * frameOf(v(q * 9, 82, 0), 0, -l * (e.awake ? 1.0f : 0.1f), q * 0.08f);
				put(yThigh, th, side), put(yShin, th * frameOf(v(0, -41, 0), 0, fmaxf(0, cosf(e.phase) * q) * 0.9f + 0.1f, 0), side);
			}
		} else if (e.kind == KILLER) {
			const float up = e.doing ? ease(e.act / 0.7f) - ease((e.act - 0.8f) / 0.2f) : 0;
			const M body = frameOf(at + v(0, 10 * breath, 0), e.yaw, 0.05f * breath - flinch - 0.18f * up, 0.05f * sinf(t * 1.7f + e.id), 1.06f + 0.05f * up);
			put(kBody, body);
			for (int i = 0; i < 6; i++) {
				const float a = i * kPi / 3 + kPi / 6, c = sinf(e.phase * 0.9f + i * 2.1f) * (e.awake ? 0.45f : 0.1f);
				const bool front = i == 0 || i == 5;
				put(kTent, body * frameOf(v(28 * sinf(a), 120, 28 * cosf(a)), a, limp ? 0.1f : -0.22f - 0.25f * c - (front ? 1.9f * up : 0), 0.12f * sinf(t * 2.2f + i), 1.0f + 0.05f * c));
			}
		} else if (e.kind == NEUTRO) {
			const float w = sinf(e.phase), air = e.doing ? clampf(e.vel.y / -700, -0.5f, 0.5f) : 0;
			const M body  = frameOf(at + v(0, fabsf(w) * 10, 0), e.yaw, air + 0.06f * cosf(e.phase * 2) - flinch, 0.05f * w, 1.1f);
			put(nBody, body);
			put(nHead, body * frameOf(v(0, 108, 76), 0.15f * sinf(t * 2 + e.id), 0.12f - air + (e.doing ? -0.35f : 0.07f * breath), 0));
			for (int l = 0; l < 4; l++) {
				const float q = l & 1 ? -1.0f : 1.0f, z = l < 2 ? 38.0f : -38.0f, ph = e.phase + (l == 0 || l == 3 ? 0 : kPi) + (l < 2 ? 0 : 0.5f);
				put(nLeg, body * frameOf(v(q * 17, 84, z), 0, e.doing ? (l < 2 ? -1.2f : 1.0f) : 0.75f * sinf(ph) * (e.awake ? 1.0f : 0.1f), 0));
			}
		} else if (e.kind == PLATELET) {
			const float turn = t * (e.doing ? 22.0f : 7.0f) + e.id;
			const V look     = norm(mario + v(0, 90, 0) - e.at);
			const M lie      = frameOf(at + v(0, 14 * sinf(t * 5 + e.id), 0), e.yaw, e.doing ? 0.5f : 0.22f + 0.05f * breath, clampf(-e.vel.x * cosf(e.yaw) + e.vel.z * sinf(e.yaw), -500, 500) / 900, 1.2f);
			put(pDisc, lie * frameOf(v(0, 0, 0), limp ? 0 : turn));
			put(pEye, frameOf(v(lie.m[0][3], lie.m[1][3], lie.m[2][3]), atan2f(look.x, look.z), -asinf(clampf(look.y, -1, 1)), 0, 1.2f + 0.15f * e.pain));
		} else if (e.kind == STAR) {
			const V look  = norm((e.doing ? e.aim : mario + v(0, 90, 0)) - e.at);
			const float s = 1.2f + 0.1f * e.pain, turn = t * (e.doing && e.act > 0.95f ? 5.0f : 0.7f) + e.id;
			const M core  = frameOf(at, atan2f(look.x, look.z), -asinf(clampf(look.y, -1, 1)), 0, s);
			put(sCore, core);
			for (int i = 0; i < 5; i++)
				put(sRay, core * frameOf(v(0, 0, 0), 0, 0.12f * sinf(t * 2.6f + i * 1.3f) + (e.doing ? 0.35f * ease(e.act / 0.9f) : 0), (limp ? (float)e.id : turn) + i * 2 * kPi / 5));
		} else {
			const float w = sinf(e.phase), suck = e.doing == 3 ? ease(e.act / 0.4f) - ease((e.act - 1.7f) / 0.4f) : 0;
			const float arms = e.doing == 1 ? (e.act < 0.75f ? -2.6f * ease(e.act / 0.75f) : -2.6f + 3.2f * ease((e.act - 0.75f) / 0.12f) - 0.6f * ease((e.act - 1.1f) / 0.6f)) : e.doing == 2 ? -0.7f : -0.25f + 0.1f * breath - 1.2f * suck;
			const float lean = e.doing == 1 ? (e.act < 0.75f ? -0.2f * ease(e.act / 0.75f) : -0.2f + 0.6f * ease((e.act - 0.75f) / 0.12f) - 0.4f * ease((e.act - 1.1f) / 0.6f)) : e.doing == 2 ? -0.18f : 0.04f + 0.16f * suck;
			M body = frameOf(at + v(0, 6 * fabsf(w), 0), e.yaw, lean - flinch * 0.3f, 0.07f * w, 1.12f);
			const float fat = 1 + 0.03f * breath + (e.doing == 2 ? 0.07f * sinf(t * 30) : 0) + 0.10f * suck;
			for (int i = 0; i < 3; i++)
				body.m[i][0] *= fat, body.m[i][1] *= 2 - fat;
			put(mBody, body);
			for (int s = 0; s < 2; s++) {
				const float q = s ? -1.0f : 1.0f;
				put(mArm, body * frameOf(v(q * 92, 206, 0), 0, limp ? -0.1f : arms + 0.35f * w * q * (e.doing ? 0.0f : 1.0f), q * (limp ? 0.7f : 0.36f)), s);
				put(mLeg, frameOf(at, e.yaw, 0, 0, 1.12f) * frameOf(v(q * 50, 88, 0), 0, -0.5f * w * q, 0), s);
			}
		}
	}

	// ---------------------------------------------------------------- the feelers and the blisters in the walls
	void handTick(size_t i)
	{
		const HandAt& h = kHands[i];
		Hand& q         = hands[i];
		const V at = v(h.x, h.y, h.z), n = v(h.nx, h.ny, h.nz), chest = mario + v(0, 90, 0), to = chest - at;
		const float d = len(to);
		q.phase += dt, q.cool -= dt;
		if (q.away > 0) { // shot off: another one after a while
			q.away -= dt, q.out = 0, q.held = 0;
			return;
		}
		if (d > 2600) {
			q.out = fmaxf(0, q.out - dt);
			return;
		}
		const float want = d < 1500 ? 1.0f : 0.0f;
		q.out += clampf(want - q.out, -dt * 1.5f, dt * (1.2f + 0.8f * (float)(i % 3)));
		const float s = 2.2f;
		if (h.blister) { // it swells as he comes by, and bursts
			q.tip = at + n * (30 * q.out);
			const WeaponHits::Taken w = weapons.take(0x800000u + (unsigned)i, q.tip.x, q.tip.y - 40, q.tip.z, 45, 0, 90, dt, now, 1e9f);
			q.held = d < 330 ? q.held + dt : fmaxf(0, q.held - dt * 0.5f);
			if (w.hurt > 0 || q.held > 0.85f) {
				splash(q.tip, 95, 18), q.away = 25, cry(q.tip, "slop", 2, 2200, 0.9f, 1.1f);
				if (w.hurt <= 0 && d < 300)
					hurtMario(at);
			}
			return;
		}
		// the feeler's way: waving about, or after him when he is in reach
		const float side = dot(norm(to), n);
		const bool after = d < 620 && side > 0.12f && q.cool <= 0;
		const float reach = 96 * s;
		V goal            = at + n * (reach * 0.72f) + v(sinf(q.phase * 1.7f + i) * 60, sinf(q.phase * 2.3f + i * 2) * 70 - 20, cosf(q.phase * 1.5f + i) * 60);
		if (after)
			goal = at + norm(to) * fminf(d, reach);
		q.tip = q.tip + (goal - q.tip) * fminf(1, dt * (after ? 5.0f : 2.5f));
		if (len(q.tip - at) > reach)
			q.tip = at + norm(q.tip - at) * reach;
		const WeaponHits::Taken w = weapons.take(0x800000u + (unsigned)i, q.tip.x, q.tip.y - 40, q.tip.z, 40, 0, 80, dt, now, 1e9f);
		if (w.hurt > 0 || sprayed(q.tip, 45, -45, 45) > 3) {
			bleed(q.tip, n, 30, 40, 0.7f, true);
			q.away = 25, q.held = 0;
			cry(q.tip, "slop", 1, 2000, 0.7f);
			return;
		}
		if (q.held > 0) { // it has him: drawn to the wall till he jumps away, shoots it or it tires
			q.held -= dt, q.hurt -= dt;
			SmsVec3 pull = {p.velocity.x * 0.35f + (at.x - mario.x) * 0.012f, p.velocity.y, p.velocity.z * 0.35f + (at.z - mario.z) * 0.012f};
			player().set_velocity(&pull);
			player().set_forward_speed(p.forward_speed * 0.35f);
			if (q.hurt <= 0)
				hurtMario(at, 1, 0), q.hurt = 1.3f;
			if (!p.on_ground || d > reach + 60 || q.held <= 0)
				q.held = 0, q.cool = 2.5f;
		} else if (after && len(q.tip - chest) < 62 && p.on_ground)
			q.held = 2.6f, q.hurt = 0.5f, cry(q.tip, "skepch", 2, 2000, 1);
	}
	void drawHand(size_t i)
	{
		const HandAt& h = kHands[i];
		const Hand& q   = hands[i];
		const V at = v(h.x, h.y, h.z), n = v(h.nx, h.ny, h.nz);
		const float d = len(at - mario);
		if (q.out <= 0.02f || q.away > 0 || d > 3200 || offScreen(at, 220))
			return;
		light = d < 420 && handOnes++ < 3 ? 0 : d < 1000 ? 1 : 2;
		if (h.blister) {
			const float s = 1.9f + 1.0f * ease(q.held / 0.85f) + 0.1f * sinf((float)now * (6 + 20 * q.held) + i);
			put(vSac, axes(at + n * (18 * ease(q.out)), norm(cross(v(0, 1, 0), n)), cross(n, norm(cross(v(0, 1, 0), n))), n, s));
			if (q.held > 0.05f)
				glow(at + n * 40, 130 * q.held + 40, 220, 235, 80, (uint8_t)(170 * clampf(q.held, 0, 1)));
			return;
		}
		const float s = 2.2f, l0 = 34 * s, l1 = 56 * s; // two bones to the tip, the elbow up
		const V root  = at - n * ((1 - ease(q.out)) * 230 + 12);
		V way         = q.tip - n * ((1 - ease(q.out)) * 230) - root;
		const float l = clampf(len(way), 30, (l0 + l1) * 0.985f);
		way           = norm(way);
		const float c = clampf((l0 * l0 + l * l - l1 * l1) / (2 * l0 * l), -1, 1), r = l0 * sqrtf(1 - c * c);
		V bend        = v(0, 1, 0) + n * 0.4f;
		bend          = norm(bend - way * dot(bend, way));
		const V elbow = root + way * (l0 * c) + bend * r, tip = root + way * l;
		put(vRoot, limb(root, elbow - root, bend, s));
		put(vTip, limb(elbow, tip - elbow, bend * -1.0f, s));
	}

	// ---------------------------------------------------------------- the ways that shut: rings of muscle
	static bool isValve(int i) { return i == D_VALVE1 || i == D_VALVE2; }
	bool valveOpen(int i) const { return fmod(now + (i == D_VALVE2 ? 1.7 : 0.0), 3.6) < 2.1; }
	bool doorShut(int i) const
	{
		if (fight >= 0 && (kFights[fight].shut & (1u << i)))
			return true;
		if (kept.doors & (1u << i))
			return false;
		switch (i) {
		case D_MITRAL: case D_GLOTTIS: case D_VESTI: return false; // only while a fight is on
		case D_VALVE1: case D_VALVE2: return !valveOpen(i);
		case D_CARINA: return (kept.nerves & 7) != 7;
		}
		return true;
	}
	void doorsTick()
	{
		for (int i = 0; i < DOORS; i++) {
			const DoorAt& k  = kDoors[i];
			const bool shut  = doorShut(i);
			const float was  = doorUp[i];
			doorUp[i]        = clampf(doorUp[i] + (shut ? -dt * 3.0f : dt * (isValve(i) ? 3.0f : 0.8f)), 0, 1);
			if (was > 0 && doorUp[i] <= 0)
				cry(v(k.x, k.y, k.z), isValve(i) ? "hoof" : "bdcls", isValve(i) ? 0 : 2, isValve(i) ? 1800 : 5000, 0.9f, 0.7f);
			if (was <= 0 && doorUp[i] > 0)
				cry(v(k.x, k.y, k.z), isValve(i) ? "skepch" : "bdopn", isValve(i) ? 0 : 2, isValve(i) ? 1500 : 5000, 0.8f, 0.6f);
			const float a = k.yaw * kPi / 180;
			if (hasBodies()) {
				if (!doorBody[i]) {
					const float w = k.width / 2 + 60, h = k.height + 120, t = 45;
					const V c[8] = {v(-w, -80, -t), v(w, -80, -t), v(w, h, -t), v(-w, h, -t), v(-w, -80, t), v(w, -80, t), v(w, h, t), v(-w, h, t)};
					const int f[12][3] = {{4, 5, 6}, {4, 6, 7}, {1, 0, 3}, {1, 3, 2}, {5, 1, 2}, {5, 2, 6}, {0, 4, 7}, {0, 7, 3}, {7, 6, 2}, {7, 2, 3}, {0, 1, 5}, {0, 5, 4}};
					SmsVec3 q[36];
					for (int j = 0; j < 36; j++)
						q[j] = s3(c[f[j / 3][j % 3]]);
					doorBody[i] = bodies->create(handle(), q, 12, 0);
				}
				if (doorBody[i]) {
					// (never shut on him: it would hold him inside itself; he is put out of its way first, see below)
					const V m       = mario - v(k.x, k.y, k.z);
					const float off = m.x * sinf(a) + m.z * cosf(a), side = m.x * cosf(a) - m.z * sinf(a);
					const bool in   = fabsf(off) < 100 && fabsf(side) < k.width * 0.6f && m.y > -60 && m.y < k.height;
					if (in && doorUp[i] < 0.75f) {
						const float way = off < 0 ? -1.0f : 1.0f;
						const V q       = mario + v(sinf(a), 0, cosf(a)) * (way * 135 - off);
						const SmsVec3 b = {q.x, mario.y, q.z};
						if (isValve(i))
							hurtMario(v(k.x, k.y, k.z) - v(sinf(a), 0, cosf(a)) * way * 60.0f, 1, 10);
						player().set_position(&b), mario = v(b);
					}
					if (doorUp[i] < 0.75f)
						bodies->place(doorBody[i], frameOf(v(k.x, k.y, k.z), a).m);
					else
						bodies->hide(doorBody[i]);
				}
			}
		}
	}
	void drawDoors()
	{
		for (int i = 0; i < DOORS; i++) {
			const DoorAt& k = kDoors[i];
			const V mid     = v(k.x, k.y + k.height * 0.47f, k.z);
			const float d   = len(mid - mario);
			if (d > 6500 || offScreen(mid, k.width))
				continue;
			light         = d > 2600 ? 2 : 1;
			const float a = k.yaw * kPi / 180, s = fmaxf(k.width, k.height) / 900, open = ease(doorUp[i]), beat = 14 * pulse();
			for (int j = 0; j < 10; j++) {
				const float w = j * kPi / 5 + 0.25f * open, r = 455 * s * open + beat * (0.3f + open);
				const V out   = v(-sinf(w) * cosf(a), cosf(w), sinf(w) * sinf(a));
				put(tFold, frameOf(mid + out * r, a, 0, w, s));
			}
			if (i == D_CARINA && doorUp[i] < 1) // the three nerves that want stinging
				for (int j = 0; j < 3; j++) {
					const float w = (j - 1) * 0.8f;
					const V c     = mid + v(cosf(a) * sinf(w), 0, 0) * 230.0f + v(0, 60 + 90 * cosf(w), 0) - v(sinf(a), 0, cosf(a)) * 110.0f;
					const bool on = (kept.nerves & (1u << j)) != 0;
					put(tNerve, frameOf(c, (float)now + j, 0, 0, 0.6f)), glow(c, 130, 255, on ? 230 : 90, on ? 120 : 60, on ? 220 : 60);
				}
		}
	}

	// ---------------------------------------------------------------- weapons, water, red cells, nerves
	void itemsTick()
	{
		static const char* const kGot[] = {"SUBMACHINE GUN", "SHOTGUN", "RIFLE", "BAZOOKA", "", "", ""};
		const size_t n = sizeof kItems / sizeof kItems[0];
		itemBack.resize(n, 0);
		for (size_t i = 0; i < n; i++) {
			const ItemAt& k = kItems[i];
			if (gone(i))
				continue;
			const V at = v(k.x, k.y, k.z), d = mario + v(0, 60, 0) - at;
			const float reach = k.kind < I_AMMO ? 260 : 120; // a weapon or a nerve is taken from beside it
			if (d.x * d.x + d.z * d.z > reach * reach || fabsf(d.y) > 260)
				continue;
			if (k.kind == I_AMMO) {
				if (p.water >= p.max_water)
					continue;
				player().set_water((int)fminf((float)p.max_water, (float)p.water + (float)p.max_water * 0.5f)), itemBack[i] = now + 40;
			} else if (k.kind == I_HEALTH) {
				if (p.health >= p.max_health)
					continue;
				player().set_health(p.health + 2 > p.max_health ? p.max_health : p.health + 2), itemBack[i] = now + 60;
			} else if (k.kind >= I_NERVE1 && k.kind <= I_NERVE3) {
				kept.nerves |= 1u << (k.kind - I_NERVE1);
				const int left = 3 - ((int)(kept.nerves & 1) + (int)(kept.nerves >> 1 & 1) + (int)(kept.nerves >> 2 & 1));
				say(left == 2 ? "THE LUNG TWITCHES. TWO NERVES LEFT" : left == 1 ? "THE LUNG SHAKES. ONE NERVE LEFT" : "IT COUGHS! THE WINDPIPE IS OPEN", 4), splash(at, 160, 26);
				coughTill = now + (left ? 1.2 : 3.5), cry(mario, left ? "bgact" : "bospn", 3, 1000, 1.2f, 0.55f);
				ambush(at, k.kind - I_NERVE1);
			} else {
				kept.weapons |= 1u << k.kind;
				say(kGot[k.kind]), player().set_water(p.max_water);
				if (k.kind == I_SMG)
					startFight(F_STOMACH);
			}
			cry(mario, k.kind < I_NERVE1 ? "wpnup" : k.kind < I_AMMO ? "getpow" : "itemup", 2, 1000, 0.8f);
			if (k.kind >= I_NERVE1 && k.kind < I_AMMO)
				cry(mario, "telept", 3, 1000, 1, 0.6f);
			for (int s = 0; s < 10; s++)
				spark(at, v(frange(-1, 1), frange(0, 1.4f), frange(-1, 1)) * 260.0f, 0.5f, 26, 255, 210, 120);
		}
	}
	bool gone(size_t i) const
	{
		const int k = kItems[i].kind;
		if (k < I_NERVE1)
			return (kept.weapons & (1u << k)) != 0;
		if (k <= I_NERVE3)
			return (kept.nerves & (1u << (k - I_NERVE1))) != 0;
		return i < itemBack.size() && itemBack[i] > now;
	}
	void ambush(V at, int which) // a nerve stung wakes something
	{
		const int kinds[3][5] = {{ANTIBODY, PLATELET, ANTIBODY, PLATELET, KILLER}, {NEUTRO, PLATELET, NEUTRO, PLATELET, ANTIBODY}, {PLATELET, STAR, ANTIBODY, PLATELET, ANTIBODY}};
		for (int i = 0; i < 5; i++) {
			const float a = i * 2 * kPi / 5;
			SpawnAt s     = {kinds[which][i], at.x + sinf(a) * 300, at.y - 160, at.z + cosf(a) * 300, 0};
			s.y           = floorAt(v(s.x, at.y, s.z));
			if (!flier(s.kind) && s.y < at.y - 400)
				s.kind = PLATELET, s.y = at.y;
			spawn(s, -1, true).awake = true;
		}
	}
	void drawItems()
	{
		const float t = (float)now;
		for (size_t i = 0; i < sizeof kItems / sizeof kItems[0]; i++) {
			const ItemAt& k = kItems[i];
			const V at      = v(k.x, k.y + 10 * sinf(t * 2.2f + i), k.z);
			const float d = len(at - mario);
			if (gone(i) || d > 4000 || offScreen(at, 120))
				continue;
			light = d > 900 ? 1 : 0;
			if (k.kind <= I_BAZOOKA) { // (their own frame: y ahead, z up)
				static const float kSize[4] = {165, 125, 125, 130};
				const M f = frameOf(at, t * 1.4f, -kPi / 2, 0, kSize[k.kind]);
				if (gun[k.kind])
					api().models->draw(gun[k.kind], SMS_FRAME_WORLD, 0, f.m);
				if (k.kind == I_SHOTGUN && gun[4])
					api().models->draw(gun[4], SMS_FRAME_WORLD, 0, f.m);
				glow(at, 190, 255, 120, 40, 120);
			} else if (k.kind == I_AMMO)
				put(tDrop, frameOf(at, t * 1.6f, 0, 0.12f, 1.6f)), glow(at, 80, 90, 190, 255, 110);
			else if (k.kind == I_HEALTH) {
				const float beat = 1 + 0.10f * powf(fmaxf(0, sinf(t * 5)), 6);
				put(tRed, frameOf(at, t * 1.6f, 0.3f, 0, 1.5f * beat)), glow(at, 80, 255, 40, 40, 110);
			} else {
				put(tNerve, frameOf(at, t * 0.9f, 0.3f * sinf(t), 0, 1.5f + 0.15f * sinf(t * 7))), glow(at, 260, 255, 220, 110, (uint8_t)(150 + 80 * sinf(t * 7)));
			}
		}
	}

	// ---------------------------------------------------------------- the fights
	int left(int f) const
	{
		int n = 0;
		for (size_t i = 0; i < enemies.size(); i++)
			n += !enemies[i].dead && enemies[i].fight == f;
		return n;
	}
	void startFight(int f)
	{
		if (fight >= 0 || (kept.fights & (1u << f)))
			return;
		fight = f, wave = 0, waveAt = now + 1.0;
		static const char* const kSaid[FIGHTS] = {"THE BODY HAS NOTICED YOU", "THE HEART SPEEDS UP", "THE THROAT SWELLS SHUT", "THE MOTHER CELL"};
		say(kSaid[f], 4);
		if (f == F_NOSE)
			mother = Mother(), mother.state = 1, mother.hp = mother.most = 70.0f * (float)option("toughness", 100) / 100.0f, voices.say(now, "bossit", 0, 100, 3, 1.3f, 0.8f, 0);
	}
	// the last ones of a fight, out of his sight for long, fallen or stuck somewhere: up out of the ground before him
	void bringBack(const FightAt& k)
	{
		const int n = left(fight);
		for (size_t i = 0; i < enemies.size(); i++) {
			Enemy& e = enemies[i];
			if (e.dead || e.fight != fight || e.rise > 0)
				continue;
			const bool flies = flier(e.kind), fell = (e.at.y < mario.y - 1400 || e.at.y < -6400);
			if (!fell && (n > 4 || ((i + (size_t)(now * 6)) % 3 == 0 && sees(mario + v(0, 90, 0), e.at + v(0, flies ? 0 : 90, 0)) && len(e.at - mario) < 3000)))
				e.lost = 0;
			else
				e.lost += dt;
			if (e.lost < (fell ? 1.0f : 9.0f))
				continue;
			e.lost      = 0;
			float best  = 1e9f;
			V where     = e.home;
			for (int w = 0; w < k.waves; w++)
				for (int j = 0; j < k.wave[w].count; j++) {
					const V at    = v(k.wave[w].at[j].x, mario.y + 60, k.wave[w].at[j].z);
					const float d = len(at - mario);
					if (d > 450 && d < best && sees(mario + v(0, 90, 0), at + v(0, 60, 0)))
						best = d, where = v(at.x, floorAt(at + v(0, 100, 0)) + 5, at.z);
				}
			e.at = e.home = where + v(0, flies ? 300 : 0, 0), e.vel = v(0, 0, 0), e.doing = 0, e.awake = true;
			if (!flies)
				e.rise = 1;
		}
	}
	void doorHints() // at a shut way: what opens it
	{
		if (now < messageTill + 1.5)
			return;
		for (int i = 0; i < DOORS; i++) {
			const V d = v(kDoors[i].x, 0, kDoors[i].z) - v(mario.x, 0, mario.z);
			if (doorUp[i] > 0 || isValve(i) || len(d) > 520 || fabsf(kDoors[i].y - mario.y) > 700)
				continue;
			if (fight >= 0)
				say("IT IS CLENCHED TILL THEY ARE ALL DEAD", 3);
			else if (i == D_CARDIA)
				say("GO BACK. TAKE THE GUN ON THE BIG ISLE", 3);
			else if (i == D_CARINA)
				say("STING THREE NERVES TO MAKE IT COUGH", 3);
			return;
		}
	}
	void fightsTick()
	{
		if (fight < 0) {
			for (int f = 0; f < FIGHTS; f++) {
				const FightAt& k = kFights[f];
				// (the first starts as he takes the gun; again when a life was lost in it: he has the gun then)
				const float x = mario.x - k.x, z = mario.z - k.z, r = f == F_STOMACH ? 900.0f : k.radius;
				if (!(kept.fights & (1u << f)) && (f != F_STOMACH || (kept.weapons & (1u << I_SMG))) && x * x + z * z < r * r && fabsf(mario.y - k.y) < 900)
					startFight(f);
			}
			return;
		}
		const FightAt& k = kFights[fight];
		if (fight == F_NOSE) {
			if (mother.state < 4)
				return;
		} else {
			if (wave < k.waves && now >= waveAt && left(fight) <= (wave ? 1 : 0)) {
				for (int i = 0; i < k.wave[wave].count; i++)
					spawn(k.wave[wave].at[i], fight, true);
				wave++, waveAt = now + 2.5;
				voices.say(now, "slop", 0, 100, 2, 0.9f, 0.6f);
				if (wave > 1)
					say(wave == k.waves ? "THE LAST OF THEM" : "MORE OF THEM", 2.5f);
			}
			bringBack(k);
			if (wave < k.waves || left(fight))
				return;
		}
		kept.fights |= 1u << fight, kept.doors |= k.open;
		if (fight != F_NOSE)
			say(fight == F_STOMACH ? "THE WAY TO THE GULLET IS OPEN" : fight == F_HEART ? "THE WAY TO THE LUNG IS OPEN" : "THE WAY TO THE NOSE IS OPEN", 4);
		info("fight over: %s", k.name);
		fight = -1;
	}

	// ---------------------------------------------------------------- the body itself: its heart, its breath, its cough
	double beatAt = 0;
	int beats = 0;
	bool racing() const { return fight == F_HEART || fight == F_NOSE; }
	float pulse() const { const float a = (float)(now - beatAt); return a < 0 ? 0 : expf(-a * 8) + (a > 0.27f ? 0.6f * expf(-(a - 0.27f) * 8) : 0); }
	double coughTill = 0;
	bool inLung() const { return fabsf(mario.x - kLungX) < 4000 && fabsf(mario.z - kLungZ) < 3500 && mario.y > kLungY && mario.y < kLungY + 4300; }
	bool inPipe() const { return (mario.x - kWindX) * (mario.x - kWindX) + (mario.z - kWindZ) * (mario.z - kWindZ) < kWindR * kWindR && mario.y > kWindY - 100 && mario.y < kWindTop + 900; }
	float breath() const { return sinf((float)fmod(now, 1000.0) * 2 * kPi / 8); }  // 1 in, -1 out
	bool coughing() const { return (kept.nerves & 7) == 7 && fmod(now, 5.4) < 2.4; }
	void bodyTick()
	{
		if (now - beatAt > (racing() ? 0.72 : 1.15)) {
			beatAt = now, beats++;
			const float d = len(v(kNodeX, kNodeY, kNodeZ) - mario);
			if (option("heartbeat", 100) > 0)
				voices.say(now, "hoof", d, 7000, 0, 1.1f * option("heartbeat", 100) / 100.0f, racing() ? 0.9f : 0.75f, 0);
			if (fight == F_HEART && beats % 5 == 0) { // the whole floor heaves: jump over it
				Wave q = {v(kHeartX, kHeartY + 15, kHeartZ), 200, 1050, 2300, false};
				waves.push_back(q);
			}
		}
		if (!option("currents", 1))
			return;
		// the artery: each beat carries him on
		for (int i = 0; i + 1 < VESSEL; i++) {
			const V a = v(kVessel[i]), b = v(kVessel[i + 1]), q = mario + v(0, 480, 0) - a;
			const V w = b - a;
			const float l = len(w), s = dot(q, w) / (l * l);
			if (i == 5 || i == 6 || i == 7 || s < 0 || s > 1 || len(q - w * s) > 560) // (5, 6, 7: across the heart)
				continue;
			drift(norm(v(w.x, 0, w.z)) * (240 * pulse()));
			break;
		}
		if (inLung() && !p.on_ground && fight < 0) // the breath, felt in the air
			drift(v(0, 0, 1) * (105 * breath()));
		if (inPipe() && coughing() && !p.on_ground) { // the cough takes him up
			const float x = mario.x - kWindX, z = mario.z - kWindZ;
			if (x * x + z * z < 560 * 560 && mario.y < kWindTop + 260 && p.velocity.y < 36) {
				SmsVec3 q = p.velocity;
				q.y       = fminf(36, fmaxf(p.velocity.y, 0) + 200 * dt + 3);
				player().set_velocity(&q);
			}
		}
		if (coughing() != wasCoughing) {
			wasCoughing = coughing();
			if (wasCoughing && inPipe())
				cry(mario, "bgact", 2, 1000, 1, 0.6f);
		}
	}
	bool wasCoughing = false;
	enum { VESSEL = sizeof kVessel / sizeof kVessel[0] };
	void drawBody()
	{
		const float t = (float)fmod(now, 1000.0);
		// red cells on their way through the vessels and the heart
		for (int i = 0; i < 26; i++) {
			const float s = fmodf(t * 0.16f + 0.05f * pulse() + i * (float)(VESSEL - 1) / 26, (float)(VESSEL - 1));
			const int k   = (int)s;
			const V a = v(kVessel[k]), b = v(kVessel[k + 1]), w = v(cosf(i * 2.4f), sinf(i * 3.7f), sinf(i * 2.4f)) * (k == 6 ? 620.0f : 190.0f);
			const V at = a + (b - a) * (s - k) + w + v(0, 40 * sinf(t + i), 0);
			if (len(at - mario) > 3600 || offScreen(at, 120))
				continue;
			light = len(at - mario) < 900 ? 1 : 2;
			put(tRed, frameOf(at, t * 0.7f + i, t * 0.9f + i * 2, 0, 2.6f));
		}
		// the breath and the cough, seen
		if (inLung())
			for (int i = 0; i < 46; i++) {
				const float b = breath(), u = fmodf(i * 0.137f + 9 + 1.35f * -cosf(t * 2 * kPi / 8) * 0.5f + 0.1f * sinf(i * 9.1f), 1);
				const V at    = v(mario.x + sinf(i * 2.4f) * (200 + i * 37 % 1100), mario.y + 60 + (i * 97 % 700), mario.z + (u - 0.5f) * 2600);
				beam(at, at + v(0, 0, 70 + 130 * fabsf(b)), 5, 220, 235, 255, (uint8_t)(120 * fabsf(b) * sinf(u * kPi)));
			}
		if (inPipe() && coughing())
			for (int i = 0; i < 54; i++) {
				const float u = fmodf(t * 1.1f + i * 0.0731f, 1), a = i * 2.4f, r = 120 + i * 37 % 420;
				const V at    = v(kWindX + r * sinf(a), mario.y - 1100 + 2600 * u, kWindZ + r * cosf(a));
				beam(at, at + v(0, 260, 0), 9, 255, 245, 225, (uint8_t)(120 * sinf(u * kPi)));
			}
		// what glows, with the heart
		for (size_t i = 0; i < sizeof kGlows / sizeof kGlows[0]; i++) {
			const GlowAt& g = kGlows[i];
			const V at      = v(g.x, g.y, g.z);
			if (len(at - mario) > 5500 || offScreen(at, 300))
				continue;
			const float k = 0.65f + 0.35f * pulse() + 0.05f * sinf(t * 2 + i);
			glow(at, 300 * g.size * k, (uint8_t)(255 * g.r), (uint8_t)(255 * g.g), (uint8_t)(255 * g.b), (uint8_t)(170 * k));
		}
		// motes in the air about him, always the same ones going round
		for (int i = 0; i < 60; i++) {
			const float a = i * 2.399f, r = 200 + (i * 137 % 1300), h = fmodf(t * (18 + i % 5 * 9) + i * 71, 900);
			const V at    = v(floorf(mario.x / 600) * 600 + sinf(a) * r + 40 * sinf(t + i), mario.y - 150 + h, floorf(mario.z / 600) * 600 + cosf(a) * r + 40 * cosf(t * 0.8f + i));
			glow(at, 5.0f + i % 3 * 3, 255, 200, 170, (uint8_t)(100 * sinf(h / 900 * kPi)));
		}
	}
	void drawPools()
	{
		if (!fluid)
			return;
		pool.clear();
		const float t = (float)fmod(now, 1000.0);
		for (int i = 0; i < POOLS; i++) {
			const PoolAt& l = kPools[i];
			const float Y   = poolY[i];
			if (Y < l.bottom || mario.y < l.bottom - 700 || mario.y > Y + 4600)
				continue;
			const float x0 = l.round ? l.a - l.c : l.a, x1 = l.round ? l.a + l.c : l.c, z0 = l.round ? l.b - l.c : l.b, z1 = l.round ? l.b + l.c : l.d;
			if (mario.x < x0 - 2600 || mario.x > x1 + 2600 || mario.z < z0 - 2600 || mario.z > z1 + 2600)
				continue;
			const float S = i == P_REFLUX ? 190.0f : 330.0f;
			const int nx = (int)((x1 - x0) / S) + 1, nz = (int)((z1 - z0) / S) + 1;
			for (int a = 0; a < nx; a++)
				for (int b = 0; b < nz; b++) {
					const float mx = x0 + (a + 0.5f) * S - l.a, mz = z0 + (b + 0.5f) * S - l.b;
					if (l.round && mx * mx + mz * mz > (l.c + S) * (l.c + S))
						continue;
					SmsTexCorner q[4];
					for (int k = 0; k < 4; k++) {
						const float x = x0 + (a + (k == 1 || k == 2)) * S, z = z0 + (b + (k >= 2)) * S, w = sinf(x * 0.006f + t * 1.9f) * cosf(z * 0.0051f - t * 1.4f), g = 0.78f + 0.22f * w;
						q[k] = corner(v(x, Y + (l.slime ? 9 : 13) * w, z), x / 420 + 0.05f * sinf(t * 0.7f + z * 0.004f), z / 420 + t * 0.03f, (uint8_t)((l.slime ? 150 : 205) * g), (uint8_t)((l.slime ? 200 : 235) * g), (uint8_t)((l.slime ? 74 : 40) * g), 255);
					}
					const int f[6] = {0, 2, 1, 0, 3, 2};
					for (int k = 0; k < 6; k++)
						pool.push_back(q[f[k]]);
				}
			for (int k = 0; k < 22; k++) { // bubbles that come up and break near him
				const float a = floorf(t * 0.6f + k * 0.31f) * 12.9f + k * 7.7f, q = fmodf(t * 0.6f + k * 0.31f, 1);
				const V at    = v(mario.x + 1700 * sinf(a * 3.1f), Y, mario.z + 1700 * cosf(a * 5.3f));
				float y;
				if (!inPool(at + v(0, 5, 0), &y) || y != Y)
					continue;
				glow(at + v(0, 10 + 70 * q, 0), 26 + 60 * q, l.slime ? 150 : 225, 240, l.slime ? 90 : 60, (uint8_t)(170 * sinf(q * kPi)));
			}
		}
		if (!pool.empty())
			api().models->draw_textured(pool.data(), (int)pool.size(), fluid, SMS_BLEND_SOLID);
	}
	std::vector<SmsTexCorner> pool;

	// ---------------------------------------------------------------- the mother cell
	enum { kMotherSize = 11 };
	V motherAt() const
	{
		const float r = mother.state == 1 ? ease(mother.t / 5) : mother.state == 3 ? 1 - ease((mother.t - 1.5f) / 4) : 1;
		return v(kBossX + 260 * sinf((float)now * 0.35f), kBossY - 2300 + 2700 * r + 60 * sinf((float)now * 1.1f), kBossZ);
	}
	void motherTick()
	{
		Mother& j = mother;
		if (!j.state || j.state == 4)
			return;
		j.t += dt, j.pain = fmaxf(0, j.pain - dt * 4);
		const V base = motherAt(), chest = mario + v(0, 90, 0);
		j.yaw += wrapped(atan2f(mario.x - base.x, mario.z - base.z) - j.yaw) * fminf(1, dt * 1.2f);
		if (j.state == 1) {
			if (j.t > 5)
				j.state = 2, j.t = 0, voices.say(now, "cacsit", 0, 100, 3, 1.2f, 0.75f, 0);
			return;
		}
		if (j.state == 3) {
			if ((int)(j.t * 7) != (int)((j.t - dt) * 7)) {
				const V q = base + v(frange(-420, 420), frange(200, 1900), frange(-300, 300));
				splash(q, 220, 10), bleed(q, v(0, 0.4f, 0), 200, 200, 1.6f, true), voices.say(now, "barexp", 0, 100, 2, 0.9f, frange(0.6f, 0.9f));
			}
			if (j.t > 5.5f) {
				j.state = 4;
				for (size_t i = 0; i < enemies.size(); i++)
					if (!enemies[i].dead)
						kill(enemies[i], v(0, 0.3f, 0));
				sneezeAt = now + 3.6, say("AAAH...", 1.3f);
			}
			return;
		}
		// hit: head and breast, a tall body before them
		const WeaponHits::Taken w = weapons.take(0xFFFFF0u, base.x, base.y, base.z, 430, 300, 2300, dt, now, 1e9f);
		const int drops = sprayed(base, 430, 300, 2300);
		if (w.hurt > 0 || drops) {
			j.hp -= w.hurt + drops * 0.02f, j.pain = 1;
			if (w.hurt > 0 && now > motherCried)
				motherCried = now + frange(3.5f, 6.0f), voices.say(now, "bospn cacdth", 0, 100, 2, 0.8f, 0.7f);
			if (w.hurt > 0)
				bleed(base + v(0, 1100 + frange(-300, 500), 0) + norm(mario - base) * 330.0f, norm(mario - base), 120, 150, 0.8f, false, STAR);
			if (j.hp <= 0) {
				j.state = 3, j.t = 0, balls.clear(), circles.clear(), waves.clear();
				say("", 0), voices.say(now, "bosdth", 0, 100, 3, 1.4f, 0.7f, 0);
				return;
			}
		}
		const float rage = 1 - clampf(j.hp / j.most, 0, 1); // 0 whole .. 1
		j.cool -= dt * (1 + rage * 0.7f), j.adds -= dt;
		if (j.adds <= 0 && rage > 0.25f && left(F_NOSE) < 6) {
			for (int i = 0, n = 3 + (int)(rage * 4); i < n; i++) {
				const float a = 2 * kPi * i / n + (float)now;
				SpawnAt s     = {i % 3 == 2 ? (rage > 0.6f ? NEUTRO : PLATELET) : ANTIBODY, kPitX + 1300 * sinf(a), kPitY, kPitZ + 1300 * cosf(a), 0};
				s.y           = floorAt(v(s.x, s.y + 60, s.z));
				spawn(s, F_NOSE, true);
			}
			j.adds = 19;
		}
		if (j.sweep >= 0) { // its gaze drawn across the floor: jump over it
			j.sweep += dt / 2.6f;
			if (j.sweep >= 1)
				j.sweep = -1, j.cool = 1.2f;
			else {
				V a, b;
				sweepLine(a, b);
				const V q     = mario - a, l = norm(v(b.x - a.x, 0, b.z - a.z));
				const float s = q.x * l.x + q.z * l.z, off = fabsf(q.x * l.z - q.z * l.x);
				if (s > 0 && s < 6000 && off < 70 && mario.y < kPitY + 95)
					hurtMario(base);
			}
			return;
		}
		if (j.volley > 0 && j.cool <= 0) { // young antibodies from its mouth, one after another
			const V from = base + v(0, 1270, 0) + norm(chest - base) * 560.0f;
			throwAt(from, chest + v(p.velocity.x, 0, p.velocity.z) * 14.0f + v(frange(-1, 1), 0, frange(-1, 1)) * (j.volley % 2 ? 260.0f : 30.0f), 1500, 62, false, 1);
			j.volley--, j.cool = j.volley ? 0.26f : 1.6f;
			return;
		}
		if (j.cool > 0)
			return;
		const int most = rage > 0.35f ? 4 : 2;
		int next       = (int)(frand() * most);
		if (next == j.act)
			next = (next + 1) % most;
		j.act = next;
		if (next == 0)
			j.volley = 5 + (int)(rage * 6), j.cool = 0.4f, voices.say(now, "manatk", 0, 100, 2, 1.1f, 0.6f);
		else if (next == 1) { // a hand brought down where he stands
			Circle c = {v(mario.x, floorAt(mario) + 12, mario.z), 420, 0, 1.25f - 0.3f * rage, 0};
			circles.push_back(c);
			j.cool = 1.5f;
		} else if (next == 2)
			j.sweep = 0, voices.say(now, "vilatk", 0, 100, 2, 1.1f, 0.55f);
		else { // from above
			for (int i = 0; i < 9 + (int)(rage * 8); i++) {
				const float a = frange(0, 2 * kPi), r = i < 3 ? frange(0, 320) : frange(300, 1900);
				V at          = v(mario.x + r * sinf(a), kPitY + 12, mario.z + r * cosf(a));
				const V o     = at - v(kPitX, at.y, kPitZ);
				if (len(o) > kPitR - 250)
					at = v(kPitX, at.y, kPitZ) + norm(o) * (kPitR - 250);
				Circle c = {at, 210, -0.12f * i, 1.2f, 1};
				circles.push_back(c);
			}
			j.cool = 3.0f;
		}
	}
	void sweepLine(V& a, V& b) const
	{
		const V base = motherAt();
		const float t = ease(mother.sweep), dir = (mother.volley & 1) ? -1.0f : 1.0f, ang = 0 + dir * (-0.75f + 1.5f * t);
		a = v(base.x, kPitY + 14, base.z), b = a + v(sinf(ang), 0, cosf(ang)) * 6000.0f;
	}
	void drawMother()
	{
		const Mother& j = mother;
		if (!j.state || j.state == 4)
			return;
		light         = 0;
		const float t = (float)now, s = kMotherSize, shake = j.state == 3 ? 0.06f * sinf(t * 40) : 0;
		const V at    = motherAt();
		const M body  = frameOf(at + v(0, 900, 0), j.yaw + shake, 0.10f + 0.03f * sinf(t * 0.9f) - 0.05f * j.pain, 0.04f * sinf(t * 0.7f), s);
		put(bBody, body);
		const V eyeAt = through(body, v(6, 86, 32)), look = norm(mario + v(0, 90, 0) - eyeAt);
		put(bEye, frameOf(eyeAt, atan2f(look.x, look.z) * 0.6f + j.yaw * 0.4f, -asinf(clampf(look.y, -1, 1)) * 0.7f, 0.3f * sinf(t * 0.5f), s * (1 + 0.05f * j.pain)));
		for (int h = 0; h < 2; h++) { // each arm to its hand's place: down on a circle, or held out
			const float q = h ? -1.0f : 1.0f;
			const V sh    = through(body, v(q * 46, 72, 2));
			V tip         = through(body, v(q * 92, 34 + 6 * sinf(t + h * 2), 60));
			for (size_t c = 0; c < circles.size(); c++)
				if (circles[c].what == 0 && (int)(circles[c].at.x > at.x ? (cosf(j.yaw) > 0 ? 0 : 1) : (cosf(j.yaw) > 0 ? 1 : 0)) == h) {
					const float k = circles[c].t / circles[c].till;
					const V over  = circles[c].at + v(0, 1500, 0);
					tip           = k < 0.8f ? tip + (over - tip) * ease(k / 0.8f) : over + (circles[c].at + v(0, 60, 0) - over) * ease((k - 0.8f) / 0.2f);
				}
			V way         = tip - sh;
			const float l = len(way), k = fmaxf(1.0f, l / (90.0f * s * 1.25f)), l0 = 34 * s * 1.25f * k, l1 = 60 * s * 1.25f * k; // (they lengthen)
			way           = norm(way);
			const float c = clampf((l0 * l0 + l * l - l1 * l1) / (2 * l0 * fmaxf(l, 1)), -1, 1), r = l0 * sqrtf(1 - c * c);
			V bend        = v(cosf(j.yaw) * q, 0.5f, -sinf(j.yaw) * q);
			bend          = norm(bend - way * dot(bend, way));
			const V el    = sh + way * (l0 * c) + bend * r;
			put(bArm, limb(sh, el - sh, bend, s * 1.25f * k), h);
			put(bHand, limb(el, tip - el, v(sinf(j.yaw), 0.3f, cosf(j.yaw)), s * 1.25f * k), h);
		}
		const V heart = through(body, v(0, 58, 12));
		glow(heart, 620, 190, 90, 255, (uint8_t)(120 + 60 * sinf(t * 4)));
		if (j.sweep >= 0) {
			V a, b;
			sweepLine(a, b);
			beam(through(body, v(6, 86, 50)), a + (b - a) * 0.10f, 60, 225, 160, 255, 230);
			for (int i = 0; i < 3; i++)
				beam(a + (b - a) * 0.10f + v(0, 10.0f + i * 22, 0), b * 0.9f + a * 0.1f + v(0, 10.0f + i * 22, 0), 80 - i * 20.0f, 205, 90, 255, 200);
		}
	}

	// ---------------------------------------------------------------- the end: it sneezes
	double sneezeAt = 0;
	bool sneezed = false;
	void sneezeTick()
	{
		if (mother.state != 4)
			return;
		if (!sneezed) {
			if (now > sneezeAt - 1.9 && now - dt <= sneezeAt - 1.9)
				say("AAAAAH...", 1.7f), cry(mario, "bossit", 3, 1000, 0.8f, 1.4f);
			if (now > sneezeAt)
				sneezed = true, shineTill = now + 5, say("CHOO!", 2.2f), cry(mario, "bosdth", 3, 1000, 1.5f, 1.25f), coughTill = now + 1.2;
			return;
		}
		if (now < sneezeAt + 0.9) { // everything goes for the light, he too (as far as the floor goes)
			const V o = mario - v(kPitX, mario.y, kPitZ - 500);
			if (len(o) > 200 && option("currents", 1))
				drift(norm(o) * -900.0f);
			for (int i = 0; i < 5; i++)
				spark(v(kPitX + frange(-1500, 1500), kPitY + frange(50, 1500), kPitZ + 1800), v(frange(-200, 200), frange(200, 700), -3400), 1.3f, frange(20, 60), 190, 235, 90);
		} else if (now < sneezeAt + 5 && now - dt < sneezeAt + 2.6 && now >= sneezeAt + 2.6)
			say("BLESS YOU", 4);
	}

	// ---------------------------------------------------------------- light: soft pictures added to what is behind
	std::vector<SmsTexCorner> glows, marks;
	V eye = v(0, 0, 0), right = v(1, 0, 0), upward = v(0, 1, 0);
	static SmsTexCorner corner(V q, float u, float w, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
	{
		SmsTexCorner c = {q.x, q.y, q.z, u, w, r, g, b, a};
		return c;
	}
	static void quad(std::vector<SmsTexCorner>& o, V a, V b, V c, V d, uint8_t r, uint8_t g, uint8_t bl, uint8_t al)
	{
		const SmsTexCorner q[4] = {corner(a, 0, 0, r, g, bl, al), corner(b, 1, 0, r, g, bl, al), corner(c, 1, 1, r, g, bl, al), corner(d, 0, 1, r, g, bl, al)};
		const int k[6]          = {0, 1, 2, 0, 2, 3};
		for (int i = 0; i < 6; i++)
			o.push_back(q[k[i]]);
	}
	void glow(V at, float r, uint8_t cr, uint8_t cg, uint8_t cb, uint8_t a)
	{
		const V x = right * r, y = upward * r;
		quad(glows, at - x + y, at + x + y, at + x - y, at - x - y, cr, cg, cb, a);
	}
	void beam(V a, V b, float w, uint8_t cr, uint8_t cg, uint8_t cb, uint8_t al)
	{
		const V side = norm(cross(b - a, eye - a)) * w;
		// the round picture's middle drawn out along it
		const SmsTexCorner q[4] = {corner(a - side, 0.5f, 0, cr, cg, cb, al), corner(b - side, 0.5f, 0, cr, cg, cb, al), corner(b + side, 0.5f, 1, cr, cg, cb, al), corner(a + side, 0.5f, 1, cr, cg, cb, al)};
		const int k[6]          = {0, 1, 2, 0, 2, 3};
		for (int i = 0; i < 6; i++)
			glows.push_back(q[k[i]]);
	}
	void effectsTick()
	{
		for (size_t i = 0; i < sparks.size();) {
			Spark& s = sparks[i];
			s.life -= dt, s.at = s.at + s.vel * dt, s.vel = s.vel * (1 - fminf(1, dt * 1.5f)) - v(0, 350 * dt, 0);
			if (s.life <= 0)
				sparks[i] = sparks.back(), sparks.pop_back();
			else
				i++;
		}
		const V chest = mario + v(0, 85, 0);
		for (size_t i = 0; i < balls.size();) {
			Ball& b     = balls[i];
			const V was = b.at;
			b.life -= dt;
			if (b.falls)
				b.vel.y -= 1400 * dt;
			b.at = b.at + b.vel * dt;
			const SmsVec3 q = s3(was), r = s3(b.at);
			SmsVec3 h;
			bool done = b.life <= 0;
			if (len(b.at - chest) < b.size + 62)
				done = true, b.what && bind() ? (void)0 : hurtMario(was);
			else if (game().ray && game().ray(&q, &r, &h))
				done = true, b.at = v(h);
			if (done) {
				splash(b.at, b.size, 8);
				if (b.falls && len(b.at - mario) < 130)
					hurtMario(b.at);
				balls[i] = balls.back(), balls.pop_back();
			} else
				i++;
		}
		for (size_t i = 0; i < waves.size();) {
			Wave& q       = waves[i];
			q.r += q.speed * dt;
			const float x = mario.x - q.at.x, z = mario.z - q.at.z, d = sqrtf(x * x + z * z);
			if (!q.struck && fabsf(d - q.r) < 60 && mario.y - q.at.y < 70 && mario.y - q.at.y > -80)
				q.struck = true, hurtMario(q.at);
			if (q.r > q.most)
				waves[i] = waves.back(), waves.pop_back();
			else
				i++;
		}
		for (size_t i = 0; i < circles.size();) {
			Circle& c = circles[i];
			c.t += dt;
			if (c.t >= c.till) {
				const float x = mario.x - c.at.x, z = mario.z - c.at.z;
				if (x * x + z * z < c.r * c.r && fabsf(mario.y - c.at.y) < 260)
					hurtMario(c.at, c.what ? 1 : 2, 22);
				splash(c.at + v(0, 40, 0), c.r * 0.6f, 18), cry(c.at, "barexp slop", 2, 5000, 1, 0.75f);
				if (!c.what) {
					Wave q = {c.at, c.r * 0.6f, 1100, 1500, false};
					waves.push_back(q);
				}
				circles[i] = circles.back(), circles.pop_back();
			} else
				i++;
		}
	}
	void drawEffects()
	{
		const float t = (float)now;
		for (size_t i = 0; i < sparks.size(); i++) {
			const Spark& s = sparks[i];
			glow(s.at, s.size * (0.4f + 0.6f * s.life / s.most), s.r, s.g, s.b, (uint8_t)(230 * s.life / s.most));
		}
		for (size_t i = 0; i < balls.size(); i++) {
			const Ball& b = balls[i];
			if (b.what) {
				light = 1;
				const float a = atan2f(b.vel.x, b.vel.z);
				put(yTrunk, frameOf(b.at, a, t * 9 + i, 0, b.size / 62) * frameOf(v(0, -120, 0)));
				for (int s = 0; s < 2; s++)
					put(yClaw, frameOf(b.at, a, t * 9 + i, 0, b.size / 62) * frameOf(v(0, -120, 0)) * frameOf(v(s ? -29.0f : 29.0f, 170, 0), 0, 0, s ? -2.4f : 2.4f, 1.1f), s);
				glow(b.at, b.size * 1.9f, 255, 190, 90, 110);
				continue;
			}
			glow(b.at, b.size * 1.7f, 150, 225, 40, 220), glow(b.at, b.size * 0.9f, 240, 255, 150, 255);
			for (int k = 1; k < 6; k++)
				glow(b.at - b.vel * (0.018f * k), b.size * (1.4f - 0.2f * k), 130, 210, 30, (uint8_t)(150 - 24 * k));
		}
		for (size_t i = 0; i < enemies.size(); i++) {
			const Enemy& e = enemies[i];
			if (e.dead || e.rise > 0)
				continue;
			if (e.kind == KILLER && e.doing && e.act < 0.85f) // what it is about to throw
				glow(e.at + v(sinf(e.yaw) * 85, 250, cosf(e.yaw) * 85), 90 * ease(e.act / 0.8f), 170, 235, 50, 230);
			if (e.kind == STAR && e.doing) {
				const V away = e.at + norm(e.aim - e.at) * 3500.0f;
				SmsVec3 q = s3(e.at), r = s3(away), h;
				const V end  = game().ray && game().ray(&q, &r, &h) ? v(h) : away;
				if (e.act < 0.95f)
					beam(e.at, end, 7, 200, 80, 255, (uint8_t)(90 + 60 * sinf(t * 40)));
				else
					beam(e.at, end, 60, 190, 90, 255, 235), beam(e.at, end, 24, 245, 220, 255, 255), glow(end, 170, 190, 90, 255, 230);
			}
		}
		for (size_t i = 0; i < waves.size(); i++) {
			const Wave& q = waves[i];
			const int n   = 40;
			for (int k = 0; k < n; k++) {
				const float a = 2 * kPi * k / n;
				glow(q.at + v(sinf(a) * q.r, 34, cosf(a) * q.r), 34 + q.r * 0.07f, 255, 150, 140, (uint8_t)(210 * (1 - q.r / q.most * 0.7f)));
			}
		}
		for (size_t i = 0; i < circles.size(); i++) {
			const Circle& c = circles[i];
			if (c.t < 0)
				continue;
			const float k = c.t / c.till, r = c.r * 1.1f, a = t * 1.5f;
			const V x = v(cosf(a), 0, sinf(a)) * r, z = v(-sinf(a), 0, cosf(a)) * r;
			quad(marks, c.at - x - z, c.at + x - z, c.at + x + z, c.at - x + z, 225, (uint8_t)(70 + 120 * k), 235, (uint8_t)(120 + 130 * k));
			if (c.what)
				glow(c.at + v(0, 2600 * (1 - k) * (1 - k) + 50, 0), 110, 170, 235, 50, 240);
		}
	}

	// ---------------------------------------------------------------- the whole
	void reset(bool all)
	{
		if (all)
			memset(&kept, 0, sizeof kept);
		dropBodies(), enemies.clear(), balls.clear(), circles.clear(), waves.clear(), sparks.clear(), itemBack.clear(), tags.clear();
		voices.clear(), fightTill = 0, motherCried = 0, gurgleAt = 0;
		hands.assign(sizeof kHands / sizeof kHands[0], Hand());
		for (size_t i = 0; i < hands.size(); i++)
			hands[i].phase = i * 0.7f, hands[i].tip = v(kHands[i].x, kHands[i].y, kHands[i].z);
		fight = -1, wave = 0, mother = Mother(), shineTill = 0, sneezed = false, hurtAt = burntAt = -100, message.clear(), weapons.clear();
		safe = v(0, 0, 0), refluxOn = false, coughTill = 0, beatAt = now, inAir = false;
		for (int i = 0; i < POOLS; i++)
			poolY[i] = kPools[i].y;
		poolY[P_REFLUX] = kPools[P_REFLUX].bottom - 50;
		for (int i = 0; i < DOORS; i++)
			doorUp[i] = doorShut(i) ? 0.0f : 1.0f;
	}
	// The 100th coin: the game brings out the level's 100-coin Shine there, and crashes in a level with none (as this one).
	// It does so only as the count goes from under 100 to 100 or more by a coin, so the last one before is counted for it.
	int coinsSeen = 0;
	void passHundred()
	{
		const int n = here ? game().coins() : 0, gain = n > coinsSeen && n - coinsSeen <= 10 ? n - coinsSeen : 1; // (more than one: the game's coin multiplier)
		if (here && n < 100 && n + gain >= 100)
			game().flag_set(0x40002, 100);
		coinsSeen = n;
	}
	void tick()
	{
		now           = core().time();
		const float d = clock < 0 ? 0 : (float)(now - clock);
		clock         = now;
		dt            = d > 0.1f ? 0.1f : d;
		memset(&p, 0, sizeof p);
		p.size = sizeof p;
		player().get(&p);
		if (!p.valid)
			return;
		mario = v(p.position);
		if (!here) {
			if (looked || looks > 90)
				return;
			looks++;
			if (!game().find_object || !game().find_object("Foreign Body"))
				return;
			here = looked = true;
			if (!haveMeshes)
				loadMeshes();
			if (!voices.api)
				voices.load(&api(), handle()), music.api = &api(), music.mod = handle(), quietEvent = core().event_id("brutal-mario.quiet");
			reset(!died), sawWait = died ? 0 : 5;
			info("Foreign Body: here (%s)", died ? "again, from the last place reached" : "from the start");
			place = died && kept.check, died = false;
			for (size_t i = 0; i < sizeof kRoam / sizeof kRoam[0]; i++) // those that wait about: none of what is behind him
				if (kRoam[i].after >= kept.check)
					spawn(kRoam[i], -1, false);
			shine = game().find_object("Body Shine");
			if (!place)
				say("SOMETHING FOREIGN WAS SWALLOWED", 5);
		}
		if (place && started) {
			place            = false;
			const CheckAt& c = kChecks[kept.check];
			const SmsVec3 at = {c.x, c.y, c.z};
			player().set_position(&at);
			if (player().set_yaw)
				player().set_yaw(c.yaw);
			mario = v(at);
		}
		poolsTick();
		if (started && p.health > 0) {
			for (int i = kept.check + 1; i < CHECKS; i++) {
				const V c = v(kChecks[i].x, kChecks[i].y, kChecks[i].z) - mario;
				if (c.x * c.x + c.z * c.z < 560 * 560 && fabsf(c.y) < 300 && (i != C_WIND || (kept.nerves & 7) == 7))
					kept.check = i, info("place %d", i);
			}
			bodyTick(), burnTick(), tagsTick(), itemsTick(), fightsTick(), doorHints();
		}
		for (size_t i = 0; i < enemies.size(); i++)
			if (!enemies[i].dead)
				enemyTick(enemies[i], i);
		bodiesTick();
		voicesTick();
		for (size_t i = 0; i < enemies.size();)
			if (enemies[i].dead)
				enemies.erase(enemies.begin() + (long)i);
			else
				i++;
		for (size_t i = 0; i < hands.size(); i++)
			handTick(i);
		doorsTick(), motherTick(), sneezeTick(), effectsTick();
		if (sneezed && shine && now < shineTill && game().object_set_position) { // the Shine, in the light
			const SmsVec3 at = {kPitX, kPitY + 230, kPitZ - 500};
			game().object_set_position(shine, &at);
		}
		if (onlyEvent) { // FLUDD Weapons carries only what was found
			struct Only {
				uint32_t size, mask;
			} o = {sizeof(Only), 0};
			static const uint32_t kBits[4] = {1u << 2, 1u << 10, 1u << 1, 1u << 3}; // its numbers: SMG 2, Shotgun 10, Rifle 1, Bazooka 3
			for (int i = 0; i < 4; i++)
				if (kept.weapons & (1u << i))
					o.mask |= kBits[i];
			// the Chainsaw (9): always, from the start and after a lost life; told of a moment after the rest at the
			// level's start, as just found, so FLUDD Weapons puts it in his hands
			if (sawWait <= 0)
				o.mask |= 1u << 9;
			else if (started)
				sawWait--;
			core().emit(handle(), onlyEvent, &o, sizeof o);
		}
	}
	void burnTick() // acid and slime
	{
		float y;
		bool slime      = false;
		const bool over = inPool(mario, &y, &slime);
		if (over && mario.y < y + 30 && now - burntAt > 1.0) { // hurt, and back on the last ground he stood on
			burntAt = now, hurtAt = now;
			for (int s = 0; s < 24; s++)
				spark(mario, v(frange(-1, 1), frange(0.3f, 1.6f), frange(-1, 1)) * 330.0f, 0.7f, 26, slime ? 130 : 220, 230, 50);
			cry(mario, "slop", 3, 1000, 1, 0.8f);
			if (player().hurt)
				player().hurt(slime ? 1 : option("acid_hurt", 2));
			tags.clear(); // (it eats them too)
			if (refluxOn && inGullet(mario)) { // it sinks back a good way
				poolY[P_REFLUX] = fmaxf(kPools[P_REFLUX].bottom, fminf(poolY[P_REFLUX], safe.y) - 520);
			} else if (len(safe) > 1 && safe.y < poolY[P_STOMACH] + 60 && inPool(safe, &y) && y == poolY[P_STOMACH])
				safe = dry; // (that islet is under now)
			const SmsVec3 at = s3(safe + v(0, 30, 0)), still = {0, 0, 0};
			if (len(safe) > 1)
				player().set_position(&at), player().set_velocity(&still), mario = v(at);
		} else if (p.on_ground && (!over || mario.y > y + 40) && fabsf(floorAt(mario) - mario.y) < 20) {
			float q;
			bool all = true; // (not right at an edge)
			for (int i = 0; i < 4; i++) {
				const V e = mario + v(i == 0 ? 90.0f : i == 1 ? -90.0f : 0.0f, 0, i == 2 ? 90.0f : i == 3 ? -90.0f : 0.0f);
				all       = all && fabsf(floorAt(e) - mario.y) < 90 && !(inPool(e, &q) && floorAt(e) < q);
			}
			if (all) {
				safe = mario;
				if (mario.y > kPools[P_STOMACH].y + 210 + 40)
					dry = mario;
			}
		}
	}
	V dry = v(0, 0, 0); // the last such place no tide reaches
	void drawTags()
	{
		if (len(eye - mario) < 130) // (his own eyes)
			return;
		light = 1;
		for (size_t i = 0; i < tags.size(); i++) {
			const float a = tags[i].a + p.yaw * kPi / 180, k = 0.42f, w = 0.1f * sinf((float)now * 9 + i * 2);
			const M f = frameOf(mario + v(sinf(a) * 40, tags[i].y - 62, cosf(a) * 40), a + kPi, 0.25f + w, 0.3f * sinf(i * 2.0f), k);
			put(yTrunk, f);
			for (int s = 0; s < 2; s++) {
				const float q = s ? -1.0f : 1.0f;
				const M u     = f * frameOf(v(q * 29, 170, 0), 0, -1.7f + w, q * 0.5f, 1.1f);
				put(yArm, u, s), put(yClaw, u * frameOf(v(0, -36, 0), 0, -0.5f, -q * 0.9f), s);
				put(yThigh, f * frameOf(v(q * 9, 82, 0), 0, -1.2f + w * q, q * 0.4f), s);
			}
		}
	}
	void drawScene(SmsEvDrawScene& e)
	{
		if (!here || !haveMeshes)
			return;
		sceneCamera(e), fullOnes = lightOnes = handOnes = 0;
		std::sort(enemies.begin(), enemies.end(), [this](const Enemy& a, const Enemy& b) { return len(a.at - mario) < len(b.at - mario); }); // the closest finest
		glows.clear(), marks.clear();
		drawPools();
		for (size_t i = 0; i < enemies.size(); i++)
			drawEnemy(enemies[i]);
		drawBodies(), drawTags();
		for (size_t i = 0; i < hands.size(); i++)
			drawHand(i);
		drawDoors(), drawItems(), drawMother(), drawBody(), drawEffects();
		if (!marks.empty())
			api().models->draw_textured(marks.data(), (int)marks.size(), ring, SMS_BLEND_ADD);
		if (!glows.empty())
			api().models->draw_textured(glows.data(), (int)glows.size(), soft, SMS_BLEND_ADD);
	}
	V eye2(V at) const { return v(dot(at - eye, right), dot(at - eye, upward), dot(at - eye, cross(upward, right))); }
	bool offScreen(V at, float r) const // well out of the view (a wide one: 62 degrees each way)
	{
		const V q = eye2(at);
		return q.z < -r || fabsf(q.x) > q.z * 1.9f + r * 2.2f || fabsf(q.y) > q.z * 1.4f + r * 1.8f;
	}
	bool hidden(const Enemy& e, float height) // the walls between: looked for now and then, its head and its middle by turns
	{
		if (now < e.lookAt)
			return now > e.seenTill;
		e.lookAt = now + 0.12f + 0.01f * (e.id % 5), e.high = !e.high;
		if (sees(eye, e.at + v(0, e.kind == PLATELET || e.kind == STAR ? (e.high ? 60 : 0) : height * (e.high ? 0.9f : 0.45f), 0)))
			e.seenTill = now + 0.6;
		return now > e.seenTill;
	}
	int fullOnes = 0, lightOnes = 0, handOnes = 0;
	void sceneCamera(const SmsEvDrawScene& e)
	{
		eye = v(e.eye), right = v(e.view_mtx[0][0], e.view_mtx[0][1], e.view_mtx[0][2]), upward = v(e.view_mtx[1][0], e.view_mtx[1][1], e.view_mtx[1][2]);
	}
	void drawHud()
	{
		if (!here || !p.valid)
			return;
		float w, h;
		draw().canvas(&w, &h);
		if (now < coughTill) // it coughs: all of it shakes, as a flicker of light
			draw().rect(0, 0, w, h, SMS_RGBA(255, 235, 220, (int)(34 + 30 * sinf((float)now * 60))));
		if (now < messageTill && !message.empty()) {
			const float a = clampf((float)(messageTill - now) * 1.5f, 0, 1);
			draw().text(w / 2, h * 0.24f, 24, SMS_RGBA(255, 196, 120, (int)(255 * a)), SMS_TEXT_OUTLINE | SMS_TEXT_CENTER, message.c_str());
		}
		char t[40];
		if (mother.state == 2 || mother.state == 1) {
			const float bw = w * 0.46f, x = (w - bw) / 2, y = h * 0.90f, k = mother.state == 1 ? ease(mother.t / 5) : clampf(mother.hp / mother.most, 0, 1);
			draw().text(w / 2, y - 22, 15, SMS_RGB(230, 200, 255), SMS_TEXT_OUTLINE | SMS_TEXT_CENTER, "THE MOTHER CELL");
			draw().rect(x - 2, y - 2, bw + 4, 14, SMS_RGBA(0, 0, 0, 190));
			draw().rect_gradient(x, y, bw * k, 10, SMS_RGB(190, 90, 255), SMS_RGB(80, 20, 130));
		} else if (fight >= 0) {
			snprintf(t, sizeof t, "%d left", left(fight));
			draw().text(w / 2, h * 0.90f, 16, SMS_RGB(255, 170, 120), SMS_TEXT_OUTLINE | SMS_TEXT_CENTER, t);
		}
		float y = h * 0.30f;
		if (!tags.empty())
			snprintf(t, sizeof t, "BOUND x%d - JUMP", (int)tags.size()), draw().text(16, y, 14, SMS_RGB(255, 190, 70), SMS_TEXT_OUTLINE, t), y += 18;
		if (inLung() && (kept.nerves & 7) != 7)
			snprintf(t, sizeof t, "NERVES %d of 3", (int)(kept.nerves & 1) + (int)(kept.nerves >> 1 & 1) + (int)(kept.nerves >> 2 & 1)), draw().text(16, y, 14, SMS_RGB(190, 210, 255), SMS_TEXT_OUTLINE, t);
	}
	int load() override
	{
		if (!SMS_API_HAS(&api(), models) || !api().models || !api().models->create || !api().models->draw_textured) {
			warn("this game cannot show a mod's own models");
			return 1;
		}
		memset(doorBody, 0, sizeof doorBody), memset(&kept, 0, sizeof kept), memset(&p, 0, sizeof p), memset(poolY, 0, sizeof poolY), memset(doorUp, 0, sizeof doorUp);
		number("toughness", "How tough the enemies are (percent)", 100, 25, 300, 25);
		number("speed", "How fast the enemies are (percent)", 100, 50, 150, 10);
		optionBool("tags", "Antibodies hold on to Mario and slow him", true);
		optionBool("currents", "Blood, breath, cough and sneeze push Mario", true);
		number("reflux", "How fast the acid rises in the gullet (percent)", 100, 25, 200, 25);
		number("acid_hurt", "How much health the acid takes", 2, 0, 8, 1);
		number("bodies", "Enemies' bodies lie this many seconds (0 they burst at once)", 5, 0, 60, 1);
		number("voice_volume", "Enemies' voices, volume (percent)", 130, 0, 200, 10);
		number("voice_most", "Enemies' voices, the most heard at once", 4, 1, 12, 1);
		number("heartbeat", "The heartbeat, volume (percent)", 100, 0, 200, 10);
		optionBool("music", "The body's own music", true);
		number("music_volume", "The body's own music, volume (percent)", 65, 0, 200, 5);
		for (int k = 0; k < 6 && !bodies; k++) { // api->bodies: after models, its place by its magic
			const size_t off = offsetof(SmsApi, models) + (size_t)(k + 1) * sizeof(void*);
			if (api().size < off + sizeof(void*))
				break;
			const SmsBodiesApi* t = *(const SmsBodiesApi* const*)((const char*)&api() + off);
			if (t && t->magic == SMS_BODIES_MAGIC && t->size >= sizeof(SmsBodiesApi))
				bodies = t;
		}
		if (!bodies)
			warn("this game has no api->bodies: the ways that shut do not hold Mario back");
		weapons.api = &api(), weapons.mod = handle();
		onlyEvent = eventId("fludd-weapons.only"), burstEvent = eventId("brutal-mario.burst"), weapons.goopEvent = eventId("fludd-weapons.goop_at");
		on(eventId("fludd-weapons.shot"), [this](SmsEvent& e) {
			if (here && e.data && e.size >= sizeof(WeaponHits::Shot))
				weapons.onShot(*(WeaponHits::Shot*)e.data, core().time()), shotNear();
		});
		on(eventId("fludd-weapons.blast"), [this](SmsEvent& e) {
			if (here && e.data && e.size >= sizeof(WeaponHits::Blast))
				weapons.onBlast(*(WeaponHits::Blast*)e.data, core().time());
		});
		on(SMS_EV_STAGE_LOADED, [this](SmsEvent&) {
			here = looked = started = false, looks = 0, clock = -1, shine = 0;
			enemies.clear(), balls.clear(), sparks.clear(), tags.clear(), music.stop(), dropBodies();
			for (int i = 0; i < DOORS; i++) { // (made again for each stage: a body lasts for one)
				if (doorBody[i] && hasBodies())
					bodies->hide(doorBody[i]);
				doorBody[i] = 0;
			}
		});
		on(SMS_EV_STAGE_START, [this](SmsEvent&) { started = true; });
		on(SMS_EV_PLAYER_DEATH, [this](SmsEvent&) { died = here; });
		on(SMS_EV_TICK, [this](SmsEvent&) { tick(); });
		on(SMS_EV_ITEM_COLLECTED, [this](SmsEvent&) { passHundred(); });
		on<SmsEvDrawScene>(SMS_EV_DRAW_SCENE, [this](SmsEvDrawScene& e) { drawScene(e); });
		on(SMS_EV_DRAW, [this](SmsEvent&) { drawHud(); });
		return 0;
	}
	void number(const char* key, const char* label, int d, int lo, int hi, int step)
	{
		SmsOption o;
		memset(&o, 0, sizeof o);
		o.size = sizeof o, o.key = key, o.label = label, o.type = SMS_OPTION_INT, o.def = (float)d, o.min = (float)lo, o.max = (float)hi, o.step = (float)step;
		config().add_option(handle(), &o);
	}
};
} // namespace

SMS_MOD_CLASS(ForeignBody)

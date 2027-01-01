// A bite torn out of a model of this mod's own (Allebale, Dec 31: hell's enemies are not to burst at once, a shot takes a
// piece out of the model): its triangles cut by a ragged ball, the hole closed with jelly (they are cells), bits of nucleus in it. Included by body.cpp after V and M.
#pragma once

namespace torn {

typedef std::vector<SmsCorner> Corners;

inline V at(const SmsCorner& c) { return v(c.x, c.y, c.z); }
inline float wild(V d, float seed) // about -1 to 1, the same for the same way
{
	return 0.5f * sinf(d.x * 5.1f + seed) * cosf(d.y * 4.3f + seed * 1.7f) + 0.35f * sinf(d.z * 9.7f + d.y * 7.1f + seed * 2.3f) + 0.25f * cosf(d.x * 15.3f - d.z * 13.1f + seed * 3.1f);
}
struct Ball {
	V c;
	float r, seed;
	float edge(V d) const { return r * (1 + 0.20f * wild(d, seed)); } // how far out it goes that way (a unit)
	float out(V p) const // how far outside it (under 0: inside)
	{
		const V d     = p - c;
		const float l = len(d);
		return l < 1e-4f ? -r : l - edge(d * (1 / l));
	}
};

// is a place inside a closed model: lines along x, y and z, two of three
class Inside {
public:
	Inside(const Corners& c, V low, V high) : c(c), low(low)
	{
		for (int a = 0; a < 3; a++) {
			const float w = comp(high, (a + 1) % 3) - comp(low, (a + 1) % 3), h = comp(high, (a + 2) % 3) - comp(low, (a + 2) % 3);
			su[a] = N / fmaxf(w, 1e-3f), sv[a] = N / fmaxf(h, 1e-3f);
		}
		for (size_t i = 0; i + 2 < c.size(); i += 3)
			for (int a = 0; a < 3; a++) {
				float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f;
				for (int k = 0; k < 3; k++) {
					const V p = at(c[i + k]);
					const float x = (comp(p, (a + 1) % 3) - comp(low, (a + 1) % 3)) * su[a], y = (comp(p, (a + 2) % 3) - comp(low, (a + 2) % 3)) * sv[a];
					u0 = fminf(u0, x), u1 = fmaxf(u1, x), v0 = fminf(v0, y), v1 = fmaxf(v1, y);
				}
				for (int x = (int)fmaxf(0, u0); x <= (int)fminf(N - 1, u1); x++)
					for (int y = (int)fmaxf(0, v0); y <= (int)fminf(N - 1, v1); y++)
						cell[a][x][y].push_back((int)i);
			}
	}
	bool has(V p) const
	{
		int votes = 0;
		for (int a = 0; a < 3; a++) {
			const float pu = comp(p, (a + 1) % 3) + 0.0131f, pv = comp(p, (a + 2) % 3) + 0.0077f, pa = comp(p, a);
			const float x = (pu - comp(low, (a + 1) % 3)) * su[a], y = (pv - comp(low, (a + 2) % 3)) * sv[a];
			if (x < 0 || y < 0 || x >= N || y >= N)
				continue;
			const std::vector<int>& l = cell[a][(int)x][(int)y];
			int turns                 = 0;
			for (size_t i = 0; i < l.size(); i++) {
				const V p0 = at(c[l[i]]), p1 = at(c[l[i] + 1]), p2 = at(c[l[i] + 2]);
				const float ax = comp(p0, (a + 1) % 3) - pu, ay = comp(p0, (a + 2) % 3) - pv, bx = comp(p1, (a + 1) % 3) - pu, by = comp(p1, (a + 2) % 3) - pv, cx = comp(p2, (a + 1) % 3) - pu, cy = comp(p2, (a + 2) % 3) - pv;
				const float k0 = bx * cy - by * cx, k1 = cx * ay - cy * ax, k2 = ax * by - ay * bx;
				if (!((k0 > 0 && k1 > 0 && k2 > 0) || (k0 < 0 && k1 < 0 && k2 < 0)))
					continue;
				if ((k0 * comp(p0, a) + k1 * comp(p1, a) + k2 * comp(p2, a)) / (k0 + k1 + k2) > pa)
					turns += k0 > 0 ? 1 : -1;
			}
			votes += turns != 0;
		}
		return votes >= 2;
	}

private:
	enum { N = 24 };
	static float comp(V p, int a) { return a == 0 ? p.x : a == 1 ? p.y : p.z; }
	const Corners& c;
	V low;
	float su[3], sv[3];
	std::vector<int> cell[3][N][N];
};

inline SmsCorner between(const SmsCorner& a, const SmsCorner& b, float t)
{
	SmsCorner o;
	o.x = a.x + (b.x - a.x) * t, o.y = a.y + (b.y - a.y) * t, o.z = a.z + (b.z - a.z) * t;
	o.r = (uint8_t)(a.r + (b.r - a.r) * t), o.g = (uint8_t)(a.g + (b.g - a.g) * t), o.b = (uint8_t)(a.b + (b.b - a.b) * t), o.a = a.a;
	return o;
}
inline SmsCorner bloody(SmsCorner c, float k) // blood on it (0 to 1)
{
	c.r = (uint8_t)(c.r + (150 - c.r) * k), c.g = (uint8_t)(c.g * (1 - k) + 60 * k), c.b = (uint8_t)(c.b * (1 - k) + 90 * k);
	return c;
}

// one triangle: what of it is outside the ball (halved while it is big beside it)
inline void clip(const SmsCorner* t, const Ball& b, int deep, Corners& out)
{
	const V p[3] = {at(t[0]), at(t[1]), at(t[2])};
	const V mid  = (p[0] + p[1] + p[2]) * (1 / 3.0f);
	float longest = 0;
	int e         = 0;
	for (int k = 0; k < 3; k++) {
		const float l = len(p[(k + 1) % 3] - p[k]);
		if (l > longest)
			longest = l, e = k;
	}
	const float away = len(mid - b.c);
	if (away - longest > b.r * 1.7f) {
		out.insert(out.end(), t, t + 3);
		return;
	}
	if (deep < 7 && longest > b.r * 0.24f) {
		const SmsCorner m = between(t[e], t[(e + 1) % 3], 0.5f), a[3] = {t[e], m, t[(e + 2) % 3]}, c[3] = {m, t[(e + 1) % 3], t[(e + 2) % 3]};
		clip(a, b, deep + 1, out), clip(c, b, deep + 1, out);
		return;
	}
	SmsCorner q[4];
	int n = 0;
	const float f[3] = {b.out(p[0]), b.out(p[1]), b.out(p[2])};
	for (int k = 0; k < 3; k++) {
		const int j = (k + 1) % 3;
		if (f[k] >= 0)
			q[n++] = bloody(t[k], 0.85f * clampf(1 - f[k] / (b.r * 0.32f), 0, 1));
		if ((f[k] >= 0) != (f[j] >= 0))
			q[n++] = bloody(between(t[k], t[j], f[k] / (f[k] - f[j])), 0.9f);
	}
	for (int k = 2; k < n; k++)
		out.push_back(q[0]), out.push_back(q[k - 1]), out.push_back(q[k]);
}

// a ball's triangles, finer three times over
inline const std::vector<V>& roundOnes(int fine, std::vector<int>*& which) // `which`: each corner's number (the same place, the same)
{
	static std::vector<V> many[5];
	static std::vector<int> numbers[5];
	std::vector<V>& t   = many[fine];
	std::vector<int>& w = numbers[fine];
	which = &w;
	if (!t.empty())
		return t;
	const V o[6] = {v(1, 0, 0), v(-1, 0, 0), v(0, 1, 0), v(0, -1, 0), v(0, 0, 1), v(0, 0, -1)};
	for (int i = 0; i < 8; i++) {
		V a = o[i & 1], b = o[2 + (i >> 1 & 1)], c = o[4 + (i >> 2 & 1)];
		if (dot(cross(b - a, c - a), a + b + c) < 0)
			std::swap(b, c);
		t.push_back(a), t.push_back(b), t.push_back(c);
	}
	for (int k = 0; k < fine; k++) {
		std::vector<V> n;
		for (size_t i = 0; i < t.size(); i += 3) {
			const V a = t[i], b = t[i + 1], c = t[i + 2], ab = norm(a + b), bc = norm(b + c), ca = norm(c + a);
			const V q[12] = {a, ab, ca, ab, b, bc, ca, bc, c, ab, bc, ca};
			n.insert(n.end(), q, q + 12);
		}
		t.swap(n);
	}
	std::map<long long, int> known;
	for (size_t i = 0; i < t.size(); i++) {
		const long long q = (long long)lroundf((t[i].x + 1) * 4000) << 40 | (long long)lroundf((t[i].y + 1) * 4000) << 20 | (long long)lroundf((t[i].z + 1) * 4000);
		w.push_back(known.insert(std::make_pair(q, (int)known.size())).first->second);
	}
	return t;
}

// The bite: true when the ball took anything of it.
inline bool bite(Corners& c, const Ball& b)
{
	V low = v(1e9f, 1e9f, 1e9f), high = v(-1e9f, -1e9f, -1e9f);
	bool near_ = false;
	float volume = 0;
	for (size_t i = 0; i < c.size(); i++) {
		const V p = at(c[i]);
		low = v(fminf(low.x, p.x), fminf(low.y, p.y), fminf(low.z, p.z)), high = v(fmaxf(high.x, p.x), fmaxf(high.y, p.y), fmaxf(high.z, p.z));
	}
	const float R = b.r * 1.35f;
	if (c.empty() || b.c.x + R < low.x || b.c.y + R < low.y || b.c.z + R < low.z || b.c.x - R > high.x || b.c.y - R > high.y || b.c.z - R > high.z)
		return false;
	for (size_t i = 0; i + 2 < c.size(); i += 3)
		volume += dot(at(c[i]) - low, cross(at(c[i + 1]) - low, at(c[i + 2]) - low));
	const V box = v(b.r * 1.5f, b.r * 1.5f, b.r * 1.5f); // (asked only about places in and just round the ball)
	const Inside in(c, b.c - box, b.c + box);
	Corners out;
	out.reserve(c.size() + 6000);
	for (size_t i = 0; i + 2 < c.size(); i += 3) {
		const size_t was = out.size();
		clip(&c[i], b, 0, out);
		near_ |= out.size() != was + 3;
	}
	// the flesh in the hole: the ball's own skin where it is inside the model, turned in
	std::vector<int>* which;
	const std::vector<V>& t = roundOnes(b.r > 19 ? 4 : 3, which);
	std::vector<signed char> known(t.size(), -1);
	bool flesh = false;
	for (size_t i = 0; i < t.size(); i += 3) {
		int n = 0;
		for (int k = 0; k < 3; k++) {
			signed char& f = known[(size_t)(*which)[i + k]];
			if (f < 0)
				f = in.has(b.c + t[i + k] * b.edge(t[i + k]));
			n += f;
		}
		if (n < 2)
			continue;
		flesh = true;
		SmsCorner q[3];
		V p[3];
		for (int k = 0; k < 3; k++)
			p[k] = b.c + t[i + k] * b.edge(t[i + k]);
		const V nrm     = norm(cross(p[2] - p[0], p[1] - p[0]));
		const float lit = 0.62f + 0.38f * fabsf(nrm.y * 0.7f + nrm.x * 0.5f + nrm.z * 0.3f);
		for (int k = 0; k < 3; k++) {
			const V d       = t[i + k];
			const float w   = wild(d * 1.9f, b.seed + 4), g = wild(d * 3.7f, b.seed + 9); // meat, fat in streaks, dark clots
			float r = 205 + 30 * w, gg = 118 + 20 * w, bb = 140 + 20 * w;
			if (g > 0.42f)
				r = 240, gg = 205, bb = 150;
			else if (g < -0.45f)
				r = 110, gg = 46, bb = 120;
			q[k].x = p[k].x, q[k].y = p[k].y, q[k].z = p[k].z, q[k].a = 255;
			q[k].r = (uint8_t)clampf(r * lit, 0, 255), q[k].g = (uint8_t)clampf(gg * lit, 0, 255), q[k].b = (uint8_t)clampf(bb * lit, 0, 255);
		}
		const bool turn = volume > 0; // (the way its own triangles are)
		out.push_back(q[0]), out.push_back(q[turn ? 2 : 1]), out.push_back(q[turn ? 1 : 2]);
	}
	// bones broken off in it
	for (int k = 0, made = 0; k < 24 && made < 3 && flesh; k++) {
		const float a = b.seed * 7 + k * 2.4f, y = sinf(b.seed * 3 + k * 1.7f) * 0.8f;
		const V d     = v(sinf(a) * sqrtf(1 - y * y), y, cosf(a) * sqrtf(1 - y * y)), root = b.c + d * b.edge(d);
		if (!in.has(root + d * (b.r * 0.35f)) || !in.has(root))
			continue;
		made++;
		const V side = norm(cross(d, fabsf(d.y) < 0.8f ? v(0, 1, 0) : v(1, 0, 0))), up = cross(side, d), tip = root - d * (b.r * (0.35f + 0.12f * made)) + side * (b.r * 0.08f), foot = root + d * (b.r * 0.1f);
		const float w = b.r * 0.10f;
		for (int s = 0; s < 5; s++) {
			const float u0 = s * 1.2566f, u1 = (s + 1) * 1.2566f;
			const V p0 = foot + side * (w * cosf(u0)) + up * (w * sinf(u0)), p1 = foot + side * (w * cosf(u1)) + up * (w * sinf(u1)), m0 = tip + side * (w * 0.7f * cosf(u0)) + up * (w * 0.7f * sinf(u0)), m1 = tip + side * (w * 0.7f * cosf(u1)) + up * (w * 0.7f * sinf(u1)), top = tip - d * (w * (s & 1 ? 1.6f : 0.4f));
			const V q[9] = {p0, p1, m1, p0, m1, m0, m0, m1, top};
			const float l = 0.7f + 0.3f * fabsf(cosf(u0));
			for (int i = 0; i < 9; i += 3) {
				V x[3] = {q[i], q[i + 1], q[i + 2]};
				if ((dot(cross(x[1] - x[0], x[2] - x[0]), x[0] - (foot + tip) * 0.5f) > 0) != (volume > 0))
					std::swap(x[1], x[2]);
				for (int j = 0; j < 3; j++) {
					SmsCorner z;
					z.x = x[j].x, z.y = x[j].y, z.z = x[j].z, z.r = (uint8_t)(130 * l), z.g = (uint8_t)(66 * l), z.b = (uint8_t)(180 * l), z.a = 255;
					out.push_back(z);
				}
			}
		}
	}
	if (!near_ && !flesh)
		return false;
	c.swap(out);
	return true;
}

// where a line from `a` going `d` (a unit) first meets it (or -1)
inline float meets(const Corners& c, V a, V d)
{
	float best = -1;
	for (size_t i = 0; i + 2 < c.size(); i += 3) {
		const V p = at(c[i]), e1 = at(c[i + 1]) - p, e2 = at(c[i + 2]) - p, h = cross(d, e2);
		const float k = dot(e1, h);
		if (fabsf(k) < 1e-6f)
			continue;
		const V s     = a - p;
		const float m = dot(s, h) / k;
		if (m < 0 || m > 1)
			continue;
		const V q     = cross(s, e1);
		const float n = dot(d, q) / k, u = dot(e2, q) / k;
		if (n >= 0 && m + n <= 1 && u >= 0 && (best < 0 || u < best))
			best = u;
	}
	return best;
}

// A piece of a body: one part of its model as it was held when it died
struct Piece {
	int part, mirrored;
	M rel;           // its frame from the body's middle, as it stood
	M limp;          // and as it hangs dead (it gets there in a moment)
	Corners own;     // once bitten: its own corners
	SmsMesh mesh;    // (and the model made of them)
};
struct Body {
	std::vector<Piece> pieces;
	std::vector<V> hull; // its outermost places as it stood
	V p, vel, axis;      // its middle; what it turns about
	float turn, spin, r; // how far it is turned; its size
	int kind;
	unsigned id;
	bool down, limb;     // on the ground; an arm, a leg or a head shot off
	double born, till, bleedTill, bleedAt, hitAt;
	int bites;
	V wound;             // where it bleeds, as it stood
	V turned(V q) const { return turned(q, turn); }
	V turned(V q, float a) const { return q * cosf(a) + cross(axis, q) * sinf(a) + axis * (dot(axis, q) * (1 - cosf(a))); }
	float low(float a) const // its lowest place, from its middle, turned that far
	{
		float y = 1e9f;
		for (size_t i = 0; i < hull.size(); i++)
			y = fminf(y, turned(hull[i], a).y);
		return hull.empty() ? 0 : y;
	}
	M frame() const { return axes(p, turned(v(1, 0, 0)), turned(v(0, 1, 0)), turned(v(0, 0, 1)), 1); }
};

} // namespace torn

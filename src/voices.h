// The enemies' voices and the level's own music. Voices: mod/sounds/demons.bin (Freedoom's sounds, tools/sounds.py). Music: MP3s in
// mod/music, body.mp3 (between fights), fight.mp3 and boss.mp3; whatever is put there loops by itself (its fading end cut off, the
// rest led back into its beginning).
#pragma once
#include <sms_mod.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "mp3.h"

class Voices {
public:
	const SmsApi* api = nullptr;
	SmsMod* mod = nullptr;
	float volume = 1; // the enemies'
	int most = 3;     // of them heard at once (an unpatched game plays four clips in all, the guns' too)
	int played = 0;

	void load(const SmsApi* a, SmsMod* m)
	{
		api = a, mod = m;
		const std::string path = std::string(api->core->mod_dir(mod)) + "/sounds/demons.bin";
		FILE* f = fopen(path.c_str(), "rb");
		char magic[4];
		uint32_t n = 0;
		if (f && fread(magic, 1, 4, f) == 4 && !memcmp(magic, "DEMN", 4) && fread(&n, 4, 1, f) == 1 && n < 256) {
			std::vector<std::string> names;
			for (uint32_t i = 0; i < n; i++) {
				char name[13] = {0};
				uint32_t frames = 0;
				if (fread(name, 1, 12, f) != 12 || fread(&frames, 4, 1, f) != 1 || frames > 22050u * 20)
					break;
				names.push_back(name), clips[name].resize(frames);
			}
			for (size_t i = 0; i < names.size(); i++) {
				std::vector<int16_t>& c = clips[names[i]];
				if (!c.empty() && fread(&c[0], 2, c.size(), f) != c.size())
					c.clear();
			}
		}
		if (f)
			fclose(f);
		if (clips.empty())
			api->core->log(mod, SMS_LOG_WARN, "sounds/demons.bin could not be read: the enemies are silent");
	}
	void clear() { on.clear(), heardAt.clear(); }
	bool ready() const { return !clips.empty() && api->audio && api->audio->size >= offsetof(SmsAudioApi, play_clip) + sizeof(void*) && api->audio->play_clip; }
	// one of the names in `list` (spaces between), `d` off, heard to `reach`; `rank`: 0 idle .. 3 always. Its pitch a little its own
	bool say(double now, const char* list, float d, float reach, int rank, float loud = 1, float pitch = 1, float wobble = 0.07f)
	{
		if (volume <= 0 || !ready())
			return false;
		const float close01 = 1 - d / reach;
		const float k      = close01 > 0 ? close01 * sqrtf(close01) * loud * volume : 0;
		if (k < 0.03f)
			return false;
		std::string name = pick(list);
		const std::map<std::string, std::vector<int16_t> >::const_iterator c = clips.find(name);
		if (c == clips.end() || c->second.empty() || now - heardAt[name] < 0.12)
			return false;
		for (size_t i = 0; i < on.size();)
			if (on[i].till <= now)
				on.erase(on.begin() + i);
			else
				i++;
		int same = 0;
		for (size_t i = 0; i < on.size(); i++)
			same += on[i].rank >= rank;
		if ((int)on.size() >= most && (same >= most || rank < 2) && rank < 3)
			return false;
		const int rate = (int)(22050 * pitch * (1 + wobble * (2 * rnd() - 1)));
		api->audio->play_clip(&c->second[0], (int)c->second.size(), rate, k);
		const On o = {now + (double)c->second.size() / rate * 0.8, rank};
		on.push_back(o), heardAt[name] = now, played++;
		return true;
	}

private:
	struct On {
		double till;
		int rank;
	};
	std::map<std::string, std::vector<int16_t> > clips;
	std::map<std::string, double> heardAt;
	std::vector<On> on;
	uint32_t seed = 4242;
	float rnd()
	{
		seed = seed * 1664525u + 1013904223u;
		return (float)((seed >> 8) & 0xFFFF) / 65536.0f;
	}
	std::string pick(const char* list)
	{
		int n = 1;
		for (const char* p = list; *p; p++)
			n += *p == ' ';
		int k = (int)(rnd() * n);
		const char* p = list;
		for (; k > 0; p++)
			k -= *p == ' ';
		const char* e = strchr(p, ' ');
		return e ? std::string(p, e) : std::string(p);
	}
};

class BodyMusic {
public:
	enum { NONE = -1, WALK, FIGHT, BOSS, TRACKS };
	const SmsApi* api = nullptr;
	SmsMod* mod = nullptr;
	int playing = NONE;

	bool can() const { return api && api->audio && api->audio->size >= offsetof(SmsAudioApi, play_music) + sizeof(void*) && api->audio->play_music; }
	bool any() const { return !t[0].pcm.empty() || !t[1].pcm.empty() || !t[2].pcm.empty() || decoding < TRACKS; }
	~BodyMusic() { mp3Close(dec); }
	// each tick in the level: `want` a track; the volume 1 as recorded
	void tick(int want, float volume, float dt)
	{
		read();
		if (!can())
			return;
		if (want == BOSS && ready(FIGHT) && !ready(BOSS))
			want = FIGHT;
		else if (want == FIGHT && !ready(FIGHT) && ready(BOSS)) // (no fight.mp3: the boss's in every fight)
			want = BOSS;
		if (want >= 0 && !ready(want))
			want = playing; // (not read yet, or none in the folder)
		if (want != playing) { // the one playing goes down, then the next comes
			fade = playing == NONE ? 0 : fade - dt / (want == WALK ? 1.6f : 0.35f);
			if (fade <= 0) {
				playing = want, fade = want == WALK ? 0.05f : 1.0f;
				if (playing == NONE)
					api->audio->play_music(nullptr, 0, 0, 0, 0);
				else
					put(volume);
				return;
			}
		} else if (playing == NONE)
			return;
		else
			fade = fminf(1, fade + dt / 2.5f);
		if (fabsf(volume * fade - last) > 0.045f || (volume * fade != last && (fade >= 1)))
			put(volume);
	}
	void stop()
	{
		if (playing != NONE && can())
			api->audio->play_music(nullptr, 0, 0, 0, 0);
		playing = NONE, fade = 0;
	}

private:
	struct Track {
		std::vector<int16_t> pcm; // left, right
		int rate, loop;
		Track() : rate(0), loop(0) {}
	};
	Track t[TRACKS];
	Mp3Stream* dec = nullptr;
	int decoding   = 0;
	float fade = 0, last = -1;
	bool ready(int i) const { return i >= 0 && i < TRACKS && i < decoding && !t[i].pcm.empty(); }
	void put(float volume)
	{
		last = volume * fade;
		api->audio->play_music(&t[playing].pcm[0], (int)(t[playing].pcm.size() / 2), t[playing].rate, t[playing].loop, last);
	}
	void read() // a few seconds of them each tick, so nothing stops for it
	{
		static const char* const kNames[TRACKS] = {"body", "fight", "boss"};
		if (decoding >= TRACKS)
			return;
		Track& k = t[decoding];
		if (!dec) {
			dec = mp3Open((std::string(api->core->mod_dir(mod)) + "/music/" + kNames[decoding] + ".mp3").c_str(), k.rate);
			if (!dec) {
				api->core->log(mod, SMS_LOG_INFO, "no music/%s.mp3", kNames[decoding]);
				decoding++;
				return;
			}
		}
		if (mp3Read(dec, k.pcm, (size_t)k.rate * 3))
			return;
		mp3Close(dec), dec = nullptr;
		makeLoop(k, decoding != WALK);
		api->core->log(mod, SMS_LOG_INFO, "music/%s.mp3: %d s, back to %.1f s", kNames[decoding], k.rate ? (int)(k.pcm.size() / 2 / k.rate) : 0, k.rate ? (double)k.loop / k.rate : 0.0);
		decoding++;
	}

public:
	// its quiet end cut, its last seconds led into its beginning; a fight's (`atOnce`) without its quiet opening
	static void loopOf(std::vector<int16_t>& pcm, int rate, int& loop, bool atOnce = false)
	{
		loop = 0;
		const int frames = (int)(pcm.size() / 2), block = rate / 20;
		if (rate <= 0 || frames < rate * 12)
			return;
		std::vector<float> e;
		for (int i = 0; i + block <= frames; i += block) {
			double s = 0;
			for (int k = 0; k < block * 2; k++)
				s += (double)pcm[(size_t)(i * 2 + k)] * pcm[(size_t)(i * 2 + k)];
			e.push_back((float)sqrt(s / (block * 2)));
		}
		std::vector<float> m(e.size());
		for (size_t i = 0; i < e.size(); i++) { // over a second
			float s = 0;
			int n   = 0;
			for (int k = -10; k <= 10; k++)
				if ((long)i + k >= 0 && i + k < e.size())
					s += e[i + k], n++;
			m[i] = s / n;
		}
		std::vector<float> o(m);
		std::nth_element(o.begin(), o.begin() + o.size() / 2, o.end());
		const float loud = o[o.size() / 2] * 0.55f, in = atOnce ? o[o.size() / 2] * 0.8f : loud;
		size_t a = 0, b = m.size() - 1;
		while (a < (atOnce ? m.size() * 2 / 5 : m.size() / 5) && m[a] < in)
			a++;
		while (b > m.size() * 3 / 5 && m[b] < loud)
			b--;
		const int x = rate * 2, from = (int)a * block, end = (int)(b + 1) * block;
		if (end - from < rate * 8 + x)
			return;
		pcm.resize((size_t)end * 2);
		for (int i = 0; i < x; i++) { // both as loud as one (their squares add up)
			const float w = (float)i / x, up = sinf(w * 1.5707963f), down = cosf(w * 1.5707963f);
			for (int c = 0; c < 2; c++) {
				int16_t& q    = pcm[(size_t)(end - x + i) * 2 + c];
				const float s = q * down + pcm[(size_t)(from + i) * 2 + c] * up;
				q = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
			}
		}
		loop = from + x;
		if (atOnce && from > 0)
			pcm.erase(pcm.begin(), pcm.begin() + (size_t)from * 2), loop = x;
	}

private:
	static void makeLoop(Track& k, bool atOnce) { loopOf(k.pcm, k.rate, k.loop, atOnce); }
};

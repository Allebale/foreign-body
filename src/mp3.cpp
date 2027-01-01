// MP3s decoded for the music (minimp3, public domain: src/third_party).
#define MINIMP3_IMPLEMENTATION
#include "third_party/minimp3_ex.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// The whole file as 16-bit stereo (left, right), its rate into `rate`: false if it cannot be read.
bool decodeMp3(const char* path, std::vector<int16_t>& lr, int& rate)
{
	mp3dec_t dec;
	mp3dec_file_info_t info;
	memset(&info, 0, sizeof info);
	if (mp3dec_load(&dec, path, &info, nullptr, nullptr) || !info.buffer || info.channels < 1 || info.samples == 0) {
		free(info.buffer);
		return false;
	}
	const size_t frames = info.samples / info.channels;
	lr.resize(frames * 2);
	for (size_t i = 0; i < frames; i++) {
		lr[i * 2]     = info.buffer[i * info.channels];
		lr[i * 2 + 1] = info.buffer[i * info.channels + (info.channels > 1 ? 1 : 0)];
	}
	rate = info.hz;
	free(info.buffer);
	return true;
}

// A little at a time (each tick, no thread): an open file's frames, decoded as asked.
struct Mp3Stream {
	mp3dec_ex_t dec;
	int channels;
};
Mp3Stream* mp3Open(const char* path, int& rate)
{
	Mp3Stream* s = new Mp3Stream();
	memset(&s->dec, 0, sizeof s->dec);
	if (mp3dec_ex_open(&s->dec, path, MP3D_SEEK_TO_SAMPLE) || s->dec.info.channels < 1 || s->dec.info.hz <= 0) {
		mp3dec_ex_close(&s->dec);
		delete s;
		return nullptr;
	}
	s->channels = s->dec.info.channels;
	rate        = s->dec.info.hz;
	return s;
}
// up to `frames` more onto lr (left, right): false once there are no more
bool mp3Read(Mp3Stream* s, std::vector<int16_t>& lr, size_t frames)
{
	std::vector<mp3d_sample_t> buf(frames * s->channels);
	const size_t got = mp3dec_ex_read(&s->dec, &buf[0], buf.size());
	const size_t n   = got / s->channels;
	const size_t at  = lr.size();
	lr.resize(at + n * 2);
	for (size_t i = 0; i < n; i++) {
		lr[at + i * 2]     = buf[i * s->channels];
		lr[at + i * 2 + 1] = buf[i * s->channels + (s->channels > 1 ? 1 : 0)];
	}
	return got == buf.size();
}
void mp3Close(Mp3Stream* s)
{
	if (!s)
		return;
	mp3dec_ex_close(&s->dec);
	delete s;
}

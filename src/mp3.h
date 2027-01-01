// mp3.cpp: MP3s decoded a piece at a time (minimp3, src/third_party)
#pragma once
#include <stddef.h>
#include <stdint.h>

#include <vector>
struct Mp3Stream;
Mp3Stream* mp3Open(const char* path, int& rate);
bool mp3Read(Mp3Stream* s, std::vector<int16_t>& out, size_t frames); // false at its end
void mp3Close(Mp3Stream* s);

// kb_wav.h - minimal RIFF/WAVE reader and writer (no dependencies).
#pragma once

#include <string>
#include <vector>

namespace kb {

struct WavData {
    std::vector<float> samples;   // interleaved
    int channels = 1;
    int sampleRate = 48000;
};

// Reads 16/24/32 bit PCM and 32 bit float WAV files. Returns false on failure.
bool readWav(const std::string& path, WavData& out);

// Writes a 32 bit float WAV (or 16 bit PCM when bits==16).
bool writeWav(const std::string& path, const std::vector<float>& interleaved, int channels, int sampleRate, int bits = 24);

}  // namespace kb

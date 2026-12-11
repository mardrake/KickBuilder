#include "kb_wav.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace kb {

namespace {
uint32_t rd32(const unsigned char* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
uint16_t rd16(const unsigned char* p) { return (uint16_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8)); }
void wr32(unsigned char* p, uint32_t v) {
    p[0] = (unsigned char)(v & 0xff); p[1] = (unsigned char)((v >> 8) & 0xff);
    p[2] = (unsigned char)((v >> 16) & 0xff); p[3] = (unsigned char)((v >> 24) & 0xff);
}
void wr16(unsigned char* p, uint16_t v) {
    p[0] = (unsigned char)(v & 0xff); p[1] = (unsigned char)((v >> 8) & 0xff);
}
}  // namespace

bool readWav(const std::string& path, WavData& out) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (size < 44) { std::fclose(f); return false; }
    std::vector<unsigned char> data((size_t)size);
    const size_t got = std::fread(data.data(), 1, (size_t)size, f);
    std::fclose(f);
    if (got < 44) return false;
    if (std::memcmp(data.data(), "RIFF", 4) != 0 || std::memcmp(data.data() + 8, "WAVE", 4) != 0) return false;

    size_t pos = 12;
    uint16_t fmt = 1, channels = 1, bits = 16, blockAlign = 0;
    uint32_t rate = 48000;
    const unsigned char* pcm = nullptr;
    size_t pcmSize = 0;
    while (pos + 8 <= data.size()) {
        const char* id = (const char*)&data[pos];
        const uint32_t chunkSize = rd32(&data[pos + 4]);
        if (pos + 8 + chunkSize > data.size()) break;
        if (std::memcmp(id, "fmt ", 4) == 0) {
            fmt = rd16(&data[pos + 8]);
            channels = rd16(&data[pos + 10]);
            rate = rd32(&data[pos + 12]);
            blockAlign = rd16(&data[pos + 20]);
            bits = rd16(&data[pos + 22]);
            if (fmt == 0xFFFE && chunkSize >= 40) fmt = rd16(&data[pos + 8 + 24]);
        } else if (std::memcmp(id, "data", 4) == 0) {
            pcm = &data[pos + 8];
            pcmSize = chunkSize;
        }
        pos += 8 + chunkSize + (chunkSize & 1);
    }
    if (!pcm || channels == 0 || bits == 0) return false;
    if (blockAlign == 0) blockAlign = (uint16_t)(channels * (bits / 8));
    const size_t frames = pcmSize / blockAlign;
    out.channels = channels;
    out.sampleRate = (int)rate;
    out.samples.resize(frames * channels);
    for (size_t i = 0; i < frames * channels; ++i) {
        const unsigned char* s = pcm + i * (bits / 8);
        float v = 0.f;
        if (fmt == 3 && bits == 32) {
            float fv; std::memcpy(&fv, s, 4); v = fv;
        } else if (bits == 16) {
            const int16_t iv = (int16_t)rd16(s);
            v = (float)iv / 32768.0f;
        } else if (bits == 24) {
            const int32_t iv = (int32_t)((uint32_t)s[0] << 8 | (uint32_t)s[1] << 16 | (uint32_t)s[2] << 24);
            v = (float)(iv / 2147483648.0);
        } else if (bits == 32) {
            const int32_t iv = (int32_t)rd32(s);
            v = (float)(iv / 2147483648.0);
        } else if (bits == 8) {
            v = ((float)s[0] - 128.0f) / 128.0f;
        }
        out.samples[i] = v;
    }
    return true;
}

bool writeWav(const std::string& path, const std::vector<float>& interleaved, int channels, int sampleRate, int bits) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool useFloat = bits == 32;
    const int bytesPerSample = bits / 8;
    const uint32_t dataBytes = (uint32_t)(interleaved.size() * bytesPerSample);
    const uint16_t blockAlign = (uint16_t)(channels * bytesPerSample);
    std::vector<unsigned char> hdr(44, 0);
    std::memcpy(&hdr[0], "RIFF", 4);
    wr32(&hdr[4], 36u + dataBytes);
    std::memcpy(&hdr[8], "WAVE", 4);
    std::memcpy(&hdr[12], "fmt ", 4);
    wr32(&hdr[16], 16);
    wr16(&hdr[20], useFloat ? 3 : 1);
    wr16(&hdr[22], (uint16_t)channels);
    wr32(&hdr[24], (uint32_t)sampleRate);
    wr32(&hdr[28], (uint32_t)(sampleRate * blockAlign));
    wr16(&hdr[32], blockAlign);
    wr16(&hdr[34], (uint16_t)bits);
    std::memcpy(&hdr[36], "data", 4);
    wr32(&hdr[40], dataBytes);
    std::fwrite(hdr.data(), 1, hdr.size(), f);
    std::vector<unsigned char> buf(interleaved.size() * bytesPerSample);
    for (size_t i = 0; i < interleaved.size(); ++i) {
        unsigned char* s = &buf[i * bytesPerSample];
        if (useFloat) {
            std::memcpy(s, &interleaved[i], 4);
        } else if (bits == 16) {
            int16_t v = (int16_t)(std::max(-1.f, std::min(1.f, interleaved[i])) * 32767.f);
            wr16(s, (uint16_t)v);
        } else if (bits == 24) {
            int32_t v = (int32_t)(std::max(-1.f, std::min(1.f, interleaved[i])) * 8388607.f);
            s[0] = (unsigned char)(v & 0xff);
            s[1] = (unsigned char)((v >> 8) & 0xff);
            s[2] = (unsigned char)((v >> 16) & 0xff);
        }
    }
    std::fwrite(buf.data(), 1, buf.size(), f);
    std::fclose(f);
    return true;
}

}  // namespace kb

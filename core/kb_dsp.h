// kb_dsp.h - portable DSP primitives for the Kick Builder engine.
// No external dependencies: C++17, libm only.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace kb {

constexpr double kPi = 3.14159265358979323846;

inline double clampd(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double dbToLin(double db) { return std::pow(10.0, db / 20.0); }
inline double linToDb(double g) { return 20.0 * std::log10(std::max(g, 1e-9)); }
inline float dbToLinf(float db) { return (float)dbToLin((double)db); }
inline float linToDbf(float g) { return (float)linToDb((double)g); }

// ---------------------------------------------------------------- rng
// Deterministic PRNG (xorshift128+). Same seed -> same kick, always.
struct Rng {
    uint64_t s0 = 0x853c49e6748fea9bULL, s1 = 0xda3e39cb94b95bdbULL;
    Rng() { reseed(1); }
    explicit Rng(uint64_t seed) { reseed(seed); }
    void reseed(uint64_t seed) {
        s0 = seed ? seed : 0x9E3779B97F4A7C15ULL;
        s1 = s0 * 0xBF58476D1CE4E5B9ULL + 0x94D049BB133111EBULL;
        for (int i = 0; i < 12; ++i) next();
    }
    uint64_t next() {
        uint64_t x = s0, y = s1;
        s0 = y;
        x ^= x << 23;
        s1 = x ^ y ^ (x >> 17) ^ (y >> 26);
        return s1 + y;
    }
    double uniform() { return (double)(next() >> 11) * (1.0 / 9007199254740992.0); }  // [0,1)
    double range(double a, double b) { return a + (b - a) * uniform(); }
    int rangeInt(int a, int b) { return a + (int)(uniform() * (double)(b - a + 1)); }
    bool chance(double p) { return uniform() < p; }
    float pick(const std::vector<float>& v) { return v[rangeInt(0, (int)v.size() - 1)]; }
};

// ---------------------------------------------------------------- filters
enum class BiquadType { LowPass, HighPass, BandPass, Notch, Peak, LowShelf, HighShelf };

class Biquad {
public:
    void reset() { z1_ = z2_ = 0.0; }
    void set(BiquadType type, double fc, double q, double gainDb, double sr) {
        fc = clampd(fc, 10.0, sr * 0.49);
        q = clampd(q, 0.05, 40.0);
        const double w0 = 2.0 * kPi * fc / sr;
        const double cw = std::cos(w0), sw = std::sin(w0);
        const double alpha = sw / (2.0 * q);
        const double A = std::pow(10.0, gainDb / 40.0);
        double b0 = 0, b1 = 0, b2 = 0, a0 = 1, a1 = 0, a2 = 0;
        switch (type) {
            case BiquadType::LowPass:
                b0 = (1 - cw) / 2; b1 = 1 - cw; b2 = (1 - cw) / 2;
                a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case BiquadType::HighPass:
                b0 = (1 + cw) / 2; b1 = -(1 + cw); b2 = (1 + cw) / 2;
                a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case BiquadType::BandPass:
                b0 = alpha; b1 = 0; b2 = -alpha;
                a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case BiquadType::Notch:
                b0 = 1; b1 = -2 * cw; b2 = 1;
                a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case BiquadType::Peak:
                b0 = 1 + alpha * A; b1 = -2 * cw; a0 = 1 + alpha / A; a2 = 1 - alpha / A; break;
            case BiquadType::LowShelf: {
                const double beta = 2.0 * std::sqrt(A) * alpha;
                b0 = A * ((A + 1) - (A - 1) * cw + beta);
                b1 = 2 * A * ((A - 1) - (A + 1) * cw);
                b2 = A * ((A + 1) - (A - 1) * cw - beta);
                a0 = (A + 1) + (A - 1) * cw + beta;
                a1 = -2 * ((A - 1) + (A + 1) * cw);
                a2 = (A + 1) + (A - 1) * cw - beta; break;
            }
            case BiquadType::HighShelf: {
                const double beta = 2.0 * std::sqrt(A) * alpha;
                b0 = A * ((A + 1) + (A - 1) * cw + beta);
                b1 = -2 * A * ((A - 1) + (A + 1) * cw);
                b2 = A * ((A + 1) + (A - 1) * cw - beta);
                a0 = (A + 1) - (A - 1) * cw + beta;
                a1 = 2 * ((A - 1) - (A + 1) * cw);
                a2 = (A + 1) - (A - 1) * cw - beta; break;
            }
        }
        b0_ = b0 / a0; b1_ = b1 / a0; b2_ = b2 / a0; a1_ = a1 / a0; a2_ = a2 / a0;
    }
    double process(double x) {
        const double y = b0_ * x + z1_;
        z1_ = b1_ * x - a1_ * y + z2_;
        z2_ = b2_ * x - a2_ * y;
        return y;
    }
    double processStereo(double& l, double& r) {  // keeps symmetry, avoids image drift
        const double mid = 0.5 * (l + r);
        const double side = 0.5 * (l - r);
        const double outMid = process(mid);
        const double outSide = process(side);
        l = outMid + outSide; r = outMid - outSide;
        return 0.0;
    }
private:
    double b0_ = 1, b1_ = 0, b2_ = 0, a1_ = 0, a2_ = 0, z1_ = 0, z2_ = 0;
};

// Simple one-pole helpers
class OnePole {
public:
    void set(double fc, double sr) { a_ = std::exp(-2.0 * kPi * clampd(fc, 0.1, sr * 0.49) / sr); }
    double process(double x) { z_ = x * (1.0 - a_) + z_ * a_; return z_; }
    void reset() { z_ = 0; }
private:
    double a_ = 0.99, z_ = 0;
};

// ---------------------------------------------------------------- saturators
enum class SatMode { SoftClip, HardClip, Waveshaper, AsymWaveshaper, Wavefold, Rectify, Foldback };

inline double saturate(double x, SatMode mode, double drive, double asym, double bias) {
    switch (mode) {
        case SatMode::SoftClip: {
            const double d = std::max(drive, 0.0001);
            return std::tanh(x * d) / std::tanh(d);
        }
        case SatMode::HardClip: {
            const double d = std::max(drive, 0.0001);
            return clampd(x * d, -1.0, 1.0);
        }
        case SatMode::Waveshaper: {
            const double d = std::max(drive, 0.0001);
            // cubic-ish soft knee with adjustable hardening
            const double y = std::tanh(x * d);
            const double h = clampd(0.5 + drive * 0.15, 0.5, 0.999);
            return (y + h * x * d * (1.0 - std::fabs(y))) / (1.0 + h * 0.5);
        }
        case SatMode::AsymWaveshaper: {
            const double d = std::max(drive, 0.0001);
            const double a = clampd(asym, 0.0, 0.95);
            const double pos = std::tanh(x * d * (1.0 - a * 0.9));
            const double neg = std::tanh(x * d * (1.0 + a * 0.9) + bias * 0.2);
            return x >= 0.0 ? pos : neg;
        }
        case SatMode::Wavefold: {
            const double d = std::max(drive, 0.0001);
            return std::sin(x * d * 0.9) * 0.85;
        }
        case SatMode::Rectify: {
            const double d = std::max(drive, 0.0001);
            return std::fabs(x * d) * 0.8;
        }
        case SatMode::Foldback: {
            const double d = std::max(drive, 0.0001);
            double y = x * d;
            while (y > 1.0 || y < -1.0) {
                if (y > 1.0) y = 2.0 - y;
                if (y < -1.0) y = -2.0 - y;
            }
            return y;
        }
    }
    return x;
}

// ---------------------------------------------------------------- envelopes
// Exponential decay envelope with optional attack and a "hold" segment.
struct ExpEnv {
    double sr = 48000.0, attack = 0.001, decay = 0.2, curve = 1.0;
    double t = 0.0, env = 0.0;
    void reset() { t = 0.0; env = 0.0; }
    double next() {
        const double a = std::exp(-1.0 / std::max(attack, 1e-5));
        env = a + (1.0 - a) * env;                  // attack smoothing
        const double d = std::exp(-1.0 / std::max(decay * sr, 1.0));
        env *= d;
        t += 1.0;
        return std::pow(env, curve);
    }
};

// ---------------------------------------------------------------- time/pitch
// Linear-interpolating resampler. speed>1 -> shorter & higher.
void resample(const std::vector<float>& in, std::vector<float>& out, double speed, bool wrap = false);

// Phase-vocoder time stretch. ratio>1 -> longer, pitch preserved.
class TimeStretch {
public:
    void prepare(double sr, int fftSize = 2048);
    void process(const std::vector<float>& in, std::vector<float>& out, double ratio);
private:
    int n_ = 2048, ha_ = 512;
    double sr_ = 48000.0;
    std::vector<float> window_, windowSum_;
    std::vector<double> phaseAcc_, synthPhase_;
    std::vector<float> fftIn_, fftOut_, mag_, phase_, ifftMag_, accum_;
    std::vector<float> fftInReal_, fftInImag_;
    std::vector<int> bins_;
};

void pitchShift(const std::vector<float>& in, std::vector<float>& out, double semitones, double sr = 48000.0);
void timeStretchKeepPitch(const std::vector<float>& in, std::vector<float>& out, double ratio, double sr = 48000.0);
void timeStretchRepitch(const std::vector<float>& in, std::vector<float>& out, double ratio);

// ---------------------------------------------------------------- helpers
void reverseBuffer(std::vector<float>& b);
double peakOf(const std::vector<float>& b);
void normalizeTo(std::vector<float>& b, double targetPeak);
double rmsOf(const std::vector<float>& b);
std::vector<float> fadeEdges(std::vector<float> b, double fadeInSec, double fadeOutSec);
int detectOnset(const std::vector<float>& b, double sr);

}  // namespace kb

// kb_test.cpp - self-check for the DSP core (no framework needed).
#include <cmath>
#include <cstdio>
#include <vector>

#include "../core/kb_dsp.h"
#include "../core/kb_engine.h"
#include "../core/kb_wav.h"

using namespace kb;

static double dominantFreq(const std::vector<float>& x, double sr, double fmin, double fmax) {
    // Goertzel-free: brute force DFT over a limited band (fine for tests)
    const size_t n = std::min<size_t>(x.size(), (size_t)(sr * 0.5));
    if (n < 64) return 0.0;
    double best = 0.0, bestMag = 0.0;
    const double hz = 1.0;
    for (double f = fmin; f <= fmax; f += hz) {
        const double w = 2.0 * kPi * f / sr;
        double re = 0.0, im = 0.0;
        for (size_t i = 0; i < n; ++i) {
            re += x[i] * std::cos(w * (double)i);
            im -= x[i] * std::sin(w * (double)i);
        }
        const double mag = std::sqrt(re * re + im * im) / (double)n;
        if (mag > bestMag) { bestMag = mag; best = f; }
    }
    return best;
}

int main() {
    const double sr = 48000.0;
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("%s %s\n", ok ? "[ OK ]" : "[FAIL]", what);
        if (!ok) ++failures;
    };

    // 1. time stretch keeps the pitch
    {
        std::vector<float> sine(48000);
        for (size_t i = 0; i < sine.size(); ++i) sine[i] = (float)std::sin(2.0 * kPi * 440.0 * (double)i / sr);
        std::vector<float> out;
        timeStretchKeepPitch(sine, out, 2.0, sr);
        const double f = dominantFreq(out, sr, 200.0, 900.0);
        std::printf("stretch 1.0x -> %.1f Hz, len %.3f s (expect 440 Hz, 2.0 s), peak %.3f\n",
                    f, (double)out.size() / sr, peakOf(out));
        check(std::fabs(f - 440.0) < 12.0, "time stretch keeps pitch");
        check(std::fabs((double)out.size() / sr - 2.0) < 0.06, "time stretch doubles the length");
        check(peakOf(out) > 0.5 && peakOf(out) < 1.6, "time stretch keeps a sane level");
    }
    // 2. pitch shift +12 semitones
    {
        std::vector<float> sine(48000);
        for (size_t i = 0; i < sine.size(); ++i) sine[i] = (float)std::sin(2.0 * kPi * 220.0 * (double)i / sr);
        std::vector<float> out;
        pitchShift(sine, out, 12.0, sr);
        const double f = dominantFreq(out, sr, 300.0, 1200.0);
        std::printf("pitch +12 -> %.1f Hz (expect 440), len %.3f s (expect 1.0)\n", f, (double)out.size() / sr);
        check(std::fabs(f - 440.0) < 20.0, "pitch shift raises by one octave");
        check(std::fabs((double)out.size() / sr - 1.0) < 0.08, "pitch shift keeps the length");
    }
    // 3. engine: render every style and analyse
    {
        Engine eng;
        eng.prepare(sr);
        for (int st = 0; st < styleCount(); ++st) {
            EngineParams p;
            p.style = st;
            p.bpm = styleDef(st).bpm[0];
            eng.setParams(p);
            eng.randomize(1000 + st);
            eng.renderKick(2000 + st);
            const auto& l = eng.postL();
            const auto& r = eng.postR();
            const double dur = (double)l.size() / sr;
            const double f = dominantFreq(l, sr, 25.0, 220.0);
            std::printf("style %-13s dur %.3f s peak %.3f rms %.4f f0 %.1f Hz key %s conf %.2f\n",
                        styleDef(st).name, dur, peakOf(l), rmsOf(l), f,
                        eng.detectedKeyName().c_str(), eng.keyConfidence());
            check(peakOf(l) > 0.5 && peakOf(l) <= 1.0, "auto gain lands the kick at 0 dBFS");
            check(dur > 0.05 && dur < 2.0, "kick duration is sane");
            check(f > 20.0 && f < 220.0, "kick body frequency is in the techno range");
            check(!eng.detectedKeyName().empty(), "key detection returns a name");
        }
    }
    // 4. FX chain smoke test
    {
        Engine eng;
        eng.prepare(sr);
        EngineParams p;
        for (int i = 0; i < kFxCount; ++i) { p.modules[i].enabled = true; }
        eng.setParams(p);
        eng.renderKick(5);
        check(peakOf(eng.postL()) > 0.05, "FX chain keeps signal alive");
        check(!std::isnan(eng.postL()[0]), "FX chain output has no NaNs");
    }
    std::printf("\n%s (%d failures)\n", failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED", failures);
    return failures == 0 ? 0 : 1;
}

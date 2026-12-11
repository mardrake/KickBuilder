#include "kb_fx.h"

#include <cmath>
#include <cstring>
#include <functional>

namespace kb {

const char* fxName(FxType t) {
    switch (t) {
        case FxType::Distortion: return "Distortion";
        case FxType::Equalizer: return "Equalizer";
        case FxType::MidSideEq: return "Mid/Side EQ";
        case FxType::KickShaper: return "Kick Shaper";
        case FxType::TransientShaper: return "Transient Shaper";
        case FxType::Finalizer: return "Finalizer";
        case FxType::Multiband: return "Multiband";
        case FxType::Filters: return "Filters";
        case FxType::Convolver: return "Convolver";
        default: return "?";
    }
}

const char* fxShortName(FxType t) {
    switch (t) {
        case FxType::Distortion: return "DIST";
        case FxType::Equalizer: return "EQ";
        case FxType::MidSideEq: return "M/S";
        case FxType::KickShaper: return "SHAPE";
        case FxType::TransientShaper: return "TRANS";
        case FxType::Finalizer: return "FINAL";
        case FxType::Multiband: return "MBD";
        case FxType::Filters: return "FILT";
        case FxType::Convolver: return "VERB";
        default: return "?";
    }
}

// ---------------------------------------------------------------- IR bank
void IrBank::build(double sr) {
    names.clear();
    irs.clear();
    struct Def { const char* name; float time; float damp; float pre; float spread; };
    const Def defs[] = {
        {"Tight Room", 0.35f, 0.55f, 0.005f, 0.6f},
        {"Club",       1.10f, 0.35f, 0.012f, 1.0f},
        {"Plate",      1.60f, 0.25f, 0.004f, 1.0f},
        {"Hall",       2.40f, 0.20f, 0.020f, 1.0f},
        {"Warehouse",  1.90f, 0.45f, 0.030f, 0.9f},
        {"Concrete",   0.80f, 0.60f, 0.008f, 0.8f},
        {"Cathedral",  3.60f, 0.15f, 0.028f, 1.0f},
        {"Short Delay",0.25f, 0.30f, 0.002f, 0.4f},
    };
    Rng rng(20260921);
    for (const auto& d : defs) {
        const int n = std::max(64, (int)(d.time * sr));
        std::vector<float> ir((size_t)n, 0.0f);
        // early reflections
        const int erCount = (int)(6 + d.spread * 10);
        for (int e = 0; e < erCount; ++e) {
            const double t = d.pre + rng.range(0.0, d.time * 0.35);
            const int idx = (int)(t * sr);
            if (idx < n) ir[(size_t)idx] += (float)(rng.range(-1.0, 1.0) * 0.55 * std::exp(-t * 4.0));
        }
        // diffuse tail with exponential decay
        OnePole damp;
        damp.set(1200.0 + 9000.0 * (1.0 - d.damp), sr);
        for (int i = 0; i < n; ++i) {
            const double t = (double)i / sr;
            const double env = std::exp(-t * (5.0 / d.time));
            double v = rng.range(-1.0, 1.0) * env;
            v = damp.process(v);
            ir[(size_t)i] += (float)(v * 0.5);
        }
        normalizeTo(ir, 0.85);
        irs.push_back(std::move(ir));
        names.emplace_back(d.name);
    }
}

void FxRack::setUserIr(int index, const std::vector<float>& ir) {
    if (index < 0) return;
    if ((int)bank_.irs.size() <= index) {
        bank_.irs.resize((size_t)index + 1);
        bank_.names.resize((size_t)index + 1);
    }
    bank_.irs[(size_t)index] = ir;
    bank_.names[(size_t)index] = "User IR";
}

// ---------------------------------------------------------------- helpers
namespace {

void applyEqBand(Biquad& f, const EqBand& b, double sr) {
    switch ((BandType)b.type) {
        case BandType::Bell: f.set(BiquadType::Peak, b.freq, b.q, b.gain, sr); break;
        case BandType::LowShelf: f.set(BiquadType::LowShelf, b.freq, b.q, b.gain, sr); break;
        case BandType::HighShelf: f.set(BiquadType::HighShelf, b.freq, b.q, b.gain, sr); break;
        case BandType::LowCut: f.set(BiquadType::HighPass, b.freq, b.q, 0.0, sr); break;
        case BandType::HighCut: f.set(BiquadType::LowPass, b.freq, b.q, 0.0, sr); break;
        case BandType::Notch: f.set(BiquadType::Notch, b.freq, b.q, 0.0, sr); break;
        default: f.set(BiquadType::Peak, b.freq, b.q, b.gain, sr); break;
    }
}

inline void panGains(float pan, float& l, float& r) {
    const double a = (clampd(pan, -1.0, 1.0) + 1.0) * 0.25 * kPi;
    l = (float)std::cos(a);
    r = (float)std::sin(a);
}

inline float midiNoteToFreq(double midi) { return 440.0 * std::pow(2.0, (midi - 69.0) / 12.0); }

}  // namespace

// ---------------------------------------------------------------- rack
void FxRack::prepare(double sr) {
    if (bank_.irs.empty()) bank_.build(sr);
    lastClip_ = 0.f;
}

void FxRack::process(const FxModule* modules, const int order[kFxCount],
                     std::vector<float>& l, std::vector<float>& r,
                     double sr, double beatSeconds) {
    const size_t n = std::min(l.size(), r.size());
    if (n == 0) return;

    for (int oi = 0; oi < kFxCount; ++oi) {
        const int mi = order[oi];
        if (mi < 0 || mi >= kFxCount) continue;
        const FxModule& m = modules[mi];
        if (!m.enabled) continue;
        const float mix = clampf(m.mix, 0.f, 1.f);
        if (mix <= 0.0001f) continue;

        std::vector<float> dl(l.begin(), l.begin() + (long)n);
        std::vector<float> dr(r.begin(), r.begin() + (long)n);

        switch ((FxType)mi) {
            case FxType::Distortion: {
                const SatMode mode = (SatMode)clampd((double)m.dist.mode, 0.0, 6.0);
                const double ceil = dbToLin(m.dist.ceilingDb);
                for (size_t i = 0; i < n; ++i) {
                    double a = saturate((double)dl[i], mode, m.dist.drive, m.dist.asym, m.dist.bias);
                    double b = saturate((double)dr[i], mode, m.dist.drive, m.dist.asym, m.dist.bias);
                    a = clampd(a, -ceil, ceil);
                    b = clampd(b, -ceil, ceil);
                    dl[i] = (float)a; dr[i] = (float)b;
                }
                break;
            }
            case FxType::Equalizer: {
                Biquad f[12];
                for (int b = 0; b < m.eq.numBands && b < 12; ++b) {
                    applyEqBand(f[b], m.eq.bands[b], sr);
                    for (size_t i = 0; i < n; ++i) { dl[i] = (float)f[b].process(dl[i]); dr[i] = (float)f[b].process(dr[i]); }
                }
                break;
            }
            case FxType::MidSideEq: {
                Biquad mid[12], side[12];
                for (int b = 0; b < m.msEq.numBands && b < 12; ++b) {
                    applyEqBand(mid[b], m.msEq.bands[b], sr);
                    applyEqBand(side[b], m.msEq.bands[b], sr);
                }
                for (size_t i = 0; i < n; ++i) {
                    const double mi = 0.5 * (dl[i] + dr[i]);
                    const double si = 0.5 * (dl[i] - dr[i]);
                    double mo = mi, so = si;
                    for (int b = 0; b < m.msEq.numBands && b < 12; ++b) {
                        mo = mid[b].process(mo);
                        so = side[b].process(so);
                    }
                    dl[i] = (float)(mo + so);
                    dr[i] = (float)(mo - so);
                }
                break;
            }
            case FxType::KickShaper: {
                Biquad boost, monoLp;
                boost.set(BiquadType::LowShelf, m.shaper.subBoostFreq, 0.707, m.shaper.subBoostDb, sr);
                monoLp.set(BiquadType::LowPass, m.shaper.monoBelow, 0.707, 0.0, sr);
                double clipped = 0.0;
                const double ceil = dbToLin(0.0);
                for (size_t i = 0; i < n; ++i) {
                    double a = dl[i], b = dr[i];
                    a = boost.process(a); b = boost.process(b);
                    // bass mono: below the crossover force L == R
                    const double ma = monoLp.process(a), mb = monoLp.process(b);
                    const double mono = 0.5 * (ma + mb);
                    a = a + m.shaper.monoAmount * (mono - ma);
                    b = b + m.shaper.monoAmount * (mono - mb);
                    // clipper
                    const double dr0 = std::max(std::fabs(a), std::fabs(b));
                    if (dr0 > ceil) clipped = std::max(clipped, dr0 / ceil);
                    const double sh = 1.0 + m.shaper.clip * 4.0;
                    a = std::tanh(a * sh) / std::tanh(sh);
                    b = std::tanh(b * sh) / std::tanh(sh);
                    dl[i] = (float)a; dr[i] = (float)b;
                }
                lastClip_ = (float)clipped;
                break;
            }
            case FxType::TransientShaper: {
                const double atk = 0.0002 + m.transient.attack * 0.05;
                const double rel = 0.005 + m.transient.decay * 0.6;
                double env = 0.0;
                const double aA = std::exp(-1.0 / (atk * sr));
                const double aR = std::exp(-1.0 / (rel * sr));
                for (size_t i = 0; i < n; ++i) {
                    const double xa = dl[i], xb = dr[i];
                    env = std::fabs(xa) > env ? aA * env + (1.0 - aA) * std::fabs(xa)
                                              : aR * env + (1.0 - aR) * std::fabs(xa);
                    const double diff = m.transient.amount * (xa - env);
                    dl[i] = (float)(xa + diff);
                    dr[i] = (float)(xb + diff * 0.6);
                }
                break;
            }
            case FxType::Finalizer: {
                Biquad low, high, hp;
                low.set(BiquadType::LowShelf, m.finalizer.lowShelfFreq, 0.707, m.finalizer.lowShelfDb, sr);
                high.set(BiquadType::HighShelf, m.finalizer.highShelfFreq, 0.707, m.finalizer.highShelfDb, sr);
                hp.set(BiquadType::HighPass, m.finalizer.hpFreq, 0.707, 0.0, sr);
                const double gain = dbToLin(m.finalizer.gainDb);
                for (size_t i = 0; i < n; ++i) {
                    double a = dl[i], b = dr[i];
                    a = hp.process(a); b = hp.process(b);
                    a = low.process(a); b = low.process(b);
                    a = high.process(a); b = high.process(b);
                    if (m.finalizer.drive > 0.f) {
                        a = saturate(a, SatMode::SoftClip, 1.0 + m.finalizer.drive * 6.0, 0.2, 0.0);
                        b = saturate(b, SatMode::SoftClip, 1.0 + m.finalizer.drive * 6.0, 0.2, 0.0);
                    }
                    const double mi = 0.5 * (a + b), si = 0.5 * (a - b) * m.finalizer.width;
                    dl[i] = (float)((mi + si) * gain);
                    dr[i] = (float)((mi - si) * gain);
                }
                break;
            }
            case FxType::Multiband: {
                Biquad lp1, lp2, hp1, hp2;
                lp1.set(BiquadType::LowPass, m.multiband.xoverLow, 0.707, 0.0, sr);
                lp2.set(BiquadType::LowPass, m.multiband.xoverLow, 0.707, 0.0, sr);
                hp1.set(BiquadType::HighPass, m.multiband.xoverHigh, 0.707, 0.0, sr);
                hp2.set(BiquadType::HighPass, m.multiband.xoverHigh, 0.707, 0.0, sr);
                const double thr = dbToLin(-18.0);
                double envUp[3] = {0, 0, 0}, envDn[3] = {0, 0, 0};
                const double aUp = std::exp(-1.0 / (std::max(0.001, (double)m.multiband.timeUp) * sr));
                const double aDn = std::exp(-1.0 / (std::max(0.001, (double)m.multiband.timeDown) * sr));
                for (size_t i = 0; i < n; ++i) {
                    const double xa = dl[i], xb = dr[i];
                    double low = 0.5 * (lp1.process(xa) + lp1.process(xb));
                    low = 0.5 * (lp2.process(low) + lp2.process(low));
                    double high = 0.5 * (hp1.process(xa) + hp1.process(xb));
                    high = 0.5 * (hp2.process(high) + hp2.process(high));
                    const double mid = xa - low - high;
                    double bands[3] = {low, mid, high};
                    for (int b = 0; b < 3; ++b) {
                        const double e = std::fabs(bands[b]);
                        envUp[b] = e > envUp[b] ? aUp * envUp[b] + (1 - aUp) * e : aDn * envUp[b] + (1 - aDn) * e;
                        envDn[b] = e > envDn[b] ? aDn * envDn[b] + (1 - aDn) * e : aUp * envDn[b] + (1 - aUp) * e;
                        double g = 1.0;
                        if (envUp[b] > thr) g *= std::pow(envUp[b] / thr, m.multiband.depthUp * 0.5);
                        if (envDn[b] < thr && envDn[b] > 1e-6) g *= std::pow(thr / envDn[b], m.multiband.depthDown * 0.5);
                        g *= dbToLin(m.multiband.upGain[b] + m.multiband.downGain[b]);
                        bands[b] *= g;
                    }
                    dl[i] = (float)bands[0] + (float)bands[1] + (float)bands[2];
                    dr[i] = dl[i];
                }
                break;
            }
            case FxType::Filters: {
                const int type = clampd((double)m.filter.type, 0.0, 5.0);
                Biquad f1, f2;
                Biquad ap1, ap2, ap3, ap4;
                double lfoPhase = 0.0;
                for (size_t i = 0; i < n; ++i) {
                    double a = dl[i], b = dr[i];
                    const double lfo = std::sin(lfoPhase) * 0.5;
                    lfoPhase += 2.0 * kPi * m.filter.lfoRate / sr;
                    if (lfoPhase > 2.0 * kPi) lfoPhase -= 2.0 * kPi;
                    switch (type) {
                        case 0: f1.set(BiquadType::LowPass, m.filter.freq, m.filter.q, 0.0, sr);
                                f2.set(BiquadType::LowPass, m.filter.freq, m.filter.q, 0.0, sr); break;
                        case 1: f1.set(BiquadType::HighPass, m.filter.freq, m.filter.q, 0.0, sr);
                                f2.set(BiquadType::HighPass, m.filter.freq, m.filter.q, 0.0, sr); break;
                        case 2: f1.set(BiquadType::BandPass, m.filter.freq, m.filter.q, 0.0, sr);
                                f2.set(BiquadType::BandPass, m.filter.freq, m.filter.q, 0.0, sr); break;
                        case 3: f1.set(BiquadType::Notch, m.filter.freq, m.filter.q, 0.0, sr);
                                f2.set(BiquadType::Notch, m.filter.freq, m.filter.q, 0.0, sr); break;
                        case 4: f1.set(BiquadType::Notch, m.filter.freq, m.filter.q, 0.0, sr);
                                f2.set(BiquadType::Notch, m.filter.freq, m.filter.q, 0.0, sr); break;
                        default: break;
                    }
                    if (type == 5) {
                        // 4-stage phaser
                        const double f = m.filter.freq * std::pow(2.0, lfo);
                        ap1.set(BiquadType::Notch, f * 0.7, 0.5, 0.0, sr);
                        ap2.set(BiquadType::Notch, f, 0.5, 0.0, sr);
                        ap3.set(BiquadType::Notch, f * 1.4, 0.5, 0.0, sr);
                        ap4.set(BiquadType::Notch, f * 2.0, 0.5, 0.0, sr);
                        a = ap1.process(a); a = ap2.process(a); a = ap3.process(a); a = ap4.process(a);
                        b = ap1.process(b); b = ap2.process(b); b = ap3.process(b); b = ap4.process(b);
                    } else {
                        a = f1.process(a);
                        b = f1.process(b);
                        if (m.filter.slope > 1) { a = f2.process(a); b = f2.process(b); }
                        if (type == 4) {  // comb: add delayed copy
                            const int d = (int)(sr / std::max(20.0f, m.filter.freq));
                            if ((long)i >= d) { a += dl[i - d] * 0.7f; b += dr[i - d] * 0.7f; }
                        }
                    }
                    if (m.filter.invert) { a = -a; b = -b; }
                    dl[i] = (float)a; dr[i] = (float)b;
                }
                break;
            }
            case FxType::Convolver: {
                int irIdx = m.convolver.irIndex;
                if (irIdx < 0 || irIdx >= (int)bank_.irs.size()) irIdx = 0;
                if (convolverIr_ != irIdx) {
                    convolver_.prepare(sr, 1024);
                    convolver_.setIr(bank_.irs[(size_t)irIdx]);
                    convolverIr_ = irIdx;
                }
                std::vector<float> wetL, wetR;
                convolver_.process(dl, wetL);
                convolver_.process(dr, wetR);
                const double beat = beatSeconds > 0.0 ? beatSeconds : 0.5;
                const double preSamples = m.convolver.preDelayMs * 0.001 * sr;
                for (size_t i = 0; i < n; ++i) {
                    const double posInBeat = std::fmod(((double)i - preSamples) / sr, beat);
                    const double env = 1.0 - m.convolver.envAmount * (1.0 - std::exp(-std::max(0.0, posInBeat) / (0.02 + m.convolver.decay * beat)));
                    const float wl = (i < wetL.size()) ? wetL[i] : 0.f;
                    const float wr = (i < wetR.size()) ? wetR[i] : 0.f;
                    dl[i] = (float)(dl[i] * (1.0 - mix) + wl * mix * env);
                    dr[i] = (float)(dr[i] * (1.0 - mix) + wr * mix * env);
                }
                break;
            }
            default: break;
        }

        for (size_t i = 0; i < n; ++i) {
            l[i] = dl[i] * (1.0f - mix) + l[i] * mix;
            r[i] = dr[i] * (1.0f - mix) + r[i] * mix;
        }
    }
}

// ---------------------------------------------------------------- presets
namespace {
struct PresetDef {
    const char* name;
    std::function<void(FxModule&)> apply;
};
}

int fxPresetCount(FxType type) {
    switch (type) {
        case FxType::Distortion: return 6;
        case FxType::Equalizer: return 5;
        case FxType::MidSideEq: return 4;
        case FxType::KickShaper: return 5;
        case FxType::TransientShaper: return 5;
        case FxType::Finalizer: return 5;
        case FxType::Multiband: return 5;
        case FxType::Filters: return 6;
        case FxType::Convolver: return 5;
        default: return 1;
    }
}

const char* fxPresetName(FxType type, int index) {
    static const char* dist[] = {"Init", "Soft", "Hard", "Asym", "Fold", "Rectify"};
    static const char* eq[] = {"Init", "Scoop", "Air", "Contour", "Sub Cut"};
    static const char* ms[] = {"Init", "Wide", "Mono Bass", "Narrow"};
    static const char* shp[] = {"Init", "Sub Boost", "Mono Sub", "Punch", "Clipper"};
    static const char* tr[] = {"Init", "Tight", "Snappy", "Soft", "Punch"};
    static const char* fin[] = {"Init", "Glue", "Bright", "Dark", "Loud"};
    static const char* mb[] = {"Init", "Up Only", "Down Only", "Punch", "Tame"};
    static const char* fl[] = {"Init", "Low Pass", "High Pass", "Band", "Notch", "Phaser"};
    static const char* cv[] = {"Init", "Room", "Club", "Plate", "Hall"};
    const char** arr = nullptr;
    int n = 1;
    switch (type) {
        case FxType::Distortion: arr = dist; n = 6; break;
        case FxType::Equalizer: arr = eq; n = 5; break;
        case FxType::MidSideEq: arr = ms; n = 4; break;
        case FxType::KickShaper: arr = shp; n = 5; break;
        case FxType::TransientShaper: arr = tr; n = 5; break;
        case FxType::Finalizer: arr = fin; n = 5; break;
        case FxType::Multiband: arr = mb; n = 5; break;
        case FxType::Filters: arr = fl; n = 6; break;
        case FxType::Convolver: arr = cv; n = 5; break;
        default: break;
    }
    if (!arr) return "Init";
    const int i = ((index % n) + n) % n;
    return arr[i];
}

void applyFxPreset(FxModule& m, FxType type, int index) {
    switch (type) {
        case FxType::Distortion: {
            static const int mode[] = {0, 0, 1, 3, 4, 5};
            m.dist.mode = mode[std::min(index, 5)];
            m.dist.drive = 1.f + (float)index * 0.6f;
            m.dist.asym = 0.45f;
            break;
        }
        case FxType::Equalizer: {
            m.eq.numBands = 0;
            auto add = [&](int t, float f, float g, float q) {
                if (m.eq.numBands >= 12) return;
                m.eq.bands[m.eq.numBands++] = EqBand{t, f, g, q};
            };
            if (index == 1) { add(4, 220.f, 0.f, 0.8f); add(0, 3000.f, 3.f, 1.f); }
            else if (index == 2) { add(2, 9000.f, 4.f, 0.7f); }
            else if (index == 3) { add(0, 70.f, 2.f, 1.2f); add(0, 400.f, -2.f, 1.5f); add(2, 8000.f, 2.f, 0.7f); }
            else if (index == 4) { add(3, 45.f, 0.f, 0.9f); add(5, 120.f, 0.f, 2.f); }
            else { add(0, 60.f, 1.f, 1.f); }
            break;
        }
        case FxType::MidSideEq: {
            m.msEq.numBands = 0;
            auto add = [&](int t, float f, float g, float q) {
                if (m.msEq.numBands >= 12) return;
                m.msEq.bands[m.msEq.numBands++] = EqBand{t, f, g, q};
            };
            if (index == 1) add(0, 12000.f, 3.f, 0.7f);
            else if (index == 2) add(0, 150.f, -4.f, 1.f);
            else if (index == 3) add(0, 12000.f, -6.f, 0.7f);
            else add(0, 1000.f, 0.f, 1.f);
            break;
        }
        case FxType::KickShaper: {
            if (index == 1) { m.shaper.subBoostDb = 8.f; m.shaper.monoBelow = 150.f; }
            else if (index == 2) { m.shaper.subBoostDb = 3.f; m.shaper.monoBelow = 90.f; m.shaper.monoAmount = 1.f; }
            else if (index == 3) { m.shaper.subBoostDb = 0.f; m.shaper.clip = 0.8f; }
            else if (index == 4) { m.shaper.subBoostDb = 12.f; m.shaper.clip = 1.f; }
            else { m.shaper.subBoostDb = 4.f; }
            break;
        }
        case FxType::TransientShaper: {
            if (index == 1) { m.transient.attack = 0.1f; m.transient.amount = 0.7f; }
            else if (index == 2) { m.transient.attack = 0.8f; m.transient.amount = 0.85f; }
            else if (index == 3) { m.transient.decay = 0.9f; m.transient.amount = 0.2f; }
            else if (index == 4) { m.transient.attack = 0.05f; m.transient.amount = 1.f; }
            else { m.transient.attack = 0.5f; m.transient.amount = 0.4f; }
            break;
        }
        case FxType::Finalizer: {
            if (index == 1) { m.finalizer.drive = 0.5f; m.finalizer.lowShelfDb = 1.5f; }
            else if (index == 2) { m.finalizer.highShelfDb = 3.f; }
            else if (index == 3) { m.finalizer.lowShelfDb = -3.f; m.finalizer.width = 0.8f; }
            else if (index == 4) { m.finalizer.drive = 0.8f; m.finalizer.gainDb = 1.5f; }
            else { m.finalizer.drive = 0.2f; }
            break;
        }
        case FxType::Multiband: {
            if (index == 1) { m.multiband.depthDown = 0.f; m.multiband.depthUp = 0.8f; }
            else if (index == 2) { m.multiband.depthUp = 0.f; m.multiband.depthDown = 0.8f; }
            else if (index == 3) { m.multiband.downGain[1] = 2.f; m.multiband.downGain[0] = 1.f; }
            else if (index == 4) { m.multiband.depthDown = 0.9f; }
            else { m.multiband.depthUp = 0.4f; }
            break;
        }
        case FxType::Filters: {
            static const int type[] = {0, 0, 1, 2, 3, 5};
            m.filter.type = type[std::min(index, 5)];
            m.filter.freq = 300.f;
            m.filter.q = 1.2f;
            break;
        }
        case FxType::Convolver: {
            m.convolver.irIndex = std::min(index, 4);
            m.convolver.mix = 0.15f + (float)index * 0.08f;
            break;
        }
        default: break;
    }
    m.preset = index;
    m.presetName = fxPresetName(type, index);
}

}  // namespace kb

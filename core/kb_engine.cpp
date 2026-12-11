#include "kb_engine.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "kb_wav.h"

namespace kb {

namespace {

const float kDefaultPan[kSlotCount] = {0.f, 0.f, 0.18f, -0.12f, 0.30f, -0.22f};

const char* kNoteNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

std::string specKey(const PartSpec& s) {
    char buf[512];
    std::snprintf(buf, sizeof(buf),
                  "%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%d|%.2f|%.2f|%.4f|%.3f|%.3f|%.4f",
                  s.f0, s.pitchEnvAmount, s.pitchEnvTime, s.bodyDecay, s.bodyCurve, s.subAmt, s.subMult,
                  s.clickAmt, s.clickFreq, s.clickDecay, s.noiseAmt, s.noiseFreq, s.noiseDecay, s.noiseQ,
                  s.satMode, s.drive, s.hp, s.lp, s.dur, s.reverse, s.swell, s.tilt);
    return std::string(buf);
}

double estimateF0(const std::vector<float>& x, double sr, double* conf) {
    *conf = 0.0;
    if (x.size() < (size_t)(sr * 0.05)) return 0.0;
    const size_t n = std::min(x.size(), (size_t)(sr * 0.6));
    std::vector<double> y(n);
    for (size_t i = 0; i < n; ++i) y[i] = (double)x[i];
    // remove DC
    double mean = 0.0;
    for (double v : y) mean += v;
    mean /= (double)n;
    for (auto& v : y) v -= mean;

    const int minLag = std::max(2, (int)(sr / 140.0));
    const int maxLag = std::min((int)n - 2, (int)(sr / 30.0));
    if (maxLag <= minLag) return 0.0;
    double e0 = 0.0;
    for (double v : y) e0 += v * v;
    if (e0 < 1e-9) return 0.0;
    double best = 0.0;
    int bestLag = minLag;
    for (int lag = minLag; lag <= maxLag; ++lag) {
        double num = 0.0, denA = 0.0, denB = 0.0;
        for (size_t i = 0; i + (size_t)lag < n; ++i) {
            const double a = y[i], b = y[i + (size_t)lag];
            num += a * b;
            denA += a * a;
            denB += b * b;
        }
        const double denom = std::sqrt(denA * denB);
        const double c = (denom > 1e-12) ? num / denom : 0.0;
        if (c > best) { best = c; bestLag = lag; }
    }
    *conf = best;
    return sr / (double)bestLag;
}

}  // namespace

EngineParams::EngineParams() {
    for (int i = 0; i < kFxCount; ++i) {
        order[i] = i;
        modules[i].enabled = true;
        modules[i].mix = 1.f;
        modules[i].presetName = fxPresetName((FxType)i, 0);
    }
    modules[(int)FxType::Distortion].enabled = false;
    modules[(int)FxType::KickShaper].enabled = false;
    modules[(int)FxType::Convolver].enabled = false;

    const StyleDef& st = styleDef(0);
    Rng rng(4242);
    for (int s = 0; s < kSlotCount; ++s) {
        PartParams& pp = parts[s];
        pp.spec = makePartSpec(st, (Slot)s, rng);
        pp.name = std::string(slotName((Slot)s)) + "_" + std::to_string(100 + s * 7);
        pp.pan = kDefaultPan[s];
        pp.enabled = st.slots[s].enabledProb > 0.5f;
    }
}

Engine::Engine() { rack_.prepare(sr_); }

void Engine::prepare(double sr) {
    sr_ = sr > 0 ? sr : 48000.0;
    rack_.prepare(sr_);
    factoryCache_.clear();
}

void Engine::setParams(const EngineParams& p) { params_ = p; }

void Engine::randomize(uint64_t seed) {
    Rng rng(seed ? seed : 1);
    const StyleDef& st = styleDef(params_.style);
    if (!params_.followHostTempo) params_.bpm = (float)rng.range(st.bpm[0], st.bpm[1]);
    bool anySolo = false;
    for (int s = 0; s < kSlotCount; ++s) if (params_.parts[s].solo) anySolo = true;

    for (int s = 0; s < kSlotCount; ++s) {
        PartParams& pp = params_.parts[s];
        if (pp.locked) continue;                       // locked parts stay untouched
        const SlotRule& rule = st.slots[s];
        pp.spec = makePartSpec(st, (Slot)s, rng);
        pp.name = std::string(slotName((Slot)s)) + "_" + std::to_string(rng.rangeInt(100, 999));
        pp.enabled = rng.chance(rule.enabledProb);
        pp.volumeDb = (float)rng.range(rule.volDb[0], rule.volDb[1]);
        pp.pitchSemi = (float)rng.range(rule.pitchSemi[0], rule.pitchSemi[1]);
        pp.stretch = (float)rng.range(rule.stretch[0], rule.stretch[1]);
        pp.pan = kDefaultPan[s] + (float)rng.range(-0.08, 0.08);
    }
    (void)anySolo;
}

void Engine::randomizeFx(uint64_t seed) {
    Rng rng(seed ? seed : 7);
    for (int i = 0; i < kFxCount; ++i) {
        FxModule& m = params_.modules[i];
        const int count = fxPresetCount((FxType)i);
        const int idx = rng.rangeInt(0, count - 1);
        applyFxPreset(m, (FxType)i, idx);
        m.mix = (float)rng.range(0.5, 1.0);
        m.enabled = rng.chance(0.65);
    }
}

std::vector<float> Engine::partBuffer(int slot) {
    PartParams& pp = params_.parts[slot];
    if (pp.userSample && !pp.userPath.empty()) {
        auto it = userCache_.find(slot);
        if (it != userCache_.end()) return it->second;
        WavData wav;
        std::vector<float> mono;
        if (readWav(pp.userPath, wav) && !wav.samples.empty()) {
            const size_t frames = wav.samples.size() / (size_t)wav.channels;
            mono.resize(frames);
            for (size_t i = 0; i < frames; ++i) {
                double sum = 0.0;
                for (int c = 0; c < wav.channels; ++c) sum += wav.samples[i * (size_t)wav.channels + (size_t)c];
                mono[i] = (float)(sum / (double)wav.channels);
            }
        }
        userCache_[slot] = mono;
        return mono;
    }
    const std::string key = specKey(pp.spec);
    auto it = factoryCache_.find(key);
    if (it != factoryCache_.end()) return it->second;
    uint64_t seed = 1469598103934665603ULL;
    for (char c : key) { seed ^= (uint64_t)(unsigned char)c; seed *= 1099511628211ULL; }
    std::vector<float> buf = renderPart(pp.spec, sr_, seed);
    factoryCache_[key] = buf;
    return buf;
}

bool Engine::loadUserSample(int slot, const std::string& path) {
    if (slot < 0 || slot >= kSlotCount) return false;
    WavData wav;
    if (!readWav(path, wav) || wav.samples.empty()) return false;
    params_.parts[slot].userSample = true;
    params_.parts[slot].userPath = path;
    userCache_.erase(slot);
    partBuffer(slot);
    return true;
}

void Engine::clearUserSample(int slot) {
    if (slot < 0 || slot >= kSlotCount) return;
    params_.parts[slot].userSample = false;
    params_.parts[slot].userPath.clear();
    userCache_.erase(slot);
}

void Engine::buildPart(std::vector<float>& outL, std::vector<float>& outR, bool chaosLayer, Rng& rng) {
    bool anySolo = false;
    for (int s = 0; s < kSlotCount; ++s) if (params_.parts[s].solo) anySolo = true;

    std::vector<float> accL, accR;
    for (int s = 0; s < kSlotCount; ++s) {
        PartParams pp = params_.parts[s];
        if (!pp.enabled || pp.mute) continue;
        if (anySolo && !pp.solo) continue;
        std::vector<float> buf = partBuffer(s);
        if (buf.empty()) continue;

        float extraPitch = 0.f, extraStretch = 1.f;
        if (chaosLayer) {
            extraPitch = (float)rng.range(-3.0, 3.0);
            extraStretch = (float)rng.range(0.9, 1.1);
        }
        const float semis = pp.pitchSemi + extraPitch;
        const float stretch = pp.stretch * extraStretch;

        if (std::fabs(semis) > 0.01) {
            std::vector<float> tmp;
            pitchShift(buf, tmp, semis, sr_);
            buf.swap(tmp);
        }
        if (std::fabs(stretch - 1.f) > 0.01) {
            std::vector<float> tmp;
            if (params_.stretchMode == 0) timeStretchKeepPitch(buf, tmp, stretch, sr_);
            else timeStretchRepitch(buf, tmp, stretch);
            buf.swap(tmp);
        }

        // align blend: pull the transient towards the start of the buffer
        const int onset = detectOnset(buf, sr_);
        const int shift = (int)((double)onset * clampd(params_.alignBlend, 0.0, 1.0));
        const size_t start = (size_t)std::min(shift, (int)buf.size() - 1);
        const size_t len = buf.size() - start;

        float gl, gr;
        const double a = (clampd((double)pp.pan, -1.0, 1.0) + 1.0) * 0.25 * kPi;
        gl = (float)std::cos(a);
        gr = (float)std::sin(a);
        const float g = dbToLinf(pp.volumeDb);
        const size_t offset = accL.size();
        if (accL.size() < offset + len) {
            accL.resize(offset + len, 0.f);
            accR.resize(offset + len, 0.f);
        }
        for (size_t i = 0; i < len; ++i) {
            const float v = buf[start + i] * g;
            accL[offset + i] += v * gl;
            accR[offset + i] += v * gr;
        }
    }
    outL.swap(accL);
    outR.swap(accR);
}

void Engine::renderKick(uint64_t seed) {
    Rng rng(seed ? seed : (uint64_t)(std::rand() + 1));
    buildPart(dryL_, dryR_, false, rng);
    if (dryL_.empty()) { dryL_.assign(1, 0.f); dryR_.assign(1, 0.f); }

    // kick length handling
    const double beat = beatSeconds();
    const double curLen = (double)dryL_.size() / sr_;
    if (params_.kickLengthMode == 0 && curLen > 1e-4) {
        const double ratio = beat / curLen;
        if (params_.bpmStretch && ratio > 0.05) {
            std::vector<float> l, r;
            if (params_.stretchMode == 0) {
                timeStretchKeepPitch(dryL_, l, ratio, sr_);
                timeStretchKeepPitch(dryR_, r, ratio, sr_);
            } else {
                timeStretchRepitch(dryL_, l, ratio);
                timeStretchRepitch(dryR_, r, ratio);
            }
            dryL_.swap(l); dryR_.swap(r);
        } else {
            const size_t n = (size_t)(beat * sr_);
            if (dryL_.size() > n) { dryL_.resize(n); dryR_.resize(n); }
        }
    }

    // key detection on the dry sum
    std::vector<float> mono(dryL_.size());
    for (size_t i = 0; i < mono.size(); ++i) mono[i] = 0.5f * (dryL_[i] + dryR_[i]);
    double conf = 0.0;
    const double f0 = estimateF0(mono, sr_, &conf);
    if (f0 > 20.0) {
        const double midiF = 69.0 + 12.0 * std::log2(f0 / 440.0);
        const int note = (int)std::lround(midiF);
        keyMidi_ = (float)note;
        const double cents = (midiF - (double)note) * 100.0;
        keyName_ = std::string(kNoteNames[((note % 12) + 12) % 12]) + std::to_string(note / 12 - 1);
        if (std::fabs(cents) > 8.0) keyName_ += (cents > 0 ? "+" : "-") + std::to_string((int)std::lround(std::fabs(cents) / 100.0));
        keyConf_ = conf;
    } else {
        keyName_ = "--";
        keyConf_ = 0.0;
    }

    // FX rack
    postL_ = dryL_;
    postR_ = dryR_;
    rack_.process(params_.modules, params_.order, postL_, postR_, sr_, beat);
    lastClip_ = rack_.lastClipAmount();

    // chaos layers
    const int chaos = clampd((double)params_.chaosCount, 0.0, 4.0);
    for (int c = 0; c < chaos; ++c) {
        Rng crng((uint64_t)(rng.next() ^ (uint64_t)c * 0x9E3779B97F4A7C15ULL));
        std::vector<float> l, r;
        buildPart(l, r, true, crng);
        if (l.empty()) continue;
        // randomise the FX chain for this layer
        FxModule mods[kFxCount];
        int ord[kFxCount];
        for (int i = 0; i < kFxCount; ++i) {
            mods[i] = params_.modules[i];
            ord[i] = i;
            if (crng.chance(0.4)) {
                const int cnt = fxPresetCount((FxType)i);
                applyFxPreset(mods[i], (FxType)i, crng.rangeInt(0, cnt - 1));
            }
        }
        rack_.process(mods, ord, l, r, sr_, beat);
        const float g = 0.35f;
        const size_t offset = postL_.size();
        if (postL_.size() < offset + l.size()) {
            postL_.resize(offset + l.size(), 0.f);
            postR_.resize(offset + l.size(), 0.f);
        }
        for (size_t i = 0; i < l.size(); ++i) {
            postL_[offset + i] += l[i] * g;
            postR_[offset + i] += r[i] * g;
        }
    }

    // auto gain
    float peak = 0.f;
    for (size_t i = 0; i < postL_.size(); ++i) {
        peak = std::max(peak, std::fabs(postL_[i]));
        peak = std::max(peak, std::fabs(postR_[i]));
    }
    lastPeak_ = peak;
    float gain = 1.f;
    if (params_.autoGain && peak > 1e-6f) gain = std::min(0.999f / peak, 4.f);
    const float master = dbToLinf(params_.masterGainDb);
    const float total = gain * master;
    for (auto& v : postL_) v *= total;
    for (auto& v : postR_) v *= total;
}

void Engine::noteOn(int midiNote, float velocity, uint64_t seed) {
    (void)midiNote;
    (void)velocity;
    renderKick(seed);
}

}  // namespace kb

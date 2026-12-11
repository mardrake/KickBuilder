#include "kb_kick.h"

#include <cmath>
#include <cstring>

namespace kb {

const char* slotName(Slot s) {
    switch (s) {
        case Slot::Sub: return "SUB";
        case Slot::Punch: return "PUNCH";
        case Slot::Crunch: return "CRUNCH";
        case Slot::Rumble: return "RUMBLE";
        case Slot::Top: return "TOP";
        case Slot::Enhancer: return "ENHANCER";
        default: return "?";
    }
}

const char* slotShortName(Slot s) {
    switch (s) {
        case Slot::Sub: return "SUB";
        case Slot::Punch: return "PNC";
        case Slot::Crunch: return "CRN";
        case Slot::Rumble: return "RMB";
        case Slot::Top: return "TOP";
        case Slot::Enhancer: return "ENH";
        default: return "?";
    }
}

// ---------------------------------------------------------------- synthesis
std::vector<float> renderPart(const PartSpec& spec, double sr, uint64_t seed) {
    (void)seed;
    const int n = std::max(16, (int)(spec.dur * sr));
    std::vector<float> out((size_t)n, 0.0f);

    Rng rng(seed);
    Biquad clickBp, noiseBp, hp, lp, tiltBright, tiltDark;
    clickBp.set(BiquadType::BandPass, spec.clickFreq, 1.4, 0.0, sr);
    noiseBp.set(BiquadType::BandPass, spec.noiseFreq, spec.noiseQ, 0.0, sr);
    hp.set(BiquadType::HighPass, spec.hp, 0.707, 0.0, sr);
    lp.set(BiquadType::LowPass, spec.lp, 0.707, 0.0, sr);

    double phase = 0.0, phaseSub = 0.0;
    for (int i = 0; i < n; ++i) {
        const double t = (double)i / sr;
        // pitch envelope (808/909 style drop)
        const double pe = 1.0 + (spec.pitchEnvAmount - 1.0) * std::exp(-t / std::max((double)spec.pitchEnvTime, 1e-4));
        const double f = spec.f0 * pe;
        phase += 2.0 * kPi * f / sr;
        phaseSub += 2.0 * kPi * (spec.f0 * spec.subMult) / sr;

        const double bodyDec = std::exp(-t / std::max((double)spec.bodyDecay, 1e-4));
        const double bodyEnv = std::pow(bodyDec, spec.bodyCurve);

        double v = std::sin(phase) * bodyEnv;
        if (spec.subAmt > 0.f) v += (float)(spec.subAmt * std::sin(phaseSub) * std::exp(-t / std::max((double)spec.bodyDecay * 1.4, 1e-4)));

        if (spec.clickAmt > 0.f) {
            const double nz = rng.range(-1.0, 1.0);
            const double c = clickBp.process(nz) * std::exp(-t / std::max((double)spec.clickDecay, 1e-5));
            v += spec.clickAmt * c * 2.2;
        }
        if (spec.noiseAmt > 0.f) {
            const double nz = rng.range(-1.0, 1.0);
            const double c = noiseBp.process(nz) * std::exp(-t / std::max((double)spec.noiseDecay, 1e-4));
            v += spec.noiseAmt * c * 2.0;
        }
        if (spec.swell > 0.f) {
            const double sw = std::pow((double)i / (double)n, 1.0 + spec.swell * 3.0);
            v *= sw;
        }
        if (spec.drive > 0.f) {
            const SatMode m = spec.satMode == 0 ? SatMode::SoftClip
                              : spec.satMode == 1 ? SatMode::HardClip
                              : spec.satMode == 2 ? SatMode::Wavefold
                                                 : SatMode::AsymWaveshaper;
            v = saturate(v, m, 1.0 + spec.drive * 8.0, 0.35, 0.0);
        }
        if (std::fabs(spec.tilt) > 0.01f) {
            if (spec.tilt > 0.f) tiltBright.set(BiquadType::HighShelf, 2500.f, 0.707, spec.tilt, sr);
            else tiltDark.set(BiquadType::LowShelf, 900.f, 0.707, -spec.tilt, sr);
        }
        v = hp.process(v);
        v = lp.process(v);
        out[(size_t)i] = (float)v;
    }

    // tail fade to avoid clicks at the buffer end
    const int fade = std::min(n, (int)(0.01 * sr));
    for (int i = 0; i < fade; ++i) {
        const double g = 0.5 - 0.5 * std::cos(kPi * (double)i / (double)fade);
        out[(size_t)(n - 1 - i)] *= (float)g;
    }
    if (spec.reverse > 0.f) reverseBuffer(out);
    normalizeTo(out, 1.0);
    for (auto& v : out) v *= spec.level;
    return out;
}

// ---------------------------------------------------------------- styles
namespace {

void rule(SlotRule& r, double enabled, double volA, double volB, double pitchA, double pitchB,
          double strA = 1.0, double strB = 1.0) {
    r.enabledProb = (float)enabled;
    r.volDb[0] = (float)volA; r.volDb[1] = (float)volB;
    r.pitchSemi[0] = (float)pitchA; r.pitchSemi[1] = (float)pitchB;
    r.stretch[0] = (float)strA; r.stretch[1] = (float)strB;
}

StyleDef makeStyle(const char* name, const char* blurb, float bpmA, float bpmB,
                   float tuneA, float tuneB, float decA, float decB,
                   float clickA, float clickB, float driveA, float driveB,
                   float subA, float subB, float crunchA, float crunchB,
                   float tailA, float tailB, float tiltA, float tiltB,
                   const int* chain) {
    StyleDef s{};
    s.name = name;
    s.blurb = blurb;
    s.bpm[0] = bpmA; s.bpm[1] = bpmB;
    s.bodyTune[0] = tuneA; s.bodyTune[1] = tuneB;
    s.decay[0] = decA; s.decay[1] = decB;
    s.clickAmt[0] = clickA; s.clickAmt[1] = clickB;
    s.drive[0] = driveA; s.drive[1] = driveB;
    s.subAmt[0] = subA; s.subAmt[1] = subB;
    s.crunchAmt[0] = crunchA; s.crunchAmt[1] = crunchB;
    s.tailAmt[0] = tailA; s.tailAmt[1] = tailB;
    s.tilt[0] = tiltA; s.tilt[1] = tiltB;
    for (int i = 0; i < 4; ++i) s.fxChain[i] = chain[i];

    rule(s.slots[(int)Slot::Sub], 0.35, -6.0, -1.0, -2.0, 2.0);
    rule(s.slots[(int)Slot::Punch], 1.00, -3.0, 1.0, -2.0, 2.0);
    rule(s.slots[(int)Slot::Crunch], 0.45, -14.0, -5.0, -3.0, 3.0);
    rule(s.slots[(int)Slot::Rumble], 0.30, -12.0, -4.0, -2.0, 2.0);
    rule(s.slots[(int)Slot::Top], 0.60, -18.0, -7.0, -3.0, 3.0);
    rule(s.slots[(int)Slot::Enhancer], 0.40, -16.0, -6.0, -2.0, 2.0);
    return s;
}

std::vector<StyleDef> buildStyles() {
    std::vector<StyleDef> v;
    const int freeb[] = {0, 3, 4, 7};
    const int rum[] = {0, 6, 7, 3};
    const int rev[] = {0, 5, 7, 3};
    const int ind[] = {0, 1, 3, 0};
    const int psy[] = {0, 1, 6, 3};
    const int sch[] = {0, 1, 3, 5};
    const int clr[] = {2, 3, 4, 7};
    const int nws[] = {1, 2, 3, 4};
    const int raw[] = {0, 1, 8, 5};

    // 0 - free build: no genre rules, everything stays open
    v.push_back(makeStyle("Free Build", "No genre rules - full manual control over every part.",
                          120, 150, 40, 70, 0.12, 0.50, 0.20, 0.80, 0.00, 0.60, 0.20, 0.70,
                          0.10, 0.40, 0.10, 0.40, -2.0, 2.0, freeb));
    // 1 - rumble
    v.push_back(makeStyle("Rumble", "Long, low, sub-heavy rumble with a noisy body.",
                          125, 138, 42, 50, 0.45, 0.80, 0.05, 0.20, 0.10, 0.40, 0.60, 1.00,
                          0.20, 0.50, 0.30, 0.60, -4.0, -2.0, rum));
    // 2 - reverse bass
    v.push_back(makeStyle("Reverse Bass", "Reversed swell into a heavy sub. Peak time pressure.",
                          128, 138, 40, 48, 0.40, 0.70, 0.05, 0.20, 0.10, 0.35, 0.50, 0.90,
                          0.05, 0.20, 0.60, 1.00, -3.0, -1.0, rev));
    // 3 - industrial
    v.push_back(makeStyle("Industrial", "Hard, saturated, mid-heavy. Classic warehouse techno.",
                          130, 145, 48, 56, 0.18, 0.28, 0.20, 0.50, 0.35, 0.70, 0.20, 0.50,
                          0.10, 0.35, 0.10, 0.30, -1.0, 1.0, ind));
    // 4 - psy
    v.push_back(makeStyle("Psy", "Driving acid rolls: distorted, tight and rolling.",
                          135, 150, 45, 60, 0.12, 0.20, 0.40, 0.80, 0.60, 1.00, 0.10, 0.40,
                          0.20, 0.50, 0.10, 0.30, 0.0, 3.0, psy));
    // 5 - schranz
    v.push_back(makeStyle("Schranz", "Tight, clicky, rolling. Built for fast 16th patterns.",
                          136, 150, 55, 70, 0.10, 0.16, 0.40, 0.80, 0.20, 0.60, 0.00, 0.20,
                          0.15, 0.40, 0.05, 0.20, 1.0, 3.0, sch));
    // 6 - rumble clean
    v.push_back(makeStyle("Rumble Clean", "Rumble without saturation. Tight and controlled.",
                          125, 135, 45, 52, 0.35, 0.60, 0.10, 0.30, 0.00, 0.08, 0.50, 0.80,
                          0.15, 0.35, 0.20, 0.45, -3.0, -1.0, clr));
    // 7 - newstyle
    v.push_back(makeStyle("Newstyle", "Bright 909-style click with a fat punch.",
                          128, 140, 50, 58, 0.20, 0.32, 0.50, 0.90, 0.05, 0.25, 0.15, 0.40,
                          0.10, 0.30, 0.05, 0.20, 1.0, 3.0, nws));
    // 8 - rawstyle
    v.push_back(makeStyle("Rawstyle", "Raw and lo-fi: unpolished, dirty and direct.",
                          128, 142, 45, 70, 0.15, 0.35, 0.30, 0.70, 0.30, 0.80, 0.20, 0.60,
                          0.25, 0.60, 0.15, 0.40, -3.0, 1.0, raw));

    // per style slot tweaks
    v[0].slots[(int)Slot::Sub].enabledProb = 0.85f;
    v[0].slots[(int)Slot::Punch].enabledProb = 1.00f;
    v[0].slots[(int)Slot::Crunch].enabledProb = 0.75f;
    v[0].slots[(int)Slot::Rumble].enabledProb = 0.70f;
    v[0].slots[(int)Slot::Top].enabledProb = 0.80f;
    v[0].slots[(int)Slot::Enhancer].enabledProb = 0.70f;

    v[1].slots[(int)Slot::Rumble].enabledProb = 0.95f;
    v[1].slots[(int)Slot::Sub].enabledProb = 0.85f;
    v[1].slots[(int)Slot::Crunch].enabledProb = 0.60f;

    v[2].slots[(int)Slot::Sub].enabledProb = 0.95f;
    v[2].slots[(int)Slot::Enhancer].enabledProb = 0.95f;
    v[2].slots[(int)Slot::Top].enabledProb = 0.20f;

    v[3].slots[(int)Slot::Crunch].enabledProb = 0.70f;
    v[3].slots[(int)Slot::Sub].enabledProb = 0.45f;

    v[4].slots[(int)Slot::Sub].enabledProb = 0.30f;
    v[4].slots[(int)Slot::Crunch].enabledProb = 0.70f;
    v[4].slots[(int)Slot::Top].enabledProb = 0.55f;

    v[5].slots[(int)Slot::Crunch].enabledProb = 0.65f;
    v[5].slots[(int)Slot::Top].enabledProb = 0.85f;
    v[5].slots[(int)Slot::Sub].enabledProb = 0.15f;

    v[6].slots[(int)Slot::Rumble].enabledProb = 0.85f;
    v[6].slots[(int)Slot::Sub].enabledProb = 0.80f;
    v[6].slots[(int)Slot::Crunch].enabledProb = 0.40f;

    v[7].slots[(int)Slot::Top].enabledProb = 0.95f;
    v[7].slots[(int)Slot::Crunch].enabledProb = 0.55f;

    v[8].slots[(int)Slot::Sub].enabledProb = 0.55f;
    v[8].slots[(int)Slot::Rumble].enabledProb = 0.40f;
    v[8].slots[(int)Slot::Top].enabledProb = 0.40f;
    v[8].slots[(int)Slot::Crunch].enabledProb = 0.55f;
    return v;
}
}  // namespace

int styleCount() {
    static const int n = (int)buildStyles().size();
    return n;
}

const StyleDef& styleDef(int index) {
    static const std::vector<StyleDef> styles = buildStyles();
    const int i = ((index % (int)styles.size()) + (int)styles.size()) % (int)styles.size();
    return styles[(size_t)i];
}

PartSpec makePartSpec(const StyleDef& st, Slot slot, Rng& rng) {
    PartSpec p;
    const float tune = (float)rng.range(st.bodyTune[0], st.bodyTune[1]);
    const float dec = (float)rng.range(st.decay[0], st.decay[1]);
    const float drive = (float)rng.range(st.drive[0], st.drive[1]);
    const float sub = (float)rng.range(st.subAmt[0], st.subAmt[1]);
    const float crunch = (float)rng.range(st.crunchAmt[0], st.crunchAmt[1]);
    const float click = (float)rng.range(st.clickAmt[0], st.clickAmt[1]);
    const float tail = (float)rng.range(st.tailAmt[0], st.tailAmt[1]);
    const float tilt = (float)rng.range(st.tilt[0], st.tilt[1]);

    switch (slot) {
        case Slot::Sub:
            p.f0 = tune;
            p.subMult = 0.5f;
            p.subAmt = 0.9f;
            p.bodyDecay = dec * 1.5f;
            p.pitchEnvAmount = 1.6f;
            p.pitchEnvTime = 0.05f;
            p.dur = std::max(0.35f, p.bodyDecay * 2.4f);
            p.level = 0.85f;
            p.tilt = tilt - 1.0f;
            break;
        case Slot::Punch:
            p.f0 = tune;
            p.pitchEnvAmount = (float)rng.range(3.5, 7.0);
            p.pitchEnvTime = (float)rng.range(0.018, 0.045);
            p.bodyDecay = dec;
            p.bodyCurve = (float)rng.range(0.85, 1.35);
            p.drive = drive;
            p.subAmt = sub * 0.35f;
            p.subMult = 0.5f;
            p.clickAmt = click * 0.6f;
            p.clickFreq = (float)rng.range(1800.0, 4200.0);
            p.dur = std::max(0.25f, dec * 2.2f);
            p.level = 1.0f;
            p.tilt = tilt;
            p.satMode = drive > 0.6f ? 1 : 0;
            break;
        case Slot::Crunch:
            p.f0 = tune * 2.0f;
            p.noiseAmt = 0.8f + crunch * 0.6f;
            p.noiseFreq = (float)rng.range(500.0, 3200.0);
            p.noiseDecay = (float)rng.range(0.012, 0.07);
            p.noiseQ = (float)rng.range(0.7, 2.2);
            p.clickAmt = click * 0.5f;
            p.clickFreq = (float)rng.range(2500.0, 6500.0);
            p.bodyDecay = dec * 0.5f;
            p.dur = std::max(0.12f, dec);
            p.level = 0.55f;
            p.tilt = tilt + 1.0f;
            break;
        case Slot::Rumble:
            p.f0 = tune * 0.5f;
            p.bodyDecay = dec * 2.0f;
            p.pitchEnvAmount = 1.8f;
            p.pitchEnvTime = 0.06f;
            p.noiseAmt = 0.55f + crunch * 0.5f;
            p.noiseFreq = (float)rng.range(90.0, 420.0);
            p.noiseDecay = (float)rng.range(0.15, 0.55);
            p.noiseQ = 0.8f;
            p.lp = (float)rng.range(220.0, 700.0);
            p.dur = std::max(0.5f, dec * 2.4f);
            p.level = 0.7f;
            p.tilt = tilt - 2.0f;
            break;
        case Slot::Top:
            p.f0 = tune * 3.0f;
            p.clickAmt = 0.8f + click * 0.6f;
            p.clickFreq = (float)rng.range(3200.0, 8000.0);
            p.clickDecay = (float)rng.range(0.0015, 0.006);
            p.noiseAmt = 0.15f;
            p.noiseFreq = 6000.0f;
            p.noiseDecay = 0.004f;
            p.bodyDecay = 0.02f;
            p.dur = 0.12f;
            p.level = 0.45f;
            p.tilt = tilt + 2.0f;
            break;
        case Slot::Enhancer:
            p.f0 = tune * 0.5f;
            p.reverse = 1.f;
            p.noiseAmt = 0.35f + tail * 0.5f;
            p.noiseFreq = (float)rng.range(150.0, 1400.0);
            p.noiseDecay = (float)rng.range(0.2, 0.7);
            p.bodyDecay = dec * 1.6f;
            p.swell = 0.35f + tail * 0.5f;
            p.dur = (float)rng.range(0.35, 0.9);
            p.level = 0.45f;
            p.tilt = tilt - 1.5f;
            break;
        default: break;
    }
    p.drive = std::max(p.drive, drive * 0.25f);
    return p;
}

}  // namespace kb

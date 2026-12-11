// kb_kick.h - procedural techno kick part synthesis + style ("genre") rules.
#pragma once

#include <string>
#include <vector>

#include "kb_dsp.h"

namespace kb {

// Slot roles of a techno kick. Matches the role model of commercial kick builders.
enum class Slot { Sub, Punch, Crunch, Rumble, Top, Enhancer, Count };
inline constexpr int kSlotCount = (int)Slot::Count;

const char* slotName(Slot s);
const char* slotShortName(Slot s);

// A single synthesised kick part (one "layer").
struct PartSpec {
    float f0 = 52.f;             // fundamental / tune in Hz
    float pitchEnvAmount = 5.f;  // start frequency multiplier
    float pitchEnvTime = 0.03f;  // pitch envelope time in seconds
    float bodyDecay = 0.2f;      // body amplitude decay time (s)
    float bodyCurve = 1.0f;      // >1 = snappier body
    float subAmt = 0.0f;         // sub-octave sine amount
    float subMult = 0.5f;        // sub frequency multiplier
    float clickAmt = 0.0f;       // transient click amount
    float clickFreq = 2500.f;    // click band centre (Hz)
    float clickDecay = 0.004f;   // click decay time (s)
    float noiseAmt = 0.0f;       // noise / crunch layer amount
    float noiseFreq = 900.f;     // noise band centre (Hz)
    float noiseDecay = 0.05f;    // noise decay time (s)
    float noiseQ = 1.1f;
    float drive = 0.f;           // saturation amount
    int satMode = 0;             // 0 soft, 1 hard, 2 fold, 3 asym
    float hp = 25.f;             // high-pass corner (Hz)
    float lp = 18000.f;          // low-pass corner (Hz)
    float dur = 0.5f;            // rendered length (s)
    float reverse = 0.f;         // 1 = reverse the rendered part (swell)
    float swell = 0.f;           // 0..1 amplitude ramp instead of decay
    float level = 1.f;
    float tilt = 0.f;            // spectral tilt in dB (bright <-> dark)
};

// Renders one part to a mono buffer.
std::vector<float> renderPart(const PartSpec& spec, double sr, uint64_t seed);

// ---------------------------------------------------------------- styles
// "Genre rules": per-style ranges that the randomiser follows.
struct SlotRule {
    float enabledProb = 1.f;
    float volDb[2] = {0.f, 0.f};
    float pitchSemi[2] = {0.f, 0.f};
    float stretch[2] = {1.f, 1.f};
    float extraTight[2] = {0.f, 0.f};  // extra pitch env / click tighten
};

struct StyleDef {
    const char* name;
    const char* blurb;
    float bpm[2];
    SlotRule slots[kSlotCount];
    float bodyTune[2];       // kick body frequency range (Hz)
    float decay[2];          // main body decay range (s)
    float clickAmt[2];
    float drive[2];
    float subAmt[2];
    float crunchAmt[2];
    float tailAmt[2];
    float tilt[2];
    int fxChain[4];          // default FX modules to engage (indices)
};

int styleCount();
const StyleDef& styleDef(int index);

// Generates a part spec for a slot following the style rules.
PartSpec makePartSpec(const StyleDef& st, Slot slot, Rng& rng);

// A named library entry (the plugin keeps the current spec + a display name).
struct PartInstance {
    PartSpec spec;
    std::string name;
    std::string userPath;   // when set, this slot plays a user sample instead
    bool userSample = false;
};

}  // namespace kb

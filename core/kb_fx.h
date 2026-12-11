// kb_fx.h - the 9 FX modules of the Kick Builder rack.
#pragma once

#include <string>
#include <vector>

#include "kb_conv.h"
#include "kb_dsp.h"

namespace kb {

enum class FxType { Distortion = 0, Equalizer, MidSideEq, KickShaper, TransientShaper,
                    Finalizer, Multiband, Filters, Convolver, Count };
inline constexpr int kFxCount = (int)FxType::Count;

const char* fxName(FxType t);
const char* fxShortName(FxType t);

// Band types shared by the EQ and the Mid/Side EQ.
enum class BandType { Bell = 0, LowShelf, HighShelf, LowCut, HighCut, Notch, Count };

struct EqBand {
    int type = (int)BandType::Bell;
    float freq = 1000.f;
    float gain = 0.f;
    float q = 1.0f;
};

struct DistortionParams {
    int mode = 0;          // 0 soft, 1 hard, 2 waveshaper, 3 asym, 4 wavefold, 5 rectify, 6 foldback
    float drive = 1.0f;
    float asym = 0.3f;
    float bias = 0.0f;
    float ceilingDb = 0.0f;
};

struct EqParams {
    int numBands = 4;
    EqBand bands[12];
};

struct MidSideParams {
    int numBands = 3;
    EqBand bands[12];
};

struct ShaperParams {
    float subBoostDb = 6.f;
    float subBoostFreq = 60.f;
    float monoBelow = 120.f;
    float monoAmount = 1.f;
    float clip = 0.4f;
};

struct TransientParams {
    float attack = 0.5f;
    float hold = 0.2f;
    float decay = 0.5f;
    float amount = 0.5f;
};

struct FinalizerParams {
    float drive = 0.2f;
    float lowShelfDb = 2.f;
    float lowShelfFreq = 80.f;
    float highShelfDb = 1.f;
    float highShelfFreq = 6000.f;
    float hpFreq = 25.f;
    float gainDb = 0.f;
    float width = 1.f;
};

struct MultibandParams {
    float xoverLow = 120.f;
    float xoverHigh = 2000.f;
    float depthUp = 0.5f;
    float timeUp = 0.05f;
    float depthDown = 0.5f;
    float timeDown = 0.15f;
    float upGain[3] = {0.f, 0.f, 0.f};
    float downGain[3] = {0.f, 0.f, 0.f};
};

struct FilterParams {
    int type = 0;          // 0 LP, 1 HP, 2 BP, 3 notch, 4 comb, 5 phaser
    float freq = 200.f;
    float q = 1.0f;
    float slope = 1;       // 1 = 12 dB/oct, 2 = 24 dB/oct
    float lfoRate = 0.3f;
    bool invert = false;
};

struct ConvolverParams {
    int irIndex = 0;
    float mix = 0.25f;
    float envAmount = 0.5f;   // envelope synced to the beat
    float decay = 0.5f;
    float preDelayMs = 0.f;
    int userIrPath = -1;      // index into the user IR table (see FxRack::setUserIr)
};

struct FxModule {
    bool enabled = true;
    float mix = 1.0f;
    int preset = 0;
    std::string presetName = "Init";
    DistortionParams dist;
    EqParams eq;
    MidSideParams msEq;
    ShaperParams shaper;
    TransientParams transient;
    FinalizerParams finalizer;
    MultibandParams multiband;
    FilterParams filter;
    ConvolverParams convolver;
};

// Impulse responses are generated procedurally (8 rooms) and can be replaced by user files.
struct IrBank {
    std::vector<std::vector<float>> irs;
    std::vector<std::string> names;
    void build(double sr);
};

class FxRack {
public:
    void prepare(double sr);
    void setUserIr(int index, const std::vector<float>& ir);
    // Processes the stereo buffers in place, walking the module order.
    void process(const FxModule* modules, const int order[kFxCount],
                 std::vector<float>& l, std::vector<float>& r,
                 double sr, double beatSeconds);
    // Peak that was clipped inside the Kick Shaper / Finalizer (for the GUI indicator).
    float lastClipAmount() const { return lastClip_; }
    IrBank& irBank() { return bank_; }
private:
    IrBank bank_;
    float lastClip_ = 0.f;
    PartitionedConvolver convolver_;
    int convolverIr_ = -1;
};

// Preset handling -----------------------------------------------------------
int fxPresetCount(FxType type);
const char* fxPresetName(FxType type, int index);
void applyFxPreset(FxModule& m, FxType type, int index);

}  // namespace kb

// kb_engine.h - the Kick Builder engine: parts, style rules, randomiser, chaos, analysis.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "kb_dsp.h"
#include "kb_fx.h"
#include "kb_kick.h"

namespace kb {

struct PartParams {
    PartSpec spec;
    std::string name = "Init";
    std::string userPath;
    bool userSample = false;
    float volumeDb = 0.f;
    float pitchSemi = 0.f;
    float stretch = 1.f;
    float pan = 0.f;
    bool mute = false;
    bool solo = false;
    bool locked = false;
    bool enabled = true;
};

struct EngineParams {
    int style = 0;
    float bpm = 132.f;
    bool followHostTempo = true;
    int kickLengthMode = 0;      // 0 = one beat, 1 = full sample
    bool bpmStretch = true;
    int stretchMode = 0;         // 0 = keep pitch, 1 = repitch
    bool playOnRoll = true;
    bool autoGain = true;
    float alignBlend = 0.f;
    int keyTrackOctave = 0;
    float keyConfidence = 0.5f;
    int chaosCount = 0;
    float masterGainDb = 0.f;
    PartParams parts[kSlotCount];
    FxModule modules[kFxCount];
    int order[kFxCount];
    EngineParams();
};

class Engine {
public:
    Engine();
    void prepare(double sr);
    void setParams(const EngineParams& p);
    const EngineParams& params() const { return params_; }
    EngineParams& mutableParams() { return params_; }

    // Style aware randomisation: locked parts are preserved, solo/mute survive.
    void randomize(uint64_t seed);
    void randomizeFx(uint64_t seed);

    // Renders the kick (dry = sum of parts, post = after the FX rack).
    void renderKick(uint64_t seed = 0);

    void noteOn(int midiNote, float velocity, uint64_t seed);

    // Loads a user sample into a slot (WAV). Returns false when the file cannot be read.
    bool loadUserSample(int slot, const std::string& path);
    void clearUserSample(int slot);

    const std::vector<float>& dryL() const { return dryL_; }
    const std::vector<float>& dryR() const { return dryR_; }
    const std::vector<float>& postL() const { return postL_; }
    const std::vector<float>& postR() const { return postR_; }

    std::string detectedKeyName() const { return keyName_; }
    float detectedKeyMidi() const { return keyMidi_; }
    double keyConfidence() const { return keyConf_; }
    float lastPeak() const { return lastPeak_; }
    float lastClip() const { return lastClip_; }
    double sampleRate() const { return sr_; }
    double beatSeconds() const { return 60.0 / std::max(30.0f, params_.bpm); }

    FxRack& rack() { return rack_; }

private:
    std::vector<float> partBuffer(int slot);
    void buildPart(std::vector<float>& outL, std::vector<float>& outR, bool chaosLayer, Rng& rng);

    EngineParams params_;
    FxRack rack_;
    double sr_ = 48000.0;
    std::map<std::string, std::vector<float>> factoryCache_;
    std::map<int, std::vector<float>> userCache_;
    std::vector<float> dryL_, dryR_, postL_, postR_;
    std::string keyName_ = "--";
    float keyMidi_ = 60.f;
    double keyConf_ = 0.0;
    float lastPeak_ = 0.f;
    float lastClip_ = 0.f;
};

}  // namespace kb

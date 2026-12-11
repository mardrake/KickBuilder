#include "KickBuilderProcessor.h"

#include "KickBuilderEditor.h"

namespace {

juce::StringArray styleNames() {
    juce::StringArray names;
    for (int i = 0; i < kb::styleCount(); ++i) names.add(kb::styleDef(i).name);
    return names;
}

juce::StringArray bandNames() {
    juce::StringArray a;
    a.add("Bell"); a.add("Low Shelf"); a.add("High Shelf"); a.add("Low Cut"); a.add("High Cut"); a.add("Notch");
    return a;
}

juce::StringArray distNames() {
    juce::StringArray a;
    a.add("Soft Clip"); a.add("Hard Clip"); a.add("Waveshaper"); a.add("Asym"); a.add("Wavefold"); a.add("Rectify"); a.add("Foldback");
    return a;
}

juce::StringArray filterNames() {
    juce::StringArray a;
    a.add("Low Pass"); a.add("High Pass"); a.add("Band Pass"); a.add("Notch"); a.add("Comb"); a.add("Phaser");
    return a;
}

juce::StringArray slopeNames() {
    juce::StringArray a;
    a.add("12 dB"); a.add("24 dB");
    return a;
}

juce::StringArray lengthNames() {
    juce::StringArray a;
    a.add("1 Beat"); a.add("Full Sample");
    return a;
}

juce::StringArray stretchNames() {
    juce::StringArray a;
    a.add("Keep Pitch"); a.add("Repitch");
    return a;
}

juce::StringArray irNames(const kb::IrBank& bank) {
    juce::StringArray a;
    for (const auto& n : bank.names) a.add(n);
    if (a.isEmpty()) a.add("Init");
    return a;
}

}  // namespace

using PType = KickBuilderProcessor::Binding;
namespace {
constexpr int kFloat = 0, kBool = 1, kChoice = 2;
}

//==============================================================================
// A float parameter with a fixed display precision. The sliders of the editor show
// the text of the parameter, so this is where the number format is defined.
class KbFloatParameter final : public juce::AudioParameterFloat {
public:
    KbFloatParameter (const juce::ParameterID& id, const juce::String& name,
                      float lo, float hi, float def, int decimals)
        : juce::AudioParameterFloat (id, name, juce::NormalisableRange<float> (lo, hi), def),
          decimals_ (decimals) {}

    juce::String getText (float value, int) const override {
        return juce::String (convertFrom0to1 (value), decimals_);
    }

private:
    int decimals_ = 2;
};

KickBuilderProcessor::KickBuilderProcessor()
    // The buses have to be active by default. JUCE 7 switches them off until the
    // host activates them, and the host takes the activation state from the
    // plugin: a plugin with disabled buses would never be activated and would
    // therefore never deliver any audio to the host.
    : juce::AudioProcessor (juce::AudioProcessor::BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {
    buildParameterLayout();
    engine_.prepare(48000.0);
    pullParameters();
}

KickBuilderProcessor::~KickBuilderProcessor() = default;

void KickBuilderProcessor::buildParameterLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    kb::EngineParams& e = engine_.mutableParams();
    bindings_.clear();

    auto bindFloat = [&](const juce::String& id, const juce::String& name, float lo, float hi, float def,
                         std::function<float()> get, std::function<void(float)> set) {
        KickBuilderProcessor::Binding b;
        b.id = id; b.name = name; b.type = kFloat;
        b.lo = lo; b.hi = hi; b.def = def; b.get = std::move(get); b.set = std::move(set);
        bindings_.push_back(b);
    };
    auto bindBool = [&](const juce::String& id, const juce::String& name, bool def,
                        std::function<bool()> get, std::function<void(bool)> set) {
        KickBuilderProcessor::Binding b;
        b.id = id; b.name = name; b.type = kBool;
        b.lo = 0.f; b.hi = 1.f; b.def = def ? 1.f : 0.f;
        b.get = [get] { return get() ? 1.f : 0.f; };
        b.set = [set] (float v) { set(v > 0.5f); };
        bindings_.push_back(b);
    };
    auto bindChoice = [&](const juce::String& id, const juce::String& name, const juce::StringArray& opts, int def,
                          std::function<int()> get, std::function<void(int)> set) {
        KickBuilderProcessor::Binding b;
        b.id = id; b.name = name; b.type = kChoice;
        b.lo = 0.f; b.hi = (float) std::max(1, opts.size() - 1); b.def = (float) def;
        b.choices = opts;
        b.get = [get] { return (float) get(); };
        b.set = [set] (float v) { set((int) std::lround(v)); };
        bindings_.push_back(b);
    };

    // The sliders show the text of the parameter, so the precision is defined here.
    auto decimalsFor = [] (const juce::String& id) -> int {
        if (id == "bpm" || id == "chaos" || id == "keyTrackOctave") return 0;
        if (id == "master") return 1;
        if (id.startsWith ("part")) {
            if (id.endsWith ("_vol") || id.endsWith ("_pitch")) return 1;
            if (id.endsWith ("_stretch")) return 2;
        }
        if (id.startsWith ("fx") && id.endsWith ("_mix")) return 2;
        if (id.endsWith ("_gain")) return 1;
        if (id.endsWith ("_q")) return 2;
        if (id.endsWith ("_freq")) return 0;
        return 2;
    };

    // ---------------------------------------------------------------- global
    bindChoice("style", "Style", styleNames(), 0, [&] { return e.style; }, [&] (int v) { e.style = v; });
    bindFloat("bpm", "BPM", 40.f, 220.f, 132.f, [&] { return e.bpm; }, [&] (float v) { e.bpm = v; });
    bindBool("followTempo", "Follow DAW Tempo", true, [&] { return e.followHostTempo; }, [&] (bool v) { e.followHostTempo = v; });
    bindChoice("kickLength", "Kick Length", lengthNames(), 0, [&] { return e.kickLengthMode; }, [&] (int v) { e.kickLengthMode = v; });
    bindBool("bpmStretch", "BPM Stretch", true, [&] { return e.bpmStretch; }, [&] (bool v) { e.bpmStretch = v; });
    bindChoice("stretchMode", "Stretch Mode", stretchNames(), 0, [&] { return e.stretchMode; }, [&] (int v) { e.stretchMode = v; });
    bindBool("playOnRoll", "Play On Roll", true, [&] { return e.playOnRoll; }, [&] (bool v) { e.playOnRoll = v; });
    bindBool("autoGain", "Auto Gain", true, [&] { return e.autoGain; }, [&] (bool v) { e.autoGain = v; });
    bindFloat("alignBlend", "Align Blend", 0.f, 1.f, 0.f, [&] { return e.alignBlend; }, [&] (float v) { e.alignBlend = v; });
    bindFloat("keyTrackOctave", "Key Track Octave", -2.f, 2.f, 0.f, [&] { return (float) e.keyTrackOctave; }, [&] (float v) { e.keyTrackOctave = (int) v; });
    bindFloat("keyConfidence", "Key Detection", 0.f, 1.f, 0.5f, [&] { return e.keyConfidence; }, [&] (float v) { e.keyConfidence = v; });
    bindFloat("chaos", "Chaos Layers", 0.f, 4.f, 0.f, [&] { return (float) e.chaosCount; }, [&] (float v) { e.chaosCount = (int) v; });
    bindFloat("master", "Master Gain", -12.f, 12.f, 0.f, [&] { return e.masterGainDb; }, [&] (float v) { e.masterGainDb = v; });

    // ---------------------------------------------------------------- parts
    for (int i = 0; i < kb::kSlotCount; ++i) {
        const juce::String pfx = "part" + juce::String(i);
        const int s = i;
        bindBool(pfx + "_on", "Part " + juce::String(i) + " On", true, [&, s] { return e.parts[s].enabled; }, [&, s] (bool v) { e.parts[s].enabled = v; });
        bindFloat(pfx + "_vol", "Part " + juce::String(i) + " Volume", -60.f, 10.f, 0.f, [&, s] { return e.parts[s].volumeDb; }, [&, s] (float v) { e.parts[s].volumeDb = v; });
        bindFloat(pfx + "_pitch", "Part " + juce::String(i) + " Pitch", -24.f, 24.f, 0.f, [&, s] { return e.parts[s].pitchSemi; }, [&, s] (float v) { e.parts[s].pitchSemi = v; });
        bindFloat(pfx + "_stretch", "Part " + juce::String(i) + " Stretch", 0.25f, 8.f, 1.f, [&, s] { return e.parts[s].stretch; }, [&, s] (float v) { e.parts[s].stretch = v; });
        bindBool(pfx + "_mute", "Part " + juce::String(i) + " Mute", false, [&, s] { return e.parts[s].mute; }, [&, s] (bool v) { e.parts[s].mute = v; });
        bindBool(pfx + "_solo", "Part " + juce::String(i) + " Solo", false, [&, s] { return e.parts[s].solo; }, [&, s] (bool v) { e.parts[s].solo = v; });
        bindBool(pfx + "_lock", "Part " + juce::String(i) + " Lock", false, [&, s] { return e.parts[s].locked; }, [&, s] (bool v) { e.parts[s].locked = v; });
    }

    // ---------------------------------------------------------------- fx rack
    for (int i = 0; i < kb::kFxCount; ++i) {
        const juce::String pfx = "fx" + juce::String(i);
        const int m = i;
        bindBool(pfx + "_on", "FX " + juce::String(i) + " On", true, [&, m] { return e.modules[m].enabled; }, [&, m] (bool v) { e.modules[m].enabled = v; });
        bindFloat(pfx + "_mix", "FX " + juce::String(i) + " Mix", 0.f, 1.f, 1.f, [&, m] { return e.modules[m].mix; }, [&, m] (float v) { e.modules[m].mix = v; });
    }

    // distortion
    {
        auto& d = e.modules[(int) kb::FxType::Distortion].dist;
        bindChoice("dist_mode", "Distortion Mode", distNames(), 0, [&] { return d.mode; }, [&] (int v) { d.mode = v; });
        bindFloat("dist_drive", "Distortion Drive", 0.2f, 20.f, 1.f, [&] { return d.drive; }, [&] (float v) { d.drive = v; });
        bindFloat("dist_asym", "Distortion Asymmetry", 0.f, 0.95f, 0.3f, [&] { return d.asym; }, [&] (float v) { d.asym = v; });
        bindFloat("dist_bias", "Distortion Bias", -1.f, 1.f, 0.f, [&] { return d.bias; }, [&] (float v) { d.bias = v; });
        bindFloat("dist_ceil", "Distortion Ceiling", -12.f, 0.f, 0.f, [&] { return d.ceilingDb; }, [&] (float v) { d.ceilingDb = v; });
    }
    // equaliser
    {
        auto& eq = e.modules[(int) kb::FxType::Equalizer].eq;
        bindFloat("eq_bands", "EQ Bands", 0.f, 8.f, 4.f, [&] { return (float) eq.numBands; }, [&] (float v) { eq.numBands = (int) v; });
        for (int b = 0; b < 8; ++b) {
            const int i = b;
            bindChoice("eq" + juce::String(i) + "_type", "EQ Band " + juce::String(i), bandNames(), 0,
                       [&, i] { return eq.bands[i].type; }, [&, i] (int v) { eq.bands[i].type = v; });
            bindFloat("eq" + juce::String(i) + "_freq", "EQ Band " + juce::String(i) + " Freq", 20.f, 20000.f, 1000.f,
                      [&, i] { return eq.bands[i].freq; }, [&, i] (float v) { eq.bands[i].freq = v; });
            bindFloat("eq" + juce::String(i) + "_gain", "EQ Band " + juce::String(i) + " Gain", -18.f, 18.f, 0.f,
                      [&, i] { return eq.bands[i].gain; }, [&, i] (float v) { eq.bands[i].gain = v; });
            bindFloat("eq" + juce::String(i) + "_q", "EQ Band " + juce::String(i) + " Q", 0.1f, 12.f, 1.f,
                      [&, i] { return eq.bands[i].q; }, [&, i] (float v) { eq.bands[i].q = v; });
        }
    }
    // mid/side equaliser
    {
        auto& ms = e.modules[(int) kb::FxType::MidSideEq].msEq;
        bindFloat("ms_bands", "M/S Bands", 0.f, 4.f, 3.f, [&] { return (float) ms.numBands; }, [&] (float v) { ms.numBands = (int) v; });
        for (int b = 0; b < 4; ++b) {
            const int i = b;
            bindChoice("ms" + juce::String(i) + "_type", "M/S Band " + juce::String(i), bandNames(), 0,
                       [&, i] { return ms.bands[i].type; }, [&, i] (int v) { ms.bands[i].type = v; });
            bindFloat("ms" + juce::String(i) + "_freq", "M/S Band " + juce::String(i) + " Freq", 20.f, 20000.f, 1000.f,
                      [&, i] { return ms.bands[i].freq; }, [&, i] (float v) { ms.bands[i].freq = v; });
            bindFloat("ms" + juce::String(i) + "_gain", "M/S Band " + juce::String(i) + " Gain", -18.f, 18.f, 0.f,
                      [&, i] { return ms.bands[i].gain; }, [&, i] (float v) { ms.bands[i].gain = v; });
            bindFloat("ms" + juce::String(i) + "_q", "M/S Band " + juce::String(i) + " Q", 0.1f, 12.f, 1.f,
                      [&, i] { return ms.bands[i].q; }, [&, i] (float v) { ms.bands[i].q = v; });
        }
    }
    // kick shaper
    {
        auto& sh = e.modules[(int) kb::FxType::KickShaper].shaper;
        bindFloat("sh_boost", "Shaper Sub Boost", -12.f, 24.f, 6.f, [&] { return sh.subBoostDb; }, [&] (float v) { sh.subBoostDb = v; });
        bindFloat("sh_boostfreq", "Shaper Sub Freq", 20.f, 200.f, 60.f, [&] { return sh.subBoostFreq; }, [&] (float v) { sh.subBoostFreq = v; });
        bindFloat("sh_mono", "Shaper Mono Below", 40.f, 300.f, 120.f, [&] { return sh.monoBelow; }, [&] (float v) { sh.monoBelow = v; });
        bindFloat("sh_monoamt", "Shaper Mono Amount", 0.f, 1.f, 1.f, [&] { return sh.monoAmount; }, [&] (float v) { sh.monoAmount = v; });
        bindFloat("sh_clip", "Shaper Clip", 0.f, 1.f, 0.4f, [&] { return sh.clip; }, [&] (float v) { sh.clip = v; });
    }
    // transient shaper
    {
        auto& tr = e.modules[(int) kb::FxType::TransientShaper].transient;
        bindFloat("tr_attack", "Transient Attack", 0.f, 1.f, 0.5f, [&] { return tr.attack; }, [&] (float v) { tr.attack = v; });
        bindFloat("tr_hold", "Transient Hold", 0.f, 1.f, 0.2f, [&] { return tr.hold; }, [&] (float v) { tr.hold = v; });
        bindFloat("tr_decay", "Transient Decay", 0.f, 1.f, 0.5f, [&] { return tr.decay; }, [&] (float v) { tr.decay = v; });
        bindFloat("tr_amount", "Transient Amount", 0.f, 1.f, 0.5f, [&] { return tr.amount; }, [&] (float v) { tr.amount = v; });
    }
    // finalizer
    {
        auto& fi = e.modules[(int) kb::FxType::Finalizer].finalizer;
        bindFloat("fin_drive", "Finalizer Drive", 0.f, 1.f, 0.2f, [&] { return fi.drive; }, [&] (float v) { fi.drive = v; });
        bindFloat("fin_low", "Finalizer Low Shelf", -12.f, 12.f, 2.f, [&] { return fi.lowShelfDb; }, [&] (float v) { fi.lowShelfDb = v; });
        bindFloat("fin_lowfreq", "Finalizer Low Freq", 20.f, 300.f, 80.f, [&] { return fi.lowShelfFreq; }, [&] (float v) { fi.lowShelfFreq = v; });
        bindFloat("fin_high", "Finalizer High Shelf", -12.f, 12.f, 1.f, [&] { return fi.highShelfDb; }, [&] (float v) { fi.highShelfDb = v; });
        bindFloat("fin_highfreq", "Finalizer High Freq", 1000.f, 16000.f, 6000.f, [&] { return fi.highShelfFreq; }, [&] (float v) { fi.highShelfFreq = v; });
        bindFloat("fin_hp", "Finalizer HPF", 10.f, 200.f, 25.f, [&] { return fi.hpFreq; }, [&] (float v) { fi.hpFreq = v; });
        bindFloat("fin_gain", "Finalizer Gain", -12.f, 12.f, 0.f, [&] { return fi.gainDb; }, [&] (float v) { fi.gainDb = v; });
        bindFloat("fin_width", "Finalizer Width", 0.f, 2.f, 1.f, [&] { return fi.width; }, [&] (float v) { fi.width = v; });
    }
    // multiband
    {
        auto& mb = e.modules[(int) kb::FxType::Multiband].multiband;
        bindFloat("mb_low", "Multiband Low Crossover", 40.f, 500.f, 120.f, [&] { return mb.xoverLow; }, [&] (float v) { mb.xoverLow = v; });
        bindFloat("mb_high", "Multiband High Crossover", 500.f, 12000.f, 2000.f, [&] { return mb.xoverHigh; }, [&] (float v) { mb.xoverHigh = v; });
        bindFloat("mb_depthup", "Multiband Up Depth", 0.f, 1.f, 0.5f, [&] { return mb.depthUp; }, [&] (float v) { mb.depthUp = v; });
        bindFloat("mb_timeup", "Multiband Up Time", 0.001f, 0.5f, 0.05f, [&] { return mb.timeUp; }, [&] (float v) { mb.timeUp = v; });
        bindFloat("mb_depthdown", "Multiband Down Depth", 0.f, 1.f, 0.5f, [&] { return mb.depthDown; }, [&] (float v) { mb.depthDown = v; });
        bindFloat("mb_timedown", "Multiband Down Time", 0.001f, 1.f, 0.15f, [&] { return mb.timeDown; }, [&] (float v) { mb.timeDown = v; });
        for (int b = 0; b < 3; ++b) {
            const int i = b;
            bindFloat("mb_up" + juce::String(i), "Multiband Up " + juce::String(i), -12.f, 12.f, 0.f,
                      [&, i] { return mb.upGain[i]; }, [&, i] (float v) { mb.upGain[i] = v; });
            bindFloat("mb_down" + juce::String(i), "Multiband Down " + juce::String(i), -12.f, 12.f, 0.f,
                      [&, i] { return mb.downGain[i]; }, [&, i] (float v) { mb.downGain[i] = v; });
        }
    }
    // filters
    {
        auto& fl = e.modules[(int) kb::FxType::Filters].filter;
        bindChoice("flt_type", "Filter Type", filterNames(), 0, [&] { return fl.type; }, [&] (int v) { fl.type = v; });
        bindFloat("flt_freq", "Filter Freq", 20.f, 18000.f, 200.f, [&] { return fl.freq; }, [&] (float v) { fl.freq = v; });
        bindFloat("flt_q", "Filter Q", 0.1f, 20.f, 1.f, [&] { return fl.q; }, [&] (float v) { fl.q = v; });
        bindChoice("flt_slope", "Filter Slope", slopeNames(), 0, [&] { return fl.slope - 1; }, [&] (int v) { fl.slope = v + 1; });
        bindFloat("flt_lfo", "Filter LFO", 0.05f, 8.f, 0.3f, [&] { return fl.lfoRate; }, [&] (float v) { fl.lfoRate = v; });
        bindBool("flt_invert", "Filter Invert", false, [&] { return fl.invert; }, [&] (bool v) { fl.invert = v; });
    }
    // convolver
    {
        auto& cv = e.modules[(int) kb::FxType::Convolver].convolver;
        bindChoice("cv_ir", "Convolver IR", irNames(engine_.rack().irBank()), 0, [&] { return cv.irIndex; }, [&] (int v) { cv.irIndex = v; });
        bindFloat("cv_mix", "Convolver Mix", 0.f, 1.f, 0.25f, [&] { return cv.mix; }, [&] (float v) { cv.mix = v; });
        bindFloat("cv_env", "Convolver Beat Env", 0.f, 1.f, 0.5f, [&] { return cv.envAmount; }, [&] (float v) { cv.envAmount = v; });
        bindFloat("cv_decay", "Convolver Decay", 0.f, 1.f, 0.5f, [&] { return cv.decay; }, [&] (float v) { cv.decay = v; });
        bindFloat("cv_pre", "Convolver Pre-delay", 0.f, 200.f, 0.f, [&] { return cv.preDelayMs; }, [&] (float v) { cv.preDelayMs = v; });
    }

    // create the actual parameter objects
    for (const auto& b : bindings_) {
        switch (b.type) {
            case kFloat:
                {
                    layout.add (std::make_unique<KbFloatParameter>(
                        juce::ParameterID (b.id, 1), b.name, b.lo, b.hi, b.def, decimalsFor (b.id)));
                }
                break;
            case kBool:
                layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(b.id, 1), b.name, b.def > 0.5f));
                break;
            case kChoice:
                layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID(b.id, 1), b.name, b.choices, (int) b.def));
                break;
        }
    }

    vts_ = std::make_unique<juce::AudioProcessorValueTreeState>(*this, nullptr, "KBPARAMS", std::move(layout));
}

void KickBuilderProcessor::pullParameters() {
    if (!vts_) return;
    for (const auto& b : bindings_) {
        if (auto* p = vts_->getParameter(b.id)) {
            // The engine works with plain values, the host with normalised ones.
            const float v = b.get ? b.get() : 0.f;
            p->setValueNotifyingHost(p->convertTo0to1(v));
        }
    }
}

void KickBuilderProcessor::pushParameters() {
    if (!vts_) return;
    for (const auto& b : bindings_) {
        if (auto* p = vts_->getParameter(b.id)) {
            const float v = p->convertFrom0to1(p->getValue());
            if (b.set) b.set(v);
        }
    }
}

void KickBuilderProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    hostSampleRate_ = sampleRate;
    hostBlockSize_ = samplesPerBlock;
    engine_.prepare(sampleRate);
    preview_.setSize(2, 4096);
    previewPos_ = 0;
    previewActive_ = false;

    // Render the first kick straight away so that the plugin makes sound as soon
    // as the host starts playing, without waiting for the editor to be opened.
    juce::ScopedLock lock(lock_);
    renderPreviewLocked(false);
}

void KickBuilderProcessor::releaseResources() {}

bool KickBuilderProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    // The kick is generated inside the plugin, so the input side is irrelevant
    // and every output layout with at most two channels can be filled.
    // A disabled output bus has to be accepted as well: JUCE switches the
    // buses off until the host activates them, and rejecting that layout would
    // make the bus negotiation with the host fail.
    for (const auto& out : layouts.outputBuses)
        if (! out.isDisabled() && out.size() > 2)
            return false;

    return true;
}

void KickBuilderProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;

    hostChannels_ = buffer.getNumChannels();

    auto it = midi.begin();
    bool noteOn = false;
    while (it != midi.end()) {
        auto msg = (*it).getMessage();
        if (msg.isNoteOn()) {
            lastVelocity = msg.getFloatVelocity();
            lastNote_ = msg.getNoteNumber();
            noteOn = true;
        }
        ++it;
    }

    if (noteOn)
        noteCounter_++;

    buffer.clear();
    const int numSamples = buffer.getNumSamples();

    juce::ScopedLock lock(lock_);

    // Every note on plays the kick from the beginning, like a one shot synth.
    if (noteOn) {
        // If no kick has been rendered yet (for example the plugin was never
        // opened in an editor), render one now so that the note is not silent.
        if (!hasPreview_.load()) {
            pushParameters();
            renderPreviewLocked(false);
        }

        previewPos_ = 0;
        previewActive_ = true;
    }

    const int previewSamples = preview_.getNumSamples();

    if (previewActive_ && previewSamples > 0) {
        const int pos = std::min(previewPos_, previewSamples - 1);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            const int src = std::min(ch, preview_.getNumChannels() - 1);
            const int n = std::min(numSamples, previewSamples - pos);
            if (n > 0) buffer.copyFrom(ch, 0, preview_, src, pos, n);
        }

        const int newPos = pos + numSamples;
        if (newPos >= previewSamples) {
            previewPos_ = 0;
            previewActive_ = false;   // the kick is over, stay silent until the next note
        } else {
            previewPos_ = newPos;
        }
    }

    // Level of the signal that leaves the plugin (for the meter in the interface).
    float peak = 0.f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            peak = std::max (peak, std::abs (buffer.getSample (ch, i)));

    outputPeak_ = peak;
    previewPlaying = previewActive_;
}

void KickBuilderProcessor::roll() {
    juce::ScopedLock lock(lock_);
    seed_ = seed_ * 6364136223846793005ULL + 1442695040888963407ULL;
    engine_.randomize(seed_);
    pullParameters();          // reflect the randomised part values in the host
    renderPreviewLocked(true);

    if (engine_.params().playOnRoll) {
        previewPos_ = 0;
        previewActive_ = true;   // audition the new kick
    }
}

void KickBuilderProcessor::refreshPreview() {
    juce::ScopedLock lock(lock_);
    renderPreviewLocked(true);
}

void KickBuilderProcessor::renderPreviewLocked(bool notifyEditor) {
    pushParameters();
    engine_.renderKick(seed_);
    const auto& l = engine_.postL();
    const auto& r = engine_.postR();
    const int n = (int) l.size();
    preview_.setSize(2, std::max(1, n), false, false);
    preview_.clear();
    for (int i = 0; i < n; ++i) {
        preview_.setSample(0, i, l[(size_t) i]);
        preview_.setSample(1, i, r[(size_t) i]);
    }
    previewPos_ = 0;
    hasPreview_ = true;
    if (notifyEditor && onKickRendered) onKickRendered();
}

void KickBuilderProcessor::setPartSample(int slot, const juce::String& path) {
    juce::ScopedLock lock(lock_);
    if (path.isEmpty()) {
        engine_.clearUserSample(slot);
    } else if (engine_.loadUserSample(slot, path.toStdString())) {
        engine_.mutableParams().parts[slot].name = juce::File(path).getFileNameWithoutExtension().toStdString();
    }
    renderPreviewLocked(true);
}

juce::AudioProcessorEditor* KickBuilderProcessor::createEditor() {
    return new KickBuilderEditor(*this);
}

void KickBuilderProcessor::getStateInformation(juce::MemoryBlock& destData) {
    juce::XmlElement xml("KickBuilderState");
    xml.addChildElement(vts_->copyState().createXml().release());
    auto& e = engine_.params();
    auto* extra = xml.createNewChildElement("Extra");
    for (int i = 0; i < kb::kSlotCount; ++i) {
        auto* p = extra->createNewChildElement("Part");
        p->setAttribute("slot", i);
        p->setAttribute("name", e.parts[i].name);
        p->setAttribute("path", e.parts[i].userPath);
        p->setAttribute("user", (int) e.parts[i].userSample);
        const auto& s = e.parts[i].spec;
        auto* sp = p->createNewChildElement("Spec");
        sp->setAttribute("f0", s.f0);
        sp->setAttribute("pe", s.pitchEnvAmount);
        sp->setAttribute("pt", s.pitchEnvTime);
        sp->setAttribute("bd", s.bodyDecay);
        sp->setAttribute("bc", s.bodyCurve);
        sp->setAttribute("sa", s.subAmt);
        sp->setAttribute("sm", s.subMult);
        sp->setAttribute("ca", s.clickAmt);
        sp->setAttribute("cf", s.clickFreq);
        sp->setAttribute("cd", s.clickDecay);
        sp->setAttribute("na", s.noiseAmt);
        sp->setAttribute("nf", s.noiseFreq);
        sp->setAttribute("nd", s.noiseDecay);
        sp->setAttribute("nq", s.noiseQ);
        sp->setAttribute("smode", s.satMode);
        sp->setAttribute("drive", s.drive);
        sp->setAttribute("hp", s.hp);
        sp->setAttribute("lp", s.lp);
        sp->setAttribute("dur", s.dur);
        sp->setAttribute("rev", s.reverse);
        sp->setAttribute("swell", s.swell);
        sp->setAttribute("tilt", s.tilt);
    }
    auto* ord = extra->createNewChildElement("Order");
    for (int i = 0; i < kb::kFxCount; ++i) ord->setAttribute(juce::String(i), e.order[i]);
    copyXmlToBinary(xml, destData);
}

void KickBuilderProcessor::setStateInformation(const void* data, int sizeInBytes) {
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml == nullptr) return;
    if (auto* state = xml->getChildByName("state")) {
        vts_->replaceState(juce::ValueTree::fromXml(*state));
    }
    if (auto* extra = xml->getChildByName("Extra")) {
        auto& e = engine_.mutableParams();
        for (auto* p = extra->getChildByName("Part"); p != nullptr; p = p->getNextElement()) {
            if (!p->hasTagName("Part")) continue;
            const int slot = p->getIntAttribute("slot", -1);
            if (slot < 0 || slot >= kb::kSlotCount) continue;
            e.parts[slot].name = p->getStringAttribute("name").toStdString();
            const juce::String path = p->getStringAttribute("path");
            e.parts[slot].userPath = path.toStdString();
            e.parts[slot].userSample = p->getIntAttribute("user") != 0;
            if (auto* sp = p->getChildByName("Spec")) {
                auto& s = e.parts[slot].spec;
                s.f0 = (float) sp->getDoubleAttribute("f0");
                s.pitchEnvAmount = (float) sp->getDoubleAttribute("pe");
                s.pitchEnvTime = (float) sp->getDoubleAttribute("pt");
                s.bodyDecay = (float) sp->getDoubleAttribute("bd");
                s.bodyCurve = (float) sp->getDoubleAttribute("bc");
                s.subAmt = (float) sp->getDoubleAttribute("sa");
                s.subMult = (float) sp->getDoubleAttribute("sm");
                s.clickAmt = (float) sp->getDoubleAttribute("ca");
                s.clickFreq = (float) sp->getDoubleAttribute("cf");
                s.clickDecay = (float) sp->getDoubleAttribute("cd");
                s.noiseAmt = (float) sp->getDoubleAttribute("na");
                s.noiseFreq = (float) sp->getDoubleAttribute("nf");
                s.noiseDecay = (float) sp->getDoubleAttribute("nd");
                s.noiseQ = (float) sp->getDoubleAttribute("nq");
                s.satMode = sp->getIntAttribute("smode");
                s.drive = (float) sp->getDoubleAttribute("drive");
                s.hp = (float) sp->getDoubleAttribute("hp");
                s.lp = (float) sp->getDoubleAttribute("lp");
                s.dur = (float) sp->getDoubleAttribute("dur");
                s.reverse = (float) sp->getDoubleAttribute("rev");
                s.swell = (float) sp->getDoubleAttribute("swell");
                s.tilt = (float) sp->getDoubleAttribute("tilt");
            }
            if (e.parts[slot].userSample && !e.parts[slot].userPath.empty())
                engine_.loadUserSample(slot, e.parts[slot].userPath);
        }
        if (auto* ord = extra->getChildByName("Order")) {
            for (int i = 0; i < kb::kFxCount; ++i) e.order[i] = ord->getIntAttribute(juce::String(i), i);
        }
    }
    pullParameters();

    // A restored session must sound exactly like the one that was saved.
    juce::ScopedLock lock(lock_);
    renderPreviewLocked(true);
}

//==============================================================================
// The VST3 wrapper looks this up to build the plugin instance.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new KickBuilderProcessor();
}

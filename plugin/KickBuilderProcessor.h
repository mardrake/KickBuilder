// KickBuilderProcessor.h - JUCE audio processor wrapper around the kb::Engine.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "JuceCompat.h"
#include "../core/kb_engine.h"

class KickBuilderProcessor : public juce::AudioProcessor {
public:
    KickBuilderProcessor();
    ~KickBuilderProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Kick Builder"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    kb::Engine& engine() { return engine_; }
    const kb::Engine& engine() const { return engine_; }
    juce::AudioProcessorValueTreeState& state() { return *vts_; }
    juce::AudioProcessorValueTreeState& state() const { return *vts_; }

    // Rolls a new kick in the current style and refreshes the preview.
    void roll();
    void refreshPreview();

    // Renders the kick into the preview buffer. Thread safe: takes the lock.
    void renderPreviewLocked (bool notifyEditor);
    void setPartSample(int slot, const juce::String& path);
    // Pushes the engine values of one FX module back into the automatable parameters.
    void syncFxModuleToParameters(int moduleIndex);

    // Notifies the editor that a new kick was rendered.
    std::function<void()> onKickRendered;

    juce::AudioBuffer<float>& previewBuffer() { return preview_; }
    std::atomic<bool> previewPlaying { false };

    // Diagnostics for the interface: the peak of the last output block and a
    // counter that is increased with every note on that arrives from the host.
    float outputPeak() const { return outputPeak_.load(); }
    int noteCounter() const { return noteCounter_.load(); }
    std::atomic<float> lastVelocity { 1.0f };

    // The number of the last note that arrived and the state of the host
    // connection. They are shown in the interface so that it is visible whether
    // the host sends notes and how it calls the plugin.
    int lastNote() const { return lastNote_.load(); }
    int hostChannels() const { return hostChannels_.load(); }
    double hostSampleRate() const { return hostSampleRate_.load(); }
    int hostBlockSize() const { return hostBlockSize_.load(); }
    // True while the kick is being played out of the preview buffer.
    bool isPreviewPlaying() const { return previewPlaying.load(); }

    // One automatable parameter and its binding to the engine.
    struct Binding {
        juce::String id;
        juce::String name;
        int type = 0;              // 0 = float, 1 = bool, 2 = choice
        float lo = 0.f, hi = 1.f, def = 0.f;
        juce::StringArray choices;
        std::function<float()> get;
        std::function<void(float)> set;
    };

private:
    void buildParameterLayout();
    // engine -> parameters (host/GUI)
    void pullParameters();
    // parameters (host/GUI) -> engine
    void pushParameters();

    kb::Engine engine_;
    std::unique_ptr<juce::AudioProcessorValueTreeState> vts_;
    juce::AudioBuffer<float> preview_;
    juce::CriticalSection lock_;
    int previewPos_ = 0;
    bool previewActive_ = false;
    std::atomic<bool> hasPreview_ { false };
    std::atomic<float> outputPeak_ { 0.f };
    std::atomic<int> noteCounter_ { 0 };
    std::atomic<int> lastNote_ { -1 };
    std::atomic<int> hostChannels_ { 0 };
    std::atomic<double> hostSampleRate_ { 0.0 };
    std::atomic<int> hostBlockSize_ { 0 };
    std::atomic<bool> needsRender_ { false };
    juce::uint64 seed_ = 1;
    std::vector<Binding> bindings_;
};

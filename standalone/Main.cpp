// Standalone build of the Kick Builder (same engine and GUI as the VST3).
#include <juce_audio_utils/juce_audio_utils.h>

#include "../plugin/JuceCompat.h"
#include "../plugin/KickBuilderEditor.h"
#include "../plugin/KickBuilderProcessor.h"

namespace {

class StandaloneAudioCallback : public juce::AudioIODeviceCallback {
public:
    explicit StandaloneAudioCallback (KickBuilderProcessor& p) : proc_ (p) {}

    void audioDeviceAboutToStart (juce::AudioIODevice* device) override {
        if (device != nullptr)
            proc_.prepareToPlay (device->getCurrentSampleRate(), device->getCurrentBufferSizeSamples());
    }

    void audioDeviceStopped() override {}

    void audioDeviceIOCallbackWithContext (const float* const* inputChannelData, int numInputChannels,
                                          float* const* outputChannelData, int numOutputChannels,
                                          int numSamples, const juce::AudioIODeviceCallbackContext&) override {
        juce::ignoreUnused (inputChannelData, numInputChannels);
        juce::AudioBuffer<float> out (outputChannelData, numOutputChannels, numSamples);
        juce::MidiBuffer midi;
        proc_.processBlock (out, midi);
    }

private:
    KickBuilderProcessor& proc_;
};

class StandaloneWindow : public juce::DocumentWindow {
public:
    explicit StandaloneWindow (KickBuilderProcessor& p)
        : DocumentWindow ("Kick Builder", juce::Colours::black, juce::DocumentWindow::allButtons) {
        setContentOwned (new KickBuilderEditor (p), true);
        setResizable (true, true);
        setResizeLimits (1100, 760, 2400, 1600);
        setSize (1400, 900);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }
};

// Saves a PNG of the GUI and quits - used for documentation and for the
// automated visual check of the interface.
class ScreenshotTimer : public juce::Timer {
public:
    ScreenshotTimer (juce::Component& c, juce::String p) : comp (c), path (std::move (p)) {}

    void timerCallback() override {
        stopTimer();
        save();
        juce::MessageManager::getInstance()->stopDispatchLoop();
    }

    void save() {
        const juce::Image image = comp.createComponentSnapshot (juce::Rectangle<int> (0, 0, comp.getWidth(), comp.getHeight()), true);
        juce::File file (path);
        file.deleteFile();
        juce::PNGImageFormat png;
        if (auto stream = file.createOutputStream()) {
            png.writeImageToStream (image, *stream);
            std::printf ("screenshot written: %s (%dx%d)\n", path.toUTF8().getAddress(), image.getWidth(), image.getHeight());
        }
    }

private:
    juce::Component& comp;
    juce::String path;
};

}  // namespace

int main (int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::String screenshotPath;
    bool headless = false;
    for (int i = 1; i < argc; ++i) {
        if (juce::String (argv[i]) == "--screenshot" && i + 1 < argc)
            screenshotPath = juce::String (argv[++i]);
        else if (juce::String (argv[i]) == "--headless")
            headless = true;
    }

    // Headless mode renders the editor into an image without opening a native
    // window, which makes the screenshot work on machines without a display
    // server (CI, containers).
    if (headless && screenshotPath.isNotEmpty()) {
        std::printf ("headless: creating processor\n"); std::fflush (stdout);
        KickBuilderProcessor processor;
        processor.prepareToPlay (48000.0, 512);
        std::printf ("headless: creating editor\n"); std::fflush (stdout);

        KickBuilderEditor editor (processor);
        editor.setSize (1400, 900);
        editor.updateReadouts();
        std::printf ("headless: taking snapshot\n"); std::fflush (stdout);

        ScreenshotTimer timer (editor, screenshotPath);
        timer.save();
        std::printf ("headless: done\n"); std::fflush (stdout);
        return 0;
    }

    KickBuilderProcessor processor;
    StandaloneWindow window (processor);

    juce::AudioDeviceManager deviceManager;
    deviceManager.initialise (0, 2, nullptr, true);
    StandaloneAudioCallback audioCallback (processor);
    deviceManager.addAudioCallback (&audioCallback);

    if (deviceManager.getCurrentAudioDevice() != nullptr)
        deviceManager.setAudioDeviceSetup (deviceManager.getAudioDeviceSetup(), false);

    if (screenshotPath.isNotEmpty()) {
        if (auto* editor = dynamic_cast<KickBuilderEditor*> (window.getContentComponent())) {
            auto* timer = new ScreenshotTimer (*editor, screenshotPath);
            timer->startTimer (2500);
        }
    }

    juce::MessageManager::getInstance()->runDispatchLoop();
    return 0;
}
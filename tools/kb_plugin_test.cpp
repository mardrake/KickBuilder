// kb_plugin_test - instantiates the plugin processor directly (works with JUCE 7 and 8)
// and checks the behaviour of the plugin: a note on plays the kick from the
// beginning, there is no sound in between and the kick stops when it is over.
// When a built bundle is passed it also dlopen()s the binary and checks that a
// plugin factory is exported.
#include <juce_audio_processors/juce_audio_processors.h>

#if defined(__linux__)
 #include <dlfcn.h>
#endif

#include "../plugin/KickBuilderProcessor.h"

namespace {

// Renders a number of blocks and returns the peak of the output. The peak is only
// measured from measureFromBlock onwards, so that the tail of the kick can be
// checked separately.
float renderBlocks (KickBuilderProcessor& p, int numBlocks, bool sendNoteOn, int measureFromBlock = 0) {
    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    float peak = 0.f;

    for (int block = 0; block < numBlocks; ++block) {
        buffer.clear();
        midi.clear();
        if (sendNoteOn && block == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);

        p.processBlock (buffer, midi);

        if (block >= measureFromBlock)
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                for (int i = 0; i < buffer.getNumSamples(); ++i)
                    peak = std::max (peak, std::abs (buffer.getSample (ch, i)));
    }

    return peak;
}

}  // namespace

int main (int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI init;

    KickBuilderProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    // 1. no note, no sound
    const float silent = renderBlocks (processor, 40, false);
    std::printf ("without a note: peak %.4f (expected 0)\n", silent);
    bool ok = silent < 0.001f;

    // 2. a note on plays the kick
    const float hit = renderBlocks (processor, 8, true);
    std::printf ("with a note on: peak %.4f (expected ~1.0)\n", hit);
    ok = ok && hit > 0.5f;

    // 3. the kick ends and the plugin is silent again (the kick is about 0.74 s)
    const float after = renderBlocks (processor, 200, false, 100);
    std::printf ("after the kick: peak %.4f (expected 0)\n", after);
    ok = ok && after < 0.001f;

    // 4. a second note on plays it again
    const float hit2 = renderBlocks (processor, 8, true);
    std::printf ("second note on: peak %.4f (expected ~1.0)\n", hit2);
    ok = ok && hit2 > 0.5f;

    // ------------------------------------------------------------ built bundle
    if (argc > 1) {
        const juce::File bundle (argv[1]);
        const juce::File binary = bundle.getChildFile ("Contents")
#if defined(_WIN32)
                                                 .getChildFile ("x86_64-win")
                                                 .getChildFile ("Kick Builder.vst3");
#elif defined(__APPLE__)
                                                 .getChildFile ("MacOS")
                                                 .getChildFile ("Kick Builder");
#else
                                                 .getChildFile ("x86_64-linux")
                                                 .getChildFile ("Kick Builder.so");
#endif
#if defined(__linux__)
        if (binary.existsAsFile()) {
            void* handle = dlopen (binary.getFullPathName().toRawUTF8(), RTLD_NOW);
            if (handle == nullptr) {
                std::printf ("dlopen failed: %s\n", dlerror());
                return 3;
            }
            auto factory = reinterpret_cast<void* (*)()> (dlsym (handle, "GetPluginFactory"));
            std::printf ("GetPluginFactory: %s\n", factory != nullptr ? "found" : "MISSING");
            ok = ok && factory != nullptr;
            if (factory == nullptr)
                return 4;
            ok = ok && factory() != nullptr;
            std::printf ("bundle: %s\n", binary.getFullPathName().toUTF8().getAddress());
        } else {
            std::printf ("bundle binary not found: %s\n", binary.getFullPathName().toUTF8().getAddress());
            return 6;
        }
#endif
    }

    std::printf ("%s\n", ok ? "PLUGIN TEST PASSED" : "PLUGIN TEST FAILED");
    return ok ? 0 : 2;
}
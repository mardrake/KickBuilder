// kb_vst3_host_test - loads the built VST3 bundle through JUCE's own VST3 host
// implementation (the same code path a DAW uses) and checks that a note on
// produces audio at the host output.
//
// Usage: kb_vst3_host_test <path to Kick Builder.vst3>
//
// This test needs the JUCE 7 build, because JUCE 8 moved the VST3 format out of
// the framework into the separate JUCE-VST3-Client repository.
#include <juce_audio_processors/juce_audio_processors.h>

#include <cstdio>

namespace {

float peakOf (const juce::AudioBuffer<float>& b) {
    float peak = 0.f;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
            peak = std::max (peak, std::fabs (b.getSample (ch, i)));
    return peak;
}

}  // namespace

int main (int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI init;

    if (argc < 2) {
        std::printf ("usage: %s <Kick Builder.vst3>\n", argv[0]);
        return 1;
    }

    const juce::File bundle (juce::String::fromUTF8 (argv[1]));

    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> types;
    format.findAllTypesForFile (types, bundle.getFullPathName());

    std::printf ("descriptions found: %d\n", types.size());

    for (auto* d : types)
        std::printf ("  name='%s' category='%s' instrument=%d in=%d out=%d file='%s'\n",
                     d->name.toRawUTF8(), d->category.toRawUTF8(), (int) d->isInstrument,
                     d->numInputChannels, d->numOutputChannels,
                     d->fileOrIdentifier.toRawUTF8());

    if (types.isEmpty()) {
        std::printf ("NO PLUGIN DESCRIPTION FOUND\n");
        return 2;
    }

    std::unique_ptr<juce::AudioPluginInstance> instance =
        format.createInstanceFromDescription (*types.getFirst(), 48000.0, 512);

    if (instance == nullptr) {
        std::printf ("PLUGIN COULD NOT BE CREATED\n");
        return 3;
    }

    // In JUCE 7 the AudioPluginInstance is an AudioProcessor itself.
    auto* processor = instance.get();

    std::printf ("plugin created: %s\n", processor->getName().toRawUTF8());
    std::printf ("acceptsMidi: %d   producesMidi: %d\n",
                 (int) processor->acceptsMidi(), (int) processor->producesMidi());
    std::printf ("input buses: %d   output buses: %d\n",
                 processor->getBusCount (true), processor->getBusCount (false));

    for (int b = 0; b < processor->getBusCount (true); ++b)
        std::printf ("  input bus %d: %s\n", b,
                     processor->getChannelLayoutOfBus (true, b).getDescription().toRawUTF8());

    for (int b = 0; b < processor->getBusCount (false); ++b)
        std::printf ("  output bus %d: %s\n", b,
                     processor->getChannelLayoutOfBus (false, b).getDescription().toRawUTF8());

    processor->prepareToPlay (48000.0, 512);

    const int blockSize = 512;
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;

    bool ok = true;

    // 1. without a note the plugin must stay silent
    float peak = 0.f;
    for (int block = 0; block < 20; ++block) {
        buffer.clear();
        midi.clear();
        processor->processBlock (buffer, midi);
        peak = std::max (peak, peakOf (buffer));
    }
    std::printf ("without a note: peak %.5f (expected 0)\n", peak);
    ok = ok && peak < 0.001f;

    // 2. a note on has to produce the kick at the host output
    peak = 0.f;
    for (int block = 0; block < 20; ++block) {
        buffer.clear();
        midi.clear();
        if (block == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
        processor->processBlock (buffer, midi);
        peak = std::max (peak, peakOf (buffer));
    }
    std::printf ("with a note on: peak %.5f (expected ~1.0)\n", peak);
    ok = ok && peak > 0.5f;

    // 3. the kick has to end, the plugin must not drone
    peak = 0.f;
    for (int block = 0; block < 400; ++block) {
        buffer.clear();
        midi.clear();
        processor->processBlock (buffer, midi);
        if (block > 200)
            peak = std::max (peak, peakOf (buffer));
    }
    std::printf ("after the kick: peak %.5f (expected 0)\n", peak);
    ok = ok && peak < 0.001f;

    std::printf ("%s\n", ok ? "VST3 HOST TEST PASSED" : "VST3 HOST TEST FAILED");
    return ok ? 0 : 4;
}

// JuceCompat.h - the plugin builds against both JUCE 7.0.12 and JUCE 8.0.x.
// Both releases expose the same parameter attachment helpers.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace kb_compat {

using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;

}  // namespace kb_compat
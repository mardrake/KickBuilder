// KickBuilderEditor.h - the full Kick Builder GUI.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "JuceCompat.h"
#include "KickBuilderProcessor.h"

class KickBuilderEditor;

// ------------------------------------------------------------------ look & feel
class KbLookAndFeel : public juce::LookAndFeel_V4 {
public:
    KbLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height, float sliderPosProportional,
                          float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
    void drawComboBox(juce::Graphics&, int width, int height, bool isButtonDown, int buttonX, int buttonY,
                      int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getLabelFont(juce::Label&) override;
};

// ------------------------------------------------------------------ visualiser
class VisualiserPanel : public juce::Component {
public:
    explicit VisualiserPanel(KickBuilderProcessor& p);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;

    void rebuild();
    int viewMode = 0;      // 0 SUM, 1 POST, 2 CLIP, 3 FULL, 4 MID, 5 SIDE
    int bandMode = 0;      // 0 ALL, 1 SUB, 2 BODY, 3 NO SUB
    double bandLow = 25.0, bandHigh = 180.0;

    void setSource(KickBuilderProcessor& p) { proc_ = &p; }

private:
    KickBuilderProcessor* proc_ = nullptr;
    std::vector<float> display_;
    std::vector<float> spectrum_;
};

// ------------------------------------------------------------------ part card
class PartCard : public juce::Component {
public:
    PartCard(KickBuilderProcessor& p, int slot);
    void resized() override;
    void refresh();
    std::function<void()> onChanged;

private:
    KickBuilderProcessor& proc_;
    int slot_;
    juce::Label name_, role_;
    juce::ToggleButton on_, mute_, solo_, lock_;
    juce::Slider vol_, pitch_, stretch_;
    juce::TextButton browse_, reset_;
    std::unique_ptr<kb_compat::SliderAttachment> aVol_, aPitch_, aStretch_;
    std::unique_ptr<kb_compat::ButtonAttachment> aOn_, aMute_, aSolo_, aLock_;
    void browse();
};

// ------------------------------------------------------------------ fx card
class FxCard : public juce::Component {
public:
    FxCard(KickBuilderProcessor& p, int moduleIndex);
    void paint(juce::Graphics&) override;
    void resized() override;
    void refresh();
    std::function<void()> onChanged;
    std::function<void(int, int)> onMove;   // (moduleIndex, delta)

private:
    KickBuilderProcessor& proc_;
    int module_;
    juce::Label title_, presetLabel_;
    juce::ComboBox preset_;
    juce::Slider mix_;
    juce::ToggleButton power_;
    juce::TextButton up_, down_;
    struct Row { juce::Component* comp = nullptr; juce::Label* label = nullptr; float height = 24.0f; };
    std::vector<Row> rows_;
    std::vector<std::unique_ptr<juce::Component>> controls_;
    std::vector<std::unique_ptr<juce::Label>> labels_;
    std::vector<std::unique_ptr<kb_compat::SliderAttachment>> sliderAttachments_;
    std::vector<std::unique_ptr<kb_compat::ComboBoxAttachment>> comboAttachments_;
    std::vector<std::unique_ptr<kb_compat::ButtonAttachment>> buttonAttachments_;
    std::unique_ptr<kb_compat::SliderAttachment> aMix_;
    std::unique_ptr<kb_compat::ButtonAttachment> aPower_;
    void buildControls();
};

// ------------------------------------------------------------------ editor
class KickBuilderEditor : public juce::AudioProcessorEditor,
                           private juce::Timer {
public:
    explicit KickBuilderEditor(KickBuilderProcessor&);
    ~KickBuilderEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

    // Updates the readouts (key detection) outside of the timer.
    void updateReadouts();

private:
    KickBuilderProcessor& proc_;
    KbLookAndFeel look_;
    juce::ComboBox style_;
    juce::TextButton roll_;
    juce::ToggleButton autoGain_, followTempo_;
    juce::Slider bpm_, chaos_, master_, align_;
    juce::Label keyLabel_, title_, subTitle_;
    juce::ComboBox kickLength_, stretchMode_;
    juce::ToggleButton bpmStretch_;
    juce::Slider keyConfidence_;
    std::vector<std::unique_ptr<PartCard>> parts_;
    std::vector<std::unique_ptr<FxCard>> fxCards_;
    VisualiserPanel visual_;
    juce::Viewport fxViewport_;
    juce::Component fxHolder_;
    std::unique_ptr<kb_compat::ComboBoxAttachment> aStyle_, aKickLength_, aStretchMode_;
    std::unique_ptr<kb_compat::SliderAttachment> aBpm_, aChaos_, aMaster_, aAlign_, aKeyConf_;
    std::unique_ptr<kb_compat::ButtonAttachment> aAutoGain_, aFollowTempo_, aBpmStretch_;

    void buildUi();
    void timerCallback() override;
    void scheduleRender();
    bool renderPending_ = false;

    // Diagnostics in the header: midi activity and the output level.
    float meterLevel_ = 0.f;
    int lastNoteCounter_ = 0;
    int midiFlashTicks_ = 0;
    juce::TextButton visMode_[6];
    juce::TextButton bandMode_[4];
    juce::Label freqLabel_;
};

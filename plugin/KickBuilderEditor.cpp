#include "KickBuilderEditor.h"

#include <juce_dsp/juce_dsp.h>

namespace {

const juce::Colour kBg(0xff14101a);
const juce::Colour kPanel(0xff1e1a28);
const juce::Colour kPanelAlt(0xff272134);
const juce::Colour kAccent(0xff7419ea);
const juce::Colour kAccent2(0xffb14df0);
const juce::Colour kText(0xffe9e5f2);
const juce::Colour kDim(0xff8d8499);
const juce::Colour kGood(0xff38d39f);
const juce::Colour kWarn(0xffff5c72);

void styleSlider(juce::Slider& s, const juce::String& label) {
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setNumDecimalPlacesToDisplay(2);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 16);
    s.setColour(juce::Slider::textBoxTextColourId, kText);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setColour(juce::Slider::rotarySliderFillColourId, kAccent);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, kPanelAlt);
    s.setColour(juce::Slider::thumbColourId, kText);
    if (label.isNotEmpty()) s.setTooltip(label);
}

void styleButton(juce::TextButton& b, const juce::String& text) {
    b.setButtonText(text);
    b.setClickingTogglesState(false);
    b.setColour(juce::TextButton::buttonColourId, kPanelAlt);
    b.setColour(juce::TextButton::textColourOffId, kText);
    b.setColour(juce::TextButton::textColourOnId, kBg);
    b.setColour(juce::TextButton::buttonOnColourId, kAccent);
}

void styleToggle(juce::ToggleButton& t, const juce::String& text) {
    t.setButtonText(text);
    t.setColour(juce::ToggleButton::textColourId, kDim);
    t.setColour(juce::ToggleButton::tickColourId, kAccent);
}

}  // namespace

// ------------------------------------------------------------------ look and feel
KbLookAndFeel::KbLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, kBg);
    setColour(juce::Label::textColourId, kText);
    setColour(juce::TextEditor::backgroundColourId, kPanelAlt);
    setColour(juce::TextEditor::textColourId, kText);
    setColour(juce::ComboBox::backgroundColourId, kPanelAlt);
    setColour(juce::ComboBox::textColourId, kText);
    setColour(juce::ComboBox::outlineColourId, kPanelAlt);
    setColour(juce::ComboBox::arrowColourId, kAccent2);
    setColour(juce::PopupMenu::backgroundColourId, kPanel);
    setColour(juce::PopupMenu::textColourId, kText);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAccent);
    setColour(juce::PopupMenu::highlightedTextColourId, kBg);
    setColour(juce::Slider::rotarySliderFillColourId, kAccent);
    setColour(juce::Slider::rotarySliderOutlineColourId, kPanelAlt);
    setColour(juce::Slider::thumbColourId, kText);
    setColour(juce::Slider::textBoxTextColourId, kText);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void KbLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                      juce::Slider& slider) {
    const auto bounds = juce::Rectangle<float>(x, y, width, height).toFloat().reduced(6.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const juce::Point<float> centre(bounds.getCentreX(), bounds.getCentreY());
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float thickness = std::max(2.5f, radius * 0.16f);

    juce::Path background;
    background.addCentredArc(centre.x, centre.y, radius - thickness, radius - thickness, 0.0f,
                             rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(kPanelAlt);
    g.strokePath(background, juce::PathStrokeType(thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (slider.isEnabled()) {
        juce::Path fill;
        fill.addCentredArc(centre.x, centre.y, radius - thickness, radius - thickness, 0.0f,
                           rotaryStartAngle, angle, true);
        g.setColour(kAccent);
        g.strokePath(fill, juce::PathStrokeType(thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Path pointer;
    const float len = radius - thickness * 1.2f;
    pointer.addRoundedRectangle(-1.6f, -len, 3.2f, len * 0.55f, 1.5f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre));
    g.setColour(slider.isEnabled() ? kText : kDim);
    g.fillPath(pointer);
}

void KbLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                          bool shouldDrawButtonAsHighlighted, bool) {
    g.setColour(shouldDrawButtonAsHighlighted ? kAccent2 : kPanelAlt);
    g.fillRoundedRectangle(button.getLocalBounds().toFloat(), 4.0f);
}

void KbLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool, bool) {
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(button.getToggleState() ? kAccent : kPanelAlt);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(button.getToggleState() ? kBg : kDim);
    g.setFont(11.0f);
    g.drawText(button.getButtonText(), bounds, juce::Justification::centred, false);
}

void KbLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool, int, int, int, int,
                                 juce::ComboBox& box) {
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, (float) width, (float) height);
    g.setColour(kPanelAlt);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(kAccent2);
    const float h = (float) height;
    juce::Path arrow;
    arrow.addTriangle(bounds.getRight() - 14.0f, h * 0.5f - 2.0f, bounds.getRight() - 7.0f, h * 0.5f - 2.0f,
                      bounds.getRight() - 10.5f, h * 0.5f + 3.0f);
    g.fillPath(arrow);
    g.setColour(kText);
    g.setFont(12.0f);
    g.drawText(box.getText(), bounds.reduced(6.0f, 0.0f).withTrimmedRight(18.0f),
               juce::Justification::centredLeft, true);
}

juce::Font KbLookAndFeel::getLabelFont(juce::Label& label) {
    return juce::Font(12.0f);
}

// ------------------------------------------------------------------ visualiser
VisualiserPanel::VisualiserPanel(KickBuilderProcessor& p) : proc_(&p) {
    setOpaque(true);
}

void VisualiserPanel::rebuild() {
    display_.clear();
    spectrum_.clear();
    if (proc_ == nullptr) return;
    const auto& dryL = proc_->engine().dryL();
    const auto& dryR = proc_->engine().dryR();
    const auto& postL = proc_->engine().postL();
    const auto& postR = proc_->engine().postR();

    const std::vector<float>* l = &dryL;
    const std::vector<float>* r = &dryR;
    if (viewMode == 1 || viewMode == 2) { l = &postL; r = &postR; }
    if (viewMode == 4 || viewMode == 5) { l = &dryL; r = &dryR; }

    const size_t n = std::min(l->size(), r->size());
    display_.resize(n);
    for (size_t i = 0; i < n; ++i) {
        const float a = (*l)[i], b = (*r)[i];
        if (viewMode == 3) display_[i] = 0.5f * (a + b);
        else if (viewMode == 4) display_[i] = 0.5f * (a - b);
        else if (viewMode == 5) display_[i] = 0.5f * (a - b);
        else display_[i] = a;
    }

    // spectrum (1024 point FFT of the first 4096 samples)
    const int fftSize = 1024;
    juce::dsp::FFT fft(10);

    // JUCE's frequency only transform works on 2 * order floats.
    std::vector<float> data((size_t) fftSize * 2, 0.f);
    std::vector<float> window((size_t) fftSize);
    for (int i = 0; i < fftSize; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos(2.0f * juce::MathConstants<float>::pi * (float) i / (float) (fftSize - 1));
    const size_t take = std::min(display_.size(), (size_t) fftSize);
    for (int i = 0; i < fftSize; ++i) {
        const float v = (i < (int) take) ? display_[(size_t) i] * window[(size_t) i] : 0.f;
        data[(size_t) i] = v;
    }
    fft.performFrequencyOnlyForwardTransform (data.data());
    spectrum_.resize((size_t) (fftSize / 2));
    float maxMag = 1e-6f;
    for (int i = 0; i < fftSize / 2; ++i) {
        spectrum_[(size_t) i] = data[(size_t) i];
        maxMag = std::max(maxMag, spectrum_[(size_t) i]);
    }
    for (auto& m : spectrum_) m /= maxMag;
}

void VisualiserPanel::paint(juce::Graphics& g) {
    g.fillAll(kBg);
    auto bounds = getLocalBounds().toFloat().reduced(1.0f);

    // spectrum
    auto specArea = bounds.removeFromTop(bounds.getHeight() * 0.42f);
    g.setColour(kPanel);
    g.fillRoundedRectangle(specArea, 4.0f);
    if (!spectrum_.empty()) {
        const double sr = proc_ != nullptr ? proc_->engine().sampleRate() : 48000.0;
        const int bins = (int) spectrum_.size();
        juce::Path path;
        for (int b = 1; b < bins; ++b) {
            const double f = (double) b * sr / (double) (bins * 2);
            const float x = (float) (specArea.getX() + specArea.getWidth() * (std::log10(f / 20.0) / std::log10(1000.0)));
            const float y = (float) (specArea.getBottom() - spectrum_[(size_t) b] * (specArea.getHeight() - 8.0f));
            if (b == 1) path.startNewSubPath(x, y); else path.lineTo(x, y);
        }
        g.setColour(kAccent.withAlpha(0.85f));
        g.strokePath(path, juce::PathStrokeType(1.4f));
    }

    // waveform
    auto waveArea = bounds.reduced(0.0f, 4.0f);
    g.setColour(kPanel);
    g.fillRoundedRectangle(waveArea, 4.0f);
    const float centreY = waveArea.getCentreY();

    // frequency band shading
    const double sr = proc_ != nullptr ? proc_->engine().sampleRate() : 48000.0;
    auto freqToX = [&](double f) {
        const double norm = std::log10(std::max(20.0, f) / 20.0) / std::log10(1000.0);
        return (float) (waveArea.getX() + waveArea.getWidth() * juce::jlimit(0.0, 1.0, norm));
    };
    const float x0 = freqToX(bandLow), x1 = freqToX(bandHigh);
    g.setColour(kAccent.withAlpha(0.10f));
    g.fillRect(juce::Rectangle<float>(x0, waveArea.getY(), std::max(1.0f, x1 - x0), waveArea.getHeight()));

    if (!display_.empty()) {
        juce::Path wave;
        const int points = (int) std::min<size_t>(display_.size(), 4000);
        const size_t stride = std::max<size_t>(1, display_.size() / (size_t) points);
        bool first = true;
        for (size_t i = 0; i < display_.size(); i += stride) {
            const float x = waveArea.getX() + waveArea.getWidth() * ((float) i / (float) display_.size());
            const float y = centreY - display_[i] * (waveArea.getHeight() * 0.45f);
            if (first) { wave.startNewSubPath(x, y); first = false; } else wave.lineTo(x, y);
        }
        g.setColour(viewMode == 2 ? kWarn : kAccent2);
        g.strokePath(wave, juce::PathStrokeType(1.2f));

        // clipping indicator
        if (proc_ != nullptr && proc_->engine().lastClip() > 0.001f) {
            g.setColour(kWarn.withAlpha(0.25f));
            g.fillRect(waveArea.reduced(0.0f, waveArea.getHeight() * 0.45f - 2.0f));
        }
    }

    // band handles
    g.setColour(kAccent2);
    g.fillRect(juce::Rectangle<float>(x0 - 1.5f, waveArea.getY(), 3.0f, waveArea.getHeight()));
    g.fillRect(juce::Rectangle<float>(x1 - 1.5f, waveArea.getY(), 3.0f, waveArea.getHeight()));
}

void VisualiserPanel::mouseDown(const juce::MouseEvent& e) {
    if (e.position.y < getHeight() * 0.42f) return;
    const auto waveArea = getLocalBounds().toFloat().reduced(1.0f);
    const double sr = proc_ != nullptr ? proc_->engine().sampleRate() : 48000.0;
    auto xToFreq = [&](float x) {
        const double norm = (double) ((x - waveArea.getX()) / waveArea.getWidth());
        return std::pow(10.0, norm * std::log10(1000.0)) * 20.0;
    };
    const double f = xToFreq(e.position.x);
    if (std::fabs(f - bandLow) < std::fabs(f - bandHigh)) bandLow = f; else bandHigh = f;
    if (bandLow > bandHigh) std::swap(bandLow, bandHigh);
    bandLow = juce::jlimit(20.0, bandHigh - 5.0, bandLow);
    bandHigh = juce::jlimit(bandLow + 5.0, 20000.0, bandHigh);
    repaint();
}

void VisualiserPanel::mouseDrag(const juce::MouseEvent& e) { mouseDown(e); }

// ------------------------------------------------------------------ part card
PartCard::PartCard(KickBuilderProcessor& p, int slot) : proc_(p), slot_(slot) {
    auto& e = proc_.engine().mutableParams();
    role_.setText(juce::String(kb::slotName((kb::Slot) slot_)), juce::dontSendNotification);
    role_.setFont(juce::Font(13.0f, juce::Font::bold));
    role_.setColour(juce::Label::textColourId, kAccent2);
    role_.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(role_);

    name_.setText(juce::String(e.parts[slot_].name.c_str()), juce::dontSendNotification);
    name_.setColour(juce::Label::textColourId, kText);
    name_.setFont(juce::Font(11.0f));
    addAndMakeVisible(name_);

    styleToggle(on_, "ON");
    styleToggle(mute_, "M");
    styleToggle(solo_, "S");
    styleToggle(lock_, "L");
    addAndMakeVisible(on_);
    addAndMakeVisible(mute_);
    addAndMakeVisible(solo_);
    addAndMakeVisible(lock_);

    styleSlider(vol_, "Volume");
    styleSlider(pitch_, "Pitch");
    styleSlider(stretch_, "Stretch");
    vol_.setRange(-60.0, 10.0, 0.1);
    pitch_.setRange(-24.0, 24.0, 0.1);
    stretch_.setRange(0.25, 8.0, 0.01);
    addAndMakeVisible(vol_);
    addAndMakeVisible(pitch_);
    addAndMakeVisible(stretch_);

    styleButton(browse_, juce::String::fromUTF8 ("\xE2\x80\xA6"));
    browse_.setTooltip("Load your own sample into this part");
    browse_.onClick = [this] { browse(); };
    addAndMakeVisible(browse_);

    auto& vts = proc_.state();
    aVol_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "part" + juce::String(slot_) + "_vol", vol_);
    aPitch_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "part" + juce::String(slot_) + "_pitch", pitch_);
    aStretch_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "part" + juce::String(slot_) + "_stretch", stretch_);
    aOn_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, "part" + juce::String(slot_) + "_on", on_);
    aMute_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, "part" + juce::String(slot_) + "_mute", mute_);
    aSolo_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, "part" + juce::String(slot_) + "_solo", solo_);
    aLock_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, "part" + juce::String(slot_) + "_lock", lock_);

    // The attachment writes the parameter value, so the display format is applied
    // afterwards to make sure that it is not overwritten.
    vol_.setNumDecimalPlacesToDisplay(1);
    vol_.setTextValueSuffix(" dB");
    pitch_.setNumDecimalPlacesToDisplay(1);
    pitch_.setTextValueSuffix(" st");
    stretch_.setNumDecimalPlacesToDisplay(2);
    stretch_.setTextValueSuffix("x");

    on_.onClick = [this] { if (onChanged) onChanged(); };
    mute_.onClick = [this] { if (onChanged) onChanged(); };
    solo_.onClick = [this] { if (onChanged) onChanged(); };
    lock_.onClick = [this] { if (onChanged) onChanged(); };
    vol_.onValueChange = [this] { if (onChanged) onChanged(); };
    pitch_.onValueChange = [this] { if (onChanged) onChanged(); };
    stretch_.onValueChange = [this] { if (onChanged) onChanged(); };
}

void PartCard::browse() {
    juce::FileChooser chooser("Load a kick part", juce::File::getCurrentWorkingDirectory(),
                              "*.wav,*.aif,*.aiff,*.flac");
    if (chooser.browseForFileToOpen()) {
        proc_.setPartSample(slot_, chooser.getResult().getFullPathName());
        refresh();
        if (onChanged) onChanged();
    }
}

void PartCard::refresh() {
    const auto& p = proc_.engine().params().parts[slot_];
    name_.setText(juce::String(p.name.c_str()), juce::dontSendNotification);
    role_.setColour(juce::Label::textColourId, p.enabled ? kAccent2 : kDim);
}

void PartCard::resized() {
    auto b = getLocalBounds().reduced(6);
    role_.setBounds(b.removeFromTop(16));
    name_.setBounds(b.removeFromTop(14));
    on_.setBounds(b.removeFromTop(18).reduced(0, 2));
    b.removeFromTop(2);

    auto row = b.removeFromTop(78);
    const int w = row.getWidth() / 3;
    vol_.setBounds(row.removeFromLeft(w).reduced(1));
    pitch_.setBounds(row.removeFromLeft(w).reduced(1));
    stretch_.setBounds(row.reduced(1));

    auto btnRow = b.removeFromTop(20);
    const int bw = btnRow.getWidth() / 4;
    mute_.setBounds(btnRow.removeFromLeft(bw).reduced(1));
    solo_.setBounds(btnRow.removeFromLeft(bw).reduced(1));
    lock_.setBounds(btnRow.removeFromLeft(bw).reduced(1));
    browse_.setBounds(btnRow.reduced(1));
}

// ------------------------------------------------------------------ fx card
FxCard::FxCard(KickBuilderProcessor& p, int moduleIndex) : proc_(p), module_(moduleIndex) {
    title_.setText(juce::String(kb::fxName((kb::FxType) module_)), juce::dontSendNotification);
    title_.setFont(juce::Font(13.0f, juce::Font::bold));
    title_.setColour(juce::Label::textColourId, kText);
    addAndMakeVisible(title_);

    styleToggle(power_, "ON");
    addAndMakeVisible(power_);

    for (int i = 0; i < kb::fxPresetCount((kb::FxType) module_); ++i)
        preset_.addItem(kb::fxPresetName((kb::FxType) module_, i), i + 1);
    preset_.onChange = [this] {
        const int idx = preset_.getSelectedId() - 1;
        if (idx < 0) return;
        auto& module = proc_.engine().mutableParams().modules[module_];
        kb::applyFxPreset(module, (kb::FxType) module_, idx);
        proc_.syncFxModuleToParameters(module_);
        refresh();
        if (onChanged) onChanged();
    };
    addAndMakeVisible(preset_);

    styleSlider(mix_, "Mix");
    mix_.setRange(0.0, 1.0, 0.01);
    addAndMakeVisible(mix_);

    styleButton(up_, "UP");
    styleButton(down_, "DN");
    up_.onClick = [this] { if (onMove) onMove(module_, -1); };
    down_.onClick = [this] { if (onMove) onMove(module_, +1); };
    addAndMakeVisible(up_);
    addAndMakeVisible(down_);

    auto& vts = proc_.state();
    aMix_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        vts, "fx" + juce::String(module_) + "_mix", mix_);
    aPower_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        vts, "fx" + juce::String(module_) + "_on", power_);
    mix_.setNumDecimalPlacesToDisplay(2);

    mix_.onValueChange = [this] { if (onChanged) onChanged(); };
    power_.onClick = [this] { if (onChanged) onChanged(); };

    buildControls();
}

void FxCard::buildControls() {
    auto& vts = proc_.state();
    const juce::String id = "fx" + juce::String(module_);

    auto addSlider = [&](const juce::String& paramId, const juce::String& labelText, double lo, double hi,
                          double def, bool bipolar = true) {
        auto s = std::make_unique<juce::Slider>(paramId);
        s->setSliderStyle(juce::Slider::LinearHorizontal);
        s->setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 16);
        s->setRange(lo, hi, 0.01);
        s->setDoubleClickReturnValue(true, def);
        s->setColour(juce::Slider::textBoxTextColourId, kText);
        s->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s->setColour(juce::Slider::trackColourId, kPanelAlt);
        s->setColour(juce::Slider::thumbColourId, kAccent2);
        auto l = std::make_unique<juce::Label>(paramId, labelText);
        l->setColour(juce::Label::textColourId, kDim);
        l->setFont(juce::Font(11.0f));
        addAndMakeVisible(*s);
        addAndMakeVisible(*l);
        rows_.push_back({ s.get(), l.get(), 34.0f });
        sliderAttachments_.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            vts, paramId, *s));
        s->setNumDecimalPlacesToDisplay(2);
        s->onValueChange = [this] { if (onChanged) onChanged(); };
        controls_.push_back(std::move(s));
        labels_.push_back(std::move(l));
    };

    auto addCombo = [&](const juce::String& paramId, const juce::String& labelText,
                        const juce::StringArray& options) {
        auto c = std::make_unique<juce::ComboBox>(paramId);
        for (int i = 0; i < options.size(); ++i) c->addItem(options[i], i + 1);
        auto l = std::make_unique<juce::Label>(paramId + "_l", labelText);
        l->setColour(juce::Label::textColourId, kDim);
        l->setFont(juce::Font(11.0f));
        addAndMakeVisible(*c);
        addAndMakeVisible(*l);
        rows_.push_back({ c.get(), l.get(), 34.0f });
        comboAttachments_.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            vts, paramId, *c));
        c->onChange = [this] { if (onChanged) onChanged(); };
        controls_.push_back(std::move(c));
        labels_.push_back(std::move(l));
    };

    auto addToggle = [&](const juce::String& paramId, const juce::String& labelText) {
        auto t = std::make_unique<juce::ToggleButton>(paramId);
        t->setButtonText(labelText);
        t->setColour(juce::ToggleButton::textColourId, kDim);
        t->setColour(juce::ToggleButton::tickColourId, kAccent);
        addAndMakeVisible(*t);
        rows_.push_back({ t.get(), nullptr, 24.0f });
        buttonAttachments_.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            vts, paramId, *t));
        t->onClick = [this] { if (onChanged) onChanged(); };
        controls_.push_back(std::move(t));
    };

    switch ((kb::FxType) module_) {
        case kb::FxType::Distortion: {
            juce::StringArray modes { "Soft Clip", "Hard Clip", "Waveshaper", "Asym", "Wavefold", "Rectify", "Foldback" };
            addCombo("dist_mode", "Mode", modes);
            addSlider("dist_drive", "Drive", 0.2, 20.0, 1.0);
            addSlider("dist_asym", "Asymmetry", 0.0, 0.95, 0.3);
            addSlider("dist_bias", "Bias", -1.0, 1.0, 0.0);
            addSlider("dist_ceil", "Ceiling", -12.0, 0.0, 0.0);
            break;
        }
        case kb::FxType::Equalizer: {
            addSlider("eq_bands", "Bands", 0.0, 8.0, 4.0);
            juce::StringArray types { "Bell", "Low Shelf", "High Shelf", "Low Cut", "High Cut", "Notch" };
            for (int b = 0; b < 4; ++b) {
                addCombo("eq" + juce::String(b) + "_type", "Band " + juce::String(b + 1) + " type", types);
                addSlider("eq" + juce::String(b) + "_freq", "Freq", 20.0, 20000.0, 1000.0);
                addSlider("eq" + juce::String(b) + "_gain", "Gain", -18.0, 18.0, 0.0);
                addSlider("eq" + juce::String(b) + "_q", "Q", 0.1, 12.0, 1.0);
            }
            break;
        }
        case kb::FxType::MidSideEq: {
            addSlider("ms_bands", "Bands", 0.0, 4.0, 3.0);
            juce::StringArray types { "Bell", "Low Shelf", "High Shelf", "Low Cut", "High Cut", "Notch" };
            for (int b = 0; b < 2; ++b) {
                addCombo("ms" + juce::String(b) + "_type", "Band " + juce::String(b + 1) + " type", types);
                addSlider("ms" + juce::String(b) + "_freq", "Freq", 20.0, 20000.0, 1000.0);
                addSlider("ms" + juce::String(b) + "_gain", "Gain", -18.0, 18.0, 0.0);
                addSlider("ms" + juce::String(b) + "_q", "Q", 0.1, 12.0, 1.0);
            }
            break;
        }
        case kb::FxType::KickShaper: {
            addSlider("sh_boost", "Sub Boost", -12.0, 24.0, 6.0);
            addSlider("sh_boostfreq", "Sub Freq", 20.0, 200.0, 60.0);
            addSlider("sh_mono", "Mono Below", 40.0, 300.0, 120.0);
            addSlider("sh_monoamt", "Mono Amount", 0.0, 1.0, 1.0);
            addSlider("sh_clip", "Clip", 0.0, 1.0, 0.4);
            break;
        }
        case kb::FxType::TransientShaper: {
            addSlider("tr_attack", "Attack", 0.0, 1.0, 0.5);
            addSlider("tr_hold", "Hold", 0.0, 1.0, 0.2);
            addSlider("tr_decay", "Decay", 0.0, 1.0, 0.5);
            addSlider("tr_amount", "Amount", 0.0, 1.0, 0.5);
            break;
        }
        case kb::FxType::Finalizer: {
            addSlider("fin_drive", "Drive", 0.0, 1.0, 0.2);
            addSlider("fin_low", "Low Shelf", -12.0, 12.0, 2.0);
            addSlider("fin_lowfreq", "Low Freq", 20.0, 300.0, 80.0);
            addSlider("fin_high", "High Shelf", -12.0, 12.0, 1.0);
            addSlider("fin_highfreq", "High Freq", 1000.0, 16000.0, 6000.0);
            addSlider("fin_hp", "HPF", 10.0, 200.0, 25.0);
            addSlider("fin_gain", "Gain", -12.0, 12.0, 0.0);
            addSlider("fin_width", "Width", 0.0, 2.0, 1.0);
            break;
        }
        case kb::FxType::Multiband: {
            addSlider("mb_low", "Low X-Over", 40.0, 500.0, 120.0);
            addSlider("mb_high", "High X-Over", 500.0, 12000.0, 2000.0);
            addSlider("mb_depthup", "Up Depth", 0.0, 1.0, 0.5);
            addSlider("mb_timeup", "Up Time", 0.001, 0.5, 0.05);
            addSlider("mb_depthdown", "Down Depth", 0.0, 1.0, 0.5);
            addSlider("mb_timedown", "Down Time", 0.001, 1.0, 0.15);
            for (int b = 0; b < 3; ++b) {
                addSlider("mb_up" + juce::String(b), "Up " + juce::String(b), -12.0, 12.0, 0.0);
                addSlider("mb_down" + juce::String(b), "Down " + juce::String(b), -12.0, 12.0, 0.0);
            }
            break;
        }
        case kb::FxType::Filters: {
            juce::StringArray types { "Low Pass", "High Pass", "Band Pass", "Notch", "Comb", "Phaser" };
            addCombo("flt_type", "Type", types);
            addSlider("flt_freq", "Freq", 20.0, 18000.0, 200.0);
            addSlider("flt_q", "Q", 0.1, 20.0, 1.0);
            juce::StringArray slopes { "12 dB", "24 dB" };
            addCombo("flt_slope", "Slope", slopes);
            addSlider("flt_lfo", "LFO", 0.05, 8.0, 0.3);
            addToggle("flt_invert", "Invert");
            break;
        }
        case kb::FxType::Convolver: {
            juce::StringArray irs;
            for (const auto& n : proc_.engine().rack().irBank().names) irs.add(n);
            if (irs.isEmpty()) irs.add("Init");
            addCombo("cv_ir", "IR", irs);
            addSlider("cv_mix", "Mix", 0.0, 1.0, 0.25);
            addSlider("cv_env", "Beat Env", 0.0, 1.0, 0.5);
            addSlider("cv_decay", "Decay", 0.0, 1.0, 0.5);
            addSlider("cv_pre", "Pre-delay", 0.0, 200.0, 0.0);
            break;
        }
        default: break;
    }
}

void FxCard::refresh() {
    const auto& m = proc_.engine().params().modules[module_];
    preset_.setText(juce::String(kb::fxPresetName((kb::FxType) module_, m.preset)), juce::dontSendNotification);
    title_.setColour(juce::Label::textColourId, m.enabled ? kText : kDim);
}

void FxCard::paint(juce::Graphics& g) {
    g.setColour(kPanel);
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 6.0f);
    g.setColour(kPanelAlt.withAlpha(0.7f));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 6.0f, 1.0f);
}

void FxCard::resized() {
    auto b = getLocalBounds().reduced(6);
    auto head = b.removeFromTop(20);
    title_.setBounds(head.removeFromLeft(120).reduced(0, 2));
    up_.setBounds(head.removeFromRight(24).reduced(0, 2));
    down_.setBounds(head.removeFromRight(24).reduced(0, 2));
    power_.setBounds(head.removeFromRight(44).reduced(0, 2));
    preset_.setBounds(head.removeFromRight(110).reduced(0, 2));

    auto mixRow = b.removeFromTop(30);
    mix_.setBounds(mixRow.removeFromLeft(90).reduced(0, 2));
    presetLabel_.setBounds(mixRow);

    float y = b.getY();
    for (auto& row : rows_) {
        if (row.label != nullptr) row.label->setBounds(b.getX(), (int) y, 54, 16);
        row.comp->setBounds(b.getX() + 56, (int) y, b.getWidth() - 56, 20);
        y += row.height;
    }
}

// ------------------------------------------------------------------ editor
KickBuilderEditor::KickBuilderEditor(KickBuilderProcessor& p) : AudioProcessorEditor(&p), proc_(p), visual_(p) {
    setLookAndFeel(&look_);
    buildUi();
    proc_.onKickRendered = [this] {
        visual_.rebuild();
        visual_.repaint();
    };
    visual_.setSource(proc_);
    visual_.rebuild();
    startTimerHz(30);
    setResizable(true, true);
    setResizeLimits(1240, 760, 2400, 1600);
}

KickBuilderEditor::~KickBuilderEditor() {
    stopTimer();
    proc_.onKickRendered = nullptr;
    setLookAndFeel(nullptr);
}

void KickBuilderEditor::buildUi() {
    title_.setText("KICK BUILDER", juce::dontSendNotification);
    title_.setFont(juce::Font(22.0f, juce::Font::bold));
    title_.setColour(juce::Label::textColourId, kAccent2);
    addAndMakeVisible(title_);

    subTitle_.setText("techno kick generator", juce::dontSendNotification);
    subTitle_.setFont(juce::Font(12.0f));
    subTitle_.setColour(juce::Label::textColourId, kDim);
    addAndMakeVisible(subTitle_);

    for (int i = 0; i < kb::styleCount(); ++i)
        style_.addItem(juce::String(kb::styleDef(i).name), i + 1);
    style_.onChange = [this] { scheduleRender(); };
    addAndMakeVisible(style_);

    styleButton(roll_, "ROLL");
    roll_.setColour(juce::TextButton::buttonColourId, kAccent);
    roll_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    roll_.onClick = [this] {
        proc_.roll();
        for (auto& c : parts_) c->refresh();
        for (auto& c : fxCards_) c->refresh();
        visual_.rebuild();
        visual_.repaint();
    };
    addAndMakeVisible(roll_);

    styleSlider(chaos_, "Chaos");
    chaos_.setRange(0.0, 4.0, 1.0);
    addAndMakeVisible(chaos_);

    styleSlider(bpm_, "BPM");
    bpm_.setRange(40.0, 220.0, 0.5);
    addAndMakeVisible(bpm_);

    styleToggle(followTempo_, "FOLLOW DAW");
    addAndMakeVisible(followTempo_);

    styleToggle(autoGain_, "AUTO GAIN");
    addAndMakeVisible(autoGain_);

    styleSlider(master_, "Master");
    master_.setRange(-12.0, 12.0, 0.1);
    addAndMakeVisible(master_);

    keyLabel_.setText("KEY --", juce::dontSendNotification);
    keyLabel_.setFont(juce::Font(15.0f, juce::Font::bold));
    keyLabel_.setColour(juce::Label::textColourId, kGood);
    keyLabel_.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(keyLabel_);

    kickLength_.addItem("1 Beat", 1);
    kickLength_.addItem("Full Sample", 2);
    kickLength_.onChange = [this] { scheduleRender(); };
    addAndMakeVisible(kickLength_);

    stretchMode_.addItem("Keep Pitch", 1);
    stretchMode_.addItem("Repitch", 2);
    stretchMode_.onChange = [this] { scheduleRender(); };
    addAndMakeVisible(stretchMode_);

    styleToggle(bpmStretch_, "BPM STRETCH");
    addAndMakeVisible(bpmStretch_);

    styleSlider(align_, "Align");
    align_.setRange(0.0, 1.0, 0.01);
    addAndMakeVisible(align_);

    styleSlider(keyConfidence_, "Key Detect");
    keyConfidence_.setRange(0.0, 1.0, 0.01);
    addAndMakeVisible(keyConfidence_);

    auto& vts = proc_.state();
    aStyle_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(vts, "style", style_);
    aKickLength_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(vts, "kickLength", kickLength_);
    aStretchMode_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(vts, "stretchMode", stretchMode_);
    aBpm_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "bpm", bpm_);
    aChaos_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "chaos", chaos_);
    aMaster_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "master", master_);
    aAlign_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "alignBlend", align_);
    aKeyConf_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(vts, "keyConfidence", keyConfidence_);
    aAutoGain_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, "autoGain", autoGain_);
    aFollowTempo_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, "followTempo", followTempo_);
    aBpmStretch_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(vts, "bpmStretch", bpmStretch_);

    // display formats are applied after the attachments
    bpm_.setNumDecimalPlacesToDisplay(0);
    chaos_.setNumDecimalPlacesToDisplay(0);
    chaos_.setTextValueSuffix(" layers");
    master_.setNumDecimalPlacesToDisplay(1);
    master_.setTextValueSuffix(" dB");
    align_.setNumDecimalPlacesToDisplay(2);
    keyConfidence_.setNumDecimalPlacesToDisplay(2);
    for (int i = 0; i < kb::kSlotCount; ++i) {
        auto card = std::make_unique<PartCard>(proc_, i);
        card->onChanged = [this] { scheduleRender(); };
        addAndMakeVisible(*card);
        parts_.push_back(std::move(card));
    }
    addAndMakeVisible(visual_);

    const char* modeNames[6] = { "SUM", "POST", "CLIP", "FULL", "MID", "SIDE" };
    for (int i = 0; i < 6; ++i) {
        styleButton(visMode_[i], modeNames[i]);
        visMode_[i].setClickingTogglesState(true);
        visMode_[i].setToggleState(i == 0, juce::dontSendNotification);
        visMode_[i].onClick = [this, i] {
            for (int j = 0; j < 6; ++j) visMode_[j].setToggleState(j == i, juce::dontSendNotification);
            visual_.viewMode = i;
            visual_.rebuild();
            visual_.repaint();
        };
        addAndMakeVisible(visMode_[i]);
    }
    const char* bandNames[4] = { "ALL", "SUB", "BODY", "NO SUB" };
    for (int i = 0; i < 4; ++i) {
        styleButton(bandMode_[i], bandNames[i]);
        bandMode_[i].setClickingTogglesState(true);
        bandMode_[i].setToggleState(i == 0, juce::dontSendNotification);
        bandMode_[i].onClick = [this, i] {
            for (int j = 0; j < 4; ++j) bandMode_[j].setToggleState(j == i, juce::dontSendNotification);
            visual_.bandMode = i;
            visual_.repaint();
        };
        addAndMakeVisible(bandMode_[i]);
    }

    fxViewport_.setScrollBarsShown(true, false);
    fxViewport_.setViewedComponent(&fxHolder_, false);
    fxViewport_.setScrollOnDragMode (juce::Viewport::ScrollOnDragMode::never);
    addAndMakeVisible(fxViewport_);

    for (int i = 0; i < kb::kFxCount; ++i) {
        auto card = std::make_unique<FxCard>(proc_, i);
        card->onChanged = [this] { scheduleRender(); };
        card->onMove = [this](int module, int delta) {
            auto& order = proc_.engine().mutableParams().order;
            int pos = -1;
            for (int k = 0; k < kb::kFxCount; ++k) if (order[k] == module) pos = k;
            const int target = juce::jlimit(0, kb::kFxCount - 1, pos + delta);
            if (pos >= 0 && target != pos) std::swap(order[pos], order[target]);
            for (int k = 0; k < kb::kFxCount; ++k) {
                // rebuild the card order
            }
            fxHolder_.removeAllChildren();
            fxCards_.clear();
            for (int k = 0; k < kb::kFxCount; ++k) {
                auto c = std::make_unique<FxCard>(proc_, order[k]);
                c->onChanged = [this] { scheduleRender(); };
                c->onMove = [this](int module, int d) {
                    auto& o = proc_.engine().mutableParams().order;
                    int p = -1;
                    for (int j = 0; j < kb::kFxCount; ++j) if (o[j] == module) p = j;
                    const int t = juce::jlimit(0, kb::kFxCount - 1, p + d);
                    if (p >= 0 && t != p) std::swap(o[p], o[t]);
                };
                fxHolder_.addAndMakeVisible(*c);
                fxCards_.push_back(std::move(c));
            }
            fxHolder_.resized();
            scheduleRender();
        };
        fxHolder_.addAndMakeVisible(*card);
        fxCards_.push_back(std::move(card));
    }
    fxHolder_.setSize(kb::kFxCount * 268, 700);
}

void KickBuilderEditor::scheduleRender() {
    renderPending_ = true;
}

void KickBuilderEditor::timerCallback() {
    if (renderPending_) {
        renderPending_ = false;
        proc_.refreshPreview();
        for (auto& c : parts_) c->refresh();
        for (auto& c : fxCards_) c->refresh();
    }
    updateReadouts();

    // meter and midi indicator
    const float target = proc_.outputPeak();
    meterLevel_ = std::max (target, meterLevel_ * 0.75f);

    if (proc_.noteCounter() != lastNoteCounter_) {
        lastNoteCounter_ = proc_.noteCounter();
        midiFlashTicks_ = 4;
    } else if (midiFlashTicks_ > 0) {
        --midiFlashTicks_;
    }

    visual_.rebuild();
    visual_.repaint();
    repaint();
}

void KickBuilderEditor::updateReadouts() {
    keyLabel_.setText("KEY " + juce::String(proc_.engine().detectedKeyName().c_str()), juce::dontSendNotification);
}

void KickBuilderEditor::paint(juce::Graphics& g) {
    g.fillAll(kBg);
    g.setColour(kPanelAlt.withAlpha(0.5f));
    g.fillRect(juce::Rectangle<float>(0, 0, (float) getWidth(), 1.0f));

    // ------------------------------------------------------------------ diagnostics
    // They sit in the second row of the header, on the right side, so that they
    // do not cover the knobs of the first row.
    const float dy = 62.0f;
    const float rightEdge = (float) getWidth() - 12.0f;

    // information about the way the host calls the plugin
    g.setColour(kDim);
    g.setFont(juce::Font(9.0f));
    const auto hostInfo = juce::String (juce::roundToInt (proc_.hostSampleRate() / 100.0) / 10.0, 1) + "k  "
                         + juce::String (proc_.hostBlockSize()) + "  "
                         + juce::String (proc_.hostChannels()) + "ch";
    g.drawText (hostInfo, juce::Rectangle<float>(rightEdge - 80.0f, dy - 7.0f, 80.0f, 14.0f),
                juce::Justification::centredRight, false);

    // midi activity: the led flashes, the number counts the notes that arrived
    g.setColour(midiFlashTicks_ > 0 ? kGood : kPanelAlt);
    g.fillEllipse (juce::Rectangle<float>(rightEdge - 190.0f, dy - 5.0f, 10.0f, 10.0f));
    g.setColour(kDim);
    g.drawText ("MIDI " + juce::String (proc_.noteCounter()),
                juce::Rectangle<float>(rightEdge - 175.0f, dy - 7.0f, 90.0f, 14.0f),
                juce::Justification::centredLeft, false);

    // output level meter
    const auto meter = juce::Rectangle<float>(rightEdge - 420.0f, dy - 5.0f, 170.0f, 10.0f);
    g.setColour(kPanel);
    g.fillRoundedRectangle(meter, 3.0f);

    const float level = juce::jlimit (0.0f, 1.0f, meterLevel_);
    if (level > 0.001f) {
        auto fill = meter.withWidth (std::max (2.0f, meter.getWidth() * level));
        g.setColour(level > 0.95f ? kWarn : (level > 0.7f ? kAccent2 : kGood));
        g.fillRoundedRectangle (fill, 3.0f);
    }

    g.setColour(kDim);
    g.drawText ("OUT", meter.withX (meter.getRight() + 6.0f).withWidth (30.0f),
                juce::Justification::centredLeft, false);
}

void KickBuilderEditor::resized() {
    auto b = getLocalBounds();
    auto header = b.removeFromTop(112);
    auto titleRow = header.removeFromTop(44);
    title_.setBounds(titleRow.removeFromLeft(200).reduced(0, 4));
    subTitle_.setBounds(titleRow.removeFromLeft(150).reduced(6, 4));
    style_.setBounds(titleRow.removeFromLeft(150).reduced(0, 6));
    roll_.setBounds(titleRow.removeFromLeft(95).reduced(0, 6));
    keyLabel_.setBounds(titleRow.removeFromLeft(105).reduced(0, 4));

    // The block on the right needs 495 pixels, otherwise the knobs of the first
    // row would be drawn on top of each other.
    auto right = titleRow.removeFromRight(495);
    chaos_.setBounds(right.removeFromLeft(95).reduced(0, 2));
    bpm_.setBounds(right.removeFromLeft(105).reduced(0, 2));
    followTempo_.setBounds(right.removeFromLeft(105).reduced(0, 8));
    master_.setBounds(right.removeFromLeft(95).reduced(0, 2));
    autoGain_.setBounds(right.removeFromLeft(95).reduced(0, 8));

    auto second = header;
    kickLength_.setBounds(second.removeFromLeft(120).reduced(0, 6));
    stretchMode_.setBounds(second.removeFromLeft(110).reduced(0, 6));
    bpmStretch_.setBounds(second.removeFromLeft(120).reduced(0, 8));
    align_.setBounds(second.removeFromLeft(100).reduced(0, 2));
    keyConfidence_.setBounds(second.removeFromLeft(100).reduced(0, 2));

    auto partsRow = b.removeFromTop(238);
    const int cardW = partsRow.getWidth() / kb::kSlotCount;
    for (int i = 0; i < kb::kSlotCount; ++i) {
        auto card = partsRow.removeFromLeft(cardW).reduced(4, 4);
        parts_[(size_t) i]->setBounds(card);
        parts_[(size_t) i]->setVisible(true);
    }

    auto visArea = b.removeFromTop(b.getHeight() - 236);
    auto modeRow = visArea.removeFromTop(26);
    for (int i = 0; i < 6; ++i) visMode_[i].setBounds(modeRow.removeFromLeft(56).reduced(0, 2));
    for (int i = 0; i < 4; ++i) bandMode_[i].setBounds(modeRow.removeFromLeft(70).reduced(0, 2));
    visual_.setBounds(visArea.reduced(2, 2));

    fxViewport_.setBounds(b.removeFromBottom(232).reduced(2, 2));
    fxHolder_.setSize(kb::kFxCount * 268, std::max(1, fxViewport_.getHeight()));
    for (int i = 0; i < (int) fxCards_.size(); ++i) {
        fxCards_[(size_t) i]->setBounds(i * 268, 0, 262, fxHolder_.getHeight());
    }
}

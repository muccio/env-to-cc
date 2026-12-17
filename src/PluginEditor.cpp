#include "PluginEditor.h"

namespace env2cc {

namespace {
const juce::Colour kBgDark       = juce::Colour(0xFF11141B);
const juce::Colour kCardBg       = juce::Colour(0xFF1A1F2B);
const juce::Colour kCardBorder   = juce::Colour(0xFF2B3345);
const juce::Colour kTextPrimary  = juce::Colour(0xFFE9EEF7);
const juce::Colour kTextMuted    = juce::Colour(0xFF8B96AB);
const juce::Colour kAccentCyan   = juce::Colour(0xFF38BDF8);
const juce::Colour kAccentAmber  = juce::Colour(0xFFF59E0B);
const juce::Colour kAccentPurple = juce::Colour(0xFFA78BFA);
const juce::Colour kInputFill    = juce::Colour(0x444B5F80);
} // namespace

//==============================================================================
Env2CCLookAndFeel::Env2CCLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, kBgDark);
    setColour(juce::Slider::textBoxTextColourId, kTextPrimary);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xFF131720));
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF131720));
    setColour(juce::ComboBox::textColourId, kTextPrimary);
    setColour(juce::ComboBox::outlineColourId, kCardBorder);
    setColour(juce::PopupMenu::backgroundColourId, kCardBg);
    setColour(juce::PopupMenu::textColourId, kTextPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAccentCyan.withAlpha(0.25f));
    setColour(juce::Label::textColourId, kTextMuted);
}

void Env2CCLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                         int x, int y, int width, int height,
                                         float sliderPos,
                                         float rotaryStartAngle,
                                         float rotaryEndAngle,
                                         juce::Slider& slider) {
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float lineW = 3.2f;
    const float arcRadius = radius - lineW * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const float alpha = slider.isEnabled() ? 1.0f : 0.35f;

    // Background track
    juce::Path bgArc;
    bgArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(kCardBorder.withAlpha(alpha));
    g.strokePath(bgArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active arc
    if (sliderPos > 0.001f) {
        juce::Path valArc;
        valArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(kAccentCyan.withAlpha(alpha));
        g.strokePath(valArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Inner knob body
    const float innerR = radius * 0.68f;
    g.setColour(juce::Colour(0xFF232A3A).withAlpha(alpha));
    g.fillEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour(kCardBorder.brighter(0.2f).withAlpha(alpha));
    g.drawEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

    // Indicator pointer
    juce::Path pointer;
    const float pointerLen = innerR * 0.72f;
    pointer.addRoundedRectangle(-1.4f, -innerR + 2.5f, 2.8f, pointerLen, 1.2f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(kTextPrimary.withAlpha(alpha));
    g.fillPath(pointer);
}

void Env2CCLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                     int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                     juce::ComboBox& box) {
    const auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(r, 5.0f);
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(r, 5.0f, 1.0f);

    juce::Path arrow;
    const float cx = static_cast<float>(width) - 12.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    arrow.startNewSubPath(cx - 4.0f, cy - 2.0f);
    arrow.lineTo(cx, cy + 2.5f);
    arrow.lineTo(cx + 4.0f, cy - 2.0f);
    g.setColour(kTextMuted);
    g.strokePath(arrow, juce::PathStrokeType(1.5f));
}

void Env2CCLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                         bool shouldDrawButtonAsHighlighted,
                                         bool /*shouldDrawButtonAsDown*/) {
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const bool toggled = button.getToggleState();

    const auto bg = toggled
        ? kAccentCyan.withAlpha(shouldDrawButtonAsHighlighted ? 0.30f : 0.22f)
        : juce::Colour(0xFF131720).brighter(shouldDrawButtonAsHighlighted ? 0.08f : 0.0f);

    g.setColour(bg);
    g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(toggled ? kAccentCyan : kCardBorder);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

    g.setColour(toggled ? kTextPrimary : kTextMuted);
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText(button.getButtonText(), bounds.toNearestInt(), juce::Justification::centred, false);
}

//==============================================================================
KnobControl::KnobControl(const juce::String& title,
                         juce::AudioProcessorValueTreeState& apvts,
                         const juce::String& paramId,
                         const juce::String& suffix) {
    label_.setText(title, juce::dontSendNotification);
    label_.setJustificationType(juce::Justification::centred);
    label_.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    addAndMakeVisible(label_);

    slider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 17);
    if (suffix.isNotEmpty()) {
        slider_.setTextValueSuffix(" " + suffix);
    }
    addAndMakeVisible(slider_);

    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider_);
}

void KnobControl::resized() {
    auto r = getLocalBounds();
    label_.setBounds(r.removeFromTop(16));
    slider_.setBounds(r);
}

void KnobControl::setDimmed(bool dimmed) {
    slider_.setEnabled(!dimmed);
    label_.setAlpha(dimmed ? 0.4f : 1.0f);
    slider_.setAlpha(dimmed ? 0.45f : 1.0f);
}

//==============================================================================
Env2CCAudioProcessorEditor::Env2CCAudioProcessorEditor(Env2CCAudioProcessor& p)
    : AudioProcessorEditor(&p), processor_(p) {
    setLookAndFeel(&lookAndFeel_);

    auto& apvts = processor_.getAPVTS();

    // Header toggles
    addAndMakeVisible(midiThruBtn_);
    addAndMakeVisible(bypassBtn_);
    midiThruAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "midiThru", midiThruBtn_);
    bypassAtt_   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bypass", bypassBtn_);

    // Detector dropdowns
    auto setupCombo = [this](juce::Label& lbl, juce::ComboBox& box, const juce::StringArray& items) {
        lbl.setJustificationType(juce::Justification::centredLeft);
        lbl.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        addAndMakeVisible(lbl);
        int id = 1;
        for (const auto& item : items) {
            box.addItem(item, id++);
        }
        addAndMakeVisible(box);
    };

    setupCombo(avgModeLabel_, avgModeBox_, {"Peak", "RMS", "SMA (Mean)", "EMA (Exp)", "RMS (dB)"});
    avgModeAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "avgMode", avgModeBox_);

    setupCombo(windowUnitLabel_, windowUnitBox_, {"Time (ms)", "Samples"});
    windowUnitAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "windowUnit", windowUnitBox_);

    setupCombo(channelModeLabel_, channelModeBox_, {"Stereo Avg", "Stereo Max", "Left", "Right"});
    channelModeAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "channelMode", channelModeBox_);

    // Detector knobs
    windowMsKnob_      = std::make_unique<KnobControl>("Win (ms)", apvts, "windowMs", "ms");
    windowSamplesKnob_ = std::make_unique<KnobControl>("Win (smp)", apvts, "windowSamples", "smp");
    attackKnob_        = std::make_unique<KnobControl>("Attack", apvts, "attackMs", "ms");
    releaseKnob_       = std::make_unique<KnobControl>("Release", apvts, "releaseMs", "ms");
    holdKnob_          = std::make_unique<KnobControl>("Hold", apvts, "holdMs", "ms");
    inputGainKnob_     = std::make_unique<KnobControl>("In Gain", apvts, "inputGainDb", "dB");
    hpfKnob_           = std::make_unique<KnobControl>("Det HPF", apvts, "hpfHz", "Hz");

    for (auto* k : {windowMsKnob_.get(), windowSamplesKnob_.get(), attackKnob_.get(),
                    releaseKnob_.get(), holdKnob_.get(), inputGainKnob_.get(), hpfKnob_.get()}) {
        addAndMakeVisible(k);
    }

    // Scaler & Shaper knobs
    scaleKnob_     = std::make_unique<KnobControl>("Scale", apvts, "scale", "x");
    offsetKnob_    = std::make_unique<KnobControl>("Offset", apvts, "offset");
    curveKnob_     = std::make_unique<KnobControl>("Curve", apvts, "curve");
    thresholdKnob_ = std::make_unique<KnobControl>("Floor", apvts, "threshold");

    for (auto* k : {scaleKnob_.get(), offsetKnob_.get(), curveKnob_.get(), thresholdKnob_.get()}) {
        addAndMakeVisible(k);
    }

    addAndMakeVisible(invertBtn_);
    invertAtt_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "invert", invertBtn_);

    // MIDI CC Output knobs
    midiChannelKnob_ = std::make_unique<KnobControl>("MIDI Ch", apvts, "midiChannel");
    targetCCKnob_    = std::make_unique<KnobControl>("Target CC", apvts, "targetCC");
    ccMinKnob_       = std::make_unique<KnobControl>("CC Min", apvts, "ccMin");
    ccMaxKnob_       = std::make_unique<KnobControl>("CC Max", apvts, "ccMax");
    rateLimitKnob_   = std::make_unique<KnobControl>("Rate Lim", apvts, "rateLimitMs", "ms");

    for (auto* k : {midiChannelKnob_.get(), targetCCKnob_.get(), ccMinKnob_.get(),
                    ccMaxKnob_.get(), rateLimitKnob_.get()}) {
        addAndMakeVisible(k);
    }

    updateWindowDimming();
    setSize(860, 560);
    startTimerHz(30);
}

Env2CCAudioProcessorEditor::~Env2CCAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void Env2CCAudioProcessorEditor::updateWindowDimming() {
    const int avgIdx = avgModeBox_.getSelectedItemIndex();
    const bool isPeak = (avgIdx == static_cast<int>(AveragingMode::Peak));
    const bool isSamples = (windowUnitBox_.getSelectedItemIndex() == static_cast<int>(WindowUnit::Samples));

    windowMsKnob_->setDimmed(isPeak || isSamples);
    windowSamplesKnob_->setDimmed(isPeak || !isSamples);
}

void Env2CCAudioProcessorEditor::timerCallback() {
    updateWindowDimming();
    repaint();
}

void Env2CCAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(kBgDark);

    // Header
    auto header = getLocalBounds().removeFromTop(48).reduced(16, 8);
    g.setColour(kTextPrimary);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("ENV2CC", header.removeFromLeft(110), juce::Justification::centredLeft);

    g.setColour(kTextMuted);
    g.setFont(juce::FontOptions(12.5f));
    g.drawText("Audio Envelope Follower  ->  MIDI CC", header.removeFromLeft(260), juce::Justification::centredLeft);

    // Live CC badge in header
    const int ccNum = static_cast<int>(processor_.getAPVTS().getRawParameterValue("targetCC")->load());
    const int ccVal = processor_.getCurrentCCValue();
    const int chNum = static_cast<int>(processor_.getAPVTS().getRawParameterValue("midiChannel")->load());

    auto badge = juce::Rectangle<int>(390, 10, 260, 28);
    g.setColour(kCardBg);
    g.fillRoundedRectangle(badge.toFloat(), 6.0f);
    g.setColour(kCardBorder);
    g.drawRoundedRectangle(badge.toFloat(), 6.0f, 1.0f);

    g.setColour(kAccentAmber);
    g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
    const juce::String ccText = "CH " + juce::String(chNum) + "  |  CC " + juce::String(ccNum)
                              + " (" + Env2CCAudioProcessor::getCCName(ccNum) + ")  =  " + juce::String(ccVal);
    g.drawText(ccText, badge.reduced(8, 0), juce::Justification::centred);

    // Cards
    auto drawCard = [&](juce::Rectangle<int> r, const juce::String& title, juce::Colour accent) {
        g.setColour(kCardBg);
        g.fillRoundedRectangle(r.toFloat(), 8.0f);
        g.setColour(kCardBorder);
        g.drawRoundedRectangle(r.toFloat(), 8.0f, 1.0f);

        auto titleBar = r.removeFromTop(24);
        g.setColour(accent);
        g.fillRoundedRectangle(static_cast<float>(titleBar.getX() + 10),
                               static_cast<float>(titleBar.getY() + 8), 3.0f, 10.0f, 1.5f);
        g.setColour(kTextPrimary);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText(title, titleBar.withTrimmedLeft(20), juce::Justification::centredLeft);
    };

    drawCard(scopeBounds_, "REAL-TIME ENVELOPE & MIDI CC MONITOR", kAccentCyan);
    drawCard(detectorCardBounds_, "DETECTOR & AVERAGING", kAccentCyan);
    drawCard(scalerCardBounds_, "SCALER & SHAPER", kAccentPurple);
    drawCard(midiCardBounds_, "MIDI CC MAPPING", kAccentAmber);

    paintScope(g, scopeBounds_.withTrimmedTop(26).reduced(10, 8));
}

void Env2CCAudioProcessorEditor::paintScope(juce::Graphics& g, juce::Rectangle<int> area) {
    // Reserve right strip for vertical CC meter
    auto meterArea = area.removeFromRight(46);
    area.removeFromRight(10);

    // Scope background
    g.setColour(juce::Colour(0xFF0E1117));
    g.fillRoundedRectangle(area.toFloat(), 6.0f);
    g.setColour(kCardBorder);
    g.drawRoundedRectangle(area.toFloat(), 6.0f, 1.0f);

    // Horizontal grid lines (25%, 50%, 75%)
    g.setColour(kCardBorder.withAlpha(0.45f));
    for (int i = 1; i <= 3; ++i) {
        const float gy = static_cast<float>(area.getY()) + static_cast<float>(area.getHeight()) * (static_cast<float>(i) * 0.25f);
        g.drawHorizontalLine(static_cast<int>(gy), static_cast<float>(area.getX() + 1), static_cast<float>(area.getRight() - 1));
    }

    const size_t writeIdx = processor_.getScopeWriteIndex();
    const size_t N = Env2CCAudioProcessor::kScopeSize;
    const float w = static_cast<float>(area.getWidth() - 4);
    const float h = static_cast<float>(area.getHeight() - 6);
    const float x0 = static_cast<float>(area.getX() + 2);
    const float yBottom = static_cast<float>(area.getBottom() - 3);

    juce::Path inputPath;
    juce::Path envPath;
    juce::Path ccPath;

    inputPath.startNewSubPath(x0, yBottom);

    for (size_t i = 0; i < N; ++i) {
        const auto pt = processor_.getScopePoint(writeIdx + i);
        const float px = x0 + (static_cast<float>(i) / static_cast<float>(N - 1)) * w;
        const float yIn  = yBottom - std::clamp(pt.inputAbs, 0.0f, 1.0f) * h;
        const float yEnv = yBottom - std::clamp(pt.scaledEnv, 0.0f, 1.0f) * h;
        const float yCC  = yBottom - std::clamp(pt.ccNorm, 0.0f, 1.0f) * h;

        inputPath.lineTo(px, yIn);
        if (i == 0) {
            envPath.startNewSubPath(px, yEnv);
            ccPath.startNewSubPath(px, yCC);
        } else {
            envPath.lineTo(px, yEnv);
            ccPath.lineTo(px, yCC);
        }
    }
    inputPath.lineTo(x0 + w, yBottom);
    inputPath.closeSubPath();

    g.setColour(kInputFill);
    g.fillPath(inputPath);

    g.setColour(kAccentCyan);
    g.strokePath(envPath, juce::PathStrokeType(1.8f));

    g.setColour(kAccentAmber);
    g.strokePath(ccPath, juce::PathStrokeType(1.6f));

    // Legend
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.setColour(kTextMuted);
    g.drawText("INPUT", area.getX() + 8, area.getY() + 4, 46, 14, juce::Justification::centredLeft);
    g.setColour(kAccentCyan);
    g.drawText("ENVELOPE", area.getX() + 58, area.getY() + 4, 68, 14, juce::Justification::centredLeft);
    g.setColour(kAccentAmber);
    g.drawText("MIDI CC", area.getX() + 132, area.getY() + 4, 58, 14, juce::Justification::centredLeft);

    // Vertical CC meter with Min/Max range markers
    g.setColour(juce::Colour(0xFF0E1117));
    g.fillRoundedRectangle(meterArea.toFloat(), 6.0f);
    g.setColour(kCardBorder);
    g.drawRoundedRectangle(meterArea.toFloat(), 6.0f, 1.0f);

    const auto innerMeter = meterArea.reduced(6, 18);
    const int ccMin = static_cast<int>(processor_.getAPVTS().getRawParameterValue("ccMin")->load());
    const int ccMax = static_cast<int>(processor_.getAPVTS().getRawParameterValue("ccMax")->load());
    const int ccVal = processor_.getCurrentCCValue();

    const float loNorm = static_cast<float>(std::min(ccMin, ccMax)) / 127.0f;
    const float hiNorm = static_cast<float>(std::max(ccMin, ccMax)) / 127.0f;
    const float valNorm = static_cast<float>(ccVal) / 127.0f;

    // Highlight mapped range
    const float yLo = static_cast<float>(innerMeter.getBottom()) - loNorm * static_cast<float>(innerMeter.getHeight());
    const float yHi = static_cast<float>(innerMeter.getBottom()) - hiNorm * static_cast<float>(innerMeter.getHeight());
    g.setColour(kAccentAmber.withAlpha(0.16f));
    g.fillRect(static_cast<float>(innerMeter.getX()), yHi, static_cast<float>(innerMeter.getWidth()), std::max(1.0f, yLo - yHi));

    // Active bar
    const float barH = valNorm * static_cast<float>(innerMeter.getHeight());
    g.setColour(kAccentAmber);
    g.fillRoundedRectangle(static_cast<float>(innerMeter.getX() + 4),
                           static_cast<float>(innerMeter.getBottom()) - barH,
                           static_cast<float>(innerMeter.getWidth() - 8),
                           barH, 3.0f);

    g.setColour(kTextMuted);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("127", meterArea.getX(), meterArea.getY() + 2, meterArea.getWidth(), 14, juce::Justification::centred);
    g.setColour(kTextPrimary);
    g.drawText(juce::String(ccVal), meterArea.getX(), meterArea.getBottom() - 16, meterArea.getWidth(), 14, juce::Justification::centred);
}

void Env2CCAudioProcessorEditor::resized() {
    auto bounds = getLocalBounds();

    // Header buttons
    auto header = bounds.removeFromTop(48).reduced(16, 10);
    bypassBtn_.setBounds(header.removeFromRight(80));
    header.removeFromRight(8);
    midiThruBtn_.setBounds(header.removeFromRight(92));

    bounds.reduce(16, 6);

    // Top scope card
    scopeBounds_ = bounds.removeFromTop(155);
    bounds.removeFromTop(12);

    // Middle card: Detector & Averaging
    detectorCardBounds_ = bounds.removeFromTop(172);
    bounds.removeFromTop(12);

    // Bottom row: Scaler (left 50%) + MIDI CC (right 50%)
    auto bottomRow = bounds;
    scalerCardBounds_ = bottomRow.removeFromLeft(bottomRow.getWidth() / 2 - 6);
    bottomRow.removeFromLeft(12);
    midiCardBounds_ = bottomRow;

    // Layout Detector card
    {
        auto inner = detectorCardBounds_.withTrimmedTop(26).reduced(12, 6);
        auto topRow = inner.removeFromTop(30);

        auto placeCombo = [](juce::Rectangle<int>& row, juce::Label& lbl, juce::ComboBox& box, int w) {
            auto seg = row.removeFromLeft(w);
            lbl.setBounds(seg.removeFromLeft(64));
            box.setBounds(seg.reduced(2, 2));
            row.removeFromLeft(14);
        };

        placeCombo(topRow, avgModeLabel_, avgModeBox_, 200);
        placeCombo(topRow, windowUnitLabel_, windowUnitBox_, 190);
        placeCombo(topRow, channelModeLabel_, channelModeBox_, 200);

        inner.removeFromTop(6);
        const int numKnobs = 7;
        const int kw = inner.getWidth() / numKnobs;
        for (auto* k : {windowMsKnob_.get(), windowSamplesKnob_.get(), attackKnob_.get(),
                        releaseKnob_.get(), holdKnob_.get(), inputGainKnob_.get(), hpfKnob_.get()}) {
            k->setBounds(inner.removeFromLeft(kw).reduced(2, 0));
        }
    }

    // Layout Scaler card
    {
        auto inner = scalerCardBounds_.withTrimmedTop(28).reduced(10, 8);
        auto btnRow = inner.removeFromBottom(26);
        invertBtn_.setBounds(btnRow.withSizeKeepingCentre(110, 24));
        inner.removeFromBottom(4);

        const int kw = inner.getWidth() / 4;
        for (auto* k : {scaleKnob_.get(), offsetKnob_.get(), curveKnob_.get(), thresholdKnob_.get()}) {
            k->setBounds(inner.removeFromLeft(kw).reduced(2, 0));
        }
    }

    // Layout MIDI CC card
    {
        auto inner = midiCardBounds_.withTrimmedTop(28).reduced(10, 14);
        const int kw = inner.getWidth() / 5;
        for (auto* k : {midiChannelKnob_.get(), targetCCKnob_.get(), ccMinKnob_.get(),
                        ccMaxKnob_.get(), rateLimitKnob_.get()}) {
            k->setBounds(inner.removeFromLeft(kw).reduced(2, 0));
        }
    }
}

} // namespace env2cc

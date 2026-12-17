#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace env2cc {

class Env2CCLookAndFeel : public juce::LookAndFeel_V4 {
public:
    Env2CCLookAndFeel();

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
};

class KnobControl : public juce::Component {
public:
    KnobControl(const juce::String& title,
                juce::AudioProcessorValueTreeState& apvts,
                const juce::String& paramId,
                const juce::String& suffix = {});

    void resized() override;
    void setDimmed(bool dimmed);
    juce::Slider& getSlider() { return slider_; }

private:
    juce::Label label_;
    juce::Slider slider_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment_;
};

class Env2CCAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer {
public:
    explicit Env2CCAudioProcessorEditor(Env2CCAudioProcessor& processor);
    ~Env2CCAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void paintScope(juce::Graphics& g, juce::Rectangle<int> area);
    void updateWindowDimming();

    Env2CCAudioProcessor& processor_;
    Env2CCLookAndFeel lookAndFeel_;

    // Header toggles
    juce::ToggleButton midiThruBtn_{"MIDI Thru"};
    juce::ToggleButton bypassBtn_{"Bypass"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> midiThruAtt_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt_;

    // Section 1: Detector / Envelope
    juce::Label avgModeLabel_{{}, "Avg Type"};
    juce::ComboBox avgModeBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> avgModeAtt_;

    juce::Label windowUnitLabel_{{}, "Win Unit"};
    juce::ComboBox windowUnitBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> windowUnitAtt_;

    juce::Label channelModeLabel_{{}, "Channel"};
    juce::ComboBox channelModeBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> channelModeAtt_;

    std::unique_ptr<KnobControl> windowMsKnob_;
    std::unique_ptr<KnobControl> windowSamplesKnob_;
    std::unique_ptr<KnobControl> attackKnob_;
    std::unique_ptr<KnobControl> releaseKnob_;
    std::unique_ptr<KnobControl> holdKnob_;
    std::unique_ptr<KnobControl> inputGainKnob_;
    std::unique_ptr<KnobControl> hpfKnob_;

    // Section 2: Scaler & Shaper
    std::unique_ptr<KnobControl> scaleKnob_;
    std::unique_ptr<KnobControl> offsetKnob_;
    std::unique_ptr<KnobControl> curveKnob_;
    std::unique_ptr<KnobControl> thresholdKnob_;
    juce::ToggleButton invertBtn_{"Invert"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> invertAtt_;

    // Section 3: MIDI CC Output
    std::unique_ptr<KnobControl> midiChannelKnob_;
    std::unique_ptr<KnobControl> targetCCKnob_;
    std::unique_ptr<KnobControl> ccMinKnob_;
    std::unique_ptr<KnobControl> ccMaxKnob_;
    std::unique_ptr<KnobControl> rateLimitKnob_;

    juce::Rectangle<int> scopeBounds_;
    juce::Rectangle<int> detectorCardBounds_;
    juce::Rectangle<int> scalerCardBounds_;
    juce::Rectangle<int> midiCardBounds_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Env2CCAudioProcessorEditor)
};

} // namespace env2cc

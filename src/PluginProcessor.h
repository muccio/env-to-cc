#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "dsp/EnvelopeExtractor.h"

namespace env2cc {

struct TelemetryPoint {
    float inputAbs = 0.0f;
    float scaledEnv = 0.0f;
    float ccNorm = 0.0f;
};

class Env2CCAudioProcessor : public juce::AudioProcessor {
public:
    static constexpr size_t kScopeSize = 256;

    Env2CCAudioProcessor();
    ~Env2CCAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts_; }

    // Lock-free telemetry accessors for UI
    int getCurrentCCValue() const { return currentCC_.load(std::memory_order_relaxed); }
    float getCurrentEnvelope() const { return currentEnv_.load(std::memory_order_relaxed); }
    float getCurrentInputPeak() const { return currentInput_.load(std::memory_order_relaxed); }
    size_t getScopeWriteIndex() const { return scopeWriteIndex_.load(std::memory_order_acquire); }
    TelemetryPoint getScopePoint(size_t index) const { return scopeRing_[index % kScopeSize]; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static juce::String getCCName(int ccNumber);

private:
    EnvelopeParams readParams() const;

    juce::AudioProcessorValueTreeState apvts_;
    EnvelopeExtractor extractor_;

    // Cached atomic parameter pointers
    std::atomic<float>* pAvgMode_ = nullptr;
    std::atomic<float>* pWindowUnit_ = nullptr;
    std::atomic<float>* pWindowMs_ = nullptr;
    std::atomic<float>* pWindowSamples_ = nullptr;
    std::atomic<float>* pAttackMs_ = nullptr;
    std::atomic<float>* pReleaseMs_ = nullptr;
    std::atomic<float>* pHoldMs_ = nullptr;
    std::atomic<float>* pInputGainDb_ = nullptr;
    std::atomic<float>* pHpfHz_ = nullptr;
    std::atomic<float>* pChannelMode_ = nullptr;

    std::atomic<float>* pScale_ = nullptr;
    std::atomic<float>* pOffset_ = nullptr;
    std::atomic<float>* pCurve_ = nullptr;
    std::atomic<float>* pThreshold_ = nullptr;
    std::atomic<float>* pInvert_ = nullptr;

    std::atomic<float>* pMidiChannel_ = nullptr;
    std::atomic<float>* pTargetCC_ = nullptr;
    std::atomic<float>* pCCMin_ = nullptr;
    std::atomic<float>* pCCMax_ = nullptr;
    std::atomic<float>* pRateLimitMs_ = nullptr;
    std::atomic<float>* pMidiThru_ = nullptr;
    std::atomic<float>* pBypass_ = nullptr;

    // Telemetry for visualizer
    std::array<TelemetryPoint, kScopeSize> scopeRing_{};
    std::atomic<size_t> scopeWriteIndex_{0};
    std::atomic<int> currentCC_{0};
    std::atomic<float> currentEnv_{0.0f};
    std::atomic<float> currentInput_{0.0f};

    int telemetryDecimation_ = 256;
    int telemetryCounter_ = 0;
    float telemetryMaxIn_ = 0.0f;
    float telemetryLastEnv_ = 0.0f;
    float telemetryLastCC_ = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Env2CCAudioProcessor)
};

} // namespace env2cc

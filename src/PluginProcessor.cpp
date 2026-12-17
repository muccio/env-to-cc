#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace env2cc {

Env2CCAudioProcessor::Env2CCAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "Env2CCParams", createParameterLayout()) {
    pAvgMode_       = apvts_.getRawParameterValue("avgMode");
    pWindowUnit_    = apvts_.getRawParameterValue("windowUnit");
    pWindowMs_      = apvts_.getRawParameterValue("windowMs");
    pWindowSamples_ = apvts_.getRawParameterValue("windowSamples");
    pAttackMs_      = apvts_.getRawParameterValue("attackMs");
    pReleaseMs_     = apvts_.getRawParameterValue("releaseMs");
    pHoldMs_        = apvts_.getRawParameterValue("holdMs");
    pInputGainDb_   = apvts_.getRawParameterValue("inputGainDb");
    pHpfHz_         = apvts_.getRawParameterValue("hpfHz");
    pChannelMode_   = apvts_.getRawParameterValue("channelMode");

    pScale_         = apvts_.getRawParameterValue("scale");
    pOffset_        = apvts_.getRawParameterValue("offset");
    pCurve_         = apvts_.getRawParameterValue("curve");
    pThreshold_     = apvts_.getRawParameterValue("threshold");
    pInvert_        = apvts_.getRawParameterValue("invert");

    pMidiChannel_   = apvts_.getRawParameterValue("midiChannel");
    pTargetCC_      = apvts_.getRawParameterValue("targetCC");
    pCCMin_         = apvts_.getRawParameterValue("ccMin");
    pCCMax_         = apvts_.getRawParameterValue("ccMax");
    pRateLimitMs_   = apvts_.getRawParameterValue("rateLimitMs");
    pMidiThru_      = apvts_.getRawParameterValue("midiThru");
    pBypass_        = apvts_.getRawParameterValue("bypass");
}

juce::AudioProcessorValueTreeState::ParameterLayout Env2CCAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Detector / Averaging
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"avgMode", 1}, "Averaging Mode",
        juce::StringArray{"Peak", "RMS", "SMA (Mean)", "EMA (Exp)", "RMS (dB)"}, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"windowUnit", 1}, "Window Unit",
        juce::StringArray{"Time (ms)", "Samples"}, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"windowMs", 1}, "Window Time",
        juce::NormalisableRange<float>(0.5f, 500.0f, 0.1f, 0.4f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"windowSamples", 1}, "Window Samples",
        1, EnvelopeExtractor::kMaxWindowSamples, 512,
        juce::AudioParameterIntAttributes().withLabel("smp")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"attackMs", 1}, "Attack",
        juce::NormalisableRange<float>(0.0f, 500.0f, 0.1f, 0.4f), 5.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"releaseMs", 1}, "Release",
        juce::NormalisableRange<float>(1.0f, 2000.0f, 0.5f, 0.4f), 80.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"holdMs", 1}, "Hold",
        juce::NormalisableRange<float>(0.0f, 500.0f, 0.5f, 0.4f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"inputGainDb", 1}, "Input Gain",
        juce::NormalisableRange<float>(-24.0f, 36.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"hpfHz", 1}, "Detector HPF",
        juce::NormalisableRange<float>(20.0f, 2000.0f, 1.0f, 0.35f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"channelMode", 1}, "Channel",
        juce::StringArray{"Stereo Avg", "Stereo Max", "Left", "Right"}, 0));

    // Scaler & Shaper
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"scale", 1}, "Scale",
        juce::NormalisableRange<float>(0.0f, 4.0f, 0.01f, 0.65f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel("x")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"offset", 1}, "Offset",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"curve", 1}, "Curve",
        juce::NormalisableRange<float>(0.2f, 5.0f, 0.01f, 0.5f), 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"threshold", 1}, "Floor",
        juce::NormalisableRange<float>(0.0f, 0.95f, 0.01f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"invert", 1}, "Invert", false));

    // MIDI CC Mapping
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"midiChannel", 1}, "MIDI Channel", 1, 16, 1));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"targetCC", 1}, "Target CC", 0, 127, 1));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"ccMin", 1}, "CC Min", 0, 127, 0));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"ccMax", 1}, "CC Max", 0, 127, 127));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"rateLimitMs", 1}, "CC Rate Limit",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f, 0.5f), 5.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"midiThru", 1}, "MIDI Thru", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"bypass", 1}, "Bypass", false));

    return {params.begin(), params.end()};
}

void Env2CCAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/) {
    extractor_.prepare(sampleRate);
    // Target ~60 scope points per second (~4.2 seconds visible across 256 points)
    telemetryDecimation_ = std::max(1, static_cast<int>(std::lround(sampleRate / 60.0)));
    telemetryCounter_ = 0;
    telemetryMaxIn_ = 0.0f;
    telemetryLastEnv_ = 0.0f;
    telemetryLastCC_ = 0.0f;
}

void Env2CCAudioProcessor::releaseResources() {
    extractor_.reset();
}

bool Env2CCAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto mainIn = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo()) {
        return false;
    }
    return mainIn == mainOut;
}

EnvelopeParams Env2CCAudioProcessor::readParams() const {
    EnvelopeParams p;
    p.avgMode       = static_cast<AveragingMode>(static_cast<int>(pAvgMode_->load(std::memory_order_relaxed)));
    p.windowUnit    = static_cast<WindowUnit>(static_cast<int>(pWindowUnit_->load(std::memory_order_relaxed)));
    p.windowMs      = pWindowMs_->load(std::memory_order_relaxed);
    p.windowSamples = static_cast<int>(pWindowSamples_->load(std::memory_order_relaxed));
    p.attackMs      = pAttackMs_->load(std::memory_order_relaxed);
    p.releaseMs     = pReleaseMs_->load(std::memory_order_relaxed);
    p.holdMs        = pHoldMs_->load(std::memory_order_relaxed);
    p.inputGainDb   = pInputGainDb_->load(std::memory_order_relaxed);
    p.hpfHz         = pHpfHz_->load(std::memory_order_relaxed);
    p.channelMode   = static_cast<ChannelMode>(static_cast<int>(pChannelMode_->load(std::memory_order_relaxed)));

    p.scale         = pScale_->load(std::memory_order_relaxed);
    p.offset        = pOffset_->load(std::memory_order_relaxed);
    p.curve         = pCurve_->load(std::memory_order_relaxed);
    p.threshold     = pThreshold_->load(std::memory_order_relaxed);
    p.invert        = pInvert_->load(std::memory_order_relaxed) > 0.5f;

    p.midiChannel   = static_cast<int>(pMidiChannel_->load(std::memory_order_relaxed));
    p.targetCC      = static_cast<int>(pTargetCC_->load(std::memory_order_relaxed));
    p.ccMin         = static_cast<int>(pCCMin_->load(std::memory_order_relaxed));
    p.ccMax         = static_cast<int>(pCCMax_->load(std::memory_order_relaxed));
    p.rateLimitMs   = pRateLimitMs_->load(std::memory_order_relaxed);
    p.midiThru      = pMidiThru_->load(std::memory_order_relaxed) > 0.5f;
    p.bypassed      = pBypass_->load(std::memory_order_relaxed) > 0.5f;
    return p;
}

void Env2CCAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0) {
        return;
    }

    const EnvelopeParams params = readParams();

    if (!params.midiThru) {
        midiMessages.clear();
    }

    const float* leftData = buffer.getReadPointer(0);
    const float* rightData = (numChannels > 1) ? buffer.getReadPointer(1) : leftData;

    float blockMaxIn = 0.0f;
    float lastEnv = 0.0f;
    int lastCC = extractor_.getCurrentCC();

    for (int i = 0; i < numSamples; ++i) {
        const auto res = extractor_.processSample(leftData[i], rightData[i], params);

        if (res.emitCC) {
            midiMessages.addEvent(
                juce::MidiMessage::controllerEvent(params.midiChannel, params.targetCC, res.ccValue),
                i);
        }

        blockMaxIn = std::max(blockMaxIn, res.inputAbs);
        lastEnv = res.scaledEnvelope;
        lastCC = res.ccValue;

        telemetryMaxIn_ = std::max(telemetryMaxIn_, res.inputAbs);
        telemetryLastEnv_ = res.scaledEnvelope;
        telemetryLastCC_ = static_cast<float>(res.ccValue) / 127.0f;

        if (++telemetryCounter_ >= telemetryDecimation_) {
            const size_t idx = scopeWriteIndex_.load(std::memory_order_relaxed);
            scopeRing_[idx % kScopeSize] = {telemetryMaxIn_, telemetryLastEnv_, telemetryLastCC_};
            scopeWriteIndex_.store(idx + 1, std::memory_order_release);

            telemetryCounter_ = 0;
            telemetryMaxIn_ = 0.0f;
        }
    }

    currentInput_.store(blockMaxIn, std::memory_order_relaxed);
    currentEnv_.store(lastEnv, std::memory_order_relaxed);
    currentCC_.store(lastCC, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* Env2CCAudioProcessor::createEditor() {
    return new Env2CCAudioProcessorEditor(*this);
}

void Env2CCAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void Env2CCAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts_.state.getType())) {
        apvts_.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

juce::String Env2CCAudioProcessor::getCCName(int ccNumber) {
    switch (ccNumber) {
        case 0:  return "Bank Select";
        case 1:  return "Mod Wheel";
        case 2:  return "Breath";
        case 4:  return "Foot Ctrl";
        case 5:  return "Portamento";
        case 7:  return "Volume";
        case 8:  return "Balance";
        case 10: return "Pan";
        case 11: return "Expression";
        case 64: return "Sustain";
        case 71: return "Resonance";
        case 72: return "Release";
        case 73: return "Attack";
        case 74: return "Cutoff";
        case 91: return "Reverb";
        case 93: return "Chorus";
        default: return "GP / Custom";
    }
}

} // namespace env2cc

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new env2cc::Env2CCAudioProcessor();
}

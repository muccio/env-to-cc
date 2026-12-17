#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace env2cc {

enum class AveragingMode : int {
    Peak = 0,
    RMS = 1,
    SMA = 2,
    EMA = 3,
    RmsDb = 4
};

enum class WindowUnit : int {
    Milliseconds = 0,
    Samples = 1
};

enum class ChannelMode : int {
    StereoAvg = 0,
    StereoMax = 1,
    Left = 2,
    Right = 3
};

struct EnvelopeParams {
    // Detector / Averaging
    AveragingMode avgMode = AveragingMode::RMS;
    WindowUnit windowUnit = WindowUnit::Milliseconds;
    float windowMs = 20.0f;          // 0.5 .. 500.0 ms
    int windowSamples = 512;         // 1 .. 16384 samples
    float attackMs = 5.0f;           // 0.0 .. 500.0 ms
    float releaseMs = 80.0f;         // 1.0 .. 2000.0 ms
    float holdMs = 0.0f;             // 0.0 .. 500.0 ms
    float inputGainDb = 0.0f;        // -24.0 .. +36.0 dB
    float hpfHz = 20.0f;             // 20.0 (bypass) .. 2000.0 Hz
    ChannelMode channelMode = ChannelMode::StereoAvg;

    // Scaler & Shaper
    float scale = 1.0f;              // 0.0 .. 4.0
    float offset = 0.0f;             // -1.0 .. +1.0
    float curve = 1.0f;              // 0.2 .. 5.0 (exponent)
    float threshold = 0.0f;          // 0.0 .. 0.99 (noise floor)
    bool invert = false;

    // MIDI CC Mapping
    int midiChannel = 1;             // 1 .. 16
    int targetCC = 1;                // 0 .. 127
    int ccMin = 0;                   // 0 .. 127
    int ccMax = 127;                 // 0 .. 127
    float rateLimitMs = 5.0f;        // 0.0 .. 100.0 ms
    bool midiThru = true;
    bool bypassed = false;
};

struct SampleResult {
    float inputAbs = 0.0f;
    float rawEnvelope = 0.0f;
    float scaledEnvelope = 0.0f;
    int ccValue = 0;
    bool emitCC = false;
};

class EnvelopeExtractor {
public:
    static constexpr int kMaxWindowSamples = 16384;
    static constexpr float kDbFloor = -60.0f;

    EnvelopeExtractor() = default;

    void prepare(double sampleRate) {
        sampleRate_ = (sampleRate > 1.0) ? sampleRate : 44100.0;
        ringBuffer_.assign(kMaxWindowSamples, 0.0);
        reset();
    }

    void reset() {
        std::fill(ringBuffer_.begin(), ringBuffer_.end(), 0.0);
        ringWriteIdx_ = 0;
        ringSum_ = 0.0;
        activeWindowSamples_ = 1;
        emaState_ = 0.0;
        ballisticEnv_ = 0.0;
        holdCounter_ = 0;
        hpfPrevIn_ = 0.0f;
        hpfPrevOut_ = 0.0f;
        lastEmittedCC_ = -1;
        samplesSinceLastCC_ = 0;
        currentCC_ = 0;
    }

    int computeWindowSamples(const EnvelopeParams& p) const {
        int n = 1;
        if (p.windowUnit == WindowUnit::Samples) {
            n = p.windowSamples;
        } else {
            n = static_cast<int>(std::lround((static_cast<double>(p.windowMs) * 0.001) * sampleRate_));
        }
        return std::clamp(n, 1, kMaxWindowSamples);
    }

    static float extractDetectorSample(float left, float right, ChannelMode mode) {
        switch (mode) {
            case ChannelMode::StereoAvg:
                return 0.5f * (left + right);
            case ChannelMode::StereoMax:
                return (std::abs(left) >= std::abs(right)) ? left : right;
            case ChannelMode::Left:
                return left;
            case ChannelMode::Right:
                return right;
        }
        return 0.5f * (left + right);
    }

    SampleResult processSample(float left, float right, const EnvelopeParams& p) {
        SampleResult res;

        // 1. Channel selection & input gain
        float x = extractDetectorSample(left, right, p.channelMode);
        const float gainLin = std::pow(10.0f, p.inputGainDb / 20.0f);
        x *= gainLin;

        // 2. Optional 1-pole high-pass filter for detector sidechain
        if (p.hpfHz > 20.5f) {
            const float rc = 1.0f / (2.0f * 3.14159265358979323846f * p.hpfHz);
            const float dt = static_cast<float>(1.0 / sampleRate_);
            const float alpha = rc / (rc + dt);
            const float y = alpha * (hpfPrevOut_ + x - hpfPrevIn_);
            hpfPrevIn_ = x;
            hpfPrevOut_ = y;
            x = y;
        } else {
            hpfPrevIn_ = x;
            hpfPrevOut_ = x;
        }

        const float absX = std::abs(x);
        res.inputAbs = std::min(absX, 1.0f);

        // 3. Averaging / Detection stage
        const int targetWin = computeWindowSamples(p);
        if (targetWin != activeWindowSamples_ || p.avgMode != lastAvgMode_) {
            recomputeRingForWindow(targetWin, p.avgMode);
            lastAvgMode_ = p.avgMode;
        }

        double detected = 0.0;
        switch (p.avgMode) {
            case AveragingMode::Peak: {
                detected = static_cast<double>(absX);
                break;
            }
            case AveragingMode::SMA: {
                pushRing(static_cast<double>(absX));
                detected = ringSum_ / static_cast<double>(activeWindowSamples_);
                break;
            }
            case AveragingMode::RMS:
            case AveragingMode::RmsDb: {
                const double sq = static_cast<double>(x) * static_cast<double>(x);
                pushRing(sq);
                const double meanSq = std::max(0.0, ringSum_ / static_cast<double>(activeWindowSamples_));
                const double rms = std::sqrt(meanSq);
                if (p.avgMode == AveragingMode::RmsDb) {
                    const double db = 20.0 * std::log10(std::max(rms, 1e-6));
                    detected = std::clamp((db - static_cast<double>(kDbFloor)) / static_cast<double>(-kDbFloor), 0.0, 1.0);
                } else {
                    detected = rms;
                }
                break;
            }
            case AveragingMode::EMA: {
                // Exponential moving average with time constant derived from window
                const double alpha = 2.0 / (static_cast<double>(activeWindowSamples_) + 1.0);
                emaState_ += alpha * (static_cast<double>(absX) - emaState_);
                detected = emaState_;
                break;
            }
        }

        // 4. Attack / Hold / Release ballistics
        const int holdSamples = static_cast<int>(std::lround((static_cast<double>(p.holdMs) * 0.001) * sampleRate_));
        const double attackCoeff = timeMsToCoeff(p.attackMs);
        const double releaseCoeff = timeMsToCoeff(p.releaseMs);

        if (detected >= ballisticEnv_) {
            if (p.attackMs <= 0.01f) {
                ballisticEnv_ = detected;
            } else {
                ballisticEnv_ = attackCoeff * ballisticEnv_ + (1.0 - attackCoeff) * detected;
            }
            holdCounter_ = holdSamples;
        } else {
            if (holdCounter_ > 0) {
                --holdCounter_;
            } else {
                ballisticEnv_ = releaseCoeff * ballisticEnv_ + (1.0 - releaseCoeff) * detected;
            }
        }

        const float rawEnv = static_cast<float>(std::clamp(ballisticEnv_, 0.0, 1.0));
        res.rawEnvelope = rawEnv;

        // 5. Scaler, Threshold/Floor, Curve, Offset, Invert
        float shaped = 0.0f;
        if (rawEnv > p.threshold) {
            const float denom = std::max(1.0f - p.threshold, 1e-5f);
            shaped = (rawEnv - p.threshold) / denom;
        }

        // Curve (power shaping)
        const float curveExp = std::clamp(p.curve, 0.2f, 5.0f);
        shaped = std::pow(std::clamp(shaped, 0.0f, 1.0f), curveExp);

        // Multiplicative scaler + additive offset
        shaped = shaped * p.scale + p.offset;
        shaped = std::clamp(shaped, 0.0f, 1.0f);

        if (p.invert) {
            shaped = 1.0f - shaped;
        }

        res.scaledEnvelope = shaped;

        // 6. Map to target CC range [ccMin, ccMax] (supports ccMin > ccMax)
        const float ccMinF = static_cast<float>(std::clamp(p.ccMin, 0, 127));
        const float ccMaxF = static_cast<float>(std::clamp(p.ccMax, 0, 127));
        const float mapped = ccMinF + shaped * (ccMaxF - ccMinF);
        const int ccVal = std::clamp(static_cast<int>(std::lround(mapped)), 0, 127);

        res.ccValue = ccVal;
        currentCC_ = ccVal;

        // 7. Rate-limiting & change detection for MIDI CC emission
        const int minIntervalSamples = std::max(0, static_cast<int>(std::lround((static_cast<double>(p.rateLimitMs) * 0.001) * sampleRate_)));
        ++samplesSinceLastCC_;

        if (!p.bypassed && ccVal != lastEmittedCC_ && samplesSinceLastCC_ >= minIntervalSamples) {
            res.emitCC = true;
            lastEmittedCC_ = ccVal;
            samplesSinceLastCC_ = 0;
        }

        return res;
    }

    int getCurrentCC() const { return currentCC_; }
    double getSampleRate() const { return sampleRate_; }

private:
    double timeMsToCoeff(float timeMs) const {
        if (timeMs <= 0.01f) {
            return 0.0;
        }
        const double tau = static_cast<double>(timeMs) * 0.001;
        return std::exp(-1.0 / (tau * sampleRate_));
    }

    void pushRing(double value) {
        if (ringBuffer_.empty()) {
            ringBuffer_.assign(kMaxWindowSamples, 0.0);
        }
        const int oldIdx = (ringWriteIdx_ - activeWindowSamples_ + kMaxWindowSamples) % kMaxWindowSamples;
        ringSum_ -= ringBuffer_[static_cast<size_t>(oldIdx)];
        ringBuffer_[static_cast<size_t>(ringWriteIdx_)] = value;
        ringSum_ += value;
        if (ringSum_ < 0.0) {
            ringSum_ = 0.0;
        }
        ringWriteIdx_ = (ringWriteIdx_ + 1) % kMaxWindowSamples;
    }

    void recomputeRingForWindow(int newWindow, AveragingMode newMode) {
        if (ringBuffer_.empty()) {
            ringBuffer_.assign(kMaxWindowSamples, 0.0);
        }
        if (newMode != lastAvgMode_) {
            std::fill(ringBuffer_.begin(), ringBuffer_.end(), 0.0);
            ringSum_ = 0.0;
            activeWindowSamples_ = newWindow;
            return;
        }
        activeWindowSamples_ = newWindow;
        // Recompute exact sum over the most recent activeWindowSamples_ entries
        double sum = 0.0;
        for (int i = 1; i <= activeWindowSamples_; ++i) {
            const int idx = (ringWriteIdx_ - i + kMaxWindowSamples) % kMaxWindowSamples;
            sum += ringBuffer_[static_cast<size_t>(idx)];
        }
        ringSum_ = std::max(0.0, sum);
    }

    double sampleRate_ = 44100.0;
    std::vector<double> ringBuffer_;
    int ringWriteIdx_ = 0;
    double ringSum_ = 0.0;
    int activeWindowSamples_ = 1;
    AveragingMode lastAvgMode_ = AveragingMode::RMS;

    double emaState_ = 0.0;
    double ballisticEnv_ = 0.0;
    int holdCounter_ = 0;

    float hpfPrevIn_ = 0.0f;
    float hpfPrevOut_ = 0.0f;

    int lastEmittedCC_ = -1;
    int samplesSinceLastCC_ = 0;
    int currentCC_ = 0;
};

} // namespace env2cc

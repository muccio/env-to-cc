#include "dsp/EnvelopeExtractor.h"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace env2cc;

namespace {

bool approx(float a, float b, float eps = 0.02f) {
    return std::abs(a - b) <= eps;
}

void testPeakAndCCMapping() {
    EnvelopeExtractor ext;
    ext.prepare(48000.0);

    EnvelopeParams p;
    p.avgMode = AveragingMode::Peak;
    p.attackMs = 0.0f;
    p.releaseMs = 100.0f;
    p.scale = 1.0f;
    p.ccMin = 0;
    p.ccMax = 127;
    p.rateLimitMs = 0.0f;

    auto res = ext.processSample(0.5f, 0.5f, p);
    assert(approx(res.rawEnvelope, 0.5f, 0.001f));
    assert(res.ccValue == 64);
    assert(res.emitCC == true);

    // Same level again -> no duplicate CC emission
    auto res2 = ext.processSample(0.5f, 0.5f, p);
    assert(res2.ccValue == 64);
    assert(res2.emitCC == false);

    // Full scale -> CC 127
    auto res3 = ext.processSample(1.0f, 1.0f, p);
    assert(res3.ccValue == 127);
    assert(res3.emitCC == true);

    std::cout << "[PASS] testPeakAndCCMapping\n";
}

void testRMSAndSMAWindowSamples() {
    EnvelopeExtractor ext;
    ext.prepare(48000.0);

    // Constant 0.5 DC -> RMS = 0.5, SMA = 0.5 after window fills
    EnvelopeParams p;
    p.avgMode = AveragingMode::RMS;
    p.windowUnit = WindowUnit::Samples;
    p.windowSamples = 64;
    p.attackMs = 0.0f;
    p.releaseMs = 1.0f;
    p.rateLimitMs = 0.0f;

    SampleResult last;
    for (int i = 0; i < 64; ++i) {
        last = ext.processSample(0.5f, 0.5f, p);
    }
    assert(approx(last.rawEnvelope, 0.5f, 0.005f));

    // Switch to SMA with 32-sample window, alternating +0.8 / -0.8 -> SMA(|x|) = 0.8
    p.avgMode = AveragingMode::SMA;
    p.windowSamples = 32;
    for (int i = 0; i < 64; ++i) {
        float s = (i % 2 == 0) ? 0.8f : -0.8f;
        last = ext.processSample(s, s, p);
    }
    assert(approx(last.rawEnvelope, 0.8f, 0.005f));

    std::cout << "[PASS] testRMSAndSMAWindowSamples\n";
}

void testEMAAndRmsDbModes() {
    EnvelopeExtractor ext;
    ext.prepare(48000.0);

    EnvelopeParams p;
    p.avgMode = AveragingMode::EMA;
    p.windowUnit = WindowUnit::Milliseconds;
    p.windowMs = 2.0f;
    p.attackMs = 0.0f;
    p.releaseMs = 1.0f;

    SampleResult last;
    for (int i = 0; i < 1000; ++i) {
        last = ext.processSample(0.6f, 0.6f, p);
    }
    assert(approx(last.rawEnvelope, 0.6f, 0.01f));

    // RMS dB mode: -6 dB (~0.501) in [-60, 0] dB range -> ~0.90 normalized
    p.avgMode = AveragingMode::RmsDb;
    p.windowUnit = WindowUnit::Samples;
    p.windowSamples = 64;
    for (int i = 0; i < 128; ++i) {
        last = ext.processSample(0.501187f, 0.501187f, p);
    }
    assert(approx(last.rawEnvelope, 0.9f, 0.02f));

    std::cout << "[PASS] testEMAAndRmsDbModes\n";
}

void testScalerCurveOffsetInvertAndRange() {
    EnvelopeExtractor ext;
    ext.prepare(48000.0);

    EnvelopeParams p;
    p.avgMode = AveragingMode::Peak;
    p.attackMs = 0.0f;
    p.releaseMs = 100.0f;
    p.scale = 2.0f;
    p.offset = 0.1f;
    p.curve = 1.0f;
    p.threshold = 0.0f;
    p.ccMin = 20;
    p.ccMax = 100;
    p.rateLimitMs = 0.0f;

    // Input 0.25 -> raw 0.25 -> * 2.0 + 0.1 = 0.6 -> mapped to [20, 100] = 68
    auto res = ext.processSample(0.25f, 0.25f, p);
    assert(approx(res.scaledEnvelope, 0.6f, 0.005f));
    assert(res.ccValue == 68);

    // Invert = true -> 1.0 - 0.6 = 0.4 -> mapped to [20, 100] = 52
    ext.reset();
    p.invert = true;
    res = ext.processSample(0.25f, 0.25f, p);
    assert(approx(res.scaledEnvelope, 0.4f, 0.005f));
    assert(res.ccValue == 52);

    // Inverted range (ccMin > ccMax): [100, 20] with env 0.6 (invert=false) -> 100 + 0.6*(-80) = 52
    ext.reset();
    p.invert = false;
    p.ccMin = 100;
    p.ccMax = 20;
    res = ext.processSample(0.25f, 0.25f, p);
    assert(res.ccValue == 52);

    std::cout << "[PASS] testScalerCurveOffsetInvertAndRange\n";
}

void testHoldAndRateLimitAndBypass() {
    EnvelopeExtractor ext;
    ext.prepare(1000.0); // 1 kHz = 1 sample per ms for simple timing math

    EnvelopeParams p;
    p.avgMode = AveragingMode::Peak;
    p.attackMs = 0.0f;
    p.holdMs = 10.0f; // 10 samples
    p.releaseMs = 10.0f;
    p.rateLimitMs = 5.0f; // 5 samples

    // Spike to 1.0 at sample 0
    auto r0 = ext.processSample(1.0f, 1.0f, p);
    assert(approx(r0.rawEnvelope, 1.0f, 0.001f));

    // Next 10 samples of silence should hold at 1.0
    for (int i = 0; i < 10; ++i) {
        auto r = ext.processSample(0.0f, 0.0f, p);
        assert(approx(r.rawEnvelope, 1.0f, 0.001f));
    }

    // After hold expires, release decays
    auto rDecay = ext.processSample(0.0f, 0.0f, p);
    assert(rDecay.rawEnvelope < 0.99f);

    // Bypass suppresses CC emission
    ext.reset();
    p.bypassed = true;
    p.rateLimitMs = 0.0f;
    auto rBypass = ext.processSample(1.0f, 1.0f, p);
    assert(rBypass.emitCC == false);

    std::cout << "[PASS] testHoldAndRateLimitAndBypass\n";
}

} // namespace

int main() {
    testPeakAndCCMapping();
    testRMSAndSMAWindowSamples();
    testEMAAndRmsDbModes();
    testScalerCurveOffsetInvertAndRange();
    testHoldAndRateLimitAndBypass();
    std::cout << "All EnvelopeExtractor tests passed!\n";
    return 0;
}

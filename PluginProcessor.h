#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>
#include <limits>
#include "SynthVoice.h"

#ifndef TUNERR_EFFECT
 #define TUNERR_EFFECT 0
#endif

class TunerrProcessor : public juce::AudioProcessor
{
public:
    TunerrProcessor();
    ~TunerrProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TUNERR"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // ---- data shared with the UI (audio thread writes, UI thread reads) ----
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };   // max since last UI read
    std::atomic<float> inPeak { 0.0f };                  // pre-mix-chain peak (clip detection)
    std::atomic<float> rmsL { 0.0f }, rmsR { 0.0f };
    std::atomic<float> midEnergy { 0.0f }, sideEnergy { 0.0f };

    static constexpr int scopeSize = 16384;
    juce::AbstractFifo scopeFifo { scopeSize };
    std::array<float, scopeSize> scopeBuf {};

private:
    using Coeffs = juce::dsp::IIR::Coefficients<float>;
    using Filt = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, Coeffs>;

    juce::Synthesiser synth;

    Filt hpf, lowShelf, lowMid, highShelf;
    juce::dsp::Compressor<float> comp;
    juce::dsp::Limiter<float> limiter;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay { 2 * 96000 };
    juce::Reverb reverb;

    static constexpr float nan = std::numeric_limits<float>::quiet_NaN();
    float lastHpf = nan, lastLow = nan, lastLowMid = nan, lastHigh = nan;
    float lastOutGain = 1.0f;
    double sr = 44100.0;

    void pushScope(const juce::AudioBuffer<float>& b);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TunerrProcessor)
};

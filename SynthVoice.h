#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

struct SynthSound : public juce::SynthesiserSound
{
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class SynthVoice : public juce::SynthesiserVoice
{
public:
    explicit SynthVoice(juce::AudioProcessorValueTreeState& s) : apvts(s) {}

    bool canPlaySound(juce::SynthesiserSound* s) override
    {
        return dynamic_cast<SynthSound*>(s) != nullptr;
    }

    void prepare(double sr, int block)
    {
        sampleRate = sr;
        adsr.setSampleRate(sr);
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 1 };
        filter.prepare(spec);
        filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    }

    void startNote(int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheel) override
    {
        freqBase = (float) juce::MidiMessage::getMidiNoteInHertz(midiNote);
        vel = velocity;
        phase1 = 0.0f;
        phase2 = 0.37f;
        pitchWheelMoved(pitchWheel);

        juce::ADSR::Parameters ap { get("attack"), get("decay"), get("sustain"), get("release") };
        adsr.setParameters(ap);
        adsr.noteOn();
        filter.reset();
    }

    void stopNote(float, bool allowTailOff) override
    {
        if (allowTailOff)
            adsr.noteOff();
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved(int v) override
    {
        bend = std::pow(2.0f, ((float) (v - 8192) / 8192.0f) * 2.0f / 12.0f);
    }

    void controllerMoved(int, int) override {}

    void renderNextBlock(juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (getCurrentlyPlayingNote() < 0)
            return;

        const int wave = (int) get("wave");
        const float level = get("level");
        const float detuneRatio = std::pow(2.0f, get("detune") / 1200.0f);

        filter.setCutoffFrequency(get("cutoff"));
        filter.setResonance(get("res"));

        const float f1 = freqBase * bend;
        const float f2 = f1 * detuneRatio;
        const float dt1 = f1 / (float) sampleRate;
        const float dt2 = f2 / (float) sampleRate;
        const int numCh = out.getNumChannels();

        for (int i = 0; i < num; ++i)
        {
            float s = 0.5f * (osc(wave, phase1, dt1) + osc(wave, phase2, dt2));
            s = filter.processSample(0, s);
            s *= adsr.getNextSample() * level * vel * 0.5f;

            for (int ch = 0; ch < numCh; ++ch)
                out.addSample(ch, start + i, s);

            phase1 += dt1; if (phase1 >= 1.0f) phase1 -= 1.0f;
            phase2 += dt2; if (phase2 >= 1.0f) phase2 -= 1.0f;
        }

        if (! adsr.isActive())
            clearCurrentNote();
    }

private:
    float get(const char* id) const { return apvts.getRawParameterValue(id)->load(); }

    static float polyBlep(float t, float dt)
    {
        if (t < dt)         { t /= dt;               return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt)  { t = (t - 1.0f) / dt;   return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    static float osc(int wave, float t, float dt)
    {
        switch (wave)
        {
            case 0: return 2.0f * t - 1.0f - polyBlep(t, dt);                         // saw
            case 1: {                                                                 // square
                float t2 = t + 0.5f; if (t2 >= 1.0f) t2 -= 1.0f;
                return (t < 0.5f ? 1.0f : -1.0f) + polyBlep(t, dt) - polyBlep(t2, dt);
            }
            case 2: return 2.0f * std::abs(2.0f * t - 1.0f) - 1.0f;                   // triangle
            default: return std::sin(juce::MathConstants<float>::twoPi * t);          // sine
        }
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter;
    double sampleRate = 44100.0;
    float freqBase = 440.0f, vel = 1.0f, bend = 1.0f, phase1 = 0.0f, phase2 = 0.0f;
};

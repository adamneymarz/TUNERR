#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using R = juce::NormalisableRange<float>;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto f = [&p](const char* id, const char* name, float lo, float hi, float def, float skew = 1.0f)
    {
        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, 1 }, name, R(lo, hi, 0.0f, skew), def));
    };

    // Mix & Master
    f("hpf",        "High-pass",       20.0f, 500.0f, 20.0f, 0.4f);
    f("lowGain",    "Low shelf",       -12.0f, 12.0f, 0.0f);
    f("lowMidGain", "Low-mid",         -12.0f, 12.0f, 0.0f);
    f("highGain",   "High shelf",      -12.0f, 12.0f, 0.0f);
    f("compThresh", "Comp threshold",  -40.0f, 0.0f, 0.0f);
    f("compRatio",  "Comp ratio",      1.0f, 10.0f, 1.0f);
    f("drive",      "Saturation",      0.0f, 1.0f, 0.0f);
    f("width",      "Stereo width",    0.0f, 2.0f, 1.0f);
    f("outGain",    "Output gain",     -24.0f, 12.0f, 0.0f);
    f("ceiling",    "Limiter ceiling", -12.0f, 0.0f, -0.3f);
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "mixBypass", 1 }, "Bypass mix chain", false));

    // Synth
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "wave", 1 }, "Waveform",
        juce::StringArray { "Saw", "Square", "Triangle", "Sine" }, 0));
    f("level",   "Level",   0.0f, 1.0f, 0.6f);
    f("detune",  "Detune",  0.0f, 50.0f, 8.0f);
    f("cutoff",  "Cutoff",  20.0f, 20000.0f, 8000.0f, 0.3f);
    f("res",     "Resonance", 0.5f, 10.0f, 0.7f);
    f("attack",  "Attack",  0.001f, 2.0f, 0.01f, 0.4f);
    f("decay",   "Decay",   0.01f, 2.0f, 0.2f, 0.4f);
    f("sustain", "Sustain", 0.0f, 1.0f, 0.7f);
    f("release", "Release", 0.01f, 4.0f, 0.3f, 0.4f);

    // Beat FX
    f("delayTime", "Delay time",   10.0f, 1000.0f, 350.0f);
    f("delayFb",   "Delay feedback", 0.0f, 0.95f, 0.3f);
    f("delayMix",  "Delay mix",    0.0f, 1.0f, 0.0f);
    f("reverbSize","Reverb size",  0.0f, 1.0f, 0.5f);
    f("reverbMix", "Reverb mix",   0.0f, 1.0f, 0.0f);
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "crush", 1 }, "Bit depth", R(4.0f, 16.0f, 1.0f), 16.0f));

    return { p.begin(), p.end() };
}

TunerrProcessor::TunerrProcessor()
    : AudioProcessor(BusesProperties()
#if TUNERR_EFFECT
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout())
{
    synth.addSound(new SynthSound());
    for (int i = 0; i < 8; ++i)
        synth.addVoice(new SynthVoice(apvts));
}

bool TunerrProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
#if TUNERR_EFFECT
    return l.getMainInputChannelSet() == l.getMainOutputChannelSet();
#else
    return true;
#endif
}

void TunerrProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    hpf.prepare(spec); lowShelf.prepare(spec); lowMid.prepare(spec); highShelf.prepare(spec);
    hpf.reset(); lowShelf.reset(); lowMid.reset(); highShelf.reset();
    lastHpf = lastLow = lastLowMid = lastHigh = nan;

    comp.prepare(spec);
    limiter.prepare(spec);
    limiter.setRelease(100.0f);

    delay.setMaximumDelayInSamples((int) (sampleRate * 1.2) + 8);
    delay.prepare(spec);
    delay.reset();

    reverb.setSampleRate(sampleRate);
    reverb.reset();

    synth.setCurrentPlaybackSampleRate(sampleRate);
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<SynthVoice*>(synth.getVoice(i)))
            v->prepare(sampleRate, samplesPerBlock);

    lastOutGain = juce::Decibels::decibelsToGain(apvts.getRawParameterValue("outGain")->load());
}

void TunerrProcessor::pushScope(const juce::AudioBuffer<float>& b)
{
    const int n = b.getNumSamples();
    const float* l = b.getReadPointer(0);
    const float* r = b.getReadPointer(b.getNumChannels() > 1 ? 1 : 0);

    int s1, z1, s2, z2;
    scopeFifo.prepareToWrite(n, s1, z1, s2, z2);
    int k = 0;
    for (int i = 0; i < z1; ++i, ++k) scopeBuf[(size_t) (s1 + i)] = 0.5f * (l[k] + r[k]);
    for (int i = 0; i < z2; ++i, ++k) scopeBuf[(size_t) (s2 + i)] = 0.5f * (l[k] + r[k]);
    scopeFifo.finishedWrite(z1 + z2);
}

void TunerrProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0 || buffer.getNumChannels() < 2)
        return;

#if TUNERR_EFFECT
    juce::ignoreUnused(midi);
#else
    buffer.clear();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);
    synth.renderNextBlock(buffer, midi, 0, n);
#endif

    auto P = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    float* L = buffer.getWritePointer(0);
    float* R = buffer.getWritePointer(1);

    // ---------------- Beat FX: bit crush -> delay -> reverb ----------------
    const float bits = P("crush");
    if (bits < 15.5f)
    {
        const float steps = std::pow(2.0f, bits - 1.0f);
        for (int ch = 0; ch < 2; ++ch)
        {
            float* d = buffer.getWritePointer(ch);
            for (int i = 0; i < n; ++i)
                d[i] = std::round(d[i] * steps) / steps;
        }
    }

    {
        const float dSamp = juce::jlimit(1.0f, (float) sr, P("delayTime") * 0.001f * (float) sr);
        const float fb = P("delayFb"), mix = P("delayMix");
        for (int ch = 0; ch < 2; ++ch)
        {
            float* d = buffer.getWritePointer(ch);
            for (int i = 0; i < n; ++i)
            {
                const float in = d[i];
                const float dl = delay.popSample(ch, dSamp);
                delay.pushSample(ch, in + dl * fb);
                d[i] = in + dl * mix;
            }
        }
    }

    {
        juce::Reverb::Parameters rp;
        const float m = P("reverbMix");
        rp.roomSize = P("reverbSize");
        rp.damping = 0.5f;
        rp.width = 1.0f;
        rp.wetLevel = m;
        rp.dryLevel = 1.0f - 0.5f * m;
        reverb.setParameters(rp);
        reverb.processStereo(L, R, n);
    }

    // peak going into the mix chain (used for clip detection)
    inPeak.store(std::max(inPeak.load(), buffer.getMagnitude(0, n)));

    // ---------------- Mix & Master chain ----------------
    if (P("mixBypass") < 0.5f)
    {
        const float hp = P("hpf"), lg = P("lowGain"), mg = P("lowMidGain"), hg = P("highGain");
        if (hp != lastHpf)   { lastHpf = hp;     *hpf.state = *Coeffs::makeHighPass(sr, hp); }
        if (lg != lastLow)   { lastLow = lg;     *lowShelf.state = *Coeffs::makeLowShelf(sr, 120.0f, 0.707f, juce::Decibels::decibelsToGain(lg)); }
        if (mg != lastLowMid){ lastLowMid = mg;  *lowMid.state = *Coeffs::makePeakFilter(sr, 350.0f, 1.0f, juce::Decibels::decibelsToGain(mg)); }
        if (hg != lastHigh)  { lastHigh = hg;    *highShelf.state = *Coeffs::makeHighShelf(sr, 8000.0f, 0.707f, juce::Decibels::decibelsToGain(hg)); }

        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> ctx(block);
        hpf.process(ctx);
        lowShelf.process(ctx);
        lowMid.process(ctx);
        highShelf.process(ctx);

        if (P("compRatio") > 1.05f)
        {
            comp.setThreshold(P("compThresh"));
            comp.setRatio(P("compRatio"));
            comp.setAttack(10.0f);
            comp.setRelease(120.0f);
            comp.process(ctx);
        }

        const float drive = P("drive");
        if (drive > 0.001f)
        {
            const float g = 1.0f + drive * 9.0f;
            const float norm = 1.0f / std::sqrt(g);
            for (int ch = 0; ch < 2; ++ch)
            {
                float* d = buffer.getWritePointer(ch);
                for (int i = 0; i < n; ++i)
                    d[i] = std::tanh(d[i] * g) * norm;
            }
        }

        const float w = P("width");
        if (std::abs(w - 1.0f) > 0.001f)
        {
            for (int i = 0; i < n; ++i)
            {
                const float mid = 0.5f * (L[i] + R[i]);
                const float side = 0.5f * (L[i] - R[i]) * w;
                L[i] = mid + side;
                R[i] = mid - side;
            }
        }

        const float newGain = juce::Decibels::decibelsToGain(P("outGain"));
        buffer.applyGainRamp(0, n, lastOutGain, newGain);
        lastOutGain = newGain;

        limiter.setThreshold(P("ceiling"));
        limiter.process(ctx);
    }

    // ---------------- Metering (real signal) ----------------
    peakL.store(std::max(peakL.load(), buffer.getMagnitude(0, 0, n)));
    peakR.store(std::max(peakR.load(), buffer.getMagnitude(1, 0, n)));
    rmsL.store(buffer.getRMSLevel(0, 0, n));
    rmsR.store(buffer.getRMSLevel(1, 0, n));

    float me = 0.0f, se = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float m = 0.5f * (L[i] + R[i]), s = 0.5f * (L[i] - R[i]);
        me += m * m; se += s * s;
    }
    midEnergy.store(me / (float) n);
    sideEnergy.store(se / (float) n);

    pushScope(buffer);
}

juce::AudioProcessorEditor* TunerrProcessor::createEditor()
{
    return new TunerrEditor(*this);
}

void TunerrProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void TunerrProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TunerrProcessor();
}

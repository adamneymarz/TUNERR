#pragma once
#include "PluginProcessor.h"
#include <vector>

namespace tunerr
{
using namespace juce;

namespace col
{
    inline const Colour bg(0xfff3f5f8), panel(0xffffffff), ink(0xff171a1f),
                        grey(0xff8b939e), line(0xffe3e7ec), accent(0xff12b8ff);
}

inline void drawPanel(Graphics& g, Rectangle<float> r, const String& title = {})
{
    for (int i = 4; i >= 1; --i)
    {
        g.setColour(Colours::black.withAlpha(0.012f * (float) i));
        g.fillRoundedRectangle(r.expanded((float) i).translated(0.0f, (float) i * 0.8f), 18.0f + (float) i);
    }
    g.setColour(col::panel);
    g.fillRoundedRectangle(r, 18.0f);
    g.setColour(col::line);
    g.drawRoundedRectangle(r.reduced(0.5f), 18.0f, 1.0f);

    if (title.isNotEmpty())
    {
        g.setColour(col::grey);
        g.setFont(Font(FontOptions(11.0f, Font::bold)));
        g.drawText(title, Rectangle<float>(r.getX() + 20.0f, r.getY() + 12.0f, r.getWidth() - 40.0f, 14.0f),
                   Justification::centredLeft);
    }
}

// ------------------------------------------------------------------ look and feel
class WhiteLookAndFeel : public LookAndFeel_V4
{
public:
    WhiteLookAndFeel()
    {
        setColour(Label::textColourId, col::ink);
        setColour(Slider::textBoxTextColourId, col::ink);
        setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(TextButton::textColourOffId, col::ink);
        setColour(TextButton::textColourOnId, Colours::white);
        setColour(ComboBox::backgroundColourId, col::bg);
        setColour(ComboBox::textColourId, col::ink);
        setColour(ComboBox::outlineColourId, col::line);
        setColour(ComboBox::arrowColourId, col::grey);
        setColour(PopupMenu::backgroundColourId, col::panel);
        setColour(PopupMenu::textColourId, col::ink);
        setColour(PopupMenu::highlightedBackgroundColourId, col::accent);
        setColour(PopupMenu::highlightedTextColourId, Colours::white);
    }

    void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos,
                          float a0, float a1, Slider&) override
    {
        auto b = Rectangle<int>(x, y, w, h).toFloat().reduced(8.0f);
        const float d = jmin(b.getWidth(), b.getHeight());
        b = b.withSizeKeepingCentre(d, d);
        const auto c = b.getCentre();

        for (int i = 3; i >= 1; --i)
        {
            g.setColour(Colours::black.withAlpha(0.025f * (float) i));
            g.fillEllipse(b.expanded((float) i).translated(0.0f, (float) i));
        }
        g.setColour(Colours::white);
        g.fillEllipse(b);
        g.setColour(col::line);
        g.drawEllipse(b, 1.0f);

        const float rad = d * 0.5f + 4.0f;
        const float ang = a0 + pos * (a1 - a0);

        Path track;
        track.addCentredArc(c.x, c.y, rad, rad, 0.0f, a0, a1, true);
        g.setColour(col::line);
        g.strokePath(track, PathStrokeType(2.5f, PathStrokeType::curved, PathStrokeType::rounded));

        Path val;
        val.addCentredArc(c.x, c.y, rad, rad, 0.0f, a0, ang, true);
        g.setColour(col::accent);
        g.strokePath(val, PathStrokeType(2.5f, PathStrokeType::curved, PathStrokeType::rounded));

        g.setColour(col::ink);
        g.drawLine(Line<float>(c.getPointOnCircumference(d * 0.18f, ang),
                               c.getPointOnCircumference(d * 0.40f, ang)), 2.5f);
    }

    void drawButtonBackground(Graphics& g, Button& btn, const Colour&, bool over, bool down) override
    {
        auto r = btn.getLocalBounds().toFloat().reduced(1.0f);
        const bool on = btn.getToggleState();
        Colour c = on ? col::accent : col::panel;
        if (down) c = c.darker(0.12f);
        else if (over && ! on) c = c.darker(0.04f);
        g.setColour(c);
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(on ? col::accent : col::line);
        g.drawRoundedRectangle(r, 10.0f, 1.0f);
    }
};

// ------------------------------------------------------------------ knob
class Knob : public Component
{
public:
    Knob(AudioProcessorValueTreeState& s, const String& id, const String& name, const String& suffix = {})
        : att(s, id, slider)
    {
        slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(Slider::TextBoxBelow, false, 80, 16);
        slider.setTextValueSuffix(suffix);
        slider.setRotaryParameters(MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
        addAndMakeVisible(slider);

        label.setText(name, dontSendNotification);
        label.setJustificationType(Justification::centred);
        label.setFont(Font(FontOptions(11.5f, Font::bold)));
        label.setColour(Label::textColourId, col::grey);
        addAndMakeVisible(label);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds(r.removeFromTop(16));
        slider.setBounds(r);
    }

private:
    Slider slider;
    Label label;
    AudioProcessorValueTreeState::SliderAttachment att;
};

inline void addKnob(Component& parent, OwnedArray<Knob>& arr, AudioProcessorValueTreeState& s,
                    const String& id, const String& name, const String& suffix = {})
{
    auto* k = new Knob(s, id, name, suffix);
    arr.add(k);
    parent.addAndMakeVisible(k);
}

inline void layoutGrid(Rectangle<int> area, OwnedArray<Knob>& ks, int perRow)
{
    if (ks.isEmpty()) return;
    const int rows = (ks.size() + perRow - 1) / perRow;
    const int w = area.getWidth() / perRow, h = area.getHeight() / rows;
    for (int i = 0; i < ks.size(); ++i)
        ks[i]->setBounds(area.getX() + (i % perRow) * w, area.getY() + (i / perRow) * h, w, h);
}

// ------------------------------------------------------------------ analyser (real FFT of real output)
class AnalyserView : public Component, private Timer
{
public:
    static constexpr int fftOrder = 11, N = 1 << fftOrder;

    explicit AnalyserView(TunerrProcessor& p)
        : proc(p), fft(fftOrder), window((size_t) N, dsp::WindowingFunction<float>::hann)
    {
        smooth.fill(-100.0f);
    }

    // readouts used by the recommendations
    float bandLow = -100, bandLowMid = -100, bandMid = -100, bandHigh = -100;
    float rmsDb = -100, widthRatio = 1.0f;
    bool clipping = false;

    void visibilityChanged() override
    {
        if (isVisible()) startTimerHz(30); else stopTimer();
    }

    void paint(Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(4.0f);
        drawPanel(g, b, "SPECTRUM  /  LEVELS");

        auto inner = b.reduced(20.0f);
        inner.removeFromTop(16.0f);
        auto meters = inner.removeFromRight(120.0f);
        inner.removeFromRight(16.0f);
        const auto spec = inner;

        // grid
        g.setColour(col::line);
        for (float f : { 100.0f, 1000.0f, 10000.0f })
        {
            const float x = spec.getX() + spec.getWidth() * std::log10(f / 20.0f) / 3.0f;
            g.drawVerticalLine((int) x, spec.getY(), spec.getBottom());
        }
        for (float db : { -20.0f, -40.0f, -60.0f, -80.0f })
            g.drawHorizontalLine((int) dbToY(db, spec), spec.getX(), spec.getRight());

        g.setColour(col::grey);
        g.setFont(10.0f);
        g.drawText("100", Rectangle<float>(spec.getX() + spec.getWidth() * 0.333f - 20, spec.getBottom() - 12, 40, 12), Justification::centred);
        g.drawText("1k",  Rectangle<float>(spec.getX() + spec.getWidth() * 0.667f - 20, spec.getBottom() - 12, 40, 12), Justification::centred);
        g.drawText("10k", Rectangle<float>(spec.getX() + spec.getWidth() * 0.999f - 40, spec.getBottom() - 12, 40, 12), Justification::centred);

        // spectrum path
        const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0;
        Path p;
        const int w = (int) spec.getWidth();
        for (int px = 0; px <= w; px += 2)
        {
            const float f = 20.0f * std::pow(1000.0f, (float) px / (float) w);
            const int k = jlimit(1, N / 2 - 1, (int) (f * (float) N / (float) sr));
            const float y = dbToY(smooth[(size_t) k], spec);
            if (px == 0) p.startNewSubPath(spec.getX(), y); else p.lineTo(spec.getX() + (float) px, y);
        }
        Path fill(p);
        fill.lineTo(spec.getRight(), spec.getBottom());
        fill.lineTo(spec.getX(), spec.getBottom());
        fill.closeSubPath();
        g.setColour(col::accent.withAlpha(0.14f));
        g.fillPath(fill);
        g.setColour(col::accent);
        g.strokePath(p, PathStrokeType(1.6f));

        // meters
        auto drawBar = [&](Rectangle<float> r, float db, const String& name)
        {
            g.setColour(col::bg);
            g.fillRoundedRectangle(r, 4.0f);
            const float t = jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
            auto fillR = r.withTrimmedTop(r.getHeight() * (1.0f - t));
            g.setColour(db > -1.0f ? Colour(0xffff4d4d) : col::accent);
            g.fillRoundedRectangle(fillR, 4.0f);
            g.setColour(col::grey);
            g.setFont(10.0f);
            g.drawText(name, r.withY(r.getBottom() + 2).withHeight(12), Justification::centred);
        };
        auto m = meters.withTrimmedBottom(16.0f);
        drawBar(Rectangle<float>(m.getX() + 8, m.getY(), 22, m.getHeight()), peakDbL, "L");
        drawBar(Rectangle<float>(m.getX() + 38, m.getY(), 22, m.getHeight()), peakDbR, "R");

        g.setColour(col::ink);
        g.setFont(Font(FontOptions(11.0f, Font::bold)));
        auto txt = Rectangle<float>(m.getX() + 68, m.getY(), 52, m.getHeight());
        g.drawFittedText("PEAK\n" + dbText(jmax(peakDbL, peakDbR)) + "\n\nRMS\n" + dbText(rmsDb)
                         + "\n\nWIDTH\n" + String(widthRatio, 2),
                         txt.toNearestInt(), Justification::topLeft, 12);
    }

private:
    static float dbToY(float db, Rectangle<float> r)
    {
        return r.getBottom() - r.getHeight() * jlimit(0.0f, 1.0f, (db + 90.0f) / 90.0f);
    }
    static String dbText(float db) { return db < -99.0f ? String("-inf") : String(db, 1); }

    float bandDb(float f0, float f1) const
    {
        const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0;
        const int k0 = jmax(1, (int) (f0 * N / sr));
        int k1 = jmin(N / 2 - 1, (int) (f1 * N / sr));
        if (k1 < k0) k1 = k0;
        double pw = 0.0;
        for (int k = k0; k <= k1; ++k) pw += std::pow(10.0, smooth[(size_t) k] / 10.0);
        return (float) (10.0 * std::log10(pw / (k1 - k0 + 1) + 1e-12));
    }

    void timerCallback() override
    {
        // pull new audio from the audio thread
        const int ready = proc.scopeFifo.getNumReady();
        if (ready > 0)
        {
            int s1, z1, s2, z2;
            proc.scopeFifo.prepareToRead(ready, s1, z1, s2, z2);
            for (int i = 0; i < z1; ++i) pushSample(proc.scopeBuf[(size_t) (s1 + i)]);
            for (int i = 0; i < z2; ++i) pushSample(proc.scopeBuf[(size_t) (s2 + i)]);
            proc.scopeFifo.finishedRead(z1 + z2);
        }

        for (int i = 0; i < N; ++i) data[(size_t) i] = hist[(size_t) ((histPos + i) % N)];
        std::fill(data.begin() + N, data.end(), 0.0f);
        window.multiplyWithWindowingTable(data.data(), (size_t) N);
        fft.performFrequencyOnlyForwardTransform(data.data());

        for (int k = 0; k < N / 2; ++k)
        {
            const float db = Decibels::gainToDecibels(data[(size_t) k] / ((float) N * 0.25f), -100.0f);
            smooth[(size_t) k] += (db - smooth[(size_t) k]) * 0.35f;
        }

        // meters
        auto upd = [](float& held, float lin) { held = jmax(Decibels::gainToDecibels(lin, -100.0f), held - 0.7f); };
        upd(peakDbL, proc.peakL.exchange(0.0f));
        upd(peakDbR, proc.peakR.exchange(0.0f));
        const float r = Decibels::gainToDecibels(jmax(proc.rmsL.load(), proc.rmsR.load()), -100.0f);
        rmsDb += (r - rmsDb) * 0.15f;

        if (proc.inPeak.exchange(0.0f) >= 1.0f) clipHold = 60;
        else if (clipHold > 0) --clipHold;
        clipping = clipHold > 0;

        const float me = proc.midEnergy.load(), se = proc.sideEnergy.load();
        widthRatio += (std::sqrt(se / (me + 1.0e-9f)) - widthRatio) * 0.1f;

        bandLow    += (bandDb(20, 150)    - bandLow)    * 0.2f;
        bandLowMid += (bandDb(200, 500)   - bandLowMid) * 0.2f;
        bandMid    += (bandDb(500, 2000)  - bandMid)    * 0.2f;
        bandHigh   += (bandDb(5000, 12000)- bandHigh)   * 0.2f;

        repaint();
    }

    void pushSample(float x) { hist[(size_t) histPos] = x; histPos = (histPos + 1) % N; }

    TunerrProcessor& proc;
    dsp::FFT fft;
    dsp::WindowingFunction<float> window;
    std::array<float, N> hist {};
    std::array<float, 2 * N> data {};
    std::array<float, N / 2> smooth {};
    int histPos = 0, clipHold = 0;
    float peakDbL = -100, peakDbR = -100;
};

// ------------------------------------------------------------------ page 1
class MixPage : public Component, private Timer
{
public:
    explicit MixPage(TunerrProcessor& p) : proc(p), analyser(p), bypassAtt(p.apvts, "mixBypass", bypassBtn)
    {
        addAndMakeVisible(analyser);

        struct Def { const char* id; const char* name; const char* suffix; };
        static const Def defs[] = {
            { "hpf", "High-pass", " Hz" }, { "lowGain", "Low 120 Hz", " dB" },
            { "lowMidGain", "Low-mid 350 Hz", " dB" }, { "highGain", "High 8 kHz", " dB" },
            { "compThresh", "Comp threshold", " dB" }, { "compRatio", "Comp ratio", ":1" },
            { "drive", "Saturation", "" }, { "width", "Stereo width", "" },
            { "outGain", "Output gain", " dB" }, { "ceiling", "Limiter ceiling", " dB" } };
        for (auto& d : defs) addKnob(*this, knobs, p.apvts, d.id, d.name, d.suffix);

        bypassBtn.setButtonText("BYPASS MIX CHAIN (A/B)");
        bypassBtn.setClickingTogglesState(true);
        addAndMakeVisible(bypassBtn);

        for (int i = 0; i < maxRecs; ++i)
        {
            recLabel[i].setFont(Font(FontOptions(12.0f)));
            recLabel[i].setJustificationType(Justification::centredLeft);
            addAndMakeVisible(recLabel[i]);
            recBtn[i].setButtonText("Apply");
            recBtn[i].onClick = [this, i] { if (i < (int) current.size()) applyRec(current[(size_t) i]); };
            addAndMakeVisible(recBtn[i]);
        }
        refreshRecs();
    }

    void visibilityChanged() override
    {
        if (isVisible()) startTimerHz(2); else stopTimer();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto right = r.removeFromRight(360);
        r.removeFromRight(12);
        analyser.setBounds(r.removeFromTop(230));
        r.removeFromTop(12);
        controlsArea = r;
        recsArea = right;

        auto c = controlsArea.reduced(16);
        c.removeFromTop(22);
        bypassBtn.setBounds(controlsArea.getRight() - 216, controlsArea.getY() + 8, 200, 24);
        layoutGrid(c, knobs, 5);

        auto rr = recsArea.reduced(16);
        rr.removeFromTop(26);
        for (int i = 0; i < maxRecs; ++i)
        {
            auto row = rr.removeFromTop(66);
            recBtn[i].setBounds(row.removeFromRight(64).withSizeKeepingCentre(64, 28));
            recLabel[i].setBounds(row.reduced(0, 2));
        }
    }

    void paint(Graphics& g) override
    {
        drawPanel(g, controlsArea.toFloat().reduced(4.0f), "MIX TOOLS");
        drawPanel(g, recsArea.toFloat().reduced(4.0f), "SUGGESTED CHANGES");
    }

private:
    struct Rec { String text; String param; float delta; };
    static constexpr int maxRecs = 5;

    void refreshRecs()
    {
        std::vector<Rec> r;
        const bool signal = analyser.rmsDb > -55.0f;

        if (analyser.clipping)
            r.push_back({ "CLIPPING - the signal hit 0 dBFS, which causes harsh distortion. Parameter: Output gain. Try lowering it by 3 dB, or turn the source down.", "outGain", -3.0f });

        if (signal)
        {
            if (analyser.bandLow - analyser.bandMid > 20.0f)
                r.push_back({ "LOW END HEAVY - bass (20-150 Hz) sits far above the mids and eats headroom. Parameter: Low 120 Hz shelf. Try -2 dB.", "lowGain", -2.0f });
            if (analyser.bandLowMid - analyser.bandMid > 8.0f)
                r.push_back({ "MUDDY LOW-MIDS - energy around 200-500 Hz is crowding the mix. Parameter: Low-mid 350 Hz. Try a -2 dB cut.", "lowMidGain", -2.0f });
            if (analyser.bandHigh - analyser.bandMid > -10.0f)
                r.push_back({ "HARSH HIGHS - 5-12 kHz is strong relative to the mids and may sound fatiguing. Parameter: High 8 kHz shelf. Try -2 dB.", "highGain", -2.0f });
            if (analyser.widthRatio < 0.05f)
                r.push_back({ "NARROW STEREO - almost no side information, so this sounds mono. Parameter: Stereo width. Try +0.3.", "width", 0.3f });
            if (analyser.rmsDb < -24.0f)
                r.push_back({ "QUIET - output RMS is about " + String(analyser.rmsDb, 0) + " dB, low for a finished mix. Parameter: Output gain. Try +3 dB (the limiter guards peaks).", "outGain", 3.0f });
        }

        current = r;
        for (int i = 0; i < maxRecs; ++i)
        {
            const bool has = i < (int) r.size();
            recBtn[i].setVisible(has);
            if (has) recLabel[i].setText(r[(size_t) i].text, dontSendNotification);
            else if (i == 0)
                recLabel[i].setText(signal ? "No issues detected right now. (These checks are simple heuristics.)"
                                           : "Waiting for audio - play something through TUNERR.", dontSendNotification);
            else recLabel[i].setText({}, dontSendNotification);
        }
    }

    void applyRec(const Rec& rec)
    {
        if (auto* prm = proc.apvts.getParameter(rec.param))
        {
            const auto range = prm->getNormalisableRange();
            const float cur = range.convertFrom0to1(prm->getValue());
            const float nv = jlimit(range.start, range.end, cur + rec.delta);
            prm->beginChangeGesture();
            prm->setValueNotifyingHost(range.convertTo0to1(nv));
            prm->endChangeGesture();
        }
    }

    void timerCallback() override { refreshRecs(); }

    TunerrProcessor& proc;
    AnalyserView analyser;
    OwnedArray<Knob> knobs;
    TextButton bypassBtn;
    AudioProcessorValueTreeState::ButtonAttachment bypassAtt;
    Label recLabel[maxRecs];
    TextButton recBtn[maxRecs];
    std::vector<Rec> current;
    Rectangle<int> controlsArea, recsArea;
};

// ------------------------------------------------------------------ envelope preview (drawn from real parameters)
class EnvelopeView : public Component, private Timer
{
public:
    explicit EnvelopeView(AudioProcessorValueTreeState& s) : apvts(s) {}
    void visibilityChanged() override { if (isVisible()) startTimerHz(20); else stopTimer(); }

    void paint(Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(20.0f);
        r.removeFromTop(14.0f);
        auto v = [this](const char* id) { return apvts.getRawParameterValue(id)->load(); };
        const float a = v("attack"), d = v("decay"), s = v("sustain"), rel = v("release"), hold = 0.5f;
        const float total = a + d + hold + rel;
        auto X = [&](float t) { return r.getX() + r.getWidth() * t / total; };
        const float top = r.getY(), bot = r.getBottom(), sy = bot - (bot - top) * s;

        Path p;
        p.startNewSubPath(X(0), bot);
        p.lineTo(X(a), top);
        p.lineTo(X(a + d), sy);
        p.lineTo(X(a + d + hold), sy);
        p.lineTo(X(total), bot);
        Path f(p); f.closeSubPath();
        g.setColour(col::accent.withAlpha(0.14f)); g.fillPath(f);
        g.setColour(col::accent); g.strokePath(p, PathStrokeType(2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

private:
    void timerCallback() override { repaint(); }
    AudioProcessorValueTreeState& apvts;
};

// ------------------------------------------------------------------ page 2
class SynthPage : public Component
{
public:
    explicit SynthPage(TunerrProcessor& p)
        : waveAtt(p.apvts, "wave", waveBox), envView(p.apvts),
          keyboard(p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
    {
        waveBox.addItemList({ "Saw", "Square", "Triangle", "Sine" }, 1);
        addAndMakeVisible(waveBox);
        addKnob(*this, oscKnobs, p.apvts, "level", "Level");
        addKnob(*this, oscKnobs, p.apvts, "detune", "Detune", " ct");
        addKnob(*this, filtKnobs, p.apvts, "cutoff", "Cutoff", " Hz");
        addKnob(*this, filtKnobs, p.apvts, "res", "Resonance");
        addKnob(*this, envKnobs, p.apvts, "attack", "Attack", " s");
        addKnob(*this, envKnobs, p.apvts, "decay", "Decay", " s");
        addKnob(*this, envKnobs, p.apvts, "sustain", "Sustain");
        addKnob(*this, envKnobs, p.apvts, "release", "Release", " s");
        addAndMakeVisible(envView);

        keyboard.setAvailableRange(36, 96);
        keyboard.setColour(MidiKeyboardComponent::whiteNoteColourId, Colours::white);
        keyboard.setColour(MidiKeyboardComponent::blackNoteColourId, col::ink);
        keyboard.setColour(MidiKeyboardComponent::keySeparatorLineColourId, col::line);
        keyboard.setColour(MidiKeyboardComponent::keyDownOverlayColourId, col::accent.withAlpha(0.6f));
        keyboard.setColour(MidiKeyboardComponent::mouseOverKeyOverlayColourId, col::accent.withAlpha(0.25f));
        addAndMakeVisible(keyboard);

#if TUNERR_EFFECT
        note.setText("This is the TUNERR FX build: the synth is silent here. Use the TUNERR instrument build to play it.", dontSendNotification);
        note.setColour(Label::textColourId, col::grey);
        addAndMakeVisible(note);
#endif
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto row1 = r.removeFromTop(230);
        r.removeFromTop(12);
        envArea = r.removeFromTop(150);
        r.removeFromTop(12);
        keyArea = r;

        oscArea = row1.removeFromLeft(300); row1.removeFromLeft(12);
        filtArea = row1.removeFromLeft(220); row1.removeFromLeft(12);
        adsrArea = row1;

        auto o = oscArea.reduced(16); o.removeFromTop(22);
        waveBox.setBounds(o.removeFromTop(28));
        layoutGrid(o, oscKnobs, 2);
        auto f = filtArea.reduced(16); f.removeFromTop(22);
        layoutGrid(f, filtKnobs, 2);
        auto e = adsrArea.reduced(16); e.removeFromTop(22);
        layoutGrid(e, envKnobs, 4);
        envView.setBounds(envArea);
        keyboard.setBounds(keyArea.reduced(8));
#if TUNERR_EFFECT
        note.setBounds(keyArea.reduced(16));
        keyboard.setVisible(false);
#endif
    }

    void paint(Graphics& g) override
    {
        drawPanel(g, oscArea.toFloat().reduced(4.0f), "OSCILLATOR");
        drawPanel(g, filtArea.toFloat().reduced(4.0f), "FILTER (LOW-PASS)");
        drawPanel(g, adsrArea.toFloat().reduced(4.0f), "AMP ENVELOPE");
        drawPanel(g, envArea.toFloat().reduced(4.0f), "ENVELOPE SHAPE");
        drawPanel(g, keyArea.toFloat().reduced(4.0f));
    }

private:
    ComboBox waveBox;
    AudioProcessorValueTreeState::ComboBoxAttachment waveAtt;
    OwnedArray<Knob> oscKnobs, filtKnobs, envKnobs;
    EnvelopeView envView;
    MidiKeyboardComponent keyboard;
    Label note;
    Rectangle<int> oscArea, filtArea, adsrArea, envArea, keyArea;
};

// ------------------------------------------------------------------ page 3
class BeatFxPage : public Component
{
public:
    explicit BeatFxPage(TunerrProcessor& p)
    {
        addKnob(*this, delayKnobs, p.apvts, "delayTime", "Time", " ms");
        addKnob(*this, delayKnobs, p.apvts, "delayFb", "Feedback");
        addKnob(*this, delayKnobs, p.apvts, "delayMix", "Mix");
        addKnob(*this, reverbKnobs, p.apvts, "reverbSize", "Size");
        addKnob(*this, reverbKnobs, p.apvts, "reverbMix", "Mix");
        addKnob(*this, lofiKnobs, p.apvts, "crush", "Bit depth", " bit");
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto row = r.removeFromTop(250);
        delayArea = row.removeFromLeft(380); row.removeFromLeft(12);
        reverbArea = row.removeFromLeft(260); row.removeFromLeft(12);
        lofiArea = row.removeFromLeft(200);
        infoArea = r.withTrimmedTop(12).removeFromTop(90);

        auto d = delayArea.reduced(16); d.removeFromTop(22); layoutGrid(d, delayKnobs, 3);
        auto v = reverbArea.reduced(16); v.removeFromTop(22); layoutGrid(v, reverbKnobs, 2);
        auto l = lofiArea.reduced(16); l.removeFromTop(22); layoutGrid(l, lofiKnobs, 1);
    }

    void paint(Graphics& g) override
    {
        drawPanel(g, delayArea.toFloat().reduced(4.0f), "DELAY");
        drawPanel(g, reverbArea.toFloat().reduced(4.0f), "REVERB");
        drawPanel(g, lofiArea.toFloat().reduced(4.0f), "LO-FI CRUSH");
        drawPanel(g, infoArea.toFloat().reduced(4.0f), "ROADMAP");
        g.setColour(col::grey);
        g.setFont(13.0f);
        g.drawText("Chopper, reverse, stutter, tape stop, glitch and the effect chain editor are not built yet (planned next stage).",
                   infoArea.reduced(24, 0).withTrimmedTop(20), Justification::centredLeft);
    }

private:
    OwnedArray<Knob> delayKnobs, reverbKnobs, lofiKnobs;
    Rectangle<int> delayArea, reverbArea, lofiArea, infoArea;
};

} // namespace tunerr

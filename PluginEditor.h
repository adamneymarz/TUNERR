#pragma once
#include "PluginProcessor.h"
#include "UI.h"

class TunerrEditor : public juce::AudioProcessorEditor
{
public:
    explicit TunerrEditor(TunerrProcessor&);
    ~TunerrEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void showPage(int index, bool animate);

    TunerrProcessor& proc;
    tunerr::WhiteLookAndFeel laf;
    juce::TextButton nav[3];
    tunerr::MixPage mixPage;
    tunerr::SynthPage synthPage;
    tunerr::BeatFxPage beatPage;
    juce::Component* pages[3];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TunerrEditor)
};

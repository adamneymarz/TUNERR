#include "PluginEditor.h"

TunerrEditor::TunerrEditor(TunerrProcessor& p)
    : AudioProcessorEditor(&p), proc(p), mixPage(p), synthPage(p), beatPage(p)
{
    setLookAndFeel(&laf);
    pages[0] = &mixPage;
    pages[1] = &synthPage;
    pages[2] = &beatPage;

    const char* names[3] = { "MIX & MASTER", "SOUND DESIGN", "BEAT EFFECTS" };
    for (int i = 0; i < 3; ++i)
    {
        nav[i].setButtonText(names[i]);
        nav[i].setClickingTogglesState(true);
        nav[i].setRadioGroupId(1);
        nav[i].onClick = [this, i] { showPage(i, true); };
        addAndMakeVisible(nav[i]);
        addChildComponent(pages[i]);
    }

    setSize(1000, 660);
    nav[0].setToggleState(true, juce::dontSendNotification);
    showPage(0, false);
}

TunerrEditor::~TunerrEditor()
{
    juce::Desktop::getInstance().getAnimator().cancelAllAnimations(false);
    setLookAndFeel(nullptr);
}

void TunerrEditor::showPage(int index, bool animate)
{
    for (int i = 0; i < 3; ++i)
    {
        if (i == index)
        {
            pages[i]->setVisible(true);
            if (animate)
            {
                pages[i]->setAlpha(0.0f);
                juce::Desktop::getInstance().getAnimator().animateComponent(
                    pages[i], pages[i]->getBounds(), 1.0f, 220, false, 1.0, 1.0);
            }
            else
                pages[i]->setAlpha(1.0f);
        }
        else
            pages[i]->setVisible(false);
    }
}

void TunerrEditor::paint(juce::Graphics& g)
{
    g.fillAll(tunerr::col::bg);
    g.setColour(tunerr::col::ink);
    g.setFont(juce::Font(juce::FontOptions(26.0f, juce::Font::bold)));
    g.drawText("TUNERR", 28, 14, 200, 36, juce::Justification::centredLeft);
    g.setColour(tunerr::col::accent);
    g.fillEllipse(172.0f, 26.0f, 8.0f, 8.0f);
}

void TunerrEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop(64);
    header.removeFromLeft(240);
    header.removeFromRight(28);
    auto navArea = header.withSizeKeepingCentre(3 * 150 + 16, 34);
    for (int i = 0; i < 3; ++i)
    {
        nav[i].setBounds(navArea.removeFromLeft(150));
        navArea.removeFromLeft(8);
    }

    auto content = r.reduced(16, 0).withTrimmedBottom(16);
    content.removeFromTop(4);
    for (auto* p : pages)
        p->setBounds(content);
}

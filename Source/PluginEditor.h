#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../MNKit/MNKit.h"

// Linha de pitch rolando sobre o grid de notas
class PitchGraph : public juce::Component
{
public:
    explicit PitchGraph (CoachingProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void setKey (int k) { key = k; }

private:
    CoachingProcessor& proc;
    float centre = 60.0f;
    int key = -1;
};

class CoachingEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit CoachingEditor (CoachingProcessor&);
    ~CoachingEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setTab (int t);
    void setTipsPage (int p);
    void paintLive (juce::Graphics&);
    void paintReport (juce::Graphics&);
    void card (juce::Graphics&, juce::Rectangle<int> r, const juce::String& caption);

    CoachingProcessor& proc;
    mn::LookAndFeel lnf;

    juce::TextButton tabLive { "AO VIVO" }, tabReport, tabTips { "DICAS" };
    int tab = 0;

    // ao vivo
    PitchGraph graph { proc };
    juce::ComboBox keyBox;
    juce::Slider tolerance;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tolAtt;
    juce::Rectangle<int> notePanel, graphPanel, keyCap, tolCap, statusArea;
    float shownMidi = -1.0f;
    int activeKey = -1, detectedKey = -2;

    // relatorio
    juce::TextButton resetButton { "NOVO TAKE" }, copyButton;
    vocal::Stats stats;
    juce::Rectangle<int> reportArea;
    juce::String toast;
    juce::uint32 toastTime = 0;

    // dicas
    juce::TextButton tipWarm { "AQUECIMENTO" }, tipGeneral { "DICAS GERAIS" }, tipStudio;
    juce::TextEditor tipsText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CoachingEditor)
};

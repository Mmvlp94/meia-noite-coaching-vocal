#pragma once
#include <JuceHeader.h>
#include "PitchTracker.h"
#include "VocalStats.h"

class CoachingProcessor : public juce::AudioProcessor
{
public:
    CoachingProcessor();
    ~CoachingProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState params;

    // ---- para a interface ----
    static constexpr int historySize = 1024;               // ~11 s de pitch
    std::array<std::atomic<float>, historySize> history;   // MIDI fracionado, ou -1 sem voz
    std::atomic<int> historyPos { 0 };
    std::atomic<float> currentMidi { -1.0f };              // suavizado; -1 sem voz
    std::atomic<float> inputLevel { 0.0f };
    std::atomic<bool> recording { false };                 // contando no relatorio?

    vocal::Stats copyStats() const;
    void resetStats();
    int getActiveKey() const;          // tom manual ou detectado (-1 se ainda nao detectado)
    int getDetectedKey() const;
    float getTolerance() const { return params.getRawParameterValue ("tolerance")->load(); }
    double getHopSeconds() const { return tracker.getHopSeconds(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void onFrame (const PitchTracker::Result& r);

    PitchTracker tracker;
    float recent[3] { -1, -1, -1 };     // mediana de 3
    float smoothBuf[8] {};               // media movel para estatisticas
    int smoothCount = 0, smoothIdx = 0;
    int unvoicedRun = 0;
    double blockTime = 0.0, samplesIntoBlock = 0.0, sr = 48000.0;
    bool playing = false, hasPlayhead = false;

    mutable juce::SpinLock statsLock;
    vocal::Stats stats;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CoachingProcessor)
};

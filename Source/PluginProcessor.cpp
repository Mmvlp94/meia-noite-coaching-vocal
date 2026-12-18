#include "PluginProcessor.h"
#include "PluginEditor.h"

CoachingProcessor::CoachingProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "PARAMS", createLayout())
{
    for (auto& h : history) h.store (-1.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout CoachingProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    StringArray keys { "Auto" };
    for (int k = 0; k < 24; ++k) keys.add (vocal::keyName ((k % 2 == 0 ? 0 : 12) + k / 2)); // Do maior, Do menor, Do# maior...
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Tom", keys, 0));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "tolerance", 1 }, String (CharPointer_UTF8 ("Toler\xc3\xa2ncia")),
        NormalisableRange<float> (5.0f, 50.0f, 1.0f), 20.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (CharPointer_UTF8 ("\xc2\xb1")) + String (roundToInt (v)) + " ct"; })));

    return { p.begin(), p.end() };
}

void CoachingProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    tracker.prepare (sampleRate);
    recent[0] = recent[1] = recent[2] = -1.0f;
    smoothCount = smoothIdx = unvoicedRun = 0;
}

bool CoachingProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void CoachingProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // O audio passa intacto. So analisamos.
    playing = false;
    hasPlayhead = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying();
            if (auto t = pos->getTimeInSeconds()) { blockTime = *t; hasPlayhead = true; }
        }
    recording.store (playing || ! hasPlayhead);

    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, buffer.getNumChannels());
    if (nch == 0) return;
    const float* l = buffer.getReadPointer (0);
    const float* r = buffer.getReadPointer (nch - 1);

    float peak = 0.0f;
    PitchTracker::Result res;
    for (int i = 0; i < n; ++i)
    {
        const float x = 0.5f * (l[i] + r[i]);
        peak = juce::jmax (peak, std::abs (x));
        if (tracker.push (x, res))
        {
            samplesIntoBlock = i;
            onFrame (res);
        }
    }
    inputLevel.store (juce::jmax (peak, inputLevel.load() * 0.85f));
}

void CoachingProcessor::onFrame (const PitchTracker::Result& r)
{
    const double dt = tracker.getHopSeconds();
    // desconta a latencia fixa da analise (meia janela + suavizacao ~ 37 ms)
    const double analysisLatency = (PitchTracker::window * 0.5 + PitchTracker::hop * 1.5) / tracker.getAnalysisRate();
    const double songTime = hasPlayhead ? juce::jmax (0.0, blockTime + samplesIntoBlock / sr - analysisLatency) : -1.0;
    const bool rec = playing || ! hasPlayhead;
    const float tol = getTolerance();

    float midi = -1.0f;
    if (r.voiced)
        midi = 69.0f + 12.0f * std::log2 (r.freq / 440.0f);

    // mediana de 3 (remove erros isolados de oitava)
    recent[0] = recent[1]; recent[1] = recent[2]; recent[2] = midi;
    float med = -1.0f;
    if (recent[0] >= 0 && recent[1] >= 0 && recent[2] >= 0)
        med = std::max (std::min (recent[0], recent[1]), std::min (std::max (recent[0], recent[1]), recent[2]));
    else if (midi >= 0 && recent[1] >= 0 && std::abs (midi - recent[1]) < 1.0f)
        med = midi;

    if (med >= 0)
    {
        unvoicedRun = 0;
        // media movel (~85 ms) para julgar afinacao sem punir vibrato natural
        if (smoothCount > 0 && std::abs (med - smoothBuf[(smoothIdx + 7) % 8]) > 1.5f)
            smoothCount = 0; // salto de nota: recomeca a media
        smoothBuf[smoothIdx] = med;
        smoothIdx = (smoothIdx + 1) % 8;
        smoothCount = juce::jmin (8, smoothCount + 1);
        float avg = 0.0f;
        for (int i = 0; i < smoothCount; ++i) avg += smoothBuf[(smoothIdx + 7 - i) % 8];
        avg /= (float) smoothCount;

        currentMidi.store (avg);
        if (rec)
        {
            const juce::SpinLock::ScopedTryLockType tl (statsLock);
            if (tl.isLocked() && smoothCount >= 3)
                stats.addVoiced (avg, dt, songTime, tol);
        }
    }
    else
    {
        smoothCount = 0;
        if (++unvoicedRun > 25) currentMidi.store (-1.0f); // segura a nota ~0,3 s na tela
        if (rec)
        {
            const juce::SpinLock::ScopedTryLockType tl (statsLock);
            if (tl.isLocked()) stats.addSilence (dt);
        }
    }

    const int pos = historyPos.load();
    history[(size_t) pos].store (med);
    historyPos.store ((pos + 1) % historySize);
}

vocal::Stats CoachingProcessor::copyStats() const
{
    const juce::SpinLock::ScopedLockType sl (statsLock);
    return stats;
}

void CoachingProcessor::resetStats()
{
    const juce::SpinLock::ScopedLockType sl (statsLock);
    stats.reset();
}

int CoachingProcessor::getDetectedKey() const
{
    return copyStats().detectKey();
}

int CoachingProcessor::getActiveKey() const
{
    const int k = (int) params.getRawParameterValue ("key")->load();
    if (k > 0)
    {
        const int idx = k - 1; // Do maior, Do menor, Do# maior, ...
        return (idx % 2 == 0 ? 0 : 12) + idx / 2;
    }
    return getDetectedKey();
}

void CoachingProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = params.copyState();
    state.removeChild (state.getChildWithName ("STATS"), nullptr);
    state.appendChild (copyStats().toTree(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CoachingProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (params.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            auto st = tree.getChildWithName ("STATS");
            {
                const juce::SpinLock::ScopedLockType sl (statsLock);
                stats.fromTree (st);
            }
            tree.removeChild (st, nullptr);
            params.replaceState (tree);
        }
}

juce::AudioProcessorEditor* CoachingProcessor::createEditor()
{
    return new CoachingEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CoachingProcessor();
}

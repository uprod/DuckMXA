#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace duckmxa
{

namespace IDs
{
    constexpr auto rate   = "rate";
    constexpr auto depth  = "depth";
    constexpr auto length = "length";
    constexpr auto mix    = "mix";
}

// Duree d'un temps en noires pour chaque cran du commutateur RATE.
static float quartersForRate (int index)
{
    switch (index)
    {
        case 0: return 2.0f;      // 1/2
        case 2: return 0.5f;      // 1/8
        default: return 1.0f;     // 1/4
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout DuckProcessor::createLayout()
{
    using P = juce::AudioParameterFloat;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    const auto pctAttr = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue() / 100.0f; });

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { IDs::rate, 1 }, "Rate",
        juce::StringArray { "1/2", "1/4", "1/8" }, 1));   // defaut = 1/4 (le temps)

    params.push_back (std::make_unique<P> (juce::ParameterID { IDs::depth, 1 },
        "Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.8f, pctAttr));

    params.push_back (std::make_unique<P> (juce::ParameterID { IDs::length, 1 },
        "Length", juce::NormalisableRange<float> (0.1f, 1.0f, 0.001f), 0.6f, pctAttr));

    params.push_back (std::make_unique<P> (juce::ParameterID { IDs::mix, 1 },
        "Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttr));

    return { params.begin(), params.end() };
}

DuckProcessor::DuckProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

DuckProcessor::~DuckProcessor() = default;

void DuckProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);
    dryBuffer.setSize (getTotalNumOutputChannels(), samplesPerBlock);
}

void DuckProcessor::releaseResources()
{
    engine.reset();
}

bool DuckProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& main = layouts.getMainOutputChannelSet();
    if (main != juce::AudioChannelSet::mono() && main != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == main;
}

void DuckProcessor::pushParameterUpdatesToEngine()
{
    engine.setStepQuarters (quartersForRate ((int) apvts.getRawParameterValue (IDs::rate)->load()));
    engine.setDepth  (apvts.getRawParameterValue (IDs::depth)->load());
    engine.setLength (apvts.getRawParameterValue (IDs::length)->load());

    // Horloge de l'hote : tempo et position musicale exacte du debut de bloc.
    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto* head = getPlayHead())
        if (auto position = head->getPosition())
        {
            if (auto b = position->getBpm())         bpm = *b;
            if (auto p = position->getPpqPosition()) ppq = *p;
            playing = position->getIsPlaying();
        }
    engine.setTransport (bpm, ppq, playing);
}

void DuckProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    pushParameterUpdatesToEngine();

    // Copie du son sec : le mix resomme direct + pompe a la sortie.
    dryBuffer.makeCopyOf (buffer, true);

    engine.process (buffer);   // 'buffer' = signal pompe (wet)

    const float wetAmt = apvts.getRawParameterValue (IDs::mix)->load();
    const float dryAmt = 1.0f - wetAmt;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* wet = buffer.getWritePointer (ch);
        const auto* dryIn = dryBuffer.getReadPointer (juce::jmin (ch, dryBuffer.getNumChannels() - 1));

        for (int n = 0; n < buffer.getNumSamples(); ++n)
            wet[n] = dryAmt * dryIn[n] + wetAmt * wet[n];
    }
}

juce::AudioProcessorEditor* DuckProcessor::createEditor()
{
    return new DuckEditor (*this);
}

void DuckProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DuckProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

}

// Point d'entree du plugin JUCE — doit etre au niveau global.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new duckmxa::DuckProcessor();
}

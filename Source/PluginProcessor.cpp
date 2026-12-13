#include "PluginProcessor.h"

TonnetzProcessor::TonnetzProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool TonnetzProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void TonnetzProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    audio.clear();   // stilles Audio: Ableton verlangt einen Audioausgang, wir erzeugen nur MIDI
}

juce::AudioProcessorEditor* TonnetzProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonnetzProcessor();
}

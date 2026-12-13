#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    using theory::utf8;

    StringArray scaleNames;
    for (const auto& s : theory::factoryScales())
        scaleNames.add (s.name);
    scaleNames.add ("Eigene Skala");

    const StringArray roots { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
    const auto notAutomatable = AudioParameterChoiceAttributes().withAutomatable (false);

    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "root", 1 }, "Grundton", roots, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Skala", scaleNames, 0));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "velocity", 1 }, "Velocity", 1, 127, 100));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Tonnetz-Oktave", -1, 7, 3));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "octaveMode", 1 }, "Oktavmodus",
                                                        StringArray { "Ab Grundton", utf8 ("Echte Tonhöhen") }, 0, notAutomatable));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "noteNames", 1 }, "Notennamen",
                                                        StringArray { "Deutsch", "Englisch" }, 0, notAutomatable));
    return layout;
}
} // namespace

TonnetzProcessor::TonnetzProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Tonnetz", createLayout())
{
}

bool TonnetzProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void TonnetzProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    audio.clear();   // stilles Audio: Ableton verlangt einen Audioausgang, wir erzeugen nur MIDI

    for (const auto event : midi)   // eingehendes MIDI anzeigen; es bleibt unverändert im Puffer
        inputState.processNextMidiEvent (event.getMessage());

    juce::MidiBuffer clicks;        // Note-On/-Off der Mausklicks, die seit dem letzten Block anstehen
    clickState.processNextMidiBuffer (clicks, 0, audio.getNumSamples(), true);
    midi.addEvents (clicks, 0, audio.getNumSamples(), 0);

    for (const auto event : midi)
        if (event.getMessage().isNoteOn())
            recentNotes[recentCount.fetch_add (1) % recentNotes.size()].store (theory::pc (event.getMessage().getNoteNumber()));
}

std::array<float, 12> TonnetzProcessor::recentHistogram() const
{
    std::array<float, 12> histogram {};
    const auto count = juce::jmin ((size_t) recentCount.load(), recentNotes.size());
    for (size_t i = 0; i < count; ++i)
        histogram[(size_t) recentNotes[i].load()] += 1.0f;
    return histogram;
}

int TonnetzProcessor::root() const
{
    return intParam ("root");
}

void TonnetzProcessor::setRoot (int pitchClass)
{
    setParam ("root", theory::pc (pitchClass));
}

theory::Scale TonnetzProcessor::currentScale() const
{
    const int index = intParam ("scale");
    if (index < customScaleIndex)
        return theory::factoryScales()[(size_t) index];

    const juce::ScopedLock lock (scaleLock);
    return customScale;
}

void TonnetzProcessor::setScale (const theory::Scale& s)
{
    if (! s.isFactory())
    {
        {
            const juce::ScopedLock lock (scaleLock);
            customScale = s;
            customScale.mask |= 1;
        }
        // Die DAW soll wissen, dass sich der Projektzustand geändert hat, obwohl kein Parameter wechselte.
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }
    setParam ("scale", s.isFactory() ? s.factoryIndex : customScaleIndex);
}

void TonnetzProcessor::setParam (const char* id, int value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
        p->endChangeGesture();
    }
}

void TonnetzProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto state = apvts.copyState();

    juce::ValueTree custom ("CustomScale");
    {
        const juce::ScopedLock lock (scaleLock);
        custom.setProperty ("name", customScale.name, nullptr);
        custom.setProperty ("category", customScale.category, nullptr);
        custom.setProperty ("notes", theory::formatDegrees (customScale.mask), nullptr);
    }
    state.appendChild (custom, nullptr);

    if (const auto xml = state.createXml())
        copyXmlToBinary (*xml, destination);
}

void TonnetzProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType (apvts.state.getType()))
        return;

    // Die eigene Skala reist im Projekt mit, damit es auch auf einem anderen Rechner richtig öffnet.
    if (const auto custom = state.getChildWithName ("CustomScale"); custom.isValid())
    {
        if (const auto mask = theory::parseFormula (custom["notes"].toString()))
        {
            const juce::ScopedLock lock (scaleLock);
            customScale = { custom["name"].toString(), custom["category"].toString(), *mask };
        }
        state.removeChild (custom, nullptr);
    }
    apvts.replaceState (state);
}

juce::AudioProcessorEditor* TonnetzProcessor::createEditor()
{
    return new TonnetzEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonnetzProcessor();
}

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
    : AudioProcessor (TONNETZ_MIDI_FX ? BusesProperties()   // MIDI-Effekt: gar keine Audio-Kanäle
                                      : BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Tonnetz", createLayout())
{
}

bool TonnetzProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if constexpr (TONNETZ_MIDI_FX != 0)
        return out.isDisabled();
    else
        return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void TonnetzProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    audio.clear();   // stilles Audio: Ableton verlangt einen Audioausgang, wir erzeugen nur MIDI.
                     // Im MIDI-Effekt hat der Puffer keine Kanäle, aber trotzdem die Blocklänge.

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

    const juce::ScopedLock lock (stateLock);
    return customScale;
}

void TonnetzProcessor::setScale (const theory::Scale& s)
{
    if (! s.isFactory())
    {
        {
            const juce::ScopedLock lock (stateLock);
            customScale = s;
            customScale.mask |= 1;
        }
        // Die DAW soll wissen, dass sich der Projektzustand geändert hat, obwohl kein Parameter wechselte.
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    }
    setParam ("scale", s.isFactory() ? s.factoryIndex : customScaleIndex);
}

std::vector<int> TonnetzProcessor::guitarTuning() const
{
    const juce::ScopedLock lock (stateLock);
    return tuning;
}

void TonnetzProcessor::setGuitarTuning (const std::vector<int>& notes)
{
    {
        const juce::ScopedLock lock (stateLock);
        if (notes == tuning)
            return;
        tuning = notes;
    }
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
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

    juce::ValueTree custom ("CustomScale"), guitar ("Guitar");
    {
        const juce::ScopedLock lock (stateLock);
        custom.setProperty ("name", customScale.name, nullptr);
        custom.setProperty ("category", customScale.category, nullptr);
        custom.setProperty ("notes", theory::formatDegrees (customScale.mask), nullptr);

        juce::StringArray notes;
        for (const int n : tuning)
            notes.add (juce::String (n));
        guitar.setProperty ("tuning", notes.joinIntoString (" "), nullptr);   // MIDI-Nummern, sprachneutral
    }
    state.appendChild (custom, nullptr);
    state.appendChild (guitar, nullptr);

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
            const juce::ScopedLock lock (stateLock);
            customScale = { custom["name"].toString(), custom["category"].toString(), *mask };
        }
        state.removeChild (custom, nullptr);
    }

    if (const auto guitar = state.getChildWithName ("Guitar"); guitar.isValid())
    {
        juce::StringArray tokens;
        tokens.addTokens (guitar["tuning"].toString(), " ", "");
        tokens.removeEmptyStrings();

        std::vector<int> notes;
        for (const auto& t : tokens)
            if (t.containsOnly ("0123456789") && t.getIntValue() <= 127)
                notes.push_back (t.getIntValue());

        if (! notes.empty() && notes.size() <= 10 && notes.size() == (size_t) tokens.size())   // sonst Standard behalten
        {
            const juce::ScopedLock lock (stateLock);
            tuning = notes;
        }
        state.removeChild (guitar, nullptr);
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

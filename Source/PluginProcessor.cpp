#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
using i18n::tr;

// Parameternamen in der Sprache beim Laden des Plugins; die DAW zeigt sie ab dem nächsten Laden in einer neuen Sprache.
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;

    StringArray scaleNames;
    for (const auto& s : theory::factoryScales())
        scaleNames.add (s.name);
    scaleNames.add (tr ("param.customScale"));

    const StringArray roots { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
    const auto notAutomatable = AudioParameterChoiceAttributes().withAutomatable (false);
    const int namesDefault = i18n::current() == "de" ? 0 : 1;   // deutsche Notennamen nur in der deutschen Oberfläche

    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "root", 1 }, tr ("param.root"), roots, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, tr ("param.scale"), scaleNames, 0));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "velocity", 1 }, tr ("param.velocity"), 1, 127, 100));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, tr ("param.octave"), -1, 7, 3));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "octaveMode", 1 }, tr ("param.octaveMode"),
                                                        StringArray { tr ("mode.fromRoot"), tr ("mode.truePitch") }, 0, notAutomatable));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "noteNames", 1 }, tr ("param.noteNames"),
                                                        StringArray { tr ("names.german"), tr ("names.english") }, namesDefault,
                                                        notAutomatable));
    return layout;
}

std::vector<int> parseNotes (const juce::String& text)   // "60 64 67" -> Noten; Unbrauchbares wird übersprungen
{
    juce::StringArray tokens;
    tokens.addTokens (text, " ", "");
    std::vector<int> notes;
    for (const auto& t : tokens)
        if (t.isNotEmpty() && t.containsOnly ("0123456789") && t.getIntValue() <= 127)
            notes.push_back (t.getIntValue());
    return notes;
}

juce::String formatNotes (const std::vector<int>& notes)
{
    juce::StringArray tokens;
    for (const int n : notes)
        tokens.add (juce::String (n));
    return tokens.joinIntoString (" ");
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

    // Note-On/-Off der Mausklicks und der fixierten Töne, die seit dem letzten Block anstehen. Beide Quellen
    // können dieselbe Note halten: Sie geht nur einmal an und erst aus, wenn keine Quelle sie mehr hält.
    // So beendet ein Klick auf einen fixierten Ton diesen nicht.
    juce::MidiBuffer clicks, pinned;
    clickState.processNextMidiBuffer (clicks, 0, audio.getNumSamples(), true);
    pinState.processNextMidiBuffer (pinned, 0, audio.getNumSamples(), true);
    for (const auto* source : { &clicks, &pinned })
        for (const auto event : *source)
        {
            const auto m = event.getMessage();
            const int note = m.getNoteNumber();
            if (m.isNoteOn())
            {
                if (std::exchange (emitted[(size_t) note], true))
                    continue;
            }
            else if (m.isNoteOff())
            {
                if (! emitted[(size_t) note] || clickState.isNoteOnForChannels (0xffff, note) || pinState.isNoteOnForChannels (0xffff, note))
                    continue;
                emitted[(size_t) note] = false;
            }
            midi.addEvent (m, event.samplePosition);
        }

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

std::vector<theory::PathChord> TonnetzProcessor::chordPath() const
{
    const juce::ScopedLock lock (stateLock);
    return path.chords;
}

bool TonnetzProcessor::updateChordPath (const std::vector<theory::Triad>& sounding, const std::vector<theory::PathChord>& pressed)
{
    const int keyRoot = root();
    bool changed = false;
    {
        const juce::ScopedLock lock (stateLock);
        const auto before = path.chords;
        path.update (sounding, pressed, keyRoot);
        changed = path.chords != before;
    }
    if (changed)
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
    return changed;
}

void TonnetzProcessor::clearChordPath()
{
    {
        const juce::ScopedLock lock (stateLock);
        path.clear();
    }
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

std::vector<std::vector<int>> TonnetzProcessor::pins() const
{
    const juce::ScopedLock lock (stateLock);
    return pinList;
}

bool TonnetzProcessor::pinsSendMidi() const
{
    const juce::ScopedLock lock (stateLock);
    return pinsSend;
}

int TonnetzProcessor::pinStep() const
{
    const juce::ScopedLock lock (stateLock);
    return step;
}

void TonnetzProcessor::togglePin (std::vector<int> notes)
{
    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
    notes.erase (std::remove_if (notes.begin(), notes.end(), [] (int n) { return n < 0 || n > 127; }), notes.end());
    if (notes.empty())
        return;
    {
        const juce::ScopedLock lock (stateLock);
        if (const auto it = std::find (pinList.begin(), pinList.end(), notes); it != pinList.end())
        {
            const int index = (int) (it - pinList.begin());
            pinList.erase (it);
            if (step == index)
                step = -1;
            else if (step > index)
                --step;
        }
        else if (pinList.size() < maxPins)
        {
            pinList.push_back (notes);
        }
    }
    syncPinSound();
}

void TonnetzProcessor::removePin (int index)
{
    {
        const juce::ScopedLock lock (stateLock);
        if (index < 0 || index >= (int) pinList.size())
            return;
        pinList.erase (pinList.begin() + index);
        if (step == index)
            step = -1;
        else if (step > index)
            --step;
    }
    syncPinSound();
}

void TonnetzProcessor::clearPins()
{
    {
        const juce::ScopedLock lock (stateLock);
        pinList.clear();
        step = -1;
    }
    syncPinSound();
}

void TonnetzProcessor::setPinsSendMidi (bool send)
{
    {
        const juce::ScopedLock lock (stateLock);
        pinsSend = send;
        step = -1;   // Senden: alles klingt. Einprogrammieren: still, bis ◀ ▶ einen Eintrag spielen.
    }
    syncPinSound();
}

void TonnetzProcessor::stepPins (int delta)
{
    {
        const juce::ScopedLock lock (stateLock);
        const int count = (int) pinList.size();
        if (count == 0 || pinsSend)
            return;
        step = step < 0 ? (delta > 0 ? 0 : count - 1) : ((step + delta) % count + count) % count;
    }
    syncPinSound (false);   // der Schritt gehört nicht zum Projekt
}

void TonnetzProcessor::playPinStep (int index)
{
    {
        const juce::ScopedLock lock (stateLock);
        if (pinsSend || index < 0 || index >= (int) pinList.size())
            return;
        step = index;
    }
    syncPinSound (false);   // der Schritt gehört nicht zum Projekt
}

void TonnetzProcessor::stopPins()
{
    {
        const juce::ScopedLock lock (stateLock);
        step = -1;
    }
    syncPinSound (false);   // der Schritt gehört nicht zum Projekt
}

void TonnetzProcessor::syncPinSound (bool notifyHost)
{
    std::array<bool, 128> wanted {};
    {
        const juce::ScopedLock lock (stateLock);
        if (pinsSend)
        {
            for (const auto& entry : pinList)
                for (const int n : entry)
                    wanted[(size_t) n] = true;
        }
        else if (step >= 0 && step < (int) pinList.size())
        {
            for (const int n : pinList[(size_t) step])
                wanted[(size_t) n] = true;
        }
    }

    const float velocity = (float) intParam ("velocity") / 127.0f;
    for (int n = 0; n < 128; ++n)
    {
        const bool on = pinState.isNoteOn (1, n);
        if (wanted[(size_t) n] && ! on)
            pinState.noteOn (1, n, velocity);
        else if (! wanted[(size_t) n] && on)
            pinState.noteOff (1, n, 0.0f);
    }
    if (notifyHost)   // Fixierungen gehören zum Projekt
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

    juce::ValueTree custom ("CustomScale"), guitar ("Guitar"), chords ("ChordPath"), pinned ("Pins");
    {
        const juce::ScopedLock lock (stateLock);
        custom.setProperty ("name", customScale.name, nullptr);
        custom.setProperty ("category", customScale.category, nullptr);
        custom.setProperty ("notes", theory::formatDegrees (customScale.mask), nullptr);

        juce::StringArray notes;
        for (const int n : tuning)
            notes.add (juce::String (n));
        guitar.setProperty ("tuning", notes.joinIntoString (" "), nullptr);   // MIDI-Nummern, sprachneutral

        for (const auto& c : path.chords)   // Stelle im Tonnetz absolut: C = (0, 0)
        {
            juce::ValueTree chord ("Chord");
            chord.setProperty ("root", c.triad.root, nullptr);
            chord.setProperty ("minor", c.triad.minor, nullptr);
            chord.setProperty ("a", c.a, nullptr);
            chord.setProperty ("b", c.b, nullptr);
            chords.appendChild (chord, nullptr);
        }

        pinned.setProperty ("mode", pinsSend ? "send" : "program", nullptr);
        for (const auto& entry : pinList)
        {
            juce::ValueTree pin ("Pin");
            pin.setProperty ("notes", formatNotes (entry), nullptr);
            pinned.appendChild (pin, nullptr);
        }
    }
    state.appendChild (custom, nullptr);
    state.appendChild (guitar, nullptr);
    state.appendChild (chords, nullptr);
    state.appendChild (pinned, nullptr);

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

        const auto notes = parseNotes (guitar["tuning"].toString());
        if (! notes.empty() && notes.size() <= 10 && notes.size() == (size_t) tokens.size())   // sonst Standard behalten
        {
            const juce::ScopedLock lock (stateLock);
            tuning = notes;
        }
        state.removeChild (guitar, nullptr);
    }

    // Projekte aus älteren Versionen haben weder Pfad noch Fixierungen: dann beides leer.
    std::vector<theory::PathChord> chords;
    if (const auto saved = state.getChildWithName ("ChordPath"); saved.isValid())
    {
        for (const auto& chord : saved)
        {
            const theory::PathChord c { { theory::pc (chord["root"]), (bool) chord["minor"] }, (int) chord["a"], (int) chord["b"] };
            if (theory::pc (7 * c.a + 4 * c.b) == c.triad.root && chords.size() < theory::ChordPath::maxLength)   // passt Stelle zu Akkord?
                chords.push_back (c);
        }
        state.removeChild (saved, nullptr);
    }

    std::vector<std::vector<int>> entries;
    bool send = true;
    if (const auto saved = state.getChildWithName ("Pins"); saved.isValid())
    {
        send = saved["mode"].toString() != "program";
        for (const auto& pin : saved)
        {
            auto notes = parseNotes (pin["notes"].toString());
            std::sort (notes.begin(), notes.end());
            notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
            if (! notes.empty() && notes.size() <= 3 && entries.size() < maxPins)
                entries.push_back (notes);
        }
        state.removeChild (saved, nullptr);
    }

    {
        const juce::ScopedLock lock (stateLock);
        path = {};
        path.chords = chords;
        pinList = entries;
        pinsSend = send;
        step = -1;
    }
    apvts.replaceState (state);
    {
        const juce::ScopedLock lock (stateLock);
        path.root = root();   // der gespeicherte Pfad liegt schon um diesen Grundton: nicht neu zentrieren
    }
    syncPinSound (false);   // im Modus "MIDI senden" klingen die fixierten Töne nach dem Öffnen des Projekts wieder
}

juce::AudioProcessorEditor* TonnetzProcessor::createEditor()
{
    return new TonnetzEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonnetzProcessor();
}

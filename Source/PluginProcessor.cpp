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
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "sequencerSync", 2 }, tr ("param.sequencerSync"), true));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { "tempo", 2 }, tr ("param.tempo"), 30, 300, 120,
                                                     AudioParameterIntAttributes().withAutomatable (false)));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "sequencerClicks", 2 }, tr ("param.sequencerClicks"), true,
                                                      AudioParameterBoolAttributes().withAutomatable (false)));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "sequencerTimed", 3 }, tr ("param.sequencerTimed"), true,
                                                      AudioParameterBoolAttributes().withAutomatable (false)));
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

    // Note-On/-Off der Mausklicks und der fixierten Töne, die seit dem letzten Block anstehen, dazu der Sequencer.
    juce::MidiBuffer clicks, pinned, sequenced;
    clickState.processNextMidiBuffer (clicks, 0, audio.getNumSamples(), true);
    pinState.processNextMidiBuffer (pinned, 0, audio.getNumSamples(), true);

    auto played = midi;                 // aufnehmen lassen sich Klicks und eingehendes MIDI
    played.addEvents (clicks, 0, -1, 0);
    for (const auto event : played)
        if (event.getMessage().isNoteOn())
            ++playedCount;
    sequencer.timed = intParam ("sequencerTimed") != 0;
    sequencer.process (played, sequenced, audio.getNumSamples(), clock(), (float) intParam ("velocity") / 127.0f, ! pinsSend);

    // Mehrere Quellen können dieselbe Note halten: Sie geht nur einmal an und erst aus, wenn keine Quelle sie
    // mehr hält. So beendet ein Klick auf einen fixierten Ton diesen nicht.
    const std::array<const juce::MidiBuffer*, 3> sources { &clicks, &pinned, &sequenced };
    for (size_t i = 0; i < sources.size(); ++i)
        for (const auto event : *sources[i])
        {
            const auto m = event.getMessage();
            const auto note = (size_t) m.getNoteNumber();
            const auto isHeld = [&] { return holding[0].test (note) || holding[1].test (note) || holding[2].test (note); };
            if (m.isNoteOn())
            {
                const bool alreadyOn = isHeld();
                holding[i].set (note);
                if (alreadyOn)
                    continue;
            }
            else if (m.isNoteOff())
            {
                if (! holding[i].test (note))
                    continue;
                holding[i].reset (note);
                if (isHeld())
                    continue;
            }
            midi.addEvent (m, event.samplePosition);
        }

    for (const auto event : midi)
        if (event.getMessage().isNoteOn())
            recentNotes[recentCount.fetch_add (1) % recentNotes.size()].store (theory::pc (event.getMessage().getNoteNumber()));
}

Sequencer::Clock TonnetzProcessor::clock()
{
    Sequencer::Clock result;
    double bpm = intParam ("tempo");   // gilt, solange die DAW kein Tempo nennt, also in der Standalone-App
    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
        {
            bpm = position->getBpm().orFallback (bpm);
            if (const auto quarters = position->getPpqPosition(); quarters && position->getIsPlaying() && intParam ("sequencerSync") != 0)
                result.host = *quarters * 4.0;
        }
    const double rate = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;
    result.perSample = juce::jmax (1.0, bpm) / 60.0 * 4.0 / rate;
    return result;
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

bool TonnetzProcessor::trackChordPath (theory::PcMask active, const std::vector<theory::PathChord>& pressed)
{
    std::vector<theory::Triad> sounding;
    {
        const juce::ScopedLock lock (stateLock);
        sounding = pathInput.update (active, playedCount.load(), ! pressed.empty());
    }
    return updateChordPath (sounding, pressed);
}

void TonnetzProcessor::addToChordPath (const std::vector<int>& notes, const std::vector<theory::PathChord>& pressed)
{
    theory::PcMask mask = 0;
    for (const int n : notes)
        mask |= 1 << theory::pc (n);
    std::vector<theory::Triad> sounding;
    {
        const juce::ScopedLock lock (stateLock);
        sounding = path.lastSounding;   // was gerade klingt, ist schon eingetragen
    }
    for (const auto& shape : theory::findShapes (mask))
        sounding.push_back (shape);
    updateChordPath (sounding, pressed);
}

void TonnetzProcessor::keepPinsOutOfPath()
{
    theory::PcMask mask = 0;
    for (int n = 0; n < 128; ++n)
        if (pinState.isNoteOn (1, n))
            mask |= 1 << theory::pc (n);
    const juce::ScopedLock lock (stateLock);
    pathInput.observed = pathInput.settled = mask;
    pathInput.shapes = path.lastSounding = theory::findShapes (mask);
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
    const auto s = sequencer.state();
    std::vector<std::vector<int>> entries;
    for (int i = 0; i < s.count; ++i)
        entries.push_back (toNotes (s.steps[(size_t) i].notes));
    return entries;
}

int TonnetzProcessor::pinStep() const
{
    const juce::ScopedLock lock (stateLock);
    return step;
}

void TonnetzProcessor::pin (const std::vector<int>& notes, bool addToLast)
{
    const auto set = toNoteSet (notes);
    if (set.none())
        return;

    if (! pinsSend)
    {
        if (addToLast)
            sequencer.addToLast (set);
        else
            sequencer.enter (set);
    }
    else
    {
        const auto s = sequencer.state();
        const auto end = s.steps.begin() + s.count;
        if (const auto it = std::find_if (s.steps.begin(), end, [&set] (const auto& entry) { return entry.notes == set; }); it != end)
        {
            removePin ((int) (it - s.steps.begin()));
            return;
        }
        sequencer.select (s.count);   // immer hinten anhängen
        sequencer.enter (set);
    }
    syncPinSound();
}

void TonnetzProcessor::enterRest()
{
    sequencer.enter ({});
    syncPinSound();
}

void TonnetzProcessor::insertRest (int sixteenths)
{
    const int at = sequencer.insertRest (sixteenths);
    if (at < 0)
        return;
    {
        const juce::ScopedLock lock (stateLock);
        if (step >= at)
            ++step;
    }
    syncPinSound();
}

void TonnetzProcessor::removePin (int index)
{
    sequencer.remove (index);
    {
        const juce::ScopedLock lock (stateLock);
        if (step == index)
            step = -1;
        else if (step > index)
            --step;
    }
    syncPinSound();
}

void TonnetzProcessor::clearPins()
{
    sequencer.clear();
    stopPins();
    syncPinSound();
}

void TonnetzProcessor::undoStep()
{
    sequencer.undo();
    {
        const juce::ScopedLock lock (stateLock);
        step = -1;   // der Schritt von Hand hätte sonst plötzlich andere Töne; der Sequencer läuft weiter
    }
    syncPinSound();
}

void TonnetzProcessor::click (const std::vector<int>& notes, bool addToLast)
{
    if (addToLast || intParam ("sequencerTimed") == 0)
        pin (notes, addToLast);
    else if (const auto set = toNoteSet (notes); set.any())
        sequencer.press (set);
}

void TonnetzProcessor::usePlayedLengths()
{
    setParam ("sequencerTimed", 1);
}

void TonnetzProcessor::setStepLength (int sixteenths)
{
    if (const auto s = sequencer.state(); s.cursor == s.count)   // gilt den nächsten Schritten, nicht einem vorhandenen
        setParam ("sequencerTimed", 0);
    sequencer.setLength (sixteenths);
    syncPinSound();
}

void TonnetzProcessor::setPinsSendMidi (bool send)
{
    pinsSend = send;
    sequencer.recording = false;
    stopPins();   // Senden: alles klingt. Einprogrammieren: still, bis der Sequencer oder ein Schritt von Hand spielt.
    syncPinSound();
    keepPinsOutOfPath();
}

void TonnetzProcessor::stepPins (int delta)
{
    const int count = sequencer.state().count;
    if (count == 0 || pinsSend)
        return;
    const int current = pinStep();
    playPinStep (current < 0 ? (delta > 0 ? 0 : count - 1) : ((current + delta) % count + count) % count);
}

void TonnetzProcessor::playPinStep (int index)
{
    if (pinsSend || index < 0 || index >= sequencer.state().count)
        return;
    {
        const juce::ScopedLock lock (stateLock);
        step = index;
    }
    syncPinSound (false);   // der Schritt gehört nicht zum Projekt
}

void TonnetzProcessor::startSequencer()
{
    stopPins();
    sequencer.started = ! pinsSend;
}

void TonnetzProcessor::stopPins()
{
    sequencer.started = false;
    {
        const juce::ScopedLock lock (stateLock);
        step = -1;
    }
    syncPinSound (false);   // der Schritt gehört nicht zum Projekt
}

void TonnetzProcessor::syncPinSound (bool notifyHost)
{
    const auto s = sequencer.state();
    const int current = pinStep();
    NoteSet wanted;
    for (int i = 0; i < s.count; ++i)
        if (pinsSend || i == current)
            wanted |= s.steps[(size_t) i].notes;

    const float velocity = (float) intParam ("velocity") / 127.0f;
    for (int n = 0; n < 128; ++n)
    {
        const bool on = pinState.isNoteOn (1, n);
        if (wanted.test ((size_t) n) && ! on)
            pinState.noteOn (1, n, velocity);
        else if (! wanted.test ((size_t) n) && on)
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
            chord.setProperty ("part", (int) c.triad.part, nullptr);
            chord.setProperty ("a", c.a, nullptr);
            chord.setProperty ("b", c.b, nullptr);
            chords.appendChild (chord, nullptr);
        }
    }

    pinned.setProperty ("mode", pinsSend ? "send" : "program", nullptr);
    const auto steps = sequencer.state();
    for (int i = 0; i < steps.count; ++i)
    {
        juce::ValueTree entry ("Pin");
        entry.setProperty ("notes", formatNotes (toNotes (steps.steps[(size_t) i].notes)), nullptr);   // leer = Pause
        entry.setProperty ("length", steps.steps[(size_t) i].length, nullptr);                         // in Sechzehnteln
        pinned.appendChild (entry, nullptr);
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
            const auto part = (theory::Triad::Part) juce::jlimit ((int) theory::Triad::whole, (int) theory::Triad::tone, (int) chord["part"]);
            const theory::PathChord c { { theory::pc (chord["root"]), (bool) chord["minor"], part }, (int) chord["a"], (int) chord["b"] };
            if (theory::pc (7 * c.a + 4 * c.b) == c.triad.root && chords.size() < theory::ChordPath::maxLength)   // passt Stelle zu Akkord?
                chords.push_back (c);
        }
        state.removeChild (saved, nullptr);
    }

    std::vector<Sequencer::Step> entries;
    bool send = true;
    if (const auto saved = state.getChildWithName ("Pins"); saved.isValid())
    {
        send = saved["mode"].toString() != "program";
        for (const auto& pin : saved)
        {
            const auto text = pin["notes"].toString();
            const auto notes = toNoteSet (parseNotes (text));
            if (notes.any() || text.isEmpty())   // leer gespeichert = Pause; nur Unbrauchbares = Eintrag verwerfen
                entries.push_back ({ notes, (int) pin.getProperty ("length", 4) });   // Version 1.5 kannte keine Längen: Viertel
        }
        state.removeChild (saved, nullptr);
    }

    {
        const juce::ScopedLock lock (stateLock);
        path = {};
        path.chords = chords;
        step = -1;
    }
    sequencer.load (entries);
    sequencer.started = false;
    sequencer.recording = false;
    pinsSend = send;
    apvts.replaceState (state);
    {
        const juce::ScopedLock lock (stateLock);
        path.root = root();   // der gespeicherte Pfad liegt schon um diesen Grundton: nicht neu zentrieren
    }
    syncPinSound (false);   // im Modus "MIDI senden" klingen die fixierten Töne nach dem Öffnen des Projekts wieder
    keepPinsOutOfPath();
}

juce::AudioProcessorEditor* TonnetzProcessor::createEditor()
{
    return new TonnetzEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonnetzProcessor();
}

#include "Sequencer.h"

namespace
{
constexpr juce::int64 notStarted = std::numeric_limits<juce::int64>::min();
constexpr int liveGridSteps = 8;   // Live-Aufnahme in eine leere Folge: Die erste Note bekommt so viele Pausen als Raster
} // namespace

NoteSet toNoteSet (const std::vector<int>& notes)
{
    NoteSet set;
    for (const int n : notes)
        if (n >= 0 && n < 128)
            set.set ((size_t) n);
    return set;
}

std::vector<int> toNotes (const NoteSet& set)
{
    std::vector<int> notes;
    for (int n = 0; n < 128; ++n)
        if (set.test ((size_t) n))
            notes.push_back (n);
    return notes;
}

Sequencer::State Sequencer::state() const
{
    const juce::ScopedLock sl (lock);
    return s;
}

void Sequencer::load (const std::vector<Step>& steps)
{
    const juce::ScopedLock sl (lock);
    s.steps = {};
    s.count = juce::jmin (maxSteps, (int) steps.size());
    std::copy_n (steps.begin(), s.count, s.steps.begin());
    for (auto& step : s.steps)
        step.length = juce::jlimit (1, maxLength, step.length);
    s.cursor = 0;
    lastEdited = -1;
    historyCount = 0;
    if (s.count > 0)
        moveOnFrom (s.count - 1);
}

void Sequencer::select (int index)
{
    const juce::ScopedLock sl (lock);
    s.cursor = juce::jlimit (0, s.count, index);
    lastEdited = s.cursor < s.count ? s.cursor : -1;
}

void Sequencer::enter (const NoteSet& notes)
{
    const juce::ScopedLock sl (lock);
    const int target = s.cursor;
    if (target >= maxSteps)   // alle Schritte belegt: nichts überschreiben, was nicht markiert ist
        return;
    remember();
    s.steps[(size_t) target].notes = notes;
    s.count = juce::jmax (s.count, target + 1);
    moveOnFrom (target);
}

void Sequencer::addToLast (const NoteSet& notes)
{
    const juce::ScopedLock sl (lock);   // CriticalSection ist wiedereintrittsfähig: enter() sperrt noch einmal
    if (lastEdited < 0)
    {
        enter (notes);
        return;
    }
    remember();
    s.steps[(size_t) lastEdited].notes |= notes;
}

void Sequencer::remove (int index)
{
    const juce::ScopedLock sl (lock);
    if (index < 0 || index >= s.count)
        return;
    remember();
    releaseHeld();
    std::move (s.steps.begin() + index + 1, s.steps.end(), s.steps.begin() + index);
    s.steps.back() = {};
    --s.count;
    if (s.cursor > index)
        --s.cursor;
    if (lastEdited == index)
        lastEdited = -1;
    else if (lastEdited > index)
        --lastEdited;
}

void Sequencer::clear()
{
    const juce::ScopedLock sl (lock);
    if (s.count == 0)
        return;
    remember();
    s.steps = {};
    s.count = s.cursor = 0;
    lastEdited = -1;
    releaseHeld();
}

void Sequencer::setLength (int sixteenths)
{
    const juce::ScopedLock sl (lock);
    if (s.cursor >= maxSteps)
        return;
    if (s.cursor < s.count)   // die Länge für den nächsten neuen Schritt ist noch keine Änderung an der Folge
        remember();
    s.steps[(size_t) s.cursor].length = juce::jlimit (1, maxLength, sixteenths);
}

void Sequencer::remember()
{
    history[(size_t) historyNext] = { s, lastEdited };
    historyNext = (historyNext + 1) % maxUndo;
    historyCount = juce::jmin (historyCount + 1, maxUndo);   // der älteste Stand fällt heraus
}

bool Sequencer::canUndo() const
{
    const juce::ScopedLock sl (lock);
    return historyCount > 0;
}

void Sequencer::undo()
{
    const juce::ScopedLock sl (lock);
    if (historyCount == 0)
        return;
    --historyCount;
    historyNext = (historyNext + maxUndo - 1) % maxUndo;
    const auto& before = history[(size_t) historyNext];
    s.steps = before.state.steps;   // was gerade läuft und klingt, regelt process() selbst
    s.count = before.state.count;
    s.cursor = before.state.cursor;
    lastEdited = before.lastEdited;
    releaseHeld();
}

void Sequencer::releaseHeld()
{
    held.reset();
    recordTarget = -1;
}

void Sequencer::moveOnFrom (int index)
{
    s.cursor = juce::jmin (index + 1, s.count);   // der Schritt kann inzwischen gelöscht worden sein
    lastEdited = s.cursor - 1;
    if (lastEdited >= 0 && s.cursor == s.count && s.count < maxSteps)   // der nächste neue Schritt übernimmt die Länge des letzten
        s.steps[(size_t) s.cursor] = { {}, s.steps[(size_t) lastEdited].length };
}

juce::int64 Sequencer::totalLength() const
{
    juce::int64 total = 0;
    for (int i = 0; i < s.count; ++i)
        total += s.steps[(size_t) i].length;
    return total;
}

Sequencer::Place Sequencer::placeAt (juce::int64 sixteenth) const
{
    const auto total = totalLength();
    auto start = sixteenth - ((sixteenth % total) + total) % total;   // Beginn dieses Durchlaufs, auch vor Takt 1
    int index = 0;
    while (index < s.count - 1 && sixteenth >= start + s.steps[(size_t) index].length)
        start += s.steps[(size_t) index++].length;
    return { index, start };
}

void Sequencer::record (const juce::MidiBuffer& played, bool running, double position, double perSample)
{
    // Was zusammen gehalten wird, gehört in denselben Schritt. Läuft der Sequencer, ist das der Schritt, der gerade
    // dran ist (bis ein halbes Sechzehntel vor dem nächsten schon dieser); steht er, ist es der markierte Schritt,
    // und beim Loslassen rückt die Markierung weiter.
    const auto released = [&]
    {
        if (recordTarget >= 0 && ! running)
            moveOnFrom (recordTarget);
        recordTarget = -1;
    };

    for (const auto event : played)
    {
        const auto m = event.getMessage();
        if (m.isNoteOn())
        {
            const bool first = running && s.count == 0;
            if (first)   // erst hier: Ohne gespielte Note darf die Aufnahme nichts in die Folge schreiben
            {
                remember();
                const int length = s.steps[0].length;
                for (int i = 0; i < liveGridSteps; ++i)
                    s.steps[(size_t) i] = { {}, length };
                s.count = liveGridSteps;
            }
            const int target = running ? placeAt ((juce::int64) std::floor (position + event.samplePosition * perSample + 0.5)).index
                                       : s.cursor;
            if (target >= maxSteps)
                continue;
            auto& step = s.steps[(size_t) target];
            if (target != recordTarget)   // neu angeschlagen: ersetzt den alten Inhalt
            {
                if (! first)
                    remember();
                step.notes.reset();
                recordTarget = lastEdited = target;
                s.count = juce::jmax (s.count, target + 1);
            }
            step.notes.set ((size_t) m.getNoteNumber());
            held.set ((size_t) m.getNoteNumber());
            recorded = true;
        }
        else if (m.isNoteOff() && held.test ((size_t) m.getNoteNumber()))
        {
            held.reset ((size_t) m.getNoteNumber());
            if (held.none())
                released();
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            held.reset();
            released();
        }
    }
}

void Sequencer::silence (juce::MidiBuffer& out, int sample)
{
    for (int n = 0; n < 128; ++n)
        if (s.sounding.test ((size_t) n))
            out.addEvent (juce::MidiMessage::noteOff (1, n), sample);
    s.sounding.reset();
}

void Sequencer::process (const juce::MidiBuffer& played, juce::MidiBuffer& out, int numSamples, const Clock& clock,
                         float velocity, bool enabled)
{
    if (numSamples <= 0)
        return;

    const juce::ScopedLock sl (lock);
    if (clock.host)
        started = false;   // die DAW gibt den Takt vor; hält sie an, soll auch die Folge stehen

    const bool running = enabled && (clock.host || started);
    const bool armed = enabled && recording;
    if (! clock.host && s.playing >= 0 && totalLength() != lastTotal)
    {
        // Von allein laufend und die Folge hat sich geändert: im selben Durchlauf weiter, statt an eine andere Stelle zu
        // springen. Mit der DAW geht das nicht: Dort ergibt sich die Stelle allein aus der Songposition.
        const auto passed = (juce::int64) (freePosition / (double) lastTotal) * lastTotal;
        freePosition -= (double) passed;
        expected -= (double) passed;
        lastStart -= passed;
    }

    const double position = clock.host ? *clock.host : freePosition;
    if (armed)
    {
        record (played, running, position, clock.perSample);
    }
    else
    {
        releaseHeld();
    }

    if (! running || s.count == 0)
    {
        silence (out, 0);
        s.playing = -1;
        freePosition = 0.0;
        return;
    }

    // Nach einem Start oder einem Sprung (Loop, Klick in die Zeitleiste) beginnt der Schritt an der neuen Stelle sofort,
    // ebenso, wenn durch eine geänderte Gesamtlänge jetzt ein anderer dran ist. Springt die DAW genau um ganze
    // Durchläufe, läuft er einfach weiter.
    const auto total = totalLength();
    const double jump = position - expected;
    const auto loops = (juce::int64) std::llround (jump / (double) total);
    const bool moved = total != lastTotal && placeAt ((juce::int64) std::floor (position + 1.0e-6)).start != lastStart;
    if (s.playing < 0 || moved || std::abs (jump - (double) (loops * total)) > 0.1)
        lastStart = notStarted;
    else
        lastStart += loops * total;

    const double end = position + clock.perSample * numSamples;
    for (auto sixteenth = (juce::int64) std::floor (position + 1.0e-6); (double) sixteenth < end; ++sixteenth)
    {
        const auto place = placeAt (sixteenth);
        if (place.start <= lastStart)
            continue;
        const int sample = juce::jlimit (0, numSamples - 1, (int) std::ceil (((double) place.start - position) / clock.perSample - 1.0e-3));
        silence (out, sample);
        s.sounding = s.steps[(size_t) place.index].notes;
        for (int n = 0; n < 128; ++n)
            if (s.sounding.test ((size_t) n))
                out.addEvent (juce::MidiMessage::noteOn (1, n, velocity), sample);
        s.playing = place.index;
        lastStart = place.start;
    }

    expected = end;
    lastTotal = total;
    if (! clock.host)
        freePosition = end;
}

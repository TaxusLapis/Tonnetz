#pragma once

#include "Sequencer.h"
#include "Theory.h"
#include <juce_graphics/juce_graphics.h>

// Die fünf einstellbaren Zustandsfarben (Reihenfolge = Index in ViewState::colours und in Settings).
enum StateColour { clickedColour, incomingColour, chordColour, pathColour, pinnedColour };

// Woher eine klingende Note kommt; bei mehreren Quellen gilt die höchste.
enum NoteState : juce::uint8 { notSounding = 0, soundingFromInput = 1, soundingFromPin = 2, soundingFromClick = 3 };

// Alles, was Tonnetz, Klaviatur und Designer zum Zeichnen brauchen. Der Editor liest es 30-mal pro
// Sekunde neu ein und lässt nur dann neu zeichnen, wenn sich etwas geändert hat.
struct ViewState
{
    int root = 0, octave = 3;
    theory::Scale scale;                       // relativ zum Grundton
    theory::PcMask scaleAbs = 1;               // dieselbe Skala als absolute Tonklassen
    theory::Spelling spelling;
    bool german = true, pitchMode = false, modified = false;
    std::array<juce::uint8, 128> active {};    // je MIDI-Note ein NoteState
    std::array<juce::uint8, 128> pinned {};    // je MIDI-Note: 0 = nicht fixiert, 1 = fixiert, 2 = im aktuellen Schritt
    std::vector<std::vector<int>> pins;        // markierte Einträge: beim Senden alle fixierten, beim Einprogrammieren nur
                                               // der Schritt, der klingt, sonst der markierte; leer = Pause
    int pinStep = -1;                          // Eintrag, der gerade klingt (Sequencer oder von Hand); -1 = keiner
    bool pinsSend = true;                      // "MIDI senden" statt "Einprogrammieren"
    Sequencer::State sequence;                 // dieselben Einträge als Schritte mit Länge, Markierung und Laufposition
    bool recording = false;                    // der Sequencer nimmt auf
    bool started = false;                      // ▶ ist an; ohne Schritte wartet die Aufnahme auf die erste Note
    bool playedLengths = true;                 // neue Schritte bekommen die gespielte Dauer
    bool canUndo = false;                      // es gibt eine Änderung an den Schritten zum Zurücknehmen
    std::vector<theory::PathChord> path;       // Akkordpfad, ältester zuerst
    int hoverPc = -1;                          // Tonklasse unter der Maus, in Tonnetz, Klaviatur oder Griffbrett
    std::array<juce::Colour, 5> colours;
    std::vector<int> tuning = theory::guitarTunings().front().notes;   // Gitarrensaiten, tiefste zuerst
    bool lowStringTop = false, leftHanded = false;                        // Ausrichtung des Griffbretts

    int baseNote() const { return 12 * (octave + 2) + root; }   // Grundton in der gewählten Oktave (C3 = 60)

    theory::PcMask activePcs() const
    {
        theory::PcMask m = 0;
        for (int n = 0; n < 128; ++n)
            if (active[(size_t) n] != 0)
                m |= 1 << (n % 12);
        return m;
    }

    int pcState (int pitchClass) const   // stärkster Zustand dieser Tonklasse über alle Oktaven
    {
        int s = 0;
        for (int n = theory::pc (pitchClass); n < 128; n += 12)
            s = juce::jmax (s, (int) active[(size_t) n]);
        return s;
    }

    bool pcPinned (int pitchClass) const   // diese Tonklasse ist in irgendeiner Oktave fixiert
    {
        for (int n = theory::pc (pitchClass); n < 128; n += 12)
            if (pinned[(size_t) n] != 0)
                return true;
        return false;
    }

    juce::Colour stateColour (int state) const
    {
        return colours[state == soundingFromClick ? clickedColour : state == soundingFromPin ? pinnedColour : incomingColour];
    }

    bool operator== (const ViewState&) const = default;
};

// Jede Tonklasse hat eine feste Farbe. Benachbarte Quinten bekommen benachbarte Farbtöne,
// darum laufen die waagerechten Quintreihen des Tonnetzes als Regenbogen.
inline juce::Colour pcColour (int pitchClass)
{
    return juce::Colour::fromHSV ((float) ((theory::pc (pitchClass) * 7) % 12) / 12.0f, 0.55f, 0.95f, 1.0f);
}

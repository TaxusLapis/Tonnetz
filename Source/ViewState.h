#pragma once

#include "Theory.h"
#include <juce_graphics/juce_graphics.h>

// Die vier einstellbaren Zustandsfarben (Reihenfolge = Index in ViewState::colours und in Settings).
enum StateColour { clickedColour, incomingColour, chordColour, pathColour };

// Alles, was Tonnetz, Klaviatur und Designer zum Zeichnen brauchen. Der Editor liest es 30-mal pro
// Sekunde neu ein und lässt nur dann neu zeichnen, wenn sich etwas geändert hat.
struct ViewState
{
    int root = 0, octave = 3;
    theory::Scale scale;                       // relativ zum Grundton
    theory::PcMask scaleAbs = 1;               // dieselbe Skala als absolute Tonklassen
    theory::Spelling spelling;
    bool german = true, pitchMode = false, modified = false;
    std::array<juce::uint8, 128> active {};    // je MIDI-Note: 0 = aus, 1 = MIDI-Eingang, 2 = Klick
    int hoverPc = -1;                          // Tonklasse unter der Maus, in Tonnetz, Klaviatur oder Griffbrett
    std::array<juce::Colour, 4> colours;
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

    juce::Colour stateColour (int state) const { return colours[state == 2 ? clickedColour : incomingColour]; }

    bool operator== (const ViewState&) const = default;
};

// Jede Tonklasse hat eine feste Farbe. Benachbarte Quinten bekommen benachbarte Farbtöne,
// darum laufen die waagerechten Quintreihen des Tonnetzes als Regenbogen.
inline juce::Colour pcColour (int pitchClass)
{
    return juce::Colour::fromHSV ((float) ((theory::pc (pitchClass) * 7) % 12) / 12.0f, 0.55f, 0.95f, 1.0f);
}

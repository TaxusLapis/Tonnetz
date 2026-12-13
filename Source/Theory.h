#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <optional>
#include <vector>

// Reine Musiktheorie, ohne Oberfläche und ohne Audio: darum automatisch testbar (Tests/TonnetzTests.cpp).
namespace theory
{
// Menge von Tonklassen als Bitmaske: Bit i gesetzt = Tonklasse i enthalten (0 = C bzw. 0 = Grundton).
using PcMask = int;

inline juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }
inline int pc (int note) { return ((note % 12) + 12) % 12; }
inline bool has (PcMask mask, int pitchClass) { return ((mask >> pc (pitchClass)) & 1) != 0; }

PcMask rotate (PcMask relative, int root);   // relativ zum Grundton -> absolute Tonklassen
int countTones (PcMask);

struct Scale
{
    juce::String name, category;
    PcMask mask = 1;          // Bit d = Ton d Halbtöne über dem Grundton
    int factoryIndex = -1;    // Position im Skala-Parameter; -1 = eigene Skala
    bool isFactory() const { return factoryIndex >= 0; }
    bool operator== (const Scale&) const = default;
};

const std::vector<Scale>& factoryScales();   // die 35 Skalen aus Ableton Live 12, in Live-Reihenfolge

// Schreibweise je absoluter Tonklasse: Stammton-Buchstabe (0 = C … 6 = H/B) und Vorzeichen (-2 … +2).
struct Spelling
{
    std::array<int, 12> letter {}, accidental {};
    bool operator== (const Spelling&) const = default;
};

Spelling spell (int root, PcMask relativeMask);
juce::String noteName (int pitchClass, const Spelling&, bool german);

struct Triad
{
    int root = 0;
    bool minor = false;
    bool operator== (const Triad&) const = default;
};

std::vector<Triad> findTriads (PcMask absoluteActive);   // alle Dur-/Moll-Dreiklänge in der Tonmenge
PcMask triadMask (Triad);
juce::String chordName (Triad, const Spelling&, bool german);
juce::String romanNumeral (Triad, int keyRoot);

struct Key
{
    int root = 0;
    bool minor = false;
};

std::optional<Key> detectKey (const std::array<float, 12>& pitchClassHistogram);

// Formel: Schritte "2-1-2-2-1-3-1" oder Stufen "0 2 3 5 7 8 11" (Stufen beginnen immer mit 0).
std::optional<PcMask> parseFormula (const juce::String&);
juce::String formatSteps (PcMask);
juce::String formatDegrees (PcMask);

// Notenname mit Oktave in Abletons Zählung (C3 = 60). Die Oktave gehört zum Buchstaben: Ces3 klingt wie H2.
juce::String noteNameWithOctave (int note, const Spelling&, bool german);
// "Fis2", "F#2", "Es-1", deutsch "H2"/"B2" bzw. englisch "B2"/"Bb2" -> MIDI-Note 0–127
std::optional<int> parseNote (const juce::String&, bool german);

// Gitarrenstimmung: MIDI-Noten der Saiten, tiefste Saite zuerst.
struct Tuning
{
    juce::String name;
    std::vector<int> notes;
};

const std::vector<Tuning>& guitarTunings();   // Standard zuerst
std::optional<std::vector<int>> parseTuning (const juce::String&, bool german);   // 1–10 Saiten
// Saiten heißen unabhängig von der Tonart (die H-Saite bleibt H2, auch in es-Moll, wo der Ton Ces heißt).
juce::String stringName (int note, bool german);
juce::String formatTuning (const std::vector<int>&, bool german);
} // namespace theory

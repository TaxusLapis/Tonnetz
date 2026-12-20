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

// Ein Dreiklang oder ein Teil davon, so wie er im Tonnetz liegt: ganzes Dreieck, Terz-Kante, Quint-Kante, ein Knoten.
struct Triad
{
    enum Part { whole, third, fifth, tone };

    int root = 0;
    bool minor = false;     // bei Quinte und Einzelton immer false
    Part part = whole;
    bool operator== (const Triad&) const = default;
};

std::vector<Triad> findTriads (PcMask absoluteActive);   // alle Dur-/Moll-Dreiklänge in der Tonmenge
// Was die Tonmenge im Tonnetz ergibt: Dreiklänge, sonst Kanten (Quinten, Terzen), sonst einzelne Knoten.
std::vector<Triad> findShapes (PcMask absoluteActive);
PcMask triadMask (Triad);
juce::String chordName (Triad, const Spelling&, bool german);
// Kurz: deutsch "C", "fis"; englisch "C", "F#m"; Zweiklang "C–G"; Einzelton "♪C"
juce::String chordSymbol (Triad, const Spelling&, bool german);
// Beliebige Noten: Dreiklang als Akkordsymbol, Einzelton mit Oktave, sonst alle Tonnamen "C–D–G"
juce::String describeNotes (const std::vector<int>& notes, const Spelling&, bool german);
juce::String romanNumeral (Triad, int keyRoot);

// Das Tonnetz als unendliches Gitter: Knoten (a, b) hat die Tonklasse 7a + 4b, C liegt bei (0, 0).
// Auf dem Bildschirm liegt ein Knoten bei x = a + b/2 und y = b · √3/2 (nach oben), in Knotenabständen.
// Dur-Dreieck: (a, b), (a+1, b), (a, b+1). Moll-Dreieck: (a, b), (a+1, b), (a+1, b-1). (a, b) ist der Grundton.
// Jeder Dreiklang kommt im Gitter immer wieder vor; ein Pfad-Akkord merkt sich, welches Dreieck gemeint ist.
struct PathChord
{
    Triad triad;
    int a = 0, b = 0;   // Grundton-Knoten des Dreiecks, absolut
    bool operator== (const PathChord&) const = default;
};

struct LatticePoint
{
    double x = 0.0, y = 0.0;
};

int fifthIndex (int pitchClass);                // Knoten des Grundtons in der Bildmitte: (fifthIndex, 0), -5 … 6
LatticePoint latticeCentre (const PathChord&);  // Schwerpunkt des Dreiecks, Mitte der Kante oder der Knoten selbst
bool inWindow (const PathChord&, int keyRoot);  // ganz im Bereich, den das Tonnetz immer zeigt (5 Reihen, ±5 Knoten)
// Das Dreieck des Dreiklangs im Fenster um den Grundton, das dem Punkt am nächsten liegt.
PathChord nearestChord (Triad, int keyRoot, LatticePoint near);
// Verschiebt den ganzen Pfad um eine Periode des Gitters (dieselben Töne, ganz andere Stelle), sodass er
// möglichst im Fenster um den Grundton der neuen Tonart liegt. Form und Reihenfolge bleiben erhalten.
std::vector<PathChord> centrePath (std::vector<PathChord>, int keyRoot);

// Macht aus dem, was gerade klingt, Einträge für den Akkordpfad. Akkorde vom Keyboard bauen sich Ton für Ton auf und
// ab; ihre Zwischenstufen sollen nicht als eigene Zweiklänge oder Einzeltöne im Pfad landen.
struct PathInput
{
    // Läuft bei jeder Abfrage der Oberfläche. noteOns zählt alle Anschläge, atOnce: die Töne kamen gemeinsam (Mausklick).
    const std::vector<Triad>& update (PcMask active, unsigned noteOns, bool atOnce);

    std::vector<Triad> shapes;
    PcMask observed = 0, settled = 0;
    unsigned settledNoteOns = 0;
};

// Der Akkordpfad: die zuletzt neu erklungenen Dreiklänge, Zweiklänge und Einzeltöne, ältester zuerst.
struct ChordPath
{
    static constexpr size_t maxLength = 8;

    // Neu hinzugekommene Einträge anhängen. hints: was gerade im Tonnetz gedrückt ist; es wird
    // genau dort eingetragen. Andere Akkorde kommen ins nächstgelegene Dreieck neben dem vorigen.
    // Nach einem Tonartwechsel wird der Pfad neu zentriert. true = der Pfad hat sich geändert.
    bool update (const std::vector<Triad>& sounding, const std::vector<PathChord>& hints, int keyRoot);
    void clear() { chords.clear(); }

    std::vector<PathChord> chords;
    std::vector<Triad> lastSounding;
    int root = -1;
};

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
    juce::String id;            // Schlüssel des Namens in den Sprachdateien: "tuning." + id
    std::vector<int> notes;
};

const std::vector<Tuning>& guitarTunings();   // Standard zuerst
std::optional<std::vector<int>> parseTuning (const juce::String&, bool german);   // 1–10 Saiten
// Saiten heißen unabhängig von der Tonart (die H-Saite bleibt H2, auch in es-Moll, wo der Ton Ces heißt).
juce::String stringName (int note, bool german);
juce::String formatTuning (const std::vector<int>&, bool german);
} // namespace theory

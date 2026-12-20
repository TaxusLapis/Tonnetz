#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <bitset>
#include <optional>
#include <vector>

using NoteSet = std::bitset<128>;   // Menge von MIDI-Noten

NoteSet toNoteSet (const std::vector<int>& notes);   // Werte außerhalb 0–127 fallen weg
std::vector<int> toNotes (const NoteSet&);           // aufsteigend

// Die Folge der fixierten Einträge und ihr Abspieler. Jeder Eintrag ist ein Schritt mit eigener Länge und mit
// keiner (Pause), einer, zwei oder mehr Noten. Die Oberfläche ändert die Schritte, der Audio-Thread spielt sie
// ab und nimmt auf; beide teilen sich den Zustand über eine nur kurz gehaltene Sperre.
class Sequencer
{
public:
    static constexpr int maxSteps = 32;
    static constexpr int maxLength = 32;   // zwei ganze Noten
    static constexpr int maxUndo = 32;

    struct Step
    {
        NoteSet notes;    // leer = Pause
        int length = 4;   // in Sechzehnteln; 4 = eine Viertel
        bool operator== (const Step&) const = default;
    };

    struct State
    {
        std::array<Step, maxSteps> steps;
        int count = 0;
        int cursor = 0;      // Schritt, den die nächste Eingabe füllt; == count: die Eingabe hängt einen Schritt an
        int playing = -1;    // Schritt, der gerade läuft; -1 = der Sequencer steht
        NoteSet sounding;    // was der Sequencer gerade spielt
        bool operator== (const State&) const = default;
    };

    // Für die Oberfläche
    State state() const;
    void load (const std::vector<Step>&);   // ein Projekt öffnen: ersetzt alle Schritte und vergisst den Verlauf
    void select (int index);
    void press (const NoteSet&);            // geklickt, mit Dauer: wird beim Loslassen ein Schritt, Wartezeit davor eine Pause
    void enter (const NoteSet&);            // markierten Schritt füllen und weiterrücken; leere Menge = Pause
    void addToLast (const NoteSet&);        // Noten zum zuletzt eingegebenen oder markierten Schritt dazu
    int insertRest (int sixteenths);        // neuer Schritt nach dem markierten, bei "+" am Ende; wo er liegt, -1 = kein Platz
    void remove (int index);
    void clear();
    void setLength (int sixteenths);        // des markierten Schritts bzw. des nächsten, der angehängt wird
    void undo();                            // letzte Änderung an den Schritten zurücknehmen, auch eine aufgenommene
    bool canUndo() const;

    std::atomic<bool> started { false };    // läuft von allein, auch wenn die DAW steht
    std::atomic<bool> recording { false };  // gespielte Noten landen in den Schritten
    std::atomic<bool> timed { false };      // Aufnahme: mit gespielter Dauer und Pausen statt fester Schrittlängen
    std::atomic<bool> recorded { false };   // die Aufnahme hat Schritte geändert, die DAW weiß noch nichts davon

    // Für den Audio-Thread
    struct Clock
    {
        std::optional<double> host;         // Position der DAW in Sechzehnteln, solange sie läuft
        double perSample = 0.0;             // Sechzehntel je Sample
    };
    // played: was gerade gespielt wird (zum Aufnehmen). out: Note-On/-Off des Sequencers.
    void process (const juce::MidiBuffer& played, juce::MidiBuffer& out, int numSamples, const Clock&, float velocity, bool enabled);

private:
    struct Place
    {
        int index;
        juce::int64 start;                  // Beginn des Schritts in Sechzehnteln, über alle Durchläufe gezählt
    };

    juce::int64 totalLength() const;
    Place placeAt (juce::int64 sixteenth) const;
    void moveOnFrom (int index);
    void remember();                        // vor jeder Änderung: Stand für undo() ablegen
    void releaseHeld();                     // noch gehaltene Noten gehören nicht mehr zu einem Schritt
    void startOver();                       // von Hand eingegriffen: Gespieltes verwerfen, Wartezeit wird keine Pause
    void begin (const NoteSet&, double at, bool looping);
    void finish (double at);
    void overwrite (juce::int64 start, int length, const NoteSet&);
    void listen (const juce::MidiBuffer& played, bool running, bool armed, double perSample);
    void record (const juce::MidiBuffer& played, bool running, double position, double perSample);
    void silence (juce::MidiBuffer& out, int sample);

    mutable juce::CriticalSection lock;
    State s;
    int lastEdited = -1;                    // zuletzt eingegebener oder markierter Schritt

    struct Memory
    {
        State state;
        int lastEdited = -1;
    };
    std::array<Memory, maxUndo> history;    // Ring fester Größe: Auch der Audio-Thread legt hier ab und darf keinen Speicher holen
    int historyCount = 0, historyNext = 0;

    // Für den Audio-Thread; undo() beendet damit auch eine laufende Aufnahme-Eingabe
    NoteSet held;                           // beim Aufnehmen gerade gehaltene Noten
    int recordTarget = -1;                  // Schritt, in den die gehaltenen Noten gehen

    // Spielen mit Dauer. Zeiten sind Sechzehntel auf einer Uhr, die immer weiterläuft, auch wenn der Sequencer steht.
    struct Hold
    {
        NoteSet notes, down;                // alle Noten des Schritts; die davon noch gehaltenen
        double struck = 0.0, start = 0.0;   // Anschlag; Beginn des Schritts auf dem Raster
        int rest = 0;                       // Pause davor
        std::optional<juce::int64> place;   // im Laufen aufgenommen: Stelle in der Folge, sonst wird eingegeben
    };
    std::optional<Hold> hold;
    double now = 0.0;
    std::optional<double> lastEnd;          // Ende des zuletzt gespielten Schritts; von hier zählt die Pause
    std::optional<double> line;             // Uhrzeit einer Sechzehntel-Linie der laufenden Wiedergabe …
    juce::int64 linePosition = 0;           // … und welche das ist
    bool wasArmed = false;
    bool freeTake = false;                  // Aufnahme in eine leere Folge: spielt erst nach dem Ausschalten oder Anhalten ab
    bool overwritten = false;               // Schritte haben sich unter der Wiedergabe verschoben

    double freePosition = 0.0, expected = 0.0;
    juce::int64 lastStart = 0, lastTotal = 0;
};

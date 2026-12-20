#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Sequencer.h"
#include "Settings.h"
#include "Theory.h"

// 1 nur im Mac-Ziel "Tonnetz MIDI FX" für den MIDI-FX-Slot von Logic Pro: reiner MIDI-Effekt ohne Audio-Kanäle.
#ifndef TONNETZ_MIDI_FX
 #define TONNETZ_MIDI_FX 0
#endif

// Der "Audio-Teil" des Plugins: läuft im Audio-Thread der DAW.
// Er mischt die Klicks, die fixierten Töne und den Sequencer in den MIDI-Strom, reicht eingehendes MIDI
// durch, hält Parameter, Akkordpfad und Fixierungen und speichert alles im Projekt.
class TonnetzProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int customScaleIndex = 35;   // Eintrag "Eigene Skala" im Skala-Parameter

    TonnetzProcessor();

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Tonnetz"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return TONNETZ_MIDI_FX != 0; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Aktuelle Tonart. Werks-Skalen stehen im Parameter, eine eigene Skala zusätzlich hier im Prozessor.
    int root() const;
    void setRoot (int pitchClass);
    theory::Scale currentScale() const;
    void setScale (const theory::Scale&);

    // Gitarrenstimmung des Griffbretts (MIDI-Noten, tiefste Saite zuerst); wird im Projekt gespeichert.
    std::vector<int> guitarTuning() const;
    void setGuitarTuning (const std::vector<int>&);

    int intParam (const char* id) const { return (int) apvts.getRawParameterValue (id)->load(); }

    // Akkordpfad: die zuletzt neu erklungenen Dreiklänge, Zweiklänge und Einzeltöne mit ihrer Stelle im Tonnetz.
    // Er bleibt beim Tonartwechsel erhalten und reist im Projekt mit. Die Oberfläche meldet 30-mal pro Sekunde,
    // was klingt und was im Tonnetz gedrückt ist.
    std::vector<theory::PathChord> chordPath() const;
    bool trackChordPath (theory::PcMask active, const std::vector<theory::PathChord>& pressed);
    bool updateChordPath (const std::vector<theory::Triad>& sounding, const std::vector<theory::PathChord>& pressed);
    void addToChordPath (const std::vector<int>& notes, const std::vector<theory::PathChord>& pressed);   // still Eingetragenes
    void clearChordPath();

    // Fixieren: Einträge (Knoten, Kante, Dreieck, Taste, Bundstelle) in einer Folge; sie liegt im Sequencer.
    // "MIDI senden": alle fixierten Noten klingen, bis sie gelöst werden.
    // "Einprogrammieren": Fixieren ist still und füllt Schritt für Schritt den Sequencer. Er spielt die Folge mit der
    // DAW oder von allein; von Hand geht es Schritt für Schritt, jeder klingt bis zum nächsten.
    std::vector<std::vector<int>> pins() const;   // die Noten je Eintrag; leer = Pause
    bool pinsSendMidi() const { return pinsSend; }
    int pinStep() const;                        // Eintrag, der gerade von Hand gespielt wird; -1 = keiner
    // "MIDI senden": Eintrag anhängen; gibt es genau diesen schon, wird er gelöst.
    // "Einprogrammieren": markierten Schritt füllen; addToLast ergänzt stattdessen den zuletzt eingegebenen.
    void pin (const std::vector<int>& notes, bool addToLast = false);
    void click (const std::vector<int>& notes, bool addToLast);   // beim Einprogrammieren gespielt; mit Dauer, wenn eingestellt
    void enterRest();                           // markierten Schritt in eine Pause umwandeln
    void insertRest (int sixteenths);           // Pause nach dem markierten Schritt einfügen, bei "+" am Ende anfügen
    void removePin (int index);
    void clearPins();
    void undoStep();                            // letzte Änderung an den Einträgen zurücknehmen
    void setStepLength (int sixteenths);        // Länge des markierten Schritts bzw. feste Länge für neue
    void usePlayedLengths();                    // neue Schritte so lang, wie sie gespielt werden, mit Pausen dazwischen
    void setPinsSendMidi (bool);
    void stepPins (int delta);                  // -1 zurück, +1 vor, im Kreis
    void playPinStep (int index);
    void startSequencer();                      // ohne DAW-Wiedergabe ab dem ersten Schritt
    void stopPins();                            // beendet auch den frei laufenden Sequencer

    // Wie oft jede Tonklasse unter den letzten 64 Note-Ons vorkam (für "Tonart erkennen").
    std::array<float, 12> recentHistogram() const;

    juce::MidiKeyboardState clickState;   // Klicks in Tonnetz, Klaviatur und Griffbrett
    juce::MidiKeyboardState pinState;     // fixierte Noten, die gerade klingen
    juce::MidiKeyboardState inputState;   // eingehendes MIDI, nur zur Anzeige
    Sequencer sequencer;                  // Schritte, Aufnahme und Wiedergabe

private:
    void setParam (const char* id, int value);
    void syncPinSound (bool notifyHost = true);   // pinState an Fixierungen, Modus und Schritt angleichen
    void keepPinsOutOfPath();                     // was nach Umschalten oder Laden von selbst klingt, ist nicht gespielt
    Sequencer::Clock clock();                     // Takt der DAW, sonst das eigene Tempo

    // Vor apvts: die Settings laden die Sprache, in der die Parameter benannt werden.
    juce::SharedResourcePointer<Settings> settings;

public:
    juce::AudioProcessorValueTreeState apvts;

private:
    mutable juce::CriticalSection stateLock;   // schützt alle Zustände, die kein Parameter sind
    theory::Scale customScale { i18n::tr ("scale.newName"), i18n::tr ("scale.defaultCategory"), 1 };
    std::vector<int> tuning = theory::guitarTunings().front().notes;
    theory::ChordPath path;
    theory::PathInput pathInput;
    int step = -1;
    std::atomic<bool> pinsSend { true };

    std::array<NoteSet, 3> holding;            // Audio-Thread: welche Noten Klicks, Fixierungen und Sequencer gerade halten

    std::array<std::atomic<int>, 64> recentNotes {};
    std::atomic<unsigned> recentCount { 0 };
    std::atomic<unsigned> playedCount { 0 };   // Anschläge aus Klicks und MIDI-Eingang, ohne den Sequencer (für den Akkordpfad)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzProcessor)
};

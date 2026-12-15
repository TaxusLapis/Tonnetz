#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Settings.h"
#include "Theory.h"

// 1 nur im Mac-Ziel "Tonnetz MIDI FX" für den MIDI-FX-Slot von Logic Pro: reiner MIDI-Effekt ohne Audio-Kanäle.
#ifndef TONNETZ_MIDI_FX
 #define TONNETZ_MIDI_FX 0
#endif

// Der "Audio-Teil" des Plugins: läuft im Audio-Thread der DAW.
// Er mischt die Klicks und die fixierten Töne aus der Oberfläche in den MIDI-Strom, reicht eingehendes MIDI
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

    // Akkordpfad: die zuletzt neu erklungenen Dreiklänge mit ihrer Stelle im Tonnetz. Er bleibt beim
    // Tonartwechsel erhalten und reist im Projekt mit. Die Oberfläche meldet 30-mal pro Sekunde, was klingt.
    std::vector<theory::PathChord> chordPath() const;
    bool updateChordPath (const std::vector<theory::Triad>& sounding, const std::vector<theory::PathChord>& pressed);
    void clearChordPath();

    // Fixieren: Einträge aus 1–3 Noten (Knoten, Kante, Dreieck, Taste, Bundstelle) in der Reihenfolge des Fixierens.
    // "MIDI senden": alle fixierten Noten klingen, bis sie gelöst werden.
    // "Einprogrammieren": Fixieren ist still; ◀ ▶ spielen die Einträge nacheinander, jeder klingt bis zum nächsten Schritt.
    static constexpr size_t maxPins = 16;
    std::vector<std::vector<int>> pins() const;
    bool pinsSendMidi() const;
    int pinStep() const;                        // Eintrag, der gerade schrittweise klingt; -1 = keiner
    void togglePin (std::vector<int> notes);    // gibt es genau diesen Eintrag schon, wird er gelöst
    void removePin (int index);
    void clearPins();
    void setPinsSendMidi (bool);
    void stepPins (int delta);                  // ◀ -1, ▶ +1, im Kreis
    void playPinStep (int index);
    void stopPins();

    // Wie oft jede Tonklasse unter den letzten 64 Note-Ons vorkam (für "Tonart erkennen").
    std::array<float, 12> recentHistogram() const;

    juce::MidiKeyboardState clickState;   // Klicks in Tonnetz, Klaviatur und Griffbrett
    juce::MidiKeyboardState pinState;     // fixierte Noten, die gerade klingen
    juce::MidiKeyboardState inputState;   // eingehendes MIDI, nur zur Anzeige

private:
    void setParam (const char* id, int value);
    void syncPinSound (bool notifyHost = true);   // pinState an Fixierungen, Modus und Schritt angleichen

    // Vor apvts: die Settings laden die Sprache, in der die Parameter benannt werden.
    juce::SharedResourcePointer<Settings> settings;

public:
    juce::AudioProcessorValueTreeState apvts;

private:
    mutable juce::CriticalSection stateLock;   // schützt alle Zustände, die kein Parameter sind
    theory::Scale customScale { i18n::tr ("scale.newName"), i18n::tr ("scale.defaultCategory"), 1 };
    std::vector<int> tuning = theory::guitarTunings().front().notes;
    theory::ChordPath path;
    std::vector<std::vector<int>> pinList;
    bool pinsSend = true;
    int step = -1;

    std::array<bool, 128> emitted {};          // Audio-Thread: welche Noten aus Klicks und Fixierungen gerade an sind

    std::array<std::atomic<int>, 64> recentNotes {};
    std::atomic<unsigned> recentCount { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzProcessor)
};

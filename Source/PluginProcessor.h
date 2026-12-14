#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Theory.h"

// 1 nur im Mac-Ziel "Tonnetz MIDI FX" für den MIDI-FX-Slot von Logic Pro: reiner MIDI-Effekt ohne Audio-Kanäle.
#ifndef TONNETZ_MIDI_FX
 #define TONNETZ_MIDI_FX 0
#endif

// Der "Audio-Teil" des Plugins: läuft im Audio-Thread der DAW.
// Er mischt die Klicks aus der Oberfläche in den MIDI-Strom, reicht eingehendes MIDI durch,
// hält die Parameter und speichert alles im Projekt.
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

    // Wie oft jede Tonklasse unter den letzten 64 Note-Ons vorkam (für "Tonart erkennen").
    std::array<float, 12> recentHistogram() const;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState clickState;   // Klicks in Tonnetz und Klaviatur
    juce::MidiKeyboardState inputState;   // eingehendes MIDI, nur zur Anzeige

private:
    void setParam (const char* id, int value);

    mutable juce::CriticalSection stateLock;   // schützt die beiden Zustände, die kein Parameter sind
    theory::Scale customScale { "Neue Skala", "Eigene", 1 };
    std::vector<int> tuning = theory::guitarTunings().front().notes;

    std::array<std::atomic<int>, 64> recentNotes {};
    std::atomic<unsigned> recentCount { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzProcessor)
};

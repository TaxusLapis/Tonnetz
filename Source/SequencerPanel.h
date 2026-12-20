#pragma once

#include "PluginProcessor.h"
#include "ViewState.h"

// Der Sequencer unter dem Tonnetz, sichtbar im Modus "Einprogrammieren": oben Wiedergabe, Aufnahme, Schrittlänge
// und Takt, darunter die Schritte als Felder. Klick auf ein Feld markiert den Schritt (die nächste Eingabe landet
// dort) und spielt ihn, solange die Maustaste gedrückt ist; Rechtsklick entfernt ihn. "+" hängt neue Schritte an.
// Der Farbstreifen im Feld zeigt die Töne in ihren Farben und ist umso länger, je länger der Schritt dauert.
class SequencerPanel final : public juce::Component, public juce::TooltipClient
{
public:
    SequencerPanel (TonnetzProcessor&, const ViewState&);

    juce::PopupMenu restMenu();   // Längen für eine neue Pause; eigens, damit die Tests sie ohne Fenster wählen können
    void refresh();      // Knöpfe und Felder an den aktuellen Zustand anpassen
    void applyTexts();   // Texte in der aktiven Sprache
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { setHovered (cellAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override { setHovered (-1); }
    juce::String getTooltip() override;   // nennt den Schritt unter der Maus mit allen Tönen

    static int heightFor (int steps) { return controlsHeight + (cellCount (steps) > columns ? 2 : 1) * rowHeight + 4; }
    juce::Rectangle<float> cellBounds (int index) const;   // index == Zahl der Schritte: das Feld "+"

private:
    static constexpr int columns = 16, controlsHeight = 36, rowHeight = 36;
    static int cellCount (int steps) { return juce::jmin (Sequencer::maxSteps, steps + 1); }
    int cellAt (juce::Point<float>) const;   // -1 = daneben
    void setHovered (int cell);
    juce::String nameOf (int step) const;

    TonnetzProcessor& proc;
    const ViewState& view;
    const bool standalone;   // keine DAW, die den Takt vorgibt: eigenes Tempo statt "Mit DAW"
    bool auditioning = false;
    int hovered = -1;

    juce::Label title, lengthLabel;
    juce::TextButton startButton, stopButton, recordButton, previousButton, nextButton, restButton, removeButton;
    juce::ComboBox lengthBox;
    juce::ToggleButton clicksButton, syncButton;
    juce::Slider tempoSlider;
    juce::AudioProcessorValueTreeState::ButtonAttachment clicksAttachment, syncAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment tempoAttachment;
};

#pragma once

#include "PluginProcessor.h"
#include "Settings.h"
#include "ViewState.h"

// Schematisches Gitarrengriffbrett mit Bünden 0–15. Jede Bundstelle zeigt und spielt ihre genaue Tonhöhe;
// Klick spielt, solange die Maustaste gedrückt ist, Ziehen spielt ein Glissando (wie Tonnetz und Klaviatur).
// Rechtsklick oder Umschalt+Klick fixiert die Bundstelle (onPin), ein normaler Klick meldet sie zusätzlich (onPlay).
class FretboardComponent final : public juce::Component
{
public:
    static constexpr int frets = 15;

    FretboardComponent (juce::MidiKeyboardState& clicks, const ViewState&);
    ~FretboardComponent() override;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    int hoveredPc() const;
    void setVelocity (int v) { velocity = v; }
    void applyTexts();

    std::function<void (std::vector<int> notes)> onPin, onPlay;

    // Mitte einer Bundstelle (Saite 0 = tiefste). Zeichnen und Klicken rechnen beide hiermit,
    // darum passen sie in jeder Ausrichtung zusammen.
    juce::Point<float> centreOf (int string, int fret) const;

private:
    struct Spot
    {
        int string = -1, fret = -1;
        bool operator== (const Spot&) const = default;
    };

    juce::Rectangle<float> boardArea() const;   // Leersaiten-Spalte, Sattel und Bünde, ohne Beschriftung
    float cellWidth() const;
    float rowHeight() const;
    float xAt (float units) const;              // Abstand vom Sattelende in Bundbreiten -> x, gespiegelt für Linkshänder
    Spot spotAt (juce::Point<float>) const;
    std::optional<int> noteAt (Spot) const;     // nichts, wenn die Stelle nicht existiert oder über MIDI 127 liegt
    void press (Spot);
    void releaseAll();

    juce::MidiKeyboardState& clicks;
    const ViewState& view;
    int velocity = 100, heldNote = -1;
    Spot hover, pressed;
    bool pinning = false;   // die Maustaste fixiert gerade, statt zu spielen
};

// Aufklappbarer Bereich: Bedienzeile (Stimmung, Ausrichtung) über dem Griffbrett.
class FretboardPanel final : public juce::Component
{
public:
    FretboardPanel (TonnetzProcessor&, Settings&, const ViewState&);

    void refresh();      // Stimmungsliste, Stimmungsfeld und Ausrichtung an den aktuellen Zustand anpassen
    void applyTexts();   // Texte in der aktiven Sprache
    void paint (juce::Graphics&) override;
    void resized() override;

    static int heightFor (int strings, int rowHeight) { return 40 + juce::jmax (4, strings) * rowHeight + 22; }

    FretboardComponent board;

private:
    std::optional<std::vector<int>> checkTuning();
    void setLayout (bool lowStringTop, bool leftHanded);

    TonnetzProcessor& proc;
    Settings& settings;
    const ViewState& view;

    juce::Label title, tuningLabel;
    juce::ComboBox presetBox, orientationBox;
    juce::TextEditor tuningField;
    juce::ToggleButton leftHandedButton;
};

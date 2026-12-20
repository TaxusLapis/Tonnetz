#pragma once

#include "ViewState.h"
#include <juce_audio_utils/juce_audio_utils.h>

// Das Tonnetz: Dreiecksgitter aus Quinten (waagerecht), großen Terzen (nach rechts oben) und kleinen
// Terzen (nach rechts unten). Jedes Dreieck ist ein Dur- oder Moll-Dreiklang. Knoten, Kanten und
// Dreiecke sind klickbar und spielen über clickState, solange die Maustaste gedrückt ist.
// Rechtsklick oder Umschalt+Klick fixiert Knoten, Kante oder Dreieck (onPin), statt zu spielen. Der Akkordpfad kommt
// nummeriert aus dem ViewState und liegt immer an der Stelle, an der seine Akkorde in der aktuellen Tonart stehen.
class TonnetzComponent final : public juce::Component
{
public:
    TonnetzComponent (juce::MidiKeyboardState& clicks, const ViewState&);
    ~TonnetzComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    int hoveredPc() const;
    void setVelocity (int v) { velocity = v; }
    void applyTexts();
    std::vector<theory::PathChord> pressedChords() const;   // was gedrückt ist, absolut im Gitter (für den Pfad)

    std::function<void (std::vector<int> notes)> onPin;     // Rechtsklick/Umschalt+Klick auf Knoten, Kante oder Dreieck
    std::function<void (std::vector<int> notes)> onPlay;    // normaler Klick; Ziehen spielt nur und meldet nichts

private:
    struct Node                     // a = Quintschritte, b = Schritte nach rechts oben (große Terz) vom Mittelknoten
    {
        int a, b;
        juce::Point<float> pos;
    };
    struct Triangle
    {
        std::array<int, 3> corners;  // Index der Ecken; corners[0] ist der Grundton des Dreiklangs
        bool minor;
    };
    struct Target                    // was unter der Maus liegt: 1 Knoten, 2 (Kante) oder 3 (Dreieck)
    {
        std::vector<int> nodes;
        bool operator== (const Target&) const = default;
    };

    int pcOf (const Node& n) const { return theory::pc (view.root + 7 * n.a + 4 * n.b); }
    int noteOf (const Node&) const;
    theory::Triad triadOf (const Triangle& t) const { return { pcOf (nodes[(size_t) t.corners[0]]), t.minor }; }
    juce::Path shapeOf (const Triangle&) const;
    juce::Point<float> centreOf (const Triangle&) const;
    juce::Point<float> pathPoint (const theory::PathChord&) const;   // Lage der Pfadnummer
    int keyOf (int pitchClass, int note) const;           // Vergleichswert für Fixierungen: Tonhöhe oder Tonklasse
    void paintPath (juce::Graphics&);
    void paintPins (juce::Graphics&);
    Target targetAt (juce::Point<float>) const;
    void press (const Target&);
    void releaseAll();

    juce::MidiKeyboardState& clicks;
    const ViewState& view;

    std::vector<Node> nodes;
    std::vector<std::array<int, 2>> edges;
    std::vector<Triangle> triangles;
    float spacing = 60.0f;
    juce::Point<float> origin;    // Mittelknoten = Grundton
    int velocity = 100;

    Target hover, pressed;
    std::vector<int> heldNotes;
    bool pinning = false;         // die Maustaste fixiert gerade, statt zu spielen
};

#pragma once

#include "ViewState.h"
#include <juce_audio_utils/juce_audio_utils.h>

// JUCEs fertige, klickbare Klaviatur, erweitert um Tonfarben, Notennamen, Skalen-Abdunklung
// und Hover-Hervorhebung. Klicks gehen in denselben clickState wie die Tonnetz-Klicks;
// Rechtsklick oder Umschalt+Klick fixiert die Taste (onPin), ein normaler Klick meldet sie zusätzlich (onPlay).
class KeyboardComponent final : public juce::MidiKeyboardComponent
{
public:
    KeyboardComponent (juce::MidiKeyboardState&, const ViewState&);

    void setOctave (int abletonOctave);   // tiefste sichtbare Oktave (C2 = 2); sichtbar sind immer 3 Oktaven
    int getOctave() const { return octave; }
    int hoveredNote() const { return hoverNote; }
    void applyTexts();

    std::function<void (std::vector<int> notes)> onPin, onPlay;

    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    // Rechtsklick oder Umschalt+Klick: fixieren statt spielen (false = JUCE spielt die Taste nicht)
    bool mouseDownOnKey (int note, const juce::MouseEvent&) override;
    bool mouseDraggedToKey (int note, const juce::MouseEvent&) override;
    void mouseUpOnKey (int note, const juce::MouseEvent&) override;

private:
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour noteFillColour) override;
    void drawKey (int note, juce::Graphics&, juce::Rectangle<float> area, bool black);

    const ViewState& view;
    int octave = 2, hoverNote = -1;
    bool pinning = false;   // die Maustaste fixiert gerade, statt zu spielen
};

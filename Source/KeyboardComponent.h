#pragma once

#include "ViewState.h"
#include <juce_audio_utils/juce_audio_utils.h>

// JUCEs fertige, klickbare Klaviatur, erweitert um Tonfarben, Notennamen, Skalen-Abdunklung
// und Hover-Hervorhebung. Klicks gehen in denselben clickState wie die Tonnetz-Klicks.
class KeyboardComponent final : public juce::MidiKeyboardComponent
{
public:
    KeyboardComponent (juce::MidiKeyboardState&, const ViewState&);

    void setOctave (int abletonOctave);   // tiefste sichtbare Oktave (C2 = 2); sichtbar sind immer 3 Oktaven
    int getOctave() const { return octave; }
    int hoveredNote() const { return hoverNote; }

    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver,
                        juce::Colour noteFillColour) override;
    void drawKey (int note, juce::Graphics&, juce::Rectangle<float> area, bool black);

    const ViewState& view;
    int octave = 2, hoverNote = -1;
};

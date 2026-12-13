#pragma once

#include "FretboardComponent.h"
#include "KeyboardComponent.h"
#include "PluginProcessor.h"
#include "ScaleDesigner.h"
#include "ScaleLibrary.h"
#include "Settings.h"
#include "TonnetzComponent.h"
#include "ViewState.h"

// Das Plugin-Fenster: Kopfleiste (Tonart, Skala, Erkennen, Designer, Griffbrett), aufklappbarer Designer,
// Tonnetz, aufklappbares Griffbrett, Bedienleiste (Oktave, Modus, Velocity, Namen, Farben, Pfad) und Klaviatur.
class TonnetzEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TonnetzEditor (TonnetzProcessor&);
    ~TonnetzEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void refreshView();   // Zustand einlesen, bei Änderung neu zeichnen (läuft 30-mal pro Sekunde)
    void setDesignerOpen (bool);
    void setFretboardOpen (bool);

private:
    void timerCallback() override { refreshView(); }
    void rebuildScaleBox();
    void syncScaleBox();
    void selectScale (int libraryIndex);
    void stepScale (int delta);
    void detectKey();
    void showColours();
    void updateRootNames();
    void updateKeyboardLabel();

    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    TonnetzProcessor& proc;
    juce::SharedResourcePointer<Settings> settings;
    ScaleLibrary library;
    ViewState view;

    TonnetzComponent tonnetz;
    KeyboardComponent keyboard;
    ScaleDesigner designer;
    FretboardPanel fretboard;

    juce::Label keyLabel, infoLabel, octaveLabel, velocityLabel, keyboardLabel;
    juce::ComboBox rootBox, scaleBox, modeBox, namesBox;
    juce::TextButton prevScale, nextScale, detectButton, designerButton, fretboardButton, coloursButton, clearPathButton, keyboardDown, keyboardUp;
    juce::Slider octaveSlider, velocitySlider;
    juce::TooltipWindow tooltips { this, 600 };

    std::unique_ptr<ComboAttachment> rootAttachment, modeAttachment, namesAttachment;
    std::unique_ptr<SliderAttachment> octaveAttachment, velocityAttachment;

    juce::Rectangle<int> headerBounds, stripBounds;
    bool designerOpen = false, fretboardOpen = false;
};

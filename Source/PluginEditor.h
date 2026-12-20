#pragma once

#include "ChipRow.h"
#include "FretboardComponent.h"
#include "KeyboardComponent.h"
#include "PluginProcessor.h"
#include "ScaleDesigner.h"
#include "ScaleLibrary.h"
#include "SequencerPanel.h"
#include "Settings.h"
#include "TonnetzComponent.h"
#include "ViewState.h"

// Das Plugin-Fenster: Kopfleiste (Tonart, Skala, Erkennen, Designer, Griffbrett), aufklappbarer Designer,
// Tonnetz, Pfad-und-Fixieren-Leiste, Sequencer (Modus "Einprogrammieren"), aufklappbares Griffbrett, Bedienleiste (Oktave, Modus, Velocity, Namen,
// Einstellungen) und Klaviatur.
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
    void applyTexts();   // alle Texte in der aktiven Sprache; läuft nach jedem Sprachwechsel
    void updateSequences();
    void rebuildScaleBox();
    void syncScaleBox();
    void selectScale (int libraryIndex);
    void stepScale (int delta);
    void detectKey();
    void showSettings();
    void updateRootNames();
    void updateKeyboardLabel();
    void keepTonnetzVisible (bool closeDesigner);   // sind Designer und Griffbrett offen und ist es zu eng: einen schließen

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
    SequencerPanel sequencerPanel;

    juce::Label keyLabel, infoLabel, octaveLabel, velocityLabel, keyboardLabel;
    juce::ComboBox rootBox, scaleBox, modeBox, namesBox, pinModeBox;
    juce::TextButton prevScale, nextScale, detectButton, designerButton, fretboardButton, settingsButton, keyboardDown, keyboardUp;
    bool layoutPending = false;   // neu anordnen, sobald keine Maustaste mehr gedrückt ist
    juce::TextButton clearPathButton, undoButton, clearPinsButton;
    ChipRow pathRow, pinRow;
    juce::Slider octaveSlider, velocitySlider;
    juce::TooltipWindow tooltips { this, 600 };

    std::unique_ptr<ComboAttachment> rootAttachment, modeAttachment, namesAttachment;
    std::unique_ptr<SliderAttachment> octaveAttachment, velocityAttachment;

    juce::Rectangle<int> headerBounds, stripBounds, sequenceBounds;
    bool designerOpen = false, fretboardOpen = false;
    int languageVersion = -1;
};

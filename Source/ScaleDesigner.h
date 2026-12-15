#pragma once

#include "PluginProcessor.h"
#include "ScaleLibrary.h"
#include "ViewState.h"

// Tonleiter-Designer: 12 Ton-Schalter, Formelfeld und Preset-Funktionen wie bei einem Synthesizer.
// Jede Änderung wird sofort zur aktuellen Skala (Live-Vorschau in Tonnetz und Klaviatur).
// Werks-Skalen bleiben unangetastet: wer sie ändert, bearbeitet eine ungespeicherte Kopie.
class ScaleDesigner final : public juce::Component
{
public:
    ScaleDesigner (TonnetzProcessor&, ScaleLibrary&, const ViewState&, std::function<void()> libraryChanged);

    void refresh();                    // Schalter, Formel und Namen an die aktuelle Skala anpassen
    void applyTexts();                 // Texte in der aktiven Sprache
    // Werks-Skalen sind nie "ungespeichert", auch wenn die DAW per Automation auf eine umschaltet
    bool isModified() const { return modified && ! proc.currentScale().isFactory(); }
    void setModified (bool);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void applyMask (theory::PcMask);
    std::optional<theory::PcMask> checkFormula();
    void newScale();
    void save();
    void saveAs();
    void rename();
    void remove();
    void store (const theory::Scale&);

    void openDialog (juce::AlertWindow*, std::function<void (int)> onResult);
    void askNameAndCategory (const juce::String& title, const theory::Scale& preset,
                             std::function<void (juce::String name, juce::String category)> onOk);
    void confirm (const juce::String& title, const juce::String& message, const juce::String& okText, std::function<void()> onOk);
    void showError (const juce::String& message);

    TonnetzProcessor& proc;
    ScaleLibrary& library;
    const ViewState& view;
    std::function<void()> libraryChanged;
    bool modified = false;

    juce::Label title, formulaLabel, nameLabel;
    std::array<juce::TextButton, 12> degrees;
    juce::TextEditor formula;
    juce::TextButton newButton, saveButton, saveAsButton, renameButton, deleteButton;
};

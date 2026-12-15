#include "ScaleDesigner.h"
#include "Strings.h"

using i18n::tr;
using theory::utf8;

ScaleDesigner::ScaleDesigner (TonnetzProcessor& p, ScaleLibrary& l, const ViewState& v, std::function<void()> changed)
    : proc (p), library (l), view (v), libraryChanged (std::move (changed))
{
    title.setFont (juce::FontOptions (15.0f).withStyle ("Bold"));
    nameLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.8f));
    nameLabel.setMinimumHorizontalScale (0.8f);

    for (int d = 0; d < 12; ++d)
    {
        auto& b = degrees[(size_t) d];
        if (d > 0)   // der Grundton bleibt immer an
            b.onClick = [this, d] { applyMask (proc.currentScale().mask ^ (1 << d)); };
        addAndMakeVisible (b);
    }

    formula.onTextChange = [this] { checkFormula(); };
    formula.onReturnKey = [this]
    {
        if (const auto mask = checkFormula(); mask && *mask != proc.currentScale().mask)
            applyMask (*mask);
    };
    formula.onFocusLost = [this]
    {
        if (checkFormula())
            formula.onReturnKey();
        else
            refresh();   // ungültige Eingabe verwerfen
    };

    newButton.onClick = [this] { newScale(); };
    saveButton.onClick = [this] { save(); };
    saveAsButton.onClick = [this] { saveAs(); };
    renameButton.onClick = [this] { rename(); };
    deleteButton.onClick = [this] { remove(); };

    for (auto* c : std::initializer_list<juce::Component*> { &title, &formulaLabel, &nameLabel, &formula, &newButton,
                                                            &saveButton, &saveAsButton, &renameButton, &deleteButton })
        addAndMakeVisible (c);
    applyTexts();
}

void ScaleDesigner::applyTexts()
{
    title.setText (tr ("designer.title"), juce::dontSendNotification);
    formulaLabel.setText (tr ("designer.formula"), juce::dontSendNotification);
    nameLabel.setTooltip (tr ("designer.factoryTip"));
    for (int d = 0; d < 12; ++d)
        degrees[(size_t) d].setTooltip (d == 0 ? tr ("designer.rootTip") : tr ("designer.degreeTip", { { "n", juce::String (d) } }));
    formula.setTextToShowWhenEmpty (tr ("designer.formulaHint"), juce::Colours::grey);
    formula.setTooltip (tr ("designer.formulaTip"));
    newButton.setButtonText (tr ("designer.new"));
    saveButton.setButtonText (tr ("designer.save"));
    saveAsButton.setButtonText (tr ("designer.saveAs"));
    renameButton.setButtonText (tr ("designer.rename"));
    deleteButton.setButtonText (tr ("designer.delete"));
    refresh();
}

void ScaleDesigner::setModified (bool m)
{
    modified = m;
    refresh();
}

void ScaleDesigner::refresh()
{
    const auto s = proc.currentScale();
    for (int d = 0; d < 12; ++d)
    {
        auto& b = degrees[(size_t) d];
        const int p = theory::pc (view.root + d);
        b.setButtonText (theory::noteName (p, view.spelling, view.german));
        b.setToggleState (theory::has (s.mask, d), juce::dontSendNotification);
        b.setColour (juce::TextButton::buttonOnColourId, pcColour (p));
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    }

    if (! formula.hasKeyboardFocus (true))
    {
        formula.setText (theory::formatSteps (s.mask), false);
        checkFormula();
    }

    auto text = i18n::scaleCategory (s.category) + " / " + s.name;
    if (s.isFactory())
        text << utf8 ("  · ") << tr ("designer.readOnly");
    if (isModified())
        text << utf8 ("   ● ") << tr ("designer.unsaved");
    nameLabel.setText (text, juce::dontSendNotification);

    const bool saved = ! s.isFactory() && library.indexOf (s) >= 0;
    renameButton.setEnabled (saved);
    deleteButton.setEnabled (saved);
}

std::optional<theory::PcMask> ScaleDesigner::checkFormula()
{
    const auto mask = theory::parseFormula (formula.getText());
    const auto outline = mask ? juce::Colour (0xff4a4f59) : juce::Colours::red;   // ungültig = rot, wird nicht übernommen
    formula.setColour (juce::TextEditor::outlineColourId, outline);
    formula.setColour (juce::TextEditor::focusedOutlineColourId, mask ? juce::Colour (0xff2ec4ff) : juce::Colours::red);
    formula.repaint();
    return mask;
}

void ScaleDesigner::applyMask (theory::PcMask mask)
{
    auto s = proc.currentScale();
    if (s.isFactory())
    {
        s.name = s.name + " (" + tr ("designer.edited") + ")";
        s.category = tr ("scale.defaultCategory");
        s.factoryIndex = -1;
    }
    s.mask = mask | 1;
    modified = true;
    proc.setScale (s);
    refresh();
}

void ScaleDesigner::newScale()
{
    proc.setScale ({ tr ("scale.newName"), tr ("scale.defaultCategory"), 1 });
    modified = true;
    refresh();
}

void ScaleDesigner::save()
{
    const auto s = proc.currentScale();
    if (! s.isFactory() && library.indexOf (s) >= 0)
        store (s);      // schon in der Bibliothek: Datei überschreiben
    else
        saveAs();       // Werks-Skala oder noch nie gespeichert: nach Name und Kategorie fragen
}

void ScaleDesigner::saveAs()
{
    auto preset = proc.currentScale();
    if (preset.isFactory())
        preset.category = tr ("scale.defaultCategory");

    askNameAndCategory (tr ("designer.saveAsTitle"), preset, [this] (juce::String name, juce::String category)
    {
        auto s = proc.currentScale();
        s.name = name;
        s.category = category;
        s.factoryIndex = -1;

        if (library.contains (category, name))
            confirm (tr ("designer.overwriteTitle"),
                     tr ("designer.overwriteMessage", { { "name", name }, { "category", category } }),
                     tr ("designer.overwrite"), [this, s] { store (s); });
        else
            store (s);
    });
}

void ScaleDesigner::store (const theory::Scale& s)
{
    if (const auto result = library.save (s); result.failed())
    {
        showError (result.getErrorMessage());
        return;
    }
    proc.setScale (s);
    modified = false;
    libraryChanged();
    refresh();
}

void ScaleDesigner::rename()
{
    const auto old = proc.currentScale();
    askNameAndCategory (tr ("designer.renameTitle"), old, [this, old] (juce::String name, juce::String category)
    {
        if (const auto result = library.rename (old, name, category); result.failed())
        {
            showError (result.getErrorMessage());
            return;
        }
        auto s = proc.currentScale();
        s.name = name;
        s.category = category;
        proc.setScale (s);
        libraryChanged();
        refresh();
    });
}

void ScaleDesigner::remove()
{
    const auto s = proc.currentScale();
    confirm (tr ("designer.deleteTitle"), tr ("designer.deleteMessage", { { "name", s.name } }), tr ("designer.delete"), [this, s]
    {
        if (const auto result = library.remove (s); result.failed())
        {
            showError (result.getErrorMessage());
            return;
        }
        modified = true;
        libraryChanged();
        refresh();
    });
}

void ScaleDesigner::openDialog (juce::AlertWindow* window, std::function<void (int)> onResult)
{
    // Als Teil des Plugin-Fensters statt als eigenes Fenster: so verschwindet der Dialog nie hinter der DAW.
    if (auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>())
    {
        editor->addAndMakeVisible (window);
        window->setCentrePosition (editor->getLocalBounds().getCentre());
    }

    juce::Component::SafePointer<ScaleDesigner> safe (this);
    window->enterModalState (true, juce::ModalCallbackFunction::create ([safe, onResult] (int result)
    {
        if (safe != nullptr)   // Plugin-Fenster könnte inzwischen geschlossen worden sein
            onResult (result);
    }), true);
}

void ScaleDesigner::askNameAndCategory (const juce::String& titleText, const theory::Scale& preset,
                                        std::function<void (juce::String, juce::String)> onOk)
{
    auto* window = new juce::AlertWindow (titleText, tr ("designer.askNameCategory"), juce::MessageBoxIconType::NoIcon);
    window->addTextEditor ("name", preset.name, tr ("designer.name"));
    window->addTextEditor ("category", preset.category, tr ("designer.category"));
    window->addButton (tr ("dialog.ok"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton (tr ("dialog.cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    openDialog (window, [window, onOk] (int result)
    {
        if (result == 1)   // das Fenster wird erst nach diesem Aufruf gelöscht
            onOk (window->getTextEditorContents ("name").trim(), window->getTextEditorContents ("category").trim());
    });
}

void ScaleDesigner::confirm (const juce::String& titleText, const juce::String& message, const juce::String& okText,
                             std::function<void()> onOk)
{
    auto* window = new juce::AlertWindow (titleText, message, juce::MessageBoxIconType::QuestionIcon);
    window->addButton (okText, 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton (tr ("dialog.cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    openDialog (window, [onOk] (int result)
    {
        if (result == 1)
            onOk();
    });
}

void ScaleDesigner::showError (const juce::String& message)
{
    auto* window = new juce::AlertWindow (tr ("designer.notSaved"), message, juce::MessageBoxIconType::WarningIcon);
    window->addButton (tr ("dialog.ok"), 0, juce::KeyPress (juce::KeyPress::returnKey));
    openDialog (window, [] (int) {});
}

void ScaleDesigner::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff20232a));
    g.setColour (juce::Colour (0xff2ec4ff).withAlpha (0.5f));
    g.fillRect (getLocalBounds().removeFromBottom (2));
}

void ScaleDesigner::resized()
{
    auto r = getLocalBounds().reduced (8, 6);

    // Zeile 1: Titel, 12 Ton-Schalter, Formel. Zeile 2: Kategorie/Name, Preset-Knöpfe rechts.
    auto row1 = r.removeFromTop (30);
    title.setBounds (row1.removeFromLeft (150));
    for (auto& b : degrees)
        b.setBounds (row1.removeFromLeft (46).reduced (2, 0));
    row1.removeFromLeft (10);
    formulaLabel.setBounds (row1.removeFromLeft (52));
    formula.setBounds (row1);

    r.removeFromTop (6);
    auto row2 = r.removeFromTop (30);
    deleteButton.setBounds (row2.removeFromRight (90).reduced (2, 0));
    renameButton.setBounds (row2.removeFromRight (125).reduced (2, 0));
    saveAsButton.setBounds (row2.removeFromRight (140).reduced (2, 0));
    saveButton.setBounds (row2.removeFromRight (100).reduced (2, 0));
    newButton.setBounds (row2.removeFromRight (70).reduced (2, 0));
    nameLabel.setBounds (row2);
}

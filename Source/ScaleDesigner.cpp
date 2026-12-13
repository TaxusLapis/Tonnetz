#include "ScaleDesigner.h"

using theory::utf8;

ScaleDesigner::ScaleDesigner (TonnetzProcessor& p, ScaleLibrary& l, const ViewState& v, std::function<void()> changed)
    : proc (p), library (l), view (v), libraryChanged (std::move (changed))
{
    title.setText ("Tonleiter-Designer", juce::dontSendNotification);
    title.setFont (juce::FontOptions (15.0f).withStyle ("Bold"));
    formulaLabel.setText ("Formel", juce::dontSendNotification);
    nameLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.8f));
    nameLabel.setMinimumHorizontalScale (0.8f);
    nameLabel.setTooltip (utf8 ("Werks-Skalen sind schreibgeschützt: Änderungen erzeugen eine ungespeicherte Kopie."));

    for (int d = 0; d < 12; ++d)
    {
        auto& b = degrees[(size_t) d];
        b.setTooltip (d == 0 ? utf8 ("Grundton – immer Teil der Skala")
                             : utf8 ("Ton ") + juce::String (d) + utf8 (" Halbtöne über dem Grundton an/aus"));
        if (d > 0)   // der Grundton bleibt immer an
            b.onClick = [this, d] { applyMask (proc.currentScale().mask ^ (1 << d)); };
        addAndMakeVisible (b);
    }

    formula.setTextToShowWhenEmpty ("z. B. 2-1-2-2-1-3-1", juce::Colours::grey);
    formula.setTooltip (utf8 ("Halbtonschritte (2-1-2-2-1-3-1) oder Stufen ab 0 (0 2 3 5 7 8 11), Eingabetaste übernimmt"));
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

    newButton.setButtonText ("Neu");
    saveButton.setButtonText ("Speichern");
    saveAsButton.setButtonText (utf8 ("Speichern unter…"));
    renameButton.setButtonText (utf8 ("Umbenennen…"));
    deleteButton.setButtonText (utf8 ("Löschen"));
    newButton.onClick = [this] { newScale(); };
    saveButton.onClick = [this] { save(); };
    saveAsButton.onClick = [this] { saveAs(); };
    renameButton.onClick = [this] { rename(); };
    deleteButton.onClick = [this] { remove(); };

    for (auto* c : std::initializer_list<juce::Component*> { &title, &formulaLabel, &nameLabel, &formula, &newButton,
                                                            &saveButton, &saveAsButton, &renameButton, &deleteButton })
        addAndMakeVisible (c);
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

    auto text = s.category + " / " + s.name;
    if (s.isFactory())
        text << utf8 ("  · schreibgeschützt");
    if (isModified())
        text << utf8 ("   ● ungespeichert");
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
        s.name = s.name + utf8 (" (bearbeitet)");
        s.category = "Eigene";
        s.factoryIndex = -1;
    }
    s.mask = mask | 1;
    modified = true;
    proc.setScale (s);
    refresh();
}

void ScaleDesigner::newScale()
{
    proc.setScale ({ "Neue Skala", "Eigene", 1 });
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
        preset.category = "Eigene";

    askNameAndCategory (utf8 ("Skala speichern unter"), preset, [this] (juce::String name, juce::String category)
    {
        auto s = proc.currentScale();
        s.name = name;
        s.category = category;
        s.factoryIndex = -1;

        if (library.contains (category, name))
            confirm (utf8 ("Überschreiben?"),
                     utf8 ("„") + name + utf8 ("“ gibt es in der Kategorie „") + category + utf8 ("“ schon. Überschreiben?"),
                     utf8 ("Überschreiben"), [this, s] { store (s); });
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
    askNameAndCategory (utf8 ("Skala umbenennen"), old, [this, old] (juce::String name, juce::String category)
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
    confirm (utf8 ("Skala löschen"),
             utf8 ("„") + s.name + utf8 ("“ wird in den Papierkorb verschoben. Die Töne bleiben als ungespeicherte Skala aktiv."),
             utf8 ("Löschen"), [this, s]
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
    auto* window = new juce::AlertWindow (titleText, "Name und Kategorie der Skala:", juce::MessageBoxIconType::NoIcon);
    window->addTextEditor ("name", preset.name, "Name:");
    window->addTextEditor ("category", preset.category, "Kategorie:");
    window->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Abbrechen", 0, juce::KeyPress (juce::KeyPress::escapeKey));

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
    window->addButton ("Abbrechen", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    openDialog (window, [onOk] (int result)
    {
        if (result == 1)
            onOk();
    });
}

void ScaleDesigner::showError (const juce::String& message)
{
    auto* window = new juce::AlertWindow ("Nicht gespeichert", message, juce::MessageBoxIconType::WarningIcon);
    window->addButton ("OK", 0, juce::KeyPress (juce::KeyPress::returnKey));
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

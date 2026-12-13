#include "PluginEditor.h"

using theory::utf8;

namespace
{
const juce::Colour background (0xff16181d), panel (0xff20232a);

// Farbdialog für die vier Zustandsfarben; gilt als persönliche Einstellung in allen Projekten.
class ColourPanel final : public juce::Component, private juce::ChangeListener
{
public:
    explicit ColourPanel (Settings& s) : settings (s)
    {
        const char* const names[4] = { "Geklickt", "MIDI-Eingang", "Akkord", "Pfad" };
        for (int i = 0; i < 4; ++i)
        {
            auto& b = buttons[(size_t) i];
            b.setButtonText (names[i]);
            b.setClickingTogglesState (true);
            b.setRadioGroupId (1);
            b.onClick = [this, i] { select ((size_t) i); };
            addAndMakeVisible (b);
        }
        selector.addChangeListener (this);
        addAndMakeVisible (selector);
        buttons[0].setToggleState (true, juce::dontSendNotification);
        select (0);
        setSize (380, 340);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (6);
        auto row = r.removeFromTop (28);
        const int width = row.getWidth() / 4;
        for (auto& b : buttons)
            b.setBounds (row.removeFromLeft (width).reduced (2, 0));
        r.removeFromTop (6);
        selector.setBounds (r);
    }

private:
    void select (size_t index)
    {
        current = index;
        selector.setCurrentColour (settings.colours[current], juce::dontSendNotification);
        updateButtons();
    }

    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        settings.setColour (current, selector.getCurrentColour());
        updateButtons();
    }

    void updateButtons()
    {
        for (size_t i = 0; i < buttons.size(); ++i)
        {
            buttons[i].setColour (juce::TextButton::buttonColourId, settings.colours[i].withAlpha (0.45f));
            buttons[i].setColour (juce::TextButton::buttonOnColourId, settings.colours[i]);
            buttons[i].setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        }
    }

    Settings& settings;
    std::array<juce::TextButton, 4> buttons;
    juce::ColourSelector selector { juce::ColourSelector::showColourAtTop | juce::ColourSelector::showSliders
                                    | juce::ColourSelector::showColourspace };
    size_t current = 0;
};
} // namespace

TonnetzEditor::TonnetzEditor (TonnetzProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      tonnetz (p.clickState, view),
      keyboard (p.clickState, view),
      designer (p, library, view, [this] { rebuildScaleBox(); }),
      fretboard (p, settings.getObject(), view)
{
    using namespace juce;

    // Kopfleiste
    keyLabel.setText ("Tonart", dontSendNotification);
    for (int i = 0; i < 12; ++i)
        rootBox.addItem (String (i), i + 1);   // die Texte setzt updateRootNames() je nach Notennamen
    rootAttachment = std::make_unique<ComboAttachment> (p.apvts, "root", rootBox);
    rootBox.setTooltip ("Grundton");

    prevScale.setButtonText (utf8 ("◀"));
    nextScale.setButtonText (utf8 ("▶"));
    prevScale.setTooltip ("Vorherige Skala");
    nextScale.setTooltip (utf8 ("Nächste Skala"));
    prevScale.onClick = [this] { stepScale (-1); };
    nextScale.onClick = [this] { stepScale (1); };
    scaleBox.setTooltip ("Skala (Werks-Skalen aus Ableton Live 12 und eigene Skalen)");
    scaleBox.onChange = [this]
    {
        if (const int id = scaleBox.getSelectedId(); id > 0)
            selectScale (id - 1);
    };

    detectButton.setButtonText ("Tonart erkennen");
    detectButton.setTooltip (utf8 ("Schätzt Grundton und Dur/Moll aus den zuletzt gespielten Noten"));
    detectButton.onClick = [this] { detectKey(); };

    designerButton.setButtonText ("Designer");
    designerButton.setTooltip ("Tonleiter-Designer auf- und zuklappen");
    designerButton.setClickingTogglesState (true);
    designerButton.onClick = [this] { setDesignerOpen (designerButton.getToggleState()); };

    fretboardButton.setButtonText ("Griffbrett");
    fretboardButton.setTooltip ("Gitarrengriffbrett auf- und zuklappen");
    fretboardButton.setClickingTogglesState (true);
    fretboardButton.onClick = [this] { setFretboardOpen (fretboardButton.getToggleState()); };

    infoLabel.setJustificationType (Justification::centredRight);
    infoLabel.setColour (Label::textColourId, Colours::white.withAlpha (0.75f));

    // Bedienleiste über der Klaviatur
    octaveLabel.setText ("Oktave", dontSendNotification);
    octaveSlider.setSliderStyle (Slider::IncDecButtons);
    octaveSlider.setTextBoxStyle (Slider::TextBoxLeft, false, 34, 24);
    octaveSlider.setTooltip (utf8 ("Oktave, in der das Tonnetz spielt (C3 = mittleres C, wie in Ableton)"));
    octaveAttachment = std::make_unique<SliderAttachment> (p.apvts, "octave", octaveSlider);

    modeBox.addItemList ({ "Ab Grundton", utf8 ("Echte Tonhöhen") }, 1);
    modeBox.setTooltip (utf8 ("Ab Grundton: jeder Ton erklingt in der Oktave ab dem Grundton.\n"
                              "Echte Tonhöhen: jeder Knoten hat seine eigene Tonhöhe (rechts +7, rechts oben +4, rechts unten +3)."));
    modeAttachment = std::make_unique<ComboAttachment> (p.apvts, "octaveMode", modeBox);

    velocityLabel.setText ("Velocity", dontSendNotification);
    velocitySlider.setSliderStyle (Slider::LinearHorizontal);
    velocitySlider.setTextBoxStyle (Slider::TextBoxRight, false, 36, 24);
    velocitySlider.setTooltip (utf8 ("Anschlagstärke aller Klicks"));
    velocityAttachment = std::make_unique<SliderAttachment> (p.apvts, "velocity", velocitySlider);

    namesBox.addItemList ({ "Deutsch", "Englisch" }, 1);
    namesBox.setTooltip ("Notennamen: Deutsch (H, B, Cis, Es) oder Englisch (B, Bb, C#, Eb)");
    namesAttachment = std::make_unique<ComboAttachment> (p.apvts, "noteNames", namesBox);

    coloursButton.setButtonText (utf8 ("Farben…"));
    coloursButton.setTooltip ("Farben für geklickte Töne, MIDI-Eingang, Akkorde und Pfad");
    coloursButton.onClick = [this] { showColours(); };
    clearPathButton.setButtonText (utf8 ("Pfad löschen"));
    clearPathButton.setTooltip (utf8 ("Akkordpfad im Tonnetz zurücksetzen"));
    clearPathButton.onClick = [this] { tonnetz.clearPath(); };

    keyboardDown.setButtonText (utf8 ("◀"));
    keyboardUp.setButtonText (utf8 ("▶"));
    keyboardDown.setTooltip ("Klaviatur eine Oktave tiefer");
    keyboardUp.setTooltip (utf8 ("Klaviatur eine Oktave höher"));
    keyboardDown.onClick = [this] { keyboard.setOctave (keyboard.getOctave() - 1); updateKeyboardLabel(); };
    keyboardUp.onClick = [this] { keyboard.setOctave (keyboard.getOctave() + 1); updateKeyboardLabel(); };
    keyboardLabel.setJustificationType (Justification::centred);

    for (auto* c : std::initializer_list<Component*> { &tonnetz, &keyboard, &keyLabel, &rootBox, &prevScale, &scaleBox,
                                                       &nextScale, &detectButton, &designerButton, &fretboardButton, &infoLabel, &octaveLabel,
                                                       &octaveSlider, &modeBox, &velocityLabel, &velocitySlider, &namesBox,
                                                       &coloursButton, &clearPathButton, &keyboardDown, &keyboardLabel, &keyboardUp })
        addAndMakeVisible (c);
    addChildComponent (designer);
    addChildComponent (fretboard);

    rebuildScaleBox();

    setResizable (true, true);
    setResizeLimits (900, 630, 1800, 1260);
    getConstrainer()->setFixedAspectRatio (1000.0 / 700.0);
    setSize (1000, 700);

    refreshView();
    startTimerHz (30);
}

TonnetzEditor::~TonnetzEditor()
{
    stopTimer();
}

void TonnetzEditor::refreshView()
{
    ViewState v;
    v.root = proc.root();
    v.scale = proc.currentScale();
    v.scaleAbs = theory::rotate (v.scale.mask, v.root);
    v.spelling = theory::spell (v.root, v.scale.mask);
    v.german = proc.intParam ("noteNames") == 0;
    v.pitchMode = proc.intParam ("octaveMode") == 1;
    v.octave = proc.intParam ("octave");
    v.modified = designer.isModified();
    for (int n = 0; n < 128; ++n)
        v.active[(size_t) n] = proc.clickState.isNoteOnForChannels (0xffff, n) ? 2
                             : proc.inputState.isNoteOnForChannels (0xffff, n) ? 1 : 0;
    v.hoverPc = tonnetz.hoveredPc() >= 0 ? tonnetz.hoveredPc()
              : keyboard.hoveredNote() >= 0 ? theory::pc (keyboard.hoveredNote())
              : fretboard.board.hoveredPc();
    v.colours = settings->colours;
    v.tuning = proc.guitarTuning();
    v.lowStringTop = settings->lowStringTop;
    v.leftHanded = settings->leftHanded;

    const int velocity = proc.intParam ("velocity");
    tonnetz.setVelocity (velocity);
    fretboard.board.setVelocity (velocity);
    keyboard.setVelocity ((float) velocity / 127.0f, false);

    const bool pathChanged = tonnetz.updateChordPath (theory::findTriads (v.activePcs()));
    if (v != view)
    {
        const bool stringsChanged = v.tuning.size() != view.tuning.size();
        view = v;
        updateRootNames();
        updateKeyboardLabel();
        designer.refresh();
        fretboard.refresh();
        syncScaleBox();
        keyboard.repaint();
        tonnetz.repaint();
        fretboard.board.repaint();
        if (stringsChanged && fretboardOpen)
            resized();   // das Griffbrett braucht mehr oder weniger Höhe
    }
    else if (pathChanged)
    {
        tonnetz.repaint();
    }
}

void TonnetzEditor::updateRootNames()
{
    static const char* const german[12] = { "C", "Cis/Des", "D", "Dis/Es", "E", "F", "Fis/Ges", "G", "Gis/As", "A", "Ais/B", "H" };
    static const char* const english[12] = { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
    for (int i = 0; i < 12; ++i)
        rootBox.changeItemText (i + 1, (view.german ? german : english)[i]);
    // getSelectedId() wäre hier 0, weil der angezeigte Text nicht mehr zum Eintrag passt
    rootBox.setSelectedId (view.root + 1, juce::dontSendNotification);
}

void TonnetzEditor::updateKeyboardLabel()
{
    const int o = keyboard.getOctave();
    keyboardLabel.setText ("C" + juce::String (o) + utf8 (" – ") + (view.german ? "H" : "B") + juce::String (o + 2),
                           juce::dontSendNotification);
}

void TonnetzEditor::rebuildScaleBox()
{
    scaleBox.clear (juce::dontSendNotification);
    juce::String category;
    int id = 1;
    for (const auto& s : library.scales())
    {
        if (s.category != category)
        {
            scaleBox.addSectionHeading (s.category);
            category = s.category;
        }
        scaleBox.addItem (s.name, id++);
    }
    syncScaleBox();
}

void TonnetzEditor::syncScaleBox()
{
    const auto scale = proc.currentScale();
    const int index = designer.isModified() ? -1 : library.indexOf (scale);
    if (index >= 0)
        scaleBox.setSelectedId (index + 1, juce::dontSendNotification);
    else
        scaleBox.setText (scale.name + utf8 (" ●"), juce::dontSendNotification);   // ungespeicherte Skala
}

void TonnetzEditor::selectScale (int index)
{
    const auto& list = library.scales();
    if (index < 0 || index >= (int) list.size())
        return;
    proc.setScale (list[(size_t) index]);
    designer.setModified (false);
    refreshView();
}

void TonnetzEditor::stepScale (int delta)
{
    const int count = (int) library.scales().size();
    const int current = designer.isModified() ? -1 : library.indexOf (proc.currentScale());
    selectScale (current < 0 ? 0 : (current + delta + count) % count);
}

void TonnetzEditor::detectKey()
{
    const auto key = theory::detectKey (proc.recentHistogram());
    if (! key)
    {
        infoLabel.setText ("Erst Noten spielen", juce::dontSendNotification);
        return;
    }
    proc.setRoot (key->root);
    proc.setScale (theory::factoryScales()[key->minor ? 1 : 0]);
    designer.setModified (false);
    refreshView();
    infoLabel.setText ("Erkannt: " + theory::chordName ({ key->root, key->minor }, view.spelling, view.german),
                       juce::dontSendNotification);
}

void TonnetzEditor::showColours()
{
    juce::CallOutBox::launchAsynchronously (std::make_unique<ColourPanel> (settings.getObject()), coloursButton.getBounds(), this);
}

void TonnetzEditor::setDesignerOpen (bool open)
{
    designerOpen = open;
    designerButton.setToggleState (open, juce::dontSendNotification);
    designer.setVisible (open);
    designer.refresh();
    resized();
}

void TonnetzEditor::setFretboardOpen (bool open)
{
    fretboardOpen = open;
    fretboardButton.setToggleState (open, juce::dontSendNotification);
    fretboard.setVisible (open);
    fretboard.refresh();
    resized();
}

void TonnetzEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (panel);
    g.fillRect (headerBounds);
    g.fillRect (stripBounds);
}

void TonnetzEditor::resized()
{
    auto r = getLocalBounds();

    headerBounds = r.removeFromTop (44);
    auto header = headerBounds.reduced (8, 7);
    keyLabel.setBounds (header.removeFromLeft (50));
    rootBox.setBounds (header.removeFromLeft (96));
    header.removeFromLeft (12);
    prevScale.setBounds (header.removeFromLeft (28));
    scaleBox.setBounds (header.removeFromLeft (230).reduced (2, 0));
    nextScale.setBounds (header.removeFromLeft (28));
    header.removeFromLeft (12);
    detectButton.setBounds (header.removeFromLeft (130));
    header.removeFromLeft (6);
    designerButton.setBounds (header.removeFromLeft (96));
    header.removeFromLeft (6);
    fretboardButton.setBounds (header.removeFromLeft (96));
    header.removeFromLeft (10);
    infoLabel.setBounds (header);

    if (designerOpen)
        designer.setBounds (r.removeFromTop (84));

    const auto keyboardArea = r.removeFromBottom (juce::roundToInt ((float) getHeight() * 0.2f));
    keyboard.setBounds (keyboardArea.reduced (8, 0).withTrimmedBottom (8));

    stripBounds = r.removeFromBottom (40);
    auto strip = stripBounds.reduced (8, 7);
    keyboardUp.setBounds (strip.removeFromRight (28));
    keyboardLabel.setBounds (strip.removeFromRight (110));
    keyboardDown.setBounds (strip.removeFromRight (28));
    octaveLabel.setBounds (strip.removeFromLeft (52));
    octaveSlider.setBounds (strip.removeFromLeft (84));
    strip.removeFromLeft (8);
    modeBox.setBounds (strip.removeFromLeft (130));
    strip.removeFromLeft (12);
    velocityLabel.setBounds (strip.removeFromLeft (58));
    velocitySlider.setBounds (strip.removeFromLeft (130));
    strip.removeFromLeft (12);
    namesBox.setBounds (strip.removeFromLeft (92));
    strip.removeFromLeft (8);
    coloursButton.setBounds (strip.removeFromLeft (72));
    strip.removeFromLeft (8);
    clearPathButton.setBounds (strip.removeFromLeft (96));

    if (fretboardOpen)   // zwischen Tonnetz und Bedienleiste; das Tonnetz gibt den Platz ab
        fretboard.setBounds (r.removeFromBottom (FretboardPanel::heightFor ((int) view.tuning.size(),
                                                                            juce::roundToInt ((float) getHeight() * 0.03f))));

    tonnetz.setBounds (r);
}

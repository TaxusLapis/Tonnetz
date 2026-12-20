#include "PluginEditor.h"
#include "Strings.h"

using i18n::tr;
using theory::utf8;

namespace
{
const juce::Colour background (0xff16181d), panel (0xff20232a);
constexpr int comfortableTonnetz = 200, smallestTonnetz = 130;   // Höhen, unter denen Klaviatur bzw. Designer und Griffbrett weichen

// Einstellungen als Sprechblase: Sprache der Oberfläche und die fünf Zustandsfarben.
// Beides sind persönliche Einstellungen und gelten in allen Projekten.
class SettingsPanel final : public juce::Component, private juce::ChangeListener
{
public:
    explicit SettingsPanel (Settings& s) : settings (s)
    {
        i18n::reload();   // neu abgelegte Sprachdateien sofort anbieten
        languages = i18n::languages();
        for (size_t i = 0; i < languages.size(); ++i)
            languageBox.addItem (languages[i].name, (int) i + 1);
        for (size_t i = 0; i < languages.size(); ++i)
            if (languages[i].code == i18n::current())
                languageBox.setSelectedId ((int) i + 1, juce::dontSendNotification);
        languageBox.onChange = [this]
        {
            if (const int id = languageBox.getSelectedId(); id > 0)
            {
                settings.setLanguage (languages[(size_t) id - 1].code);
                applyTexts();
            }
        };
        folderButton.onClick = []
        {
            i18n::exportTemplates();   // Ordner, Vorlagen und Hinweis anlegen, dann im Finder/Explorer zeigen
            i18n::userFolder().startAsProcess();
        };

        for (size_t i = 0; i < buttons.size(); ++i)
        {
            auto& b = buttons[i];
            b.setClickingTogglesState (true);
            b.setRadioGroupId (1);
            b.onClick = [this, i] { select (i); };
            addAndMakeVisible (b);
        }
        selector.addChangeListener (this);
        for (auto* c : std::initializer_list<juce::Component*> { &languageLabel, &languageBox, &folderButton, &coloursLabel, &selector })
            addAndMakeVisible (c);
        buttons[0].setToggleState (true, juce::dontSendNotification);
        select (0);
        applyTexts();
        setSize (470, 400);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (6);
        auto row = r.removeFromTop (28);
        languageLabel.setBounds (row.removeFromLeft (70));
        folderButton.setBounds (row.removeFromRight (150));
        row.removeFromRight (6);
        languageBox.setBounds (row);
        r.removeFromTop (8);
        coloursLabel.setBounds (r.removeFromTop (22));
        row = r.removeFromTop (28);
        const int width = row.getWidth() / (int) buttons.size();
        for (auto& b : buttons)
            b.setBounds (row.removeFromLeft (width).reduced (2, 0));
        r.removeFromTop (6);
        selector.setBounds (r);
    }

private:
    void applyTexts()
    {
        languageLabel.setText (tr ("settings.language"), juce::dontSendNotification);
        folderButton.setButtonText (tr ("settings.languageFolder"));
        folderButton.setTooltip (tr ("settings.languageFolderTip"));
        coloursLabel.setText (tr ("settings.colours"), juce::dontSendNotification);
        const char* const names[Settings::numColours] = { "colour.clicked", "colour.incoming", "colour.chord", "colour.path", "colour.pinned" };
        for (size_t i = 0; i < buttons.size(); ++i)
            buttons[i].setButtonText (tr (names[i]));
    }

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
    std::vector<i18n::Language> languages;
    juce::Label languageLabel, coloursLabel;
    juce::ComboBox languageBox;
    juce::TextButton folderButton;
    std::array<juce::TextButton, Settings::numColours> buttons;
    juce::ColourSelector selector { juce::ColourSelector::showColourAtTop | juce::ColourSelector::showSliders
                                    | juce::ColourSelector::showColourspace };
    size_t current = 0;
};

// Beschriftungen einer ComboBox tauschen, ohne die Auswahl zu verlieren
void relabel (juce::ComboBox& box, const juce::StringArray& texts)
{
    const int id = box.getSelectedId();   // danach wäre es 0, weil der angezeigte Text nicht mehr passt
    for (int i = 0; i < texts.size(); ++i)
        box.changeItemText (i + 1, texts[i]);
    box.setSelectedId (id, juce::dontSendNotification);
}
} // namespace

TonnetzEditor::TonnetzEditor (TonnetzProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      tonnetz (p.clickState, view),
      keyboard (p.clickState, view),
      designer (p, library, view, [this] { rebuildScaleBox(); }),
      fretboard (p, settings.getObject(), view),
      sequencerPanel (p, view)
{
    using namespace juce;

    // Kopfleiste
    for (int i = 0; i < 12; ++i)
        rootBox.addItem (String (i), i + 1);   // die Texte setzt updateRootNames() je nach Notennamen
    rootAttachment = std::make_unique<ComboAttachment> (p.apvts, "root", rootBox);

    prevScale.setButtonText (utf8 ("◀"));
    nextScale.setButtonText (utf8 ("▶"));
    prevScale.onClick = [this] { stepScale (-1); };
    nextScale.onClick = [this] { stepScale (1); };
    scaleBox.onChange = [this]
    {
        if (const int id = scaleBox.getSelectedId(); id > 0)
            selectScale (id - 1);
    };

    detectButton.onClick = [this] { detectKey(); };
    designerButton.setClickingTogglesState (true);
    designerButton.onClick = [this] { setDesignerOpen (designerButton.getToggleState()); };
    fretboardButton.setClickingTogglesState (true);
    fretboardButton.onClick = [this] { setFretboardOpen (fretboardButton.getToggleState()); };

    infoLabel.setJustificationType (Justification::centredRight);
    infoLabel.setColour (Label::textColourId, Colours::white.withAlpha (0.75f));

    // Pfad-und-Fixieren-Leiste unter dem Tonnetz
    clearPathButton.onClick = [this] { proc.clearChordPath(); refreshView(); };
    pathRow.arrows = true;

    pinModeBox.addItemList ({ "1", "2" }, 1);   // Texte setzt applyTexts()
    pinModeBox.onChange = [this]
    {
        if (const int id = pinModeBox.getSelectedId(); id > 0)
            proc.setPinsSendMidi (id == 1);
        refreshView();
    };
    clearPinsButton.onClick = [this] { proc.clearPins(); refreshView(); };
    undoButton.onClick = [this] { proc.undoStep(); refreshView(); };
    pinRow.onRightClick = [this] (int index) { proc.removePin (index); refreshView(); };

    const auto addToLast = [] { return juce::ModifierKeys::getCurrentModifiers().isCommandDown(); };   // Strg/Cmd: zum letzten Schritt dazu
    const auto pin = [this, addToLast] (const std::vector<int>& notes)
    {
        if (! proc.pinsSendMidi())   // still eingetragen: klingt nicht, gehört aber in den Akkordpfad
            proc.addToChordPath (notes, tonnetz.pressedChords());
        proc.pin (notes, addToLast());
        refreshView();
    };
    const auto play = [this, addToLast] (const std::vector<int>& notes)
    {
        if (! proc.pinsSendMidi() && proc.intParam ("sequencerClicks") != 0 && ! proc.sequencer.recording)   // die Aufnahme hört selbst mit
        {
            proc.click (notes, addToLast());
            refreshView();
        }
    };
    tonnetz.onPin = keyboard.onPin = fretboard.board.onPin = pin;
    tonnetz.onPlay = keyboard.onPlay = fretboard.board.onPlay = play;

    // Bedienleiste über der Klaviatur
    octaveSlider.setSliderStyle (Slider::IncDecButtons);
    octaveSlider.setTextBoxStyle (Slider::TextBoxLeft, false, 34, 24);
    octaveAttachment = std::make_unique<SliderAttachment> (p.apvts, "octave", octaveSlider);

    modeBox.addItemList ({ "1", "2" }, 1);
    modeAttachment = std::make_unique<ComboAttachment> (p.apvts, "octaveMode", modeBox);

    velocitySlider.setSliderStyle (Slider::LinearHorizontal);
    velocitySlider.setTextBoxStyle (Slider::TextBoxRight, false, 36, 24);
    velocityAttachment = std::make_unique<SliderAttachment> (p.apvts, "velocity", velocitySlider);

    namesBox.addItemList ({ "1", "2" }, 1);
    namesAttachment = std::make_unique<ComboAttachment> (p.apvts, "noteNames", namesBox);

    settingsButton.onClick = [this] { showSettings(); };

    keyboardDown.setButtonText (utf8 ("◀"));
    keyboardUp.setButtonText (utf8 ("▶"));
    keyboardDown.onClick = [this] { keyboard.setOctave (keyboard.getOctave() - 1); updateKeyboardLabel(); };
    keyboardUp.onClick = [this] { keyboard.setOctave (keyboard.getOctave() + 1); updateKeyboardLabel(); };
    keyboardLabel.setJustificationType (Justification::centred);

    for (auto* c : std::initializer_list<Component*> { &tonnetz, &keyboard, &keyLabel, &rootBox, &prevScale, &scaleBox,
                                                       &nextScale, &detectButton, &designerButton, &fretboardButton, &infoLabel,
                                                       &clearPathButton, &pathRow, &pinModeBox, &pinRow, &undoButton,
                                                       &clearPinsButton, &octaveLabel, &octaveSlider, &modeBox,
                                                       &velocityLabel, &velocitySlider, &namesBox, &settingsButton, &keyboardDown,
                                                       &keyboardLabel, &keyboardUp })
        addAndMakeVisible (c);
    addChildComponent (designer);
    addChildComponent (fretboard);
    addChildComponent (sequencerPanel);

    setResizable (true, true);
    setResizeLimits (900, 630, 1800, 1260);
    getConstrainer()->setFixedAspectRatio (1000.0 / 700.0);
    setSize (1000, 700);

    refreshView();   // setzt beim ersten Mal auch alle Texte
    startTimerHz (30);
}

void TonnetzEditor::applyTexts()
{
    keyLabel.setText (tr ("header.key"), juce::dontSendNotification);
    rootBox.setTooltip (tr ("header.rootTip"));
    prevScale.setTooltip (tr ("header.prevScale"));
    nextScale.setTooltip (tr ("header.nextScale"));
    scaleBox.setTooltip (tr ("header.scaleTip"));
    detectButton.setButtonText (tr ("header.detect"));
    detectButton.setTooltip (tr ("header.detectTip"));
    designerButton.setButtonText (tr ("header.designer"));
    designerButton.setTooltip (tr ("header.designerTip"));
    fretboardButton.setButtonText (tr ("header.fretboard"));
    fretboardButton.setTooltip (tr ("header.fretboardTip"));
    infoLabel.setText ({}, juce::dontSendNotification);   // die letzte Meldung war noch in der alten Sprache

    clearPathButton.setButtonText (tr ("path.clear"));
    clearPathButton.setTooltip (tr ("path.clearTip"));
    pathRow.setTooltip (tr ("path.tip"));
    relabel (pinModeBox, { tr ("pins.send"), tr ("pins.program") });
    pinModeBox.setTooltip (tr ("pins.modeTip"));
    pinRow.setTooltip (tr ("pins.tip"));
    undoButton.setButtonText (tr ("sequencer.undo"));
    undoButton.setTooltip (tr ("sequencer.undoTip"));

    octaveLabel.setText (tr ("strip.octave"), juce::dontSendNotification);
    octaveSlider.setTooltip (tr ("strip.octaveTip"));
    relabel (modeBox, { tr ("mode.fromRoot"), tr ("mode.truePitch") });
    modeBox.setTooltip (tr ("strip.modeTip"));
    velocityLabel.setText (tr ("strip.velocity"), juce::dontSendNotification);
    velocitySlider.setTooltip (tr ("strip.velocityTip"));
    relabel (namesBox, { tr ("names.german"), tr ("names.english") });
    namesBox.setTooltip (tr ("strip.namesTip"));
    settingsButton.setButtonText (tr ("strip.settings"));
    settingsButton.setTooltip (tr ("strip.settingsTip"));
    keyboardDown.setTooltip (tr ("strip.keyboardDown"));
    keyboardUp.setTooltip (tr ("strip.keyboardUp"));

    tonnetz.applyTexts();
    keyboard.applyTexts();
    designer.applyTexts();
    fretboard.applyTexts();
    sequencerPanel.applyTexts();
    rebuildScaleBox();   // Überschriften der Werks-Kategorien
    updateSequences();
    resized();
}

TonnetzEditor::~TonnetzEditor()
{
    stopTimer();
    proc.sequencer.recording = false;   // ohne Fenster sähe niemand, dass gespielte Noten in die Schritte wandern
    if (proc.pinStep() >= 0)
        proc.stopPins();                // ein Schritt von Hand klänge sonst ohne Fenster endlos weiter
}

void TonnetzEditor::refreshView()
{
    if (const int language = i18n::version(); language != languageVersion)   // auch Sprachwechsel in einer anderen Instanz
    {
        languageVersion = language;
        applyTexts();
    }

    if (proc.sequencer.recorded.exchange (false))   // aufgenommen wird im Audio-Thread; von dort darf er die DAW nicht rufen
        proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));

    ViewState v;
    v.sequence = proc.sequencer.state();
    v.recording = proc.sequencer.recording;
    v.started = proc.sequencer.started;
    v.playedLengths = proc.intParam ("sequencerTimed") != 0;
    v.canUndo = proc.sequencer.canUndo();
    if (v.sequence.playing >= 0 && proc.pinStep() >= 0)
        proc.stopPins();   // die DAW ist losgelaufen: der Sequencer löst den Schritt von Hand ab
    v.root = proc.root();
    v.scale = proc.currentScale();
    v.scaleAbs = theory::rotate (v.scale.mask, v.root);
    v.spelling = theory::spell (v.root, v.scale.mask);
    v.german = proc.intParam ("noteNames") == 0;
    v.pitchMode = proc.intParam ("octaveMode") == 1;
    v.octave = proc.intParam ("octave");
    v.modified = designer.isModified();
    for (int n = 0; n < 128; ++n)
        v.active[(size_t) n] = proc.clickState.isNoteOnForChannels (0xffff, n) ? soundingFromClick
                             : proc.pinState.isNoteOnForChannels (0xffff, n) || v.sequence.sounding.test ((size_t) n) ? soundingFromPin
                             : proc.inputState.isNoteOnForChannels (0xffff, n) ? soundingFromInput
                                                                                : notSounding;
    v.pinStep = v.sequence.playing >= 0 ? v.sequence.playing : proc.pinStep();
    v.pinsSend = proc.pinsSendMidi();
    v.pins = proc.pins();
    if (! v.pinsSend && ! v.pins.empty())   // alle Schritte zugleich wären ein einziges Grün: nur den, um den es gerade geht
    {
        const int shown = v.pinStep >= 0 ? v.pinStep : v.sequence.cursor;   // beim Anhängen der zuletzt eingegebene
        v.pins = { v.pins[(size_t) juce::jlimit (0, (int) v.pins.size() - 1, shown)] };
    }
    for (const auto& entry : v.pins)
        for (const int n : entry)
            v.pinned[(size_t) n] = v.pinStep >= 0 ? 2 : 1;

    // Akkordpfad: was jetzt neu geklickt, per MIDI gespielt oder beim Senden fixiert ist. Was der Sequencer oder ein Schritt
    // von Hand spielt, steht schon seit der Eingabe darin. Was im Tonnetz gedrückt ist, gibt die Stelle vor.
    theory::PcMask played = 0;
    for (int n = 0; n < 128; ++n)
        if (proc.clickState.isNoteOnForChannels (0xffff, n) || proc.inputState.isNoteOnForChannels (0xffff, n)
            || (v.pinsSend && proc.pinState.isNoteOnForChannels (0xffff, n)))
            played |= 1 << theory::pc (n);
    proc.trackChordPath (played, tonnetz.pressedChords());
    v.path = proc.chordPath();

    v.hoverPc = tonnetz.hoveredPc() >= 0 ? tonnetz.hoveredPc()
              : keyboard.hoveredNote() >= 0 ? theory::pc (keyboard.hoveredNote())
              : fretboard.board.hoveredPc();
    for (size_t i = 0; i < v.colours.size(); ++i)
        v.colours[i] = settings->colours[i];
    v.tuning = proc.guitarTuning();
    v.lowStringTop = settings->lowStringTop;
    v.leftHanded = settings->leftHanded;

    const int velocity = proc.intParam ("velocity");
    tonnetz.setVelocity (velocity);
    fretboard.board.setVelocity (velocity);
    keyboard.setVelocity ((float) velocity / 127.0f, false);

    if (v != view)
    {
        const bool modeChanged = v.pinsSend != view.pinsSend;
        const bool layoutChanged = modeChanged || (fretboardOpen && v.tuning.size() != view.tuning.size())
                                || SequencerPanel::heightFor (v.sequence.count) != SequencerPanel::heightFor (view.sequence.count);
        view = v;
        updateRootNames();
        updateKeyboardLabel();
        updateSequences();
        designer.refresh();
        fretboard.refresh();
        sequencerPanel.refresh();
        syncScaleBox();
        keyboard.repaint();
        tonnetz.repaint();
        fretboard.board.repaint();
        layoutPending = layoutPending || layoutChanged;   // Griffbrett oder Sequencer brauchen mehr oder weniger Höhe
    }
    // Erst nach dem Loslassen: Das Tonnetz soll nicht unter einem gehaltenen Klick seine Größe ändern
    if (layoutPending && ! juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown())
    {
        layoutPending = false;
        resized();
        keepTonnetzVisible (true);
    }
}

void TonnetzEditor::updateSequences()
{
    // Pfad: Akkordsymbol und Stufe in der aktuellen Tonart; nach einem Tonartwechsel stimmen beide sofort wieder
    std::vector<ChipRow::Chip> chords;
    for (size_t i = 0; i < view.path.size(); ++i)
    {
        const auto& t = view.path[i].triad;
        const auto degree = t.part == theory::Triad::whole ? "  " + theory::romanNumeral (t, view.root) : juce::String();
        chords.push_back ({ theory::chordSymbol (t, view.spelling, view.german) + degree, i + 1 == view.path.size() });
    }
    pathRow.setChips (std::move (chords), view.colours[pathColour], tr ("path.empty"));

    std::vector<ChipRow::Chip> pins;
    for (const auto& notes : view.pins)
        pins.push_back ({ notes.empty() ? utf8 ("–") : theory::describeNotes (notes, view.spelling, view.german), false });
    pinRow.setChips (std::move (pins), view.colours[pinnedColour], tr ("pins.empty"));

    pinModeBox.setSelectedId (view.pinsSend ? 1 : 2, juce::dontSendNotification);
    clearPinsButton.setButtonText (tr (view.pinsSend ? "pins.clear" : "sequencer.clear"));
    clearPinsButton.setTooltip (tr (view.pinsSend ? "pins.clearTip" : "sequencer.clearTip"));
    clearPinsButton.setEnabled (view.sequence.count > 0);
    undoButton.setEnabled (view.canUndo);
    clearPathButton.setEnabled (! view.path.empty());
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
            scaleBox.addSectionHeading (i18n::scaleCategory (s.category));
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
        infoLabel.setText (tr ("header.playFirst"), juce::dontSendNotification);
        return;
    }
    proc.setRoot (key->root);
    proc.setScale (theory::factoryScales()[key->minor ? 1 : 0]);
    designer.setModified (false);
    refreshView();
    infoLabel.setText (tr ("header.detected", { { "key", theory::chordName ({ key->root, key->minor }, view.spelling, view.german) } }),
                       juce::dontSendNotification);
}

void TonnetzEditor::showSettings()
{
    juce::CallOutBox::launchAsynchronously (std::make_unique<SettingsPanel> (settings.getObject()), settingsButton.getBounds(), this);
}

void TonnetzEditor::setDesignerOpen (bool open)
{
    designerOpen = open;
    designerButton.setToggleState (open, juce::dontSendNotification);
    designer.setVisible (open);
    designer.refresh();
    resized();
    if (open)
        keepTonnetzVisible (false);
}

void TonnetzEditor::setFretboardOpen (bool open)
{
    fretboardOpen = open;
    fretboardButton.setToggleState (open, juce::dontSendNotification);
    fretboard.setVisible (open);
    fretboard.refresh();
    resized();
    if (open)
        keepTonnetzVisible (true);
}

void TonnetzEditor::keepTonnetzVisible (bool closeDesigner)
{
    if (! designerOpen || ! fretboardOpen || tonnetz.getHeight() >= smallestTonnetz)
        return;
    if (closeDesigner)
        setDesignerOpen (false);
    else
        setFretboardOpen (false);
}

void TonnetzEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (panel);
    g.fillRect (headerBounds);
    g.fillRect (stripBounds);
    g.setColour (panel.darker (0.15f));
    g.fillRect (sequenceBounds);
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

    const bool program = ! view.pinsSend;
    const int fretboardHeight = fretboardOpen ? FretboardPanel::heightFor ((int) view.tuning.size(), juce::roundToInt ((float) getHeight() * 0.03f)) : 0;
    const int sequencerHeight = program ? SequencerPanel::heightFor (view.sequence.count) : 0;

    // Die Klaviatur nimmt ein Fünftel der Höhe. Bleibt dem Tonnetz zu wenig, gibt sie bis zu zwei Fünftel davon ab.
    const int fullKeyboard = juce::roundToInt ((float) getHeight() * 0.2f);
    const int left = r.getHeight() - fullKeyboard - 40 - fretboardHeight - sequencerHeight - 36;
    const auto keyboardArea = r.removeFromBottom (fullKeyboard - juce::jlimit (0, fullKeyboard * 2 / 5, comfortableTonnetz - left));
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
    namesBox.setBounds (strip.removeFromLeft (100));
    strip.removeFromLeft (8);
    settingsButton.setBounds (strip.removeFromLeft (juce::jmin (strip.getWidth(), 120)));

    if (fretboardOpen)   // zwischen Tonnetz und Bedienleiste; das Tonnetz gibt den Platz ab
        fretboard.setBounds (r.removeFromBottom (fretboardHeight));

    // Einprogrammieren: der Sequencer liegt unter der Leiste und zeigt die Einträge; die Reihe in der Leiste entfällt
    sequencerPanel.setVisible (program);
    pinRow.setVisible (! program);
    undoButton.setVisible (program);
    if (program)
        sequencerPanel.setBounds (r.removeFromBottom (sequencerHeight));

    // Pfad links, Fixieren in der Mitte, die Knöpfe zum Löschen nebeneinander rechts; beide Reihen teilen sich den Rest
    sequenceBounds = r.removeFromBottom (36);
    auto bar = sequenceBounds.reduced (8, 4);
    clearPathButton.setBounds (bar.removeFromRight (110));
    bar.removeFromRight (6);
    clearPinsButton.setBounds (bar.removeFromRight (130));
    if (program)
    {
        bar.removeFromRight (6);
        undoButton.setBounds (bar.removeFromRight (100));
    }
    bar.removeFromRight (6);
    const int rows = juce::jmax (0, bar.getWidth() - 150 - 6 - 12);
    pathRow.setBounds (bar.removeFromLeft (program ? rows : rows * 11 / 20));   // der Pfad braucht wegen der Pfeile etwas mehr Platz
    bar.removeFromLeft (12);
    pinModeBox.setBounds (bar.removeFromLeft (150));
    bar.removeFromLeft (6);
    pinRow.setBounds (bar);

    tonnetz.setBounds (r);
}

#include "SequencerPanel.h"
#include "Strings.h"
#include <numeric>

using i18n::tr;
using theory::utf8;

namespace
{
// Notenwerte in Sechzehnteln, auch die punktierten: 3/16, 3/8 und 3/4
// shortcut: Raster sind Sechzehntel, also keine Triolen; dafür müsste Sequencer feiner zählen (z. B. in 1/96).
constexpr int lengths[] = { 1, 2, 3, 4, 6, 8, 12, 16, 32 };
constexpr int playedLength = 100;   // Eintrag "Gespielt" im Längenfeld

juce::String lengthName (int sixteenths)   // als gekürzter Bruch, in jeder Sprache gleich
{
    const int divisor = std::gcd (sixteenths, 16);
    return juce::String (sixteenths / divisor) + "/" + juce::String (16 / divisor);
}
} // namespace

SequencerPanel::SequencerPanel (TonnetzProcessor& p, const ViewState& v)
    : proc (p), view (v), standalone (p.wrapperType == juce::AudioProcessor::wrapperType_Standalone),
      clicksAttachment (p.apvts, "sequencerClicks", clicksButton), syncAttachment (p.apvts, "sequencerSync", syncButton),
      tempoAttachment (p.apvts, "tempo", tempoSlider)
{
    title.setFont (juce::FontOptions (15.0f).withStyle ("Bold"));

    startButton.setButtonText (utf8 ("▶"));
    stopButton.setButtonText (utf8 ("■"));
    previousButton.setButtonText (utf8 ("|◀"));
    nextButton.setButtonText (utf8 ("▶|"));
    startButton.onClick = [this] { proc.startSequencer(); };
    stopButton.onClick = [this] { proc.stopPins(); };
    previousButton.onClick = [this] { proc.stepPins (-1); };
    nextButton.onClick = [this] { proc.stepPins (1); };
    restButton.onClick = [this] { restMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (restButton).withDeletionCheck (*this)); };
    removeButton.onClick = [this] { proc.removePin (view.sequence.cursor); };
    recordButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffd8323c));
    recordButton.onClick = [this] { proc.sequencer.recording = ! proc.sequencer.recording; };

    lengthBox.addItem ("-", playedLength);   // der Name kommt mit der Sprache
    for (const int l : lengths)
        lengthBox.addItem (lengthName (l), l);
    lengthBox.onChange = [this]
    {
        if (const int id = lengthBox.getSelectedId(); id == playedLength)
            proc.usePlayedLengths();
        else if (id > 0)
            proc.setStepLength (id);
    };

    tempoSlider.setSliderStyle (juce::Slider::LinearBar);   // die Zahl steht im Regler: Für mehr ist im kleinsten Fenster kein Platz
    tempoSlider.setTextValueSuffix (" bpm");
    clicksButton.onClick = [this] { repaint(); };           // der Hinweis bei leerer Folge richtet sich danach

    for (auto* c : std::initializer_list<juce::Component*> { &title, &startButton, &stopButton, &recordButton, &previousButton,
                                                            &nextButton, &lengthLabel, &lengthBox, &restButton,
                                                            &removeButton, &clicksButton })
        addAndMakeVisible (c);
    addChildComponent (syncButton);
    addChildComponent (tempoSlider);
    syncButton.setVisible (! standalone);
    tempoSlider.setVisible (standalone);
}

juce::PopupMenu SequencerPanel::restMenu()
{
    const auto& s = view.sequence;
    const bool marked = s.cursor < s.count;
    const auto number = juce::String (s.cursor + 1);
    juce::PopupMenu menu;
    menu.addSectionHeader (marked ? tr ("sequencer.restInsert", { { "number", number } }) : tr ("sequencer.restAppend"));
    for (const int l : lengths)
        menu.addItem (lengthName (l), s.count < Sequencer::maxSteps, false, [this, l] { proc.insertRest (l); });
    if (marked)
    {
        menu.addSeparator();
        menu.addItem (tr ("sequencer.restReplace", { { "number", number } }), s.steps[(size_t) s.cursor].notes.any(), false,
                      [this] { proc.enterRest(); });
    }
    return menu;
}

void SequencerPanel::applyTexts()
{
    startButton.setTooltip (tr ("sequencer.startTip"));
    stopButton.setTooltip (tr ("pins.stop"));
    recordButton.setButtonText (utf8 ("● ") + tr ("sequencer.record"));
    recordButton.setTooltip (tr ("sequencer.recordTip"));
    previousButton.setTooltip (tr ("pins.prev"));
    nextButton.setTooltip (tr ("pins.next"));
    lengthLabel.setText (tr ("sequencer.length"), juce::dontSendNotification);
    lengthBox.changeItemText (playedLength, tr ("sequencer.played"));
    lengthBox.setTooltip (tr ("sequencer.lengthTip"));
    restButton.setButtonText (tr ("sequencer.rest") + utf8 (" ▾"));   // öffnet eine Auswahl
    restButton.setTooltip (tr ("sequencer.restTip"));
    removeButton.setButtonText (tr ("sequencer.remove"));
    removeButton.setTooltip (tr ("sequencer.removeTip"));
    syncButton.setButtonText (tr ("sequencer.sync"));
    syncButton.setTooltip (tr ("sequencer.syncTip"));
    clicksButton.setButtonText (tr ("sequencer.clicks"));
    clicksButton.setTooltip (tr ("sequencer.clicksTip"));
    tempoSlider.setTooltip (tr ("sequencer.tempoTip"));
    setTitle (tr ("sequencer.title"));
    refresh();
}

void SequencerPanel::refresh()
{
    const auto& s = view.sequence;
    const bool playing = s.playing >= 0;
    title.setText (tr ("sequencer.title") + "  " + juce::String (s.count) + "/" + juce::String (Sequencer::maxSteps), juce::dontSendNotification);
    startButton.setEnabled ((s.count > 0 || view.recording) && ! playing && ! view.started);
    stopButton.setEnabled (view.started || (view.pinStep >= 0 && ! playing));   // mit der DAW hält er auch mit ihr an
    previousButton.setEnabled (s.count > 0 && ! playing);   // von Hand anspielen nur, wenn der Sequencer steht
    nextButton.setEnabled (s.count > 0 && ! playing);
    recordButton.setToggleState (view.recording, juce::dontSendNotification);

    const bool room = s.cursor < Sequencer::maxSteps;
    lengthBox.setEnabled (room);
    restButton.setEnabled (room);
    removeButton.setEnabled (s.cursor < s.count);
    const bool appending = s.cursor == s.count;
    lengthBox.setItemEnabled (playedLength, appending);   // ein vorhandener Schritt hat schon eine Länge
    if (room)   // als Text: Gespielt entstehen auch Längen, die nicht in der Liste stehen, z. B. 5/16
        lengthBox.setText (appending && view.playedLengths ? tr ("sequencer.played") : lengthName (s.steps[(size_t) s.cursor].length),
                           juce::dontSendNotification);
    repaint();
}

juce::Rectangle<float> SequencerPanel::cellBounds (int index) const
{
    const auto area = getLocalBounds().withTrimmedTop (controlsHeight).reduced (8, 0).toFloat();
    const float width = area.getWidth() / (float) columns;
    return juce::Rectangle<float> (area.getX() + (float) (index % columns) * width, area.getY() + (float) (index / columns * rowHeight),
                                   width, (float) rowHeight).reduced (2.0f);
}

int SequencerPanel::cellAt (juce::Point<float> p) const
{
    for (int i = 0; i < cellCount (view.sequence.count); ++i)
        if (cellBounds (i).contains (p))
            return i;
    return -1;
}

void SequencerPanel::setHovered (int cell)
{
    if (std::exchange (hovered, cell) != cell)
        repaint();
}

juce::String SequencerPanel::nameOf (int step) const
{
    const auto notes = toNotes (view.sequence.steps[(size_t) step].notes);
    return notes.empty() ? utf8 ("–") : theory::describeNotes (notes, view.spelling, view.german);
}

juce::String SequencerPanel::getTooltip()
{
    const int cell = cellAt (getMouseXYRelative().toFloat());
    if (cell < 0)
        return {};
    const auto help = tr ("sequencer.stepsTip");
    if (cell == view.sequence.count)
        return help;
    return tr ("sequencer.step", { { "number", juce::String (cell + 1) }, { "notes", nameOf (cell) },
                                   { "length", lengthName (view.sequence.steps[(size_t) cell].length) } }) + "\n" + help;
}

void SequencerPanel::paint (juce::Graphics& g)
{
    using namespace juce;
    g.fillAll (Colour (0xff1b1d23));
    g.setColour (view.colours[pinnedColour].withAlpha (0.5f));
    g.fillRect (getLocalBounds().removeFromTop (1));

    const auto& s = view.sequence;
    const auto accent = view.colours[pinnedColour];
    int longest = 1;
    for (int i = 0; i < s.count; ++i)
        longest = jmax (longest, s.steps[(size_t) i].length);
    // Hier landet die nächste Eingabe: der markierte Schritt, bei laufender Aufnahme der, der gerade dran ist
    const int target = view.recording && s.playing >= 0 ? s.playing : s.cursor;

    for (int i = 0; i < cellCount (s.count); ++i)
    {
        const auto box = cellBounds (i);
        const bool sounds = i == view.pinStep;
        g.setColour (sounds ? accent.withAlpha (0.9f) : Colour (i == hovered ? 0xff3a3e48 : 0xff2a2d35));
        g.fillRoundedRectangle (box, 5.0f);

        if (i == s.count)   // hier hängt die nächste Eingabe einen Schritt an
        {
            g.setColour (Colours::white.withAlpha (0.45f));
            g.setFont (FontOptions (18.0f));
            g.drawText ("+", box, Justification::centred, false);
        }
        else
        {
            const auto notes = toNotes (s.steps[(size_t) i].notes);
            auto area = box.reduced (3.0f, 2.0f);
            auto stripes = area.removeFromBottom (4.0f);
            stripes = stripes.withWidth (jmax (8.0f, stripes.getWidth() * (float) s.steps[(size_t) i].length / (float) longest));
            if (notes.empty())
            {
                g.setColour (Colours::white.withAlpha (0.25f));
                g.fillRect (stripes);
            }
            const float width = stripes.getWidth() / (float) jmax ((size_t) 1, notes.size());
            for (const int n : notes)
            {
                g.setColour (pcColour (n));
                g.fillRect (stripes.removeFromLeft (width).reduced (0.5f, 0.0f));
            }

            const auto text = sounds ? Colours::black : Colours::white;
            g.setColour (text.withAlpha (0.65f));
            g.setFont (FontOptions (10.5f));
            g.drawText (lengthName (s.steps[(size_t) i].length), area.removeFromBottom (11.0f), Justification::centred, false);
            const auto font = Font (FontOptions (14.0f).withStyle ("Bold"));
            auto name = nameOf (i);
            if (GlyphArrangement::getStringWidth (font, name) * 0.7f > area.getWidth())   // lieber die Zahl als halbe Namen
                name = tr ("sequencer.notes", { { "count", String (notes.size()) } });
            g.setColour (text.withAlpha (notes.empty() ? 0.65f : 0.95f));
            g.setFont (font);
            g.drawFittedText (name, area.toNearestInt(), Justification::centred, 1, 0.7f);
        }

        if (i == target)   // rot, wenn die Aufnahme läuft
        {
            g.setColour (view.recording ? Colour (0xffff4d57) : Colours::white.withAlpha (0.9f));
            g.drawRoundedRectangle (box, 5.0f, 2.0f);
        }
    }

    if (s.count == 0)
    {
        g.setColour (Colours::white.withAlpha (0.55f));
        g.setFont (FontOptions (13.0f));
        g.drawFittedText (tr (clicksButton.getToggleState() ? "sequencer.empty" : "sequencer.emptySilent"), getLocalBounds().withTrimmedTop (controlsHeight).withTrimmedLeft ((int) cellBounds (0).getRight() + 10).reduced (0, 2),
                          Justification::centredLeft, 2, 0.85f);
    }
}

void SequencerPanel::resized()
{
    auto row = getLocalBounds().removeFromTop (controlsHeight).reduced (8, 5);
    title.setBounds (row.removeFromLeft (114));
    startButton.setBounds (row.removeFromLeft (32));
    stopButton.setBounds (row.removeFromLeft (32));
    row.removeFromLeft (6);
    recordButton.setBounds (row.removeFromLeft (100));
    row.removeFromLeft (6);
    previousButton.setBounds (row.removeFromLeft (32));
    nextButton.setBounds (row.removeFromLeft (32));
    row.removeFromLeft (8);   // ab hier: was den markierten Schritt betrifft
    lengthLabel.setBounds (row.removeFromLeft (50));
    lengthBox.setBounds (row.removeFromLeft (88));
    row.removeFromLeft (6);
    restButton.setBounds (row.removeFromLeft (66));
    row.removeFromLeft (6);
    removeButton.setBounds (row.removeFromLeft (80));
    row.removeFromLeft (8);   // ab hier: Schalter
    clicksButton.setBounds (row.removeFromLeft (126));
    row.removeFromLeft (4);
    syncButton.setBounds (row.withWidth (juce::jmin (row.getWidth(), 110)));
    tempoSlider.setBounds (row.withWidth (juce::jmin (row.getWidth(), 110)));
}

void SequencerPanel::mouseDown (const juce::MouseEvent& e)
{
    const int cell = cellAt (e.position), count = view.sequence.count;
    if (cell < 0)
        return;
    if (e.mods.isPopupMenu())
    {
        proc.removePin (cell);   // auf "+" ohne Wirkung
        return;
    }
    proc.sequencer.select (cell);
    if (cell < count && view.sequence.playing < 0)   // anhören, solange die Maustaste gedrückt ist
    {
        proc.playPinStep (cell);
        auditioning = true;
    }
}

void SequencerPanel::mouseUp (const juce::MouseEvent&)
{
    if (std::exchange (auditioning, false))
        proc.stopPins();
}

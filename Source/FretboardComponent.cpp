#include "FretboardComponent.h"
#include "Strings.h"

using i18n::tr;

namespace
{
constexpr float labelWidth = 42.0f;     // Saitennamen am Sattel
constexpr float numbersHeight = 16.0f;  // Bundnummern unter dem Griffbrett
constexpr float openWidth = 0.8f;       // Leersaiten-Spalte vor dem Sattel, in Bundbreiten
constexpr int inlays[] = { 3, 5, 7, 9, 12, 15 };
} // namespace

FretboardComponent::FretboardComponent (juce::MidiKeyboardState& c, const ViewState& v) : clicks (c), view (v)
{
    applyTexts();
    setOpaque (true);
}

void FretboardComponent::applyTexts()
{
    setTitle (tr ("fretboard.boardTitle"));
    setDescription (tr ("fretboard.boardDescription"));
}

FretboardComponent::~FretboardComponent()
{
    releaseAll();
}

juce::Rectangle<float> FretboardComponent::boardArea() const
{
    auto r = getLocalBounds().toFloat().reduced (6.0f, 4.0f);
    r.removeFromBottom (numbersHeight);
    return view.leftHanded ? r.withTrimmedRight (labelWidth) : r.withTrimmedLeft (labelWidth);
}

float FretboardComponent::cellWidth() const
{
    return boardArea().getWidth() / (openWidth + (float) frets);
}

float FretboardComponent::rowHeight() const
{
    return boardArea().getHeight() / (float) juce::jmax (1, (int) view.tuning.size());
}

float FretboardComponent::xAt (float units) const
{
    const auto b = boardArea();
    return view.leftHanded ? b.getRight() - units * cellWidth() : b.getX() + units * cellWidth();
}

juce::Point<float> FretboardComponent::centreOf (int string, int fret) const
{
    const int strings = (int) view.tuning.size();
    const int row = view.lowStringTop ? string : strings - 1 - string;   // Tabulatur: hohe Saite oben
    const float units = fret == 0 ? openWidth * 0.5f : openWidth + (float) fret - 0.5f;
    return { xAt (units), boardArea().getY() + ((float) row + 0.5f) * rowHeight() };
}

FretboardComponent::Spot FretboardComponent::spotAt (juce::Point<float> p) const
{
    const auto b = boardArea();
    const int strings = (int) view.tuning.size();
    if (! b.contains (p) || strings == 0)
        return {};

    const int row = juce::jlimit (0, strings - 1, (int) ((p.y - b.getY()) / rowHeight()));
    const float units = (view.leftHanded ? b.getRight() - p.x : p.x - b.getX()) / cellWidth();
    const int fret = units < openWidth ? 0 : juce::jmin (frets, 1 + (int) (units - openWidth));
    return { view.lowStringTop ? row : strings - 1 - row, fret };
}

std::optional<int> FretboardComponent::noteAt (Spot s) const
{
    if (s.string < 0 || s.string >= (int) view.tuning.size())   // Saitenzahl kann sich inzwischen geändert haben
        return {};
    const int note = view.tuning[(size_t) s.string] + s.fret;
    return note <= 127 ? std::optional<int> (note) : std::nullopt;
}

int FretboardComponent::hoveredPc() const
{
    const auto note = noteAt (hover);
    return note ? theory::pc (*note) : -1;
}

void FretboardComponent::press (Spot s)
{
    pressed = s;
    if (const auto note = noteAt (s))
    {
        clicks.noteOn (1, *note, (float) velocity / 127.0f);
        heldNote = *note;
    }
}

void FretboardComponent::releaseAll()
{
    if (heldNote >= 0)
        clicks.noteOff (1, heldNote, 0.0f);
    heldNote = -1;
    pressed = {};
}

void FretboardComponent::mouseDown (const juce::MouseEvent& e)
{
    pinning = e.mods.isPopupMenu() || e.mods.isShiftDown();   // Rechtsklick, Mac: auch Ctrl-Klick
    const auto spot = spotAt (e.position);
    if (! pinning)
        press (spot);
    const auto& callback = pinning ? onPin : onPlay;
    if (const auto note = noteAt (spot); note && callback != nullptr)
        callback ({ *note });
}

void FretboardComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (pinning)
        return;
    if (const auto s = spotAt (e.position); ! (s == pressed))   // Glissando: nächste Bundstelle spielen
    {
        releaseAll();
        press (s);
    }
}

void FretboardComponent::mouseUp (const juce::MouseEvent&)
{
    releaseAll();
    pinning = false;
}

void FretboardComponent::mouseMove (const juce::MouseEvent& e)
{
    if (const auto s = spotAt (e.position); ! (s == hover))
    {
        hover = s;
        repaint();
    }
}

void FretboardComponent::mouseExit (const juce::MouseEvent&)
{
    hover = {};
    repaint();
}

void FretboardComponent::paint (juce::Graphics& g)
{
    using namespace juce;
    g.fillAll (Colour (0xff1b1d23));
    const int strings = (int) view.tuning.size();
    if (strings == 0)
        return;

    const auto b = boardArea();
    const float cell = cellWidth(), row = rowHeight();
    const float nutX = xAt (openWidth), endX = xAt (openWidth + (float) frets);

    // Holz, Bundmarkierungen, Bundstäbchen, Sattel
    g.setColour (Colour (0xff2a2d35));
    g.fillRect (Rectangle<float>::leftTopRightBottom (jmin (nutX, endX), b.getY(), jmax (nutX, endX), b.getBottom()));
    g.setColour (Colour (0xff3d414b));
    for (const int f : inlays)
    {
        const float x = xAt (openWidth + (float) f - 0.5f), radius = jmin (cell, row) * 0.16f;
        for (const float y : f == 12 ? std::vector<float> { b.getY() + b.getHeight() * 0.3f, b.getY() + b.getHeight() * 0.7f }
                                     : std::vector<float> { b.getCentreY() })
            g.fillEllipse (x - radius, y - radius, radius * 2.0f, radius * 2.0f);
    }
    g.setColour (Colour (0xff80858f));
    for (int f = 1; f <= frets; ++f)
        g.drawLine (xAt (openWidth + (float) f), b.getY(), xAt (openWidth + (float) f), b.getBottom(), 1.5f);
    g.setColour (Colour (0xffdcdcdc));
    g.drawLine (nutX, b.getY(), nutX, b.getBottom(), 4.0f);

    // Saiten: tiefe Töne dicker; Saitenname mit Oktave neben dem Sattel
    for (int s = 0; s < strings; ++s)
    {
        const int open = view.tuning[(size_t) s];
        const float y = centreOf (s, 0).y;
        g.setColour (Colour (0xffb7bbc4).withAlpha (0.85f));
        g.drawLine (xAt (0.0f), y, endX, y, jlimit (1.0f, 3.5f, 3.6f - (float) (open - 23) * 0.05f));

        const auto labelBox = view.leftHanded ? Rectangle<float> (b.getRight() + 4.0f, y - row * 0.5f, labelWidth - 4.0f, row)
                                              : Rectangle<float> (b.getX() - labelWidth, y - row * 0.5f, labelWidth - 4.0f, row);
        g.setColour (Colours::white.withAlpha (0.8f));
        g.setFont (FontOptions (jlimit (10.0f, 13.0f, row * 0.6f)));
        g.drawText (theory::stringName (open, view.german), labelBox,
                    view.leftHanded ? Justification::centredLeft : Justification::centredRight, false);
    }

    // Bundstellen: Tonfarbe und Name; leiterfremd kleiner und dunkel; Klang, Grundton und Hover als Ringe
    const float width = jmin (cell * 0.8f, row * 2.0f), height = jmin (row * 0.8f, cell * 0.62f);
    for (int s = 0; s < strings; ++s)
        for (int f = 0; f <= frets; ++f)
        {
            const auto note = noteAt ({ s, f });
            const int p = theory::pc (view.tuning[(size_t) s] + f);
            const bool inScale = theory::has (view.scaleAbs, p);
            const int exact = note ? view.active[(size_t) *note] : 0;   // genau diese Tonhöhe klingt
            const int sameClass = view.pcState (p);                     // dieser Ton klingt in irgendeiner Oktave

            const float scale = inScale || exact != 0 || sameClass != 0 ? 1.0f : 0.72f;
            const auto marker = Rectangle<float> (width * scale, height * scale).withCentre (centreOf (s, f));
            const float corner = marker.getHeight() * 0.5f;

            auto fill = note ? pcColour (p) : Colour (0xff3a3d44);
            if (! inScale)
                fill = fill.withMultipliedSaturation (0.3f).withMultipliedBrightness (0.38f);
            if (exact != 0)
            {
                g.setColour (view.stateColour (exact).withAlpha (0.35f));
                g.fillRoundedRectangle (marker.expanded (5.0f), corner + 5.0f);
                fill = view.stateColour (exact);
            }
            g.setColour (fill);
            g.fillRoundedRectangle (marker, corner);

            if (sameClass != 0 && exact == 0)
            {
                g.setColour (view.stateColour (sameClass).withAlpha (0.85f));
                g.drawRoundedRectangle (marker, corner, 2.0f);
            }
            if (p == view.root)
            {
                g.setColour (Colours::white.withAlpha (0.9f));
                g.drawRoundedRectangle (marker.reduced (2.5f), corner - 2.5f, 1.3f);
            }
            if (p == view.hoverPc)
            {
                g.setColour (Colours::white.withAlpha (0.9f));
                g.drawRoundedRectangle (marker.expanded (2.5f), corner + 2.5f, 1.5f);
            }
            if (const int pin = note ? view.pinned[(size_t) *note] : 0; pin != 0)   // genau diese Tonhöhe ist fixiert
            {
                g.setColour (view.colours[pinnedColour]);
                g.drawRoundedRectangle (marker.expanded (pin == 2 ? 4.5f : 3.5f), corner + 4.0f, pin == 2 ? 3.0f : 2.0f);
            }

            g.setColour ((inScale || exact != 0) && note ? Colours::black.withAlpha (0.85f) : Colours::white.withAlpha (0.5f));
            g.setFont (FontOptions (marker.getHeight() * 0.68f).withStyle (inScale ? "Bold" : "Regular"));
            g.drawText (theory::noteName (p, view.spelling, view.german), marker, Justification::centred, false);
        }

    // Bundnummern; Bünde mit Markierung heller
    g.setFont (FontOptions (11.0f));
    for (int f = 0; f <= frets; ++f)
    {
        const bool inlay = std::find (std::begin (inlays), std::end (inlays), f) != std::end (inlays);
        g.setColour (Colours::white.withAlpha (inlay ? 0.75f : 0.35f));
        g.drawText (String (f), Rectangle<float> (cell, numbersHeight).withCentre ({ centreOf (0, f).x, b.getBottom() + numbersHeight * 0.5f + 2.0f }),
                    Justification::centred, false);
    }
}

//==============================================================================
FretboardPanel::FretboardPanel (TonnetzProcessor& p, Settings& s, const ViewState& v)
    : board (p.clickState, v), proc (p), settings (s), view (v)
{
    title.setFont (juce::FontOptions (15.0f).withStyle ("Bold"));

    const auto& tunings = theory::guitarTunings();
    for (size_t i = 0; i < tunings.size(); ++i)
        presetBox.addItem (tunings[i].id, (int) i + 1);   // Namen setzt applyTexts()
    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
            proc.setGuitarTuning (theory::guitarTunings()[(size_t) id - 1].notes);
    };

    tuningField.onTextChange = [this] { checkTuning(); };
    tuningField.onReturnKey = [this]
    {
        if (const auto notes = checkTuning())
            proc.setGuitarTuning (*notes);
    };
    tuningField.onFocusLost = [this]
    {
        if (const auto notes = checkTuning())
            proc.setGuitarTuning (*notes);
        tuningField.setText (theory::formatTuning (view.tuning, view.german), false);   // ungültig: verwerfen
        checkTuning();
    };

    orientationBox.addItem ("1", 1);
    orientationBox.addItem ("2", 2);
    orientationBox.onChange = [this] { setLayout (orientationBox.getSelectedId() == 2, leftHandedButton.getToggleState()); };
    leftHandedButton.onClick = [this] { setLayout (orientationBox.getSelectedId() == 2, leftHandedButton.getToggleState()); };

    applyTexts();
    for (auto* c : std::initializer_list<juce::Component*> { &board, &title, &tuningLabel, &presetBox, &tuningField,
                                                            &orientationBox, &leftHandedButton })
        addAndMakeVisible (c);
    refresh();
}

void FretboardPanel::applyTexts()
{
    title.setText (tr ("fretboard.title"), juce::dontSendNotification);
    tuningLabel.setText (tr ("fretboard.tuning"), juce::dontSendNotification);
    const auto& tunings = theory::guitarTunings();
    for (size_t i = 0; i < tunings.size(); ++i)
        presetBox.changeItemText ((int) i + 1, tr ("tuning." + tunings[i].id));
    presetBox.setTooltip (tr ("fretboard.presetsTip"));
    tuningField.setTooltip (tr ("fretboard.tuningTip"));
    orientationBox.changeItemText (1, tr ("fretboard.tablature"));
    orientationBox.changeItemText (2, tr ("fretboard.playerView"));
    leftHandedButton.setButtonText (tr ("fretboard.leftHanded"));
    leftHandedButton.setTooltip (tr ("fretboard.leftHandedTip"));
    board.applyTexts();
    refresh();
}

void FretboardPanel::setLayout (bool lowStringTop, bool leftHanded)
{
    settings.setFretboardLayout (lowStringTop, leftHanded);   // persönliche Einstellung, gilt für alle Projekte
}

void FretboardPanel::refresh()
{
    const auto& tunings = theory::guitarTunings();
    const auto match = std::find_if (tunings.begin(), tunings.end(), [this] (const auto& t) { return t.notes == view.tuning; });
    if (match != tunings.end())
        presetBox.setSelectedId ((int) (match - tunings.begin()) + 1, juce::dontSendNotification);
    else
        presetBox.setText (tr ("fretboard.customTuning"), juce::dontSendNotification);

    if (! tuningField.hasKeyboardFocus (true))
    {
        tuningField.setText (theory::formatTuning (view.tuning, view.german), false);
        checkTuning();
    }

    orientationBox.setSelectedId (view.lowStringTop ? 2 : 1, juce::dontSendNotification);
    leftHandedButton.setToggleState (view.leftHanded, juce::dontSendNotification);
}

std::optional<std::vector<int>> FretboardPanel::checkTuning()
{
    const auto notes = theory::parseTuning (tuningField.getText(), view.german);
    tuningField.setColour (juce::TextEditor::outlineColourId, notes ? juce::Colour (0xff4a4f59) : juce::Colours::red);
    tuningField.setColour (juce::TextEditor::focusedOutlineColourId, notes ? juce::Colour (0xff2ec4ff) : juce::Colours::red);
    tuningField.repaint();
    return notes;
}

void FretboardPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1d23));
    g.setColour (juce::Colour (0xff2ec4ff).withAlpha (0.35f));
    g.fillRect (getLocalBounds().removeFromTop (1));
}

void FretboardPanel::resized()
{
    auto r = getLocalBounds();
    auto row = r.removeFromTop (40).reduced (8, 6);
    title.setBounds (row.removeFromLeft (110));
    tuningLabel.setBounds (row.removeFromLeft (70));
    presetBox.setBounds (row.removeFromLeft (150));
    row.removeFromLeft (6);
    tuningField.setBounds (row.removeFromLeft (juce::jlimit (150, 250, row.getWidth() - 374)));   // 374: was rechts davon steht
    row.removeFromLeft (14);
    orientationBox.setBounds (row.removeFromLeft (230));
    row.removeFromLeft (10);
    leftHandedButton.setBounds (row.removeFromLeft (120));
    board.setBounds (r);
}

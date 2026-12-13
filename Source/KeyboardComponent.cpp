#include "KeyboardComponent.h"

KeyboardComponent::KeyboardComponent (juce::MidiKeyboardState& state, const ViewState& v)
    : MidiKeyboardComponent (state, horizontalKeyboard), view (v)
{
    setScrollButtonsVisible (false);   // verschoben wird oktavweise über ◀ ▶ in der Leiste darüber
    setWantsKeyboardFocus (false);     // die Computertastatur bleibt bei der DAW
    setMidiChannel (1);
    setTitle ("Klaviatur");
    setOctave (octave);
}

void KeyboardComponent::setOctave (int abletonOctave)
{
    octave = juce::jlimit (-2, 5, abletonOctave);
    const int lowest = 12 * (octave + 2);
    setAvailableRange (lowest, lowest + 35);
    setLowestVisibleKey (lowest);
}

void KeyboardComponent::resized()
{
    if (getWidth() > 0)
        setKeyWidth ((float) getWidth() / 21.0f);   // 3 Oktaven = 21 weiße Tasten, füllen die volle Breite
    MidiKeyboardComponent::resized();
}

void KeyboardComponent::mouseMove (const juce::MouseEvent& e)
{
    MidiKeyboardComponent::mouseMove (e);
    hoverNote = getNoteAndVelocityAtPosition (e.position).note;
}

void KeyboardComponent::mouseDrag (const juce::MouseEvent& e)
{
    MidiKeyboardComponent::mouseDrag (e);
    hoverNote = getNoteAndVelocityAtPosition (e.position).note;
}

void KeyboardComponent::mouseExit (const juce::MouseEvent& e)
{
    MidiKeyboardComponent::mouseExit (e);
    hoverNote = -1;
}

void KeyboardComponent::drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool, bool, juce::Colour, juce::Colour)
{
    drawKey (note, g, area, false);
}

void KeyboardComponent::drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool, bool, juce::Colour)
{
    drawKey (note, g, area, true);
}

void KeyboardComponent::drawKey (int note, juce::Graphics& g, juce::Rectangle<float> area, bool black)
{
    using namespace juce;
    const int p = theory::pc (note);
    const bool inScale = theory::has (view.scaleAbs, p);
    const int noteState = view.active[(size_t) note];

    // Tastenkörper: leiterfremde Tasten abgedunkelt, klingende Tasten in der Zustandsfarbe
    auto body = black ? (inScale ? Colour (0xff3d424c) : Colour (0xff141518))
                      : (inScale ? Colour (0xfff0f0f0) : Colour (0xff8a8d93));
    if (noteState != 0)
        body = view.stateColour (noteState);

    const auto key = black ? area : area.reduced (1.0f, 0.0f);
    g.setColour (body);
    g.fillRect (key);

    // Farbstreifen der Tonklasse, dieselbe Farbe wie der Knoten im Tonnetz
    const float stripHeight = key.getHeight() * (black ? 0.2f : 0.15f);
    g.setColour (pcColour (p).withAlpha (inScale ? 1.0f : 0.35f));
    g.fillRoundedRectangle (key.withTrimmedTop (key.getHeight() - stripHeight).reduced (3.0f), 2.0f);

    // Notenname direkt über dem Streifen; auf C zusätzlich die Oktave wie in Ableton (C3 = 60)
    const auto name = p == 0 ? theory::noteNameWithOctave (note, view.spelling, view.german)
                             : theory::noteName (p, view.spelling, view.german);
    const bool darkText = ! black || noteState != 0;
    g.setColour (darkText ? Colours::black.withAlpha (inScale ? 0.85f : 0.6f)
                          : Colours::white.withAlpha (inScale ? 0.9f : 0.45f));
    g.setFont (FontOptions (jlimit (9.0f, 14.0f, key.getWidth() * 0.36f)));
    g.drawText (name, key.withTrimmedBottom (stripHeight).removeFromBottom (18.0f), Justification::centred, false);

    if (p == view.hoverPc)   // Hover in der Klaviatur oder im Tonnetz
    {
        g.setColour (black ? Colours::white.withAlpha (0.25f) : Colours::black.withAlpha (0.12f));
        g.fillRect (key);
        g.setColour (pcColour (p).darker (black ? 0.0f : 0.4f));
        g.drawRect (key.reduced (1.0f), 2.5f);
    }

    if (! black)
    {
        g.setColour (Colour (0xff22252b));
        g.drawRect (area, 1.0f);
    }
}

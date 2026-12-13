#include "TonnetzComponent.h"

#include <map>

namespace
{
constexpr size_t maxPathLength = 8;
const float rowHeight = std::sqrt (3.0f) * 0.5f;    // Höhe eines gleichseitigen Dreiecks mit Seitenlänge 1
const juce::Colour background (0xff16181d);

juce::Rectangle<float> circle (juce::Point<float> centre, float radius)
{
    return { centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f };
}
} // namespace

TonnetzComponent::TonnetzComponent (juce::MidiKeyboardState& c, const ViewState& v) : clicks (c), view (v)
{
    setTitle ("Tonnetz");
    setDescription (theory::utf8 ("Knoten spielen einen Ton, Kanten ein Intervall, Dreiecke einen Dreiklang."));
}

TonnetzComponent::~TonnetzComponent()
{
    releaseAll();
}

void TonnetzComponent::resized()
{
    releaseAll();
    hover = {};
    nodes.clear();
    edges.clear();
    triangles.clear();

    const auto area = getLocalBounds().toFloat().reduced (8.0f);
    if (area.isEmpty())
        return;

    // 7 Reihen (3 über und unter der Mitte) müssen in die Höhe passen; in der Breite werden so viele Knoten
    // gezeigt, wie Platz ist. Wird es zu flach für lesbare Knoten (Designer und Griffbrett offen), nur 5 Reihen.
    const auto spacingFor = [&area] (int rows) { return juce::jmin (area.getHeight() / (2.0f * (float) rows * rowHeight + 1.0f), area.getWidth() / 7.0f); };
    const int rowsAroundCentre = spacingFor (3) >= 40.0f ? 3 : 2;
    spacing = spacingFor (rowsAroundCentre);
    const float halfWidth = (area.getWidth() / spacing - 1.0f) * 0.5f;
    const auto centre = area.getCentre();

    std::map<std::pair<int, int>, int> index;
    for (int b = -rowsAroundCentre; b <= rowsAroundCentre; ++b)
        for (int a = -40; a <= 40; ++a)
        {
            const float x = (float) a + (float) b * 0.5f;
            if (std::abs (x) > halfWidth)
                continue;
            index[{ a, b }] = (int) nodes.size();
            nodes.push_back ({ a, b, { centre.x + x * spacing, centre.y - (float) b * rowHeight * spacing } });
        }

    const auto find = [&index] (int a, int b)
    {
        const auto it = index.find ({ a, b });
        return it == index.end() ? -1 : it->second;
    };

    for (const auto& n : nodes)
    {
        const int i = find (n.a, n.b), right = find (n.a + 1, n.b), up = find (n.a, n.b + 1), down = find (n.a + 1, n.b - 1);
        if (right >= 0) edges.push_back ({ i, right });   // Quinte (+7)
        if (up >= 0)    edges.push_back ({ i, up });      // große Terz (+4)
        if (down >= 0)  edges.push_back ({ i, down });    // kleine Terz (+3)
        if (right >= 0 && up >= 0)   triangles.push_back ({ { i, right, up }, false });   // Grundton, Quinte, große Terz = Dur
        if (right >= 0 && down >= 0) triangles.push_back ({ { i, right, down }, true });  // Grundton, Quinte, kleine Terz = Moll
    }
}

int TonnetzComponent::noteOf (const Node& n) const
{
    const int offset = 7 * n.a + 4 * n.b;
    // "Echte Tonhöhen": jeder Knoten hat seine eigene Höhe. "Ab Grundton": alles in der Oktave ab dem Grundton.
    return view.baseNote() + (view.pitchMode ? offset : theory::pc (offset));
}

juce::Path TonnetzComponent::shapeOf (const Triangle& t) const
{
    juce::Path p;
    p.addTriangle (nodes[(size_t) t.corners[0]].pos, nodes[(size_t) t.corners[1]].pos, nodes[(size_t) t.corners[2]].pos);
    return p;
}

juce::Point<float> TonnetzComponent::centreOf (const Triangle& t) const
{
    return (nodes[(size_t) t.corners[0]].pos + nodes[(size_t) t.corners[1]].pos + nodes[(size_t) t.corners[2]].pos) / 3.0f;
}

TonnetzComponent::Target TonnetzComponent::targetAt (juce::Point<float> p) const
{
    for (size_t i = 0; i < nodes.size(); ++i)
        if (nodes[i].pos.getDistanceFrom (p) <= spacing * 0.27f)
            return { { (int) i } };

    for (const auto& e : edges)
    {
        juce::Point<float> onLine;
        if (juce::Line<float> (nodes[(size_t) e[0]].pos, nodes[(size_t) e[1]].pos).getDistanceFromPoint (p, onLine) <= spacing * 0.07f)
            return { { e[0], e[1] } };
    }

    for (const auto& t : triangles)
        if (shapeOf (t).contains (p))
            return { { t.corners[0], t.corners[1], t.corners[2] } };

    return {};
}

int TonnetzComponent::hoveredPc() const
{
    return hover.nodes.size() == 1 ? pcOf (nodes[(size_t) hover.nodes[0]]) : -1;
}

void TonnetzComponent::press (const Target& target)
{
    pressed = target;
    for (const int i : target.nodes)
    {
        const int note = noteOf (nodes[(size_t) i]);
        if (note < 0 || note > 127 || std::find (heldNotes.begin(), heldNotes.end(), note) != heldNotes.end())
            continue;
        clicks.noteOn (1, note, (float) velocity / 127.0f);
        heldNotes.push_back (note);
    }
}

void TonnetzComponent::releaseAll()
{
    for (const int note : heldNotes)
        clicks.noteOff (1, note, 0.0f);
    heldNotes.clear();
    pressed = {};
}

void TonnetzComponent::mouseDown (const juce::MouseEvent& e)
{
    press (targetAt (e.position));
}

void TonnetzComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (const auto target = targetAt (e.position); ! (target == pressed))   // Ziehen spielt das nächste Ziel
    {
        releaseAll();
        press (target);
    }
}

void TonnetzComponent::mouseUp (const juce::MouseEvent&)
{
    releaseAll();
}

void TonnetzComponent::mouseMove (const juce::MouseEvent& e)
{
    if (const auto target = targetAt (e.position); ! (target == hover))
    {
        hover = target;
        repaint();
    }
}

void TonnetzComponent::mouseExit (const juce::MouseEvent&)
{
    hover = {};
    repaint();
}

bool TonnetzComponent::updateChordPath (const std::vector<theory::Triad>& sounding)
{
    if (sounding == lastSounding)
        return false;

    bool changed = false;
    for (const auto& t : sounding)   // nur neu hinzugekommene Akkorde kommen in den Pfad
        if (std::find (lastSounding.begin(), lastSounding.end(), t) == lastSounding.end()
            && (path.empty() || ! (path.back() == t)))
        {
            path.push_back (t);
            changed = true;
        }

    lastSounding = sounding;
    while (path.size() > maxPathLength)
        path.erase (path.begin());
    return changed;
}

void TonnetzComponent::clearPath()
{
    path.clear();
    repaint();
}

void TonnetzComponent::paint (juce::Graphics& g)
{
    using namespace juce;
    g.fillAll (background);
    if (nodes.empty())
        return;

    const auto sounding = theory::findTriads (view.activePcs());
    const auto isSounding = [&sounding] (const theory::Triad& t) { return std::find (sounding.begin(), sounding.end(), t) != sounding.end(); };
    const float radius = spacing * 0.27f;

    // 1) Dreiecke: leitereigene leicht aufgehellt und mit Stufe beschriftet, Pfad verblassend, Akkorde kräftig
    for (const auto& t : triangles)
    {
        const auto triad = triadOf (t);
        const auto shape = shapeOf (t);
        const bool inScale = (view.scaleAbs & theory::triadMask (triad)) == theory::triadMask (triad);

        if (inScale)
        {
            g.setColour (Colours::white.withAlpha (0.05f));
            g.fillPath (shape);
        }
        for (size_t k = 0; k < path.size(); ++k)
            if (path[k] == triad)
            {
                g.setColour (view.colours[pathColour].withAlpha (0.08f + 0.32f * (float) (k + 1) / (float) path.size()));
                g.fillPath (shape);
            }
        if (isSounding (triad))
        {
            g.setColour (view.colours[chordColour].withAlpha (0.7f));
            g.fillPath (shape);
        }
        if (hover.nodes == std::vector<int> (t.corners.begin(), t.corners.end()))
        {
            g.setColour (Colours::white.withAlpha (0.7f));
            g.strokePath (shape, PathStrokeType (2.0f));
        }
        if (inScale)
        {
            const auto c = centreOf (t);
            g.setColour (isSounding (triad) ? Colours::black.withAlpha (0.8f) : Colours::white.withAlpha (0.5f));
            g.setFont (FontOptions (spacing * 0.17f));
            g.drawText (theory::romanNumeral (triad, view.root), circle (c, spacing * 0.3f), Justification::centred, false);
        }
    }

    // 2) Kanten: Quinten und Terzen; Kanten zwischen zwei Skalentönen heller
    for (const auto& e : edges)
    {
        const auto& n1 = nodes[(size_t) e[0]];
        const auto& n2 = nodes[(size_t) e[1]];
        const bool inScale = theory::has (view.scaleAbs, pcOf (n1)) && theory::has (view.scaleAbs, pcOf (n2));
        const bool hovered = hover.nodes == std::vector<int> { e[0], e[1] };
        g.setColour (hovered ? Colours::white : Colour (0xff767d8c).withAlpha (inScale ? 0.85f : 0.25f));
        g.drawLine ({ n1.pos, n2.pos }, hovered ? 3.5f : (inScale ? 1.6f : 1.0f));
    }

    // 3) Akkordpfad: je Akkord das Dreieck, das dem vorigen am nächsten liegt, damit der Weg zusammenhängt
    if (! path.empty())
    {
        Path line;
        auto previous = getLocalBounds().toFloat().getCentre();
        for (size_t k = 0; k < path.size(); ++k)
        {
            auto chosen = previous;
            float best = std::numeric_limits<float>::max();
            for (const auto& t : triangles)
                if (triadOf (t) == path[k])
                    if (const auto c = centreOf (t); c.getDistanceFrom (previous) < best)
                    {
                        best = c.getDistanceFrom (previous);
                        chosen = c;
                    }

            if (k == 0)
                line.startNewSubPath (chosen);
            else
                line.lineTo (chosen);
            g.setColour (view.colours[pathColour].withAlpha (0.4f + 0.6f * (float) (k + 1) / (float) path.size()));
            g.fillEllipse (circle (chosen, 3.0f + (float) k * 0.6f));
            previous = chosen;
        }
        g.setColour (view.colours[pathColour].withAlpha (0.8f));
        g.strokePath (line, PathStrokeType (2.5f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // 4) Knoten: Tonfarbe, Grundton-Ring, Zustand (Klick/MIDI-Eingang), Hover
    for (const auto& n : nodes)
    {
        const int p = pcOf (n), note = noteOf (n);
        const bool valid = note >= 0 && note <= 127;
        const bool inScale = theory::has (view.scaleAbs, p);
        const int state = view.pcState (p);

        auto fill = valid ? pcColour (p) : Colour (0xff3a3d44);
        if (! inScale)
            fill = fill.withMultipliedSaturation (0.3f).withMultipliedBrightness (0.38f);
        const float r = radius * (state != 0 ? 1.12f : 1.0f);

        if (state != 0)
        {
            g.setColour (view.stateColour (state).withAlpha (0.35f));
            g.fillEllipse (circle (n.pos, r * 1.55f));
        }
        g.setColour (fill);
        g.fillEllipse (circle (n.pos, r));
        if (p == view.root)
        {
            g.setColour (Colours::white.withAlpha (0.9f));
            g.drawEllipse (circle (n.pos, r - 3.0f), 1.5f);
        }
        if (state != 0)
        {
            g.setColour (view.stateColour (state));
            g.drawEllipse (circle (n.pos, r), 3.0f);
        }
        if (view.pitchMode && valid && view.active[(size_t) note] != 0)   // genau diese Tonhöhe klingt
        {
            g.setColour (Colours::white);
            g.drawEllipse (circle (n.pos, r * 1.4f), 2.0f);
        }
        if (p == view.hoverPc)
        {
            g.setColour (Colours::white.withAlpha (0.9f));
            g.drawEllipse (circle (n.pos, r + 3.0f), 1.5f);
        }

        const auto label = view.pitchMode && valid ? theory::noteNameWithOctave (note, view.spelling, view.german)
                                                   : theory::noteName (p, view.spelling, view.german);
        g.setColour (inScale && valid ? Colours::black.withAlpha (0.85f) : Colours::white.withAlpha (0.5f));
        g.setFont (FontOptions (spacing * (label.length() > 3 ? 0.16f : 0.2f)).withStyle ("Bold"));
        g.drawText (label, circle (n.pos, r), Justification::centred, false);
    }

    // 5) Namen der klingenden Akkorde oben links
    if (! sounding.empty())
    {
        StringArray names;
        for (const auto& t : sounding)
            names.add (theory::chordName (t, view.spelling, view.german));
        const auto text = names.joinIntoString (theory::utf8 (" · "));
        const auto font = Font (FontOptions (20.0f).withStyle ("Bold"));
        const auto box = Rectangle<float> (12.0f, 10.0f, GlyphArrangement::getStringWidth (font, text) + 20.0f, 30.0f);
        g.setColour (background.withAlpha (0.85f));
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (view.colours[chordColour]);
        g.setFont (font);
        g.drawText (text, box, Justification::centred, false);
    }
}

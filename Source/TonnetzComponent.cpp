#include "TonnetzComponent.h"
#include "Strings.h"

#include <map>
#include <set>

namespace
{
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
    applyTexts();
}

void TonnetzComponent::applyTexts()
{
    setDescription (i18n::tr ("tonnetz.description"));
    repaint();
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
    origin = centre;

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

juce::Point<float> TonnetzComponent::pathPoint (const theory::PathChord& c) const
{
    const auto p = theory::latticeCentre (c);
    const auto centre = origin + juce::Point<float> ((float) (p.x - theory::fifthIndex (view.root)), (float) -p.y) * spacing;
    if (c.triad.part == theory::Triad::tone)    // oben links am Knoten: der Notenname bleibt lesbar
        return centre.translated (spacing * -0.21f, spacing * -0.21f);
    if (c.triad.part != theory::Triad::whole)   // Mitte der Kante
        return centre;
    return centre.translated (0.0f, spacing * (c.triad.minor ? 0.1f : -0.1f));   // zur Spitze hin: Platz für die Stufe
}

int TonnetzComponent::keyOf (int pitchClass, int note) const
{
    return view.pitchMode ? note : 1000 + pitchClass;   // "Echte Tonhöhen": genau diese Note, sonst jede Oktave
}

std::vector<theory::PathChord> TonnetzComponent::pressedChords() const
{
    using theory::Triad;
    if (pressed.nodes.empty())
        return {};

    const auto& root = nodes[(size_t) pressed.nodes[0]];   // Knoten, Kanten und Dreiecke beginnen mit ihrem Grundton
    Triad shape { pcOf (root), false, Triad::tone };
    if (pressed.nodes.size() == 2)
    {
        const int up = nodes[(size_t) pressed.nodes[1]].b - root.b;
        shape.part = up == 0 ? Triad::fifth : Triad::third;
        shape.minor = up < 0;
    }
    else if (pressed.nodes.size() == 3)
    {
        shape.part = Triad::whole;
        shape.minor = nodes[(size_t) pressed.nodes[2]].b < root.b;
    }
    return { { shape, root.a + theory::fifthIndex (view.root), root.b } };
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
    pinning = e.mods.isPopupMenu() || e.mods.isShiftDown();   // Rechtsklick, Mac: auch Ctrl-Klick
    const auto target = targetAt (e.position);
    std::vector<int> notes;
    for (const int i : target.nodes)
        if (const int note = noteOf (nodes[(size_t) i]); note >= 0 && note <= 127)
            notes.push_back (note);

    if (pinning)
        pressed = target;   // still, aber der Akkordpfad fragt nach der Stelle
    else
        press (target);
    if (const auto& callback = pinning ? onPin : onPlay; ! notes.empty() && callback != nullptr)
        callback (notes);
}

void TonnetzComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (pinning)
        return;
    if (const auto target = targetAt (e.position); ! (target == pressed))   // Ziehen spielt das nächste Ziel
    {
        releaseAll();
        press (target);
    }
}

void TonnetzComponent::mouseUp (const juce::MouseEvent&)
{
    releaseAll();
    pinning = false;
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

void TonnetzComponent::paint (juce::Graphics& g)
{
    using namespace juce;
    g.fillAll (background);
    if (nodes.empty())
        return;

    const auto sounding = theory::findTriads (view.activePcs());
    const auto isSounding = [&sounding] (const theory::Triad& t) { return std::find (sounding.begin(), sounding.end(), t) != sounding.end(); };
    const float radius = spacing * 0.27f;
    const int rootA = theory::fifthIndex (view.root);
    // Liegt dieser Pfad-Eintrag genau hier? n ist der Grundton-Knoten des Dreiecks oder der Kante bzw. der Knoten selbst.
    const auto liesAt = [rootA] (const theory::PathChord& c, const Node& n, theory::Triad::Part part, bool minor)
    {
        return c.a - rootA == n.a && c.b == n.b && c.triad.part == part && c.triad.minor == minor;
    };
    const auto pathAlpha = [this] (size_t k) { return (float) (k + 1) / (float) view.path.size(); };   // ältere blasser

    // 1) Dreiecke: leitereigene leicht aufgehellt und mit Stufe beschriftet, klingende Akkorde kräftig.
    //    Pfad-Dreiecke tragen ihre Stufe immer (auch leiterfremd) und machen oben Platz für die Pfadnummer.
    for (const auto& t : triangles)
    {
        const auto triad = triadOf (t);
        const auto shape = shapeOf (t);
        const bool inScale = (view.scaleAbs & theory::triadMask (triad)) == theory::triadMask (triad);
        bool path = false;

        if (inScale)
        {
            g.setColour (Colours::white.withAlpha (0.05f));
            g.fillPath (shape);
        }
        for (size_t k = 0; k < view.path.size(); ++k)   // nur das Dreieck, an dem der Pfad-Akkord liegt
        {
            if (liesAt (view.path[k], nodes[(size_t) t.corners[0]], theory::Triad::whole, t.minor))
            {
                path = true;
                g.setColour (view.colours[pathColour].withAlpha (0.12f + 0.3f * pathAlpha (k)));
                g.fillPath (shape);
            }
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
        if (inScale || path)
        {
            // Dur-Dreiecke zeigen nach oben, Moll-Dreiecke nach unten; die Stufe rückt zur breiten Seite
            const auto c = centreOf (t).translated (0.0f, path ? spacing * (t.minor ? -0.13f : 0.13f) : 0.0f);
            g.setColour (isSounding (triad) ? Colours::black.withAlpha (0.8f) : Colours::white.withAlpha (path ? 0.75f : 0.5f));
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

        for (size_t k = 0; k < view.path.size(); ++k)   // Zweiklang im Pfad
            if (liesAt (view.path[k], n1, n1.b == n2.b ? theory::Triad::fifth : theory::Triad::third, n2.b < n1.b))
            {
                g.setColour (view.colours[pathColour].withAlpha (0.25f + 0.45f * pathAlpha (k)));
                g.drawLine ({ n1.pos, n2.pos }, spacing * 0.12f);
            }
    }

    paintPins (g);    // 3) fixierte Kanten und Dreiecke
    paintPath (g);    // 4) Akkordpfad: Pfeile in Spielreihenfolge

    // 5) Knoten: Tonfarbe, Grundton-Ring, Zustand (Klick/Fixiert/MIDI-Eingang), Fixier-Marke, Hover
    for (const auto& n : nodes)
    {
        const int p = pcOf (n), note = noteOf (n);
        const bool valid = note >= 0 && note <= 127;
        const bool inScale = theory::has (view.scaleAbs, p);
        const int state = view.pcState (p);
        int pinLevel = 0;
        if (view.pitchMode)
            pinLevel = valid ? view.pinned[(size_t) note] : 0;
        else
            for (int m = p; m < 128; m += 12)
                pinLevel = jmax (pinLevel, (int) view.pinned[(size_t) m]);

        auto fill = valid ? pcColour (p) : Colour (0xff3a3d44);
        if (! inScale)
            fill = fill.withMultipliedSaturation (0.3f).withMultipliedBrightness (0.38f);
        const float r = radius * (state != 0 ? 1.12f : 1.0f);

        if (state != 0)
        {
            g.setColour (view.stateColour (state).withAlpha (0.35f));
            g.fillEllipse (circle (n.pos, r * 1.55f));
        }
        if (pinLevel == 2)   // Eintrag, der gerade schrittweise klingt
        {
            g.setColour (view.colours[pinnedColour]);
            g.drawEllipse (circle (n.pos, r + 6.0f), 2.0f);
        }
        for (size_t k = 0; k < view.path.size(); ++k)   // Einzelton im Pfad
            if (liesAt (view.path[k], n, theory::Triad::tone, false))
            {
                g.setColour (view.colours[pathColour].withAlpha (0.25f + 0.45f * pathAlpha (k)));
                g.fillEllipse (circle (n.pos, r + spacing * 0.08f));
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

        if (pinLevel != 0)   // Fixier-Marke oben rechts am Knoten
        {
            const auto pin = circle (n.pos + Point<float> (r * 0.78f, -r * 0.78f), jmax (4.0f, r * 0.3f));
            g.setColour (view.colours[pinnedColour]);
            g.fillEllipse (pin);
            g.setColour (background);
            g.drawEllipse (pin, 1.5f);
        }
    }

    // 6) Pfadnummern über allem, damit die Reihenfolge immer lesbar bleibt
    if (! view.path.empty())
    {
        struct Badge
        {
            Point<float> pos;
            String text;
            bool newest = false;
        };
        std::vector<Badge> badges;   // gleiche Stelle -> eine Marke "1·3"
        for (size_t k = 0; k < view.path.size(); ++k)
        {
            const auto& c = view.path[k];
            const auto pos = pathPoint (c);
            const bool newest = k + 1 == view.path.size();
            const auto same = std::find_if (badges.begin(), badges.end(), [&pos] (const Badge& b) { return b.pos.getDistanceFrom (pos) < 1.0f; });
            if (same != badges.end())
            {
                same->text << theory::utf8 ("·") << String (k + 1);
                same->newest = same->newest || newest;
            }
            else
            {
                badges.push_back ({ pos, String (k + 1), newest });
            }
        }

        const auto font = Font (FontOptions (jmax (11.0f, spacing * 0.16f)).withStyle ("Bold"));   // lesbar, auch wenn das Gitter eng wird
        g.setFont (font);
        for (const auto& b : badges)
        {
            const float h = jmax (16.0f, spacing * 0.24f), w = jmax (h, GlyphArrangement::getStringWidth (font, b.text) + h * 0.5f);
            const auto box = Rectangle<float> (w, h).withCentre (b.pos);
            g.setColour (view.colours[pathColour]);
            g.fillRoundedRectangle (box, h * 0.5f);
            g.setColour (b.newest ? Colours::white : background);   // der zuletzt gespielte Akkord
            g.drawRoundedRectangle (box, h * 0.5f, b.newest ? 2.0f : 1.2f);
            g.setColour (Colours::black);
            g.drawText (b.text, box, Justification::centred, false);
        }
    }

    // 7) Namen der klingenden Akkorde oben links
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

void TonnetzComponent::paintPath (juce::Graphics& g)
{
    using namespace juce;
    if (view.path.size() < 2)
        return;

    std::vector<Point<float>> points;
    for (const auto& c : view.path)
        points.push_back (pathPoint (c));

    const float gap = juce::jmax (10.0f, spacing * 0.14f);   // Pfeile enden vor den Nummern
    for (size_t k = 1; k < points.size(); ++k)
    {
        const Line<float> segment (points[k - 1], points[k]);
        if (segment.getLength() < 2.0f * gap + 4.0f)
            continue;
        const Line<float> shortened (segment.getPointAlongLine (gap), segment.getPointAlongLine (segment.getLength() - gap));
        Path arrow;
        const float head = jmax (8.0f, spacing * 0.13f);
        arrow.addArrow (shortened, 2.5f, head, head);
        g.setColour (view.colours[pathColour].withAlpha (0.45f + 0.5f * (float) k / (float) (points.size() - 1)));
        g.fillPath (arrow);
    }
}

void TonnetzComponent::paintPins (juce::Graphics& g)
{
    using namespace juce;
    if (view.pins.empty())
        return;

    // Je Eintrag die Menge der Vergleichswerte (Tonhöhen bzw. Tonklassen) und ob er gerade schrittweise klingt
    std::vector<std::pair<std::set<int>, bool>> entries;
    for (const auto& entry : view.pins)
    {
        std::set<int> keys;
        for (const int note : entry)
            keys.insert (keyOf (theory::pc (note), note));
        entries.push_back ({ keys, view.pinStep >= 0 });
    }
    const auto nodeKey = [this] (int index) { const auto& n = nodes[(size_t) index]; return keyOf (pcOf (n), noteOf (n)); };
    const auto colour = view.colours[pinnedColour];

    for (const auto& t : triangles)
        for (const auto& [keys, current] : entries)
            if (keys.size() == 3 && keys == std::set<int> { nodeKey (t.corners[0]), nodeKey (t.corners[1]), nodeKey (t.corners[2]) })
            {
                const auto shape = shapeOf (t);
                g.setColour (colour.withAlpha (current ? 0.35f : 0.12f));
                g.fillPath (shape);
                g.setColour (colour);
                g.strokePath (shape, PathStrokeType (current ? 4.0f : 2.5f));
            }

    for (const auto& e : edges)
        for (const auto& [keys, current] : entries)
            if (keys.size() == 2 && keys == std::set<int> { nodeKey (e[0]), nodeKey (e[1]) })
            {
                g.setColour (colour);
                g.drawLine ({ nodes[(size_t) e[0]].pos, nodes[(size_t) e[1]].pos }, current ? 6.0f : 4.0f);
            }
}

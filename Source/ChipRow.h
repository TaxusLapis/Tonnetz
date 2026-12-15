#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Eine Reihe nummerierter Marken in Spielreihenfolge: Akkordpfad (mit Pfeilen) und fixierte Einträge.
// Passt nicht alles hinein, fallen die ältesten Marken weg und vorne steht "…".
class ChipRow final : public juce::Component, public juce::SettableTooltipClient
{
public:
    struct Chip
    {
        juce::String text;
        bool highlighted = false;   // zuletzt gespielter Akkord bzw. Eintrag, der gerade klingt
        bool operator== (const Chip&) const = default;
    };

    void setChips (std::vector<Chip> newChips, juce::Colour newColour, juce::String newEmptyText)
    {
        if (newChips == chips && newColour == colour && newEmptyText == emptyText)
            return;
        chips = std::move (newChips);
        colour = newColour;
        emptyText = std::move (newEmptyText);
        repaint();
    }

    bool arrows = false;
    std::function<void (int index)> onClick, onRightClick;

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        layout();
        const auto font = Font (FontOptions (13.0f));
        g.setFont (font);

        if (chips.empty())
        {
            g.setColour (Colours::white.withAlpha (0.45f));
            g.drawFittedText (emptyText, getLocalBounds().reduced (4, 0), Justification::centredLeft, 2, 0.85f);
            return;
        }
        if (first > 0)
        {
            g.setColour (Colours::white.withAlpha (0.5f));
            g.drawText (String::fromUTF8 ("…"), Rectangle<int> (0, 0, ellipsisWidth, getHeight()), Justification::centred, false);
        }
        for (size_t i = first; i < chips.size(); ++i)
        {
            const auto box = boxes[i];
            g.setColour (colour.withAlpha (chips[i].highlighted ? 0.95f : 0.22f));
            g.fillRoundedRectangle (box, 6.0f);
            g.setColour (colour);
            g.drawRoundedRectangle (box.reduced (0.5f), 6.0f, 1.0f);
            g.setColour (chips[i].highlighted ? Colours::black : Colours::white.withAlpha (0.9f));
            g.drawText (String (i + 1) + "  " + chips[i].text, box, Justification::centred, false);
            if (arrows && i + 1 < chips.size())
            {
                g.setColour (Colours::white.withAlpha (0.5f));
                g.drawText (String::fromUTF8 ("→"), Rectangle<float> (box.getRight(), 0.0f, (float) gapWidth(), (float) getHeight()),
                            Justification::centred, false);
            }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        layout();
        for (size_t i = first; i < chips.size(); ++i)
            if (boxes[i].contains (e.position))
            {
                const auto& callback = e.mods.isPopupMenu() ? onRightClick : onClick;
                if (callback != nullptr)
                    callback ((int) i);
                return;
            }
    }

private:
    void layout()   // Breite jeder Marke nach Text; von hinten auffüllen, damit die neuesten sichtbar bleiben
    {
        const auto font = juce::Font (juce::FontOptions (13.0f));
        boxes.assign (chips.size(), {});
        std::vector<float> widths;
        for (size_t i = 0; i < chips.size(); ++i)
            widths.push_back (juce::GlyphArrangement::getStringWidth (font, juce::String (i + 1) + "  " + chips[i].text) + 12.0f);

        const float available = (float) getWidth();
        float used = 0.0f;
        first = chips.size();
        while (first > 0)
        {
            const float next = used + widths[first - 1] + (first < chips.size() ? (float) gapWidth() : 0.0f);
            if (next + (first > 1 ? (float) ellipsisWidth : 0.0f) > available)
                break;
            used = next;
            --first;
        }

        float x = first > 0 ? (float) ellipsisWidth : 0.0f;
        for (size_t i = first; i < chips.size(); ++i)
        {
            boxes[i] = { x, 3.0f, widths[i], (float) getHeight() - 6.0f };
            x += widths[i] + (float) gapWidth();
        }
    }

    int gapWidth() const { return arrows ? 14 : 5; }   // zwischen Pfad-Marken steht ein Pfeil

    static constexpr int ellipsisWidth = 16;
    std::vector<Chip> chips;
    std::vector<juce::Rectangle<float>> boxes;
    size_t first = 0;
    juce::Colour colour;
    juce::String emptyText;
};

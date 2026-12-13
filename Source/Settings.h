#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_graphics/juce_graphics.h>

// Persönliche Einstellungen, die für alle Projekte gelten: die vier Zustandsfarben und die Griffbrett-Ausrichtung.
// Datei: %APPDATA%\Tonnetz\Tonnetz.settings. Über juce::SharedResourcePointer teilen sich alle
// geöffneten Tonnetz-Fenster ein einziges Objekt.
struct Settings
{
    Settings()
    {
        juce::PropertiesFile::Options options;
        options.applicationName = "Tonnetz";
        options.folderName = "Tonnetz";
        options.filenameSuffix = ".settings";
        options.osxLibrarySubFolder = "Application Support";
        file = std::make_unique<juce::PropertiesFile> (options);

        for (size_t i = 0; i < colours.size(); ++i)
            colours[i] = juce::Colour::fromString (file->getValue (keys[i], defaults[i].toString()));
        lowStringTop = file->getBoolValue ("fretboardLowStringTop", false);
        leftHanded = file->getBoolValue ("fretboardLeftHanded", false);
    }

    void setFretboardLayout (bool lowTop, bool lefty)
    {
        lowStringTop = lowTop;
        leftHanded = lefty;
        file->setValue ("fretboardLowStringTop", lowTop);
        file->setValue ("fretboardLeftHanded", lefty);
    }

    void setColour (size_t index, juce::Colour c)
    {
        colours[index] = c;
        file->setValue (keys[index], c.toString());   // wird kurz danach automatisch gespeichert
    }

    std::array<juce::Colour, 4> colours;   // geklickt, MIDI-Eingang, Akkord, Pfad
    bool lowStringTop = false;             // Griffbrett: tiefe Saite oben (Spielerblick) statt unten (Tabulatur)
    bool leftHanded = false;               // Griffbrett: Sattel rechts

private:
    static constexpr const char* keys[4] = { "colourClicked", "colourIncoming", "colourChord", "colourPath" };
    inline static const juce::Colour defaults[4] = { juce::Colour (0xffff3d7f), juce::Colour (0xff2ec4ff),
                                                     juce::Colour (0xffffc23d), juce::Colour (0xffa98bff) };
    std::unique_ptr<juce::PropertiesFile> file;
};

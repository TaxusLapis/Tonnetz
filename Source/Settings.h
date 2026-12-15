#pragma once

#include "Strings.h"
#include <juce_data_structures/juce_data_structures.h>
#include <juce_graphics/juce_graphics.h>

// Persönliche Einstellungen, die für alle Projekte gelten: Sprache, die fünf Zustandsfarben und die
// Griffbrett-Ausrichtung. Datei: %APPDATA%\Tonnetz\Tonnetz.settings (Mac: ~/Library/Application Support/Tonnetz).
// Über juce::SharedResourcePointer teilen sich alle geöffneten Tonnetz-Instanzen ein einziges Objekt;
// eine zweite PropertiesFile auf dieselbe Datei würde die Werte der ersten überschreiben.
struct Settings
{
    static constexpr size_t numColours = 5;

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

        // Beim ersten Start die Sprache des Betriebssystems; eine gelöschte eigene Sprache fällt darauf zurück.
        if (! i18n::setCurrent (file->getValue ("language", i18n::systemLanguage())))
            i18n::setCurrent (i18n::systemLanguage());
    }

    void setLanguage (const juce::String& code)
    {
        if (i18n::setCurrent (code))
            file->setValue ("language", code);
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

    std::array<juce::Colour, numColours> colours;   // geklickt, MIDI-Eingang, Akkord, Pfad, fixiert
    bool lowStringTop = false;                       // Griffbrett: tiefe Saite oben (Spielerblick) statt unten (Tabulatur)
    bool leftHanded = false;                         // Griffbrett: Sattel rechts

private:
    static constexpr const char* keys[numColours] = { "colourClicked", "colourIncoming", "colourChord", "colourPath", "colourPinned" };
    inline static const juce::Colour defaults[numColours] = { juce::Colour (0xffff3d7f), juce::Colour (0xff2ec4ff),
                                                              juce::Colour (0xffffc23d), juce::Colour (0xffa98bff),
                                                              juce::Colour (0xff4ee38a) };
    std::unique_ptr<juce::PropertiesFile> file;
};

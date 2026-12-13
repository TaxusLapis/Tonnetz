#pragma once

#include "Theory.h"

// Skalen-Bibliothek wie die Preset-Verwaltung eines Synthesizers:
// Werks-Skalen sind fest eingebaut und schreibgeschützt, eigene Skalen liegen als JSON-Dateien in
// Dokumente\Tonnetz\Skalen\<Kategorie>\<Name>.json. Der Unterordner ist die Kategorie.
class ScaleLibrary
{
public:
    explicit ScaleLibrary (juce::File userFolder = defaultFolder());
    static juce::File defaultFolder();

    void refresh();                                                    // Ordner neu einlesen
    const std::vector<theory::Scale>& scales() const { return list; }  // nach Kategorie gruppiert
    int indexOf (const theory::Scale&) const;                          // -1 = nicht (mehr) in der Bibliothek
    bool contains (const juce::String& category, const juce::String& name) const;

    juce::Result save (const theory::Scale&);   // überschreibt eine gleichnamige Skala
    juce::Result remove (const theory::Scale&); // verschiebt die Datei in den Papierkorb
    juce::Result rename (const theory::Scale& old, const juce::String& newName, const juce::String& newCategory);

private:
    juce::File fileFor (const juce::String& category, const juce::String& name) const;

    juce::File folder;
    std::vector<theory::Scale> list;
};

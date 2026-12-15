#pragma once

#include <juce_core/juce_core.h>
#include <optional>
#include <utility>
#include <vector>

// Sprachen der Oberfläche. Jede Sprache ist eine JSON-Datei mit einer Tabelle "Schlüssel -> Text":
//   { "language": "Deutsch", "code": "de", "strings": { "header.key": "Tonart", ... } }
// Deutsch und Englisch sind eingebaut (Resources/Sprachen). Weitere Sprachen legt man als JSON-Datei in
// Dokumente/Tonnetz/Sprachen ab; eine Datei mit dem Code einer vorhandenen Sprache ersetzt einzelne Texte.
// Platzhalter in geschweiften Klammern ({name}) werden beim Abruf ersetzt.
// Fehlt ein Text, gilt der englische, dann der deutsche, zuletzt der Schlüssel selbst.
namespace i18n
{
struct Language
{
    juce::String code, name;
    bool builtIn = false;
};

using Values = std::vector<std::pair<juce::String, juce::String>>;

juce::String tr (const juce::String& key);
juce::String tr (const juce::String& key, const Values&);

std::vector<Language> languages();          // eingebaute zuerst, dann eigene, nach Namen sortiert
juce::String current();                      // Code der aktiven Sprache
bool setCurrent (const juce::String& code);  // false: unbekannter Code, die Sprache bleibt
juce::String systemLanguage();               // Sprache des Betriebssystems, falls vorhanden, sonst Englisch
int version();                               // zählt bei jedem Sprachwechsel hoch: Oberflächen setzen ihre Texte neu

juce::File userFolder();                     // Dokumente/Tonnetz/Sprachen
void setUserFolder (const juce::File&);      // nur für die Tests
void reload();                               // eigene Sprachdateien neu einlesen
juce::Result exportTemplates();              // Ordner anlegen, Vorlagen (de.json, en.json) und Hinweis hineinlegen

// Für die Tests: alle Schlüssel einer Sprache und der eingebaute Text ohne Rückfall
juce::StringArray keys (const juce::String& code);
std::optional<juce::String> lookup (const juce::String& code, const juce::String& key);

// Anzeige der Werks-Kategorien ("Ableton · Diatonisch") in der aktiven Sprache; eigene Kategorien bleiben, wie sie sind.
juce::String scaleCategory (const juce::String& category);
} // namespace i18n

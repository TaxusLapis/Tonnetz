#include "Strings.h"
#include "Theory.h"
#include "TonnetzLanguages.h"   // eingebaute Sprachdateien, erzeugt aus Resources/Sprachen (CMake: juce_add_binary_data)

#include <atomic>
#include <map>

namespace i18n
{
namespace
{
using Table = std::map<juce::String, juce::String>;

struct Registry
{
    juce::ReadWriteLock lock;
    std::map<juce::String, Table> tables;   // Sprachcode -> Schlüssel -> Text
    std::vector<Language> list;
    juce::String active = "de";
    juce::File folder;                      // leer = Dokumente/Tonnetz/Sprachen
    std::atomic<int> changes { 0 };
    bool loaded = false;
};

Registry& registry()
{
    static Registry r;
    return r;
}

struct Parsed
{
    juce::String code, name;
    Table strings;
};

const juce::String codeChars = "abcdefghijklmnopqrstuvwxyz0123456789-_";

// Sprachdateien können von Hand bearbeitet worden sein: Unbrauchbares wird übersprungen.
std::optional<Parsed> parse (const juce::String& text, const juce::String& fallbackCode)
{
    const auto json = juce::JSON::parse (text);
    auto* strings = json["strings"].getDynamicObject();
    if (strings == nullptr)
        return std::nullopt;

    Parsed p;
    p.code = json["code"].toString().trim().toLowerCase();
    if (p.code.isEmpty())
        p.code = fallbackCode.trim().toLowerCase();
    if (p.code.isEmpty() || ! p.code.containsOnly (codeChars))
        return std::nullopt;

    p.name = json["language"].toString().trim();
    if (p.name.isEmpty())
        p.name = p.code;

    for (const auto& property : strings->getProperties())
        if (property.value.isString())
            p.strings[property.name.toString()] = property.value.toString();
    return p;
}

std::vector<std::pair<juce::String, juce::String>> builtInFiles()   // Dateiname, Inhalt
{
    return { { "de.json", juce::String::fromUTF8 (TonnetzLanguages::de_json, TonnetzLanguages::de_jsonSize) },
             { "en.json", juce::String::fromUTF8 (TonnetzLanguages::en_json, TonnetzLanguages::en_jsonSize) } };
}

juce::File folderOf (const Registry& r)
{
    if (r.folder != juce::File())
        return r.folder;
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Tonnetz").getChildFile ("Sprachen");
}

void loadLocked (Registry& r)
{
    r.tables.clear();
    r.list.clear();

    for (const auto& [fileName, text] : builtInFiles())
        if (auto p = parse (text, fileName.upToFirstOccurrenceOf (".", false, false)))
        {
            r.tables[p->code] = p->strings;
            r.list.push_back ({ p->code, p->name, true });
        }

    std::vector<Language> custom;
    auto files = folderOf (r).findChildFiles (juce::File::findFiles, false, "*.json");
    files.sort();
    for (const auto& file : files)
        if (auto p = parse (file.loadFileAsString(), file.getFileNameWithoutExtension()))
        {
            auto& table = r.tables[p->code];   // gleicher Code: einzelne Texte ersetzen
            for (const auto& [key, text] : p->strings)
                table[key] = text;

            const auto known = [&p] (const Language& l) { return l.code == p->code; };
            if (std::none_of (r.list.begin(), r.list.end(), known) && std::none_of (custom.begin(), custom.end(), known))
                custom.push_back ({ p->code, p->name, false });
        }

    std::sort (custom.begin(), custom.end(), [] (const auto& x, const auto& y) { return x.name.compareNatural (y.name) < 0; });
    r.list.insert (r.list.end(), custom.begin(), custom.end());

    if (r.tables.find (r.active) == r.tables.end())
        r.active = "en";
    r.loaded = true;
}

Registry& loaded()
{
    auto& r = registry();
    {
        const juce::ScopedReadLock sl (r.lock);
        if (r.loaded)
            return r;
    }
    const juce::ScopedWriteLock sl (r.lock);
    if (! r.loaded)
        loadLocked (r);
    return r;
}

const juce::String* find (const Registry& r, const juce::String& code, const juce::String& key)
{
    if (const auto t = r.tables.find (code); t != r.tables.end())
        if (const auto s = t->second.find (key); s != t->second.end())
            return &s->second;
    return nullptr;
}
} // namespace

juce::String tr (const juce::String& key)
{
    auto& r = loaded();
    const juce::ScopedReadLock sl (r.lock);
    for (const auto& code : { r.active, juce::String ("en"), juce::String ("de") })
        if (const auto* text = find (r, code, key))
            return *text;
    return key;   // fällt in der Oberfläche auf und wird von den Tests gefunden
}

juce::String tr (const juce::String& key, const Values& values)
{
    auto text = tr (key);
    for (const auto& [name, value] : values)
        text = text.replace ("{" + name + "}", value);
    return text;
}

std::vector<Language> languages()
{
    auto& r = loaded();
    const juce::ScopedReadLock sl (r.lock);
    return r.list;
}

juce::String current()
{
    auto& r = loaded();
    const juce::ScopedReadLock sl (r.lock);
    return r.active;
}

bool setCurrent (const juce::String& code)
{
    auto& r = loaded();
    const juce::ScopedWriteLock sl (r.lock);
    if (r.tables.find (code) == r.tables.end())
        return false;
    if (code != r.active)
    {
        r.active = code;
        ++r.changes;
    }
    return true;
}

juce::String systemLanguage()
{
    auto& r = loaded();
    const juce::ScopedReadLock sl (r.lock);
    for (auto code : { juce::SystemStats::getDisplayLanguage(), juce::SystemStats::getUserLanguage() })
    {
        code = code.toLowerCase().upToFirstOccurrenceOf ("-", false, false).upToFirstOccurrenceOf ("_", false, false);
        if (r.tables.find (code) != r.tables.end())
            return code;
    }
    return "en";
}

int version()
{
    return registry().changes.load();
}

juce::File userFolder()
{
    auto& r = registry();
    const juce::ScopedReadLock sl (r.lock);
    return folderOf (r);
}

void setUserFolder (const juce::File& folder)
{
    auto& r = registry();
    const juce::ScopedWriteLock sl (r.lock);
    r.folder = folder;
    loadLocked (r);
    ++r.changes;
}

void reload()
{
    auto& r = registry();
    const juce::ScopedWriteLock sl (r.lock);
    loadLocked (r);
    ++r.changes;
}

juce::Result exportTemplates()
{
    const auto folder = userFolder();
    const auto templates = folder.getChildFile ("Vorlagen");   // Unterordner: wird nicht als Sprache eingelesen
    if (! templates.createDirectory())
        return juce::Result::fail (folder.getFullPathName());

    bool ok = true;
    for (const auto& [fileName, text] : builtInFiles())
        ok = templates.getChildFile (fileName).replaceWithText (text) && ok;

    const auto hint = theory::utf8 (
        "Tonnetz – Sprachen / Languages\n"
        "\n"
        "DEUTSCH\n"
        "Jede JSON-Datei in diesem Ordner ist eine Sprache der Oberfläche. So entsteht eine neue Sprache:\n"
        "1. Vorlagen/en.json oder Vorlagen/de.json hierher kopieren und umbenennen, z. B. in fr.json.\n"
        "2. Oben \"language\" (Anzeigename, z. B. \"Français\") und \"code\" (z. B. \"fr\") ändern.\n"
        "3. Die Texte rechts vom Doppelpunkt übersetzen. Die Schlüssel links und Platzhalter wie {name} bleiben.\n"
        "4. In Tonnetz unter \"Einstellungen…\" die Sprache wählen. Die Liste wird dabei neu eingelesen.\n"
        "Fehlende Texte erscheinen auf Englisch. Eine Datei mit dem Code \"de\" oder \"en\" ersetzt einzelne\n"
        "eingebaute Texte. Die Vorlagen schreibt Tonnetz bei jedem Öffnen dieses Ordners neu.\n"
        "\n"
        "ENGLISH\n"
        "Every JSON file in this folder is a language of the interface. To add a language:\n"
        "1. Copy Vorlagen/en.json or Vorlagen/de.json into this folder and rename it, e.g. to fr.json.\n"
        "2. At the top, change \"language\" (display name, e.g. \"Français\") and \"code\" (e.g. \"fr\").\n"
        "3. Translate the texts right of the colon. Keep the keys on the left and placeholders such as {name}.\n"
        "4. In Tonnetz, open \"Settings…\" and choose the language. The list is read again at that moment.\n"
        "Missing texts appear in English. A file with the code \"de\" or \"en\" replaces single built-in texts.\n"
        "Tonnetz rewrites the templates every time it opens this folder.\n");
    ok = folder.getChildFile ("LIESMICH - README.txt").replaceWithText (hint) && ok;
    return ok ? juce::Result::ok() : juce::Result::fail (folder.getFullPathName());
}

juce::StringArray keys (const juce::String& code)
{
    auto& r = loaded();
    const juce::ScopedReadLock sl (r.lock);
    juce::StringArray result;
    if (const auto t = r.tables.find (code); t != r.tables.end())
        for (const auto& entry : t->second)
            result.add (entry.first);
    return result;
}

std::optional<juce::String> lookup (const juce::String& code, const juce::String& key)
{
    auto& r = loaded();
    const juce::ScopedReadLock sl (r.lock);
    if (const auto* text = find (r, code, key))
        return *text;
    return std::nullopt;
}

juce::String scaleCategory (const juce::String& category)
{
    // Je Werks-Kategorie eine ihrer Skalen (Major, Whole Tone, Minor Blues, Harmonic Minor, Hirajoshi)
    static const std::pair<size_t, const char*> factory[] = { { 0, "category.diatonic" }, { 7, "category.symmetric" },
                                                              { 10, "category.pentatonic" }, { 13, "category.variants" },
                                                              { 24, "category.asian" } };
    for (const auto& [index, key] : factory)
        if (category == theory::factoryScales()[index].category)
            return tr (key);
    return category;
}
} // namespace i18n

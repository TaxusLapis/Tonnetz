#include "ScaleLibrary.h"

namespace
{
const juce::String reservedPrefix = "Ableton";
const juce::String illegalChars = "<>:\"/\\|?*";   // unter Windows in Datei- und Ordnernamen verboten

juce::Result validate (const juce::String& name, const juce::String& category)
{
    using theory::utf8;
    if (name.trim().isEmpty())
        return juce::Result::fail ("Bitte einen Namen eingeben.");
    if (category.trim().isEmpty())
        return juce::Result::fail ("Bitte eine Kategorie eingeben.");
    if (category.trim().startsWithIgnoreCase (reservedPrefix))
        return juce::Result::fail (utf8 ("Kategorien, die mit „Ableton“ beginnen, sind für die Werks-Skalen reserviert."));
    if (name.containsAnyOf (illegalChars) || category.containsAnyOf (illegalChars))
        return juce::Result::fail (utf8 ("Name und Kategorie dürfen diese Zeichen nicht enthalten: ") + illegalChars);
    return juce::Result::ok();
}

// Dateien können von Hand bearbeitet worden sein: alles prüfen, Defektes überspringen.
std::optional<theory::Scale> load (const juce::File& file, const juce::String& category)
{
    const auto json = juce::JSON::parse (file);
    const auto* notes = json["notes"].getArray();
    if (notes == nullptr)
        return std::nullopt;

    theory::PcMask mask = 1;
    for (const auto& n : *notes)
    {
        if (! (n.isInt() || n.isInt64() || n.isDouble()))
            return std::nullopt;
        const int degree = (int) n;
        if (degree < 0 || degree > 11)
            return std::nullopt;
        mask |= 1 << degree;
    }

    auto name = json["name"].toString().trim();
    if (name.isEmpty())
        name = file.getFileNameWithoutExtension();
    return theory::Scale { name, category, mask };
}

void removeIfEmpty (const juce::File& dir)
{
    if (dir.isDirectory() && dir.findChildFiles (juce::File::findFilesAndDirectories, false).isEmpty())
        dir.deleteFile();
}
} // namespace

ScaleLibrary::ScaleLibrary (juce::File userFolder) : folder (std::move (userFolder))
{
    refresh();
}

juce::File ScaleLibrary::defaultFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Tonnetz").getChildFile ("Skalen");
}

void ScaleLibrary::refresh()
{
    list.clear();

    juce::StringArray categories;
    for (const auto& s : theory::factoryScales())
        categories.addIfNotAlreadyThere (s.category);
    for (const auto& c : categories)
        for (const auto& s : theory::factoryScales())
            if (s.category == c)
                list.push_back (s);

    std::vector<theory::Scale> user;
    for (const auto& dir : folder.findChildFiles (juce::File::findDirectories, false))
        if (! dir.getFileName().startsWithIgnoreCase (reservedPrefix))
            for (const auto& file : dir.findChildFiles (juce::File::findFiles, false, "*.json"))
                if (auto s = load (file, dir.getFileName()))
                    user.push_back (*s);

    std::sort (user.begin(), user.end(), [] (const theory::Scale& a, const theory::Scale& b)
    {
        if (const int c = a.category.compareNatural (b.category); c != 0)
            return c < 0;
        return a.name.compareNatural (b.name) < 0;
    });
    list.insert (list.end(), user.begin(), user.end());
}

int ScaleLibrary::indexOf (const theory::Scale& scale) const
{
    for (size_t i = 0; i < list.size(); ++i)
    {
        const auto& s = list[i];
        if (scale.isFactory() ? s.factoryIndex == scale.factoryIndex
                              : (! s.isFactory() && s.category == scale.category && s.name == scale.name))
            return (int) i;
    }
    return -1;
}

bool ScaleLibrary::contains (const juce::String& category, const juce::String& name) const
{
    return indexOf (theory::Scale { name, category }) >= 0;
}

juce::File ScaleLibrary::fileFor (const juce::String& category, const juce::String& name) const
{
    return folder.getChildFile (category.trim()).getChildFile (name.trim() + ".json");
}

juce::Result ScaleLibrary::save (const theory::Scale& s)
{
    if (auto r = validate (s.name, s.category); r.failed())
        return r;

    const auto file = fileFor (s.category, s.name);
    if (auto r = file.getParentDirectory().createDirectory(); r.failed())
        return juce::Result::fail ("Ordner konnte nicht angelegt werden: " + file.getParentDirectory().getFullPathName());

    juce::Array<juce::var> notes;
    for (int d = 0; d < 12; ++d)
        if (d == 0 || theory::has (s.mask, d))
            notes.add (d);

    auto* object = new juce::DynamicObject();
    object->setProperty ("name", s.name.trim());
    object->setProperty ("notes", notes);

    if (! file.replaceWithText (juce::JSON::toString (juce::var (object))))
        return juce::Result::fail ("Datei konnte nicht geschrieben werden: " + file.getFullPathName());

    refresh();
    return juce::Result::ok();
}

juce::Result ScaleLibrary::remove (const theory::Scale& s)
{
    const auto file = fileFor (s.category, s.name);
    if (s.isFactory() || ! file.existsAsFile())
        return juce::Result::fail (theory::utf8 ("Diese Skala ist keine gespeicherte eigene Skala."));
    if (! file.moveToTrash())
        return juce::Result::fail ("Datei konnte nicht in den Papierkorb verschoben werden: " + file.getFullPathName());

    removeIfEmpty (file.getParentDirectory());
    refresh();
    return juce::Result::ok();
}

juce::Result ScaleLibrary::rename (const theory::Scale& old, const juce::String& newName, const juce::String& newCategory)
{
    if (auto r = validate (newName, newCategory); r.failed())
        return r;
    if (old.category == newCategory.trim() && old.name == newName.trim())
        return juce::Result::ok();
    if (contains (newCategory.trim(), newName.trim()))
        return juce::Result::fail (theory::utf8 ("Eine Skala mit diesem Namen gibt es in dieser Kategorie schon."));

    auto renamed = old;
    renamed.name = newName.trim();
    renamed.category = newCategory.trim();
    if (auto r = save (renamed); r.failed())
        return r;

    const auto oldFile = fileFor (old.category, old.name);
    oldFile.deleteFile();   // Inhalt steckt bereits in der neuen Datei
    removeIfEmpty (oldFile.getParentDirectory());
    refresh();
    return juce::Result::ok();
}

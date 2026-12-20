// Selbsttests: prüfen die Musiktheorie, die Sprachen, die Skalen-Bibliothek, Akkordpfad, Fixieren und den
// MIDI-Fluss ohne DAW. Aufruf: TonnetzTests[.exe] [Ordner für Bildschirmfotos]

#include "../Source/Theory.h"
#include "../Source/ScaleLibrary.h"
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/SequencerPanel.h"
#include "../Source/Strings.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>
#include <regex>
#include <set>

namespace
{
int failures = 0;

void check (bool ok, const char* what, int line)
{
    if (! ok)
    {
        ++failures;
        std::cout << "FEHLER (Zeile " << line << "): " << what << "\n";
    }
}
#define CHECK(condition) check ((condition), #condition, __LINE__)

void testTheory()
{
    using namespace theory;
    const auto& f = factoryScales();

    CHECK (f.size() == 35);
    CHECK (f[0].name == "Major" && f[0].mask == 0b101010110101);
    CHECK (f[13].name == "Harmonic Minor" && f[34].name == "Messiaen 7");
    for (const auto& s : f)
        CHECK (has (s.mask, 0));

    // Schreibweise: passende Vorzeichen je Tonart
    const auto cDur = spell (0, f[0].mask);
    CHECK (noteName (10, cDur, true) == "B" && noteName (8, cDur, true) == "As" && noteName (6, cDur, true) == "Fis");
    const auto dDur = spell (2, f[0].mask);
    CHECK (noteName (6, dDur, true) == "Fis" && noteName (1, dDur, true) == "Cis" && noteName (6, dDur, false) == "F#");
    const auto desDur = spell (1, f[0].mask);   // Des-Dur (5 b) statt Cis-Dur (7 #)
    CHECK (noteName (1, desDur, true) == "Des" && noteName (6, desDur, true) == "Ges");
    const auto fDur = spell (5, f[0].mask);
    CHECK (noteName (10, fDur, true) == "B" && noteName (10, fDur, false) == "Bb");
    const auto hDur = spell (11, f[0].mask);
    CHECK (noteName (11, hDur, true) == "H" && noteName (3, hDur, true) == "Dis" && noteName (11, hDur, false) == "B");
    const auto esMoll = spell (3, f[1].mask);
    CHECK (noteName (3, esMoll, true) == "Es" && noteName (11, esMoll, true) == "Ces");
    CHECK (noteName (4, esMoll, true) == "E" && noteName (4, esMoll, false) == "E");   // leiterfremd, weiße Taste
    const auto gisMoll = spell (8, f[1].mask);  // gis-Moll (5 #) statt as-Moll (7 b)
    CHECK (noteName (8, gisMoll, true) == "Gis");
    const auto gisHarm = spell (8, f[13].mask); // Leitton von gis-Moll harmonisch ist Fisis
    CHECK (noteName (7, gisHarm, true) == "Fisis" && noteName (7, gisHarm, false) == "F##");
    const auto aGanzton = spell (9, f[7].mask);
    CHECK (noteName (1, aGanzton, true) == "Cis" && noteName (5, aGanzton, true) == "F");

    // Dreiklänge, Namen, Stufen
    const auto cmaj7 = findTriads ((1 << 0) | (1 << 4) | (1 << 7) | (1 << 11));
    CHECK ((cmaj7.size() == 2 && cmaj7[0] == Triad { 0, false } && cmaj7[1] == Triad { 4, true }));
    CHECK (findTriads ((1 << 0) | (1 << 3) | (1 << 6)).empty());   // vermindert ist kein Tonnetz-Dreieck
    CHECK (chordName ({ 9, true }, cDur, true) == "a-Moll" && chordName ({ 9, true }, cDur, false) == "Am");
    CHECK (chordName ({ 6, false }, dDur, true) == "Fis-Dur" && chordName ({ 10, false }, fDur, true) == "B-Dur");
    CHECK (romanNumeral ({ 3, false }, 0) == utf8 ("♭III") && romanNumeral ({ 7, true }, 0) == "v");
    CHECK (romanNumeral ({ 5, false }, 0) == "IV" && romanNumeral ({ 2, true }, 7) == "v");

    // Tonart-Erkennung
    std::array<float, 12> gDur {};
    for (const int p : { 7, 9, 11, 0, 2, 4, 6 })
        gDur[(size_t) p] = 1;
    gDur[7] = 3; gDur[11] = 2; gDur[2] = 2;
    auto key = detectKey (gDur);
    CHECK (key && key->root == 7 && ! key->minor);

    std::array<float, 12> aMoll {};
    for (const int p : { 9, 11, 0, 2, 4, 5, 7 })
        aMoll[(size_t) p] = 1;
    aMoll[9] = 3; aMoll[0] = 2; aMoll[4] = 2;
    key = detectKey (aMoll);
    CHECK (key && key->root == 9 && key->minor);
    CHECK (! detectKey ({}));

    // Formeln im Designer
    CHECK (parseFormula ("2-1-2-2-1-3-1") == f[13].mask);
    CHECK (parseFormula ("0 2 3 5 7 8 11") == f[13].mask);
    CHECK (parseFormula ("2 2 1 2 2 2") == f[0].mask);   // letzter Schritt darf fehlen
    CHECK (! parseFormula ("2-2-2-2-2-2-2"));           // 14 Halbtöne sind mehr als eine Oktave
    CHECK (! parseFormula ("0 2 13") && ! parseFormula ("abc") && ! parseFormula (""));
    CHECK (formatSteps (f[0].mask) == "2-2-1-2-2-2-1" && formatSteps (1) == "12");
    CHECK (formatDegrees (f[13].mask) == "0 2 3 5 7 8 11");

    // Notennamen mit Oktave (Ableton: C3 = 60) und Gitarrenstimmungen
    CHECK (noteNameWithOctave (60, cDur, true) == "C3" && noteNameWithOctave (40, cDur, true) == "E1");
    const auto gesDur = spell (6, f[0].mask);   // Ces klingt wie H2, die Oktave gehört zum Buchstaben C
    CHECK (noteNameWithOctave (59, gesDur, true) == "Ces3" && parseNote ("Ces3", true) == 59);
    CHECK (parseNote ("E1", true) == 40 && parseNote ("H2", true) == 59 && parseNote ("B2", true) == 58);
    CHECK (parseNote ("B2", false) == 59 && parseNote ("Bb2", false) == 58 && parseNote ("Es-1", true) == 15);
    CHECK (parseNote ("Fis2", true) == 54 && parseNote ("f#2", false) == 54 && parseNote ("As1", true) == 44);
    CHECK (! parseNote ("E", true) && ! parseNote ("X2", true) && ! parseNote ("G9", true) && ! parseNote ("Cisisis2", true));

    const auto& tunings = guitarTunings();
    CHECK ((tunings.front().notes == std::vector<int> { 40, 45, 50, 55, 59, 64 }));
    CHECK (formatTuning (tunings.front().notes, true) == "E1 A1 D2 G2 H2 E3");
    CHECK (formatTuning (tunings.front().notes, false) == "E1 A1 D2 G2 B2 E3");
    CHECK (stringName (59, true) == "H2" && stringName (39, true) == "Es1" && stringName (39, false) == "Eb1");
    for (const auto& t : tunings)   // jede Stimmung übersteht Schreiben und Wiedereinlesen, in beiden Sprachen
        for (const bool german : { true, false })
            CHECK (parseTuning (formatTuning (t.notes, german), german) == t.notes);
    CHECK (! parseTuning ("", true) && ! parseTuning ("E1 Q2", true) && ! parseTuning ("E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1", true));
}

// Akkordpfad: Reihenfolge, Lage im Gitter und Verhalten beim Tonartwechsel
void testChordPath()
{
    using namespace theory;
    CHECK (fifthIndex (0) == 0 && fifthIndex (7) == 1 && fifthIndex (5) == -1 && fifthIndex (6) == 6 && fifthIndex (1) == -5);

    // Jedes gewählte Dreieck enthält die richtigen Töne und liegt im sichtbaren Fenster um den Grundton
    for (int root = 0; root < 12; ++root)
        for (int r = 0; r < 12; ++r)
            for (const bool minor : { false, true })
            {
                const auto c = nearestChord ({ r, minor }, root, { (double) fifthIndex (root), 0.0 });
                CHECK (pc (7 * c.a + 4 * c.b) == r && inWindow (c, root) && c.triad.minor == minor);
            }

    const Triad C { 0, false }, a { 9, true }, F { 5, false }, G { 7, false };
    ChordPath p;
    for (const auto& t : { C, a, F, G })   // jeder Akkord einzeln gespielt und losgelassen
    {
        CHECK (p.update ({ t }, {}, 0));
        p.update ({}, {}, 0);
    }
    CHECK (p.chords.size() == 4 && p.chords[0].triad == C && p.chords[1].triad == a && p.chords[2].triad == F && p.chords[3].triad == G);
    CHECK ((p.chords[0] == PathChord { C, 0, 0 }));   // der erste Akkord liegt am Grundton in der Bildmitte
    const auto gap = [] (const PathChord& x, const PathChord& y)
    {
        const auto p1 = latticeCentre (x), p2 = latticeCentre (y);
        return std::hypot (p1.x - p2.x, p1.y - p2.y);
    };
    CHECK (gap (p.chords[0], p.chords[1]) < 0.6 && gap (p.chords[1], p.chords[2]) < 0.6);   // Nachbardreiecke

    CHECK (! p.update ({}, {}, 0));          // nichts Neues
    CHECK (p.update ({ G }, {}, 0) == false); // derselbe Akkord direkt noch einmal kommt nicht doppelt hinein
    p.update ({}, {}, 0);

    // Tonartwechsel nach G-Dur: dieselben Akkorde in derselben Reihenfolge, als Ganzes um eine Periode
    // des Gitters verschoben (oder gar nicht), alle im Fenster um G, Stufen jetzt IV ii ♭VII I
    const auto before = p.chords;
    p.update ({}, {}, 7);
    CHECK (p.chords.size() == 4);
    const int da = p.chords[0].a - before[0].a, db = p.chords[0].b - before[0].b;
    CHECK (pc (7 * da + 4 * db) == 0);
    for (size_t i = 0; i < p.chords.size(); ++i)
    {
        const auto& c = p.chords[i];
        CHECK (c.triad == before[i].triad && c.a - before[i].a == da && c.b - before[i].b == db);
        CHECK (pc (7 * c.a + 4 * c.b) == c.triad.root && inWindow (c, 7));
    }
    CHECK (romanNumeral (C, 7) == "IV" && romanNumeral (a, 7) == "ii" && romanNumeral (F, 7) == utf8 ("♭VII") && romanNumeral (G, 7) == "I");

    for (const int root : { 6, 1, 11, 3 })   // auch weite Wechsel halten den Pfad im Bild
    {
        p.update ({}, {}, root);
        for (const auto& c : p.chords)
            CHECK (inWindow (c, root) && pc (7 * c.a + 4 * c.b) == c.triad.root);
    }

    // Ein gedrücktes Dreieck wird genau dort eingetragen; zwei neue Dreiklänge auf einmal kommen beide hinein
    ChordPath q;
    const PathChord far { C, 4, -1 };
    q.update ({ C }, { far }, 0);
    CHECK (q.chords.size() == 1 && q.chords[0] == far);
    q.update ({ C, Triad { 4, true } }, {}, 0);   // Cmaj7: e-Moll kommt dazu
    CHECK (q.chords.size() == 2 && q.chords[1].triad == Triad ({ 4, true }));

    ChordPath r;   // höchstens 8 Akkorde, die ältesten fallen heraus
    for (int i = 0; i < 12; ++i)
    {
        r.update ({ Triad { pc (7 * i), false } }, {}, 0);
        r.update ({}, {}, 0);
    }
    CHECK (r.chords.size() == ChordPath::maxLength && r.chords.back().triad.root == pc (77) && r.chords.front().triad.root == pc (28));
    for (const auto& c : r.chords)
        CHECK (inWindow (c, 0));   // auch ein langer Quintenzirkel läuft nicht aus dem Bild
}

// Zweiklänge und Einzeltöne: Erkennung, Namen und Lage im Gitter, und was davon im Akkordpfad landet
void testShapes()
{
    using namespace theory;
    const auto mask = [] (std::initializer_list<int> pcs) { PcMask m = 0; for (const int p : pcs) m |= 1 << p; return m; };
    const auto s = spell (0, factoryScales()[0].mask);

    CHECK ((findShapes (mask ({ 0, 4, 7 })) == std::vector<Triad> { { 0, false } }));                       // Dreiklang geht vor
    CHECK ((findShapes (mask ({ 0, 7 })) == std::vector<Triad> { { 0, false, Triad::fifth } }));
    CHECK ((findShapes (mask ({ 5, 0 })) == std::vector<Triad> { { 5, false, Triad::fifth } }));            // Quarte = Quinte von unten
    CHECK ((findShapes (mask ({ 0, 4 })) == std::vector<Triad> { { 0, false, Triad::third } }));
    CHECK ((findShapes (mask ({ 9, 0 })) == std::vector<Triad> { { 9, true, Triad::third } }));
    CHECK ((findShapes (mask ({ 0, 2 })) == std::vector<Triad> { { 0, false, Triad::tone }, { 2, false, Triad::tone } }));   // keine Kante
    CHECK (findShapes (0).empty());

    CHECK (chordSymbol ({ 0, false, Triad::tone }, s, true) == utf8 ("♪C") && chordSymbol ({ 0, false, Triad::fifth }, s, true) == utf8 ("C–G"));
    CHECK (chordSymbol ({ 9, true, Triad::third }, s, true) == utf8 ("A–C") && chordSymbol ({ 9, true }, s, true) == "a");
    CHECK (describeNotes ({ 60, 64, 67 }, s, true) == "C" && describeNotes ({ 60 }, s, true) == "C3" && describeNotes ({ 60, 62 }, s, true) == utf8 ("C–D"));

    for (int root = 0; root < 12; ++root)   // auch Kanten und Knoten finden ihren Platz im sichtbaren Fenster
        for (const auto& t : { Triad { 4, false, Triad::fifth }, Triad { 4, false, Triad::third }, Triad { 4, true, Triad::third }, Triad { 4, false, Triad::tone } })
        {
            const auto c = nearestChord (t, root, { (double) fifthIndex (root), 0.0 });
            CHECK (c.triad == t && pc (7 * c.a + 4 * c.b) == 4 && inWindow (c, root));
        }
    const auto edge = latticeCentre ({ { 0, false, Triad::fifth }, 0, 0 }), node = latticeCentre ({ { 0, false, Triad::tone }, 2, 0 });
    CHECK (juce::exactlyEqual (edge.x, 0.5) && juce::exactlyEqual (edge.y, 0.0) && juce::exactlyEqual (node.x, 2.0));

    // Ein Akkord vom Keyboard baut sich Ton für Ton auf und ab: nur der fertige Akkord zählt
    PathInput input;
    CHECK (input.update (mask ({ 0 }), 1, false).empty());
    CHECK (input.update (mask ({ 0, 4 }), 2, false).empty());
    CHECK (input.update (mask ({ 0, 4, 7 }), 3, false).empty());
    const std::vector<Triad> c { { 0, false } };
    CHECK (input.update (mask ({ 0, 4, 7 }), 3, false) == c);
    for (int i = 0; i < 3; ++i)
        CHECK (input.update (mask ({ 0, 4 }), 3, false) == c);   // nur losgelassen: C–E ist kein neuer Eintrag
    input.update (0, 3, false);
    CHECK (input.update (0, 3, false).empty());
    CHECK ((input.update (mask ({ 7 }), 4, true) == std::vector<Triad> { { 7, false, Triad::tone } }));   // Mausklick zählt sofort
}

std::set<juce::String> placeholders (const juce::String& text)
{
    std::set<juce::String> result;
    for (int i = text.indexOfChar ('{'); i >= 0; i = text.indexOfChar (i + 1, '{'))
        result.insert (text.substring (i, text.indexOfChar (i, '}') + 1));
    return result;
}

// Sprachen: beide eingebauten Dateien vollständig, jeder Schlüssel aus dem Quelltext vorhanden, eigene Sprachen ladbar
void testLanguages()
{
    using theory::utf8;
    const auto de = i18n::keys ("de"), en = i18n::keys ("en");
    CHECK (de.size() > 100 && de == en);
    for (const auto& key : de)
    {
        const auto textDe = i18n::lookup ("de", key), textEn = i18n::lookup ("en", key);
        CHECK (textDe && textEn && textDe->isNotEmpty() && textEn->isNotEmpty());
        if (textDe && textEn && placeholders (*textDe) != placeholders (*textEn))
            std::cout << "  Platzhalter passen nicht: " << key << "\n";
        CHECK (textDe && textEn && placeholders (*textDe) == placeholders (*textEn));
    }

    // Jeder Schlüssel, den der Quelltext abruft, steht in beiden Sprachen
    const std::regex used (R"re("((?:header|tonnetz|keyboard|path|pins|strip|mode|names|settings|colour|designer|dialog|scale|category|library|fretboard|param|sequencer)\.[A-Za-z]+)")re");
    int found = 0;
    for (const auto& file : juce::File (TONNETZ_SOURCE_DIR).getChildFile ("Source").findChildFiles (juce::File::findFiles, false, "*.cpp;*.h"))
    {
        const auto text = file.loadFileAsString().toStdString();
        for (auto it = std::sregex_iterator (text.begin(), text.end(), used); it != std::sregex_iterator(); ++it)
        {
            ++found;
            const juce::String key ((*it)[1].str());
            if (! de.contains (key))
                std::cout << "  Schluessel fehlt: " << key << " (" << file.getFileName() << ")\n";
            CHECK (de.contains (key));
        }
    }
    CHECK (found > 100);
    for (const auto& t : theory::guitarTunings())
        CHECK (de.contains ("tuning." + t.id));

    CHECK (i18n::setCurrent ("en") && i18n::current() == "en" && i18n::tr ("header.key") == "Key");
    CHECK (i18n::tr ("designer.overwriteMessage", { { "name", "X" }, { "category", "Y" } }) == utf8 ("“X” already exists in the category “Y”. Overwrite?"));
    CHECK (i18n::scaleCategory (theory::factoryScales()[13].category) == utf8 ("Ableton · Variants"));
    CHECK (i18n::scaleCategory ("Exotisch") == "Exotisch");
    CHECK (! i18n::setCurrent ("xx") && i18n::current() == "en");
    CHECK (i18n::tr ("gibt.es.nicht") == "gibt.es.nicht");

    // Eigene Sprache und eigener Ersatztext aus dem Nutzerordner; Defektes wird übersprungen
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("TonnetzSprachen-" + juce::String (juce::Time::currentTimeMillis()));
    CHECK (dir.createDirectory().wasOk());
    CHECK (dir.getChildFile ("fr.json").replaceWithText (utf8 (R"({ "language": "Français", "code": "fr", "strings": { "header.key": "Tonalité", "designer.degreeTip": "Note à {n} demi-tons" } })")));
    CHECK (dir.getChildFile ("mein-deutsch.json").replaceWithText (R"({ "code": "de", "strings": { "header.detect": "Tonart raten" } })"));
    CHECK (dir.getChildFile ("kaputt.json").replaceWithText ("{ kaputt"));
    i18n::setUserFolder (dir);
    const auto list = i18n::languages();
    CHECK (list.size() == 3 && list[0].builtIn && list[1].builtIn && list[2].code == "fr" && list[2].name == utf8 ("Français") && ! list[2].builtIn);
    CHECK (i18n::setCurrent ("fr") && i18n::tr ("header.key") == utf8 ("Tonalité"));
    CHECK (i18n::tr ("header.detect") == "Detect key");   // fehlt im Französischen: Englisch
    CHECK (i18n::tr ("designer.degreeTip", { { "n", "3" } }) == utf8 ("Note à 3 demi-tons"));
    CHECK (i18n::setCurrent ("de") && i18n::tr ("header.detect") == "Tonart raten" && i18n::tr ("header.key") == "Tonart");

    CHECK (i18n::exportTemplates().wasOk());   // Vorlagen liegen im Unterordner und gelten nicht als Sprache
    CHECK (dir.getChildFile ("Vorlagen").getChildFile ("en.json").existsAsFile());
    CHECK (juce::JSON::parse (dir.getChildFile ("Vorlagen").getChildFile ("de.json"))["code"].toString() == "de");
    i18n::reload();
    CHECK (i18n::languages().size() == 3);

    const auto empty = dir.getSiblingFile (dir.getFileName() + "-leer");
    i18n::setUserFolder (empty);   // zurück zu den eingebauten Sprachen
    dir.deleteRecursively();
    CHECK (i18n::setCurrent ("de") && i18n::tr ("header.detect") == "Tonart erkennen");
}

void testLibrary()
{
    using namespace theory;
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("TonnetzTest-" + juce::String (juce::Time::currentTimeMillis()));
    {
        ScaleLibrary lib (dir);
        CHECK (lib.scales().size() == 35);
        CHECK (lib.scales().front().name == "Major");

        const Scale mine { "Meine Skala #1", "Exotisch", 0b100010010011 };   // 0 1 4 7 11
        CHECK (lib.save (mine).wasOk());
        CHECK (lib.scales().size() == 36);
        CHECK (lib.indexOf (mine) == 35 && lib.scales()[35].mask == mine.mask);

        CHECK (lib.save ({ "X", "Ableton Fake", 1 }).failed());   // reservierte Kategorie
        CHECK (lib.save ({ "a/b", "Exotisch", 1 }).failed());     // unzulässiges Zeichen
        CHECK (lib.save ({ " ", "Exotisch", 1 }).failed());       // leerer Name

        CHECK (lib.rename (mine, "Umbenannt", "Exotisch").wasOk());
        CHECK (lib.indexOf (mine) < 0 && lib.contains ("Exotisch", "Umbenannt"));

        const auto broken = dir.getChildFile ("Kaputt").getChildFile ("defekt.json");
        CHECK (broken.create().wasOk() && broken.replaceWithText ("{ kein json"));

        ScaleLibrary reloaded (dir);   // liest dieselben Dateien neu ein, die defekte wird übersprungen
        CHECK (reloaded.scales().size() == 36 && reloaded.contains ("Exotisch", "Umbenannt"));
    }
    dir.deleteRecursively();   // nur der eigene Test-Ordner im Temp-Verzeichnis
}

bool containsNote (const juce::MidiBuffer& midi, bool on, int note, int velocity = -1)
{
    for (const auto e : midi)
    {
        const auto m = e.getMessage();
        if ((on ? m.isNoteOn() : m.isNoteOff()) && m.getNoteNumber() == note && (velocity < 0 || m.getVelocity() == velocity))
            return true;
    }
    return false;
}

void testProcessor()
{
    TonnetzProcessor proc;
    proc.prepareToPlay (44100.0, 64);

    // Instrument: stiller Stereo-Ausgang. MIDI-Effekt (Mac, Logic): gar keine Audio-Kanäle.
    CHECK (proc.isMidiEffect() == (TONNETZ_MIDI_FX != 0));
    CHECK (proc.getTotalNumOutputChannels() == (TONNETZ_MIDI_FX != 0 ? 0 : 2));
    CHECK (proc.getTotalNumInputChannels() == 0);

    juce::AudioBuffer<float> audio (proc.getTotalNumOutputChannels(), 64);
    juce::MidiBuffer midi;

    // Eingehendes MIDI (Keyboard/Clip) und ein Klick in der Oberfläche landen gemeinsam im Ausgang.
    midi.addEvent (juce::MidiMessage::noteOn (1, 50, (juce::uint8) 90), 10);
    proc.clickState.noteOn (1, 60, 100.0f / 127.0f);
    proc.processBlock (audio, midi);
    CHECK (containsNote (midi, true, 50, 90) && containsNote (midi, true, 60, 100));
    CHECK (proc.inputState.isNoteOn (1, 50) && ! proc.inputState.isNoteOn (1, 60));   // Quellen getrennt angezeigt
    CHECK (proc.clickState.isNoteOn (1, 60) && ! proc.clickState.isNoteOn (1, 50));
    const auto histogram = proc.recentHistogram();
    CHECK (histogram[2] == 1.0f && histogram[0] == 1.0f);   // 50 = D, 60 = C
    CHECK (audio.getMagnitude (0, 64) == 0.0f);

    proc.clickState.noteOff (1, 60, 0.0f);   // Maus losgelassen -> Note-Off im nächsten Block
    midi.clear();
    proc.processBlock (audio, midi);
    CHECK (containsNote (midi, false, 60));

    // Projekt speichern und wieder laden: die eigene Skala reist im Projekt mit.
    proc.setRoot (7);
    proc.setScale ({ "Testskala", "Exotisch", 0b10010001 });   // 0 4 7
    juce::MemoryBlock saved;
    proc.getStateInformation (saved);

    TonnetzProcessor restored;
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (restored.root() == 7);
    const auto s = restored.currentScale();
    CHECK (s.name == "Testskala" && s.category == "Exotisch" && s.mask == 0b10010001 && ! s.isFactory());

    restored.setStateInformation ("Unsinn", 6);   // kaputte Daten dürfen nichts verändern
    CHECK (restored.root() == 7 && restored.currentScale().name == "Testskala");

    restored.setScale (theory::factoryScales()[24]);
    CHECK (restored.currentScale().name == "Hirajoshi" && restored.intParam ("scale") == 24);

    // Die Gitarrenstimmung reist im Projekt mit; eine kaputte Stimmung lässt den Rest trotzdem laden.
    CHECK (restored.guitarTuning() == theory::guitarTunings().front().notes);
    restored.setGuitarTuning (theory::guitarTunings()[3].notes);   // DADGAD
    juce::MemoryBlock withTuning;
    restored.getStateInformation (withTuning);
    TonnetzProcessor reopened;
    reopened.setStateInformation (withTuning.getData(), (int) withTuning.getSize());
    CHECK (reopened.guitarTuning() == theory::guitarTunings()[3].notes);

    const auto xml = juce::AudioProcessor::getXmlFromBinary (withTuning.getData(), (int) withTuning.getSize());
    auto* guitar = xml != nullptr ? xml->getChildByName ("Guitar") : nullptr;
    CHECK (guitar != nullptr);
    if (guitar != nullptr)
    {
        guitar->setAttribute ("tuning", "40 abc 300");
        juce::MemoryBlock broken;
        juce::AudioProcessor::copyXmlToBinary (*xml, broken);
        TonnetzProcessor fresh;
        fresh.setStateInformation (broken.getData(), (int) broken.getSize());
        CHECK (fresh.guitarTuning() == theory::guitarTunings().front().notes && fresh.root() == 7);
    }
}

// Fixieren: "MIDI senden" hält die Töne, "Einprogrammieren" ist still und spielt Schritt für Schritt
void testPins()
{
    TonnetzProcessor proc;
    proc.prepareToPlay (44100.0, 64);
    juce::AudioBuffer<float> audio (proc.getTotalNumOutputChannels(), 64);
    juce::MidiBuffer midi;
    const auto run = [&] { midi.clear(); proc.processBlock (audio, midi); };
    const auto on = [&] (std::initializer_list<int> notes) { return std::all_of (notes.begin(), notes.end(), [&] (int n) { return containsNote (midi, true, n); }); };
    const auto off = [&] (std::initializer_list<int> notes) { return std::all_of (notes.begin(), notes.end(), [&] (int n) { return containsNote (midi, false, n); }); };
    using Pins = std::vector<std::vector<int>>;

    CHECK (proc.pinsSendMidi() && proc.pins().empty() && proc.pinStep() < 0);

    proc.pin ({ 64, 60, 67, 60 });   // Dreieck C-Dur; doppelte Noten zählen einmal
    CHECK ((proc.pins() == Pins { { 60, 64, 67 } }));
    run();
    CHECK (on ({ 60, 64, 67 }));

    // Klick auf einen fixierten Ton: kein zweites Note-On, und das Loslassen beendet ihn nicht
    proc.clickState.noteOn (1, 64, 0.8f);
    run();
    CHECK (! containsNote (midi, true, 64));
    proc.clickState.noteOff (1, 64, 0.0f);
    run();
    CHECK (! containsNote (midi, false, 64) && proc.pinState.isNoteOn (1, 64));

    // Einprogrammieren: alles verstummt, Fixieren erzeugt kein MIDI
    proc.setPinsSendMidi (false);
    run();
    CHECK (off ({ 60, 64, 67 }));
    proc.pin ({ 62 });
    proc.pin ({ 69, 65 });
    run();
    CHECK (midi.isEmpty() && proc.pins().size() == 3);

    // Schritte: ▶ spielt Eintrag 1, der nächste Schritt löst ihn ab; im Kreis; ■ beendet
    proc.stepPins (1);
    run();
    CHECK (on ({ 60, 64, 67 }) && proc.pinStep() == 0);
    proc.stepPins (1);
    run();
    CHECK (off ({ 60, 64, 67 }) && on ({ 62 }) && proc.pinStep() == 1);
    proc.stepPins (1);
    run();
    CHECK (off ({ 62 }) && on ({ 65, 69 }) && proc.pinStep() == 2);
    proc.stepPins (1);
    CHECK (proc.pinStep() == 0);
    proc.stepPins (-1);
    CHECK (proc.pinStep() == 2);
    proc.playPinStep (1);
    run();
    CHECK (on ({ 62 }) && proc.pinStep() == 1);
    proc.stopPins();
    run();
    CHECK (off ({ 62 }) && proc.pinStep() < 0);

    // Zurück auf "MIDI senden": alle fixierten Töne klingen zusammen
    proc.setPinsSendMidi (true);
    run();
    CHECK (on ({ 60, 62, 64, 65, 67, 69 }));
    proc.stepPins (1);   // Schritte gibt es nur beim Einprogrammieren
    CHECK (proc.pinStep() < 0);

    proc.pin ({ 62 });   // noch einmal fixieren = lösen
    run();
    CHECK (off ({ 62 }) && (proc.pins() == Pins { { 60, 64, 67 }, { 65, 69 } }));
    proc.removePin (0);
    run();
    CHECK (off ({ 60, 64, 67 }) && (proc.pins() == Pins { { 65, 69 } }));

    // Fixierungen und Modus reisen im Projekt mit; "MIDI senden" klingt nach dem Laden wieder
    proc.pin ({ 48 });
    juce::MemoryBlock saved;
    proc.getStateInformation (saved);
    TonnetzProcessor restored;
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (restored.pins() == proc.pins() && restored.pinsSendMidi() && restored.pinState.isNoteOn (1, 48));

    proc.setPinsSendMidi (false);
    proc.getStateInformation (saved);
    TonnetzProcessor quiet;
    quiet.setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (quiet.pins() == proc.pins() && ! quiet.pinsSendMidi() && ! quiet.pinState.isNoteOn (1, 48));

    proc.setPinsSendMidi (true);
    proc.clearPins();
    run();
    CHECK (off ({ 48, 65, 69 }) && proc.pins().empty());

    for (int i = 0; i < 40; ++i)   // höchstens 32 Einträge
        proc.pin ({ 40 + i });
    CHECK (proc.pins().size() == (size_t) Sequencer::maxSteps);
}

// Der Sequencer allein, mit einem Sechzehntel je 1000 Samples. events: "+60@4000" = Note 60 an bei Sample 4000
struct SequencerRun
{
    Sequencer seq;
    juce::StringArray events;
    int time = 0;

    void block (std::optional<double> host, int samples, const juce::MidiBuffer& played = {}, bool enabled = true)
    {
        juce::MidiBuffer out;
        seq.process (played, out, samples, { host, 0.001 }, 0.8f, enabled);
        for (const auto event : out)
        {
            const auto m = event.getMessage();
            events.add ((m.isNoteOn() ? "+" : "-") + juce::String (m.getNoteNumber()) + "@" + juce::String (time + event.samplePosition));
        }
        time += samples;
    }

    void play (double from, int samples)   // DAW läuft ab `from` (Sechzehntel), in Blöcken zu 300 Samples
    {
        for (int done = 0; done < samples; done += 300)
            block (from + done * 0.001, juce::jmin (300, samples - done));
    }

    juce::String take()
    {
        const auto text = events.joinIntoString (" ");
        events.clear();
        time = 0;
        return text;
    }
};

juce::MidiBuffer notesOn (std::initializer_list<int> notes, int sample = 0)
{
    juce::MidiBuffer b;
    for (const int n : notes)
        b.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), sample);
    return b;
}

juce::MidiBuffer notesOff (std::initializer_list<int> notes)
{
    juce::MidiBuffer b;
    for (const int n : notes)
        b.addEvent (juce::MidiMessage::noteOff (1, n), 0);
    return b;
}

void testSequencerPlayback()
{
    SequencerRun run;
    auto& seq = run.seq;
    run.play (0.0, 900);
    CHECK (run.take().isEmpty() && seq.state().playing < 0);   // ohne Schritte bleibt es still

    // Dreiklang (Viertel), Einzelton (Achtel), Pause (Sechzehntel), Zweiklang (Sechzehntel) = 8 Sechzehntel
    seq.load ({ { toNoteSet ({ 60, 64, 67 }), 4 }, { toNoteSet ({ 62 }), 2 }, { {}, 1 }, { toNoteSet ({ 65, 69 }), 1 } });
    run.play (0.0, 8100);
    CHECK (run.take() == "+60@0 +64@0 +67@0 -60@4000 -64@4000 -67@4000 +62@4000 -62@6000 +65@7000 +69@7000 -65@8000 -69@8000 +60@8000 +64@8000 +67@8000");
    CHECK (seq.state().playing == 0 && toNotes (seq.state().sounding) == std::vector<int> ({ 60, 64, 67 }));
    run.block ({}, 300);   // DAW hält an
    CHECK (run.take() == "-60@0 -64@0 -67@0" && seq.state().playing < 0);

    // Start mitten im Schritt, Sprung in der Zeitleiste, Sprung um ganze Durchläufe (Loop der DAW)
    run.play (4.5, 300);
    CHECK (run.take() == "+62@0");
    run.play (6.5, 300);
    CHECK (run.take() == "-62@0" && seq.state().playing == 2);
    run.play (17.0, 300);
    CHECK (run.take() == "+60@0 +64@0 +67@0");
    run.play (1.3, 300);
    CHECK (run.take().isEmpty());                                 // 16 Sechzehntel früher: derselbe Schritt klingt einfach weiter
    run.play (-1.0, 1200);
    CHECK (run.take() == "-60@0 -64@0 -67@0 +65@0 +69@0 -65@1000 -69@1000 +60@1000 +64@1000 +67@1000");   // Vorzähler vor Takt 1
    run.block ({}, 300);
    run.take();

    // Derselbe Ton in zwei Schritten wird neu angeschlagen; Änderungen während der Wiedergabe gelten sofort
    seq.load ({ { toNoteSet ({ 60 }), 1 }, { toNoteSet ({ 60 }), 1 } });
    run.play (0.0, 1500);
    CHECK (run.take() == "+60@0 -60@1000 +60@1000");
    seq.load ({});
    run.play (1.5, 300);
    CHECK (run.take() == "-60@0" && seq.state().playing < 0);

    // Ohne DAW: ab Schritt 1 und im Kreis; die DAW übernimmt, hält sie an, steht auch die Folge
    seq.load ({ { toNoteSet ({ 60 }), 1 }, { toNoteSet ({ 62 }), 1 } });
    seq.started = true;
    for (int i = 0; i < 7; ++i)
        run.block ({}, 300);
    CHECK (run.take() == "+60@0 -60@1000 +62@1000 -62@2000 +60@2000");
    seq.enter (toNoteSet ({ 64 }));   // beim Laufen angehängt: kein Sprung, kein neuer Anschlag; nach Schritt 2 kommt der neue
    for (int i = 0; i < 10; ++i)
        run.block ({}, 300);
    CHECK (run.take() == "-60@900 +62@900 -62@1900 +64@1900 -64@2900 +60@2900");
    seq.remove (2);
    run.play (1.0, 300);
    run.take();
    run.block ({}, 300);
    CHECK (run.take() == "-62@0" && ! seq.started);
    seq.started = true;
    run.block ({}, 300, {}, false);   // "MIDI senden": der Sequencer schweigt
    CHECK (run.take().isEmpty());
}

void testSequencerInput()
{
    const auto steps = [] (const Sequencer& seq)
    {
        std::vector<std::vector<int>> result;
        const auto s = seq.state();
        for (int i = 0; i < s.count; ++i)
            result.push_back (toNotes (s.steps[(size_t) i].notes));
        return result;
    };
    using Steps = std::vector<std::vector<int>>;

    // Aufnahme im Stehen: was zusammen gehalten wird, ist ein Schritt; beim Loslassen rückt die Markierung weiter
    SequencerRun run;
    auto& seq = run.seq;
    run.block ({}, 300, notesOn ({ 60 }));
    CHECK (steps (seq).empty());             // ohne Aufnahme bleibt Gespieltes folgenlos
    run.block ({}, 300, notesOff ({ 60 }));
    seq.recording = true;
    run.block ({}, 300, notesOn ({ 60 }));   // Einzelton
    run.block ({}, 300, notesOff ({ 60 }));
    run.block ({}, 300, notesOn ({ 57 }));   // Zweiklang, Ton für Ton gegriffen
    run.block ({}, 300, notesOn ({ 64 }));
    run.block ({}, 300, notesOff ({ 57 }));
    CHECK (seq.state().cursor == 1);
    run.block ({}, 300, notesOff ({ 64 }));
    run.block ({}, 300, notesOn ({ 60, 64, 67 }));
    run.block ({}, 300, notesOff ({ 60, 64, 67 }));
    CHECK ((steps (seq) == Steps { { 60 }, { 57, 64 }, { 60, 64, 67 } }) && seq.state().cursor == 3 && seq.recorded.exchange (false));

    seq.select (0);                          // markierten Schritt ersetzen, Länge bleibt
    seq.setLength (8);
    run.block ({}, 300, notesOn ({ 72 }));
    run.block ({}, 300, notesOff ({ 72 }));
    CHECK (steps (seq)[0] == std::vector<int> { 72 } && seq.state().steps[0].length == 8 && seq.state().cursor == 1);
    run.take();

    // Aufnahme im Laufen: der Schritt, der gerade dran ist; kurz vor dem nächsten schon dieser, auch über das Ende hinweg
    seq.load ({ { {}, 4 }, { {}, 4 }, { {}, 4 }, { {}, 4 } });
    const auto hit = [&run] (double position, int note)
    {
        run.block (position, 100, notesOn ({ note }));
        run.block (position + 0.1, 100, notesOff ({ note }));
    };
    hit (4.2, 60);
    hit (7.7, 62);
    hit (15.7, 64);
    CHECK ((steps (seq) == Steps { { 64 }, { 60 }, { 62 }, {} }));
    hit (4.2, 65);                           // neuer Anschlag ersetzt
    CHECK (steps (seq)[1] == std::vector<int> { 65 });

    SequencerRun empty;                      // leere Folge: Von selbst schreibt die Aufnahme nichts hinein …
    empty.seq.recording = true;
    empty.play (0.0, 9000);
    CHECK (empty.seq.state().count == 0 && empty.seq.state().playing < 0 && ! empty.seq.recorded && empty.take().isEmpty());
    empty.block (9.0, 100, notesOn ({ 60 }));   // … erst die erste Note legt acht Schritte als Raster an
    CHECK (empty.seq.state().count == 8 && steps (empty.seq)[2] == std::vector<int> { 60 } && empty.seq.recorded);
    empty.block (9.1, 100, notesOff ({ 60 }));
    empty.seq.clear();                       // Löschen, während Wiedergabe und Aufnahme laufen: bleibt leer
    empty.play (9.2, 9000);
    CHECK (empty.seq.state().count == 0);

    SequencerRun holding;                    // Löschen und Entfernen bei gehaltener Taste: Die nächste Note ist ein neuer Schritt
    holding.seq.recording = true;
    holding.block ({}, 300, notesOn ({ 60 }));
    holding.seq.clear();
    holding.block ({}, 300, notesOn ({ 64 }));
    CHECK ((steps (holding.seq) == Steps { { 64 } }));
    holding.seq.remove (0);
    holding.block ({}, 300, notesOn ({ 67 }));
    CHECK ((steps (holding.seq) == Steps { { 67 } }));

    SequencerRun own;                        // ▶ ohne Schritte wartet auf die erste Note; mit ihr beginnt Schritt 1
    own.seq.recording = true;
    own.seq.started = true;
    for (int i = 0; i < 10; ++i)
        own.block ({}, 300);
    CHECK (own.seq.state().count == 0 && own.seq.started);
    own.take();
    own.block ({}, 300, notesOn ({ 60 }));
    CHECK (own.seq.state().playing == 0 && steps (own.seq)[0] == std::vector<int> { 60 } && own.take() == "+60@0");

    SequencerRun tune;                       // Wiedergabe und Aufnahme zugleich, ohne dass jemand spielt: Alles bleibt, wie es ist
    tune.seq.load ({ { toNoteSet ({ 60, 64, 67 }), 4 }, { toNoteSet ({ 62 }), 1 }, { {}, 1 }, { toNoteSet ({ 65, 69 }), 4 } });
    const auto written = tune.seq.state().steps;
    tune.seq.recording = true;
    tune.play (0.0, 30000);
    CHECK (tune.seq.state().steps == written && tune.seq.state().count == 4 && ! tune.seq.canUndo() && ! tune.seq.recorded);

    // Eingabe von Hand: Pause, Noten ergänzen, Länge vererben, entfernen, volle Folge
    Sequencer s;
    s.addToLast (toNoteSet ({ 60 }));        // noch nichts da: wird der erste Schritt
    s.addToLast (toNoteSet ({ 62 }));
    s.enter ({});
    CHECK ((steps (s) == Steps { { 60, 62 }, {} }));
    s.setLength (2);
    s.enter (toNoteSet ({ 65 }));
    s.enter (toNoteSet ({ 67 }));
    CHECK (s.state().steps[1].length == 4 && s.state().steps[2].length == 2 && s.state().steps[3].length == 2 && s.state().steps[4].length == 2);
    s.remove (0);
    CHECK ((steps (s) == Steps { {}, { 65 }, { 67 } }) && s.state().cursor == 3);
    s.remove (7);
    s.setLength (99);
    CHECK (s.state().count == 3 && s.state().steps[3].length == Sequencer::maxLength);
    for (int i = 0; i < 40; ++i)
        s.enter (toNoteSet ({ 40 + i }));
    CHECK (s.state().count == Sequencer::maxSteps && steps (s)[31] == std::vector<int> { 68 });   // voll: nichts wird überschrieben
    s.select (5);
    s.enter (toNoteSet ({ 100 }));
    CHECK (steps (s)[5] == std::vector<int> { 100 } && s.state().count == Sequencer::maxSteps);
}

// Spielen mit Dauer: so lang wie gehalten, Wartezeit wird zur Pause. Ein Sechzehntel sind hier 1000 Samples.
void testSequencerTiming()
{
    using Steps = std::vector<std::pair<std::vector<int>, int>>;   // Noten und Länge
    const auto steps = [] (const SequencerRun& run)
    {
        Steps result;
        const auto s = run.seq.state();
        for (int i = 0; i < s.count; ++i)
            result.push_back ({ toNotes (s.steps[(size_t) i].notes), s.steps[(size_t) i].length });
        return result;
    };
    const auto click = [] (SequencerRun& run, int note, int holdFor, int wait)
    {
        run.seq.press (toNoteSet ({ note }));
        run.block ({}, holdFor);
        run.block ({}, wait, notesOff ({ note }));
    };

    SequencerRun run;                        // Klicks im Stehen
    run.seq.press (toNoteSet ({ 60, 64, 67 }));
    run.block ({}, 3900);
    CHECK (run.seq.state().count == 0);      // solange gehalten wird, steht die Länge nicht fest
    run.block ({}, 300, notesOff ({ 60, 64 }));
    CHECK (run.seq.state().count == 0);
    run.block ({}, 1900, notesOff ({ 67 }));
    CHECK ((steps (run) == Steps { { { 60, 64, 67 }, 4 } }) && run.seq.recorded);
    click (run, 62, 1200, 100);              // Pause 2, dann ein kurzer Ton, der nächste schließt an
    click (run, 65, 3000, 31900);
    const Steps phrase { { { 60, 64, 67 }, 4 }, { {}, 2 }, { { 62 }, 1 }, { { 65 }, 3 } };
    CHECK (steps (run) == phrase);
    click (run, 69, 100, 33600);             // zwei Takte gewartet: noch eine Pause; länger: keine mehr
    click (run, 71, 41000, 0);               // höchstens 2/1 lang, und gehalten ist keine Pause
    click (run, 72, 1000, 0);
    auto expected = phrase;
    expected.insert (expected.end(), { { {}, 32 }, { { 69 }, 1 }, { { 71 }, 32 }, { { 72 }, 1 } });
    CHECK (steps (run) == expected);
    run.seq.undo();
    run.seq.undo();
    run.seq.undo();                          // der Ton und die Pause davor sind eine Änderung
    CHECK (steps (run) == phrase);
    run.block ({}, 3000);
    click (run, 74, 2000, 3000);             // nach einem Eingriff von Hand ist die Wartezeit keine Pause
    CHECK (steps (run).size() == 5 && steps (run).back() == Steps::value_type ({ 74 }, 2));
    run.seq.select (1);
    click (run, 76, 5000, 2000);             // markierter Schritt: Töne und Länge ersetzt, nichts eingefügt
    click (run, 77, 1000, 0);
    CHECK ((steps (run) == Steps { { { 60, 64, 67 }, 4 }, { { 76 }, 5 }, { { 77 }, 1 }, { { 65 }, 3 }, { { 74 }, 2 } }));

    SequencerRun rests;                      // Pausen von Hand, unabhängig von der Zeit zwischen den Klicks
    click (rests, 60, 2000, 100);
    click (rests, 62, 2000, 1700);
    CHECK (rests.seq.insertRest (5) == 2);   // am Ende: Luft, bevor der erste Ton wiederkommt
    CHECK (rests.seq.state().cursor == 3);
    rests.take();
    rests.seq.started = true;
    rests.block ({}, 12000);
    CHECK (rests.take() == "+60@0 -60@2000 +62@2000 -62@4000 +60@9000 -60@11000 +62@11000");
    rests.seq.started = false;
    click (rests, 64, 1000, 0);              // schließt direkt an die Pause an, die Wartezeit davor zählt nicht
    const Steps looped { { { 60 }, 2 }, { { 62 }, 2 }, { {}, 5 }, { { 64 }, 1 } };
    CHECK (steps (rests) == looped);
    rests.seq.select (0);
    CHECK (rests.seq.insertRest (1) == 1 && rests.seq.insertRest (99) == 1);   // dazwischen; die Markierung bleibt auf ihrem Schritt
    CHECK ((steps (rests) == Steps { { { 60 }, 2 }, { {}, 32 }, { {}, 1 }, { { 62 }, 2 }, { {}, 5 }, { { 64 }, 1 } })
           && rests.seq.state().cursor == 0);
    rests.seq.undo();
    rests.seq.undo();
    CHECK (steps (rests) == looped);
    rests.seq.select (4);
    rests.seq.setLength (3);                 // feste Länge für neue Schritte: Die Pause ändert sie nicht
    rests.seq.insertRest (16);
    rests.seq.enter (toNoteSet ({ 65 }));
    CHECK ((steps (rests).back() == Steps::value_type ({ 65 }, 3)));
    while (rests.seq.state().count < Sequencer::maxSteps)
        rests.seq.insertRest (1);
    rests.seq.select (3);
    const auto before = steps (rests);
    CHECK (rests.seq.insertRest (1) == -1 && steps (rests) == before);   // kein Platz: Es fällt nichts hinten heraus

    SequencerRun even;                       // Rundungen summieren sich nicht: 20 Klicks alle 2,4 Sechzehntel
    for (int i = 0; i < 13; ++i)
        click (even, 60, 1200, 1200);
    int total = 0;
    for (const auto& [notes, length] : steps (even))
        total += length;
    CHECK (std::abs (total - (12 * 2.4 + 1.2)) <= 0.5);

    SequencerRun full;                       // für Pause und Ton ist kein Platz mehr: nur der Ton, danach nichts
    for (int i = 0; i < 31; ++i)
        full.seq.enter (toNoteSet ({ 60 }));
    click (full, 62, 1000, 2000);
    full.seq.undo();
    full.seq.remove (30);
    click (full, 62, 1000, 2000);
    click (full, 64, 1000, 2000);
    click (full, 65, 1000, 2000);
    CHECK (steps (full).size() == 32 && steps (full)[30].first == std::vector<int> { 62 } && steps (full)[31].first == std::vector<int> { 64 });

    // Aufnahme im Stehen: Akkorde, gebundenes Spiel, Ausschalten bei gehaltener Taste
    SequencerRun keys;
    keys.seq.timed = true;
    keys.seq.recording = true;
    keys.block ({}, 5000);                   // vor dem ersten Ton keine Pause
    keys.block ({}, 100, notesOn ({ 60 }));
    keys.block ({}, 1900, notesOn ({ 64 }));
    keys.block ({}, 100, notesOn ({ 67 }));  // zwei Sechzehntel später: löst den Akkord ab
    keys.block ({}, 3900, notesOff ({ 60, 64 }));
    keys.block ({}, 3000, notesOff ({ 67 }));
    keys.block ({}, 2000, notesOn ({ 69 }));
    keys.seq.recording = false;
    keys.block ({}, 100);
    keys.block ({}, 100, notesOff ({ 69 }));
    CHECK ((steps (keys) == Steps { { { 60, 64 }, 2 }, { { 67 }, 4 }, { {}, 3 }, { { 69 }, 2 } }));

    // Aufnahme im Laufen in eine leere Folge: frei, auf dem Raster der DAW, und still bis zum Ausschalten
    SequencerRun take;
    take.seq.timed = true;
    take.seq.recording = true;
    const auto at = [] (SequencerRun& r, double from, double to, const juce::MidiBuffer& played = {})
    {
        r.block (from, juce::roundToInt ((to - from) * 1000.0), played);
    };
    at (take, 7.0, 8.4);
    at (take, 8.4, 10.2, notesOn ({ 60 }));
    at (take, 10.2, 11.7, notesOff ({ 60 }));
    at (take, 11.7, 14.1, notesOn ({ 62 }));
    at (take, 14.1, 16.0, notesOff ({ 62 }));
    const Steps taken { { { 60 }, 2 }, { {}, 2 }, { { 62 }, 2 } };
    CHECK (steps (take) == taken && take.take().isEmpty() && take.seq.state().playing < 0);
    take.seq.recording = false;
    at (take, 18.0, 18.3);
    CHECK (steps (take) == taken && take.take() == "+60@0");

    SequencerRun again;                      // ▶ und Aufnahme, ■, wieder ▶: spielt, auch wenn die Aufnahme noch an ist
    again.seq.timed = true;
    again.seq.recording = true;
    again.seq.started = true;
    again.block ({}, 1000, notesOn ({ 60 }));
    again.block ({}, 1000, notesOff ({ 60 }));
    CHECK ((steps (again) == Steps { { { 60 }, 1 } }) && again.take().isEmpty());
    again.seq.started = false;
    again.block ({}, 300);
    again.seq.started = true;
    again.block ({}, 300);
    CHECK (again.take() == "+60@300");

    // Aufnahme im Laufen in eine vorhandene Folge: ersetzt genau die gehaltene Zeit, die Gesamtlänge bleibt
    const auto loop = [&at] (double from, double to)   // 60 und 62 je eine Viertel, 72 von bis
    {
        auto r = std::make_unique<SequencerRun>();
        r->seq.load ({ { toNoteSet ({ 60 }), 4 }, { toNoteSet ({ 62 }), 4 } });
        r->seq.timed = true;
        r->seq.recording = true;
        at (*r, 0.0, from);
        at (*r, from, to, notesOn ({ 72 }));
        at (*r, to, to + 0.2, notesOff ({ 72 }));
        return r;
    };
    auto middle = loop (1.0, 3.0);           // geteilt
    const Steps split { { { 60 }, 1 }, { { 72 }, 2 }, { { 60 }, 1 }, { { 62 }, 4 } };
    CHECK (steps (*middle) == split && middle->seq.state().cursor == 4 && middle->seq.recorded);
    at (*middle, 3.2, 10.5);                 // im selben Durchlauf kein zusätzlicher Anschlag, im nächsten klingt der neue Ton
    CHECK (middle->take() == "+60@0 -60@3000 +60@3000 -60@4000 +62@4000 -62@8000 +60@8000 -60@9000 +72@9000");
    at (*middle, 10.5, 12.5);
    CHECK (middle->seq.state().playing == 3);
    middle->seq.undo();                      // der laufende Schritt ist jetzt der zweite, nicht mehr der vierte
    at (*middle, 12.5, 12.6);
    CHECK ((steps (*middle) == Steps { { { 60 }, 4 }, { { 62 }, 4 } }) && middle->seq.state().playing == 1);
    auto late = loop (1.0, 3.3);             // etwas zu spät losgelassen: Der Rest der 60 schlägt nicht verspätet noch einmal an
    CHECK (steps (*late) == split && late->take() == "+60@0");
    CHECK ((steps (*loop (2.9, 6.1)) == Steps { { { 60 }, 3 }, { { 72 }, 3 }, { { 62 }, 2 } }));   // über eine Grenze: beide gekürzt
    CHECK ((steps (*loop (4.0, 8.0)) == Steps { { { 60 }, 4 }, { { 72 }, 4 } }));                  // genau ersetzt
    CHECK ((steps (*loop (7.0, 10.0)) == Steps { { { 60 }, 4 }, { { 62 }, 3 }, { { 72 }, 1 } }));  // endet mit der Folge
    CHECK ((steps (*loop (7.7, 9.6)) == Steps { { { 72 }, 2 }, { { 60 }, 2 }, { { 62 }, 4 } }));   // kurz zu früh: gehört zur Eins
    CHECK ((steps (*loop (9.0, 9.1)) == Steps { { { 60 }, 1 }, { { 72 }, 1 }, { { 60 }, 2 }, { { 62 }, 4 } }));   // zweiter Durchlauf

    SequencerRun dense;                      // volle Folge: teilen geht nicht mehr, ersetzen schon
    dense.seq.load (std::vector<Sequencer::Step> (32, { toNoteSet ({ 60 }), 2 }));
    dense.seq.timed = true;
    dense.seq.recording = true;
    const auto untouched = steps (dense);
    at (dense, 3.0, 3.9, notesOn ({ 72 }));
    at (dense, 3.9, 4.0, notesOff ({ 72 }));
    CHECK (steps (dense).size() == 32);
    dense.seq.load (std::vector<Sequencer::Step> (32, { toNoteSet ({ 60 }), 4 }));
    at (dense, 5.0, 6.0, notesOn ({ 72 }));
    at (dense, 6.0, 6.1, notesOff ({ 72 }));
    CHECK ((steps (dense) == Steps (32, { { 60 }, 4 })) && ! dense.seq.canUndo());
    at (dense, 8.0, 12.0, notesOn ({ 72 }));
    at (dense, 12.0, 12.1, notesOff ({ 72 }));
    CHECK (steps (dense).size() == 32 && steps (dense)[2].first == std::vector<int> { 72 });

    // Von allein laufend (▶) und beim Laufen geklickt: hinten angehängt, die Wiedergabe springt nicht
    SequencerRun own;
    own.seq.load ({ { toNoteSet ({ 60 }), 1 }, { toNoteSet ({ 62 }), 1 } });
    own.seq.started = true;
    for (int i = 0; i < 7; ++i)
        own.block ({}, 300);
    own.take();
    own.seq.press (toNoteSet ({ 64 }));      // bei 2,1; losgelassen bei 3,0
    for (int i = 0; i < 3; ++i)
        own.block ({}, 300);
    for (int i = 0; i < 7; ++i)
        own.block ({}, 300, notesOff ({ 64 }));
    CHECK ((steps (own) == Steps { { { 60 }, 1 }, { { 62 }, 1 }, { { 64 }, 1 } }));
    CHECK (own.take() == "-60@900 +62@900 -62@1900 +64@1900 -64@2900 +60@2900");

    // Wild durcheinander: Die Folge bleibt immer gültig, und jeder Ton, der angeht, geht auch wieder aus
    juce::Random random (7);
    SequencerRun wild;
    wild.seq.timed = true;
    double position = 0.0;
    NoteSet sounding;
    bool valid = true;
    for (int i = 0; i < 40000; ++i)
    {
        const int note = 60 + random.nextInt (4);
        switch (random.nextInt (60))
        {
            case 0: wild.seq.recording = ! wild.seq.recording; break;
            case 1: wild.seq.started = ! wild.seq.started; break;
            case 2: wild.seq.undo(); break;
            case 3: wild.seq.remove (random.nextInt (34) - 1); break;
            case 4: wild.seq.select (random.nextInt (34)); break;
            case 5: wild.seq.setLength (1 + random.nextInt (32)); break;
            case 6: wild.seq.timed = random.nextInt (4) > 0; break;
            case 7: wild.seq.enter (toNoteSet ({ note })); break;
            case 8: if (random.nextInt (8) == 0) wild.seq.clear(); break;
            case 9: position = random.nextDouble() * 200.0 - 20.0; break;
            case 13: wild.seq.insertRest (1 + random.nextInt (40)); break;
            case 10: case 11: case 12: if (! wild.seq.recording) wild.seq.press (toNoteSet ({ note })); break;
            default: break;
        }
        const auto played = random.nextInt (3) == 0 ? notesOn ({ note }) : random.nextInt (2) == 0 ? notesOff ({ note }) : juce::MidiBuffer();
        const int samples = random.nextInt (900);
        wild.block ((i / 200) % 3 == 0 ? std::optional<double> (position) : std::nullopt, samples, played, (i / 1000) % 9 != 8);
        position += samples * 0.001;
        for (const auto& event : wild.events)
        {
            const auto n = (size_t) event.substring (1, 3).getIntValue();
            valid = valid && sounding.test (n) == event.startsWithChar ('-');
            sounding.set (n, event.startsWithChar ('+'));
        }
        wild.take();
        const auto s = wild.seq.state();
        valid = valid && s.count >= 0 && s.count <= Sequencer::maxSteps && s.cursor >= 0 && s.cursor <= s.count
             && s.playing < s.count && sounding == s.sounding;
        for (int k = 0; k < s.count; ++k)
            valid = valid && s.steps[(size_t) k].length >= 1 && s.steps[(size_t) k].length <= Sequencer::maxLength;
    }
    CHECK (valid);
}

void setChoice (TonnetzProcessor& proc, const char* id, int index)
{
    auto* p = proc.apvts.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
}

// Rückgängig: jede Art von Änderung einzeln, auch Aufgenommenes und das Leeren der Folge
void testSequencerUndo()
{
    SequencerRun run;
    auto& seq = run.seq;
    const auto same = [] (const Sequencer::State& a, const Sequencer::State& b)
    {
        return a.steps == b.steps && a.count == b.count && a.cursor == b.cursor;
    };
    CHECK (! seq.canUndo());
    seq.undo();   // ohne Verlauf passiert nichts
    CHECK (seq.state().count == 0);

    std::vector<Sequencer::State> stages { seq.state() };   // der Stand vor jeder Änderung
    const auto change = [&] (auto&& edit) { edit(); stages.push_back (seq.state()); };
    change ([&] { seq.enter (toNoteSet ({ 60 })); });
    change ([&] { seq.enter (toNoteSet ({ 62, 65 })); });
    change ([&] { seq.addToLast (toNoteSet ({ 69 })); });
    change ([&] { seq.enter ({}); });
    seq.select (0);
    stages.back() = seq.state();                             // Markieren und Abspielen sind keine Änderung …
    change ([&] { seq.setLength (8); });
    change ([&] { seq.enter (toNoteSet ({ 72 })); });        // … überschreibt Schritt 1
    change ([&] { seq.remove (1); });
    change ([&] { seq.clear(); });
    CHECK (seq.state().count == 0);
    for (size_t i = stages.size() - 1; i-- > 0;)
    {
        CHECK (seq.canUndo());
        seq.undo();
        CHECK (same (seq.state(), stages[i]));
    }
    CHECK (! seq.canUndo());

    // Was nichts ändert, kommt nicht in den Verlauf
    seq.remove (3);
    seq.clear();
    seq.setLength (2);                                       // nur die Länge für den nächsten neuen Schritt
    CHECK (! seq.canUndo());

    // Aufnahme: ein Akkord ist eine Änderung, auch wenn seine Töne nacheinander kommen
    seq.recording = true;
    run.block ({}, 300, notesOn ({ 60 }));
    run.block ({}, 300, notesOff ({ 60 }));
    run.block ({}, 300, notesOn ({ 64 }));
    run.block ({}, 300, notesOn ({ 67 }));
    CHECK (seq.state().count == 2);
    seq.undo();                                              // noch während die Tasten unten sind
    CHECK (seq.state().count == 1 && seq.state().cursor == 1);
    run.block ({}, 300, notesOff ({ 64, 67 }));
    CHECK (seq.state().count == 1 && seq.state().cursor == 1);
    seq.undo();
    CHECK (seq.state().count == 0 && ! seq.canUndo());

    // Im Laufen: Die erste Note einer leeren Folge und ihr Raster sind zusammen eine Änderung
    run.block (4.2, 100, notesOn ({ 60 }));                  // das Raster hat Achtel (Länge 2 von oben): Schritt 3
    run.block (4.3, 100, notesOff ({ 60 }));
    CHECK (seq.state().steps[2].notes == toNoteSet ({ 60 }) && seq.canUndo());
    seq.undo();
    CHECK (seq.state().count == 0 && ! seq.canUndo());
    run.take();
    run.play (4.4, 2000);
    CHECK (run.take() == "-60@0" && seq.state().count == 0);

    // Ein überschriebener Schritt kommt zurück; was schon klingt, klingt bis zum Ende seines Schritts
    seq.load ({ { toNoteSet ({ 60 }), 4 }, { toNoteSet ({ 62 }), 4 } });
    run.block (1.0, 100);
    run.block (1.1, 100, notesOn ({ 72 }));
    run.block (1.2, 100, notesOff ({ 72 }));
    CHECK (seq.state().steps[0].notes == toNoteSet ({ 72 }));
    seq.undo();
    run.take();
    run.play (1.3, 3000);
    CHECK (seq.state().steps[0].notes == toNoteSet ({ 60 }) && run.take() == "-60@2700 +62@2700");
    seq.recording = false;

    // Der Sequencer läuft beim Rückgängig weiter
    seq.load ({ { toNoteSet ({ 60 }), 4 }, { toNoteSet ({ 62 }), 4 } });
    run.play (0.0, 300);
    run.take();
    seq.clear();
    run.play (0.3, 300);
    CHECK (run.take() == "-60@0" && seq.state().playing < 0);
    seq.undo();
    run.play (0.6, 300);
    CHECK (run.take() == "+60@0" && seq.state().playing == 0);

    // Der Verlauf hat eine Grenze, und ein geladenes Projekt beginnt ohne ihn
    seq.load ({});
    CHECK (! seq.canUndo());
    for (int i = 0; i < Sequencer::maxUndo + 5; ++i)
    {
        seq.select (0);
        seq.enter (toNoteSet ({ i }));
    }
    int undone = 0;
    for (; seq.canUndo(); ++undone)
        seq.undo();
    CHECK (undone == Sequencer::maxUndo && toNotes (seq.state().steps[0].notes) == std::vector<int> { 4 });
}

// Eine DAW zum Testen: Position in Vierteln, Tempo, läuft oder steht
struct FakePlayHead final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setPpqPosition (quarters);
        info.setIsPlaying (playing);
        return info;
    }

    double bpm = 120.0, quarters = 0.0;
    bool playing = false;
};

// Der Sequencer im Plugin: mit der DAW, von allein, zusammen mit Klicks, gespeichert im Projekt
void testProcessorSequencer()
{
    TonnetzProcessor proc;
    FakePlayHead daw;
    proc.setPlayHead (&daw);
    proc.setPlayConfigDetails (0, 2, 48000.0, 480);
    juce::AudioBuffer<float> audio (2, 480);   // 10 ms; bei 120 bpm sind das 0,02 Viertel
    juce::MidiBuffer midi;
    const auto run = [&] (juce::MidiBuffer in = {})
    {
        midi = in;
        proc.processBlock (audio, midi);
        if (daw.playing)
            daw.quarters += 0.02;
    };

    proc.setPinsSendMidi (false);
    proc.pin ({ 60 });             // Einzelton, Zweiklang, Pause, Dreiklang
    proc.pin ({ 60, 67 });
    proc.enterRest();
    proc.pin ({ 60, 64, 67 });
    proc.pin ({ 62, 69 }, true);   // ergänzt den letzten Schritt
    CHECK ((proc.pins() == std::vector<std::vector<int>> { { 60 }, { 60, 67 }, {}, { 60, 62, 64, 67, 69 } }));
    proc.pin ({ 60 });             // derselbe Ton noch einmal ist ein neuer Schritt, kein Lösen
    CHECK (proc.pins().size() == 5);
    proc.removePin (4);
    run();
    CHECK (midi.isEmpty());

    daw.playing = true;
    run();
    CHECK (containsNote (midi, true, 60) && proc.sequencer.state().playing == 0);
    proc.clickState.noteOn (1, 60, 0.8f);    // Klick auf einen Ton, den der Sequencer hält: kein zweites Note-On …
    run();
    CHECK (midi.isEmpty());
    daw.quarters = 1.0;                      // … und der Wechsel des Schritts beendet den geklickten Ton nicht
    run();
    CHECK (containsNote (midi, true, 67) && ! containsNote (midi, false, 60));
    proc.clickState.noteOff (1, 60, 0.0f);
    daw.quarters = 2.5;                      // Pause
    run();
    CHECK (containsNote (midi, false, 60) && containsNote (midi, false, 67) && proc.sequencer.state().sounding.none());

    setChoice (proc, "sequencerSync", 0);    // ohne "Mit DAW" läuft er nur über ▶, im Tempo der DAW
    run();
    CHECK (proc.sequencer.state().playing < 0);
    proc.startSequencer();
    daw.bpm = 240.0;
    for (int i = 0; i < 26; ++i)             // 250 ms = ein Viertel bei 240 bpm
        run();
    CHECK (proc.sequencer.state().playing == 1);
    proc.stopPins();
    run();
    CHECK (containsNote (midi, false, 67) && proc.sequencer.state().playing < 0);

    // Aufnahme vom MIDI-Eingang; die gespielten Noten laufen dabei wie immer durch
    proc.sequencer.recording = true;
    proc.sequencer.select (0);
    run (notesOn ({ 50, 57 }));
    CHECK (containsNote (midi, true, 50));
    run (notesOff ({ 50, 57 }));
    CHECK (proc.pins()[0] == std::vector<int> ({ 50, 57 }));
    proc.setPinsSendMidi (true);             // Wechsel des Modus beendet die Aufnahme
    CHECK (! proc.sequencer.recording);
    proc.setPinsSendMidi (false);

    // Eine Pause davor einfügen: Der von Hand gespielte Schritt klingt weiter und bleibt derselbe
    const auto beforeRest = proc.pins();
    proc.sequencer.select (0);
    proc.playPinStep (1);
    proc.insertRest (4);
    CHECK (proc.pins()[1].empty() && proc.pinStep() == 2 && proc.pins()[2] == beforeRest[1] && proc.pinState.isNoteOn (1, 67));
    proc.undoStep();
    CHECK (proc.pins() == beforeRest);

    // Rückgängig: der von Hand gespielte Schritt endet, die gelöschten Schritte sind wieder da
    const auto beforeClear = proc.pins();
    proc.playPinStep (0);
    proc.removePin (1);
    proc.undoStep();
    CHECK (proc.pins() == beforeClear && proc.pinStep() < 0 && ! proc.pinState.isNoteOn (1, 50));
    proc.clearPins();
    CHECK (proc.pins().empty());
    proc.undoStep();
    CHECK (proc.pins() == beforeClear);

    // Längen und Pausen reisen im Projekt mit; Projekte aus v1.5 kennen keine Länge und bekommen Viertel
    proc.sequencer.select (1);
    proc.setStepLength (12);
    juce::MemoryBlock saved;
    proc.getStateInformation (saved);
    TonnetzProcessor restored;
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (! restored.sequencer.canUndo());
    const auto before = proc.sequencer.state(), after = restored.sequencer.state();
    CHECK (restored.intParam ("sequencerTimed") == proc.intParam ("sequencerTimed"));
    CHECK (after.count == 4 && after.cursor == 4 && after.steps[1] == before.steps[1] && after.steps[1].length == 12 && after.steps[2].notes.none());
    auto xml = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
    auto* pinned = xml != nullptr ? xml->getChildByName ("Pins") : nullptr;
    CHECK (pinned != nullptr);
    if (pinned != nullptr)
    {
        for (auto* entry : pinned->getChildIterator())
            entry->removeAttribute ("length");
        juce::MemoryBlock old;
        juce::AudioProcessor::copyXmlToBinary (*xml, old);
        restored.setStateInformation (old.getData(), (int) old.getSize());
        CHECK (restored.pins() == proc.pins() && restored.sequencer.state().steps[1].length == 4);
    }

    // Der Akkordpfad merkt sich Einzeltöne und Zweiklänge, auch über das Speichern hinweg
    const theory::PathChord tone { { 2, false, theory::Triad::tone }, 2, 0 };
    proc.trackChordPath (1 << 2, { tone });
    CHECK (proc.chordPath().back() == tone);
    proc.getStateInformation (saved);
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (restored.chordPath() == proc.chordPath());
    proc.setPlayHead (nullptr);
}

// Der Akkordpfad liegt im Prozessor: Er übersteht das Schließen des Fensters, Projekt-Speichern und Tonartwechsel.
void testProcessorPath()
{
    using theory::Triad;
    TonnetzProcessor proc;
    for (const auto& t : { Triad { 0, false }, Triad { 9, true }, Triad { 5, false }, Triad { 7, false } })
    {
        CHECK (proc.updateChordPath ({ t }, {}));
        proc.updateChordPath ({}, {});
    }
    CHECK (proc.chordPath().size() == 4);

    juce::MemoryBlock saved;
    proc.getStateInformation (saved);
    TonnetzProcessor restored;
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (restored.chordPath() == proc.chordPath());
    CHECK (! restored.updateChordPath ({}, {}));   // Öffnen des Fensters verändert nichts

    restored.setRoot (7);
    restored.updateChordPath ({}, {});
    const auto moved = restored.chordPath();
    CHECK (moved.size() == 4);
    for (size_t i = 0; i < moved.size(); ++i)
        CHECK (moved[i].triad == proc.chordPath()[i].triad && theory::inWindow (moved[i], 7));

    // Kaputte Einträge (Stelle passt nicht zum Akkord) werden beim Laden verworfen
    auto xml = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
    if (auto* path = xml != nullptr ? xml->getChildByName ("ChordPath") : nullptr; path != nullptr && path->getFirstChildElement() != nullptr)
    {
        path->getFirstChildElement()->setAttribute ("a", 1);
        juce::MemoryBlock broken;
        juce::AudioProcessor::copyXmlToBinary (*xml, broken);
        TonnetzProcessor fresh;
        fresh.setStateInformation (broken.getData(), (int) broken.getSize());
        CHECK (fresh.chordPath().size() == 3);
    }
    else
    {
        CHECK (false);
    }

    restored.clearChordPath();
    CHECK (restored.chordPath().empty());
}

void snapshot (juce::Component& c, const juce::File& file)
{
    if (file == juce::File())
        return;
    const auto image = c.createComponentSnapshot (c.getLocalBounds());
    file.deleteFile();
    juce::FileOutputStream out (file);
    CHECK (juce::PNGImageFormat().writeImageToStream (image, out));
}

template <typename T>
T* findChild (juce::Component& parent, const juce::String& buttonText = {})
{
    for (auto* child : parent.getChildren())
    {
        if (auto* match = dynamic_cast<T*> (child))
        {
            if constexpr (std::is_base_of_v<juce::Button, T>)
            {
                if (match->getButtonText() == buttonText)
                    return match;
            }
            else
            {
                return match;
            }
        }

        if (auto* found = findChild<T> (*child, buttonText))
            return found;
    }
    return nullptr;
}

// Wartet, bis ein Dialog oder eine Sprechblase von `parent` verschwunden ist. JUCE entfernt sie über die
// Nachrichtenschleife; auf einem ausgelasteten Build-Rechner kann das deutlich länger als 100 ms dauern.
template <typename T>
bool waitUntilGone (juce::Component& parent, int timeoutMs = 3000)
{
    for (int waited = 0; findChild<T> (parent) != nullptr && waited < timeoutMs; waited += 50)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
    return findChild<T> (parent) == nullptr;
}

juce::MouseEvent mouseAt (juce::Component& c, juce::Point<float> p, int mods = juce::ModifierKeys::leftButtonModifier)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys (mods), 1.0f, 0.0f, 0.0f,
             0.0f, 0.0f, &c, &c, now, p, now, 1, false };
}

constexpr int rightClick = juce::ModifierKeys::rightButtonModifier;
constexpr int shiftClick = juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier;

// Klicks ins Tonnetz: Mittelknoten = Grundton, Dreieck rechts oben = Dur-Dreiklang, Loslassen beendet alles.
void testTonnetzClicks()
{
    juce::MidiKeyboardState clicks;
    ViewState view;   // C-Dur, Oktave 3 -> Grundton C3 = MIDI 60, Modus "Ab Grundton"
    view.scaleAbs = theory::factoryScales()[0].mask;
    TonnetzComponent tonnetz (clicks, view);
    tonnetz.setBounds (0, 0, 800, 400);

    const auto centre = juce::Point<float> (400.0f, 200.0f);
    const float s = 384.0f / (6.0f * std::sqrt (3.0f) * 0.5f + 1.0f);   // Knotenabstand bei 400 px Höhe
    const auto down = [&] (juce::Point<float> p) { tonnetz.mouseDown (mouseAt (tonnetz, p)); };
    const auto up = [&] { tonnetz.mouseUp (mouseAt (tonnetz, centre)); };
    const auto sounding = [&clicks]
    {
        std::vector<int> notes;
        for (int n = 0; n < 128; ++n)
            if (clicks.isNoteOn (1, n))
                notes.push_back (n);
        return notes;
    };

    down (centre);
    CHECK ((sounding() == std::vector<int> { 60 }));
    up();
    CHECK (sounding().empty());

    down (centre + juce::Point<float> (0.5f * s, -s * std::sqrt (3.0f) / 6.0f));   // Schwerpunkt des Dur-Dreiecks
    CHECK ((sounding() == std::vector<int> { 60, 64, 67 }));
    tonnetz.mouseDrag (mouseAt (tonnetz, centre + juce::Point<float> (s, 0.0f)));    // Glissando zum Knoten G
    CHECK ((sounding() == std::vector<int> { 67 }));
    up();
    CHECK (sounding().empty());

    // Ein normaler Klick meldet, was er spielt; Ziehen spielt nur
    std::vector<std::vector<int>> played;
    tonnetz.onPlay = [&played] (std::vector<int> notes) { played.push_back (notes); };
    down (centre);
    tonnetz.mouseDrag (mouseAt (tonnetz, centre + juce::Point<float> (s, 0.0f)));
    up();
    down ({ 1.0f, 1.0f });   // daneben
    up();
    CHECK ((played == std::vector<std::vector<int>> { { 60 } }));

    // Rechtsklick bzw. Umschalt+Klick fixiert statt zu spielen; Ziehen spielt dann auch nichts
    std::vector<std::vector<int>> pinned;
    tonnetz.onPin = [&pinned] (std::vector<int> notes) { pinned.push_back (notes); };
    const auto triangle = centre + juce::Point<float> (0.5f * s, -s * std::sqrt (3.0f) / 6.0f);
    tonnetz.mouseDown (mouseAt (tonnetz, triangle, rightClick));
    tonnetz.mouseDrag (mouseAt (tonnetz, centre + juce::Point<float> (s, 0.0f), rightClick));
    CHECK (sounding().empty());
    tonnetz.mouseUp (mouseAt (tonnetz, centre, rightClick));
    tonnetz.mouseDown (mouseAt (tonnetz, centre + juce::Point<float> (0.5f * s, 0.0f), shiftClick));   // Kante C–G
    up();
    CHECK ((pinned == std::vector<std::vector<int>> { { 60, 67, 64 }, { 60, 67 } }) && sounding().empty() && played.size() == 1);

    // Das gedrückte Dreieck meldet seine Stelle im Gitter für den Akkordpfad
    down (triangle);
    const auto chords = tonnetz.pressedChords();
    CHECK (chords.size() == 1 && (chords[0] == theory::PathChord { { 0, false }, 0, 0 }));
    up();
    CHECK (tonnetz.pressedChords().empty());
    down (centre + juce::Point<float> (0.5f * s, 0.0f));   // Kante C–G
    CHECK ((tonnetz.pressedChords() == std::vector<theory::PathChord> { { { 0, false, theory::Triad::fifth }, 0, 0 } }));
    up();
    down (centre + juce::Point<float> (0.25f * s, -s * std::sqrt (3.0f) / 4.0f));   // Kante C–E
    CHECK ((tonnetz.pressedChords() == std::vector<theory::PathChord> { { { 0, false, theory::Triad::third }, 0, 0 } }));
    up();
    down (centre + juce::Point<float> (s, 0.0f));          // Knoten G
    CHECK ((tonnetz.pressedChords() == std::vector<theory::PathChord> { { { 7, false, theory::Triad::tone }, 1, 0 } }));
    up();

    view.pitchMode = true;   // echte Tonhöhen: links vom Mittelknoten liegt die Quinte darunter (F2 = 53)
    down (centre - juce::Point<float> (s, 0.0f));
    CHECK ((sounding() == std::vector<int> { 53 }));
    up();
}

// Rechtsklick auf Klaviatur und Griffbrett fixiert die Note, ohne sie zu spielen
void testPinGestures()
{
    juce::MidiKeyboardState clicks;
    ViewState view;
    std::vector<std::vector<int>> pinned, played;
    const auto collect = [&pinned] (std::vector<int> notes) { pinned.push_back (notes); };
    const auto hear = [&played] (std::vector<int> notes) { played.push_back (notes); };

    // JUCE trifft Tasten nur in Fenstern auf dem Bildschirm; darum hier direkt über die Tasten-Haken
    KeyboardComponent keys (clicks, view);
    keys.setBounds (0, 0, 840, 120);
    keys.onPin = collect;
    keys.onPlay = hear;
    CHECK (! keys.mouseDownOnKey (52, mouseAt (keys, {}, rightClick)));   // E2 fixieren, nicht spielen
    CHECK (! keys.mouseDraggedToKey (53, mouseAt (keys, {}, rightClick)));
    keys.mouseUpOnKey (53, mouseAt (keys, {}, rightClick));
    CHECK ((pinned == std::vector<std::vector<int>> { { 52 } }));
    CHECK (keys.mouseDownOnKey (52, mouseAt (keys, {})) && keys.mouseDraggedToKey (53, mouseAt (keys, {})));   // normaler Klick spielt
    CHECK (pinned.size() == 1 && (played == std::vector<std::vector<int>> { { 52 } }));

    FretboardComponent board (clicks, view);
    board.setBounds (0, 0, 984, 160);
    board.onPin = collect;
    board.onPlay = hear;
    board.mouseDown (mouseAt (board, board.centreOf (0, 3), shiftClick));   // tiefe E-Saite, 3. Bund = G1
    board.mouseUp (mouseAt (board, board.centreOf (0, 3), shiftClick));
    CHECK (pinned.size() == 2 && (pinned[1] == std::vector<int> { 43 }) && ! clicks.isNoteOn (1, 43));
    board.mouseDown (mouseAt (board, board.centreOf (0, 3)));
    CHECK (played.size() == 2 && (played[1] == std::vector<int> { 43 }) && clicks.isNoteOn (1, 43));
    board.mouseUp (mouseAt (board, board.centreOf (0, 3)));
}

std::vector<int> soundingNotes (const juce::MidiKeyboardState& state)
{
    std::vector<int> notes;
    for (int n = 0; n < 128; ++n)
        if (state.isNoteOn (1, n))
            notes.push_back (n);
    return notes;
}

// Klicks aufs Griffbrett: in allen vier Ausrichtungen spielt jede Stelle Leersaite + Bund.
void testFretboardClicks (const juce::File& outDir)
{
    juce::MidiKeyboardState clicks;
    ViewState view;   // Standardstimmung E1 A1 D2 G2 H2 E3, C-Dur
    view.scaleAbs = theory::factoryScales()[0].mask;
    FretboardComponent board (clicks, view);
    board.setBounds (0, 0, 984, 160);

    for (const bool lowTop : { false, true })
        for (const bool lefty : { false, true })
        {
            view.lowStringTop = lowTop;
            view.leftHanded = lefty;
            board.mouseDown (mouseAt (board, board.centreOf (0, 3)));   // tiefe E-Saite, 3. Bund = G1
            CHECK ((soundingNotes (clicks) == std::vector<int> { 43 }));
            board.mouseDrag (mouseAt (board, board.centreOf (5, 0)));   // Glissando zur leeren hohen e-Saite
            CHECK ((soundingNotes (clicks) == std::vector<int> { 64 }));
            board.mouseDrag (mouseAt (board, board.centreOf (2, 15)));  // D-Saite, 15. Bund = F3
            CHECK ((soundingNotes (clicks) == std::vector<int> { 65 }));
            board.mouseUp (mouseAt (board, board.centreOf (2, 15)));
            CHECK (soundingNotes (clicks).empty());
        }

    view.lowStringTop = false;   // Tabulatur, Rechtshänder: hohe Saite oben, Sattel links
    view.leftHanded = false;
    CHECK (board.centreOf (5, 0).y < board.centreOf (0, 0).y && board.centreOf (0, 0).x < board.centreOf (0, 12).x);
    view.lowStringTop = true;    // Spielerblick, Linkshänder: tiefe Saite oben, Sattel rechts
    view.leftHanded = true;
    CHECK (board.centreOf (5, 0).y > board.centreOf (0, 0).y && board.centreOf (0, 0).x > board.centreOf (0, 12).x);

    // Bildschirmfoto: DADGAD in d-Moll, D3 geklickt, F3 und A3 per MIDI -> d-Moll-Dreiklang
    view.tuning = theory::guitarTunings()[3].notes;
    view.root = 2;
    view.scale = theory::factoryScales()[1];
    view.scaleAbs = theory::rotate (view.scale.mask, 2);
    view.spelling = theory::spell (2, view.scale.mask);
    view.colours = { juce::Colour (0xffff3d7f), juce::Colour (0xff2ec4ff), juce::Colour (0xffffc23d), juce::Colour (0xffa98bff),
                     juce::Colour (0xff4ee38a) };
    view.active[62] = soundingFromClick;
    view.active[65] = view.active[69] = soundingFromInput;
    view.pinned[57] = 1;   // A1 auf der leeren A-Saite fixiert
    if (outDir != juce::File())
        snapshot (board, outDir.getChildFile ("08_griffbrett_linkshaender_dadgad.png"));
}

// Das Bedienfeld des Sequencers: Felder anklicken, Schritte entfernen, Knöpfe je nach Zustand
void testSequencerPanel (const juce::File& outDir, bool standalone)
{
    if (standalone)   // eigenes Tempo statt "Mit DAW"
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);
    TonnetzProcessor proc;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    ViewState view;
    view.colours[pinnedColour] = juce::Colour (0xff4ee38a);
    SequencerPanel panel (proc, view);
    panel.applyTexts();
    const auto update = [&]
    {
        view.sequence = proc.sequencer.state();
        view.recording = proc.sequencer.recording;
        view.started = proc.sequencer.started;
        view.playedLengths = proc.intParam ("sequencerTimed") != 0;
        view.pinStep = proc.pinStep();
        panel.setBounds (0, 0, 900, SequencerPanel::heightFor (view.sequence.count));
        panel.refresh();
    };
    const auto click = [&] (int cell, int mods = juce::ModifierKeys::leftButtonModifier)
    {
        panel.mouseDown (mouseAt (panel, panel.cellBounds (cell).getCentre(), mods));
        update();
    };
    const auto release = [&] { panel.mouseUp (mouseAt (panel, {})); update(); };
    auto* start = findChild<juce::TextButton> (panel, juce::String::fromUTF8 ("▶"));
    auto* stop = findChild<juce::TextButton> (panel, juce::String::fromUTF8 ("■"));
    auto* rest = findChild<juce::TextButton> (panel, i18n::tr ("sequencer.rest") + juce::String::fromUTF8 (" ▾"));
    const auto choose = [&] (const juce::String& text)   // Eintrag im Menü "Pause" wählen; false = gibt es nicht oder ist gesperrt
    {
        const auto menu = panel.restMenu();
        for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
            if (const auto& item = it.getItem(); item.text == text && item.isEnabled && item.action != nullptr)
            {
                item.action();
                update();
                return true;
            }
        return false;
    };
    auto* remove = findChild<juce::TextButton> (panel, i18n::tr ("sequencer.remove"));
    auto* length = findChild<juce::ComboBox> (panel);
    CHECK (start != nullptr && stop != nullptr && rest != nullptr && remove != nullptr && length != nullptr);
    if (start == nullptr || stop == nullptr || rest == nullptr || remove == nullptr || length == nullptr)
        return;

    proc.setPinsSendMidi (false);
    update();
    CHECK (! start->isEnabled());
    proc.sequencer.recording = true;   // leer aufnehmen: ▶ geht an und wartet, ■ beendet das Warten
    update();
    CHECK (start->isEnabled() && ! stop->isEnabled());
    start->onClick();
    update();
    CHECK (! start->isEnabled() && stop->isEnabled());
    stop->onClick();
    proc.sequencer.recording = false;
    update();
    CHECK (! start->isEnabled() && ! stop->isEnabled());
    proc.pin ({ 60 });
    proc.pin ({ 60, 67 });
    proc.pin ({ 60, 64, 67 });
    update();
    CHECK (start->isEnabled() && view.sequence.cursor == 3);
    CHECK (length->getText() == i18n::tr ("sequencer.played"));   // "+": neue Schritte so lang wie gespielt
    length->setSelectedId (8, juce::sendNotificationSync);
    update();
    CHECK (length->getText() == "1/2" && ! view.playedLengths);
    length->setSelectedItemIndex (0, juce::sendNotificationSync);
    update();
    CHECK (length->getText() == i18n::tr ("sequencer.played") && view.playedLengths);

    click (1);   // markieren und anhören, solange die Maustaste gedrückt ist
    CHECK (view.sequence.cursor == 1 && proc.pinState.isNoteOn (1, 67) && ! proc.pinState.isNoteOn (1, 64));
    release();
    CHECK (! proc.pinState.isNoteOn (1, 67) && view.pinStep < 0);
    length->setSelectedId (2, juce::sendNotificationSync);
    CHECK (proc.sequencer.state().steps[1].length == 2);
    proc.setStepLength (5);   // gespielte Längen stehen nicht alle in der Liste; "Gespielt" gibt es hier nicht
    update();
    CHECK (length->getText() == "5/16" && ! length->isItemEnabled (length->getItemId (0)) && view.playedLengths);
    const auto replace = i18n::tr ("sequencer.restReplace", { { "number", "2" } });
    CHECK (choose (replace) && proc.pins()[1].empty() && view.sequence.cursor == 2);
    click (1);
    release();
    CHECK (! choose (replace));              // ist schon eine
    CHECK (choose ("1/2") && proc.pins()[2].empty() && proc.sequencer.state().steps[2].length == 8 && view.sequence.cursor == 1);
    click (4);
    release();
    CHECK (choose ("2/1") && proc.pins().size() == 5 && proc.sequencer.state().steps[4].length == 32 && view.sequence.cursor == 5);
    proc.undoStep();
    proc.undoStep();
    update();

    click (0, rightClick);   // Rechtsklick entfernt, ebenso der Knopf den markierten Schritt
    CHECK (proc.pins().size() == 2 && ! proc.pinState.isNoteOn (1, 60));
    click (0);
    release();
    remove->onClick();
    update();
    CHECK ((proc.pins() == std::vector<std::vector<int>> { { 60, 64, 67 } }) && view.sequence.cursor == 0);
    click (1);
    release();
    proc.enterRest();
    update();
    click (2);               // das Feld "+": die nächste Eingabe hängt an, zu entfernen gibt es nichts
    release();
    CHECK (view.sequence.cursor == 2 && proc.pins().size() == 2 && ! remove->isEnabled());
    click (9);               // daneben passiert nichts
    release();
    CHECK (view.sequence.cursor == 2);

    for (int i = 0; i < 30; ++i)
        proc.pin ({ 60 });
    update();
    CHECK (! rest->isEnabled() && ! length->isEnabled() && view.sequence.count == 32);
    click (4);                               // voll: einfügen geht nicht mehr, umwandeln schon
    release();
    CHECK (rest->isEnabled() && ! choose ("1/4") && choose (i18n::tr ("sequencer.restReplace", { { "number", "5" } })));
    proc.undoStep();
    click (31);
    release();
    proc.pin ({ 60 });
    update();
    CHECK (panel.getLocalBounds().toFloat().contains (panel.cellBounds (31)));
    CHECK (findChild<juce::Slider> (panel)->isVisible() == standalone && findChild<juce::ToggleButton> (panel, i18n::tr ("sequencer.sync"))->isVisible() != standalone);
    if (standalone && outDir != juce::File())
        snapshot (panel, outDir.getChildFile ("18_sequencer_standalone.png"));
    for (auto* child : panel.getChildren())   // alles passt auch ins kleinste Fenster
        CHECK (! child->isVisible() || (panel.getLocalBounds().contains (child->getBounds()) && child->getWidth() > 30));
}

// Akkordpfad, Fixieren und Sprachwechsel im Plugin-Fenster, in der gerade eingestellten Sprache (Deutsch oder
// Englisch; die Bildschirmfotos dienen auch der jeweiligen Anleitung). Läuft vor testEditor: Dessen Dialog-Schritt
// stürzt unter Linux ohne Fenstermanager (Xvfb) ab; Windows und Mac sind davon nicht betroffen.
void testEditorFeatures (const juce::File& outDir)
{
    const bool english = i18n::current() == "en";
    const auto file = [&outDir, english] (const char* de, const char* en)
    {
        return outDir == juce::File() ? juce::File() : outDir.getChildFile (english ? en : de);
    };

    TonnetzProcessor proc;
    std::unique_ptr<TonnetzEditor> editor (dynamic_cast<TonnetzEditor*> (proc.createEditor()));
    CHECK (editor != nullptr);
    if (editor == nullptr)
        return;

    // Akkordpfad in C-Dur: C – a – F – G geklickt, nummeriert; danach Wechsel nach G-Dur: dieselben Akkorde
    editor->refreshView();
    if (auto* clear = findChild<juce::TextButton> (*editor, i18n::tr ("path.clear")))
        clear->onClick();
    CHECK (proc.chordPath().empty());
    for (const auto& chord : { std::vector<int> { 60, 64, 67 }, { 57, 60, 64 }, { 53, 57, 60 }, { 55, 59, 62 } })
    {
        for (const int n : chord)
            proc.clickState.noteOn (1, n, 0.8f);
        editor->refreshView();
        editor->refreshView();   // der Pfad nimmt auf, was zwei Abfragen lang steht
        for (const int n : chord)
            proc.clickState.noteOff (1, n, 0.0f);
        editor->refreshView();
        editor->refreshView();
    }
    const auto path = proc.chordPath();
    CHECK (path.size() == 4 && path[0].triad == theory::Triad ({ 0, false }) && path[3].triad == theory::Triad ({ 7, false }));
    snapshot (*editor, file ("09_pfad_c-dur.png", "en_09_path_c-major.png"));

    // Tonart-Erkennung wechselt nach G-Dur: per MIDI kam G-Dur-Material herein
    juce::AudioBuffer<float> audio (proc.getTotalNumOutputChannels(), 64);
    juce::MidiBuffer midi;
    for (const int n : { 55, 59, 62, 55, 57, 59, 60, 62, 64, 66, 67, 67, 71, 74 })
        midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90), 0);
    proc.processBlock (audio, midi);
    proc.inputState.allNotesOff (0);
    if (auto* detect = findChild<juce::TextButton> (*editor, i18n::tr ("header.detect")))
        detect->onClick();
    CHECK (proc.root() == 7 && proc.currentScale().name == "Major");
    editor->refreshView();
    const auto moved = proc.chordPath();
    CHECK (moved.size() == 4);
    for (size_t i = 0; i < moved.size(); ++i)
        CHECK (moved[i].triad == path[i].triad);
    snapshot (*editor, file ("10_pfad_nach_wechsel_g-dur.png", "en_10_path_after_change_g-major.png"));

    // Fixieren im Modus "Einprogrammieren": C-Dur-Dreieck, Kante C–E, Einzelton; ▶ spielt den zweiten Eintrag
    proc.setRoot (0);
    proc.setPinsSendMidi (false);
    proc.pin ({ 60, 64, 67 });
    proc.pin ({ 57, 60 });
    proc.pin ({ 65 });
    proc.stepPins (1);
    proc.stepPins (1);
    editor->refreshView();
    CHECK (proc.pinState.isNoteOn (1, 57) && proc.pinState.isNoteOn (1, 60) && ! proc.pinState.isNoteOn (1, 64));
    snapshot (*editor, file ("11_fixieren_einprogrammieren.png", "en_11_pins_program.png"));

    CHECK (findChild<juce::TextButton> (*editor, i18n::tr ("sequencer.clear")) != nullptr);   // beim Senden heißt er "Alle lösen"
    if (english)
    {
        proc.clearPins();
        return;
    }

    // Englische Oberfläche: alle Texte wechseln sofort, ohne das Fenster neu zu öffnen
    CHECK (i18n::setCurrent ("en"));
    editor->setDesignerOpen (true);
    editor->refreshView();
    CHECK (findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Settings…")) != nullptr);
    CHECK (findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Save as…")) != nullptr);
    CHECK (findChild<juce::TextButton> (*editor, "Clear path") != nullptr && findChild<juce::TextButton> (*editor, "Clear steps") != nullptr);
    CHECK (findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Einstellungen…")) == nullptr);
    snapshot (*editor, file ("12_english.png", "12_english.png"));
    CHECK (i18n::setCurrent ("de"));
    editor->refreshView();
    CHECK (findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Einstellungen…")) != nullptr);
    proc.clearPins();
}

// Der Sequencer im Plugin-Fenster: leer, laufend mit Einzeltönen, Zweiklängen und Dreiklängen, voll im kleinsten Fenster
// Klicks ins Tonnetz tragen Schritte ein, abschaltbar; der Akkordpfad zählt, was eingegeben wird, nicht, was abgespielt wird
void testClickEntry()
{
    using theory::Triad;
    TonnetzProcessor proc;
    FakePlayHead daw;
    proc.setPlayHead (&daw);
    proc.setPlayConfigDetails (0, 2, 48000.0, 480);
    std::unique_ptr<TonnetzEditor> editor (dynamic_cast<TonnetzEditor*> (proc.createEditor()));
    auto* tonnetz = editor != nullptr ? findChild<TonnetzComponent> (*editor) : nullptr;
    auto* panel = editor != nullptr ? findChild<SequencerPanel> (*editor) : nullptr;
    CHECK (tonnetz != nullptr && panel != nullptr);
    if (tonnetz == nullptr || panel == nullptr)
        return;

    juce::AudioBuffer<float> audio (2, 480);
    const auto run = [&] (juce::MidiBuffer midi = {})
    {
        proc.processBlock (audio, midi);
        for (int i = 0; i < 3; ++i)
            editor->refreshView();
    };
    const auto down = [&] (int mods = juce::ModifierKeys::leftButtonModifier)   // Mittelknoten = Grundton C3
    {
        tonnetz->mouseDown (mouseAt (*tonnetz, tonnetz->getLocalBounds().toFloat().getCentre(), mods));
    };
    const auto up = [&]
    {
        tonnetz->mouseUp (mouseAt (*tonnetz, {}));
        run();
    };
    const auto steps = [&proc] { return proc.pins().size(); };

    run();
    down();                                       // "MIDI senden": Ein Klick spielt nur
    run();
    CHECK (steps() == 0 && proc.clickState.isNoteOn (1, 60) && proc.chordPath().size() == 1);
    up();
    proc.clearChordPath();

    proc.setPinsSendMidi (false);
    run();
    down();                                       // "Einprogrammieren": klingt und ist ein Schritt, mit Nummer an der geklickten Stelle
    run();
    CHECK (steps() == 0 && proc.clickState.isNoteOn (1, 60));
    CHECK ((proc.chordPath() == std::vector<theory::PathChord> { { { 0, false, Triad::tone }, 0, 0 } }));
    const auto wait = [&run] (int ms) { for (int i = 0; i < ms / 10; ++i) run(); };   // bei 120 bpm sind 125 ms ein Sechzehntel
    wait (490);
    up();
    CHECK ((proc.pins() == std::vector<std::vector<int>> { { 60 } }) && proc.sequencer.state().steps[0].length == 4);
    wait (250);                                   // eine Achtel Pause, dann eine Achtel gehalten
    down();
    wait (250);
    up();
    const auto timed = proc.sequencer.state();
    CHECK (timed.count == 3 && timed.steps[1] == Sequencer::Step ({}, 2) && timed.steps[2] == Sequencer::Step ({ toNoteSet ({ 60 }), 2 }));

    proc.setStepLength (6);                       // feste Länge: sofort ein Schritt, ohne Pause, egal wie lange gehalten
    CHECK (proc.intParam ("sequencerTimed") == 0);
    wait (500);
    down();
    CHECK (steps() == 4 && proc.sequencer.state().steps[3] == Sequencer::Step ({ toNoteSet ({ 60 }), 6 }));
    wait (500);
    up();
    proc.usePlayedLengths();
    proc.sequencer.select (0);
    proc.setStepLength (3);                       // ein vorhandener Schritt: ändert nur ihn
    CHECK (proc.intParam ("sequencerTimed") == 1 && proc.sequencer.state().steps[0].length == 3);
    proc.clearPins();
    down();
    up();
    CHECK (steps() == 1);

    setChoice (proc, "sequencerClicks", 0);       // abgeschaltet: spielt nur; still eintragen geht weiter
    down();
    CHECK (steps() == 1 && proc.clickState.isNoteOn (1, 60));
    up();
    down (rightClick);
    CHECK (steps() == 2 && ! proc.clickState.isNoteOn (1, 60));
    up();
    setChoice (proc, "sequencerClicks", 1);

    proc.sequencer.recording = true;              // die Aufnahme trägt den Klick selbst ein, nicht doppelt
    down();
    wait (370);
    up();
    wait (250);
    run (notesOn ({ 64 }));                       // MIDI-Noten genauso: Pause 2, Dauer 1
    wait (110);
    run (notesOff ({ 64 }));
    const auto recorded = proc.sequencer.state();
    CHECK (steps() == 5 && recorded.steps[2] == Sequencer::Step ({ toNoteSet ({ 60 }), 3 })
           && recorded.steps[3] == Sequencer::Step ({}, 2) && recorded.steps[4] == Sequencer::Step ({ toNoteSet ({ 64 }), 1 }));
    proc.sequencer.recording = false;

    // Beim Laufen zählt der Pfad nur, was dazukommt: hier ein Akkord vom MIDI-Keyboard, aber nicht seine Reste
    proc.clearPins();
    proc.clearChordPath();
    for (const int note : { 62, 65, 69, 71 })
        proc.pin ({ note });
    daw.playing = true;
    const auto playFor = [&] (int blocks)
    {
        for (int i = 0; i < blocks; ++i, daw.quarters += 0.25)
            run();
    };
    playFor (40);
    CHECK (proc.chordPath().empty());
    run (notesOn ({ 60, 64, 67 }));
    playFor (6);
    run (notesOff ({ 67 }));
    playFor (6);
    run (notesOff ({ 60, 64 }));
    playFor (6);
    CHECK (proc.chordPath().size() == 1 && proc.chordPath()[0].triad == Triad ({ 0, false }));
    down();                                       // beim Laufen geklickt: hinten angehängt, nicht in den laufenden Schritt
    up();
    CHECK (steps() == 5 && proc.pins()[4] == std::vector<int> { 60 } && proc.chordPath().size() == 2);
    daw.playing = false;
    run();

    // Umschalten und Laden lassen alle Einträge zusammen klingen; gespielt hat das niemand
    const auto path = proc.chordPath();
    proc.setPinsSendMidi (true);
    run();
    CHECK (proc.pinState.isNoteOn (1, 62) && proc.chordPath() == path);
    juce::MemoryBlock saved;
    proc.getStateInformation (saved);
    proc.setStateInformation (saved.getData(), (int) saved.getSize());
    run();
    CHECK (proc.pinState.isNoteOn (1, 62) && proc.chordPath() == path);
    proc.setPinsSendMidi (false);
    run();

    // Der 16. Schritt braucht die zweite Reihe. Solange die Maustaste unten ist, bleibt das Tonnetz stehen und der Ton klingt
    while (steps() < 15)
        proc.pin ({ 62 });
    run();
    proc.setStepLength (4);                       // feste Länge: Der Schritt entsteht schon beim Drücken
    const int before = panel->getHeight();
    const auto modifiers = juce::ModifierKeys::currentModifiers;
    juce::ModifierKeys::currentModifiers = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier);
    down();
    run();
    CHECK (steps() == 16 && panel->getHeight() == before && proc.clickState.isNoteOn (1, 60));
    juce::ModifierKeys::currentModifiers = modifiers;
    up();
    CHECK (steps() == 16 && panel->getHeight() > before && ! proc.clickState.isNoteOn (1, 60));

    editor.reset();
    proc.setPlayHead (nullptr);
}

void testEditorSequencer (const juce::File& outDir)
{
    const bool english = i18n::current() == "en";
    const auto file = [&outDir, english] (const char* name)
    {
        return outDir == juce::File() ? juce::File() : outDir.getChildFile (juce::String (english ? "en_" : "") + name);
    };

    TonnetzProcessor proc;
    FakePlayHead daw;
    proc.setPlayHead (&daw);
    proc.setPlayConfigDetails (0, 2, 48000.0, 480);
    proc.setPinsSendMidi (false);
    std::unique_ptr<TonnetzEditor> editor (dynamic_cast<TonnetzEditor*> (proc.createEditor()));
    CHECK (editor != nullptr);
    if (editor == nullptr)
        return;
    editor->refreshView();
    auto* panel = findChild<SequencerPanel> (*editor);
    CHECK (panel != nullptr && panel->isVisible());
    auto* tonnetz = findChild<TonnetzComponent> (*editor);
    CHECK (tonnetz != nullptr);
    if (tonnetz == nullptr)
        return;
    auto* undo = findChild<juce::TextButton> (*editor, i18n::tr ("sequencer.undo"));
    CHECK (undo != nullptr && undo->isVisible() && ! undo->isEnabled());
    snapshot (*editor, file ("13_sequencer_leer.png"));

    const std::vector<std::pair<std::vector<int>, int>> tune { { { 60, 64, 67 }, 4 }, { { 64 }, 2 }, { { 67 }, 2 }, { { 57, 60 }, 4 }, { {}, 2 },
                                                               { { 69 }, 2 }, { { 53, 57, 60 }, 6 }, { { 65, 69 }, 2 }, { { 55, 62 }, 4 }, { { 55, 59, 62 }, 8 } };
    for (const auto& [notes, length] : tune)
    {
        proc.setStepLength (length);
        notes.empty() ? proc.enterRest() : tonnetz->onPin (notes);   // Rechtsklick: still, kommt aber in den Pfad
    }
    const auto programmed = proc.chordPath();                        // neun Einträge ohne die Pause, der älteste ist schon heraus
    CHECK (programmed.size() == 8 && programmed[0].triad == theory::Triad ({ 4, false, theory::Triad::tone })
           && programmed[2].triad == theory::Triad ({ 9, true, theory::Triad::third }) && programmed[7].triad == theory::Triad ({ 7, false }));
    juce::AudioBuffer<float> audio (2, 480);
    juce::MidiBuffer midi;
    daw.playing = true;
    for (const double quarter : { 0.0, 1.0, 1.5, 2.0, 3.5 })   // die DAW läuft bis in Schritt 6
    {
        daw.quarters = quarter;
        proc.processBlock (audio, midi);
        midi.clear();
        for (int i = 0; i < 2; ++i)
            editor->refreshView();
    }
    CHECK (proc.sequencer.state().playing == 5);
    snapshot (*editor, file ("14_sequencer_laeuft.png"));
    for (double quarter = 3.5; quarter < 20.0; quarter += 0.25)      // zwei ganze Durchläufe: Der Pfad bleibt, wie er war
    {
        daw.quarters = quarter;
        proc.processBlock (audio, midi);
        midi.clear();
        for (int i = 0; i < 2; ++i)
            editor->refreshView();
    }
    CHECK (proc.chordPath() == programmed);

    if (auto* clear = findChild<juce::TextButton> (*editor, i18n::tr ("sequencer.clear")); clear != nullptr && undo != nullptr)
    {
        const auto* clearPath = findChild<juce::TextButton> (*editor, i18n::tr ("path.clear"));
        CHECK (clearPath != nullptr && clearPath->getY() == clear->getY() && clearPath->getX() - clear->getRight() == 6);   // nebeneinander
        clear->onClick();
        CHECK (proc.pins().empty());
        undo->onClick();
        CHECK (proc.pins().size() == tune.size());
    }

    const int oneRow = panel != nullptr ? panel->getHeight() : 0;
    while (proc.pins().size() < (size_t) Sequencer::maxSteps)
        proc.pin ({ 56, 61, 63, 66 });
    proc.sequencer.select (20);
    proc.sequencer.recording = true;
    proc.setRoot (1);
    editor->setSize (900, 630);
    editor->setFretboardOpen (true);
    editor->refreshView();
    CHECK (panel != nullptr && panel->getHeight() > oneRow);   // die zweite Reihe braucht Platz
    snapshot (*editor, file ("15_sequencer_voll.png"));
    auto* designer = findChild<ScaleDesigner> (*editor);
    auto* board = findChild<FretboardPanel> (*editor);
    CHECK (designer != nullptr && board != nullptr);
    if (designer == nullptr || board == nullptr)
        return;
    CHECK (tonnetz->getHeight() >= 130);
    editor->setDesignerOpen (true);                            // für beides ist hier kein Platz: das Griffbrett weicht, und umgekehrt
    CHECK (designer->isVisible() && ! board->isVisible() && tonnetz->getHeight() >= 130);
    snapshot (*editor, file ("16_sequencer_designer.png"));
    editor->setFretboardOpen (true);
    CHECK (! designer->isVisible() && board->isVisible() && tonnetz->getHeight() >= 130);
    editor->setSize (1000, 700);                               // im Standardfenster bleibt auch mit voller Folge genug übrig
    CHECK (tonnetz->getHeight() >= 190);
    snapshot (*editor, file ("17_sequencer_griffbrett.png"));

    editor.reset();
    CHECK (! proc.sequencer.recording);                        // ohne Fenster nimmt nichts auf
    proc.setPlayHead (nullptr);
}

// Die Bildschirmfotos der englischen Anleitung (Übersicht, Griffbrett, Designer, Einstellungen) mit englischer
// Oberfläche; ein neues Plugin bekommt dabei englische Notennamen. Ohne Dialog-Schritt, läuft also auch unter Xvfb.
void testEditorEnglish (const juce::File& outDir)
{
    const auto file = [&outDir] (const char* name) { return outDir == juce::File() ? juce::File() : outDir.getChildFile (name); };

    CHECK (i18n::setCurrent ("en"));
    {
        TonnetzProcessor proc;
        CHECK (proc.apvts.getRawParameterValue ("noteNames")->load() == 1.0f);
        std::unique_ptr<TonnetzEditor> editor (dynamic_cast<TonnetzEditor*> (proc.createEditor()));
        CHECK (editor != nullptr);
        if (editor != nullptr)
        {
            editor->refreshView();
            CHECK (findChild<juce::TextButton> (*editor, "Detect key") != nullptr);
            snapshot (*editor, file ("en_01_c-major.png"));

            proc.setRoot (7);
            for (const int n : { 67, 71, 74 })
                proc.clickState.noteOn (1, n, 0.8f);
            proc.inputState.noteOn (1, 64, 0.8f);
            editor->setFretboardOpen (true);
            editor->refreshView();
            snapshot (*editor, file ("en_07_fretboard_g-major.png"));
            proc.clickState.allNotesOff (0);
            proc.inputState.allNotesOff (0);

            proc.setRoot (2);
            proc.setScale (theory::factoryScales()[24]);
            setChoice (proc, "octaveMode", 1);
            editor->setDesignerOpen (true);
            editor->refreshView();
            CHECK (findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Save as…")) != nullptr);
            snapshot (*editor, file ("en_03_designer_hirajoshi.png"));

            if (auto* button = findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Settings…")))
                button->onClick();
            auto* callout = findChild<juce::CallOutBox> (*editor);
            CHECK (callout != nullptr);
            if (callout != nullptr)
            {
                auto* languageBox = findChild<juce::ComboBox> (*callout);
                CHECK (languageBox != nullptr && languageBox->getText() == "English");
            }
            snapshot (*editor, file ("en_06_settings.png"));
            if (callout != nullptr)
                callout->dismiss();
            CHECK (waitUntilGone<juce::CallOutBox> (*editor));
        }
    }
    CHECK (i18n::setCurrent ("de"));
}

// Baut das Plugin-Fenster ohne DAW auf und speichert Bildschirmfotos typischer Zustände.
void testEditor (const juce::File& outDir)
{
    const auto file = [&outDir] (const char* name) { return outDir == juce::File() ? juce::File() : outDir.getChildFile (name); };

    TonnetzProcessor proc;
    std::unique_ptr<TonnetzEditor> editor (dynamic_cast<TonnetzEditor*> (proc.createEditor()));
    CHECK (editor != nullptr && editor->getWidth() == 1000);
    if (editor == nullptr)
        return;

    editor->refreshView();
    snapshot (*editor, file ("01_c-dur.png"));

    // G-Dur: G-Dur-Dreiklang geklickt, E kommt per MIDI dazu -> G-Dur und e-Moll klingen
    proc.setRoot (7);
    for (const int n : { 67, 71, 74 })
        proc.clickState.noteOn (1, n, 0.8f);
    proc.inputState.noteOn (1, 64, 0.8f);
    editor->refreshView();
    snapshot (*editor, file ("02_g-dur_akkorde.png"));

    // Griffbrett aufgeklappt: dieselben Töne leuchten dort an allen Stellen; bleibt für die folgenden Bilder offen
    editor->setFretboardOpen (true);
    editor->refreshView();
    auto* board = findChild<FretboardComponent> (*editor);
    CHECK (board != nullptr && board->isVisible() && board->getHeight() > 100);
    snapshot (*editor, file ("07_griffbrett_g-dur.png"));
    proc.clickState.allNotesOff (0);
    proc.inputState.allNotesOff (0);

    // Designer offen, Hirajoshi auf D, echte Tonhöhen
    proc.setRoot (2);
    proc.setScale (theory::factoryScales()[24]);
    setChoice (proc, "octaveMode", 1);
    editor->setDesignerOpen (true);
    editor->refreshView();
    snapshot (*editor, file ("03_designer_hirajoshi.png"));

    // Einstellungen (Sprache, Farben) als Sprechblase über dem Plugin-Fenster. Vor dem Dialog-Schritt, der unter
    // Linux ohne Fenstermanager abstürzt.
    if (auto* button = findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Einstellungen…")))
        button->onClick();
    auto* callout = findChild<juce::CallOutBox> (*editor);
    CHECK (callout != nullptr);
    if (callout != nullptr)   // Sprachauswahl mit beiden eingebauten Sprachen, aktuell Deutsch
    {
        auto* languageBox = findChild<juce::ComboBox> (*callout);
        CHECK (languageBox != nullptr && languageBox->getNumItems() == 2 && languageBox->getText() == "Deutsch");
    }
    snapshot (*editor, file ("06_einstellungen.png"));
    if (callout != nullptr)
        callout->dismiss();
    CHECK (waitUntilGone<juce::CallOutBox> (*editor));

    // Dialog "Speichern unter…" öffnet im Plugin-Fenster und verschwindet nach "Abbrechen" wieder
    if (auto* button = findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Speichern unter…")))
        button->onClick();
    auto* dialog = findChild<juce::AlertWindow> (*editor);
    CHECK (dialog != nullptr && dialog->getTextEditorContents ("category") == "Eigene");
    snapshot (*editor, file ("05_dialog_speichern.png"));
    if (dialog != nullptr)
        dialog->exitModalState (0);
    CHECK (waitUntilGone<juce::AlertWindow> (*editor));

    // Englische Namen, es-Moll, gespielt: es-Moll-Dreiklang
    setChoice (proc, "noteNames", 1);
    setChoice (proc, "octaveMode", 0);
    proc.setRoot (3);
    proc.setScale (theory::factoryScales()[1]);
    editor->setDesignerOpen (false);
    for (const int n : { 63, 66, 70 })
        proc.clickState.noteOn (1, n, 0.8f);
    editor->refreshView();
    snapshot (*editor, file ("04_englisch_es-moll.png"));
    proc.clickState.allNotesOff (0);

}
} // namespace

int main (int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juceInit;

    juce::File snapshotDir;
    if (argc > 1)
    {
        snapshotDir = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[1]));
        snapshotDir.createDirectory();
    }

    // Die Tests laufen auf Deutsch, unabhängig von Betriebssystem und gespeicherter Einstellung, und ohne
    // eigene Sprachdateien des Nutzers. Ein Settings-Objekt bleibt die ganze Zeit bestehen (wie im Plugin).
    juce::SharedResourcePointer<Settings> settings;
    i18n::setUserFolder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("TonnetzKeineSprachen"));
    CHECK (i18n::setCurrent ("de"));

    testTheory();
    testChordPath();
    testShapes();
    testLanguages();
    testLibrary();
    testProcessor();
    testPins();
    testSequencerPlayback();
    testSequencerInput();
    testSequencerTiming();
    testSequencerUndo();
    testProcessorSequencer();
    testProcessorPath();
    testTonnetzClicks();
    testPinGestures();
    testFretboardClicks (snapshotDir);
    testClickEntry();
    testSequencerPanel (snapshotDir, false);
    testSequencerPanel (snapshotDir, true);
    testEditorFeatures (snapshotDir);
    testEditorSequencer (snapshotDir);
    CHECK (i18n::setCurrent ("en"));
    testEditorFeatures (snapshotDir);
    testEditorSequencer (snapshotDir);
    CHECK (i18n::setCurrent ("de"));
    testEditorEnglish (snapshotDir);
    testEditor (snapshotDir);

    std::cout << (failures == 0 ? "ALLE TESTS OK" : "TESTS FEHLGESCHLAGEN") << " (" << failures << " Fehler)\n";
    return failures == 0 ? 0 : 1;
}

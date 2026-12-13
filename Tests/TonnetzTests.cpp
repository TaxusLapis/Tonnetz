// Selbsttests: prüfen die Musiktheorie, die Skalen-Bibliothek und den MIDI-Fluss ohne DAW.
// Aufruf: TonnetzTests.exe [Ordner für Bildschirmfotos]

#include "../Source/Theory.h"
#include "../Source/ScaleLibrary.h"
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>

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
    juce::AudioBuffer<float> audio (2, 64);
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

void setChoice (TonnetzProcessor& proc, const char* id, int index)
{
    auto* p = proc.apvts.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
}

template <typename T>
T* findChild (juce::Component& parent, const juce::String& buttonText = {})
{
    for (auto* child : parent.getChildren())
    {
        if (auto* match = dynamic_cast<T*> (child))
            if constexpr (std::is_base_of_v<juce::Button, T>)
            {
                if (match->getButtonText() == buttonText)
                    return match;
            }
            else
                return match;

        if (auto* found = findChild<T> (*child, buttonText))
            return found;
    }
    return nullptr;
}

juce::MouseEvent mouseAt (juce::Component& c, juce::Point<float> p)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys::leftButtonModifier, 1.0f, 0.0f, 0.0f,
             0.0f, 0.0f, &c, &c, now, p, now, 1, false };
}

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

    view.pitchMode = true;   // echte Tonhöhen: links vom Mittelknoten liegt die Quinte darunter (F2 = 53)
    down (centre - juce::Point<float> (s, 0.0f));
    CHECK ((sounding() == std::vector<int> { 53 }));
    up();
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
    proc.clickState.allNotesOff (0);
    proc.inputState.allNotesOff (0);

    // Designer offen, Hirajoshi auf D, echte Tonhöhen
    proc.setRoot (2);
    proc.setScale (theory::factoryScales()[24]);
    setChoice (proc, "octaveMode", 1);
    editor->setDesignerOpen (true);
    editor->refreshView();
    snapshot (*editor, file ("03_designer_hirajoshi.png"));

    // Dialog "Speichern unter…" öffnet im Plugin-Fenster und verschwindet nach "Abbrechen" wieder
    if (auto* button = findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Speichern unter…")))
        button->onClick();
    auto* dialog = findChild<juce::AlertWindow> (*editor);
    CHECK (dialog != nullptr && dialog->getTextEditorContents ("category") == "Eigene");
    snapshot (*editor, file ("05_dialog_speichern.png"));
    if (dialog != nullptr)
        dialog->exitModalState (0);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    CHECK (findChild<juce::AlertWindow> (*editor) == nullptr);

    // Farbdialog als Sprechblase über dem Plugin-Fenster
    if (auto* button = findChild<juce::TextButton> (*editor, juce::String::fromUTF8 ("Farben…")))
        button->onClick();
    auto* callout = findChild<juce::CallOutBox> (*editor);
    CHECK (callout != nullptr);
    snapshot (*editor, file ("06_farben.png"));
    if (callout != nullptr)
        callout->dismiss();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    CHECK (findChild<juce::CallOutBox> (*editor) == nullptr);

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

    testTheory();
    testLibrary();
    testProcessor();
    testTonnetzClicks();
    testEditor (snapshotDir);

    std::cout << (failures == 0 ? "ALLE TESTS OK" : "TESTS FEHLGESCHLAGEN") << " (" << failures << " Fehler)\n";
    return failures == 0 ? 0 : 1;
}

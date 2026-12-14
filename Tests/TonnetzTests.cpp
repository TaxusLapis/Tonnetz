// Selbsttests: prüfen die Musiktheorie, die Skalen-Bibliothek und den MIDI-Fluss ohne DAW.
// Aufruf: TonnetzTests[.exe] [Ordner für Bildschirmfotos]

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
    view.colours = { juce::Colour (0xffff3d7f), juce::Colour (0xff2ec4ff), juce::Colour (0xffffc23d), juce::Colour (0xffa98bff) };
    view.active[62] = 2;
    view.active[65] = view.active[69] = 1;
    if (outDir != juce::File())
        snapshot (board, outDir.getChildFile ("08_griffbrett_linkshaender_dadgad.png"));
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
    testFretboardClicks (snapshotDir);
    testEditor (snapshotDir);

    std::cout << (failures == 0 ? "ALLE TESTS OK" : "TESTS FEHLGESCHLAGEN") << " (" << failures << " Fehler)\n";
    return failures == 0 ? 0 : 1;
}

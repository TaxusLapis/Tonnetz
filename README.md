## Vorwort:

Dieses Plugin ist durch claude mit dem Modell Opus 5.5 erstellt worden, von mir kam nur die Anforderung. Basierend auf meinem Wunsch Tonleitern/Tonarten, die Zusammenhänge zwischen diesen und wie Akkorde eigentlich Aussehen zu verstehen. Das Plugin dient nur für mich als Werkzeug und Lernhilfe für Harmonien. Es bestehen kein Anspruch auf Vollständigkeit und keine Monetarisierungsabsichten.
Wenn es jemandem hilft beim Musikmachen wunderbar. Wenn nicht, auch gut. 

# Tonnetz

VST3-Instrument, Audio Unit und Standalone-Programm für Windows und macOS: ein klickbares **Tonnetz** mit **Klaviatur** und
aufklappbarem **Gitarrengriffbrett**, die sich der gewählten Tonart anpassen, und ein **Tonleiter-Designer** für eigene Skalen.
Jeder Klick sendet MIDI an die DAW. Ein nummerierter **Akkordpfad** zeigt die Reihenfolge der gespielten Akkorde, auch nach
einem Tonartwechsel. Töne, Intervalle und Dreiklänge lassen sich **fixieren**: gehalten oder als Schritte in einem
**Sequencer**, der mit der DAW läuft. Die Oberfläche gibt es auf **Deutsch und Englisch**, weitere Sprachen als JSON-Datei.
Die vollständige Anforderungsliste steht in [SPEZIFIKATION.md](SPEZIFIKATION.md).

*English:* see [In English](#in-english) below.

Die Bedienungsanleitung für Anwender (Windows und Mac): [docs/anleitung/Tonnetz-Anleitung.pdf](docs/anleitung/Tonnetz-Anleitung.pdf),
auf Englisch: [docs/anleitung/Tonnetz-Manual.pdf](docs/anleitung/Tonnetz-Manual.pdf).

| Wofür | Windows | Mac |
|---|---|---|
| Ableton Live und andere VST3-Programme | `Tonnetz.vst3` | `Tonnetz.vst3` |
| Logic Pro (im MIDI-FX-Slot) | – | `Tonnetz MIDI FX.component` |
| Andere Audio-Unit-Programme | – | `Tonnetz.component` |
| Ausprobieren ohne DAW | `Tonnetz.exe` | `Tonnetz.app` |

## Installation unter Windows

Der Windows-Build (64 Bit) entsteht auf GitHub (Workflow [`windows.yml`](.github/workflows/windows.yml)); Zusatzsoftware
ist nicht nötig.

1. Auf GitHub unter [*Actions → Windows*](https://github.com/TaxusLapis/Tonnetz/actions/workflows/windows.yml) den neuesten
   grünen Lauf öffnen und unten bei *Artifacts* **Tonnetz-Windows.zip** laden (angemeldet bei GitHub; GitHub hebt es
   90 Tage auf). Bei einem Release liegt dieselbe Datei dauerhaft unter
   [*Releases*](https://github.com/TaxusLapis/Tonnetz/releases). Entpacken, dann ist der Ordner `Tonnetz-Windows` da mit
   - `Tonnetz.vst3`: das Plugin für Ableton und andere VST3-Programme
   - `Tonnetz.exe`: das Standalone-Programm zum Ausprobieren ohne DAW, startet per Doppelklick
2. Ableton sucht VST3-Plugins in `C:\Program Files\Common Files\VST3`; der Ordner braucht Administratorrechte.
   Im Ordner `Tonnetz-Windows` PowerShell öffnen (im Explorer *Datei → In Terminal öffnen* bzw. Umschalt+Rechtsklick →
   *PowerShell-Fenster hier öffnen*); dieser Befehl kopiert das Plugin dorthin (Windows fragt einmal nach Bestätigung):

```powershell
Start-Process powershell -Verb RunAs -ArgumentList "-NoProfile -Command Copy-Item -Recurse -Force '$PWD\Tonnetz.vst3' 'C:\Program Files\Common Files\VST3\'"
```

Danach in Ableton: *Einstellungen → Plug-Ins → VST3-Plug-In-Systemordner verwenden* einschalten, dann *Neu scannen*.
Die Dateien sind nicht signiert; Windows kann beim ersten Start von `Tonnetz.exe` warnen
(*Weitere Informationen → Trotzdem ausführen*). Selbst gebaut liegen sie unter `build\Tonnetz_artefacts\Release`.

Der Ordner [`release/`](release/) im Repository enthält noch die erste Version (v1) ohne Akkordnummern, Fixieren und
englische Oberfläche.

Zum Ausprobieren ohne DAW: `Tonnetz.exe`.
Unter *Options → Audio/MIDI Settings* als MIDI-Ausgang z. B. „Microsoft GS Wavetable Synth“ wählen, dann klingen die Klicks.

## Installation auf dem Mac

Der Mac-Build entsteht auf GitHub (Workflow [`macos.yml`](.github/workflows/macos.yml)), weil sich Mac-Programme
nur auf einem Mac übersetzen lassen. Er läuft auf Apple Silicon und Intel ab macOS 10.13.

1. Auf GitHub unter [*Actions → macOS*](https://github.com/TaxusLapis/Tonnetz/actions/workflows/macos.yml) den neuesten
   grünen Lauf öffnen und unten bei *Artifacts* **Tonnetz-macOS.zip** laden (dafür muss man bei GitHub angemeldet sein;
   GitHub hebt es 90 Tage auf). Bei einem Release liegt dieselbe Datei dauerhaft unter
   [*Releases*](https://github.com/TaxusLapis/Tonnetz/releases). Per Doppelklick entpacken, dann ist der Ordner
   `Tonnetz-macOS` da.
2. DAW schließen, im Terminal (*Programme → Dienstprogramme*) das Installationsskript aufrufen. Liegt der Ordner nicht
   in *Downloads*: `bash ` tippen und `installieren.sh` aus dem Finder ins Terminal-Fenster ziehen.

```bash
bash ~/Downloads/Tonnetz-macOS/installieren.sh
```

Das Skript kopiert ohne Administratorrechte:

| Datei | Ziel | Wofür |
|---|---|---|
| `Tonnetz.vst3` | `~/Library/Audio/Plug-Ins/VST3` | Ableton Live und andere VST3-Programme |
| `Tonnetz.component` | `~/Library/Audio/Plug-Ins/Components` | dasselbe Instrument als Audio Unit |
| `Tonnetz MIDI FX.component` | `~/Library/Audio/Plug-Ins/Components` | Logic Pro, im MIDI-FX-Slot |
| `Tonnetz.app` | `~/Applications` | Standalone-Programm zum Ausprobieren |

Die Dateien sind nur ad hoc signiert, nicht von Apple beglaubigt (dafür bräuchte es ein bezahltes Entwicklerkonto).
macOS markiert alles aus dem Internet mit einer Quarantäne-Kennung und würde die Plugins dann nicht laden;
das Skript entfernt diese Kennung. Wer lieber von Hand kopiert, braucht danach
`xattr -dr com.apple.quarantine <Datei>` für jede kopierte Datei.

Eigene Skalen liegen auf dem Mac in `~/Documents/Tonnetz/Skalen` (Finder: *Dokumente*), eigene Sprachen in
`~/Documents/Tonnetz/Sprachen`, die persönlichen Einstellungen in `~/Library/Application Support/Tonnetz`. Beim ersten Speichern einer Skala fragt macOS eventuell,
ob die DAW auf den Ordner *Dokumente* zugreifen darf. Skalen-Dateien passen auf beiden Systemen.

Zum Ausprobieren ohne DAW: `Tonnetz.app` (nach der Installation unter *Programme* im Benutzerordner). Der Mac hat keinen
eingebauten MIDI-Klangerzeuger wie Windows; unter *Options → Audio/MIDI Settings* den MIDI-Ausgang an ein Programm mit
Instrument schicken, z. B. über den IAC-Treiber (*Audio-MIDI-Setup → Fenster → MIDI-Studio einblenden → IAC-Treiber →
Gerät ist online*) an GarageBand oder Logic.

## Einrichtung in Logic Pro (Mac)

Logic gibt den MIDI-Ausgang von Instrument-Plugins nicht an andere Spuren weiter. Dafür gibt es die Variante
**Tonnetz MIDI FX**, die direkt vor dem Instrument im selben Kanalzug sitzt:

1. Eine Software-Instrument-Spur mit dem Instrument anlegen, das klingen soll.
2. Im Kanalzug auf den Slot **MIDI FX** (über dem Instrument) klicken: *Audio Units → Eigenbau → Tonnetz MIDI FX*.
3. Klicks im Tonnetz, auf der Klaviatur oder dem Griffbrett spielen jetzt dieses Instrument.
   Ein MIDI-Keyboard und Regionen auf der Spur werden im Tonnetz angezeigt und unverändert durchgereicht.
4. Logic nimmt das Eingangssignal der Spur auf, nicht die Klicks. Um die Klicks aufzunehmen, bietet Logic
   (ab 10.5) im Kontextmenü des MIDI-FX-Slots den Befehl *Record MIDI to Track Here*
   (deutsch sinngemäß „MIDI hier auf Spur aufnehmen“).

Taucht das Plugin nicht auf: *Logic Pro → Einstellungen → Plug-in-Manager*, „Tonnetz“ suchen und
*Erneut prüfen* wählen.

## Einrichtung in Ableton Live 12

Auf Windows und Mac gleich, am besten mit der VST3-Version. Projekte lassen sich zwischen Windows und Mac austauschen.
Auf dem Mac *Einstellungen → Plug-Ins → VST3-Plug-In-Systemordner verwenden* einschalten.

1. **MIDI-Spur 1:** „Tonnetz“ als Instrument laden (Kategorie *Plug-Ins → VST3 → Eigenbau*).
2. **MIDI-Spur 2:** das Instrument laden, das klingen soll. *MIDI From* = Spur 1 (z. B. „1-Tonnetz“), darunter „Tonnetz“; *Monitor* = **In**.
   Wichtig: im unteren Feld wirklich „Tonnetz“ wählen, nicht „Pre FX“ oder „Post FX“. Die beiden reichen nur die
   Keyboard-Noten weiter, die Klicks entstehen erst im Plugin.
3. Klicks im Tonnetz, auf der Klaviatur oder auf dem Griffbrett spielen jetzt das Instrument auf Spur 2.
   Zum Aufnehmen Spur 2 scharfschalten (Strg+Klick, am Mac ⌘+Klick auf Arm, wenn Spur 1 ebenfalls scharf bleiben soll).
4. Ein MIDI-Keyboard oder Clips auf Spur 1 werden im Tonnetz angezeigt und ebenfalls an Spur 2 weitergereicht
   (Spur 1 dafür scharfschalten).

## Bedienung

| Was | Wie |
|---|---|
| Ton spielen | Knoten im Tonnetz, Taste oder Bundstelle anklicken; klingt, solange die Maustaste gedrückt ist |
| Intervall / Dreiklang | Kante (Quinte, große oder kleine Terz) bzw. Dreieck (Dur oder Moll) anklicken |
| Glissando | Mit gedrückter Maustaste über Knoten, Kanten, Dreiecke, Tasten oder Bünde ziehen |
| Tonart | Grundton und Skala oben wählen (◀ ▶ blättert), beides ist in der DAW automatisierbar |
| Tonart erkennen | Erst einige Noten spielen, dann den Knopf drücken (erkennt Dur/Moll) |
| Oktave / Modus | *Ab Grundton*: alle Töne in der Oktave ab dem Grundton. *Echte Tonhöhen*: jeder Knoten hat seine eigene Höhe (rechts +7, rechts oben +4, rechts unten +3) |
| Klaviatur verschieben | ◀ ▶ rechts über der Klaviatur |
| Akkordpfad | Die letzten 8 Akkorde, Zweiklänge und Töne, nummeriert und mit Pfeilen im Tonnetz, als Leiste darunter; *Pfad löschen* setzt ihn zurück |
| Fixieren | Rechtsklick oder Umschalt+Klick (Mac auch Ctrl-Klick) auf Knoten, Kante, Dreieck, Taste oder Bundstelle; noch einmal löst |
| Sequencer | Modus *Einprogrammieren* wählen, Schritte aufnehmen oder fixieren, ▶ oder die Wiedergabe der DAW starten |
| Einstellungen | *Einstellungen…*: Sprache (Deutsch, English, eigene) und die Farben für geklickt, MIDI-Eingang, Akkord, Pfad, fixiert. Gilt für alle Projekte |

Leitereigene Dreiecke tragen ihre Stufe (I, ii, ♭VI …). Leiterfremde Töne sind abgedunkelt, aber spielbar.

## Akkordpfad

Jeder neue Dur- oder Moll-Dreiklang kommt in den Pfad, egal ob geklickt, fixiert, in den Sequencer eingetragen oder per
MIDI-Keyboard gespielt; ebenso Zweiklänge (auf ihrer Kante) und Einzeltöne (auf ihrem Knoten). Was der Sequencer
abspielt, zählt nicht mit. Im Tonnetz trägt jeder Eintrag eine Nummer (1 = ältester), Pfeile zeigen die Richtung, der
neueste ist weiß umrandet. Die Leiste unter dem Tonnetz zeigt dieselbe Folge mit Akkord und Stufe: `1 C I → 2 a vi → 3 F IV → 4 G V`,
Zweiklänge als `A–C`, Einzeltöne als `♪C`.

Beim **Tonartwechsel**, von Hand oder mit *Tonart erkennen*, bleibt der Pfad stehen: dieselben Akkorde in derselben
Reihenfolge, dort, wo sie im neu zentrierten Tonnetz liegen, mit den Stufen der neuen Tonart. Dieselbe Folge heißt nach
dem Wechsel nach G-Dur `IV → ii → ♭VII → I`. Der Pfad wird im Projekt gespeichert; aufgezeichnet wird, solange das
Plugin-Fenster offen ist.

## Fixieren und Sequencer

Rechtsklick oder Umschalt+Klick fixiert einen Ton (Knoten, Taste, Bundstelle), ein Intervall (Kante) oder einen Dreiklang
(Dreieck). Was damit geschieht, bestimmt der Modus:

| Modus | Was passiert |
|---|---|
| **MIDI senden** | Fixieren sendet sofort Note-On; die Töne klingen, bis sie gelöst werden: dieselbe Geste noch einmal, Rechtsklick auf die Marke in der Leiste oder *Alle lösen*. Klicks auf einen fixierten Ton beenden ihn nicht. |
| **Einprogrammieren** | Klicks füllen, Fixieren füllt still die Schritte des Sequencers, der unter dem Tonnetz erscheint. |

**Sequencer:** bis zu 32 Schritte, jeder mit Einzelton, Zweiklang, Dreiklang, beliebigen anderen Noten oder Pause und mit
eigener Länge von 1/16 bis 2/1.

| Was | Wie |
|---|---|
| Klicken | Ein Klick in Tonnetz, Klaviatur oder Griffbrett spielt die Töne und trägt sie in den markierten Schritt ein; der Schalter *Klicks eintragen* stellt das ab |
| Dauer und Pausen | Feld *Länge* auf *Gespielt* (Standard): Ein Schritt wird so lang, wie du den Ton hältst, die Wartezeit bis zum nächsten (höchstens zwei Takte) wird eine Pause, beides auf Sechzehntel gerundet. Eine Länge von 1/16 bis 2/1 schaltet auf feste Schritte ohne Pausen um |
| Pause hinzufügen | *Pause ▾* und eine Länge wählen: Ist „+“ markiert, kommt sie ans Ende und trennt im Loop den letzten vom wieder ersten Schritt; sonst nach dem markierten Schritt |
| Aufnehmen im Stehen | *Aufnahme* einschalten und spielen (Maus oder MIDI-Keyboard): Jede Eingabe füllt den markierten Schritt, dann rückt die Markierung weiter |
| Aufnehmen im Laufen | Ein Ton ersetzt genau die Zeit, die du ihn hältst; bei fester Länge den Schritt, der gerade dran ist. Eine leere Folge spielt erst ab, wenn die Aufnahme aus ist |
| Still eingeben | Rechtsklick oder Umschalt+Klick auf Knoten, Kante, Dreieck, Taste oder Bundstelle; mit Strg (Mac Cmd) zum letzten Schritt dazu |
| Schritt ändern | Feld anklicken (spielt ihn auch), dann neu eingeben oder *Länge*, *Entfernen* oder *Pause ▾* → *in eine Pause umwandeln*; Rechtsklick auf das Feld entfernt ihn |
| Rückgängig | Nimmt die letzten 32 Änderungen an den Schritten zurück, auch *Schritte löschen* und Aufgenommenes |
| Abspielen | *Mit DAW*: läuft, stoppt und springt mit der DAW. ▶ ■ ohne DAW. \|◀ ▶\| Schritt für Schritt von Hand |
| Tempo | Das der DAW; in der Standalone-App ein eigenes Feld (ziehen, oder anklicken und eintippen) |

Zurück auf *MIDI senden* klingen alle eingegebenen Töne zusammen. Schritte, Längen und Modus werden im Projekt gespeichert.
Ein Projekt aus Version 1.5 im Modus *Einprogrammieren* spielt seine Einträge jetzt als Viertel mit, sobald die DAW läuft;
*Mit DAW* schaltet das ab.

## Sprache

*Einstellungen… → Sprache* schaltet die Oberfläche sofort um, ohne Neustart; beim ersten Start gilt die Sprache des
Systems. Die Notennamen (deutsch H/B oder englisch B/Bb) sind davon unabhängig und werden unten in der Leiste gewählt.
Parameternamen in der DAW wechseln beim nächsten Laden des Plugins.

Alle Texte stehen in JSON-Dateien ([`Resources/Sprachen/de.json`](Resources/Sprachen/de.json),
[`en.json`](Resources/Sprachen/en.json)). Eine **eigene Sprache**:

1. *Einstellungen… → Sprachordner…* öffnet `Dokumente\Tonnetz\Sprachen` (Mac: `~/Documents/Tonnetz/Sprachen`) und legt
   im Unterordner `Vorlagen` die eingebauten Dateien ab.
2. `Vorlagen/en.json` in den Ordner `Sprachen` kopieren und umbenennen, z. B. `fr.json`. Oben `"language"`
   (Anzeigename, z. B. `"Français"`) und `"code"` (z. B. `"fr"`) ändern.
3. Die Texte rechts vom Doppelpunkt übersetzen. Schlüssel links und Platzhalter wie `{name}` bleiben unverändert.
4. *Einstellungen…* erneut öffnen und die Sprache wählen.

Fehlende Texte erscheinen auf Englisch. Eine Datei mit dem Code `de` oder `en` ersetzt nur die darin enthaltenen Texte
der eingebauten Sprache.

## Gitarrengriffbrett

*Griffbrett* klappt es zwischen Tonnetz und Klaviatur auf. Bünde 0–15, jede Stelle zeigt ihren Ton in der Tonfarbe;
leiterfremde Töne sind klein und dunkel. Klingt eine Note, leuchten die Stellen mit genau dieser Tonhöhe kräftig,
alle anderen Stellen desselben Tons tragen einen farbigen Rand.

- **Stimmung:** aus der Liste (Standard, Drop D, Halbton tiefer, DADGAD, Open G, Open D, 7-Saiter, Bass 4/5)
  oder frei im Feld daneben, tiefste Saite zuerst mit Oktave wie in Ableton: `E1 A1 D2 G2 H2 E3`.
  Die Zahl der Einträge ist die Saitenzahl (1–10). Die Stimmung wird im Projekt gespeichert.
- **Ausrichtung:** *Tabulatur* (hohe Saite oben) oder *Spielerblick* (tiefe Saite oben), dazu *Linkshänder*
  (Sattel rechts). Gilt als persönliche Einstellung für alle Projekte.

Oktavzählung wie in Ableton und Logic: C3 = MIDI 60, die tiefe E-Saite der Gitarre ist also E1.

## Tonleiter-Designer

*Designer* klappt den Editor auf. Jede Änderung ist sofort im Tonnetz und auf der Klaviatur zu sehen.

- **12 Ton-Schalter** relativ zum Grundton, oder eine **Formel**: Halbtonschritte `2-1-2-2-1-3-1`
  oder Stufen ab 0 `0 2 3 5 7 8 11`. Ungültige Eingaben werden rot umrandet und nicht übernommen.
- **Neu, Speichern, Speichern unter…, Umbenennen…, Löschen**, wie Presets in einem Synthesizer.
  Löschen verschiebt die Datei in den Papierkorb.
- Die 35 Ableton-Skalen sind schreibgeschützt. Wer sie ändert, bearbeitet eine Kopie.
- Eigene Skalen liegen als JSON in `Dokumente\Tonnetz\Skalen\<Kategorie>\<Name>.json`
  (Mac: `~/Documents/Tonnetz/Skalen/<Kategorie>/<Name>.json`).
  Unterordner sind Kategorien. Die gerade aktive Skala wird zusätzlich im DAW-Projekt gespeichert.

## Selbst bauen

### Windows

Voraussetzungen: Visual Studio 2022 (C++), CMake ≥ 3.22, Git. JUCE 8.0.15 wird beim ersten Konfigurieren geladen.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
```

```powershell
cmake --build build --config Release --target Tonnetz_VST3 Tonnetz_Standalone
```

Selbsttests (Musiktheorie, Akkordpfad, Sprachen, Bibliothek, MIDI-Fluss, Fixieren, Sequencer, Klicks in Tonnetz, Klaviatur und
Griffbrett, Dialoge), optional mit Bildschirmfotos in `build\snapshots`:

```powershell
cmake --build build --config Debug --target TonnetzTests; .\build\TonnetzTests_artefacts\Debug\TonnetzTests.exe build\snapshots
```

### macOS

Voraussetzungen: Xcode (oder nur die *Command Line Tools*: `xcode-select --install`), CMake ≥ 3.22
(`brew install cmake`). CMake baut automatisch ein Universal Binary (arm64 + x86_64) ab macOS 10.13.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build --config Release --parallel
```

Danach liegen unter `build/Tonnetz_artefacts/Release` die Ordner `AU`, `VST3` und `Standalone`,
unter `build/TonnetzMidiFX_artefacts/Release/AU` die Logic-Variante. Selbsttests für beide Varianten:

```bash
build/TonnetzTests_artefacts/Release/TonnetzTests build/snapshots && build/TonnetzTestsMidiFX_artefacts/Release/TonnetzTestsMidiFX
```

Apples Prüfprogramm für Audio Units, nachdem beide `.component` nach `~/Library/Audio/Plug-Ins/Components` kopiert sind:

```bash
auval -v aumu Tnz1 Eign && auval -v aumi Tnz2 Eign
```

### Neue Version veröffentlichen

Die Versionsnummer steht in `CMakeLists.txt` (`project(Tonnetz VERSION 1.7.0 …)`) und oben in beiden Anleitungen
(„Version 1.7“). Für ein Release zuerst diese Stellen erhöhen, auf `main` bringen und dann auf GitHub unter *Releases →
Draft a new release* einen Tag mit derselben Nummer anlegen, z. B. `v1.8`. Der Tag startet beide Workflows; sie hängen
`Tonnetz-Windows.zip` und `Tonnetz-macOS.zip` nach etwa 20 Minuten selbst an das Release.

### Anleitung (PDF)

Die Anleitungen entstehen aus `docs/anleitung/Tonnetz-Anleitung.html` und `docs/anleitung/Tonnetz-Manual.html` (englisch).
Die Bilder daneben sind Kopien der Bildschirmfotos aus `build\snapshots`; welches Bild woher stammt, steht oben in der
jeweiligen HTML-Datei (z. B. `pfad.png` = `09_pfad_c-dur.png`, `en-path.png` = `en_09_path_c-major.png`). Die Workflows
legen dieselben Bilder im Artifact *Testberichte-macOS* bzw. *Testberichte-Windows* ab. Nach Änderungen beide PDFs neu
drucken, unter Windows mit Edge:

```powershell
$d = "$PWD\docs\anleitung"; foreach ($n in "Tonnetz-Anleitung", "Tonnetz-Manual") { Start-Process -Wait "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe" "--headless=new --no-pdf-header-footer --user-data-dir=`"$env:TEMP\tonnetz-edge`" --print-to-pdf=`"$d\$n.pdf`" `"$d\$n.html`"" }
```

Am Mac mit Chrome:

```bash
for n in Tonnetz-Anleitung Tonnetz-Manual; do "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome" --headless=new --no-pdf-header-footer --print-to-pdf="$PWD/docs/anleitung/$n.pdf" "file://$PWD/docs/anleitung/$n.html"; done
```

Die Anleitung ist für Segoe UI gesetzt. Wo die Schrift fehlt (Mac, Linux), nimmt der Browser Arial; der Aufbau bleibt
gleich, nur das Schriftbild wirkt etwas anders.

## In English

Tonnetz is a VST3 instrument, Audio Unit and standalone app for Windows and macOS: a clickable **Tonnetz** with a
**keyboard** and a fold-out **guitar fretboard** that follow the chosen key, plus a **scale designer** for your own scales.
Every click sends MIDI to your DAW. The interface is available in **English and German**; choose it under
*Settings… → Language* (on first start Tonnetz follows the system language). The user manual in English:
[docs/anleitung/Tonnetz-Manual.pdf](docs/anleitung/Tonnetz-Manual.pdf).

- **Download:** under [*Actions → Windows*](https://github.com/TaxusLapis/Tonnetz/actions/workflows/windows.yml) or
  [*Actions → macOS*](https://github.com/TaxusLapis/Tonnetz/actions/workflows/macos.yml), open the latest green run and
  download **Tonnetz-Windows.zip** or **Tonnetz-macOS.zip** under *Artifacts* (requires a GitHub login). Windows: copy
  `Tonnetz.vst3` to `C:\Program Files\Common Files\VST3`. Mac: run `bash ~/Downloads/Tonnetz-macOS/installieren.sh`.
- **Ableton Live:** load Tonnetz on MIDI track 1; on MIDI track 2 set *MIDI From* to track 1 / “Tonnetz” and *Monitor*
  to *In*. **Logic Pro:** load *Tonnetz MIDI FX* into the MIDI FX slot of a software instrument track.
- **Chord path:** the last 8 chords, dyads and single notes you click, enter or play are numbered in the Tonnetz and
  listed below it with their degree; what the sequencer plays back is not counted. When the key
  changes (by hand or with *Detect key*) the same chords stay in the same order, drawn where they lie in the new key,
  with the degrees of the new key.
- **Pinning:** right-click or Shift+click a node, edge, triangle, key or fret. *Send MIDI* holds pinned notes until
  released; *Program* pins silently into the steps of the sequencer. Switching back to *Send MIDI* sounds all pinned
  notes together.
- **Sequencer** (mode *Program*): up to 32 steps, each with a single note, dyad, triad, any other notes or a rest, and
  each with its own length from 1/16 to 2/1. Clicks add steps (switch off *Clicks add steps* to only play).
  With *Length* set to *Played* (default) a step lasts as long as you hold the note, and the time until the next one (two
  bars at most) becomes a rest, both rounded to sixteenths; 1/16 to 2/1 gives steps of a fixed length instead. *Rest ▾*
  adds a rest of a chosen length at the end (a gap before the loop repeats) or after the marked step. *Record*
  takes mouse clicks and MIDI notes; while the sequencer is running, a note replaces exactly the time you hold it. *Undo* takes back the last 32 changes. *With DAW* follows the DAW's transport; ▶ ■ play it without the DAW.
- **Your own language:** *Settings… → Language folder…* opens `Documents/Tonnetz/Sprachen` and puts the built-in files
  into the subfolder `Vorlagen` (templates). Copy `Vorlagen/en.json` to `Sprachen/fr.json`, change `"language"` and
  `"code"`, translate the texts right of the colon (keep keys and placeholders such as `{name}`), then reopen *Settings…*.

## Lizenz

Copyright (C) 2026 TaxusLapis

Tonnetz ist freie Software: Du darfst es unter den Bedingungen der GNU Affero General Public License,
Version 3, wie von der Free Software Foundation veröffentlicht, weitergeben und verändern.
Es wird ohne jede Gewährleistung bereitgestellt. Den Volltext enthält [LICENSE](LICENSE).

Das fertige Plugin enthält das JUCE Framework (hier unter AGPLv3 genutzt) und weitere Bibliotheken,
etwa das VST3 SDK von Steinberg (MIT). Deren Lizenzhinweise stehen in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) und gehören zu jeder Weitergabe des Plugins dazu.
Wer das kompilierte Plugin weitergibt, muss auch den Quelltext mitgeben oder zugänglich machen (AGPLv3, Abschnitt 6).

Der Code ist überwiegend mit Claude (Anthropic) erzeugt; Claude ist in der Git-Historie als Autor eingetragen.

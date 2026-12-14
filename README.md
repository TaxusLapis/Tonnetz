## Vorwort:

Dieses Plugin ist durch claude mit dem Modell Opus 5.5 erstellt worden, von mir kam nur die Anforderung. Basierend auf meinem Wunsch Tonleitern/Tonarten, die Zusammenhänge zwischen diesen und wie Akkorde eigentlich Aussehen zu verstehen. Das Plugin dient nur für mich als Werkzeug und Lernhilfe für Harmonien. Es bestehen kein Anspruch auf Vollständigkeit und keine Monetarisierungsabsichten.
Wenn es jemandem hilft beim Musikmachen wunderbar. Wenn nicht, auch gut. 

# Tonnetz

VST3-Instrument, Audio Unit und Standalone-Programm für Windows und macOS: ein klickbares **Tonnetz** mit **Klaviatur** und
aufklappbarem **Gitarrengriffbrett**, die sich der gewählten Tonart anpassen, und ein **Tonleiter-Designer** für eigene Skalen.
Jeder Klick sendet MIDI an die DAW. Die vollständige Anforderungsliste steht in [SPEZIFIKATION.md](SPEZIFIKATION.md).

Die Bedienungsanleitung für Anwender (Windows und Mac): [docs/anleitung/Tonnetz-Anleitung.pdf](docs/anleitung/Tonnetz-Anleitung.pdf).

| Wofür | Windows | Mac |
|---|---|---|
| Ableton Live und andere VST3-Programme | `Tonnetz.vst3` | `Tonnetz.vst3` |
| Logic Pro (im MIDI-FX-Slot) | – | `Tonnetz MIDI FX.component` |
| Andere Audio-Unit-Programme | – | `Tonnetz.component` |
| Ausprobieren ohne DAW | `Tonnetz.exe` | `Tonnetz.app` |

## Installation unter Windows

Fertig gebaut für Windows (64 Bit) liegt alles im Ordner [`release/`](release/); Zusatzsoftware ist nicht nötig:

- `release/Tonnetz.vst3`: das Plugin für Ableton und andere VST3-Programme
- `release/Tonnetz.exe`: das Standalone-Programm zum Ausprobieren ohne DAW, startet per Doppelklick

Auf GitHub das Repository über *Code → Download ZIP* laden und entpacken. Ableton sucht VST3-Plugins in
`C:\Program Files\Common Files\VST3`; der Ordner braucht Administratorrechte. Im entpackten Ordner kopiert dieser
Befehl das Plugin dorthin (Windows fragt einmal nach Bestätigung):

```powershell
Start-Process powershell -Verb RunAs -ArgumentList "-NoProfile -Command Copy-Item -Recurse -Force '$PWD\release\Tonnetz.vst3' 'C:\Program Files\Common Files\VST3\'"
```

Danach in Ableton: *Einstellungen → Plug-Ins → VST3-Plug-In-Systemordner verwenden* einschalten, dann *Neu scannen*.
Die Dateien sind nicht signiert; Windows kann beim ersten Start von `Tonnetz.exe` warnen
(*Weitere Informationen → Trotzdem ausführen*). Selbst gebaut liegen sie unter `build\Tonnetz_artefacts\Release`.

Zum Ausprobieren ohne DAW: `release\Tonnetz.exe`.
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

Eigene Skalen liegen auf dem Mac in `~/Documents/Tonnetz/Skalen` (Finder: *Dokumente*), die persönlichen
Einstellungen in `~/Library/Application Support/Tonnetz`. Beim ersten Speichern einer Skala fragt macOS eventuell,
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
| Farben | *Farben…*: geklickt, MIDI-Eingang, Akkord, Pfad. Gilt für alle Projekte |
| Akkordpfad | Die letzten 8 Akkorde als verblassende Spur; *Pfad löschen* setzt sie zurück |

Leitereigene Dreiecke tragen ihre Stufe (I, ii, ♭VI …). Leiterfremde Töne sind abgedunkelt, aber spielbar.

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

Selbsttests (Musiktheorie, Bibliothek, MIDI-Fluss, Klicks in Tonnetz und Griffbrett, Dialoge), optional mit Bildschirmfotos in `build\snapshots`:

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

### Anleitung (PDF)

Die Anleitung entsteht aus `docs/anleitung/Tonnetz-Anleitung.html`; die Bilder daneben sind Kopien aus `build\snapshots`
(`01_c-dur.png`, `07_griffbrett_g-dur.png`, `03_designer_hirajoshi.png`). Der Mac-Workflow legt dieselben Bilder im
Artifact *Testberichte* ab. Nach Änderungen die PDF neu drucken, unter Windows mit Edge:

```powershell
$d = "$PWD\docs\anleitung"; Start-Process -Wait "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe" "--headless=new --no-pdf-header-footer --user-data-dir=`"$env:TEMP\tonnetz-edge`" --print-to-pdf=`"$d\Tonnetz-Anleitung.pdf`" `"$d\Tonnetz-Anleitung.html`""
```

Am Mac mit Chrome:

```bash
"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome" --headless=new --no-pdf-header-footer --print-to-pdf="$PWD/docs/anleitung/Tonnetz-Anleitung.pdf" "file://$PWD/docs/anleitung/Tonnetz-Anleitung.html"
```

Die Anleitung ist für Segoe UI gesetzt. Wo die Schrift fehlt (Mac, Linux), nimmt der Browser Arial; der Aufbau bleibt
gleich, nur das Schriftbild wirkt etwas anders.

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

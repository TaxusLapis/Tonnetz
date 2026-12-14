# Tonnetz – Spezifikation und Umsetzungsplan

Stand: 14.12.2026 · Ziel-DAW: Ableton Live 12 Suite, auf dem Mac zusätzlich Logic Pro · Plattform: Windows 11 und macOS

## 1 Ziel

Ein VST3-Plugin, das ein Tonnetz und eine Klaviatur nebeneinander zeigt. Beide sind klickbar, beide leuchten gegenseitig mit, jeder Klick geht als MIDI an die DAW und spielt dort das gewählte Instrument. Das Tonnetz passt sich der gewählten Tonart an. Ein Tonleiter-Designer verwaltet eigene Skalen wie Benutzer-Presets eines Synthesizers.

## 2 Technische Entscheidungen

| Thema | Entscheidung | Weshalb |
|---|---|---|
| Sprache, Framework | C++20 mit **JUCE 8** | Branchenstandard für Audio-Plugins. Liefert VST3-Hülle, Oberfläche, MIDI, Zustandsspeicherung und eine fertige klickbare Klaviatur, die wir nur erweitern. |
| Bauwerkzeug | CMake + Visual Studio 2022 (beides vorhanden); auf dem Mac CMake + Xcode bzw. Command Line Tools | JUCE bindet sich direkt in CMake ein; kein zusätzliches Werkzeug nötig. Der Mac-Build läuft auf GitHub Actions (macOS-Runner), weil Mac-Programme nur auf einem Mac übersetzt werden. |
| Formate | **VST3** + **Standalone-App**; auf dem Mac zusätzlich **Audio Unit** (Instrument) und **AU-MIDI-Effekt** für Logic | VST2 wird von Steinberg nicht mehr vergeben. Die Standalone-App dient zum Testen ohne DAW. Logic lädt nur Audio Units und leitet den MIDI-Ausgang von Instrumenten nicht weiter; ein MIDI-Effekt im MIDI-FX-Slot spielt das Instrument derselben Spur. |
| Plugin-Typ | „Instrument“ mit MIDI-Eingang und -Ausgang, gibt stilles Audio aus | Ableton lädt keine VST3-MIDI-Effekte von Drittherstellern. Als Instrument sitzt es auf einer MIDI-Spur, und Ableton kann seinen MIDI-Ausgang an andere Spuren weiterleiten. |
| Oktavzählung | Wie Ableton: **C3 = MIDI-Note 60** | Gleiche Zahlen im Plugin und in Live. |
| Lizenz | JUCE 8 ist für private Nutzung kostenlos (Starter-Lizenz bzw. AGPLv3) | Bei einem späteren Verkauf die JUCE-Lizenz erneut prüfen. |
| Versionsverwaltung | Lokales Git-Repository im Projektordner, ohne Server | Jeder Umsetzungsschritt ist ein nachvollziehbarer, umkehrbarer Stand. |

## 3 Anforderungen

### A1 Darstellung

- **A1.1 Klassisches Tonnetz:** Dreiecksgitter. Waagerecht Quinten (+7 Halbtöne), nach rechts oben große Terzen (+4), nach rechts unten kleine Terzen (+3). Jedes Dreieck ist ein Dur- oder Moll-Dreiklang. Etwa 11 × 7 Knoten; jede Tonklasse kommt mehrfach vor.
- **A1.2 Klaviatur:** 3 Oktaven (36 Tasten), mit ◀ ▶ oktavweise verschiebbar.
- **A1.3 Zuordnung auf einen Blick:**
  - 12 feste Tonfarben, identisch auf Taste und Knoten.
  - Notennamen auf allen Tasten und Knoten.
  - Hover: Maus über einer Taste lässt alle Knoten dieser Tonklasse aufleuchten, und umgekehrt.
- **A1.4 Notennamen umschaltbar:** Deutsch (C D E F G A H, Cis, Es, B) oder Englisch (C D E F G A B, C#, Eb, Bb).
- **A1.5 Optik:** dunkel. Fenster frei skalierbar mit festem Seitenverhältnis.

### A2 Klickbarkeit

- **A2.1 Klickbar sind:**
  - Knoten (ein Ton)
  - Kanten (Intervall, zwei Töne)
  - Dreiecke (Dreiklang, drei Töne)
  - Klaviertasten; Ziehen über die Tasten spielt die Töne nacheinander.
- **A2.2 Tondauer:** Ein Ton klingt, solange die Maustaste gedrückt ist.
- **A2.3 Velocity:** ein Regler (1–127, Standard 100) für alle Klicks.
- **A2.4 Oktavmodus, umschaltbar:**
  - **„Ab Grundton“:** Jede Tonklasse erklingt in der Oktave, die beim Grundton beginnt. Ein Regler wählt die Oktave (Standard 3, bei G-Dur also G3 bis Fis4).
  - **„Echte Tonhöhen“:** Jeder Knoten hat eine feste Tonhöhe. Der Mittelknoten ist der Grundton in der gewählten Oktave, nach rechts +7, nach rechts oben +4, nach rechts unten +3. Die Beschriftung zeigt dann die Oktave mit (z. B. „E4“). Dreiecke ergeben Dreiklänge in enger Lage. Knoten außerhalb von MIDI 0–127 werden ausgegraut.

### A3 Optisches Feedback

- **A3.1 Mitleuchten:** Jeder klingende Ton leuchtet in beiden Ansichten: die Taste und alle Knoten seiner Tonklasse. Im Modus „Echte Tonhöhen“ bekommt der exakte Knoten zusätzlich einen Ring.
- **A3.2 MIDI-Eingang:** Eingehendes MIDI (Keyboard, Clip) wird angezeigt und unverändert durchgereicht.
- **A3.3 Eigene Farben für vier Zustände:** geklickter Ton, eingehende MIDI-Note, erkannter Akkord und Akkordpfad. Alle vier sind per Farbwähler einstellbar und gelten als persönliche Einstellung in allen Projekten.
- **A3.4 Akkorderkennung:** Dur- und Moll-Dreiklänge aus allen klingenden Tönen (Klicks und MIDI-Eingang). Ihr Dreieck wird gefüllt, der Name steht als Text daneben (z. B. „a-Moll“). Bei mehr Tönen werden alle enthaltenen Dreiklänge markiert, z. B. Cmaj7 → C-Dur und e-Moll.
- **A3.5 Akkordpfad:** Die letzten 8 erkannten Akkorde bleiben als verblassende Dreiecke sichtbar, in zeitlicher Reihenfolge verbunden. Ein Button „Pfad löschen“ setzt ihn zurück.

### A4 MIDI an die DAW

- **A4.1 Klicks:** erzeugen Note-On/Note-Off auf MIDI-Kanal 1 und gehen über den MIDI-Ausgang des Plugins an die DAW.
- **A4.2 Zusammenführung:** Eingehendes MIDI wird mit den Klicks zusammen ausgegeben.
- **A4.3 Plattform:**
  - Windows 64 Bit: VST3 und Standalone.
  - macOS ab 10.13, Universal Binary (Apple Silicon und Intel): VST3, Audio Unit (Instrument), Audio Unit „Tonnetz MIDI FX“ (MIDI-Effekt für den MIDI-FX-Slot von Logic Pro) und Standalone.
  - Beide Plattformen speichern den Projektzustand gleich; VST3-Projekte lassen sich zwischen Windows und Mac austauschen.

### A5 Tonart

- **A5.1 Auswahl:** Grundton (12 Töne) und Skala manuell wählbar. Beide sind automatisierbar. Der Skala-Parameter umfasst die 35 Ableton-Skalen plus den Eintrag „Eigene Skala“, das ist die aktuell aus der Bibliothek geladene.
- **A5.2 Button „Tonart erkennen“:** schätzt aus den zuletzt gespielten Noten Grundton und Dur/Moll (Krumhansl-Verfahren) und übernimmt das Ergebnis. Erkennt nur Dur/Moll; exotische Skalen lassen sich aus wenigen Noten nicht zuverlässig unterscheiden.
- **A5.3 Skalen:** alle 35 Skalen aus Ableton Live 12 (Anhang A) und eigene Skalen (A6).
- **A5.4 Was sich bei der Tonartwahl ändert:**
  - Skalentöne werden hervorgehoben; leiterfremde Töne werden abgedunkelt, bleiben aber sichtbar und spielbar.
  - Das Tonnetz zentriert sich auf den Grundton.
  - Leitereigene Dreiecke tragen ihre Stufe in römischen Ziffern: groß = Dur, klein = Moll, ♭/♯ bezogen auf die Dur-Tonleiter. In c-Moll z. B. i, iv, v, ♭III, ♭VI, ♭VII.
  - Notennamen bekommen die passenden Vorzeichen: Fis in D-Dur, Ges in Des-Dur.

### A6 Tonleiter-Designer

- **A6.1 Ort:** Ein aufklappbarer Bereich unter der Kopfleiste. Tonnetz und Klaviatur bleiben sichtbar, zeigen jede Änderung sofort und sind zum Probehören spielbar.
- **A6.2 Eingabe:** 12 Schalter (eine Oktave ab Grundton) und ein Formelfeld, beide synchron.
  - Das Formelfeld akzeptiert Schritte (`2-1-2-2-1-3-1`) oder Stufen (`0 2 3 5 7 8 11`).
  - Der Grundton ist immer enthalten.
  - Ungültige Eingaben werden rot markiert und nicht übernommen.
- **A6.3 Preset-Funktionen:**
  - Neu, Speichern, Speichern unter, Umbenennen und Löschen; Löschen nur nach Rückfrage.
  - Kategorien als Unterordner; die Auswahlliste ist nach Kategorie gruppiert.
  - Blättern mit ◀ ▶.
  - Die Ableton-Skalen sind schreibgeschützt, lassen sich aber als Vorlage für eigene Skalen nutzen („Speichern unter“).
- **A6.4 Speicherort:** `Dokumente\Tonnetz\Skalen\<Kategorie>\<Name>.json` (lesbares Textformat). Die aktive Skala wird zusätzlich im Ableton-Projekt gespeichert, damit es auch auf einem anderen Rechner richtig öffnet.
- **A6.5 Tonraster:** Nur 12-Ton-Raster, keine Viertel- oder Mikrotöne.

### A7 Gitarrengriffbrett

- **A7.1 Ort:** Aufklappbar über den Knopf „Griffbrett“ in der Kopfleiste, zwischen Tonnetz und Klaviatur. Solange es offen ist, wird das Tonnetz kleiner.
- **A7.2 Darstellung:**
  - Schematisch: gleich breite Bünde 0–15, Bundmarkierungen auf 3, 5, 7, 9, 12 (doppelt) und 15.
  - Jede Bundstelle zeigt ihren Ton in der Tonfarbe mit Namen. Leiterfremde Töne sind abgedunkelt, aber spielbar. Der Grundton trägt einen Ring.
  - Saitennamen mit Oktave am Sattel, Oktavzählung wie in Ableton (C3 = 60).
- **A7.3 Klicks:** Ein Klick spielt genau diese Tonhöhe, solange die Maus gedrückt ist. Ziehen spielt ein Glissando. Hover leuchtet in Tonnetz und Klaviatur mit und umgekehrt.
- **A7.4 Feedback:** Klingt eine Note, leuchten alle Stellen dieser Tonklasse schwach, die Stellen mit genau dieser Tonhöhe kräftig (Zustandsfarben „geklickt“ bzw. „MIDI-Eingang“).
- **A7.5 Stimmung:**
  - Frei einstellbar über ein Feld mit Notennamen und Oktave, tiefste Saite zuerst, z. B. `E1 A1 D2 G2 H2 E3`. Die Zahl der Einträge ist die Saitenzahl (1–10).
  - Auswahlliste: Standard, Drop D, Halbton tiefer, DADGAD, Open G, Open D, 7-Saiter, Bass 4-saitig, Bass 5-saitig.
  - Ungültige Eingaben werden rot markiert und nicht übernommen.
  - Die Stimmung wird im Projekt gespeichert.
- **A7.6 Ausrichtung:** Umschaltbar zwischen „Tabulatur“ (hohe Saite oben) und „Spielerblick“ (tiefe Saite oben), dazu „Linkshänder“ (Sattel rechts). Persönliche Einstellung für alle Projekte, wie die Farben.

## 4 Benutzung in Ableton

1. **MIDI-Spur 1:** „Tonnetz“ als Instrument laden.
2. **MIDI-Spur 2:** das gewünschte Instrument laden. Dann „MIDI From“ = Spur 1, im Feld darunter „Tonnetz“ wählen und Monitor auf „In“ stellen.
3. **Mit MIDI-Keyboard spielen:** Spur 1 scharfschalten (Arm). Die Noten werden im Tonnetz angezeigt und an Spur 2 weitergereicht.
4. **Clips:** Clips auf Spur 1 werden ebenfalls angezeigt und weitergereicht.

**Logic Pro (Mac):** „Tonnetz MIDI FX“ in den MIDI-FX-Slot einer Software-Instrument-Spur laden. Klicks spielen das Instrument dieser Spur; Keyboard und Regionen werden angezeigt und durchgereicht.

## 5 Aufbau des Codes

| Datei | Aufgabe |
|---|---|
| `CMakeLists.txt` | Projektbeschreibung: lädt JUCE, definiert Plugin und Test-Programm. |
| `Source/Theory.*` | Reine Musiktheorie ohne Oberfläche: Skalen, Notennamen und Vorzeichen, Dreiklang-Erkennung, Stufen, Tonart-Erkennung, Formel-Parser, Gitarrenstimmungen. |
| `Source/ScaleLibrary.*` | Werks- und Benutzer-Skalen: Laden, Speichern, Umbenennen, Löschen, Kategorien, Blättern. |
| `Source/PluginProcessor.*` | Audio/MIDI-Teil: Parameter, MIDI-Zusammenführung, Speichern im Projekt. |
| `Source/PluginEditor.*` | Fensteraufbau: Kopfleiste, Designer, Tonnetz, Klaviatur. |
| `Source/TonnetzComponent.*` | Zeichnen und Klicken im Tonnetz. |
| `Source/KeyboardComponent.*` | JUCE-Klaviatur, erweitert um Tonfarben, Namen, Hover und Skalen-Abdunklung. |
| `Source/ScaleDesigner.*` | Oberfläche des Tonleiter-Designers. |
| `Source/FretboardComponent.*` | Zeichnen und Klicken im Gitarrengriffbrett, Bedienung von Stimmung und Ausrichtung. |
| `Tests/TonnetzTests.cpp` | Selbsttests der Musiktheorie; erzeugt zusätzlich Bildschirmfotos der Oberfläche zur Kontrolle. Auf dem Mac zusätzlich als MIDI-Effekt übersetzt (`TonnetzTestsMidiFX`). |
| `.github/workflows/macos.yml` | Mac-Build auf GitHub: Universal Binary, Ad-hoc-Signatur, Selbsttests, auval, pluginval, ZIP als Artifact. |
| `packaging/macos/installieren.sh` | Installiert die Mac-Dateien für den Benutzer und entfernt die Quarantäne-Kennung. |

## 6 Umsetzungsplan

| Phase | Inhalt | Prüfung |
|---|---|---|
| P0 | Gerüst: Git, CMake, JUCE, leeres Instrument mit MIDI-Ausgang | Baut als VST3 und Standalone; lädt in Ableton; MIDI kommt auf Spur 2 an. |
| P1 | Musiktheorie-Kern (`Theory`) + Selbsttests | Tests grün, u. a. Vorzeichen, Dreiklänge, Stufen, Tonart-Erkennung. |
| P2 | Prozessor: Parameter, MIDI-Fluss, Zustand | Klick erzeugt MIDI; Eingang wird durchgereicht; Projekt speichert und lädt. |
| P3 | Klaviatur | 3 Oktaven, verschiebbar, Farben, Namen, Hover. |
| P4 | Tonnetz | Gitter, Zentrierung, Knoten-, Kanten- und Dreieck-Klicks, Oktavmodi, Akkorde, Stufen, Pfad. |
| P5 | Kopfleiste und Einstellungen | Tonart, Skala ◀ ▶, Erkennen, Velocity, Oktave, Namen, Farben. |
| P6 | Tonleiter-Designer und Bibliothek | Eigene Skala anlegen, speichern, umbenennen, löschen, blättern; Projekt-Wiederherstellung. |
| P7 | Abschluss | Release-Build, automatische VST3-Prüfung (pluginval), Test in Ableton, Kurzanleitung. |
| P8 | Gitarrengriffbrett | Klick und Glissando spielen die richtige Tonhöhe in jeder Ausrichtung; Stimmungen; Projekt-Wiederherstellung. |
| P9 | macOS | Universal Binary baut auf GitHub; Selbsttests beider Varianten grün; auval und pluginval bestanden; Test in Ableton (VST3) und Logic (MIDI FX) auf einem echten Mac. |

Jede Phase wird mit **Was / Womit / Wie / Weshalb** erklärt und als eigener Git-Stand gesichert.

## 7 Grenzen und Risiken

- **Pelog-Skalen:** ~~ungeprüft~~ – am 13.12.2026 in Live 12 verglichen: Die Tonstufen stimmen überein.
- **MIDI-Weitergabe in Ableton:** am 13.12.2026 bestätigt – Instrument auf Spur 1, „MIDI From“ auf Spur 2 funktioniert.
- **Doppelt gespielte Note:** Spielst du denselben Ton gleichzeitig per Klick und per Keyboard, beendet das erste Note-Off beide. MIDI kann die Quellen nicht unterscheiden.
- **Installation:** Der Ordner `C:\Program Files\Common Files\VST3` braucht beim ersten Kopieren eventuell einmal Administratorrechte.
- **Tonart-Erkennung:** braucht einige Takte Noten und unterscheidet nur Dur und Moll.
- **macOS ohne Beglaubigung:** Die Mac-Dateien sind nur ad hoc signiert, nicht notarisiert. Aus dem Internet geladen, muss die Quarantäne-Kennung entfernt werden (macht `installieren.sh`). Eine Notarisierung bräuchte ein Apple-Entwicklerkonto.
- **Logic nimmt keine Klicks auf:** Logic zeichnet das Eingangssignal der Spur auf, nicht die Ausgabe des MIDI-Effekts; dafür gibt es dort „MIDI hier auf Spur aufnehmen“.

## Anhang A – Ableton-Live-12-Skalen (35)

Töne in Halbtönen ab Grundton. Kategorien sind für die gruppierte Auswahlliste.

| Skala (Name wie in Live) | Kategorie | Töne |
|---|---|---|
| Major | Ableton · Diatonisch | 0 2 4 5 7 9 11 |
| Minor | Ableton · Diatonisch | 0 2 3 5 7 8 10 |
| Dorian | Ableton · Diatonisch | 0 2 3 5 7 9 10 |
| Mixolydian | Ableton · Diatonisch | 0 2 4 5 7 9 10 |
| Lydian | Ableton · Diatonisch | 0 2 4 6 7 9 11 |
| Phrygian | Ableton · Diatonisch | 0 1 3 5 7 8 10 |
| Locrian | Ableton · Diatonisch | 0 1 3 5 6 8 10 |
| Whole Tone | Ableton · Symmetrisch | 0 2 4 6 8 10 |
| Half-whole Dim. | Ableton · Symmetrisch | 0 1 3 4 6 7 9 10 |
| Whole-half Dim. | Ableton · Symmetrisch | 0 2 3 5 6 8 9 11 |
| Minor Blues | Ableton · Pentatonik & Blues | 0 3 5 6 7 10 |
| Minor Pentatonic | Ableton · Pentatonik & Blues | 0 3 5 7 10 |
| Major Pentatonic | Ableton · Pentatonik & Blues | 0 2 4 7 9 |
| Harmonic Minor | Ableton · Varianten | 0 2 3 5 7 8 11 |
| Harmonic Major | Ableton · Varianten | 0 2 4 5 7 8 11 |
| Dorian #4 | Ableton · Varianten | 0 2 3 6 7 9 10 |
| Phrygian Dominant | Ableton · Varianten | 0 1 4 5 7 8 10 |
| Melodic Minor | Ableton · Varianten | 0 2 3 5 7 9 11 |
| Lydian Augmented | Ableton · Varianten | 0 2 4 6 8 9 11 |
| Lydian Dominant | Ableton · Varianten | 0 2 4 6 7 9 10 |
| Super Locrian | Ableton · Varianten | 0 1 3 4 6 8 10 |
| 8-Tone Spanish | Ableton · Varianten | 0 1 3 4 5 6 8 10 |
| Bhairav | Ableton · Varianten | 0 1 4 5 7 8 11 |
| Hungarian Minor | Ableton · Varianten | 0 2 3 6 7 8 11 |
| Hirajoshi | Ableton · Japanisch & Indonesisch | 0 2 3 7 8 |
| In-Sen | Ableton · Japanisch & Indonesisch | 0 1 5 7 10 |
| Iwato | Ableton · Japanisch & Indonesisch | 0 1 5 6 10 |
| Kumoi | Ableton · Japanisch & Indonesisch | 0 2 3 7 9 |
| Pelog Selisir | Ableton · Japanisch & Indonesisch | 0 1 3 7 8 |
| Pelog Tembung | Ableton · Japanisch & Indonesisch | 0 1 5 7 8 |
| Messiaen 3 | Ableton · Symmetrisch | 0 2 3 4 6 7 8 10 11 |
| Messiaen 4 | Ableton · Symmetrisch | 0 1 2 5 6 7 8 11 |
| Messiaen 5 | Ableton · Symmetrisch | 0 1 5 6 7 11 |
| Messiaen 6 | Ableton · Symmetrisch | 0 2 4 5 6 8 10 11 |
| Messiaen 7 | Ableton · Symmetrisch | 0 1 2 3 5 6 7 8 9 11 |

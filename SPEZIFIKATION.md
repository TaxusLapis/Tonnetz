# Tonnetz – Spezifikation und Umsetzungsplan

Stand: 20.12.2026 · Ziel-DAW: Ableton Live 12 Suite, auf dem Mac zusätzlich Logic Pro · Plattform: Windows 11 und macOS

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
- **A3.3 Eigene Farben für fünf Zustände:** geklickter Ton, eingehende MIDI-Note, erkannter Akkord, Akkordpfad und fixierter Ton. Alle fünf sind per Farbwähler unter „Einstellungen…“ einstellbar und gelten als persönliche Einstellung in allen Projekten.
- **A3.4 Akkorderkennung:** Dur- und Moll-Dreiklänge aus allen klingenden Tönen (Klicks, fixierte Töne und MIDI-Eingang). Ihr Dreieck wird gefüllt, der Name steht als Text daneben (z. B. „a-Moll“). Bei mehr Tönen werden alle enthaltenen Dreiklänge markiert, z. B. Cmaj7 → C-Dur und e-Moll.
- **A3.5 Akkordpfad:** Die letzten 8 eingegebenen Dreiklänge, Zweiklänge und Einzeltöne (geklickt, fixiert, in den Sequencer eingetragen oder per MIDI-Eingang gespielt) bleiben sichtbar, und ihre Reihenfolge ist ablesbar:
  - **Abspielen zählt nicht:** Was der Sequencer oder ein Schritt von Hand spielt, verändert den Pfad nicht; die Nummern steigen nur bei einer Eingabe. Dasselbe gilt, wenn nach dem Wechsel auf „MIDI senden“ oder dem Öffnen eines Projekts alle fixierten Töne von selbst klingen.
  - Dreiklänge liegen auf ihrem Dreieck, Zweiklänge (Quinte, große oder kleine Terz) auf ihrer Kante, Einzeltöne auf ihrem Knoten. Es zählt immer das Größte, was klingt: Ein Dreiklang kommt als Dreiklang hinein, nicht zusätzlich als Terz. Andere Intervalle haben keine Kante im Tonnetz und kommen als Einzeltöne hinein.
  - Baut sich ein Akkord auf dem Keyboard Ton für Ton auf oder ab, zählt nur der Akkord, der steht (etwa 60 ms unverändert).
  - Im Tonnetz trägt jedes Pfad-Dreieck eine Nummer (1 = ältester Akkord; derselbe Akkord an derselben Stelle zeigt z. B. „1·3“), Pfeile führen von Akkord zu Akkord. Der zuletzt gespielte Akkord ist weiß umrandet. Pfad-Dreiecke tragen ihre Stufe auch dann, wenn sie leiterfremd sind.
  - Eine Leiste unter dem Tonnetz zeigt dieselbe Folge als nummerierte Marken mit Akkordsymbol und Stufe, z. B. „1 C I → 2 a vi → 3 F IV → 4 G V“. Zweiklänge heißen „A–C“, Einzeltöne „♪C“, beide ohne Stufe.
  - Jeder Akkord liegt an einem bestimmten Dreieck: ein geklicktes Dreieck genau dort, sonst das Dreieck direkt neben dem vorigen Akkord. So hängt der Weg zusammen und bleibt im sichtbaren Bereich.
  - **Tonartwechsel** (von Hand, per Automation oder per „Tonart erkennen“): Der Pfad bleibt erhalten, mit denselben Akkorden in derselben Reihenfolge. Er liegt dort, wo diese Akkorde im neu zentrierten Tonnetz stehen, und die Stufen gelten für die neue Tonart (C – a – F – G ist in C-Dur I – vi – IV – V, in G-Dur IV – ii – ♭VII – I). Liefe er dabei aus dem Bild, wird er als Ganzes an eine gleichwertige Stelle des Gitters verschoben (gleiche Töne, gleiche Form).
  - Der Pfad wird im Projekt gespeichert und übersteht das Schließen des Plugin-Fensters. Aufgezeichnet wird, solange das Fenster offen ist. „Pfad löschen“ setzt ihn zurück.

### A4 MIDI an die DAW

- **A4.1 Klicks:** erzeugen Note-On/Note-Off auf MIDI-Kanal 1 und gehen über den MIDI-Ausgang des Plugins an die DAW.
- **A4.2 Zusammenführung:** Eingehendes MIDI wird mit den Klicks zusammen ausgegeben.
- **A4.3 Plattform:**
  - Windows 64 Bit: VST3 und Standalone. Gebaut lokal mit Visual Studio oder auf GitHub (Workflow `windows.yml`).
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

### A8 Fixieren und Sequencer

- **A8.1 Was:** Einzeltöne (Knoten), Zweiklänge (Kanten) und Dreiklänge (Dreiecke) im Tonnetz, außerdem Klaviertasten und Bundstellen lassen sich fixieren. Geste: **Rechtsklick** oder **Umschalt+Klick** (Mac: auch Ctrl-Klick). Im Modus „MIDI senden“ löst dieselbe Geste einen schon fixierten Eintrag wieder.
- **A8.2 Reihenfolge:** Fixierte Einträge bilden eine Folge (höchstens 32) in der Reihenfolge des Fixierens. Im Modus „MIDI senden“ zeigt eine Leiste unter dem Tonnetz sie als nummerierte Marken (Dreiklang als Akkordsymbol, Einzelton mit Oktave, sonst Tonnamen); Rechtsklick auf eine Marke löst sie, „Alle lösen“ leert die Folge. Beim Einprogrammieren sind es die Schritte des Sequencers (A8.7).
- **A8.3 Modus, umschaltbar:**
  - **„MIDI senden“** (Standard): Fixieren sendet sofort Note-On; die Töne klingen, bis sie gelöst werden.
  - **„Einprogrammieren“:** Klicks füllen die Schritte des Sequencers, Fixieren tut es still; der Sequencer erscheint unter der Leiste und spielt sie ab.
  - Wechsel zurück auf „MIDI senden“: Alle fixierten Töne klingen zusammen.
- **A8.4 Anzeige:** Fixierte Knoten tragen eine Marke in der Farbe „Fixiert“, fixierte Kanten und Dreiecke sind in dieser Farbe nachgezogen, fixierte Tasten haben oben einen Balken, fixierte Bundstellen einen Rand. Beim Einprogrammieren trägt nur der Schritt diese Marken, der gerade klingt, sonst der markierte bzw. zuletzt eingegebene; alle Schritte zugleich wären bei längeren Folgen unlesbar. Klingende fixierte Töne leuchten in der Farbe „Fixiert“.
- **A8.5 MIDI:** Klick, Fixierung und Sequencer können denselben Ton halten. Er geht nur einmal an und erst aus, wenn keine dieser Quellen ihn mehr hält; ein Klick auf einen fixierten Ton beendet ihn also nicht.
- **A8.6 Speichern:** Fixierungen mit Schrittlängen und Pausen sowie der Modus werden im Projekt gespeichert. Im Modus „MIDI senden“ klingen die fixierten Töne nach dem Öffnen des Projekts wieder. Projekte aus Version 1.5 kennen keine Längen; ihre Einträge werden Viertel.
- **A8.7 Schritte:** Jeder der bis zu 32 Schritte enthält einen Einzelton, einen Zweiklang, einen Dreiklang, beliebige andere Noten oder eine Pause und hat eine **eigene Länge**: von Hand wählbar 1/16, 1/8, 3/16, 1/4, 3/8, 1/2, 3/4, 1/1 oder 2/1 (3/16, 3/8 und 3/4 sind die punktierten Werte; Triolen gibt es nicht), gespielt jedes Vielfache von 1/16 bis 2/1, z. B. 5/16. Ein Feld je Schritt zeigt Namen, Länge und die Töne als Farbstreifen, der umso länger ist, je länger der Schritt dauert. Beim Überfahren nennt ein Hinweis alle Töne.
- **A8.8 Eingabe:**
  - Ein Schritt ist immer markiert (weißer Rahmen); dorthin geht die nächste Eingabe, danach rückt die Markierung weiter. Das Feld „+“ hängt hinten an.
  - **Klick:** Ein Klick auf Knoten, Kante, Dreieck, Taste oder Bundstelle spielt die Töne und trägt sie in den markierten Schritt ein, auch während der Sequencer läuft. Ziehen spielt nur. Der Schalter **„Klicks eintragen“** (Standard an, im Projekt gespeichert) schaltet das ab; dann spielen Klicks nur.
  - **Gespielte Dauer und Pausen:** Steht das Feld „Länge“ auf **„Gespielt“** (Standard, im Projekt gespeichert), wird ein Schritt so lang, wie die Maustaste oder die Taste am MIDI-Keyboard gehalten wird; er erscheint beim Loslassen. Die Wartezeit bis zum nächsten Ton wird eine Pause davor.
    - Gerundet wird auf Sechzehntel im Tempo der DAW bzw. der Standalone-App, mindestens 1/16, höchstens 2/1. Rundungen summieren sich nicht. Läuft die Wiedergabe, gilt ihr Raster.
    - Wer länger als zwei Takte (32 Sechzehntel) wartet, bekommt keine Pause: Der nächste Ton schließt direkt an. Dasselbe gilt nach jedem Eingriff von Hand (Schritt markieren, Länge, Pause, Entfernen, Rückgängig, still eingeben, mit Strg ergänzen).
    - Ist ein vorhandener Schritt markiert, ersetzt der Ton dessen Noten und Länge; eine Pause wird nicht eingefügt.
    - Ton und Pause davor sind für „Rückgängig“ eine Änderung.
    - Eine feste Länge im Feld „Länge“ schaltet das ab: Jeder Klick ist dann sofort ein Schritt dieser Länge, ohne Pausen. Ist ein vorhandener Schritt markiert, ändert das Feld nur dessen Länge.
  - **Still:** Rechtsklick oder Umschalt+Klick an denselben Stellen, mit der Länge des letzten Schritts. Mit Strg (Mac: Cmd) kommen die Töne, auch beim Klick, zum zuletzt eingegebenen Schritt dazu; so entstehen auch Intervalle und Akkorde, die keine Kante oder kein Dreieck sind.
  - **„Aufnahme“ im Stehen:** Jeder Klick und jede MIDI-Note füllt den markierten Schritt. Bei fester Länge gehört in einen Schritt, was zusammen gehalten wird; beim Loslassen rückt die Markierung weiter. Bei „Gespielt“ gehört in einen Schritt, was zusammen angeschlagen wird (innerhalb eines halben Sechzehntels); ein späterer Ton löst den noch gehaltenen ab, denn ein Schritt hat nur eine Länge.
  - **„Aufnahme“ im Laufen, „Gespielt“:** Ein Ton ersetzt genau die Zeit, die er gehalten wird; Schritte davor und danach werden gekürzt, ein längerer wird geteilt. Die Gesamtlänge der Folge bleibt, über ihr Ende reicht ein Ton nicht hinaus. Reichen die 32 Schritte für das Teilen nicht, bleibt die Folge unverändert. Ist die Folge leer, wird frei aufgenommen wie im Stehen; abgespielt wird sie, sobald die Aufnahme aus ist oder die Wiedergabe neu startet.
  - **„Aufnahme“ im Laufen, feste Länge:** Gespieltes ersetzt den Schritt, der gerade dran ist (roter Rahmen); wer bis zu einem halben Sechzehntel zu früh spielt, trifft schon den nächsten. Ist die Folge leer, legt die erste gespielte Note acht Schritte als Raster an; ▶ wartet so lange auf sie. Ohne gespielte Note schreibt die Aufnahme nichts in die Folge.
  - Klick auf ein Feld markiert den Schritt und spielt ihn, solange die Maustaste gedrückt ist. „Entfernen“ oder Rechtsklick auf das Feld entfernt den Schritt, „Schritte löschen“ leert die Folge.
  - **„Pause ▾“** fügt von Hand eine Pause hinzu, unabhängig von der Zeit zwischen den Klicks. Die Länge (1/16 bis 2/1) wird im Menü gewählt. Ist „+“ markiert, kommt die Pause ans Ende der Folge und trennt im Kreis den letzten vom wieder ersten Schritt; sonst wird sie nach dem markierten Schritt eingefügt, die folgenden rücken nach hinten. Die Markierung und die Länge für neue Schritte bleiben, wie sie waren. Für mehr als zwei Takte sind mehrere Pausen nötig. Sind alle 32 Schritte belegt, geht es nicht mehr. Der letzte Menüeintrag wandelt den markierten Schritt in eine Pause um; seine Länge bleibt.
  - **„Rückgängig“** nimmt die letzte Änderung an den Schritten zurück, bis zu 32-mal nacheinander: Eingabe, Überschreiben, Pause, Länge, Entfernen, Leeren und Aufgenommenes (je gespielter Einzelton oder Akkord eine Änderung). Die Wiedergabe läuft dabei weiter. Der Verlauf gilt, bis das Projekt geschlossen wird; er wird nicht gespeichert.
  - Die Aufnahme endet mit dem Modus und mit dem Schließen des Fensters. Gespielt wird auch bei geschlossenem Fenster.
- **A8.9 Wiedergabe:**
  - **„Mit DAW“** (Standard an, automatisierbar): Der Sequencer startet, stoppt und springt mit der Wiedergabe der DAW. Seine Stelle ergibt sich aus der Songposition: Schritt 1 liegt auf dem Songanfang, danach läuft die Folge im Kreis. Er ist damit nach jedem Sprung und in jeder Loop an derselben Stelle.
  - **▶** spielt ihn ohne laufende DAW ab Schritt 1 im Kreis, im Tempo der DAW, in der Standalone-App im eigenen Tempo (30–300 bpm). Startet die DAW, übernimmt sie. **■** hält an.
  - **Änderungen im Laufen** gelten sofort. Über ▶ läuft die Folge an ihrer Stelle weiter. Mit der DAW ergibt sich die Stelle aus der Songposition; kommt ein Schritt dazu, kann deshalb ab dem zweiten Durchlauf ein anderer dran sein.
  - **|◀ ▶|** spielen die Schritte von Hand; jeder klingt, bis weitergeschaltet wird.
  - Alle Schritte klingen mit dem Wert des Velocity-Reglers.
- **A8.10 Platz:** Bleibt dem Tonnetz zu wenig Höhe, gibt die Klaviatur bis zu zwei Fünftel ihrer Höhe ab. Reicht auch das nicht, schließt das Öffnen von Designer oder Griffbrett das jeweils andere.

### A9 Sprache

- **A9.1 Sprachen:** Die Oberfläche gibt es auf Deutsch und Englisch, umschaltbar unter „Einstellungen…“ ohne Neustart. Beim ersten Start gilt die Sprache des Betriebssystems (sonst Englisch). Die Wahl gilt als persönliche Einstellung für alle Projekte und alle offenen Tonnetz-Fenster.
- **A9.2 Sprachdateien:** Alle Texte stehen in JSON-Dateien (`Resources/Sprachen/de.json`, `en.json`, ins Plugin eingebaut): `{ "language": "Deutsch", "code": "de", "strings": { "header.key": "Tonart", … } }`. Platzhalter wie `{name}` werden beim Anzeigen ersetzt.
- **A9.3 Erweiterbar:** Weitere Sprachen legt man als JSON-Datei in `Dokumente\Tonnetz\Sprachen` ab (Mac: `~/Documents/Tonnetz/Sprachen`). Der Knopf „Sprachordner…“ legt den Ordner an und füllt den Unterordner `Vorlagen` mit den eingebauten Dateien als Vorlage. Fehlende Texte erscheinen auf Englisch. Eine Datei mit dem Code einer eingebauten Sprache ersetzt einzelne Texte. Defekte Dateien werden übersprungen.
- **A9.4 Was nicht übersetzt wird:** die Namen der Ableton-Skalen (wie in Live), Notennamen (eigene Einstellung „Deutsch/Englisch“, A1.4) und Akkordnamen (folgen den Notennamen). Parameternamen in der DAW folgen der Sprache beim Laden des Plugins.

## 4 Benutzung in Ableton

1. **MIDI-Spur 1:** „Tonnetz“ als Instrument laden.
2. **MIDI-Spur 2:** das gewünschte Instrument laden. Dann „MIDI From“ = Spur 1, im Feld darunter „Tonnetz“ wählen und Monitor auf „In“ stellen.
3. **Mit MIDI-Keyboard spielen:** Spur 1 scharfschalten (Arm). Die Noten werden im Tonnetz angezeigt und an Spur 2 weitergereicht.
4. **Clips:** Clips auf Spur 1 werden ebenfalls angezeigt und weitergereicht.

**Logic Pro (Mac):** „Tonnetz MIDI FX“ in den MIDI-FX-Slot einer Software-Instrument-Spur laden. Klicks spielen das Instrument dieser Spur; Keyboard und Regionen werden angezeigt und durchgereicht.

## 5 Aufbau des Codes

| Datei | Aufgabe |
|---|---|
| `CMakeLists.txt` | Projektbeschreibung: lädt JUCE, definiert Plugin und Test-Programm, baut die Sprachdateien ein. |
| `Source/Theory.*` | Reine Musiktheorie ohne Oberfläche: Skalen, Notennamen und Vorzeichen, Dreiklang-Erkennung, Stufen, Tonart-Erkennung, Formel-Parser, Gitarrenstimmungen, Tonnetz-Gitter und Akkordpfad. |
| `Source/Strings.*` | Sprachen: lädt die eingebauten und eigenen JSON-Dateien, liefert Texte mit Platzhaltern. |
| `Resources/Sprachen/*.json` | Texte der Oberfläche auf Deutsch und Englisch; Vorlage für weitere Sprachen. |
| `Source/Settings.h` | Persönliche Einstellungen für alle Projekte: Sprache, Farben, Griffbrett-Ausrichtung. |
| `Source/ChipRow.h` | Leiste mit nummerierten Marken für Akkordpfad und Fixierungen. |
| `Source/Sequencer.*` | Die Schritte mit Noten und Länge, ihre Wiedergabe im Takt und die Aufnahme; ohne Oberfläche und ohne Plugin, darum einzeln testbar. |
| `Source/SequencerPanel.*` | Bedienfeld des Sequencers unter dem Tonnetz. |
| `Source/ScaleLibrary.*` | Werks- und Benutzer-Skalen: Laden, Speichern, Umbenennen, Löschen, Kategorien, Blättern. |
| `Source/PluginProcessor.*` | Audio/MIDI-Teil: Parameter, MIDI-Zusammenführung von Klicks, Fixierungen und Sequencer, Takt der DAW, Akkordpfad, Speichern im Projekt. |
| `Source/PluginEditor.*` | Fensteraufbau: Kopfleiste, Designer, Tonnetz, Pfad-und-Fixieren-Leiste, Klaviatur, Einstellungen. |
| `Source/TonnetzComponent.*` | Zeichnen und Klicken im Tonnetz. |
| `Source/KeyboardComponent.*` | JUCE-Klaviatur, erweitert um Tonfarben, Namen, Hover und Skalen-Abdunklung. |
| `Source/ScaleDesigner.*` | Oberfläche des Tonleiter-Designers. |
| `Source/FretboardComponent.*` | Zeichnen und Klicken im Gitarrengriffbrett, Bedienung von Stimmung und Ausrichtung. |
| `Tests/TonnetzTests.cpp` | Selbsttests der Musiktheorie; erzeugt zusätzlich Bildschirmfotos der Oberfläche zur Kontrolle. Auf dem Mac zusätzlich als MIDI-Effekt übersetzt (`TonnetzTestsMidiFX`). |
| `.github/workflows/macos.yml` | Mac-Build auf GitHub: Universal Binary, Ad-hoc-Signatur, Selbsttests, auval, pluginval, ZIP als Artifact. |
| `.github/workflows/windows.yml` | Windows-Build auf GitHub: VST3 und Standalone, Selbsttests, pluginval, ZIP als Artifact. |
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
| P10 | Akkordpfad tonartfest | Nummern und Pfeile in Spielreihenfolge; nach Tonartwechsel (Hand und Erkennung) dieselben Akkorde, richtig verschoben, Stufen der neuen Tonart; Projekt-Wiederherstellung. |
| P11 | Fixieren | Knoten, Kanten, Dreiecke, Tasten, Bundstellen; „MIDI senden“ hält, „Einprogrammieren“ ist still und spielt schrittweise; Klick auf fixierten Ton beendet ihn nicht; Projekt-Wiederherstellung. |
| P12 | Sprachen | Alle Texte aus JSON, Deutsch und Englisch vollständig (Test prüft jeden Schlüssel im Quelltext), eigene Sprachdatei wird geladen, Umschalten ohne Neustart; Windows-Build auf GitHub; Anleitung auf Deutsch und Englisch (`Tonnetz-Manual`) mit Bildern aus den Selbsttests. |
| P13 | Sequencer | Einzeltöne, Zweiklänge, Dreiklänge und Pausen mit eigener Länge; Note-On und Note-Off auf das Sample genau; Start, Stopp, Sprung und Loop der DAW; ▶ ohne DAW; Klicks eintragen, abschaltbar; gespielte Dauer und Pausen, auf Sechzehntel gerundet; Aufnahme im Stehen und im Laufen; Akkordpfad unberührt vom Abspielen; Rückgängig für jede Art von Änderung; alte Projekte laden; Oberfläche geprüft bis zum kleinsten Fenster. Am 20.12.2026 in Ableton unter Windows getestet. |

Jede Phase wird mit **Was / Womit / Wie / Weshalb** erklärt und als eigener Git-Stand gesichert.

## 7 Grenzen und Risiken

- **Pelog-Skalen:** ~~ungeprüft~~ – am 13.12.2026 in Live 12 verglichen: Die Tonstufen stimmen überein.
- **MIDI-Weitergabe in Ableton:** am 13.12.2026 bestätigt – Instrument auf Spur 1, „MIDI From“ auf Spur 2 funktioniert.
- **Doppelt gespielte Note:** Spielst du denselben Ton gleichzeitig per Klick (oder Fixierung) und per Keyboard, beendet das erste Note-Off beide. Dasselbe gilt für einen Ton, den gerade der Sequencer spielt. MIDI kann die Quellen nicht unterscheiden. Klicks, Fixierungen und Sequencer untereinander stören sich nicht (A8.5).
- **Pfad bei geschlossenem Fenster:** Der Akkordpfad wird nur aufgezeichnet, solange das Plugin-Fenster offen ist; gespeichert bleibt er immer.
- **Rückkopplung von außen:** Führt das Routing die Ausgabe des Plugins wieder in seinen Eingang, hält die Aufnahme sie für gespielte Noten. Sind die Schritte kurz oder ist die Verzögerung lang, landen sie in späteren Schritten. Das Plugin kann sie nicht von echtem Spiel unterscheiden.
- **Gespielte Pausen** belegen eigene Schritte: In 32 Schritte passen etwa 16 Töne mit Pausen dazwischen. Die Folge endet mit dem Loslassen des letzten Tons; eine Pause vor der Wiederholung kommt mit „Pause ▾“ dazu (A8.8).
- **Rückgängig** gibt es nur für die Schritte und nur über den Knopf im Plugin; mit Strg+Z der DAW ist es nicht verbunden. Ein Wiederherstellen gibt es nicht.
- **Projekte aus Version 1.5 im Modus „Einprogrammieren“** spielen ihre Einträge ab jetzt mit, sobald die DAW läuft. Wer das nicht will, schaltet „Mit DAW“ aus.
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

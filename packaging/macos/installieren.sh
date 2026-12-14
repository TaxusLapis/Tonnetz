#!/bin/bash
# Installiert Tonnetz auf dem Mac für den angemeldeten Benutzer (ohne Administratorrechte).
# Aufruf im Terminal:  bash ~/Downloads/Tonnetz-macOS/installieren.sh
#
# - Tonnetz.component          Audio Unit (Instrument), z. B. für Ableton Live
# - Tonnetz MIDI FX.component  Audio Unit für den MIDI-FX-Slot in Logic Pro
# - Tonnetz.vst3               VST3-Plugin, z. B. für Ableton Live
# - Tonnetz.app                Standalone-Programm, landet in ~/Programme (~/Applications)
#
# Die Dateien sind nicht von Apple beglaubigt (das kostet ein Entwicklerkonto). Darum entfernt das Skript die
# Quarantäne-Markierung, die macOS an alles aus dem Internet heftet; sonst verweigert die DAW das Laden.
set -euo pipefail

src="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
components="$HOME/Library/Audio/Plug-Ins/Components"
vst3="$HOME/Library/Audio/Plug-Ins/VST3"
apps="$HOME/Applications"

install_bundle() {   # $1 = Bundle im entpackten Ordner, $2 = Zielordner
    local name
    name="$(basename "$1")"
    if [ ! -d "$1" ]; then
        echo "Fehlt im Ordner, übersprungen: $name"
        return
    fi
    mkdir -p "$2"
    rm -rf "${2:?}/$name"
    cp -R "$1" "$2/"
    xattr -dr com.apple.quarantine "$2/$name" 2>/dev/null || true
    echo "Installiert: $2/$name"
}

install_bundle "$src/Tonnetz.component"         "$components"
install_bundle "$src/Tonnetz MIDI FX.component" "$components"
install_bundle "$src/Tonnetz.vst3"              "$vst3"
install_bundle "$src/Tonnetz.app"               "$apps"

# macOS merkt sich Audio Units in einem Zwischenspeicher; neu starten lassen, damit DAWs die neuen finden.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo
echo "Fertig. DAW neu starten: Logic prüft die Audio Units beim Start, Ableton nach \"Neu scannen\"."

#!/usr/bin/env bash
# Lanceur automatique pour Merise Studio (AppImage Linux)
# Donne automatiquement le droit d'execution et demarre l'application,
# meme sans libfuse2 (bascule automatique sur --appimage-extract-and-run).
set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APPIMAGE=""

for candidate in \
    "$SCRIPT_DIR/MeriseStudio-Linux-x86_64.AppImage" \
    "$SCRIPT_DIR"/MeriseStudio*.AppImage \
    "$SCRIPT_DIR"/Merise_Studio*.AppImage; do
    if [ -f "$candidate" ]; then
        APPIMAGE="$candidate"
        break
    fi
done

show_error() {
    local msg="$1"
    echo "$msg" >&2
    if command -v zenity >/dev/null 2>&1; then
        zenity --error --title="Merise Studio" --text="$msg" >/dev/null 2>&1 || true
    elif command -v kdialog >/dev/null 2>&1; then
        kdialog --error "$msg" --title "Merise Studio" >/dev/null 2>&1 || true
    fi
}

if [ -z "$APPIMAGE" ]; then
    show_error "Fichier AppImage introuvable dans : $SCRIPT_DIR
Placez ce script dans le meme dossier que MeriseStudio-Linux-x86_64.AppImage."
    exit 1
fi

if [ ! -x "$APPIMAGE" ]; then
    chmod +x "$APPIMAGE" 2>/dev/null || {
        show_error "Impossible de rendre executable : $APPIMAGE
Verifiez les droits du dossier ou essayez : chmod +x \"$APPIMAGE\""
        exit 1
    }
fi

# Essayer le lancement standard ; si FUSE manque, relancer en mode extraction automatique
if "$APPIMAGE" "$@" 2>/dev/null; then
    exit 0
fi

export APPIMAGE_EXTRACT_AND_RUN=1
exec "$APPIMAGE" "$@"

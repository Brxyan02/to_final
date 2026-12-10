#!/usr/bin/env bash
# Ejecuta el reproductor de Windows desde Linux. Unity no es necesario para jugar.
set -eu
raiz="$(cd "$(dirname "$0")" && pwd)"
juego="$raiz/Builds/Windows/CrashRoyale.exe"
if [[ ! -f "$juego" ]]; then
    echo 'Primero genera Builds/Windows con «Crash Royale > Build > Windows» en Unity.' >&2
    exit 1
fi

steam="${STEAM_COMPAT_CLIENT_INSTALL_PATH:-$HOME/.local/share/Steam}"
shopt -s nullglob
protones=("$steam"/compatibilitytools.d/GE-Proton*/proton "$steam"/steamapps/common/Proton*/proton)
if [[ ${#protones[@]} -gt 0 ]]; then
    export STEAM_COMPAT_CLIENT_INSTALL_PATH="$steam"
    export PROTON_USE_WINED3D="${PROTON_USE_WINED3D:-1}"
    export STEAM_COMPAT_DATA_PATH="${STEAM_COMPAT_DATA_PATH:-${XDG_DATA_HOME:-$HOME/.local/share}/to_final/proton}"
    mkdir -p "$STEAM_COMPAT_DATA_PATH"
    exec "${protones[0]}" run "$juego" "$@"
fi
if command -v wine >/dev/null; then exec wine "$juego" "$@"; fi
echo 'No se encontró Proton ni Wine. También puedes jugar desde el editor Unity.' >&2
exit 1

#!/bin/bash
# Launch the Unreal project as a game. The release app does not need this script.
set -euo pipefail
cd "$(dirname "$0")"
export UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
on_error() {
    echo
    echo "Launch stopped. See the message above and PLAYTEST.md for setup help."
    if [[ -t 0 ]]; then read -r -p "Press Return to close." _ || true; fi
}
trap on_error ERR
if [[ ! -x "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ]]; then
    echo "Cannot find Unreal Engine 5.9 at $UE_ROOT."
    echo "Download the ready-to-play Mac app from the private GitHub Releases page, or install UE 5.9 and Xcode."
    on_error
    exit 1
fi
echo "Compiling DoubleTake. The first run can take several minutes."
DT_JOBS="${DT_JOBS:-2}" bash Tools/Build.sh DoubleTakeEditor -NoUBA
echo "Launching The Imposters. Keep Terminal open while playing."
bash Tools/Run.sh -game -windowed -ResX=1280 -ResY=720 "$@"

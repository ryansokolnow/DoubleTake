#!/bin/bash
# Run from the checkout. Keep the archive outside the source project.
set -euo pipefail
cd "$(dirname "$0")/.."
UE="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
DEST="${1:-$(dirname "$PWD")/DoubleTake-Development/Playtest-$(date -u +%Y%m%d-%H%M%S)}"
mkdir -p "$DEST"
if [[ -e "$DEST/Mac/DoubleTake.app" ]]; then
    echo "Existing archive preserved. Choose an empty destination." >&2
    exit 1
fi
if [[ "${DT_SKIP_BUILD:-0}" != 1 ]]; then
    DT_JOBS="${DT_JOBS:-2}" Tools/Build.sh DoubleTakeEditor -NoUBA
    DT_JOBS="${DT_JOBS:-2}" Tools/Build.sh DoubleTake -NoUBA
fi
"$UE/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/DoubleTake.uproject" \
    -target=DoubleTake -platform=Mac -clientconfig=Development -nop4 \
    -nocompileeditor -skipbuild -cook -map=/Game/Nadine/TheImposters \
    -stage -pak -nodebuginfo \
    -unattended -utf8output -additionalcookeroptions="-NoSound -nop4 -NoSplash"
# UE 5.9's Mac archive phase can copy only the executable bundle. The signed
# staged bundle also includes the cooked map, IoStore containers and libraries.
APP=Saved/StagedBuilds/Mac/DoubleTake.app
PAKS="$APP/Contents/UE/DoubleTake/Content/Paks"
for file in DoubleTake-Mac.pak DoubleTake-Mac.utoc DoubleTake-Mac.ucas global.utoc global.ucas; do
    [[ -s "$PAKS/$file" ]] || { echo "Missing cooked file $file" >&2; exit 1; }
done
mkdir -p "$DEST/Mac"
ditto "$APP" "$DEST/Mac/DoubleTake.app"
codesign --verify --deep --strict "$DEST/Mac/DoubleTake.app"
echo "Archive in $DEST/Mac/DoubleTake.app"

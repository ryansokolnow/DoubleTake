#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
UE="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
Target="${1:-DoubleTakeEditor}"
if (( $# )); then shift; fi
"$UE/Build/BatchFiles/Mac/Build.sh" "$Target" Mac Development -Project="$PWD/DoubleTake.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions="${DT_JOBS:-3}" "$@"

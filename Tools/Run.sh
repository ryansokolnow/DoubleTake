#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
UE="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
exec "$UE/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/DoubleTake.uproject" "$@"

#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}/Engine"
if [[ ! -x "$engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ]]; then
    echo "Set UE_ROOT to the folder containing Unreal Engine 5.8."
    exit 1
fi
if [[ ! -f Binaries/Mac/libUnrealEditor-Overpass.dylib ]] || [[ -n "$(find Source -type f -newer Binaries/Mac/libUnrealEditor-Overpass.dylib -print -quit)" ]]; then
    Tools/build.sh
fi
exec "$engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/Overpass.uproject" -game -nosplash -windowed -ResX=1440 -ResY=900 "$@"

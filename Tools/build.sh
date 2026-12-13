#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}/Engine"
exec "$engine/Build/BatchFiles/Mac/Build.sh" OverpassEditor Mac Development -Project="$PWD/Overpass.uproject" -WaitMutex -NoHotReloadFromIDE "$@"

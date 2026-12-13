#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}/Engine"
Tools/build.sh
exec "$engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/Overpass.uproject" -noP4 -utf8output -unattended -platform=Mac -clientconfig=Development -build -cook -map=/Game/Maps/NightLoop -stage -pak -package -archive -archivedirectory="$PWD/Dist" "$@"

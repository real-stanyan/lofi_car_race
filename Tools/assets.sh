#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}/Engine"
exec "$engine/Binaries/Mac/UnrealEditor-Cmd" "$PWD/Overpass.uproject" -run=pythonscript -script="$PWD/Tools/materials.py" -unattended -nullrhi -nosound -nosplash -stdout -FullStdOutLogOutput

#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
./Play.command -RaceCheck -unattended -NullRHI -nosound -NoLiveCoding -NoSteam -stdout -FullStdOutLogOutput > Saved/Check.log 2>&1 || { tail -40 Saved/Check.log; exit 1; }
grep -E 'Overpass ready|RACE CHECK|RACE RESULT' Saved/Check.log
grep -q 'RACE CHECK COMPLETE' Saved/Check.log
if grep -q 'RACE CHECK FAILED' Saved/Check.log; then exit 1; fi

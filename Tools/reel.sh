#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved/Film Preview
./Play.command -RaceFilm -RenderOffscreen -unattended -NoSound -NoLiveCoding -NoSteam -NoScreenMessages -UseFixedTimeStep -FPS=24 -stdout -FullStdOutLogOutput >Saved/Film/Run.log 2>&1 || { tail -42 Saved/Film/Run.log; exit 1; }
grep 'REEL ' Saved/Film/Run.log
grep -q 'REEL COMPLETE 408' Saved/Film/Run.log
ffmpeg -hide_banner -loglevel error -y -framerate 24 -i Saved/Film/Frame%04d.png -f s16le -ar 24000 -ac 1 -i Saved/Film/mix.pcm -t 17 -c:v libx264 -crf 15 -pix_fmt yuv420p -af 'afade=t=out:st=16.35:d=0.65' -c:a aac -b:a 128k -movflags +faststart Preview/Overpass03.mp4

#!/usr/bin/env bash
# Graba una partida reproducida por toques en el motor OpenGL del juego.
set -euo pipefail
source "$(dirname "$0")/env.sh"
juego/tools/host.sh demo
LP_NUM_THREADS="${LP_NUM_THREADS:-5}" build/host/demo video 2>build/demo.log |
    ffmpeg -y -v error -f rawvideo -pix_fmt rgba -s 1280x720 -framerate 30 -i - \
        -vf scale=960:540:flags=lanczos -c:v libx264 -preset medium -crf 23 -threads 4 -pix_fmt yuv420p -an build/partida.mp4
ffmpeg -y -v error -i build/partida.mp4 -f s16le -ar 24000 -ac 1 -i build/demo.pcm \
    -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 80k -movflags +faststart build/demo.mp4
mv -f build/demo.mp4 IslaTurbo.mp4
ffprobe -v error -show_entries stream=codec_type,codec_name,width,height,duration -of csv=p=0 IslaTurbo.mp4

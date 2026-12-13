#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
sources=(main/game.c main/paint.c main/cues.c main/sfx.c components/bsp/src/bsp_display_rounding.c)
flags=(-std=c11 -O2 -Wall -Wextra -Werror -Imain -Icomponents/bsp/src)
"${CC:-cc}" "${flags[@]}" tools/preview.c "${sources[@]}" -o build/replay
video="$(mktemp build/gameplay.XXXXXX)"
trap 'rm -f "$video" "$video.pcm"' EXIT
build/replay 1180 "$video.pcm" > "$video" 2>build/replay.log
input=(-hide_banner -loglevel error -y -f rawvideo -pix_fmt rgb565be -s 240x320 -r 40 -i "$video")
ffmpeg "${input[@]}" -vf "select='eq(n,10)+eq(n,72)+eq(n,123)+eq(n,154)+eq(n,194)+eq(n,226)+eq(n,258)+eq(n,316)+eq(n,1076)',tile=3x3,scale=1080:1440:flags=neighbor" -frames:v 1 build/contact.png
ffmpeg "${input[@]}" -f s16le -ar 16000 -ac 1 -i "$video.pcm" -c:a aac -ar 48000 -b:a 80k -vf 'scale=720:960:flags=neighbor,format=yuv420p' -c:v libx264 -crf 12 -movflags +faststart build/orbit-guard.mp4
ffmpeg "${input[@]}" -filter_complex 'trim=end_frame=374,fps=20,scale=480:640:flags=neighbor,split[a][b];[b]palettegen[pal];[a][pal]paletteuse=dither=none' -loop 0 build/orbit-guard.gif

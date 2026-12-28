#!/bin/sh
set -eu
cd "$(dirname "$0")"
src=$PWD
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
g++ -O2 -std=c++17 -pthread -Iharfbuzz-10.4.0/src font.cpp -Iffmpeg-7.1.1 main.cpp -l:libharfbuzz.so.0 ${HOST_IMAGE:-image.cpp} -l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 ${HOST_DECODER:-decoder.cpp} -o "$dir/check"
cd "$dir"
ln -s "$src/fonts" fonts
ffmpeg -v error -i "$src/fixture.svg" -frames:v 1 art.jpg

for item in wav:32000:1 mp3:44100:2 ogg:48000:1 flac:96000:2; do
 type=${item%%:*}
 rest=${item#*:}
 ffmpeg -loglevel error -f lavfi -i "sine=frequency=530:duration=2:sample_rate=${rest%:*}" -ac "${rest#*:}" test.$type
done
ffmpeg -v error -i test.wav -ar 44100 -ac 2 -c:a aac test.aac
ffmpeg -v error -i test.wav -i art.jpg -map 0:a -map 1:v -c:v copy -disposition:v attached_pic -c:a aac -ar 48000 -metadata title="Blue Meridian" -metadata artist="Nova Lane" -metadata album="Coastlines" -metadata track=2 -metadata genre="Electronic" -metadata date=2026 test.m4a
ffmpeg -v error -i test.mp3 -i art.jpg -map 0:a -map 1:v -c copy -id3v2_version 3 -metadata title="Number Three" -metadata artist="Tag Test" id3.mp3
a=ux0:data/PocketVibrations/Music
mkdir -p "$a/A" "$a/B"
touch "$a/A/1.wav" "$a/A/2.FLAC" "$a/B/3.mp3" "$a/A/ignore.txt"
cp art.jpg "$a/A/cover.jpg"
echo bad >bad.mp3
./check
cp preview.mp4 "$src/PocketVibrations-Visuals.mp4"
for name in library silk led led-full spectrum artwork cover full artists albums playlists menu artist-albums album-tracks artist-all favourites settings equaliser theme0 theme1 theme2 theme3;do
 ffmpeg -y -v error -f rawvideo -pixel_format rgba -video_size 960x544 -i "$name.rgba" -frames:v 1 "$src/$name.png"
done

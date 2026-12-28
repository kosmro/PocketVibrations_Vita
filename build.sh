#!/bin/sh
set -eu
cd "$(dirname "$0")"
export PATH="${VITASDK:-/usr/local/vitasdk}/bin:$PATH"
if [ ! -f decoder.o ] || [ decoder.cpp -nt decoder.o ]; then
 arm-vita-eabi-g++ -std=c++17 -O3 -c decoder.cpp
fi
[ -f hb.o ] || ./fontbuild.sh
[ -f font.o ] || arm-vita-eabi-g++ -O2 -c font.cpp
F=ffmpeg-7.1.1
[ -f $F/libavutil/libavutil.a ] || ./prepare.sh
[ -f image.o ] || arm-vita-eabi-g++ -O2 -c image.cpp
arm-vita-eabi-g++ -std=c++17 -O2 -Wl,-q,-z,nocopyreloc -I$F -Iharfbuzz-10.4.0/src main.cpp font.o hb.o decoder.o image.o $F/libavformat/libavformat.a $F/libavcodec/libavcodec.a $F/libavutil/libavutil.a -lm -lScePower_stub -lSceAppMgr_stub -lSceAppUtil_stub -o PocketVibrations.elf -lpthread -lSceDisplay_stub -lSceCtrl_stub -lSceAudio_stub
arm-vita-eabi-strip -g PocketVibrations.elf
vita-elf-create PocketVibrations.elf PocketVibrations.velf
vita-make-fself -s -c PocketVibrations.velf eboot.bin
vita-mksfoex -s TITLE_ID=PKVB00001 -s APP_VER=01.00 -s STITLE="Pocket Vibrations" "Pocket Vibrations" param.sfo
vita-pack-vpk -s param.sfo -b eboot.bin -a icon0.png=sce_sys/icon0.png -a startup.png=sce_sys/livearea/contents/startup.png -a bg.png=sce_sys/livearea/contents/bg.png -a template.xml=sce_sys/livearea/contents/template.xml -a Lato-LICENSE.txt=Lato-LICENSE.txt -a FFmpeg-LICENSE.txt=FFmpeg-LICENSE.txt -a fonts=fonts -a HarfBuzz-LICENSE.txt=HarfBuzz-LICENSE.txt PocketVibrations-1.00.vpk

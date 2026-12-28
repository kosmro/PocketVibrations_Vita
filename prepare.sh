#!/bin/sh
set -eu
cd "$(dirname "$0")"
export PATH="${VITASDK:-/usr/local/vitasdk}/bin:$PATH"
tar xf ffmpeg-7.1.1.tar.xz
cd ffmpeg-7.1.1
./configure --enable-cross-compile --target-os=none --arch=arm --cpu=cortex-a9 --cross-prefix=arm-vita-eabi- --disable-everything --disable-avdevice --disable-swscale --disable-avfilter --disable-postproc --disable-network --disable-programs --disable-doc --disable-autodetect --disable-pthreads --disable-asm --enable-small --enable-protocol=file --enable-demuxer=aac,mov,mp3,ogg,flac,wav --enable-parser=aac,mpegaudio,flac,vorbis --enable-decoder=aac --extra-cflags=-D_GNU_SOURCE
echo 'CFLAGS += -Wno-error=incompatible-pointer-types' >>ffbuild/config.mak
make -j4

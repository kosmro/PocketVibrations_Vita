#pragma once
#include <string>
#include <algorithm>
#include <stdint.h>
#include <cmath>
#include <cstring>
#include "vendor/dr_mp3.h"
#include "vendor/dr_wav.h"
#include "vendor/dr_flac.h"
#define STB_VORBIS_HEADER_ONLY
#include "vendor/stb_vorbis.c"
using namespace std;
string ext(string p){
 auto i=p.rfind('.');
 if(i==string::npos)return "";
 p.erase(0,i+1);
 for(char &c:p)if(c>='a'&&c<='z')c-=32;
 return p;
}
#include "media.hpp"
bool supported(string p){
 string e=ext(p);
 return e=="MP3"||e=="WAV"||e=="FLAC"||e=="OGG"||e=="OGA"||e=="AAC"||e=="M4A";
}
struct Stream{
 AACReader aac;bool isAAC=false;
 drmp3 mp{}; drwav wav{}; drflac *fl=nullptr; stb_vorbis *og=nullptr;
 bool m=false,w=false;
 int rate=0,ch=0,idx=0,count=0;
 uint64_t frames=0,ticks=0;
 int16_t data[8192],a[2]{},b[2]{};
 bool ready=false,tail=false;
 ~Stream(){if(m)drmp3_uninit(&mp);if(w)drwav_uninit(&wav);if(fl)drflac_close(fl);if(og)stb_vorbis_close(og);}
 bool open(const string& path){
  const char *p=path.c_str();string e=ext(path);
  if(e=="AAC"||e=="M4A"){isAAC=true;if(!aac.open(path,rate,ch,frames))return false;}else if(e=="MP3"&&(m=drmp3_init_file(&mp,p,nullptr))){
   rate=mp.sampleRate;ch=mp.channels;frames=drmp3_get_pcm_frame_count(&mp);
   drmp3_seek_to_pcm_frame(&mp,0);
  }else if(e=="WAV"&&(w=drwav_init_file(&wav,p,nullptr))){
   rate=wav.sampleRate;ch=wav.channels;frames=wav.totalPCMFrameCount;
  }else if(e=="FLAC"&&(fl=drflac_open_file(p,nullptr))){
   rate=fl->sampleRate;ch=fl->channels;frames=fl->totalPCMFrameCount;
  }else if((e=="OGG"||e=="OGA")&&(og=stb_vorbis_open_filename(p,nullptr,nullptr))){
   auto info=stb_vorbis_get_info(og);rate=info.sample_rate;ch=info.channels;frames=stb_vorbis_stream_length_in_samples(og);
  }
  return rate>=8000&&rate<=192000&&(ch==1||ch==2);
 }
 double seconds()const{return double(ticks)/48000/rate;}
 bool seek(double sec){
  uint64_t f=max(0.,sec)*rate;
  if(frames)f=min(f,frames-1);
  bool ok=isAAC?aac.seek(f):m?drmp3_seek_to_pcm_frame(&mp,f):w?drwav_seek_to_pcm_frame(&wav,f):fl?drflac_seek_to_pcm_frame(fl,f):stb_vorbis_seek(og,f);
  if(ok){ticks=f*48000;ready=tail=false;idx=count=0;}return ok;
 }
 bool sample(int16_t *s){
  if(idx>=count){
   idx=0;count=isAAC?aac.read(data,ch):m?drmp3_read_pcm_frames_s16(&mp,4096,data):w?drwav_read_pcm_frames_s16(&wav,4096,data):fl?drflac_read_pcm_frames_s16(fl,4096,data):stb_vorbis_get_samples_short_interleaved(og,ch,data,4096*ch);
   if(!count)return false;
  }
  s[0]=data[idx*ch];s[1]=data[idx*ch+ch-1];idx++;return true;
 }
 int render(int16_t *out,int n){
  if(!ready){if(!sample(a))return 0;ready=true;tail=!sample(b);}
  for(int i=0;i<n;i++){
   int frac=ticks%48000;
   for(int k=0;k<2;k++)*out++=tail?a[k]:a[k]+int((b[k]-a[k])*(frac/48000.f));
   ticks+=rate;
   for(frac+=rate;frac>=48000;frac-=48000){
    if(tail){ready=false;return i+1;}
    memcpy(a,b,sizeof a);tail=!sample(b);
   }
  }return n;
 }
};

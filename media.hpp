#pragma once
#include <pthread.h>
#include <map>
#include <vector>
#include "vendor/stb_image.h"
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}
static pthread_mutex_t mediaMutex=PTHREAD_MUTEX_INITIALIZER;
struct MediaLock {
 MediaLock(){pthread_mutex_lock(&mediaMutex);}
 ~MediaLock(){pthread_mutex_unlock(&mediaMutex);}
};
struct Input {
 AVFormatContext *ctx=nullptr;
 bool open(const string &p){
  string suffix=ext(p);
  string demux=suffix=="M4A"?"mov":suffix=="OGA"?"ogg":suffix;
  for(char &c:demux)if(c>='A'&&c<='Z')c+=32;
  auto fmt=av_find_input_format(demux.c_str());
  if(!fmt)return false;
  AVDictionary *options=nullptr;
  av_dict_set(&options,"protocol_whitelist","file",0);
  av_dict_set(&options,"probesize","65536",0);
  av_dict_set(&options,"analyzeduration","300000",0);
  int r=avformat_open_input(&ctx,("file:"+p).c_str(),fmt,&options);
  av_dict_free(&options);return r>=0;
 }
 void close(){avformat_close_input(&ctx);}
 ~Input(){close();}
};
struct AACReader {
 Input input;
 AVCodecContext *codec=nullptr;
 AVPacket *pkt=nullptr;
 AVFrame *frame=nullptr;
 int track=-1;
 int64_t target=AV_NOPTS_VALUE;
 bool drained=false;
 ~AACReader(){
  MediaLock guard;
  av_packet_free(&pkt);av_frame_free(&frame);avcodec_free_context(&codec);input.close();
 }
 bool open(const string &path,int &rate,int &ch,uint64_t &frames){
  MediaLock guard;
  if(!input.open(path))return false;
  auto ctx=input.ctx;
  if(avformat_find_stream_info(ctx,nullptr)<0)return false;
  track=av_find_best_stream(ctx,AVMEDIA_TYPE_AUDIO,-1,-1,nullptr,0);
  if(track<0)return false;
  auto st=ctx->streams[track];auto par=st->codecpar;
  if(par->codec_id!=AV_CODEC_ID_AAC)return false;
  auto dec=avcodec_find_decoder(AV_CODEC_ID_AAC);
  if(!dec||!(codec=avcodec_alloc_context3(dec))||avcodec_parameters_to_context(codec,par)<0)return false;
  codec->pkt_timebase=st->time_base;
  if(avcodec_open2(codec,dec,nullptr)<0)return false;
  rate=codec->sample_rate;ch=codec->ch_layout.nb_channels;
  if(st->duration>0)frames=av_rescale_q(st->duration,st->time_base,AVRational{1,rate});
  else if(ctx->duration>0)frames=av_rescale(ctx->duration,rate,AV_TIME_BASE);
  pkt=av_packet_alloc();frame=av_frame_alloc();return pkt&&frame;
 }
 bool seek(uint64_t f){
  MediaLock guard;
  auto st=input.ctx->streams[track];
  int64_t ts=av_rescale_q(f,AVRational{1,codec->sample_rate},st->time_base);
  if(st->start_time!=AV_NOPTS_VALUE)ts+=st->start_time;
  if(av_seek_frame(input.ctx,track,ts,AVSEEK_FLAG_BACKWARD)<0)return false;
  avcodec_flush_buffers(codec);drained=false;target=ts;return true;
 }
 int read(int16_t *out,int channels){
  MediaLock guard;
  for(;;){
   int rc=avcodec_receive_frame(codec,frame);
   if(rc>=0){
    if(frame->format!=AV_SAMPLE_FMT_FLTP||frame->nb_samples>4096||frame->ch_layout.nb_channels!=channels)return 0;
    int skip=0;
    if(target!=AV_NOPTS_VALUE&&frame->pts!=AV_NOPTS_VALUE&&target>frame->pts){
     int64_t gap=av_rescale_q(target-frame->pts,input.ctx->streams[track]->time_base,AVRational{1,codec->sample_rate});
     if(gap>=frame->nb_samples)continue;
     skip=gap;
    }
    target=AV_NOPTS_VALUE;
    for(int i=skip;i<frame->nb_samples;i++)for(int j=0;j<channels;j++)
     *out++=int16_t(clamp(((float*)frame->data[j])[i]*32768.f,-32768.f,32767.f));
    return frame->nb_samples-skip;
   }
   if(rc!=AVERROR(EAGAIN)||drained)return 0;
   while((rc=av_read_frame(input.ctx,pkt))>=0&&pkt->stream_index!=track)av_packet_unref(pkt);
   drained=rc<0;
   rc=avcodec_send_packet(codec,drained?nullptr:pkt);av_packet_unref(pkt);
   if(rc<0)return 0;
  }
 }
};
struct Metadata {string title,artist,album,genre,year,number,albumArtist,disc;};
map<string,Metadata> tags;
static const int coverSize=280;
uint32_t cover[coverSize*coverSize];
bool hasCover=false;
bool unpackArt(const unsigned char *bytes,int len){
 int w,h,n;
 if(!bytes||len<=0||len>8388608||!stbi_info_from_memory(bytes,len,&w,&h,&n)||w<1||h<1||int64_t(w)*h>6300000)return false;
 auto px=stbi_load_from_memory(bytes,len,&w,&h,&n,4);
 if(!px)return false;
 int side=min(w,h);
 for(int y=0;y<coverSize;y++)for(int x=0;x<coverSize;x++){
  int i=4*((y*side/coverSize+(h-side)/2)*w+(x*side/coverSize+(w-side)/2));
  cover[y*coverSize+x]=0xff000000u|(px[i+2]<<16)|(px[i+1]<<8)|px[i];
 }
 stbi_image_free(px);return true;
}
void readTags(const string &path,bool art=false){
 if(!art&&tags.count(path))return;
 auto &m=tags[path];vector<unsigned char> blob;
 {
  MediaLock guard;Input in;
  if(in.open(path)){
   auto parse=[&](AVDictionary *dict){
    auto get=[&](string& s,const char*key){auto t=av_dict_get(dict,key,nullptr,0);if(s.empty()&&t&&t->value)s=string(t->value).substr(0,320);};
    get(m.title,"title");get(m.artist,"artist");get(m.album,"album");get(m.genre,"genre");get(m.year,"date");get(m.number,"track");get(m.albumArtist,"album_artist");get(m.disc,"disc");
   };
   parse(in.ctx->metadata);
   for(unsigned i=0;i<in.ctx->nb_streams;i++){
    auto st=in.ctx->streams[i];if(st->codecpar->codec_type==AVMEDIA_TYPE_AUDIO)parse(st->metadata);
    auto &pic=st->attached_pic;
    if(art&&pic.size>0&&pic.size<=8388608&&blob.empty())blob.assign(pic.data,pic.data+pic.size);
   }
  }
 }
 if(!art)return;
 hasCover=unpackArt(blob.data(),blob.size());
 if(hasCover)return;
 for(auto name:{"cover.jpg","folder.jpg","cover.png","folder.png","cover.jpeg","Cover.jpg","Folder.jpg"}){
  string file=path.substr(0,path.rfind('/')+1)+name;
  FILE*f=fopen(file.c_str(),"rb");if(!f)continue;
  fseek(f,0,SEEK_END);long len=ftell(f);rewind(f);
  if(len>0&&len<=8388608){blob.resize(len);if(fread(blob.data(),1,len,f)==size_t(len))hasCover=unpackArt(blob.data(),len);}
  fclose(f);if(hasCover)return;
 }
}

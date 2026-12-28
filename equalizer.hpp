#pragma once
#include <array>
namespace EQ {
constexpr int N=10;
constexpr float hz[N]={31.25f,62.5f,125,250,500,1000,2000,4000,8000,16000};
const char* const labels[]={"31","63","125","250","500","1k","2k","4k","8k","16k"};
const char* const names[]={"Custom","Flat","Bass","Vocal","Treble","Loudness"};
constexpr int presets=6;
using Curve=std::array<int,N>;
constexpr Curve factory[presets]={
 {},{},{{6,5,4,2,0,0,0,0,0,0}},{{-3,-2,-1,0,2,3,3,1,0,-1}},
 {{0,0,0,0,0,0,1,2,4,5}},{{4,4,2,0,-1,-1,0,2,3,4}}
};
struct Config{
 bool on=false;int preset=0,pre=0;
 Curve custom{};
 Curve gains()const{return preset?factory[preset]:custom;}
 bool operator==(const Config &o)const{return on==o.on&&preset==o.preset&&pre==o.pre&&custom==o.custom;}
};
struct Filter{
 float b0,b1,b2,a1,a2,z1[2]{},z2[2]{};
 void set(float frequency,int gain){
  // Constant-Q peaking EQ for 48 kHz stereo, independent channel state.
  double A=pow(10.,gain/40.),w=6.283185307179586*frequency/48000.;
  double alpha=sin(w)/(2.*1.4),norm=1./(1.+alpha/A);
  b0=(1+alpha*A)*norm;b1=a1=-2.*cos(w)*norm;
  b2=(1-alpha*A)*norm;a2=(1-alpha/A)*norm;
 }
 float tick(float x,int ch){
  float y=b0*x+z1[ch];
  z1[ch]=b1*x-a1*y+z2[ch];z2[ch]=b2*x-a2*y;
  return y;
 }
};
struct Bank{
 Filter filters[N];int count=0;float scale=1;
 void setup(Config c){
  count=0;scale=c.on?powf(10.f,c.pre/20.f):1;
  if(!c.on)return;
  auto g=c.gains();for(int i=0;i<N;i++)if(g[i]){auto &f=filters[count++];f=Filter{};f.set(hz[i],g[i]);}
 }
 float tick(float sample,int ch){
  float x=sample*scale;
  for(int k=0;k<count;k++)x=filters[k].tick(x,ch);
  return x;
 }
};
struct Processor{
 Bank bank[2];Config last;int active=0;bool fresh=true;float limit=1;
 void reset(){fresh=true;limit=1;}
 void apply(int16_t*pcm,int frames,const Config& c){
  bool fade=!fresh&&!(c==last);
  if(fade||fresh){active^=1;bank[active].setup(c);last=c;fresh=false;}
  auto &b=bank[active];
  if(!fade&&!b.count&&b.scale==1){limit=1;return;}
  for(int i=0;i<frames;i++){
   float y[2];
   for(int j=0;j<2;j++){
    float x=pcm[i*2+j];y[j]=b.tick(x,j);
    if(fade&&i<512){
     float old=bank[active^1].tick(x,j);
     y[j]=old+(y[j]-old)*float(i+1)/512;
    }
   }
   // Stereo-linked overload protection with immediate attack and slow release.
   float peak=max(fabsf(y[0]),fabsf(y[1]));
   limit+=.00018f*(1.f-limit);
   if(peak*limit>32766.f)limit=32766.f/peak;
   for(int j=0;j<2;j++)pcm[2*i+j]=int16_t(lroundf(clamp(y[j]*limit,-32767.f,32767.f)));
  }
 }
};
}

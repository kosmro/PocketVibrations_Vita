#pragma once
#include <array>
using std::array;
struct Levels {
 array<float,48> bars{};
 array<float,12> lamps{},peaks{};
 float energy=0,bass=0,attack=0,phase=0;
};
struct AudioMeter {
 Levels out{};
 array<unsigned,12> age{};
 float reference=.09f,average=.01f;
 float window[1024],cs[512],sn[512];
 int reverseIndex[1024];
 AudioMeter(){
  for(int i=0,j=0;i<1024;++i){
   window[i]=.5f-.5f*cosf(i*.00613592315f);reverseIndex[i]=j;
   int b=512;while(b&&(j&b)){j^=b;b>>=1;}j|=b;
   if(i<512){cs[i]=cosf(i*.00613592315f);sn[i]=-sinf(i*.00613592315f);}
  }
 }
 void reset(){out={};age.fill(0);reference=.09f;average=.01f;}
 void process(const int16_t *pcm){
  // Pack left and right as one complex transform. Combine mirrored bin
  // powers so a wide stereo mix never cancels as it can in a mono sum.
  float re[1024],im[1024],sum=0,power[513]{};
  for(int i=0;i<1024;i++){
   float l=pcm[2*i]/32768.f,r=pcm[2*i+1]/32768.f;
   sum+=l*l+r*r;
   re[reverseIndex[i]]=l*window[i];im[reverseIndex[i]]=r*window[i];
  }
  for(int n=2;n<=1024;n*=2){
   int step=1024/n;
   for(int i=0;i<1024;i+=n)for(int j=i,t=0;j<i+n/2;j++,t+=step){
    int k=j+n/2;
    float x=re[k]*cs[t]-im[k]*sn[t],y=im[k]*cs[t]+re[k]*sn[t];
    re[k]=re[j]-x;im[k]=im[j]-y;re[j]+=x;im[j]+=y;
   }
  }
  for(int k=1;k<=512;k++){
   int j=1024-k;
   power[k]=(re[k]*re[k]+im[k]*im[k]+re[j]*re[j]+im[j]*im[j])*(1.f/262144);
  }
  float rms=sqrtf(sum/2048);
  reference=max({.022f,rms,reference*.988f});
  float ratio=rms/reference;
  float hit=clamp((rms-average)*2.5f/reference,0.f,1.f);
  average+=.095f*(rms-average);
  out.attack=max(hit,out.attack*.65f);
  out.energy=max(ratio,out.energy*.78f);
  auto level=[&](int lo,int hi){
   float total=0;
   for(int i=lo;i<hi;i++)total+=power[i];
   float a=sqrtf(total)*(.85f+.07f*sqrtf(float(lo)));
   float gain=.55f+min(1.8f,.12f/reference);
   float strength=log1pf(46.f*a*gain)/2.83f;
   return clamp(strength*(.65f+.35f*ratio)+min(.17f,strength*.23f)*hit,0.f,1.f);
  };
  int lo=1;
  for(int k=0;k<48;k++){
   int hi=max(lo+1,int(powf(470.f,(k+1)/48.f)));
   out.bars[k]=max(level(lo,hi),out.bars[k]*.78f);lo=hi;
  }
  constexpr int cuts[]={1,2,3,5,8,13,21,34,54,86,137,220,470};
  for(int k=0;k<12;k++){
   auto &lamp=out.lamps[k];auto &peak=out.peaks[k];
   lamp=max(level(cuts[k],cuts[k+1])*8.f,lamp-.95f);
   if(lamp>=peak){peak=lamp;age[k]=5;}
   else if(age[k])--age[k];
   else peak=max(lamp,peak-.55f);
  }
  out.bass=max({out.lamps[0],out.lamps[1],out.lamps[2]})/8.f;
  out.phase=fmodf(out.phase+.075f*out.energy+.105f*out.attack+.045f*out.bass,6.2831853f*20);
 }
};

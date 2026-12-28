#include "equalizer.hpp"
struct Preferences {int theme=0;EQ::Config eq;};
Preferences prefs;
EQ::Config liveEQ;
int settingsRow=0,slider=1,saveDelay=0;
bool editing=false,saveError=false;
constexpr int themes=4;
void publishEQ(){Guard g;liveEQ=prefs.eq;}
bool savePreferences(){
 auto path=home+"settings.txt";
 FILE*f=fopen(path.c_str(),"wb");if(!f)return false;
 auto &q=prefs.eq;fprintf(f,"PV1 %d %d %d %d",prefs.theme,int(q.on),q.preset,q.pre);
 for(int v:q.custom)fprintf(f," %d",v);
 fputc('\n',f);bool ok=!ferror(f);return !fclose(f)&&ok;
}
void loadPreferences(){
 FILE*f=fopen((home+"settings.txt").c_str(),"rb");
 Preferences p;int enabled=0;
 if(f){
  auto &q=p.eq;
  bool valid=fscanf(f,"PV1 %d %d %d %d",&p.theme,&enabled,&q.preset,&q.pre)==4;
  valid=valid&&p.theme>=0&&p.theme<themes&&enabled>=0&&enabled<=1&&q.preset>=0&&q.preset<EQ::presets&&q.pre>=-12&&q.pre<=12;
  for(int &v:q.custom)valid=valid&&fscanf(f,"%d",&v)==1&&v>=-12&&v<=12;
  fclose(f);q.on=enabled==1;
  if(valid)prefs=p;
 }
 publishEQ();
}
void flushPrefs(){if(saveDelay){saveError=!savePreferences();saveDelay=0;}}
void edited(){publishEQ();saveDelay=24;}
void choosePreset(int delta){
 auto &q=prefs.eq;q.preset=(q.preset+EQ::presets+delta)%EQ::presets;q.on=true;edited();
}
void adjust(int direction){
 auto &q=prefs.eq;
 if(!slider)q.pre=clamp(q.pre+direction,-12,12);
 else{
  if(q.preset){q.custom=q.gains();q.preset=0;}
  auto &v=q.custom[slider-1];v=clamp(v+direction,-12,12);
 }
 q.on=true;edited();
}

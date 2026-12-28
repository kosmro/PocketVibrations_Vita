#include "glyphs.h"
using Color=uint32_t;
Color *screen;
constexpr Color rgb(int r,int g,int b){return 0xff000000u|(b<<16)|(g<<8)|r;}
constexpr Color white=rgb(243,249,255),muted=rgb(156,178,209),pink=rgb(255,143,193),lineC=rgb(43,56,87);
struct Palette{const char* name;Color base,mid,accent,centre,end;};
constexpr Palette palettes[]={
 {"Aurora",rgb(8,15,33),rgb(28,37,75),rgb(85,245,220),rgb(102,150,255),rgb(255,143,193)},
 {"Sunset",rgb(31,12,27),rgb(74,31,54),rgb(255,197,110),rgb(255,123,95),rgb(251,97,166)},
 {"Lagoon",rgb(3,20,28),rgb(8,57,65),rgb(158,248,139),rgb(42,223,195),rgb(98,189,255)},
 {"Amethyst",rgb(18,12,34),rgb(56,32,82),rgb(212,166,255),rgb(167,125,255),rgb(99,225,255)}
};
const Palette &theme(){return palettes[prefs.theme];}
Color mint=palettes[0].accent;
Color mix(Color a,Color b,int t){
 unsigned mask=0xff00ff;
 return 0xff000000u|((((a&mask)*(256-t)+(b&mask)*t)>>8)&mask)|((((a&65280)*(256-t)+(b&65280)*t)>>8)&65280);
}
void rect(int x,int y,int w,int h,Color c){
 int end=min(960,x+w);x=max(0,x);if(x>=end)return;
 for(int j=max(0,y);j<min(544,y+h);j++)fill(screen+j*960+x,screen+j*960+end,c);
}
void dot(int x,int y,int r,Color c){
 for(int j=-r;j<=r;j++){int dx=sqrtf(r*r-j*j);rect(x-dx,y+j,2*dx+1,1,c);}
}
void stroke(int x,int y,int u,int v,Color c,int thick=1){
 int n=max(abs(x-u),abs(y-v));if(!n)n=1;
 for(int i=0;i<=n;i++)rect(x+(u-x)*i/n,y+(v-y)*i/n,thick,thick,c);
}
#include "unicode.hpp"
void label(int x,int y,string s,Color c=white,int size=0,int width=960){
 if(any_of(s.begin(),s.end(),[](unsigned char ch){return ch>=128;})){Text::paint(x,y,s,c,size,width);return;}
 int limit=min(960,x+width);
 for(size_t i=0;i<s.size();i++){
  unsigned ch=(unsigned char)s[i];
  if(ch>=128){
   unsigned lead=ch;ch='?';
   if((lead==194||lead==195)&&i+1<s.size())ch=(lead-192)*64+((unsigned char)s[i+1]&63);
   while(i+1<s.size()&&(s[i+1]&192)==128)i++;
  }
  if(ch<32)ch=32;
  Glyph g=glyphs[224*size+ch-32];
  if(x+g.width>limit)break;
  for(int j=0;j<g.height;j++)for(int k=0;k<g.width;k++){
   int a=alphaMap[g.offset+j*g.width+k];if(!a)continue;
   Color &p=screen[(y+j)*960+x+k];p=mix(p,c,a);
  }
  x+=g.width-1;
 }
}
string clockText(double s){
 char b[32];snprintf(b,sizeof b,"%02d:%02d",int(s)/60,int(s)%60);return b;
}
Levels idle{};
const Levels& activeLevels(){return !halt&&view.state==2?view.meters:idle;}
Color hue(int x){return x<480?mix(mint,theme().centre,x*256/480):mix(theme().centre,theme().end,(x-480)*256/480);}
#include "controls.hpp"
inline Color backdrop(int y){return mix(theme().base,theme().mid,max(0,246-abs(y-230)));}
#include "leds.hpp"
#include "silk.hpp"
// Interpolate 46.875 Hz audio snapshots at the display cadence. Keep
// fast attacks on LED and use a gentler response for the flowing ribbons.
const Levels& smoothLevels(){
 static Levels current;
 static unsigned track=~0u;
 static int style=-1;
 static double last=0;
 const Levels& m=activeLevels();
 if(track!=serial||style!=visual||fabs(view.elapsed-last)>.20||halt||view.state!=2){
  current=m;style=visual;track=serial;
 }else if(!paused){
  current.energy+=.24f*(m.energy-current.energy);
  current.bass+=.23f*(m.bass-current.bass);
  current.attack+=.35f*(m.attack-current.attack);
  float delta=m.phase-current.phase;
  if(delta<-62.831853f)delta+=125.663706f;
  if(delta>62.831853f)delta-=125.663706f;
  current.phase+=.38f*delta;
  if(current.phase>=125.663706f)current.phase-=125.663706f;
  for(int i=0;i<48;i++)current.bars[i]+=.25f*(m.bars[i]-current.bars[i]);
  for(int i=0;i<12;i++){
   float diff=m.lamps[i]-current.lamps[i];
   current.lamps[i]+=diff*(diff>0?.80f:.65f);
   current.peaks[i]+=.78f*(m.peaks[i]-current.peaks[i]);
  }
 }
 last=view.elapsed;return current;
}
void scene(){
 const auto &m=activeLevels();const auto &bands=m.bars;

 int cy=full?272:237;float amp=full?1.64f:1;
 if(visual==3)return;
 if(visual==0){
  Silk::paint(smoothLevels());
 }else if(visual==1){
  for(int i=0;i<48;i++){
   int x=50+18*i,h=2+int(bands[i]*100*amp);
   rect(x,cy-h,12,h*2,hue(x));rect(x,cy-h-7,12,3,white);
  }
 }else{
  LED::paint(smoothLevels());
 }
}
// Centre the actual ink, including the first and last glyph bearings.
int tabOrigin(const char *text,int left,int span){
 int pen=0,lo=999,hi=0;
 for(;*text;++text){
  Glyph g=glyphs[224+*text-32];
  for(int j=0;j<g.height;j++)for(int k=0;k<g.width;k++)
   if(alphaMap[g.offset+j*g.width+k]>32){lo=min(lo,pen+k);hi=max(hi,pen+k);}
  pen+=g.width-1;
 }
 return left+(span-lo-hi)/2;
}
const char *styles[]={"Silk","Spectrum","PSP Retro LED","Artwork"};
const char *modes[]={"In order","Repeat all","Repeat one","Shuffle"};
#include "settings_ui.hpp"
void brand(){
 int x=42,y=26;
 stroke(x,y,x,y+16,mint,2);stroke(x,y+16,x+12,y+24,mint,2);
 stroke(x+12,y+24,x+24,y+16,theme().end,2);stroke(x+24,y+16,x+24,y,theme().end,2);
 for(int j=0;j<3;j++){int h=j==1?15:8;rect(x+5+6*j,y+9-h/2,3,h,hue(j*470));}
 label(80,24,"Pocket Vibrations",white,1);
}
void artwork(){
 int x=full?270:62,y=full?62:104,n=full?420:280;
 rect(x-1,y-1,n+2,n+2,lineC);
 if(hasCover){
  for(int i=0;i<n;i++)for(int j=0;j<n;j++)
   screen[(y+i)*960+x+j]=cover[(i*coverSize/n)*coverSize+j*coverSize/n];
 }else{
  for(int i=0;i<n;i++)rect(x,y+i,n,1,mix(rgb(22,88,118),rgb(83,48,130),i*256/n));
  for(int j=0;j<7;j++){int h=n*(j%3+1)/10;rect(x+n/4+j*n/13,y+n/2-h/2,n/25,h,hue(150*j));}
 }
 if(full){
  for(int i=0;i<48;i++){int h=2+int(activeLevels().bars[i]*40);rect(242+i*10,534-h,6,h,hue(i*20));}
  return;
 }
 auto &t=tags[current];
 string subtitle=t.artist.empty()?leaf(parent(parent(current))):t.artist;
 string collection=t.album.empty()?leaf(parent(current)):t.album;
 label(394,110,(t.number.empty()?"TRACK":"TRACK  "+t.number)+"     /     "+ext(current)+"     /     "+to_string(view.rate)+" Hz",mint,0,500);
 label(392,148,title(current),white,2,528);
 label(394,207,subtitle,white,1,516);
 label(394,241,collection,muted,1,516);
 label(394,280,t.year.substr(0,4)+(!t.year.empty()&&!t.genre.empty()?"    /    ":"")+t.genre,muted,0,500);
 for(int i=0;i<48;i++){int h=2+int(activeLevels().bars[i]*48);rect(394+i*10,376-h,6,h,hue(i*20));}
 if(contains(faves,current))label(62,400,"FAVOURITE",pink);
 label(394,400,bgmLive?"BGM    /    Hold START for screen off":"Foreground audio    /    Hold START for screen off",muted,0,520);
}
void draw(){
 mint=theme().accent;
 if(library||visual!=2){
  LED::invalidate();
  for(int y=0;y<544;y++)rect(0,y,960,1,backdrop(y));
 }
 if(library){
  brand();label(755,29,to_string(all.size())+" tracks   /   Library",muted);
  const char* tabs[]={"Artists","Albums","Playlists","Tracks","Queue","Settings"};
  for(int i=0;i<TabCount;i++){
   int x=40+i*150;label(tabOrigin(tabs[i],x,130),73,tabs[i],tab==i?mint:muted,1);
   if(i==tab)rect(x,105,130,3,mint);
  }
  if(tab==Settings){settingsScreen();return;}
  label(310,29,trail(),muted,0,408);
  int start=max(0,min(cursor-3,int(rows.size())-7));
  for(int i=start;i<min(start+7,int(rows.size()));i++){
   int y=120+(i-start)*48;auto &p=rows[i];bool sel=i==cursor;
   if(sel){rect(36,y,888,46,mix(theme().mid,mint,40));rect(36,y,4,46,mint);}
   if(p==current)label(51,y+12,paused?"II":">",mint);
   label(76,y+9,directoryView()?p:title(p),sel?mint:white,1,directoryView()?645:413);
   if(directoryView())label(738,y+12,countLabel(i),muted);
   else label(505,y+12,album(p),muted,0,245);
   if(!directoryView()){
    if(contains(faves,p))label(761,y+12,"FAV",pink);
    if(contains(queueList,p))label(807,y+12,"Q",mint);
    label(844,y+12,ext(p),muted);
   }
  }
  if(rows.empty()){
   label(64,212,all.empty()?"Add your music":starsView?"No favourites yet":tab==Playlists?"Empty playlist":"Your queue is empty",white,2);
   label(66,274,all.empty()?"Copy tracks to ux0:data/PocketVibrations/Music/ and press SELECT.":starsView?"Press Square on a track to save it here.":tab==Playlists?"Open Tracks and use the triangle menu to add music.":"Press Triangle on a track to add it here.",muted,1);
  }
  rect(40,462,880,1,lineC);
  label(40,473,current.empty()?"MP3    /    FLAC    /    WAV    /    OGG    /    AAC    /    M4A":(paused?"Paused    ":"Now    ")+title(current),mint,0,660);
  selectKey(758,473,"Rescan");
  if(modal){
   menu();hint(54,'x',modal==1?"Choose":"Type");hint(225,'o',"Cancel");
   if(modal==2){hint(400,'s',"Erase");hint(560,'t',"Save");}
  }else{
   hint(52,'x',directoryView()?"Open":"Play");hint(164,'o',"Back");
   if(!directoryView()){hint(275,'s',"Favourite");hint(437,'t',"Queue / playlist");}
   hint(655,'b',"Page");hint(811,'h',"Tabs");
  }
 }else{
  scene();if(visual==3)artwork();
  if(!full){
   brand();label(372,28,view.state==1?"OPENING":view.state==4?"CANNOT DECODE":halt?"FINISHED":paused?"PAUSED":"NOW PLAYING",mint);
   label(620,28,modes[mode],muted);label(784,28,styles[visual],mint);
   if(visual==2){
    label(40,65,title(current),white,2,739);
    label(42,111,album(current),muted,0,708);
    label(778,85,ext(current)+"   "+to_string(view.rate)+" Hz",mint,0,158);
    if(contains(faves,current))label(778,111,"FAVOURITE",pink);
   }else if(visual!=3){
   label(40,358,title(current),white,2,706);
   label(42,408,album(current),muted,1,680);
   label(752,373,ext(current)+"   "+to_string(view.rate)+" Hz",mint);
   if(contains(faves,current))label(751,411,"FAVOURITE",pink);
   }
   int pos=view.total>0?min(732,int(view.elapsed*732/view.total)):0;
   label(42,453,clockText(view.elapsed));label(851,453,view.total?clockText(view.total):"--:--");
   rect(108,462,732,4,lineC);rect(108,462,pos,4,mint);dot(108+pos,464,6,mint);
   hint(52,'b',"Skip");hint(184,'x',paused||halt?"Play":"Pause");hint(302,'h',"Seek");hint(412,'v',"Full screen");
   hint(573,'t',"View");hint(685,'o',"Library");selectKey(784,505,"Mode");
  }
 }
 if(timer>0||broken){
  rect(262,66,436,41,rgb(35,58,89));label(282,74,broken?"Audio device unavailable":msg,mint,1,389);if(timer)timer--;
 }
}

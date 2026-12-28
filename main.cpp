#include "audio.hpp"
#include <vector>
#include <cstdio>
#include <dirent.h>
#include <sys/stat.h>
#include <pthread.h>
#include <memory>
#include <ctime>
#ifdef __vita__
#include <psp2/display.h>
extern "C" {unsigned int _newlib_heap_size_user=128*1024*1024;}
#include <psp2/ctrl.h>
#include <psp2/apputil.h>
#include <psp2/system_param.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/audioout.h>
#include <psp2/appmgr.h>
#include <psp2/power.h>
#endif
using List=vector<string>;
const string home="ux0:data/PocketVibrations/";
string leaf(string p){return p.substr(p.rfind('/')+1);}
string parent(string p){return p.substr(0,p.rfind('/'));}
string title(string p){readTags(p);if(!tags[p].title.empty())return tags[p].title;p=leaf(p);return p.substr(0,p.rfind('.'));}
string album(string p){readTags(p);auto &t=tags[p];
 if(!t.artist.empty()||!t.album.empty())return t.artist+(t.artist.empty()||t.album.empty()?"":"  /  ")+t.album;
 return leaf(parent(parent(p)))+"  /  "+leaf(parent(p));}
void scan(string folder,List &out,int depth=0){
 if(depth>24)return;
 DIR*d=opendir(folder.c_str());if(!d)return;
 List sub;
 while(auto entry=readdir(d)){
  if(entry->d_name[0]=='.')continue;
  string p=folder+"/"+entry->d_name;
  struct stat st{};if(stat(p.c_str(),&st))continue;
  if(S_ISDIR(st.st_mode))sub.push_back(p);
  else if(supported(p))out.push_back(p);
 }
 closedir(d);
 for(auto &p:sub)scan(p,out,depth+1);
}
bool contains(const List& v,const string&p){return find(v.begin(),v.end(),p)!=v.end();}
#include "analysis.hpp"
#include "wake.hpp"
struct Snapshot{
 Levels meters{};
 int16_t pcm[2048]{};
 double elapsed=0,total=0;
 int rate=0,state=0; // 0 idle, 1 loading, 2 playing, 3 finished, 4 error
};
pthread_mutex_t lockAudio=PTHREAD_MUTEX_INITIALIZER;
struct Guard{Guard(){pthread_mutex_lock(&lockAudio);}~Guard(){pthread_mutex_unlock(&lockAudio);}};
#include "preferences.hpp"
unsigned serial=0;
Snapshot shared,view;
void publish(Snapshot &s,unsigned id){
 Guard g;if(serial==id)shared=s;
}
void snapshot(){Guard g;view=shared;}
string request;
int jump=0;
bool bgmLive=false;
bool paused=false,deviceError=false,bgm=false,hidden=false,displayOff=false;
#ifdef __vita__
void* worker(void*){
 int port=-1;
 if(sceAppMgrAcquireBgmPort()>=0){
  port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,1024,48000,SCE_AUDIO_OUT_MODE_STEREO);
  if(port<0)sceAppMgrReleaseBgmPort();
 }
 if(port<0)port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,1024,48000,SCE_AUDIO_OUT_MODE_STEREO);
 else {Guard g;bgm=true;}
 if(port<0){Guard g;deviceError=true;return nullptr;}
 unique_ptr<Stream> stream;
 EQ::Processor equalizer;AudioMeter meter;unsigned id=0;Snapshot buf[2];int side=0;
 for(;;){
  bool change,hold;EQ::Config eq;int delta;string path;
  {Guard g;change=id!=serial;if(change){id=serial;path=request;}
   eq=liveEQ;hold=paused;delta=jump;jump=0;}
  if(change||delta){meter.reset();equalizer.reset();}
  if(change){
   stream.reset(new Stream);
   if(!stream->open(path)){stream.reset();Guard g;if(serial==id)shared.state=4;}
  }
  if(stream&&delta&&!stream->seek(stream->seconds()+delta)){stream.reset();Guard g;if(serial==id)shared.state=4;}
  if(!stream||hold){
   if(stream&&delta){Guard g;if(serial==id)shared.elapsed=stream->seconds();}
   sceKernelDelayThread(10000);continue;
  }
  Snapshot &s=buf[side^=1];
  memset(s.pcm,0,sizeof s.pcm);
  int n=stream->render(s.pcm,1024);
  s.elapsed=stream->seconds();s.rate=stream->rate;s.total=double(stream->frames)/s.rate;
  s.state=n?2:(s.elapsed>0?3:4);
  // Analyse the exact stereo block before handing it to the audio driver.
  if(n){equalizer.apply(s.pcm,n,eq);meter.process(s.pcm);s.meters=meter.out;}else s.meters={};
  if(n)sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
  if(n&&sceAudioOutOutput(port,s.pcm)<0){Guard g;deviceError=true;return nullptr;}
  if(!n)stream.reset();
  publish(s,id);
 }
}
#endif
List all,faves,queueList,rows,order;
enum Tab {Artists,Albums,Playlists,Tracks,Queue,Settings,TabCount};
bool circleConfirm=false;
#ifdef __vita__
void readAssignment(){
 int value=-1;
 if(sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON,&value)>=0)
  circleConfirm=value==SCE_SYSTEM_PARAM_ENTER_BUTTON_CIRCLE;
}
#endif
unsigned normalise(unsigned keys,unsigned cross,unsigned circle){
 if(!circleConfirm)return keys;
 return (keys&~(cross|circle))|((keys&circle)?cross:0u)|((keys&cross)?circle:0u);
}
string current,folder,msg;
int tab=0,cursor=0,mode=0,visual=3,timer=0;
bool library=true,full=false,halt=false,broken=false;
void notice(string s){msg=s;timer=95;}
void save(const string& name,const List& v){
 string file=home+name;
 FILE*f=fopen(file.c_str(),"wb");if(!f){notice("Cannot save "+name);return;}
 for(auto&p:v)fprintf(f,"%s\n",p.c_str());
 bool bad=ferror(f);if(fclose(f)||bad)notice("Write failed");
}
void restore(const string& name,List& list){
 list.clear();FILE*f=fopen((home+name).c_str(),"rb");
 if(!f)return;
 char line[2048];while(fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;if(binary_search(all.begin(),all.end(),string(line))&&!contains(list,line))list.emplace_back(line);
 }fclose(f);
}
#include "library.hpp"
void toggle(bool favourite){
 if(library&&(rows.empty()||directoryView()))return;
 string p=library?rows[cursor]:current;if(p.empty())return;
 List& v=favourite?faves:queueList;
 auto i=find(v.begin(),v.end(),p);bool add=i==v.end();
 if(add)v.push_back(p);else v.erase(i);
 notice(favourite?(add?"Favourite saved":"Favourite removed"):(add?"Added to queue":"Removed from queue"));
 save(favourite?"stars.m3u":"queue.m3u",v);
 if(favourite?sourceStars:sourceTab==Queue)order=v;
 refresh();
}
void play(string p){
 current=p;readTags(p,true);halt=false;Guard g;request=p;serial++;paused=false;jump=0;shared=Snapshot{};shared.state=1;view=shared;
}
void advance(int dir,bool automatic=false){
 int n=order.size();if(!n){halt=true;return;}
 int i=find(order.begin(),order.end(),current)-order.begin();
 if(mode==2&&automatic){play(current);return;}
 if(i==n)i=dir>0?-1:0;
 if(mode==3&&n>1)i=(i+1+rand()%(n-1))%n;
 else i+=dir;
 if(automatic&&mode==0&&i>=n){halt=true;return;}
 play(order[(i+n)%n]);
}
void selectRow(){
 if(rows.empty())return;
 if(directoryView()){enterGroup();return;}
 order=rows;sourceTab=tab;sourceStars=starsView;playingList=tab==Playlists&&!starsView?folder:"";play(rows[cursor]);library=false;full=false;
}
void pausePlay(){
 if(current.empty()){selectRow();return;}
 if(view.state>=3){play(current);return;}
 Guard g;paused=!paused;
}
void cycleView(){visual=(visual+1)%4;}
#include "ui.hpp"
#ifdef __vita__
void input(unsigned down,unsigned repeat){
 if(library&&tab==Settings&&!(down&SCE_CTRL_START)){
  if(editing){
   if(down&SCE_CTRL_CIRCLE){editing=false;flushPrefs();return;}
   if(repeat&SCE_CTRL_LEFT)slider=(slider+EQ::N)%(EQ::N+1);
   if(repeat&SCE_CTRL_RIGHT)slider=(slider+1)%(EQ::N+1);
   if(repeat&SCE_CTRL_UP)adjust(1);
   if(repeat&SCE_CTRL_DOWN)adjust(-1);
   if(down&SCE_CTRL_LTRIGGER)choosePreset(-1);
   if(down&SCE_CTRL_RTRIGGER)choosePreset(1);
   if(down&SCE_CTRL_SQUARE){prefs.eq.on=!prefs.eq.on;edited();}
   if(down&SCE_CTRL_TRIANGLE){prefs.eq={};prefs.eq.on=true;edited();}
  }else{
   if(down&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT|SCE_CTRL_CIRCLE)){
    flushPrefs();
    if((down&SCE_CTRL_CIRCLE)&&!current.empty())library=false;
    else changeTab((down&SCE_CTRL_LEFT)?Queue:Artists);
    return;
   }
   if(down&(SCE_CTRL_UP|SCE_CTRL_DOWN))settingsRow^=1;
   if(down&SCE_CTRL_CROSS){
    if(settingsRow)editing=true;
    else {prefs.theme=(prefs.theme+1)%themes;edited();flushPrefs();}
   }
   if(down&SCE_CTRL_SQUARE){prefs.eq.on=!prefs.eq.on;edited();flushPrefs();}
  }
  return;
 }
 if(!modal&&(down&SCE_CTRL_START)){
  if(!paused&&view.state==2){displayOff=scePowerRequestDisplayOff()>=0;if(!displayOff)notice("Display off unavailable");}
  else notice("Start playback first");
  return;
 }
 if(modal){
  if(down&SCE_CTRL_CIRCLE){modal=0;pending.clear();return;}
  if(modal==1){
   if(repeat&SCE_CTRL_UP)choice=max(0,choice-1);
   if(repeat&SCE_CTRL_DOWN)choice=min(int(options.size())-1,choice+1);
   if(down&SCE_CTRL_CROSS){
    if(!choice){modal=0;toggle(false);pending.clear();}
    else if(choice==1)newList();
    else editList(options[choice],pending);
   }
  }else{
   if(repeat&SCE_CTRL_UP)letter=(letter+30)%40;
   if(repeat&SCE_CTRL_DOWN)letter=(letter+10)%40;
   if(repeat&SCE_CTRL_LEFT)letter=(letter+39)%40;
   if(repeat&SCE_CTRL_RIGHT)letter=(letter+1)%40;
   if((down&SCE_CTRL_CROSS)&&draft.size()<24)draft+=keys[letter];
   if((down&SCE_CTRL_SQUARE)&&!draft.empty())draft.pop_back();
   if(down&SCE_CTRL_TRIANGLE)finishList();
  }
  return;
 }
 if(down&SCE_CTRL_CIRCLE){
  if(!library){if(full)full=false;else library=true;}
  else if(!folder.empty()||!artist.empty())backGroup();
  else if(!current.empty())library=false;
  return;
 }

 if(down&SCE_CTRL_SQUARE)toggle(true);
 if(library){
  if(down&SCE_CTRL_SELECT){rescan();notice(to_string(all.size())+" tracks found");}
  if(down&SCE_CTRL_TRIANGLE){openMenu();return;}
  if(down&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT)){
   changeTab((tab+((down&SCE_CTRL_LEFT)?TabCount-1:1))%TabCount);
  }
  if(repeat&SCE_CTRL_UP)cursor--;
  if(repeat&SCE_CTRL_DOWN)cursor++;
  if(repeat&SCE_CTRL_LTRIGGER)cursor-=7;
  if(repeat&SCE_CTRL_RTRIGGER)cursor+=7;
  cursor=max(0,min(cursor,int(rows.size())-1));
  if(down&SCE_CTRL_CROSS)selectRow();
 }else{
  if(down&SCE_CTRL_CROSS)pausePlay();
  if(down&SCE_CTRL_LTRIGGER)advance(-1);
  if(down&SCE_CTRL_RTRIGGER)advance(1);
  if(down&SCE_CTRL_SELECT){mode=(mode+1)%4;notice(modes[mode]);}
  if(down&SCE_CTRL_TRIANGLE)cycleView();
  if(down&(SCE_CTRL_UP|SCE_CTRL_DOWN))full=!full;
  if(repeat&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT)){Guard g;jump+=(repeat&SCE_CTRL_LEFT)?-10:10;}
 }
}
int main(){
 av_log_set_level(AV_LOG_QUIET);av_max_alloc(32*1024*1024);
 SceAppUtilInitParam init{};SceAppUtilBootParam boot{};
 sceAppUtilInit(&init,&boot);readAssignment();
 srand(time(nullptr));
 SceUID mem=sceKernelAllocMemBlock("PocketVibrationsFB",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,4*1024*1024,nullptr);
 void*base=nullptr;
 if(mem<0||sceKernelGetMemBlockBase(mem,&base)<0)return 1;
 mkdir("ux0:data",0777);mkdir("ux0:data/PocketVibrations",0777);mkdir((home+"Music").c_str(),0777);loadPreferences();
 screen=(Color*)base;
 auto flip=[](){
  SceDisplayFrameBuf fb={sizeof(SceDisplayFrameBuf),screen,960,SCE_DISPLAY_PIXELFORMAT_A8B8G8R8,960,544};
  sceDisplaySetFrameBuf(&fb,SCE_DISPLAY_SETBUF_NEXTFRAME);sceDisplayWaitVblankStart();
 };
 rect(0,0,960,544,rgb(8,15,33));brand();label(335,235,"Scanning music...",mint,2);flip();
 rescan();pthread_t thread;pthread_attr_t attr;pthread_attr_init(&attr);pthread_attr_setstacksize(&attr,512*1024);
 if(pthread_create(&thread,&attr,worker,nullptr))deviceError=true;
 pthread_attr_destroy(&attr);
 unsigned old=0,held=0,frame=0;
 Wake wake;auto &waitRelease=wake.waitRelease;
 auto &startAge=wake.startAge;auto &wakeAge=wake.wakeAge;
 // Submit frames even during display-off. The system can unlock without
 // sending an application activation event. Avoid waiting for a dark LCD.
 auto lowPowerFrame=[](){
  draw();
  SceDisplayFrameBuf fb={sizeof(SceDisplayFrameBuf),screen,960,SCE_DISPLAY_PIXELFORMAT_A8B8G8R8,960,544};
  sceDisplaySetFrameBuf(&fb,SCE_DISPLAY_SETBUF_NEXTFRAME);
  sceKernelDelayThread(65000);
 };
 for(;;){
  if(saveDelay==1)flushPrefs();else if(saveDelay>1)--saveDelay;
  screen=(Color*)base+((++frame&1)*524288);
  {Guard g;view=shared;broken=deviceError;bgmLive=bgm;}
  if(view.state==3&&!halt)advance(1,true);
  if(view.state==4&&!halt){notice("Cannot read track. R skips it.");halt=true;}
  bool resumed=false;
  for(int count=0;count<16;count++){
   SceAppMgrSystemEvent event{};
   if(sceAppMgrReceiveSystemEvent(&event)<0||!event.systemEvent)break;
   if(event.systemEvent==SCE_APPMGR_SYSTEMEVENT_ON_DEACTIVATE){hidden=true;resumed=false;}
   if(event.systemEvent==SCE_APPMGR_SYSTEMEVENT_ON_ACTIVATE||event.systemEvent==SCE_APPMGR_SYSTEMEVENT_ON_RESUME){hidden=false;resumed=true;}
   if(event.systemEvent==SCE_APPMGR_SYSTEMEVENT_REQUEST_QUIT){flushPrefs();return 0;}
  }
  SceAppMgrAppState app{};
  bool valid=__sceAppMgrGetAppState(&app,sizeof(app),0x03600011)>=0;
  if(wake.observe(valid,app.isSystemUiOverlaid,resumed)){
   hidden=displayOff=false;old=~0u;held=0;readAssignment();
  }
  if(!displayOff&&(hidden||wake.covered)){
   sceKernelDelayThread(40000);
   continue;
  }
  SceCtrlData pad{};sceCtrlPeekBufferPositive(0,&pad,1);
  pad.buttons=normalise(pad.buttons,SCE_CTRL_CROSS,SCE_CTRL_CIRCLE);
  unsigned down=pad.buttons&~old;
  held=pad.buttons==old?held+1:0;old=pad.buttons;

  if(displayOff){
   if(!(old&SCE_CTRL_START)){waitRelease=false;wakeAge=0;}
   if((!waitRelease&&(old&SCE_CTRL_START)&&++wakeAge>=15)||halt||broken){
    scePowerRequestDisplayOn();hidden=displayOff=false;wake.reset();
   }
   else {lowPowerFrame();continue;}
  }else{
   if(waitRelease){if(!(old&SCE_CTRL_START))waitRelease=false;draw();flip();continue;}
   if(old&SCE_CTRL_START){
    if(++startAge==32){input(SCE_CTRL_START,0);waitRelease=displayOff;}
   }else{
    if(!modal&&startAge&&startAge<32)pausePlay();
    startAge=0;
   }
   input(down&~SCE_CTRL_START,down|((held>21&&held%6==0)?old:0));
  }
  if(displayOff){lowPowerFrame();continue;}
  if(!paused&&view.state==2&&frame%60==0)sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
  draw();flip();
 }
}
#else
#include "test.hpp"
#endif

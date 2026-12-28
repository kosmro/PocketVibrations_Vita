#include <cassert>
#include "eq_test.hpp"
#include "motion.hpp"
void capture(string file){
 draw();FILE*f=fopen((file+".rgba").c_str(),"wb");assert(f);fwrite(screen,4,960*544,f);fclose(f);
}
int main(){
 av_log_set_level(AV_LOG_QUIET);
 screen=new Color[960*544];
testEQ();
for(string s:{"夜空中的星","東京の夜","서울의 밤","مرحبا","नमस्ते","Сияние","Ελλάδα","שלום","เพลงไทย","Hòa bình"}){auto mask=Text::raster(s,1);printf("%s %d %d\n",s.c_str(),mask.w,Text::missing);assert(mask.w>12&&*max_element(mask.pixels.begin(),mask.pixels.end())>40);}
 for(auto name:{"test.wav","test.mp3","test.ogg","test.flac","test.m4a","test.aac"}){
  Stream s;assert(s.open(name));
  int frames=0,n,peak=0;AudioMeter pathMeter;float maxEnergy=0;
  while((n=s.render(view.pcm,1024))){
   if(n==1024){
    pathMeter.process(view.pcm);view.meters=pathMeter.out;publish(view,serial);snapshot();
    maxEnergy=max(maxEnergy,view.meters.energy);
    if(frames==4096)assert(max_element(view.meters.lamps.begin(),view.meters.lamps.end())-view.meters.lamps.begin()==4);
   }
   frames+=n;for(int j=0;j<n*2;j++)peak=max(peak,abs(int(view.pcm[j])));
   assert(frames<105000);
  }
  printf("%s %d Hz, %d channels, %d output frames, peak %d\n",name,s.rate,s.ch,frames,peak);
  assert(maxEnergy>.4f);
  assert(abs(frames-96000)<3500&&peak>1000);
  assert(s.seek(1)&&s.render(view.pcm,1024)==1024);
  assert(abs(s.seconds()-1.02133)<.001);
 }
 readTags("id3.mp3",true);assert(hasCover&&title("id3.mp3")=="Number Three"&&tags["id3.mp3"].artist=="Tag Test");
 readTags("test.m4a",true);assert(hasCover&&title("test.m4a")=="Blue Meridian"&&tags["test.m4a"].album=="Coastlines");
 printf("ID3 and M4A artwork and tags passed\n");
 assert(!Text::missing);
 Stream bad;assert(!bad.open("bad.mp3"));
 rescan();assert(all.size()==3&&tab==Artists);changeTab(Tracks);
 toggle(true);toggle(false);rescan();assert(faves.size()==1&&queueList.size()==1);
 selectRow();assert(current==all[0]);advance(1);assert(current==all[1]);
 mode=2;advance(1,true);assert(current==all[1]);mode=0;advance(1);advance(1,true);assert(halt);
 library=true;changeTab(Playlists);assert(rows[0]=="Favourites");selectRow();assert(rows==faves);backGroup();assert(cursor==0);
  readTags(all[0],true);assert(hasCover);readTags(all[2],true);assert(!hasCover);printf("Folder cover and missing cover checks passed\n");
 changeTab(Tracks);
 openMenu();newList();draft="MIX 01";finishList();assert(playlists.at("MIX 01")==List{all[0]});
 editList("MIX 01",all[1]);rescan();assert(playlists.at("MIX 01").size()==2);
 editList("MIX 01",all[0]);rescan();assert(playlists.at("MIX 01")==List{all[1]});
 changeTab(Playlists);cursor=1;selectRow();assert(rows.size()==1);selectRow();assert(current==all[1]);
 tags[all[0]].artist="東京";tags[all[0]].album=tags[all[1]].album="Mixtape";tags[all[0]].albumArtist=tags[all[1]].albumArtist="Various";tags[all[0]].number="2";tags[all[1]].number="1";indexTags();
 assert(artists["東京"].size()==1&&albums["Mixtape  /  Various"].front()==all[1]);
 printf("Playlist persistence, removal, artist and album grouping passed\n");
 for(bool isCircle:{false,true}){
  circleConfirm=isCircle;
  assert(normalise(1,1,2)==(isCircle?2:1));
  assert(normalise(2,1,2)==(isCircle?1:2));
  assert(normalise(7,1,2)==7&&normalise(4,1,2)==4);
 }
 circleConfirm=false;
 for(auto &p:all){tags[p].artist="One";tags[p].album="First";tags[p].disc="1";}
 tags[all[2]].disc="2";tags[all[2]].number="1";indexTags();changeTab(Artists);
 selectRow();assert(rows[0]=="All"&&rows[1]=="First");cursor=1;selectRow();
 assert((rows==List{all[1],all[0],all[2]}));selectRow();assert(order==rows);
 library=true;backGroup();assert(cursor==1);backGroup();assert(cursor==0&&rows[0]=="One");
 tags[all[2]].album="Second";indexTags();changeTab(Artists);selectRow();assert(rows.size()==3);
 selectRow();assert(artistAll&&rows.size()==3);selectRow();assert(order.size()==3);advance(1);advance(1);assert(current==all[2]);
 library=true;backGroup();cursor=1;selectRow();selectRow();assert(order.size()==2);
 printf("Two button mappings, disc/track sorting, Artist > All, album playback and Back passed\n");
 printf("Library and navigation checks passed\n");
 all.clear();
 for(auto name:{"Afterglow","Blue Meridian","Crystal Bay","Daybreak","Echo Drift","Far Shore","Golden Hour","High Tide"})
  all.push_back(string("Music/Nova Lane/Coastlines/")+name+".flac");
 all[1]="test.m4a";bgmLive=true;
 changeTab(Tracks);cursor=1;selectRow();faves={current};queueList={all[3]};timer=0;
 view.rate=48000;view.state=2;view.elapsed=87;view.total=243;
 assert(visual==3&&timer==0);
 for(int i=0;i<4;i++){cycleView();assert(timer==0);}
 assert(visual==3);
 Wake wake;wake.startAge=36;wake.wakeAge=8;
 assert(!wake.observe(true,true,false));
 assert(!wake.observe(false,false,false));
 assert(wake.observe(true,false,false)&&wake.waitRelease&&!wake.startAge&&!wake.wakeAge);
 assert(wake.observe(false,false,true));assert(!wake.observe(true,false,false));
 puts("Overlay dismissal, resume, Artwork default and silent view cycling passed");
 AudioMeter meter;
 auto measure=[&](int bin,float amp,int right){
  for(int i=0;i<1024;i++){
   int16_t v=roundf(amp*32767*sinf(i*bin*.00613592315f));
   view.pcm[2*i]=v;view.pcm[2*i+1]=right*v;
  }
  meter.process(view.pcm);view.meters=meter.out;publish(view,serial);snapshot();
 };
 measure(2,.2f,-1);assert(view.meters.bass>.7f);
 meter.reset();measure(185,.2f,1);assert(view.meters.bass<.01f&&view.meters.lamps[10]>6);
 meter.reset();measure(4,.001f,1);float quiet=view.meters.lamps[2];
 measure(4,.12f,1);assert(view.meters.lamps[2]>quiet+3);
 puts("Opposite-phase stereo, bass, treble and loudness changes passed");
 Stream decoded;assert(decoded.open("test.flac"));
 for(int i=0;i<4;i++){
  visual=i;meter.reset();measure(0,0,1);draw();vector<Color> before(screen,screen+960*544);
  assert(decoded.render(view.pcm,1024)==1024);meter.process(view.pcm);view.meters=meter.out;
  publish(view,serial);snapshot();draw();
  int changed=0;for(int k=0;k<960*544;k++)changed+=before[k]!=screen[k];
  printf("%s: %d pixels changed for decoded FLAC vs silence\n",styles[i],changed);assert(changed>50);
  copy(screen,screen+960*544,before.begin());paused=true;draw();assert(equal(before.begin()+960*65,before.begin()+960*440,screen+960*65));paused=false;
 }
 for(int i=0;i<60;i++)measure(0,0,1);
 assert(*max_element(view.meters.peaks.begin(),view.meters.peaks.end())<.1f);
 // Alternate the framebuffers just like the Vita. Compare cached frames
 // with a full rebuild after each synthetic level change and mode change.
 {
  Color *original=screen;
  vector<Color> spare(960*544);
  visual=2;
  for(int i=0;i<96;i++){
   screen=i%2?original:spare.data();full=(i/24)%2;
   for(int k=0;k<12;k++){
    view.meters.lamps[k]=(i*7+k*19)%81*.1f;
    view.meters.peaks[k]=min(8.f,view.meters.lamps[k]+1.25f);
   }
   draw();vector<Color> cached(screen,screen+960*544);
   paused=true;LED::invalidate();draw();paused=false;
   assert(equal(cached.begin()+65*960,cached.begin()+440*960,screen+65*960));
   if(full) assert(equal(cached.begin(),cached.end(),screen));
  }
  full=false;screen=original;LED::invalidate();
  screen=spare.data();LED::invalidate();screen=original;
  puts("LED cache matched clean redraws on both buffers at 96 level changes");
 }
 preview();view.elapsed=87;
 int bins[]={1,2,4,6,11,16,28,44,73,112,185,310};
 float strengths[]={.035,.064,.057,.029,.086,.133,.043,.024,.023,.011,.008,.003};
 for(int i=0;i<1024;i++){
  float sample=0;
  for(int b=0;b<12;b++)sample+=strengths[b]*sinf(6.2831853f*i*bins[b]/1024+.7f*b*b);
  view.pcm[i*2]=view.pcm[i*2+1]=int16_t(sample*32767);
 }
 meter.reset();for(int i=0;i<12;i++)meter.process(view.pcm);view.meters=meter.out;
 visual=3;capture("artwork");full=true;capture("cover");full=false;visual=0;capture("silk");visual=1;capture("spectrum");visual=2;
 capture("led");full=true;capture("led-full");visual=0;capture("full");full=false;library=true;
 const char* tt[]={"夜空中的星","Blue Meridian","海辺の午後","달빛 아래","ضوء القمر","नदी के पार","Сияние","High Tide"};
 const char* ar[]={"南岸","Nova Lane","星野 海","하늘","نور","आशा","Вега","Nova Lane"};
 const char* al[]={"夏日来信","Coastlines","夕凪","밤하늘","ليل","सागर","Рассвет","Coastlines"};
 for(int i=0;i<8;i++){auto &m=tags[all[i]];m.title=tt[i];m.artist=ar[i];m.album=al[i];}
 indexTags();capture("library");
 for(int i=0;i<7;i++)if(i!=1){
  auto&m=tags[all[i]];m.title=title(all[i]);m.artist="Nova Lane";
  m.album=i<4?"Coastlines":i<6?"Deep Blue":"Night Transit";
  m.number=to_string(i+1);
 }
 tags[all[0]].title="Afterglow";tags[all[2]].title="Crystal Bay";tags[all[3]].title="Daybreak";
 tags[all[7]].artist="Riku";tags[all[7]].album="City Lights";
 indexTags();changeTab(Artists);capture("artists");selectRow();assert(rows.size()==4);
 cursor=1;capture("artist-albums");selectRow();assert(rows.size()==4);cursor=1;capture("album-tracks");
 backGroup();cursor=0;selectRow();assert(rows.size()==7);capture("artist-all");
 changeTab(Albums);capture("albums");
 playlists={{"Late night",{all[0],all[1]}},{"On the road",all},{"週末",{all[2],all[3]}}};
 changeTab(Playlists);circleConfirm=true;capture("playlists");selectRow();capture("favourites");changeTab(Tracks);cursor=1;openMenu();choice=2;capture("menu");
 assert(!Text::missing);
 modal=0;
 for(int i=0;i<TabCount;i++){
  changeTab(i);draw();int lo=960,hi=0;
  for(int y=73;y<104;y++)for(int x=40+i*150;x<170+i*150;x++)
   if((screen[y*960+x]>>8&255)>60){lo=min(lo,x);hi=max(hi,x);}
  assert(abs((lo+hi)-(209+i*300))<=2);
 }
 printf("All six tab centres verified within one pixel\n");
 circleConfirm=false; changeTab(Settings);prefs.eq.on=true;prefs.eq.custom={4,5,3,1,-1,-2,0,2,3,4}; prefs.eq.pre=-4;capture("settings");editing=true;slider=6;capture("equaliser");editing=false;
 for(int i=0;i<themes;i++){prefs.theme=i;library=false;visual=3;capture("theme"+to_string(i));}
 delete[]screen;
}

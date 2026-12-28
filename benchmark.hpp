#include <chrono>
int main(){
 static Color buf[2][960*544];
 library=false;current="a/b/song.flac";tags[current].title="Sample";
 view.state=2;view.rate=48000;view.total=240;
 for(int v:{1,2,0,3}){
  visual=v;
  for(bool big:{false,true}){
   full=big;long long us=0;
   for(int k=0;k<650;k++){
    screen=buf[k&1];view.elapsed=k/60.;
    auto &m=view.meters;m.energy=.8;m.bass=.55;m.attack=.25;m.phase=k*.077f;
    for(int j=0;j<48;j++)m.bars[j]=.55f+.35f*sinf(k*.08f+j*.45f);
    for(int j=0;j<12;j++){m.lamps[j]=8*m.bars[4*j];m.peaks[j]=min(8.f,m.lamps[j]+1.4f);}
    auto start=std::chrono::steady_clock::now();
    draw();
    if(k>=50)us+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count();
   }
   printf("%s %s %.3f ms/frame\n",styles[v],big?"full":"normal",us/600000000.);
  }
 }
}

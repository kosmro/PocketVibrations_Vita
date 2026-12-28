// A sprite includes its background. No pixel reads from Vita display memory.
// Each framebuffer remembers its own 96 cells, including fractional lamps.
namespace LED {
constexpr Color background=rgb(7,11,18);
constexpr int W=64,shades=16;
struct Atlas {
 alignas(64) Color pixels[2][3][shades+1][62][W];
 Atlas(){
  for(int big=0;big<2;big++){
   int h=big?62:36;
   float scale=big?1.18f:1.f;
   for(int y=0;y<h;y++)for(int x=0;x<W;x++){
    float dx=fabsf(x-31.5f)/scale,dy=fabsf(y-(h-1)*.5f)/scale;
    float a=max(0.f,dx-6.f),b=max(0.f,dy-1.f),d=a*a+b*b;
    float core=clamp(3.75f-sqrtf(d),0.f,1.f);
    float glow=.60f*expf(-d/44.f)+.36f*expf(-(dx*dx+dy*dy)/340.f);
    // Fade the diffuse halo into the dark background at each tile edge.
    float edge=clamp((1.f-dx*dx/730.f-dy*dy/(big?640.f:315.f))*1.6f,0.f,1.f);
    glow*=edge*edge*(3-2*edge);
    auto lit=[](float r,float g,float b){return rgb(min(255,7+int(r)),min(255,11+int(g)),min(255,18+int(b)));};
    Color bright[]={lit(136*core+6*glow,149*core+171*glow,113*core+238*glow),
      lit(148*core+240*glow,155*core+143*glow,135*core+18*glow),
      lit(164*core+246*glow,103*core+42*glow,102*core+42*glow)};
    Color off[]={rgb(22,49,65),rgb(50,43,33),rgb(51,30,36)};
    for(int k=0;k<3;k++)for(int l=0;l<=shades;l++)
     pixels[big][k][l][y][x]=mix(core>.5f?off[k]:background,bright[k],l*16);
   }
  }
 }
};
struct Page {
 Color *ptr=nullptr;
 bool valid=false,big=false;
 int previous[12][8]{};
};
Page pages[2];
inline Page& page(){
 if(pages[0].ptr==screen)return pages[0];
 if(pages[1].ptr==screen)return pages[1];
 Page& p=pages[pages[0].ptr?1:0];p.ptr=screen;p.valid=false;return p;
}
void invalidate(){page().valid=false;}
void paint(const Levels &m){
 static Atlas atlas;
 auto &cache=page();
 bool clean=cache.valid&&cache.big==full;
 cache.big=full;cache.valid=!timer&&!broken;
 int h=full?62:36,base=full?489:412;
 if(!clean)rect(0,0,960,544,background);
 else if(!full){
  rect(0,0,960,base-7*h-h/2,background);
  rect(0,base+h/2,960,544-base-h/2,background);
 }

 for(int col=0;col<12;col++){
  float level=m.lamps[col],peak=m.peaks[col];
  for(int row=0;row<8;row++){
   float fill=clamp(level-row,0.f,1.f);
   float cap=max(0.f,1.f-fabsf(peak-(row+1.f)));
   int shade=int(.5f+shades*max(fill,cap*.87f));
   int &old=cache.previous[col][row];
   if(clean&&old==shade)continue;
   old=shade;
   int k=row<4?0:row<7?1:2;
   auto &sprite=atlas.pixels[full][k][shade];
   Color *dst=screen+(base-row*h-h/2)*960+32+76*col;
   for(int j=0;j<h;j++,dst+=960)memcpy(dst,sprite[j],W*sizeof(Color));
  }
 }
}
}

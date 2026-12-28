#pragma once
#include "fontmap.h"
#include <hb.h>
#include <hb-ot.h>
#include "vendor/stb_truetype.h"
namespace Text {
struct Face{
 vector<unsigned char> bytes;
 stbtt_fontinfo tt{};
 hb_font_t*font=nullptr;
 unsigned units=0;
 bool start(unsigned id){
  if(font)return true;
  if(!bytes.empty())return false;
#ifdef __vita__
  string path="app0:fonts/";
#else
  string path="fonts/";
#endif
  FILE *f=fopen((path+names[id]).c_str(),"rb");
  if(!f)return false;
  fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);
  if(n<=0||n>25000000){fclose(f);return false;}
  bytes.resize(n);bool ok=fread(bytes.data(),1,n,f)==size_t(n);fclose(f);
  int index=id==1?2:0;
  if(!ok||!stbtt_InitFont(&tt,bytes.data(),stbtt_GetFontOffsetForIndex(bytes.data(),index)))return false;
  auto b=hb_blob_create((const char*)bytes.data(),n,HB_MEMORY_MODE_READONLY,nullptr,nullptr);
  auto face=hb_face_create(b,index);font=hb_font_create(face);hb_ot_font_set_funcs(font);units=hb_face_get_upem(face);
  hb_face_destroy(face);hb_blob_destroy(b);return true;
 }
};
Face faces[sizeof(names)/sizeof(*names)];
int which(unsigned c){
 auto it=lower_bound(begin(lookup),end(lookup),c,[](const Range&r,unsigned u){return r.last<u;});
 return it!=end(lookup)&&it->first<=c?int(it->id):-1;
}
struct Run{int id;hb_script_t script;vector<uint32_t> points;};
struct Mask{int w,h;vector<unsigned char> pixels;};
map<pair<string,int>,Mask> cache;
int missing=0;
Mask raster(const string&txt,int size){
 int em=size==2?33:size==1?20:15,base=size==2?34:size==1?21:16;
 int h=base+em/2;
 Mask m{0,h,vector<unsigned char>(960*h)};
 vector<Run> runs;
 auto u=hb_unicode_funcs_get_default();
 auto buf=hb_buffer_create();hb_buffer_add_utf8(buf,txt.c_str(),txt.size(),0,-1);
 unsigned count=0;auto info=hb_buffer_get_glyph_infos(buf,&count);
 bool rtl=false,first=true;
 for(unsigned k=0;k<count;k++){
  unsigned cp=info[k].codepoint;
  if(cp<32)cp=32;
  auto sc=hb_unicode_script(u,cp);
  int id=which(cp);
  bool neutral=sc==HB_SCRIPT_COMMON||sc==HB_SCRIPT_INHERITED;
  if(!neutral&&first){rtl=hb_script_get_horizontal_direction(sc)==HB_DIRECTION_RTL;first=false;}
  if(neutral&&!runs.empty()&&(cp==32||sc==HB_SCRIPT_INHERITED||cp==0x200d||cp==0x200c)){
   id=runs.back().id;sc=runs.back().script;
  }
  if(id<0){id=0;cp=0x25a1;missing++;}
  if(runs.empty()||id!=runs.back().id||sc!=runs.back().script)runs.push_back({id,sc,{}});
  runs.back().points.push_back(cp);
 }
 if(rtl)reverse(runs.begin(),runs.end());
 float pen=1;
 for(auto&r:runs){
  auto &f=faces[r.id];if(!f.start(r.id)){missing++;continue;}
  float scale=float(em)/f.units;
  hb_buffer_clear_contents(buf);hb_buffer_add_utf32(buf,r.points.data(),r.points.size(),0,-1);
  hb_buffer_guess_segment_properties(buf);hb_shape(f.font,buf,nullptr,0);
  auto g=hb_buffer_get_glyph_infos(buf,&count);auto p=hb_buffer_get_glyph_positions(buf,&count);
  for(unsigned i=0;i<count&&pen<958;i++){
   int w=0,gh=0,l=0,t=0;
   if(!g[i].codepoint)missing++;
   auto bmp=stbtt_GetGlyphBitmap(&f.tt,scale,scale,g[i].codepoint,&w,&gh,&l,&t);
   l+=lroundf(pen+p[i].x_offset*scale);t+=base-lroundf(p[i].y_offset*scale);
   for(int y=0;y<gh;y++)if(y+t>=0&&y+t<h)
    for(int x=0;x<w;x++)if(x+l>=0&&x+l<960){
     auto &v=m.pixels[(x+l)*h+y+t];v=max(v,bmp[y*w+x]);
    }
   stbtt_FreeBitmap(bmp,nullptr);pen+=p[i].x_advance*scale;
  }
 }
 hb_buffer_destroy(buf);m.w=min(960,int(pen+3));m.pixels.resize(m.w*h);m.pixels.shrink_to_fit();return m;
}
void paint(int x,int y,const string&txt,Color c,int size,int width){
 if(cache.size()>=192)cache.clear();
 auto key=make_pair(txt,size);auto &m=cache[key];
 if(!m.w)m=raster(txt,size);
 for(int i=0;i<min({m.w,960-x,width});i++)for(int j=0;j<m.h&&j+y<544;j++){
  int a=m.pixels[i*m.h+j];if(!a)continue;
  auto &p=screen[(y+j)*960+x+i];p=mix(p,c,a);
 }
}
}

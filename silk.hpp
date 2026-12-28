// Render each ribbon as a continuous shaded surface between smooth
// floating-point contours. All compositing is done in cached memory.
namespace Silk {
struct Basis{
 float s,c,a,b,p,q;
};
struct Table{
 Basis v[960];
 Table(){
  for(int x=0;x<960;x++){
   float t=x*.0067f;
   v[x]={sinf(t),cosf(t),sinf(1.73f*t),cosf(1.73f*t),sinf(t*3),cosf(t*3)};
  }
 }
};
void paint(const Levels& m){
 static Table table;
 int cy=full?272:224;
 float scale=full?1.85f:1.f;
 float amp=(8+31*m.energy+24*m.bass+9*m.attack)*scale;
 float second=(5+19*m.energy)*scale;
 float height=(15+23*m.bass)*scale;
 float filtered[50]{};
 for(int k=0;k<48;k++)
  filtered[k+1]=.5f*m.bars[k]+.25f*(m.bars[max(0,k-1)]+m.bars[min(47,k+1)]);
 filtered[0]=filtered[1];filtered[49]=filtered[48];
 Basis coeff[4];float lift[4];
 for(int j=0;j<4;j++){
  float q=j/3.f,t=m.phase+q*1.8f,u=-m.phase*.65f-q*2.7f;
  coeff[j]={amp*cosf(t),amp*sinf(t),-second*sinf(u),second*cosf(u),scale*10*cosf(q),scale*10*sinf(q)};
  lift[j]=cy+(q-.5f)*height;
 }
 // 32-column strips keep the working set local and the display writes sequential.
 alignas(64) static Color tile[544][32];
 const int top=full?0:76,bot=full?544:356;
 for(int left=0;left<960;left+=32){
  int low=bot,high=top;

  for(int x=left;x<left+32;x++){
   float f=x*(47.f/959);int n=min(int(f),46);f-=n;
   float a=filtered[n+1],b=filtered[n+2];
   float d=.5f*(b-filtered[n]),e=.5f*(filtered[n+3]-a);
   float strength=a+f*(d+f*(3*(b-a)-2*d-e+f*(2*(a-b)+d+e)));
   const auto& v=table.v[x];float y[4];
   for(int j=0;j<4;j++){
    auto &c=coeff[j];
    y[j]=lift[j]+v.s*c.s+v.c*c.c+v.a*c.a+v.b*c.b+strength*(v.p*c.p+v.q*c.q);
   }
   int start=max(top,int(*min_element(y,y+4))-3),end=min(bot,int(*max_element(y,y+4))+5);
   // Initialise only newly exposed rows of this strip.
   if(low==bot){low=start;high=start;}
   for(int row=start;row<low;row++)fill_n(tile[row],32,backdrop(row));
   for(int row=high;row<end;row++)fill_n(tile[row],32,backdrop(row));
   low=min(low,start);high=max(high,end);
   int k=x-left;

   Color tint=hue(x);
   for(int j=0;j<3;j++){
    float l=y[j],r=y[j+1],bottom=min(l,r),upper=max(l,r);
    float inv=1.f/max(1.f,upper-bottom);
    int alpha=50+int(45*strength+35*m.attack);
    for(int row=max(top,int(bottom)+1);row<min(bot,int(upper)+1);row++){
     float t=(row-bottom)*inv;
     int opacity=int(alpha*(.40f+2.4f*(t-.5f)*(t-.5f)));
     tile[row][k]=mix(tile[row][k],tint,opacity);
    }
   }
   // Fractional coverage and a soft falloff eliminate integer stair steps.
   for(int j=0;j<4;j++){
    int center=int(y[j]);
    for(int row=max(top,center-2);row<min(bot,center+4);row++){
     float distance=fabsf(row-y[j]);
     float gain=max(0.f,1.f-distance*.42f);
     int coverage=int((j==0||j==3?225:155)*gain*gain);
     tile[row][k]=mix(tile[row][k],tint,coverage);
    }
   }
  }
  for(int row=low;row<high;row++)memcpy(screen+row*960+left,tile[row],32*sizeof(Color));
 }
}
}

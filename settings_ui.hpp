string db(int v){return (v>0?"+":"")+to_string(v);}
void centre(int cx,int y,const string &s,Color c){
 int w=0;for(unsigned char ch:s)w+=glyphs[ch-32].width-1;
 label(cx-w/2,y,s,c);
}
void settingsScreen(){
 const auto &q=prefs.eq;
 auto g=q.gains();
 if(editing){
  label(42,132,"Equaliser",white,1);
  label(204,136,EQ::names[q.preset],mint);
  label(755,136,q.on?"ACTIVE":"BYPASSED",q.on?mint:muted);
  for(int i=0;i<=EQ::N;i++){
   int x=84+79*i;bool focus=i==slider;
   int value=i?g[i-1]:q.pre;
   if(focus)rect(x-32,174,64,256,mix(theme().mid,mint,35));
   centre(x,181,db(value),focus?mint:white);
   rect(x-2,219,4,168,lineC);
   int y=303-7*value;
   rect(x-2,min(303,y),4,abs(y-303),mint);
   for(int t=-2;t<=2;t++)rect(x-10,303+42*t,20,1,t?lineC:muted);
   rect(x-13,y-4,26,9,focus?mint:white);
   centre(x,402,i?EQ::labels[i-1]:"Pre",focus?mint:muted);
  }
  label(45,450,slider?string(EQ::labels[slider-1])+" Hz    /    "+db(g[slider-1])+" dB":"Preamp    /    "+db(q.pre)+" dB",mint);
  label(622,450,saveError?"Save failed":"Adjustments save automatically",saveError?pink:muted);
  hint(52,'h',"Band");hint(170,'v',"Gain");hint(285,'b',"Preset");hint(468,'s',q.on?"Bypass":"Enable");hint(634,'t',"Reset");hint(806,'o',"Done");
 }else{
  for(int i=0;i<2;i++){
   int y=144+i*127;
   rect(40,y,880,107,mix(theme().mid,mint,i==settingsRow?31:5));
   if(i==settingsRow)rect(40,y,4,107,mint);
   label(68,y+18,i?"Equaliser":"Theme",i==settingsRow?mint:white,1);
   label(68,y+57,i?(string(EQ::names[q.preset])+"   /   "+(q.on?"Enabled":"Bypassed")):theme().name,white);
   if(!i){
    for(int k=0;k<themes;k++){
     int x=520+92*k;
     if(prefs.theme==k)rect(x-3,y+24,80,57,white);
     rect(x,y+27,74,51,palettes[k].base);
     for(int j=0;j<5;j++){
      int h=10+(j*13+9)%24;
      rect(x+12+11*j,y+53-h/2,6,h,mix(palettes[k].accent,palettes[k].end,j*64));
     }
    }
   }else{
    for(int j=0;j<10;j++){
     int x=537+j*36;
     rect(x,y+24,3,60,lineC);
     rect(x-9,y+51-2*g[j],20,6,q.on?mint:muted);
    }
   }
  }
  label(44,415,saveError?"Settings could not be saved":settingsRow?"Adjust ten frequency bands and preamp while listening.":"Choose a colour theme for the library and player.",muted);
  hint(52,'v',"Select");hint(207,'x',settingsRow?"Edit EQ":"Next theme");hint(425,'s',q.on?"Bypass EQ":"Enable EQ");hint(660,'h',"Tabs");hint(810,'o',"Back");
 }
}

void testEQ(){
 EQ::Processor dsp;EQ::Config config;
 int16_t a[2048],original[2048];
 for(int i=0;i<2048;i++)a[i]=original[i]=(i*319)%65536-32768;
 dsp.apply(a,1024,config);assert(!memcmp(a,original,sizeof a));
 config.on=true;dsp.reset();dsp.apply(a,1024,config);assert(!memcmp(a,original,sizeof a));
 for(int band=0;band<EQ::N;band++)for(int delta:{-6,6}){
  config.custom={};config.custom[band]=delta;dsp.reset();
  double in=0,out=0;
  for(int block=0;block<30;block++){
   for(int i=0;i<1024;i++){
    a[i*2]=round(2000*sin(6.283185307179586*EQ::hz[band]*(1024*block+i)/48000));a[i*2+1]=0;
    if(block>=15)in+=double(a[i*2])*a[i*2];
   }
   dsp.apply(a,1024,config);
   for(int i=0;i<1024;i++){
    assert(!a[i*2+1]);if(block>=15)out+=double(a[i*2])*a[i*2];
   }
  }
  double db=10*log10(out/in);printf("%g Hz  %+.2f dB\n",EQ::hz[band],db);assert(fabs(db-delta)<.18);
 }
 config.custom.fill(12);config.pre=12;
 for(int i=0;i<20;i++){memcpy(a,original,sizeof a);dsp.apply(a,1024,config);for(auto s:a)assert(abs(int(s))<=32767);}
 prefs={};slider=5;adjust(1);choosePreset(1);choosePreset(-1);assert(prefs.eq.custom[4]==1);
 prefs.theme=2;flushPrefs();assert(!saveError);prefs={};loadPreferences();assert(prefs.theme==2&&prefs.eq.on&&prefs.eq.custom[4]==1);
 prefs={};publishEQ();
 puts("EQ gains, bypass, flat, channel isolation, overload and settings round trip passed");
}

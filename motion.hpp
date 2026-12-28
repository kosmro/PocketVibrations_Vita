// Silent preview generated entirely from a repeatable, non-musical test signal.
void preview(){
 FILE *f=popen("ffmpeg -v error -y -f rawvideo -pixel_format rgba -video_size 960x544 -framerate 60 -i - -an -c:v libx264 -crf 17 -pix_fmt yuv420p -movflags +faststart preview.mp4","w");
 assert(f);AudioMeter meter;int block=0;
 int bins[]={1,2,4,6,11,16,28,44,73,112,185,310};
 for(int frame=0;frame<720;frame++){
  visual=(frame/360)*2;
  while(block*1024<=frame*800){
   float t=block*1024.f/48000;
   float weights[12];
   for(int j=0;j<12;j++){
    float pulse=expf(-fmodf(t+.015f*(j%4),.5f)*10.f);
    weights[j]=(.003f+.055f*pulse)*(.15f+.85f*powf(sinf(4.f*t-j*.51f),2.f));
    if(j==int(t*4)%12)weights[j]+=.175f*expf(-fmodf(t,.25f)*9);
   }
   for(int i=0;i<1024;i++){
    float sample=0;
    for(int b=0;b<12;b++)sample+=weights[b]*sinf(6.2831853f*i*bins[b]/1024+.7f*b*b);
    view.pcm[i*2]=view.pcm[i*2+1]=int16_t(clamp(sample,-1.f,1.f)*32767);
   }
   meter.process(view.pcm);view.meters=meter.out;view.elapsed=87+t;block++;
  }
  draw();fwrite(screen,4,960*544,f);
 }
 assert(pclose(f)==0);
}

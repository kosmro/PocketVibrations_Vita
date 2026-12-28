void icon(int x,int y,char code){
 Color c=code=='x'?rgb(106,187,255):code=='o'?rgb(255,111,125):code=='t'?mint:pink;
 if(code=='x'){stroke(x-7,y-7,x+7,y+7,c,3);stroke(x-7,y+7,x+7,y-7,c,3);}
 if(code=='o'){dot(x,y,10,c);dot(x,y,7,rgb(10,17,37));}
 if(code=='s'){rect(x-9,y-9,19,19,c);rect(x-6,y-6,13,13,rgb(10,17,37));}
 if(code=='t'){stroke(x,y-10,x-10,y+7,c,2);stroke(x,y-10,x+10,y+7,c,2);rect(x-10,y+7,22,2,c);}
 if(code=='h'||code=='v'){
  for(int i=0;i<6;i++)for(int d:{-1,1}){
   if(code=='h')rect(x+d*(10-i),y-i,2,1+2*i,white);
   else rect(x-i,y+d*(10-i),1+2*i,2,white);
  }
 }
 if(code=='b'||code=='a'){
  for(int i=0;i<(code=='b'?2:1);i++){
   int left=x-11+i*27;rect(left,y-10,23,21,muted);rect(left+1,y-9,21,19,rgb(19,29,52));
   label(left+6,y-11,code=='b'?(i?"R":"L"):"S",white);
  }
 }
}
void hint(int x,char code,string text){
 if(circleConfirm){if(code=='x')code='o';else if(code=='o')code='x';}
 icon(x,516,code);label(x+(code=='b'?46:19),505,text);
}
void menu(){
 rect(132,86,696,390,rgb(7,14,32));rect(132,86,696,3,mint);
 if(modal==1){
  label(164,110,"Queue & playlists",white,1);
  label(164,149,title(pending),muted,0,600);
  int first=max(0,choice-5);
  for(int i=first;i<min(first+6,int(options.size()));i++){
   int y=186+(i-first)*44;
   if(i==choice)rect(154,y,650,42,rgb(35,62,94));
   label(172,y+6,options[i],i==choice?mint:white,1,456);
   if(i>=2)label(645,y+10,contains(playlists[options[i]],pending)?"Remove":"Add",muted);
  }
 }else{
  label(168,112,"New playlist",white,1);label(168,156,draft+"_",mint,1,605);
  for(int i=0;i<40;i++){
   int x=171+(i%10)*62,y=217+(i/10)*56;
   rect(x,y,52,45,letter==i?mint:lineC);
   label(x+16,y+8,i==36?"_":keys.substr(i,1),letter==i?lineC:white,1);
  }
 }
}
void selectKey(int x,int y,string action){
 rect(x,y+2,76,19,muted);rect(x+1,y+3,74,17,rgb(14,24,48));
 label(x+8,y,"SELECT",white);label(x+86,y,action,muted);
}

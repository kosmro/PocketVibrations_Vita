struct Wake {
 bool covered=false,waitRelease=false;
 unsigned startAge=0,wakeAge=0;
 void reset(){
  startAge=wakeAge=0;waitRelease=true;covered=false;
 }
 bool observe(bool valid,bool overlay,bool resumed){
  bool returned=resumed||(valid&&covered&&!overlay);
  if(returned)reset();
  if(valid)covered=overlay;
  return returned;
 }
};

#include <strings.h>
map<string,List> artists,albums,playlists;
string artist,playingList;
bool starsView=false,sourceStars=false,artistAll=false;
map<string,map<string,List>> byArtist;
int groupRow=0,artistRow=0;

int sourceTab=0;
int modal=0,choice=0,letter=0;
string pending,draft;
const string keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_+";
List options;
bool directoryView(){return tab<=Playlists&&folder.empty();}
bool inArtist(){return tab==Artists&&!artist.empty();}
bool albumOrder(const string&l,const string&r){
 const auto &a=tags.at(l),&b=tags.at(r);
 int d=max(1,atoi(a.disc.c_str())),e=max(1,atoi(b.disc.c_str()));
 if(d!=e)return d<e;
 int m=atoi(a.number.c_str()),n=atoi(b.number.c_str());
 if(!m)m=atoi(leaf(l).c_str());
 if(!n)n=atoi(leaf(r).c_str());
 if(m!=n)return m&&(!n||m<n);
 return l<r;
}
void indexTags(){
 artists.clear();albums.clear();byArtist.clear();
 for(auto &p:all){
  readTags(p);auto &t=tags[p];
  string a=t.artist.empty()?leaf(parent(parent(p))):t.artist;
  string b=t.album.empty()?leaf(parent(p)):t.album;
  if(a.empty()||a=="Music"||a=="ux0:music"||a=="PocketVibrations")a="Unknown artist";
  if(b.empty()||b=="Music"||b=="ux0:music")b="Unknown album";
  byArtist[a][b].push_back(p);
  albums[b+"  /  "+(t.albumArtist.empty()?a:t.albumArtist)].push_back(p);
 }
 for(auto &group:albums)sort(group.second.begin(),group.second.end(),albumOrder);
 for(auto &musician:byArtist){
  auto &list=artists[musician.first];
  for(auto &album:musician.second){
   auto &v=album.second;sort(v.begin(),v.end(),albumOrder);list.insert(list.end(),v.begin(),v.end());
  }
 }
}
void loadLists(){
 playlists.clear();string dir=home+"Playlists";mkdir(dir.c_str(),0777);
 if(auto d=opendir(dir.c_str())){
  while(auto ent=readdir(d)){
   string name=ent->d_name;
   if(name.size()<5||name.front()=='.'||ext(name)!="M3U")continue;
   string key=name.substr(0,name.size()-4);
   if(!playlists.count(key))restore("Playlists/"+name,playlists[key]);
  }
  closedir(d);
 }
}
map<string,List>& grouping(){
 if(tab==Artists)return inArtist()?byArtist.at(artist):artists;
 return tab==Albums?albums:playlists;
}
void refresh(){
 rows.clear();
 if(tab==Settings){cursor=0;return;}
 if(tab==Tracks)rows=all;
 else if(tab==Queue)rows=queueList;
 else if(directoryView()){
  if(inArtist())rows.push_back("All");
  if(tab==Playlists)rows.push_back("Favourites");
  for(auto &it:grouping())rows.push_back(it.first);
  if(tab==Playlists)rows.push_back("+ New playlist");
 }else if(starsView)rows=faves;
 else if(artistAll)rows=artists.at(artist);
 else if(grouping().count(folder))rows=grouping().at(folder);
 cursor=max(0,min(cursor,int(rows.size())-1));
}
void changeTab(int dest){
 tab=dest;artist.clear();folder.clear();starsView=artistAll=false;cursor=0;refresh();
}
void newList();
void enterGroup(){
 if(tab==Playlists&&cursor==int(rows.size())-1){pending.clear();newList();return;}
 if(tab==Artists&&!inArtist()){
  artistRow=cursor;artist=rows[cursor];
 }else{
  groupRow=cursor;starsView=tab==Playlists&&cursor==0;artistAll=inArtist()&&cursor==0;
  folder=rows[cursor];
 }
 cursor=0;refresh();
}
void backGroup(){
 if(!folder.empty()){
  folder.clear();starsView=artistAll=false;cursor=groupRow;
 }else {artist.clear();cursor=artistRow;}
 refresh();
}
string countLabel(int i){
 const string &p=rows[i];
 if(tab==Playlists&&i==int(rows.size())-1)return "";
 size_t n=inArtist()&&i==0?artists.at(artist).size():tab==Playlists&&i==0?faves.size():grouping().at(p).size();
 return to_string(n)+(n==1?" track":" tracks");
}
string trail(){
 if(!artist.empty())return artist+(folder.empty()?"":"  /  "+folder);
 if(!folder.empty())return folder;
 return to_string(rows.empty()?0:cursor+1)+"  /  "+to_string(rows.size());
}
void editList(string name,string p){
 List &v=playlists[name];
 if(!p.empty()){
  auto it=find(v.begin(),v.end(),p);
  if(it==v.end()){v.push_back(p);notice("Added to "+name);}
  else {v.erase(it);notice("Removed from "+name);}
 }else notice("Created "+name);
 save("Playlists/"+name+".m3u",v);
 if(sourceTab==Playlists&&!sourceStars&&playingList==name)order=v;
 modal=0;pending.clear();refresh();
}
void newList(){modal=2;draft="";letter=0;}
void finishList(){
 while(!draft.empty()&&draft.back()==' ')draft.pop_back();
 if(draft.empty()||draft=="+ New playlist"){notice("Choose a name");return;}
 for(auto &k:playlists)if(!strcasecmp(k.first.c_str(),draft.c_str())){notice("Name already used");return;}
 editList(draft,pending);
}
void openMenu(){
 if(rows.empty()||directoryView())return;
 pending=rows[cursor];options={contains(queueList,pending)?"Remove from queue":"Add to queue","+ New playlist"};
 for(auto &k:playlists)options.push_back(k.first);
 modal=1;choice=0;
}
void rescan(){
 tags.clear();all.clear();
 scan(home+"Music",all);scan("ux0:music",all);sort(all.begin(),all.end());
 restore("stars.m3u",faves);restore("queue.m3u",queueList);loadLists();indexTags();changeTab(tab);
}

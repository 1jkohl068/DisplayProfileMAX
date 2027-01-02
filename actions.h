#pragma once
#include "profiles.h"
#include "conditional.h"
#include <cstdint>
#include <functional>
struct Preferences {
 profileRules::Rules rules;
 bool steam=false,toggle=true,confirm=true,tray=true,puck=false,wall=false;
 S connected,disconnected,engine;
 bool stabilize=false,logging=true,dark=true,overrideDisplays=false,shutdownDisplays=false;
};
inline void putPrefs(wostream& out,const Preferences &v){
 if(!v.rules.empty()){out<<L"Safety6 ";profileRules::write(out,v.rules);}
 else out<<L"Safety3 ";
 out<<v.overrideDisplays<<' '<<v.shutdownDisplays<<' '<<v.dark<<' '<<v.stabilize<<' '<<v.logging<<' '<<v.steam<<' '<<v.toggle<<' '<<v.confirm<<' '<<v.tray<<' '<<v.puck<<' '<<v.wall
    <<' '<<quoted(v.connected)<<' '<<quoted(v.disconnected)<<' '<<quoted(v.engine)<<'\n';
}
inline bool getPrefs(wistream& in,Preferences &v){
 v=Preferences{};v.dark=false;
 in>>ws;
 if(in.peek()==L'S'){
   S tag;if(!(in>>tag))return false;
   if(tag==L"Safety4"||tag==L"Safety5"||tag==L"Safety6"){if(!profileRules::read(in,v.rules,tag.back()-L'0'))return false;tag=L"Safety3";}
   if(tag==L"Safety3"&&!(in>>v.overrideDisplays>>v.shutdownDisplays))return false;
   if(tag==L"Safety2"||tag==L"Safety3"){if(!(in>>v.dark))return false;}
   else if(tag!=L"Safety1")return false;
   if(!(in>>v.stabilize>>v.logging))return false;
 }
 return (in>>v.steam>>v.toggle>>v.confirm>>v.tray>>v.puck>>v.wall
    >>quoted(v.connected)>>quoted(v.disconnected)>>quoted(v.engine))&&clean(v.connected)&&clean(v.disconnected)&&clean(v.engine);
}
inline int named(const Profiles&v,const S&name){
 for(size_t i=0;i<v.size();i++)if(v[i].name==name)return int(i);
 return -1;
}
inline void reconcileRules(profileRules::Rules& rules,const Profiles& previous,const Profiles& next,bool clear){
 if(clear){rules.clear();return;}
 for(auto&r:rules){
  if(r.name.empty())r.name=r.profile;
  int at=named(previous,r.profile);
  if(at>=0&&previous.size()==next.size()&&named(next,r.profile)<0)r.profile=next[at].name;
 }
 rules.erase(remove_if(rules.begin(),rules.end(),[&](auto&r){return named(next,r.profile)<0;}),rules.end());
}
inline Profile withDefaultScreens(Profile p,int index,const vector<Screen>&before){
 if(p.restores(index)&&!before.empty()){p.screens=before;p.displayChoice=-1;}
 return p;
}
inline int keyboardTarget(int requested,int active,bool applied,bool toggle){
 return toggle&&applied&&requested==active?0:requested;
}
inline const Option* optionOf(const Profile&p,int kind,const S&key=L""){
 for(auto&o:p.options)if(o.kind==kind&&(key.empty()||key==o.target))return &o;
 return nullptr;
}
inline void removeOption(Profile&p,int kind,const S&key=L""){
 auto &v=p.options;
 v.erase(remove_if(v.begin(),v.end(),[&](auto&o){return o.kind==kind&&(key.empty()||key==o.target);}),v.end());
}
struct Action {
 int kind;
 S id,label;
 int index=-1;
};
inline vector<Action> actionList(const Profile&p){
 vector<Action> out;
 auto add=[&](int k,S text,S id=L"",int i=-1){
   out.push_back({k,to_wstring(k)+L"/"+id,text,i});
 };
 if(!p.screens.empty()||uses(p,ModeOverride))add(Displays,L"Apply display layout and modes");
 if(!p.bt.empty())add(Bluetooth,L"Connect "+p.btName);
 if(!p.audio.empty())add(Sound,L"Switch to "+p.audioName);
 for(int i=0;i<int(p.rules.size());i++){
   auto&r=p.rules[i];
   add(Apps,S(appLabel(r.action))+L" "+r.file.substr(r.file.find_last_of(L'\\')+1),r.file,i);
 }
 if(p.steam)add(Steam,L"Steam and Big Picture");
 for(int group=0;group<3;group++)for(int i=0;i<int(p.options.size());i++){
   auto&o=p.options[i];
   int k=o.kind;
   if(k==ModeOverride||k==Trigger||k==Controller||k==Schedule||k==Cycle||k==Deck||k==DisplayEvent||k==Delay||k==Condition)continue;
   if(group!=(k==Chain?2:k==Temporary?1:0))continue;
   add(k,describe(o),k==Wallpaper?to_wstring(o.n[0])+L"/"+(o.n[2]?o.data:to_wstring(o.n[1])):k==Streaming?S():o.target,i);
 }
 return out;
}
inline void pruneRules(Profile&p){
 set<S> ids;for(auto&a:actionList(p))ids.insert(a.id);
 auto&v=p.options;
 v.erase(remove_if(v.begin(),v.end(),[&](auto&o){return (o.kind==Delay||o.kind==Condition)&&!ids.count(o.target);}),v.end());
}
inline bool validChains(const Profiles&v){
 vector<int> size(v.size());
 function<int(int)> visit=[&](int i)->int{
   if(i<0||size[i]<0)return -1;
   if(size[i])return size[i];
   size[i]=-1;int n=1;
   for(auto&o:v[i].options)if(o.kind==Chain){
     int step=visit(named(v,o.target));
     if(step<0||n+step>64)return -1;
     n+=step;
   }
   return size[i]=n;
 };
 for(int i=0;i<int(v.size());i++)if(visit(i)<0)return false;
 return true;
}
inline void renameChains(Profiles&v,const S&before,const S&after){
 for(auto&p:v)for(auto&o:p.options){
   if(o.kind==Chain&&o.target==before)o.target=o.label=after;
   if((o.kind==Delay||o.kind==Condition)&&o.target==to_wstring(Chain)+L"/"+before)
     o.target=to_wstring(Chain)+L"/"+after;
 }
}
inline Profile duplicateProfile(const Profiles&all,int i){
 auto p=all.at(i);p.key=0;
 for(int k:{Trigger,Controller,Schedule,DisplayEvent})removeOption(p,k);
 for(int n=1;;n++){
   auto suffix=n==1?S(L" copy"):L" copy "+to_wstring(n);
   p.name=all[i].name.substr(0,40-suffix.size())+suffix;
   if(named(all,p.name)<0)return p;
 }
}
struct Backup{
 Preferences prefs;
 SystemKeys keys=defaultKeys;
 Order order=defaultOrder();
 bool startup=false;
 Profiles profiles;
};
inline S backupText(const Backup&b){
 wostringstream out;out<<L"DPMBackup1 "<<b.startup<<' ';putPrefs(out,b.prefs);
 for(int k:b.keys)out<<k<<' ';
 for(int k:b.order)out<<k<<' ';
 return out.str()+serialize(b.profiles);
}
inline bool parseBackup(const S&s,Backup&b){
 wistringstream in(s);S tag;
 if(!(in>>tag>>b.startup)||tag!=L"DPMBackup1"||!getPrefs(in,b.prefs))return false;
 for(auto &k:b.keys)if(!(in>>k)||!validChord(k))return false;
 for(auto &k:b.order){
   in>>ws;
   if(&k==&b.order.back()&&in.peek()==L'D')k=-Taskbar;
   else if(!(in>>k))return false;
 }
 if(!b.keys[0]||!validOrder(b.order)||!in.good())return false;
 if(s.size()-size_t(in.tellg())>9000000)return false;
 b.profiles=parse(s.substr(size_t(in.tellg())));
 for(auto&r:b.prefs.rules)if(named(b.profiles,r.profile)<0)return false;
 Bindings bindings;
 return !b.profiles.empty()&&validChains(b.profiles)&&triggerConflict(b.profiles).empty()&&!buildBindings(b.profiles,b.keys,bindings);
}
// The first live reports from a receiver after a core restart describe
// existing state. Learn them without inventing a connect event.
struct PuckEdges {
 bool connected=false;
 uint64_t learnUntil=0;
 void start(uint64_t now){connected=false;learnUntil=now+3000;}
 bool observe(bool online,uint64_t now){
   if(now<learnUntil){connected=online;return false;}
   return online!=connected;
 }
 bool commit(bool online){
   if(online==connected)return false;
   connected=online;return true;
 }
};
inline int puckReport(unsigned id,unsigned value){
 if(id==0x79)return value==1?0:value==2?1:-1;
 return id==0x42||id==0x45?1:-1;
}

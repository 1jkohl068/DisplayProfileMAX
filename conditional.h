#pragma once
#include "profiles.h"
namespace profileRules {
enum Kind { Running,Stopped,At,Between,Connected,Disconnected,Pad,NoPad,Weekday,Weekend,AC,Battery,ScreenOn,ScreenOff,Day,Focused,Fullscreen,Idle,ChargeBelow,DisplayCount,Speakers,Microphone,Charging,Count };
inline constexpr const wchar_t* names[]={L"App is running",L"App is closed",L"At time",L"Time is between",L"Bluetooth connected",L"Bluetooth disconnected",L"Xbox / XInput connected",L"No XInput controllers",L"Weekday",L"Weekend",L"On AC power",L"On battery",L"Display active",L"Display inactive",L"Day of week",L"App in foreground",L"Full-screen window",L"PC idle for",L"Battery below",L"Active display count",L"Default output",L"Default microphone",L"Battery charging"};
static_assert(sizeof(names)/sizeof(*names)==Count);
inline bool appKind(int k){return k<=Stopped||k==Focused;}
inline bool deviceKind(int k){return k==Connected||k==Disconnected||k==ScreenOn||k==ScreenOff||k==Speakers||k==Microphone;}
inline int limit(int k){return k==Idle?720:k==DisplayCount?32:k==ChargeBelow?100:0;}
struct Term{
 int kind=Running;
 S id,label;
 int a=0,b=0;
 bool either=false;
};
struct Rule{
 S profile;
 bool enabled=true;
 vector<Term> terms;
 bool restore=false,startup=false,onlyDefault=false;
 int duration=0,cooldown=4,priority=5;
 S name{};
};
using Rules=vector<Rule>;
inline S titleOf(const Rule&r){return r.name.empty()?r.profile:r.name;}
inline S encoded(const Rules&);
inline bool validRule(const Rule&r){
 if(!clean(r.name)||r.name.size()>48||(!r.name.empty()&&r.name.find_first_not_of(L" ")==S::npos))return false;
 if(!clean(r.profile)||r.profile.empty()||r.profile.size()>40||r.terms.empty()||r.terms.size()>32||r.terms.front().either)return false;
 if(r.duration<0||r.duration>3600||r.cooldown<0||r.cooldown>86400||r.priority<1||r.priority>10)return false;
 for(auto&t:r.terms){
  if(limit(t.kind)&&(t.a<1||t.a>limit(t.kind)))return false;
  if(t.kind<0||t.kind>=Count||!clean(t.id)||!clean(t.label))return false;
  if((appKind(t.kind)||deviceKind(t.kind))&&t.id.empty())return false;
  if(t.a<0||t.a>=1440||t.b<0||t.b>=1440||(t.kind==Between&&t.a==t.b)||(t.kind==Day&&t.a>6))return false;
 }
 return true;
}
inline void write(wostream&out,const Rules&rules){
 out<<rules.size()<<' ';
 for(auto&r:rules){
  out<<quoted(titleOf(r))<<' '<<quoted(r.profile)<<' '<<r.enabled<<' '<<r.restore<<' '<<r.startup<<' '<<r.onlyDefault<<' '<<r.duration<<' '<<r.cooldown<<' '<<r.priority<<' '<<r.terms.size()<<' ';
  for(auto&t:r.terms)out<<t.kind<<' '<<quoted(t.id)<<' '<<quoted(t.label)<<' '<<t.a<<' '<<t.b<<' '<<t.either<<' ';
 }
}
inline bool read(wistream&in,Rules&out,int version=6){
 int n;if(!(in>>n)||n<0||n>64)return false;
 Rules rules(n);set<S> used;
 for(auto&r:rules){
  if(version>=6&&(!(in>>quoted(r.name))||r.name.empty()))return false;
  int m;if(!(in>>quoted(r.profile)>>r.enabled))return false;
  if(version>=5&&!(in>>r.restore>>r.startup>>r.onlyDefault>>r.duration>>r.cooldown>>r.priority))return false;
  if(!(in>>m)||m<=0||m>32)return false;
  r.terms.resize(m);
  for(auto&t:r.terms)if(!(in>>t.kind>>quoted(t.id)>>quoted(t.label)>>t.a>>t.b>>t.either))return false;
  if(!validRule(r)||!used.insert(titleOf(r)).second)return false;
 }
 out=move(rules);return true;
}
inline S encoded(const Rules& list){wostringstream out;write(out,list);return out.str();}
inline void moveTerm(vector<Term>& terms,int from,int slot){
 // AND/OR labels belong to the slots, not to the conditions being moved.
 if(from<0||from>=int(terms.size())||slot<0||slot>int(terms.size()))return;
 int to=slot-(slot>from);
 int step=from<to?1:-1;
 for(int i=from;i!=to;i+=step){
  swap(terms[i].either,terms[i+step].either);
  swap(terms[i],terms[i+step]);
 }
}
inline bool between(int now,int start,int stop){
 return start<stop?now>=start&&now<stop:now>=start||now<stop;
}
// Three values keep an unavailable sensor from acting like a disconnect.
enum Truth {Unknown=-1,No,Yes};
inline Truth truth(bool b){return b?Yes:No;}
template<class Probe> Truth match(const Rule&r,Probe probe){
 if(!r.enabled||r.terms.empty())return No;
 Truth result=No,group=Yes;
 for(auto&t:r.terms){
  if(t.either){if(group==Yes)return Yes;if(group==Unknown)result=Unknown;group=Yes;}
  auto v=probe(t);
  if(v==No)group=No;
  else if(v==Unknown&&group!=No)group=Unknown;
 }
 return group==No?result:group;
}
struct Edge{
 Truth last=Unknown;
 bool accept(Truth now){
  if(now==Unknown)return false;
  bool fire=now==Yes&&last==No;last=now;return fire;
 }
};

// Baseline first. Never count unavailable samples toward continuous time.
struct Gate {
 Edge edge;
 bool waiting=false;
 unsigned long long since=0,until=0;
 bool poll(const Rule&r,Truth value,unsigned long long tick,bool allowed){
  bool rise=edge.accept(value);
  if(!allowed||value==No){waiting=false;return false;}
  if(value==Unknown){if(waiting)since=0;return false;}
  if(rise){waiting=true;since=tick;}
  if(!waiting)return false;
  if(!since)since=tick;
  if(tick-since<1000ULL*r.duration)return false;
  waiting=false;
  return tick>=until;
 }
};
inline bool preferred(int priority,int index,int best,int winner){
 return index>=0&&(winner<0||priority>best||(priority==best&&index<winner));
}
}

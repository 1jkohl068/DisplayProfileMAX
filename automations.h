#pragma once
// Only poll sources used by saved profiles. Apply on edges, never on every poll.
namespace automatic {
using Names=set<S,appswitch::IgnoreCase>;
Names prior;
bool ready=false;
WORD previousButtons[4]{};
unsigned long long lastMinute=0;
int nextCycle(){
  for(int k=1;k<=(int)profiles.size();k++){
    int i=(active+k)%profiles.size();
    if(uses(profiles[i],Cycle))return i;
  }
  return -1;
}
int processEdge(bool init){
  auto scan=processes();
  if(!scan.complete)return -1;
  Names running;
  for(auto &p:scan.paths)running.insert(p.second);
  for(auto&path:prior)if(scan.unreadable.count(leaf(path)))running.insert(path);
  int result=-1;
  if(!init&&ready&&GetTickCount64()>=ignoreAppEdgesUntil)
    for(int i=0;i<(int)profiles.size();i++)for(auto&o:profiles[i].options)if(o.kind==Trigger){
      bool now=running.count(o.target),was=prior.count(o.target);
      if(now!=was&&now==!o.n[0]&&result<0)result=i;
    }
  prior=move(running);ready=true;
  return result;
}
int controllerEdge(bool init){
  int result=-1;
  for(DWORD slot=0;slot<4;slot++){
    XINPUT_STATE state{};
    WORD now=XInputGetState(slot,&state)==ERROR_SUCCESS?state.Gamepad.wButtons:0;
    if(!init && now && now!=previousButtons[slot])
      for(int i=0;i<(int)profiles.size();i++)for(auto&o:profiles[i].options)
        if(o.kind==Controller&&now==o.n[0]&&result<0)result=i;
    previousButtons[slot]=now;
  }
  return result;
}
int scheduleEdge(bool init){
  SYSTEMTIME t;GetLocalTime(&t);
  int minute=t.wHour*60+t.wMinute;
  auto stamp=(((t.wYear*13ULL+t.wMonth)*32+t.wDay)*1440+minute);
  if(stamp==lastMinute)return -1;
  lastMinute=stamp;
  if(!init)for(int i=0;i<(int)profiles.size();i++)
    for(auto&o:profiles[i].options)if(o.kind==Schedule&&minute==o.n[0])return i;
  return -1;
}
void configure(){
  for(int i=90;i<=92;i++)KillTimer(host,i);
  ready=false;prior.clear();
  auto enabled=[](int k){return any_of(profiles.begin(),profiles.end(),[&](auto&p){return uses(p,k);});};
  if(enabled(Trigger)){processEdge(true);SetTimer(host,90,2000,nullptr);}
  if(enabled(Controller)){controllerEdge(true);SetTimer(host,91,90,nullptr);}
  if(enabled(Schedule)){scheduleEdge(true);SetTimer(host,92,10000,nullptr);}
}
void tick(int timer){
  if(busy)return;
  int idx=timer==90?processEdge(false):timer==91?controllerEdge(false):scheduleEdge(false);
  if(idx>=0){
    // Stop rapid launch/close feedback between user-defined rules.
    static ULONGLONG lastAuto=0;
    if(timer==90&&lastAuto&&GetTickCount64()-lastAuto<5000){
      last=L"Suppressed a rapid app-trigger loop. Check automatic switching rules.";
      notify(last);return;
    }
    activate(idx,timer==90?L"app event":timer==91?L"controller shortcut":L"schedule");
    if(timer==90)lastAuto=GetTickCount64();
  }
}
}
int deckIndex(const S&cmd){
 if(cmd.rfind(L"--deck ",0)!=0)return -1;
 auto all=readProfiles();
 for(int i=0;i<(int)all.size();i++)if(uses(all[i],Deck)){
   S name;
   for(auto c:all[i].name){wchar_t buf[8];swprintf(buf,8,L"%04X",(unsigned)c);name+=buf;}
   if(name==cmd.substr(7))return i;
 }
 return -1;
}

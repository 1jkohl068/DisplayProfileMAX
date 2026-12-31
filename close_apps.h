#pragma once
#include <restartmanager.h>
#include <future>
bool waitAction(DWORD ms);
namespace appswitch {
// Pin identity for this one switch. Even an identically named replacement
// must never inherit an earlier process's force-close authorization.
struct ProcessRef {
  Member member;
  HANDLE h;
  explicit ProcessRef(const Member&m):member(m),h(nullptr){
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,m.pid);
    if(!p)return;
    if(matches(p))h=p;else CloseHandle(p);
  }
  ProcessRef(const ProcessRef&)=delete;
  ProcessRef(ProcessRef&&p) noexcept:member(move(p.member)),h(p.h){p.h=nullptr;}
  ~ProcessRef(){if(h)CloseHandle(h);}
  bool matches(HANDLE p)const{
    return allowed(member.file)&&sameInstance(member,{GetProcessId(p),0,creation(p),imagePath(p)})&&safeProcess(p);
  }
  bool alive()const{return h&&WaitForSingleObject(h,0)==WAIT_TIMEOUT;}
  void force(){
    if(!alive())return;
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_TERMINATE,FALSE,member.pid);
    if(!p)safety::log(L"Cannot open termination target pid="+to_wstring(member.pid));
    if(p){
      if(matches(p)&&alive()&&!safety::protectedProcess(member.pid)){
        safety::log(L"Force termination pid="+to_wstring(member.pid));
        if(!TerminateProcess(p,0))safety::log(L"Termination failed error="+to_wstring(GetLastError()));
        else safety::log(L"Termination accepted pid="+to_wstring(member.pid));
      }else safety::log(L"Blocked termination pid="+to_wstring(member.pid));
      CloseHandle(p);
    }
  }
};
struct Session {
  DWORD id=0;
  wchar_t key[CCH_RM_SESSION_KEY+1]{};
  bool ready=RmStartSession(&id,0,key)==ERROR_SUCCESS;
  ~Session(){if(ready)RmEndSession(id);}
};
// Only register explicit, verified user processes. Never register files,
// services or use Windows' automatic force-shutdown flag.
inline bool requestExit(vector<RM_UNIQUE_PROCESS>&roots){
  if(roots.empty())return false;
  Session session;
  if(!session.ready||RmRegisterResources(session.id,0,nullptr,UINT(roots.size()),roots.data(),0,nullptr))return false;
  vector<RM_PROCESS_INFO> affected(roots.size());
  UINT needed=0,count=UINT(affected.size());DWORD reasons=0;
  if(RmGetList(session.id,&needed,&count,affected.data(),&reasons)||reasons||!count)return false;
  for(UINT i=0;i<count;i++){
    auto &entry=affected[i];
    if(safety::protectedProcess(entry.Process.dwProcessId)||entry.ApplicationType==RmService||entry.ApplicationType==RmCritical||entry.ApplicationType==RmExplorer||
       none_of(roots.begin(),roots.end(),[&](auto&r){return r.dwProcessId==entry.Process.dwProcessId&&
         CompareFileTime(&r.ProcessStartTime,&entry.Process.ProcessStartTime)==0;}))return false;
  }
  try{
    for(auto&r:roots){
      if(safety::protectedProcess(r.dwProcessId))return false;
      safety::log(L"Normal exit request pid="+to_wstring(r.dwProcessId));
    }
    auto job=async(std::launch::async,[&](){return RmShutdown(session.id,0,nullptr);});
    auto until=GetTickCount64()+4000;
    bool cancelled=false;
    while(job.wait_for(chrono::milliseconds(0))!=future_status::ready){
      if(!waitAction(50)||GetTickCount64()>=until){
        if(!cancelled){RmCancelCurrentTask(session.id);cancelled=true;}
        Sleep(20);
      }
    }
    DWORD result=job.get();safety::log(L"Normal exit result="+to_wstring(result));
    return result==ERROR_SUCCESS;
  }catch(const system_error&){return false;}
}
inline void closeRule(const Rule&r){
  auto file=r.file;
  safety::log(S(appLabel(r.action))+L" target="+leaf(file));
  if(!allowed(file)){safety::log(L"Protected or shared target skipped");warn(L"Protected or shared application skipped: "+leaf(file));return;}
  vector<Member> candidates;
  auto scan=processes(&candidates);
  if(r.action!=LegacyForce){
    auto client=resolveDiscord(file,discordRoot(),scan);
    if(client.ambiguous){
      safety::log(L"Discord selection ambiguous");
      warn(L"Multiple Discord installations are active. Select the running Discord app again.");return;
    }
    if(!equal(file,client.file)){
      file=client.file;
      safety::log(L"Resolved Discord to a running version in the same installation");
    }
  }
  Group g{file,{},false};
  if(r.action==CloseWindowOnly||r.action==LegacyForce){
    for(auto&m:candidates)if(equal(m.file,file))g.members.push_back(m);
  }else{
    for(auto&group:groupApps(candidates))if(equal(group.file,file)){g=move(group);break;}
  }
  // Phoenix can be a child of the Discord launcher. A matching child
  // never grants permission to close a different parent executable.
  if(g.members.empty()&&discordPath(file,discordRoot()))
    for(auto&m:candidates)if(equal(m.file,file))g.members.push_back(m);
  auto uncertain=[&](const Snapshot&s){return !s.complete||s.unreadable.count(leaf(file));};
  auto running=[&](const Snapshot&s){return any_of(s.paths.begin(),s.paths.end(),[&](auto&x){return equal(file,x.second);});};
  if(g.members.empty()){
    safety::log(L"No verified matching target");
    if(uncertain(scan)||running(scan))warn(L"Cannot verify this app. Select its main entry in Close app: "+leaf(file));
    return;
  }
  auto roots=mainProcesses(g);
  vector<ProcessRef> refs;
  vector<RM_UNIQUE_PROCESS> requests;
  for(auto&m:g.members){
    safety::log(L"Candidate "+leaf(m.file)+L" pid="+to_wstring(m.pid));
    refs.emplace_back(m);
    if(refs.back().alive()&&any_of(roots.begin(),roots.end(),[&](auto&x){return sameInstance(m,x);}))
      requests.push_back({m.pid,{DWORD(m.born),DWORD(m.born>>32)}});
  }
  if(requests.empty()){warn(L"App changed while switching. Recheck "+leaf(file));return;}
  auto alive=[&](){return any_of(refs.begin(),refs.end(),[](auto&x){return x.alive();});};
  auto waitUntilClosed=[&](int ms){
    for(int t=0;t<ms&&alive();t+=100)if(!waitAction(100))return false;
    return true;
  };
  closedApps.insert(file);
  if(r.action!=ForceGroup){
    bool windowOnly=r.action==CloseWindowOnly||r.action==LegacyForce;
    if(windowOnly||!requestExit(requests)){
      if(!waitAction(0))return;
      for(auto&ref:refs)if(ref.alive()&&equal(ref.member.file,file))EnumWindows(closeWindow,ref.member.pid);
    }
    if(!waitUntilClosed(windowOnly?1300:3000))return;
    if(r.action==CloseWindowOnly){
      for(auto&ref:refs)if(ref.alive()&&!EnumWindows([](HWND w,LPARAM pid)->BOOL{
        DWORD id=0; GetWindowThreadProcessId(w,&id);
        return id!=DWORD(pid)||!IsWindowVisible(w);
      },ref.member.pid)){
        warn(leaf(file)+L" still has a window open. Check for a prompt.");break;
      }
      return;
    }
  }
  if(!waitAction(0))return;
  if(forceApproved(r.action)){
    // Stop supervising roots before workers to limit automatic respawns.
    for(auto&root:roots)for(auto&ref:refs)if(sameInstance(ref.member,root))ref.force();
    if(!waitAction(150))return;
    for(auto&ref:refs)if(none_of(roots.begin(),roots.end(),[&](auto&root){return sameInstance(root,ref.member);}))ref.force();
    if(!waitUntilClosed(1200))return;
  }
  if(!waitAction(600))return;
  auto after=processes();
  bool remains=alive()||running(after);
  if(discordPath(file,discordRoot()))for(auto&entry:after.paths)
    if(discordPath(entry.second,discordRoot())&&none_of(scan.paths.begin(),scan.paths.end(),
       [&](auto&old){return equal(old.second,entry.second);}))remains=true;
  for(auto&m:g.members){
    if(!equal(m.file,file)&&any_of(after.paths.begin(),after.paths.end(),[&](auto&x){
      return equal(x.second,m.file)&&none_of(scan.paths.begin(),scan.paths.end(),[&](auto&old){return old.first==x.first;});
    }))remains=true;
  }
  safety::log(L"Still running="+to_wstring(remains)+L" uncertain="+to_wstring(uncertain(after)));
  if(remains)warn(leaf(file)+L" is still running or restarted. Check its tray menu."+
      (r.action==CloseFully?S(L" Enable force fallback in the close rule if needed."):S()));
  else if(uncertain(after))warn(L"Could not confirm full exit of "+leaf(file));
}
}

#pragma once

// Paired with startup-displays.bin. Keep process paths, window handles and
// audio-session identifiers in memory only. Never run paths read from disk.
S initialAudio[2][3];
bool changedAudio[2]{};
GUID initialPower{};
bool havePower=false, changedPower=false;
map<S,bool> initialBluetooth;
set<S> changedBluetooth;
using PanelKey=pair<int,S>;
map<PanelKey,int> panelValues;
set<PanelKey> changedPanels;
set<S,appswitch::IgnoreCase> initialApps;
bool completeApps=false;
set<S,appswitch::IgnoreCase> unknownApps;
struct WindowState {DWORD pid;WINDOWPLACEMENT placement;};
map<HWND,WindowState> initialWindows;
set<HWND> movedWindows;
bool steamInitiallyRunning=false,bigInitiallyOpen=false,steamChanged=false;
bool changedQuiet=false, ranScript=false, ranRgb=false;
int lastSteam=0;

bool steamRunning(){
  auto scan=processes();
  for(auto &[id,path]:scan.paths)if(matchApp(leaf(path),L"steam.exe"))return true;
  return false;
}
bool bigPicture(){
  HWND w=nullptr;
  while((w=FindWindowExW(nullptr,w,nullptr,L"Steam Big Picture Mode"))){
    if(!IsWindowVisible(w))continue;
    DWORD pid;GetWindowThreadProcessId(w,&pid);
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!h)continue;
    S name=leaf(imagePath(h));CloseHandle(h);
    if(matchApp(name,L"steamwebhelper.exe")||matchApp(name,L"steam.exe"))return true;
  }
  return false;
}
bool requestSteam(int action){
  if(action==3){
    auto scan=processes();
    for(auto&[pid,path]:scan.paths)if(matchApp(leaf(path),L"steam.exe")){
      activation::focus(path,scan,{pid});return true;
    }
  }
  if(action==2&&!bigPicture())return true;
  if(action==4&&!steamRunning())return true;
  static const wchar_t *commands[]={L"",L"steam://open/bigpicture",L"steam://close/bigpicture",
    L"steam://open/main",L"steam://exit"};
  if(action<1||action>4||!launchApp(commands[action]))return false;
  steamChanged=true;
  return true;
}
BOOL CALLBACK snapshotWindow(HWND w,LPARAM){
  if(IsWindowVisible(w)&&!GetWindow(w,GW_OWNER)){
    WindowState state{};state.placement.length=sizeof(WINDOWPLACEMENT);
    GetWindowThreadProcessId(w,&state.pid);
    if(GetWindowPlacement(w,&state.placement))initialWindows[w]=state;
  }
  return TRUE;
}
#include "taskbars.h"
void captureFunctions(bool disk=true){
  bars::capture();
  captureDesktop();
  auto endpoints=enumerator();
  for(int f=0;f<2;f++)for(int role=0;role<3;role++){
    ComPtr<IMMDevice> d;
    if(endpoints&&SUCCEEDED(endpoints->GetDefaultAudioEndpoint(EDataFlow(f),ERole(role),&d)))
      initialAudio[f][role]=deviceId(d.Get());
  }
  GUID *g=nullptr;
  if(!PowerGetActiveScheme(nullptr,&g)&&g){initialPower=*g;havePower=true;LocalFree(g);}
  for(auto &d:headsets())initialBluetooth[d.id]=d.state==DEVICE_STATE_ACTIVE;
  for(auto &d:paired())initialBluetooth[to_wstring(d.Address.ullLong)]=d.fConnected;
  auto scan=processes();
  completeApps=scan.complete;unknownApps=scan.unreadable;
  for(auto &[id,path]:scan.paths){
    initialApps.insert(path);
    if(matchApp(leaf(path),L"steam.exe"))steamInitiallyRunning=true;
  }
  bigInitiallyOpen=bigPicture();
  auto ctx=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  EnumWindows(snapshotWindow,0);
  if(ctx)SetThreadDpiAwarenessContext(ctx);
  sessionVolume();
  if(!disk)return;
  for(auto&p:current().paths)for(int kind:{Hdr,Brightness}){
    Option o;o.kind=kind;o.target=identity(p);int value=0;
    if(!o.target.empty()&&panelAction(o,&value))panelValues[{kind,o.target}]=value;
  }
  wostringstream out;
  out<<L"DisplayProfileMAXState1\n";
  for(auto &flow:initialAudio)for(auto &id:flow)out<<quoted(id)<<L'\n';
  wchar_t guid[64]{};if(havePower)StringFromGUID2(initialPower,guid,64);
  out<<guid<<L'\n'<<steamInitiallyRunning<<L' '<<bigInitiallyOpen<<L'\n';
  for(auto &[key,value]:panelValues)out<<key.first<<L' '<<quoted(key.second)<<L' '<<value<<L'\n';
  for(auto &[id,connected]:initialBluetooth)out<<L"BT "<<quoted(id)<<L' '<<connected<<L'\n';
  for(auto &[id,visible]:bars::state.original)out<<L"Taskbar "<<quoted(id)<<L' '<<visible<<L'\n';
  auto text=out.str();
  if(!writeData(dir+L"\\startup-functions.dat",text.data(),DWORD(text.size()*sizeof(wchar_t))))
    warn(L"Startup settings are available only in memory.");
}

// The build must account for each new wizard step in the recovery policy.
enum class Restore {None,Layout,Device,Program,Playback,Client,Window,Panel,
                    Input,Mixer,Plan,ExternalScript,Lighting,Notifications,Desktop};
constexpr Restore recoveryPolicy[]={
 Restore::None,Restore::None,Restore::Layout,Restore::Device,Restore::Program,
 Restore::None,Restore::Playback,Restore::Client,Restore::None,Restore::Window,
 Restore::Panel,Restore::Layout,Restore::Input,Restore::Mixer,Restore::None,
 Restore::Plan,Restore::ExternalScript,Restore::Lighting,Restore::None,
 Restore::Panel,Restore::None,Restore::None,Restore::Notifications,
 Restore::Desktop,Restore::Desktop,Restore::None,Restore::Desktop,Restore::Desktop,
 Restore::Desktop,Restore::None,Restore::None,Restore::None,Restore::None,Restore::Desktop
};
static_assert(sizeof(recoveryPolicy)/sizeof(*recoveryPolicy)==EndFeature,
              "Implement startup capture and reset for the new feature");
void trackSetting(const Option&o){
  switch(recoveryPolicy[o.kind]){
    case Restore::Panel:{
      PanelKey key{o.kind,o.target};
      int old;
      if(!panelValues.count(key)&&panelAction(o,&old))panelValues[key]=old;
      changedPanels.insert(key);break;
    }
    case Restore::Input:changedAudio[1]=true;break;
    case Restore::Plan:changedPower=true;break;
    case Restore::ExternalScript:ranScript=true;break;
    case Restore::Lighting:ranRgb=true;break;
    case Restore::Notifications:changedQuiet=true;break;
    default:break;
  }
}
void restoreApps(){
  for(auto &[path,h]:launched){
    if(initialApps.count(path)||!completeApps||unknownApps.count(leaf(path)))continue;
    if(!h){warn(L"Check "+leaf(path)+L" manually.");continue;}
    if(WaitForSingleObject(h,0)!=WAIT_TIMEOUT)continue;
    DWORD pid=GetProcessId(h);
    safety::log(L"Undo close pid="+to_wstring(pid));
    if(safety::protectedProcess(pid)||!appswitch::allowed(path)||!appswitch::safeProcess(h)||!appswitch::allowed(imagePath(h))||!sameProgram(pid,path)){warn(L"Cannot verify "+leaf(path));continue;}
    EnumWindows(closeWindow,pid);
    if(WaitForSingleObject(h,300)!=WAIT_OBJECT_0)
      warn(L"Check "+leaf(path)+L". Reset never forces apps to quit.");
  }
  for(auto it=launched.begin();it!=launched.end();){
    if(it->second&&WaitForSingleObject(it->second,0)==WAIT_TIMEOUT){++it;continue;}
    if(it->second)CloseHandle(it->second);
    it=launched.erase(it);
  }
  for(auto&path:closedApps)if(initialApps.count(path))openOnce(path,true);
  if(!closedApps.empty())warn(L"Reopening apps cannot restore documents, arguments or unsaved work.");
  closedApps.clear();
  auto ctx=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  for(HWND w:movedWindows){
    auto it=initialWindows.find(w);DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    if(it==initialWindows.end()||!pid||it->second.pid!=pid||
       !SetWindowPlacement(w,&it->second.placement))warn(L"A saved window is no longer available.");
  }
  if(ctx)SetThreadDpiAwarenessContext(ctx);
  movedWindows.clear();
}
void restoreFunctions(){
  bars::restore();
  restoreDesktop();
  set<PanelKey> failedPanels;
  for(auto&key:changedPanels){
    auto it=panelValues.find(key);
    Option o;o.kind=key.first;o.target=key.second;
    if(it!=panelValues.end())o.n[0]=it->second;
    if(it==panelValues.end()||!panelAction(o,nullptr,true)){
      warn(S(title(o.kind))+L" requires manual recovery.");
      failedPanels.insert(key);
    }
  }
  changedPanels.swap(failedPanels);
  if(changedPower&&(!havePower||PowerSetActiveScheme(nullptr,&initialPower)))warn(L"Could not restore power plan.");
  else changedPower=false;
  set<S> failedConnections;
  for(auto&id:changedBluetooth){
    auto it=initialBluetooth.find(id);
    bool ok=it!=initialBluetooth.end();
    if(ok&&!it->second&&id.find_first_not_of(L"0123456789")==S::npos){
      ok=false;
      for(auto&d:paired())if(to_wstring(d.Address.ullLong)==id)ok=!d.fConnected;
    }else if(ok)ok=connectDevice(id,!it->second);
    if(!ok){
      failedConnections.insert(id);
      warn(L"Check Bluetooth connections manually. Classic devices may need to be disconnected in Windows.");
    }
  }
  changedBluetooth.swap(failedConnections);
  ComPtr<Policy> policy;
  if(changedAudio[0]||changedAudio[1]){
    if(FAILED(CoCreateInstance(cls,nullptr,CLSCTX_ALL,iid,(void**)policy.GetAddressOf())))
      warn(L"Could not restore audio defaults.");
    else for(int f=0;f<2;f++)if(changedAudio[f]){
      changedAudio[f]=false;
      for(int role=0;role<3;role++){
      auto&id=initialAudio[f][role];
      if(id.empty()||FAILED(policy->SetDefaultEndpoint(id.c_str(),ERole(role)))){
        changedAudio[f]=true;
        warn(f?L"Microphone unavailable.":L"Audio output unavailable.");
        }
      }
    }
  }
  if(!changedVolume.empty()){
    sessionVolume(nullptr,true);
    if(!changedVolume.empty())warn(L"Some audio sessions ended or could not be restored.");
  }
  if(steamChanged){
    lastSteam=0;
    bool running=steamRunning();
    if(!completeApps||unknownApps.count(L"steam.exe"))warn(L"Check Steam manually.");
    else if(!steamInitiallyRunning){
      if(running&&!requestSteam(4))warn(L"Could not request Steam exit.");
    }else if(!requestSteam(bigInitiallyOpen?1:running?2:3))warn(L"Check Steam and Big Picture.");
    else if(!bigInitiallyOpen&&!running)warn(L"Steam was reopened. Check Big Picture mode.");
    steamChanged=false;
  }
  lastSteam=0;
  restoreApps();
  if(changedQuiet&&(originalQuiet<0||!setQuiet(originalQuiet)))warn(L"Check Do not disturb in Windows.");
  else changedQuiet=false;
  if(ranScript)warn(L"Reset cannot undo external scripts.");
  if(ranRgb)warn(L"Restore the previous lighting preset in OpenRGB.");
  ranScript=ranRgb=false;
}
void rememberWindow(HWND w,DWORD pid){
  if(!initialWindows.count(w))snapshotWindow(w,0);
  if(initialWindows.count(w)&&initialWindows.at(w).pid==pid)movedWindows.insert(w);
}

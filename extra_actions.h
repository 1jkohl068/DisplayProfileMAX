#pragma once
#include <audiopolicy.h>
#include <highlevelmonitorconfigurationapi.h>
#include <uiautomationclient.h>

bool sameProgram(DWORD pid,const S& file){
  HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
  if(!h)return false;
  auto path=imagePath(h);CloseHandle(h);
  return appswitch::equal(path,file);
}
extern set<HWND> movedWindows;
void rememberWindow(HWND w,DWORD pid);
struct PlacementRequest {const Option *rule;bool found=false;};
BOOL CALLBACK moveAppWindow(HWND w,LPARAM arg){
  auto&r=*(PlacementRequest*)arg;
  if(!IsWindowVisible(w)||GetWindow(w,GW_OWNER)||!GetWindowTextLengthW(w))return TRUE;
  DWORD pid;GetWindowThreadProcessId(w,&pid);
  auto&o=*r.rule;
  if(!sameProgram(pid,o.target))return TRUE;
  RECT dest{o.n[0],o.n[1],o.n[0]+o.n[2],o.n[1]+o.n[3]};
  if(!MonitorFromRect(&dest,MONITOR_DEFAULTTONULL))return FALSE;
  rememberWindow(w,pid);
  if(IsZoomed(w)||IsIconic(w))ShowWindowAsync(w,SW_RESTORE);
  r.found=SetWindowPos(w,nullptr,o.n[0],o.n[1],o.n[2],o.n[3],
      SWP_NOACTIVATE|SWP_NOZORDER|SWP_ASYNCWINDOWPOS);
  return FALSE;
}
bool positionWindow(const Option&o){
  PlacementRequest r{&o};
  auto old=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  EnumWindows(moveAppWindow,(LPARAM)&r);
  if(old)SetThreadDpiAwarenessContext(old);
  return r.found;
}
// Match the session instance, never just a recycled process ID.
map<S,float> originalVolume;
set<S> changedVolume;
bool sessionVolume(const Option* rule=nullptr,bool restore=false){
  auto e=enumerator();ComPtr<IMMDeviceCollection> devices;
  if(!e||FAILED(e->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&devices)))return false;
  UINT count=0;devices->GetCount(&count);bool applied=false;
  for(UINT j=0;j<count;j++){
    ComPtr<IMMDevice> d;ComPtr<IAudioSessionManager2> mgr;ComPtr<IAudioSessionEnumerator> sessions;
    if(FAILED(devices->Item(j,&d))||FAILED(d->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,(void**)mgr.GetAddressOf()))||
       FAILED(mgr->GetSessionEnumerator(&sessions)))continue;
    int n=0;sessions->GetCount(&n);
    for(int i=0;i<n;i++){
      ComPtr<IAudioSessionControl> session;ComPtr<IAudioSessionControl2> owner;
      ComPtr<ISimpleAudioVolume> volume;DWORD pid=0;
      if(SUCCEEDED(sessions->GetSession(i,&session))&&SUCCEEDED(session.As(&owner))&&
         SUCCEEDED(owner->GetProcessId(&pid))&&pid&&SUCCEEDED(session.As(&volume))){
        LPWSTR instance=nullptr;
        if(FAILED(owner->GetSessionInstanceIdentifier(&instance))||!instance)continue;
        S id=instance;CoTaskMemFree(instance);
        if(restore){
          if(changedVolume.count(id)&&SUCCEEDED(volume->SetMasterVolume(originalVolume.at(id),nullptr)))
            changedVolume.erase(id);
          continue;
        }
        if(rule&&!sameProgram(pid,rule->target))continue;
        float level=0;
        if(FAILED(volume->GetMasterVolume(&level)))continue;
        originalVolume.emplace(id,level);
        if(rule&&SUCCEEDED(volume->SetMasterVolume(rule->n[0]/100.f,nullptr))){
          changedVolume.insert(id);applied=true;
        }
      }
    }
  }
  return applied;
}
bool panelAction(const Option&o,int *read=nullptr,bool raw=false){
  auto layout=current();
  for(auto&p:layout.paths)if(identity(p)==o.target){
    auto&t=p.targetInfo;
    if(o.kind==Hdr){
      DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO caps{};
      caps.header={DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO,sizeof(caps),t.adapterId,t.id};
      if(DisplayConfigGetDeviceInfo(&caps.header)||!caps.advancedColorSupported||caps.advancedColorForceDisabled)return false;
      if(read){*read=caps.advancedColorEnabled;return true;}
      if(bool(caps.advancedColorEnabled)==bool(o.n[0]))return true;
      DISPLAYCONFIG_SET_ADVANCED_COLOR_STATE request{};
      request.header={DISPLAYCONFIG_DEVICE_INFO_SET_ADVANCED_COLOR_STATE,sizeof(request),t.adapterId,t.id};
      request.enableAdvancedColor=o.n[0];
      return DisplayConfigSetDeviceInfo(&request.header)==0;
    }
    if(p.sourceInfo.modeInfoIdx>=layout.modes.size())return false;
    auto pos=layout.modes[p.sourceInfo.modeInfoIdx].sourceMode.position;
    auto ctx=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    auto mon=MonitorFromPoint({pos.x+2,pos.y+2},MONITOR_DEFAULTTONULL);
    if(ctx)SetThreadDpiAwarenessContext(ctx);
    DWORD n=0;
    if(!mon||!GetNumberOfPhysicalMonitorsFromHMONITOR(mon,&n)||n!=1)return false;
    PHYSICAL_MONITOR m{};
    if(!GetPhysicalMonitorsFromHMONITOR(mon,1,&m))return false;
    DWORD low,now,high;
    bool ok=GetMonitorBrightness(m.hPhysicalMonitor,&low,&now,&high)&&high>=low;
    if(ok&&read)*read=now;
    else if(ok)ok=SetMonitorBrightness(m.hPhysicalMonitor,raw?DWORD(o.n[0]):low+MulDiv(high-low,o.n[0],100));
    DestroyPhysicalMonitor(m.hPhysicalMonitor);return ok;
  }
  return false;
}
int originalQuiet=-1,originalNight=-1;
bool setQuiet(bool enable,bool night=false){
  if(!launchApp(night?L"ms-settings:display":L"ms-settings:notifications"))return false;
  ComPtr<IUIAutomation> automation;
  if(FAILED(CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,
     IID_IUIAutomation,(void**)automation.GetAddressOf())))return false;
  VARIANT name{};name.vt=VT_BSTR;name.bstrVal=SysAllocString(night?L"Night light":L"Do not disturb");
  ComPtr<IUIAutomationCondition> match;
  HRESULT hr=automation->CreatePropertyCondition(UIA_NamePropertyId,name,&match);
  VariantClear(&name);if(FAILED(hr))return false;
  for(int i=0;i<16;i++){
    Sleep(180);
    HWND w=GetForegroundWindow();DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!h)continue;
    auto path=imagePath(h);CloseHandle(h);
    wchar_t folder[MAX_PATH];GetWindowsDirectoryW(folder,MAX_PATH);
    if(!appswitch::equal(path,S(folder)+L"\\ImmersiveControlPanel\\SystemSettings.exe")&&
       !appswitch::equal(path,S(folder)+L"\\System32\\ApplicationFrameHost.exe"))continue;
    ComPtr<IUIAutomationElement> root;ComPtr<IUIAutomationElementArray> found;
    if(FAILED(automation->ElementFromHandle(w,&root))||!root||
       FAILED(root->FindAll(TreeScope_Descendants,match.Get(),&found))||!found)continue;
    int n=0;found->get_Length(&n);
    for(int j=0;j<n;j++){
      ComPtr<IUIAutomationElement> el;ComPtr<IUIAutomationTogglePattern> toggle;
      if(FAILED(found->GetElement(j,&el))||!el||
         FAILED(el->GetCurrentPatternAs(UIA_TogglePatternId,IID_IUIAutomationTogglePattern,(void**)toggle.GetAddressOf()))||!toggle)continue;
      ToggleState state;
      if(FAILED(toggle->get_CurrentToggleState(&state)))continue;
      if(state==ToggleState_Indeterminate)continue;
      auto&saved=night?originalNight:originalQuiet;if(saved<0)saved=state==ToggleState_On;
      if((state==ToggleState_On)==enable)return true;
      return SUCCEEDED(toggle->Toggle());
    }
  }
  return false;
}
bool runExternal(const Option&o){
  auto path=o.target;
  if(path.size()<7||path[1]!=':'||path[2]!='\\'||path.find(L'"')!=S::npos||!exists(path))return false;
  auto wd=path.substr(0,path.find_last_of(L'\\'));
  S args,program=path;
  if(o.kind==Rgb){
    if(!appswitch::equal(leaf(path),L"OpenRGB.exe")||!exists(o.data)||o.data.find(L'"')!=S::npos)return false;
    args=L"--profile \""+o.data+L"\"";
  }else{
    S ext=path.substr(path.size()-4);
    if(appswitch::equal(ext,L".ps1")){
      wchar_t folder[MAX_PATH];GetSystemDirectoryW(folder,MAX_PATH);
      program=S(folder)+L"\\WindowsPowerShell\\v1.0\\powershell.exe";
      args=L"-NoProfile -File \""+path+L"\"";
    }else if(!appswitch::equal(ext,L".bat")&&!appswitch::equal(ext,L".cmd"))return false;
  }
  return (INT_PTR)ShellExecuteW(nullptr,L"open",program.c_str(),args.empty()?nullptr:args.c_str(),wd.c_str(),SW_SHOWNORMAL)>32;
}
#include "desktop_actions.h"
#include "startup_state.h"
void extras(const Profile&p){
  vector<Option> pending;
  for(auto&o:p.options){
    trackSetting(o);
    bool ok=true;
    switch(o.kind){
      case Hdr:case Brightness:ok=panelAction(o);break;
      case MicInput:audio(o.target,eCapture);break;
      case Volume:case WindowPos:pending.push_back(o);break;
      case Power:{GUID id{};ok=SUCCEEDED(CLSIDFromString(o.target.c_str(),&id))&&!PowerSetActiveScheme(nullptr,&id);break;}
      case Quiet:ok=setQuiet(o.n[0]);break;
      case Rgb:case Script:ok=runExternal(o);break;
    }
    if(!ok)warn(L"Could not apply "+describe(o));
  }
  for(int tries=0;tries<10&&!pending.empty();tries++){
    if(tries)Sleep(240);
    pending.erase(remove_if(pending.begin(),pending.end(),[](auto&o){
      return o.kind==Volume?sessionVolume(&o):positionWindow(o);
    }),pending.end());
  }
  for(auto&o:pending)warn(L"No matching window or audio session for "+o.target);
}

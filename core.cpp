#include "common.h"
#include "display.h"
#include "extra_common.h"
Profiles profiles;
int active = 0, previous = -1;
bool busy = false;
S last;
bool matchApp(S a, S b) { return !_wcsicmp(a.c_str(), b.c_str()); }
#include "processes.h"
#include "diagnostics.h"
#include "metrics.h"
// Compare file identities as well as names, e.g. when a profile uses a
// junction, a short path, or a hard link to an already running executable.
bool fileInfo(const S &file, BY_HANDLE_FILE_INFORMATION &out) {
  HANDLE h = CreateFileW(file.c_str(), 0,
                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         nullptr, OPEN_EXISTING, 0, nullptr);
  if (h == INVALID_HANDLE_VALUE)
    return false;
  bool ok = GetFileInformationByHandle(h, &out);
  CloseHandle(h);
  return ok && (out.nFileIndexHigh || out.nFileIndexLow);
}
// Keep a handle only to processes launched by this tray session. A second
// process later using the same executable must never be closed by reset.
map<S,HANDLE,appswitch::IgnoreCase> launched;
set<S,appswitch::IgnoreCase> closedApps;
bool launchTracked(const S &file){
  S wd=file.substr(0,file.find_last_of(L'\\'));
  SHELLEXECUTEINFOW x{sizeof(x)};
  x.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_FLAG_NO_UI;
  x.lpVerb=L"open";x.lpFile=file.c_str();x.lpDirectory=wd.c_str();x.nShow=SW_SHOWNORMAL;
  if(!ShellExecuteExW(&x))return false;
  if(launched[file])CloseHandle(launched[file]);
  launched[file]=x.hProcess;
  return true;
}
#include "foreground.h"
void openOnce(const S &requested,bool recovering=false,bool foreground=false) {
  auto scan=processes();
  auto client=appswitch::resolveDiscord(requested,appswitch::discordRoot(),scan);
  if(client.ambiguous){warn(L"Multiple Discord clients are active. Select the running app again.");return;}
  S file=client.file;
  auto steam=appswitch::steamClient(file);
  if(!steam.empty()&&!appswitch::equal(steam,file)){
    if(none_of(scan.paths.begin(),scan.paths.end(),[&](auto&row){return matchApp(row.second,steam);})){
      warn(L"Select Steam.exe in Open app instead of a Steam helper.");return;
    }
    file=steam;
  }
  static appswitch::LaunchGuard guard;
  BY_HANDLE_FILE_INFORMATION target{};
  bool known = fileInfo(file, target);
  map<S, bool, appswitch::IgnoreCase> cache;
  auto same = [&](const S &, const S &other) {
    if (!known)
      return false;
    if (auto i = cache.find(other); i != cache.end())
      return i->second;
    BY_HANDLE_FILE_INFORMATION candidate{};
    return cache[other] =
               fileInfo(other, candidate) &&
               candidate.dwVolumeSerialNumber == target.dwVolumeSerialNumber &&
               candidate.nFileIndexHigh == target.nFileIndexHigh &&
               candidate.nFileIndexLow == target.nFileIndexLow;
  };
  // Background and tray processes count even without a visible window.
  if(recovering)guard.recent.erase(file);
  auto decision = guard.check(scan, file, GetTickCount64(), same);
  if(decision==appswitch::Decision::Running&&appswitch::requestExistingWindow(recovering,foreground,steam)){
    set<DWORD> ids;
    for(auto&[pid,path]:scan.paths)if(matchApp(path,file)||same(file,path))ids.insert(pid);
    activation::focus(file,scan,ids,foreground);
    return;
  }
  if (decision == appswitch::Decision::Unknown)
    warn(L"Skipped " + leaf(file) +
         L" because Windows couldn't confirm whether it is running.");
  if (decision != appswitch::Decision::Open)
    return;
  if (!exe(file) || !exists(file) ||
      !launchTracked(file))
    warn(L"Check the path for " + leaf(file) + L" in Profiles.");
  else
    guard.recent[file] = GetTickCount64();
}
BOOL CALLBACK closeWindow(HWND w, LPARAM arg) {
  DWORD id=0;
  GetWindowThreadProcessId(w, &id);
  if(id==(DWORD)arg&&IsWindowVisible(w)){
    if(safety::protectedProcess(id)){
      safety::log(L"Blocked shell window close pid="+to_wstring(id));return TRUE;
    }
    BOOL posted=PostMessageW(w,WM_CLOSE,0,0);
    safety::log(L"Window close pid="+to_wstring(id)+L" posted="+to_wstring(posted));
  }
  return TRUE;
}
#include "close_apps.h"
void apps(const Profile &p) {
  for (auto &r : p.rules) {
    if(r.action==OpenApp||r.action==OpenForeground)openOnce(r.file,false,r.action==OpenForeground);
    else appswitch::closeRule(r);
  }
}
void audio(S id,EDataFlow flow=eRender) {
  if (id.empty())
    return;
  ComPtr<Policy> policy;
  if (FAILED(CoCreateInstance(cls, nullptr, CLSCTX_ALL, iid,
                              (void **)policy.GetAddressOf()))) {
    warn(L"Windows audio switching unavailable.");
    return;
  }
  for (int i = 0; i < 3; i++) {
    S s = id;
    if (s.empty())
      continue;
    bool ok = false;
    for (int j = 0; j < 10 && !ok; j++) {
      if (j)
        Sleep(300);
      auto v = outputs(flow);
      for (auto &d : v)
        if (d.first == s) {
          ok = SUCCEEDED(policy->SetDefaultEndpoint(s.c_str(), (ERole)i));
          break;
        }
    }
    if (!ok) {
      warn(L"Audio device unavailable. Check Profiles.");
      return;
    }
  }
}
NOTIFYICONDATAW tray{sizeof(tray)};
void notify(S message) {
  if (message.empty())
    return;
  tray.uFlags = NIF_INFO;
  tray.dwInfoFlags = NIIF_WARNING;
  lstrcpynW(tray.szInfoTitle, L"DisplayProfile MAX", 64);
  lstrcpynW(tray.szInfo, message.c_str(), 256);
  Shell_NotifyIconW(NIM_MODIFY, &tray);
}
void trayIcon() {
  tray.hWnd = host;
  tray.uID = 1;
  tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
  tray.uCallbackMessage = WM_APP + 1;
  tray.hIcon = LoadIconW(app, MAKEINTRESOURCEW(1));
  lstrcpyW(tray.szTip, L"DisplayProfile MAX");
  Shell_NotifyIconW(NIM_ADD, &tray);
}
int secondsLeft;
INT_PTR CALLBACK keep(HWND w, UINT m, WPARAM a, LPARAM) {
  if (m == WM_INITDIALOG) {
    appearance::dialog(w);
    confirm = w;
    secondsLeft = 15;
    RECT r;
    GetWindowRect(w, &r);
    int x = r.right - r.left, y = r.bottom - r.top;
    SetWindowPos(w, HWND_TOPMOST, (GetSystemMetrics(SM_CXSCREEN) - x) / 2,
                 (GetSystemMetrics(SM_CYSCREEN) - y) / 2, x, y, SWP_SHOWWINDOW);
    SetForegroundWindow(w);
    if (!SetTimer(w, 1, 1000, nullptr)) {
      EndDialog(w, 0);
      return TRUE;
    }
  } else if (m == WM_TIMER) {
    if (--secondsLeft <= 0) {
      EndDialog(w, 0);
      return TRUE;
    }
  } else if (m == WM_COMMAND) {
    if(LOWORD(a)!=IDOK&&LOWORD(a)!=IDCANCEL)return FALSE;
    EndDialog(w, LOWORD(a)==1?(IsDlgButtonChecked(w,101)==BST_CHECKED?2:1):0);
    return TRUE;
  } else if (m == WM_CLOSE) {
    EndDialog(w, 0);
    return TRUE;
  } else
    return FALSE;
  SetDlgItemTextW(w, 100,
                  (L"Keep this display layout?\nReverting in " +
                   to_wstring(secondsLeft) + L" seconds")
                      .c_str());
  return TRUE;
}
#include "hotkeys.h"
bool connectDevice(const S &id,bool disconnect=false) {
  if (id.empty())
    return true;
  for (auto &d : headsets())
    if (d.id == id) {
      if ((d.state == DEVICE_STATE_ACTIVE)!=disconnect)
        return true;
      ComPtr<IKsControl> control;
      if (FAILED(d.filter->Activate(__uuidof(IKsControl), CLSCTX_ALL, nullptr,
                                    (void **)control.GetAddressOf())))
        return false;
      KSPROPERTY request{};
      request.Set = {0x7fa06c40,
                     0xb8f6,
                     0x4c7e,
                     {0x85, 0x56, 0xe8, 0xc3, 0x3a, 0x12, 0xe5, 0x4d}};
      request.Id = disconnect?1:0;
      request.Flags = KSPROPERTY_TYPE_GET;
      ULONG bytes = 0;
      control->KsProperty(&request, sizeof(request), nullptr, 0, &bytes);
      for (int n = 0; n < 20; n++) {
        Sleep(350);
        for (auto &e : headsets())
          if (e.id == id && (e.state == DEVICE_STATE_ACTIVE)!=disconnect)
            return true;
      }
      return false;
    }
  if(disconnect)return false;
  for (auto d : paired())
    if (to_wstring(d.Address.ullLong) == id) {
      if (d.fConnected)
        return true;
      GUID services[64];
      DWORD count = 64;
      if (!BluetoothEnumerateInstalledServices(nullptr, &d, &count, services)) {
        for (DWORD i = 0; i < count; i++) {
          auto code = services[i].Data1;
          if (code == 0x1124 || code == 0x110b || code == 0x111e)
            BluetoothSetServiceState(nullptr, &d, &services[i],
                                     BLUETOOTH_SERVICE_ENABLE);
        }
      }
      for (int n = 0; n < 12; n++) {
        Sleep(350);
        for (auto &e : paired())
          if (e.Address.ullLong == d.Address.ullLong && e.fConnected)
            return true;
      }
    }
  return false;
}
#include "display_memory.h"
void recover() {
  displayMemory::release();
  safety::log(L"Display trigger=emergency extend");
  LONG rc=SetDisplayConfig(0,nullptr,0,nullptr,SDC_APPLY|SDC_TOPOLOGY_EXTEND);
  safety::log(L"Extend all result="+to_wstring(rc)+safety::shellStatus());
  if(rc)safety::problem(L"Extend displays failed");
}
bool verified(const Layout &target, const States &states) {
  for (int i=0;i<6;++i) {
    if (i) Sleep(180);
    auto actual = current();
    if (matches(target,actual) && preserved(states,observe(actual))) return true;
  }
  return false;
}
#include "mode_actions.h"
#include "extra_actions.h"
#include "recovery.h"
bool displays(const Profile &p,bool restoring=false,int attempt=0) {
  auto retry=[&](S reason,S message){
    safety::log(L"Display preflight failed: "+reason+L" attempt="+to_wstring(attempt+1));
    if(attempt<2&&!resetPending){
      Sleep(350*(attempt+1));
      return displays(p,restoring,attempt+1);
    }
    warn(message);return false;
  };
  if (p.screens.empty()&&!uses(p,ModeOverride)) return true;
  if (initialModes.empty()) {
    safety::log(L"Display preflight failed: invalid startup capture");
    warn(L"Display switching unavailable because startup capture failed. Restart DisplayProfile MAX.");
    return false;
  }
  auto before = current();
  auto live = observe(before), states = remembered();
  auto detected=detect();
  safety::log(L"Display preflight active="+to_wstring(before.paths.size())+L" detected="+to_wstring(detected.size())+
     L" requested="+to_wstring(p.screens.empty()?before.paths.size():p.screens.size())+L" attempt="+to_wstring(attempt+1));
  if(live.empty()||live.size()!=before.paths.size())
    return retry(L"incomplete live modes",L"Windows did not return complete display settings.");
  if(!remember(states,live))
    return retry(L"mode cache write or position merge failed",L"Could not save display settings. Check the data folder.");
  if(restoring)states=displayMemory::saved;
  for (auto &d:p.screens) {
    if (!states.count(d.id)) {
      return retry(L"missing local monitor mode",L"Enable " + d.label + L" in Windows once so its settings can be remembered.");
    }
  }
  auto screens=p.screens;
  if(screens.empty())for(auto &[id,d]:live){
    auto pos=d.desktop.position;
    screens.push_back({id,L"",int(d.source),pos.x,pos.y,int(d.desktop.width),int(d.desktop.height),
                       int(d.rotation),d.rate.Numerator,d.rate.Denominator});
  }
  set<S> changed;
  for(auto&o:p.options)if(o.kind==ModeOverride){
    if(!states.count(o.target)||none_of(screens.begin(),screens.end(),[&](auto&d){return d.id==o.target;})){
      safety::log(L"Display preflight failed: mode targets an inactive display");
      warn(L"The selected mode requires an enabled monitor. No layout change made.");return false;
    }
    auto &d=states.at(o.target);
    d.desktop.width=o.n[0];d.desktop.height=o.n[1];
    d.rate={UINT(o.n[2]),UINT(o.n[3])};
    d.rotation=(DISPLAYCONFIG_ROTATION)o.n[4];d.dpi=o.n[5];
    changed.insert(o.target);
  }
  auto target = desired(screens,states,changed);
  if (target.paths.empty()) {
    bool missing=any_of(screens.begin(),screens.end(),[&](auto&s){
      return none_of(detected.begin(),detected.end(),[&](auto&m){return m.screen.id==s.id;});
    });
    return retry(missing?L"requested monitor unavailable":L"no compatible display routing or primary",
                 L"Display unavailable after rediscovery. Check cables or select another display.");
  }
  if (matches(target,before)&&preserved(states,live)){
    safety::log(L"Layout unchanged");return true;
  }
  safety::Change change(before.paths.size(),target.paths.size());
  if (safety::submit(target,false)) {
    safety::problem(L"Display preview failed");
    warn(L"Windows could not preserve the display modes for this combination.");
    return false;
  }
  bool ok = ((!restoring&&changed.empty())||matchScale(target,states))&&verifyCustom(target,states,changed);
  int choice=!ok?0:preferences().confirm?int(DialogBoxW(app,MAKEINTRESOURCEW(13),nullptr,keep)):1;
  bool keepLayout=choice>0;
  confirm = nullptr;
  if (keepLayout && verifyCustom(target,states,changed) && !safety::submit(target) &&
      verifyCustom(target,states,changed,change.stable)){
    safety::log(L"Display layout verified");
    if(choice==2){auto prefs=preferences();prefs.confirm=false;if(!savePrefs(prefs))warn(L"Could not save confirmation preference.");}
    return true;
  }
  if(!ok||keepLayout)safety::problem(L"Display verification or save failed");
  else safety::log(L"Layout confirmation cancelled or timed out");
  if (safety::submit(before) || ((restoring||!changed.empty())&&!matchScale(before,live)) || !verifyCustom(before,live,{},change.stable)) {
    safety::problem(L"Rollback verification failed");
    warn(L"Could not verify the original layout. Check Windows Display settings. Use Extend all displays in the tray.");
  }
  warn(ok && !keepLayout ? L"Display change cancelled. Other actions skipped."
                        : L"Display settings changed unexpectedly. Requested the previous layout and skipped other actions.");
  return false;
}
#include "display_events.h"
#include "switch.h"
#include "automations.h"
#include "condition_engine.h"
#include "devices.h"
void openUI() {
  if (auto w = editorWindow())
    focusWindow(w);
  else if (!launchApp(ui))
    info(L"Reinstall DisplayProfile MAX to restore its editor.");
}
LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  if(appearance::menuEvent(m,b))return TRUE;
  static UINT created = RegisterWindowMessageW(L"TaskbarCreated");
  if (m == created) {
    trayIcon();
    return 0;
  }
  if(m==WM_QUERYENDSESSION)return TRUE;
  if(m==WM_ENDSESSION&&a){
    DeleteFileW(safety::marker().c_str());
    if(!(b&(ENDSESSION_LOGOFF|ENDSESSION_CLOSEAPP|ENDSESSION_CRITICAL)))displayMemory::shutdown();
    return 0;
  }
  if(m==WM_TIMER&&a==safety::watchID){safety::poll();return 0;}
  if(m==WM_TIMER&&a==safety::noticeID){safety::notifyChange();return 0;}
  if(m==undoMsg){if(busy||!undo)return 0;undoSwitch();return 1;}
  if(m==sampleMsg){safety::sample();return 0;}
  if(m==WM_TIMER&&a==117){profileRules::evaluate();return 0;}
  if((m==WM_TIMER&&a==118)||m==WM_APP+118){profileRules::configure();return 0;}
  if(m==optionsChanged){if(!preferences().shutdownDisplays)DeleteFileW(displayMemory::pending().c_str());appearance::dark=preferences().dark;safety::logging=preferences().logging;safety::specs();devices::configure();return 0;}
  if(m==backupMsg)return restoreBackup();
  if(m==WM_INPUT)devices::input((HRAWINPUT)b);
  if(m==WM_INPUT_DEVICE_CHANGE&&devices::enabled){
    if(a==GIDC_REMOVAL)devices::state((HANDLE)b,false);
    devices::scan();
  }
  if(m==WM_TIMER&&a==96){
    if(!busy&&deadline&&GetTickCount64()>=deadline)undoSwitch();
    else if(busy)SetTimer(w,96,500,nullptr);
    return 0;
  }
  if(m==WM_TIMER&&a==97){devices::displaysChanged();return 0;}
  if(m==WM_TIMER&&a==98){devices::scan();return 0;}
  if(m==WM_TIMER&&a==99){devices::edge();return 0;}
  if(m==WM_TIMER&&a>=90&&a<=92){automatic::tick(int(a));return 0;}
  if(m==deckMsg){
    if(a<profiles.size()&&uses(profiles[a],Deck))activate(int(a),L"Stream Deck");
    return 0;
  }
  if (m==WM_DISPLAYCHANGE && !busy) {
    SetTimer(w,81,1200,nullptr);
    return 0;
  }
  if (m==WM_TIMER && a==81) {
    KillTimer(w,81);
    if (!busy) {
      displayMemory::changed();
    }
    return 0;
  }
  if (m==factoryMsg) {factoryReset();return 0;}
  if (m==getKeyMsg && a<4) return systemKeys[a];
  if (m==boundMsg) return registered.count(int(a));
  if (m==resultMsg) return restored;
  if (m==changeKeyMsg && !busy && a<4 && validChord(int(b)) && (a || b)) {
    auto next=systemKeys;
    next[a]=int(b);
    return replaceBindings(profiles,next,true,int(b));
  }
  if (m == reloadMsg) {
    if (busy)
      return 0;
    auto old = profiles[active].name;
    auto count = profiles.size();
    auto next = load(settings + L".pending");
    if (!valid(next)||!validChains(next)) return 0;
    int result=replaceBindings(next,systemKeys,false,int(a));
    if(result!=1)return result;
    auto pref=preferences();
    reconcileRules(pref.rules,profiles,next,b!=0);
    for(auto name:{&pref.connected,&pref.disconnected}){
      int i=named(profiles,*name);
      if(i>=0&&named(next,*name)<0)*name=count==next.size()?next[i].name:L"";
    }
    if(undo&&count==next.size()){
      int j=named(profiles,undo->name);if(j>=0)undo->name=next[j].name;
    }
    if(!savePrefs(pref))notify(L"Could not save automatic profile assignments.");
    if(named(next,old)<0)displayMemory::release();
    if(count!=next.size()&&named(next,old)<0)applied=false;
    profiles = next;
    configureAll();
    if (count != profiles.size())
      active = 0;
    previous = -1;
    for (int i = 0; i < (int)profiles.size(); i++)
      if (profiles[i].name == old)
        active = i;
    last.clear();
    return 1;
  }
  if (m == statusMsg) {
    if (a && !last.empty())
      info(last);
    return active + 1;
  }
  if (m == applyMsg) {
    activate((int)a);
    return 0;
  }
  if (m == WM_HOTKEY) {
    auto entry=registered.find(int(a));
    if(entry==registered.end())return 0;
    int id=entry->second;
    if(id==undoAction)undoSwitch();
    else if(id==cycleAction)activate(automatic::nextCycle(),L"cycle shortcut");
    else if(id==resetAction)factoryReset();
    else if(id==extendAction) {
      displayMemory::release();
      if(confirm)EndDialog(confirm,0);
      else if(!busy)recover();
    } else if(id==returnAction) {
      if(previous>=0)activate(previous,L"return shortcut");
    } else activate(keyboardTarget(id-1,active,applied,preferences().toggle),L"keyboard shortcut");
    return 0;
  }
  if (m == WM_APP + 1) {
    if (b == WM_LBUTTONUP)
      openUI();
    if (b == WM_RBUTTONUP) {
      HMENU menu = CreatePopupMenu();
      AppendMenuW(menu, 0, 1, L"Open DisplayProfile MAX");
      if(preferences().tray){
        HMENU sub=CreatePopupMenu();
        for(int i=0;i<int(profiles.size());i++){
          S name;for(auto c:profiles[i].name){if(c=='&')name+=c;name+=c;}
          AppendMenuW(sub,(applied&&active==i?MF_CHECKED:0)|(busy?MF_GRAYED:0),100+i,name.c_str());
        }
        AppendMenuW(menu,MF_POPUP,(UINT_PTR)sub,L"Switch profile");
      }
      AppendMenuW(menu,0,4,(L"Reset all functions\t"+shortcut(systemKeys[0])).c_str());
      AppendMenuW(menu,0,5,L"Extend all displays");
      if (!last.empty())
        AppendMenuW(menu, 0, 2, L"Last switch warnings");
      AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
      AppendMenuW(menu, 0, 3, L"Exit DisplayProfile MAX");
      POINT pt;
      GetCursorPos(&pt);
      SetForegroundWindow(w);
      appearance::MenuStyle menuStyle(menu);
      int result = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x,
                                  pt.y, 0, w, nullptr);
      DestroyMenu(menu);
      if(result>=100)activate(result-100,L"tray");
      if (result == 1)
        openUI();
      if (result == 2)
        info(last);
      if (result == 4) factoryReset();
      if (result == 5 && !busy) recover();
      if (result == 3)
        PostMessageW(w, WM_CLOSE, 0, 0);
    }
    return 0;
  }
  if (m == WM_CLOSE) {
    if (busy)
      return 0;
    if (auto e = editorWindow()) {
      SendMessageW(e, WM_CLOSE, 0, 0);
      if (IsWindow(e))
        return 0;
    }
  }
  if (m == WM_DESTROY) {
    bars::restore();
    safety::log(L"Core exiting"+safety::shellStatus());
    for(auto &[path,h]:launched)if(h)CloseHandle(h);
    Shell_NotifyIconW(NIM_DELETE, &tray);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
int WINAPI wWinMain(HINSTANCE h, HINSTANCE, PWSTR cmd, int) {
  if (!init(h))
    return 1;
  bool boot = S(cmd) == L"--startup";
  int deck=deckIndex(cmd);
  if(S(cmd).rfind(L"--deck ",0)==0&&deck<0){
    info(L"That Stream Deck profile is missing or disabled. Create its shortcut again.");return 1;
  }
  if (!CreateMutexW(nullptr, TRUE, L"Local\\DisplayProfileMAXCore2") ||
      GetLastError() == ERROR_ALREADY_EXISTS) {
    if(!sameCopy(trayWindow(),core))return 1;
    if(deck>=0&&trayWindow())PostMessageW(trayWindow(),deckMsg,deck,0);
    else if (!boot && trayWindow())
      PostMessageW(trayWindow(), WM_APP + 1, 0, WM_LBUTTONUP);
    return 0;
  }
  WNDCLASSW wc{};
  wc.lpfnWndProc = proc;
  wc.hInstance = h;
  wc.lpszClassName = L"DisplayProfileMAXCore2";
  RegisterClassW(&wc);
  host = CreateWindowW(wc.lpszClassName, L"DisplayProfile MAX", WS_POPUP, 0, 0, 1, 1,
                       nullptr, nullptr, h, nullptr);
  if (!host)
    return 1;
  appearance::dark=preferences().dark;
  safety::start();safety::specs();
  bool savedSnapshot=captureStartup();
  captureFunctions();
  profiles = readProfiles();
  displayMemory::loadHome();
  auto states=remembered();
  remember(states,observe(current()));
  trayIcon();
  hotkeys();
  configureAll();
  if(!warning.empty()){last=warning;notify(last);}
  if (!savedSnapshot) {
    last=initialModes.empty()?L"Startup capture failed. Display switches disabled until restart.":
        L"Startup snapshot is in memory only. Could not write startup-displays.bin.";
    notify(last);
  }
  if(savedSnapshot&&!(boot&&startup()))displayMemory::resume();
  if(deck>=0) PostMessageW(host,deckMsg,deck,0);
  else if (boot && startup()) {
    if(savedSnapshot){
      if(exists(displayMemory::pending())){
        safety::log(L"Shutdown retry handled by sign-in profile");
        if(!preferences().shutdownDisplays||(!profiles.front().restores(0)&&profiles.front().screens.empty()))
          DeleteFileW(displayMemory::pending().c_str());
      }
      activate(0,L"sign-in");
    }
  }
  else if (S(cmd) != L"--tray")
    openUI();
  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  CoUninitialize();
  return 0;
}

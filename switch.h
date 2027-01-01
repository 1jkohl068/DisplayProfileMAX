#pragma once
#include <memory>
// Borrow the existing capture and recovery routines for one switch. Keep
// session baselines independent and merge only the record of touched settings.

struct Snapshot {
 bars::State taskbars;
 States home;
 Layout layout;
 States modes;
 bool started=false,display=false,wasApplied=false,wasRestored=false;
 int steam=0;
 S name;
 decltype(::initialAudio) initialAudio{};
 decltype(::changedAudio) changedAudio{};
 decltype(::initialPower) initialPower{};
 decltype(::havePower) havePower{};
 decltype(::changedPower) changedPower{};
 decltype(::initialBluetooth) initialBluetooth{};
 decltype(::changedBluetooth) changedBluetooth{};
 decltype(::panelValues) panelValues{};
 decltype(::changedPanels) changedPanels{};
 decltype(::initialApps) initialApps{};
 decltype(::completeApps) completeApps{};
 decltype(::unknownApps) unknownApps{};
 decltype(::initialWindows) initialWindows{};
 decltype(::movedWindows) movedWindows{};
 decltype(::steamInitiallyRunning) steamInitiallyRunning{};
 decltype(::bigInitiallyOpen) bigInitiallyOpen{};
 decltype(::steamChanged) steamChanged{};
 decltype(::changedQuiet) changedQuiet{};
 decltype(::ranScript) ranScript{};
 decltype(::ranRgb) ranRgb{};
 decltype(::launched) launched{};
 decltype(::closedApps) closedApps{};
 decltype(::originalVolume) originalVolume{};
 decltype(::changedVolume) changedVolume{};
 decltype(::originalQuiet) originalQuiet=-1;
 decltype(::originalNight) originalNight=-1;
 decltype(::savedTheme) savedTheme{};
 decltype(::savedTimeout) savedTimeout{};
 decltype(::touchedTimeout) touchedTimeout{};
 decltype(::changedTheme) changedTheme{};
 decltype(::changedNight) changedNight{};
 decltype(::ranWall) ranWall{};
 decltype(::ranStream) ranStream{};
 ~Snapshot(){for(auto&[file,h]:launched)if(h)CloseHandle(h);}
 void exchange(){
   swap(taskbars,bars::state);
   swap(::initialAudio,initialAudio);
   swap(::changedAudio,changedAudio);
   swap(::initialPower,initialPower);
   swap(::havePower,havePower);
   swap(::changedPower,changedPower);
   swap(::initialBluetooth,initialBluetooth);
   swap(::changedBluetooth,changedBluetooth);
   swap(::panelValues,panelValues);
   swap(::changedPanels,changedPanels);
   swap(::initialApps,initialApps);
   swap(::completeApps,completeApps);
   swap(::unknownApps,unknownApps);
   swap(::initialWindows,initialWindows);
   swap(::movedWindows,movedWindows);
   swap(::steamInitiallyRunning,steamInitiallyRunning);
   swap(::bigInitiallyOpen,bigInitiallyOpen);
   swap(::steamChanged,steamChanged);
   swap(::changedQuiet,changedQuiet);
   swap(::ranScript,ranScript);
   swap(::ranRgb,ranRgb);
   swap(::launched,launched);
   swap(::closedApps,closedApps);
   swap(::originalVolume,originalVolume);
   swap(::changedVolume,changedVolume);
   swap(::originalQuiet,originalQuiet);
   swap(::originalNight,originalNight);
   swap(::savedTheme,savedTheme);
   swap(::savedTimeout,savedTimeout);
   swap(::touchedTimeout,touchedTimeout);
   swap(::changedTheme,changedTheme);
   swap(::changedNight,changedNight);
   swap(::ranWall,ranWall);
   swap(::ranStream,ranStream);
 }
 void mergeChanges(){
   ::changedPower|=changedPower;
   ::steamChanged|=steamChanged;
   ::changedQuiet|=changedQuiet;
   ::ranScript|=ranScript;
   ::ranRgb|=ranRgb;
   ::changedTheme|=changedTheme;
   ::changedNight|=changedNight;
   ::ranWall|=ranWall;
   ::ranStream|=ranStream;
   ::initialBluetooth.insert(initialBluetooth.begin(),initialBluetooth.end());
   ::changedBluetooth.insert(changedBluetooth.begin(),changedBluetooth.end());
   ::panelValues.insert(panelValues.begin(),panelValues.end());
   bars::state.merge(taskbars);
   ::changedPanels.insert(changedPanels.begin(),changedPanels.end());
   ::initialWindows.insert(initialWindows.begin(),initialWindows.end());
   ::movedWindows.insert(movedWindows.begin(),movedWindows.end());
   ::closedApps.insert(closedApps.begin(),closedApps.end());
   ::originalVolume.insert(originalVolume.begin(),originalVolume.end());
   ::changedVolume.insert(changedVolume.begin(),changedVolume.end());
   ::savedTimeout.insert(savedTimeout.begin(),savedTimeout.end());
   ::touchedTimeout.insert(touchedTimeout.begin(),touchedTimeout.end());
   for(int i=0;i<2;i++)::changedAudio[i]|=changedAudio[i];
   if(::originalQuiet<0)::originalQuiet=originalQuiet;
   if(::originalNight<0)::originalNight=originalNight;
   for(auto&[file,h]:launched)if(h){
     HANDLE copy=nullptr;
     if(DuplicateHandle(GetCurrentProcess(),h,GetCurrentProcess(),&copy,0,FALSE,DUPLICATE_SAME_ACCESS)){
       auto&old=::launched[file];if(old)CloseHandle(old);old=copy;
     }
   }
 }
};
unique_ptr<Snapshot> undo;
bool applied=false;
ULONGLONG deadline=0;
ULONGLONG switchGeneration=0;
void forgetSwitch(){
 ++switchGeneration;
 KillTimer(host,96);deadline=0;undo.reset();applied=false;
}
bool waitAction(DWORD ms){
 auto until=GetTickCount64()+ms;
 while(!resetPending){
   auto now=GetTickCount64();if(now>=until)return true;
   MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD(until-now),QS_ALLINPUT);
   MSG msg;
   while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
     if(msg.message==WM_QUIT){PostQuitMessage(0);return false;}
     TranslateMessage(&msg);DispatchMessageW(&msg);
     if(resetPending)return false;
   }
 }
 return false;
}
bool passes(const Option&o){
 int n=o.n[0];
 if(n<2){
   auto scan=processes();
   for(auto&[pid,path]:scan.paths)if(matchApp(path,o.data))return !n;
   return n&&scan.complete&&!scan.unreadable.count(leaf(o.data));
 }
 if(n<4){
   auto displays=detect();
   for(auto&m:displays)if(m.screen.id==o.data)return n==2;
   return n==3&&!displays.empty();
 }
 SYSTEM_POWER_STATUS power{};
 return GetSystemPowerStatus(&power)&&power.ACLineStatus==(n==4?1:0);
}
bool startupSwitch=false;
bool runProfile(int i,const Preferences&prefs,Snapshot&before,int&minutes,int&destination){
 // Track only profiles actually entered, including nested/conditional actions.
 // Publish the final selection once, after the whole switch succeeds.
 destination=i;

 safety::log(L"Profile index="+to_wstring(i)+safety::shellStatus());
 bool restoring=profiles[i].restores(i);
 auto p=withDefaultScreens(profiles[i],i,displayMemory::screens(displayMemory::saved));
 if(restoring&&p.screens.empty()){
   safety::log(L"No display restoration point available");
   if(displayMemory::damaged||!startupSwitch||profiles[i].displayChoice==1||exists(displayMemory::pending())||detect().size()>current().paths.size())
     warn(L"No previous display layout is saved. Use Extend all displays in the tray or select displays in Default.");
 }
 bool handledSteam=false;
 auto steamStep=[&](){
   int action=steamAction(lastSteam,p.steam,prefs.steam);
   if(action)safety::log(L"Steam action="+to_wstring(action));
   if(action&&!requestSteam(action))warn(L"Steam unavailable.");
   lastSteam=p.steam;
 };
 for(auto&a:actionList(p)){
   if(a.kind==Wallpaper&&!prefs.wall)continue;
   if(auto d=optionOf(p,Delay,a.id);d&&!waitAction(d->n[0]*1000))return false;
   if(resetPending)return false;
   if(auto c=optionOf(p,Condition,a.id);c&&!passes(*c))continue;
   if(a.kind!=Displays)before.started=true;
   auto previousWarnings=warning.size();
   safety::log(S(L"Action ")+title(a.kind));
   Profile one;
   switch(a.kind){
    case Displays:{
      // Persist before touching Windows. A chained action must never replace the first baseline.
      bool capture=!restoring&&i!=0&&displayMemory::saved.empty();
      if(capture){
        if(!before.display){
          for(int retry=1;retry<=2&&(before.modes.empty()||before.modes.size()!=before.layout.paths.size());retry++){
            safety::log(L"Display preflight incomplete, rediscovering before capture attempt="+to_wstring(retry+1));
            Sleep(350*retry);
            before.layout=current();before.modes=observe(before.layout);
          }
        }
        // A chain that has just restored Default starts a new trip away from it.
        auto baseline=before.display?observe(current()):before.modes;
        if(!displayMemory::capture(baseline))return false;
      }
      if(!displays(p,restoring)){
        safety::log(L"Display step stopped the switch");
        if(capture&&!before.display&&matches(before.layout,current()))displayMemory::consumed();
        return false;
      }
      if(i==0||restoring)displayMemory::consumed();
      displayMemory::arm();
      before.display=true;break;
    }
    case Bluetooth:changedBluetooth.insert(p.bt);if(!connectDevice(p.bt))warn(L"Could not reconnect "+p.btName);break;
    case Sound:changedAudio[0]=true;audio(p.audio);break;
    case Apps:one.rules.push_back(p.rules[a.index]);apps(one);break;
    case Steam:steamStep();handledSteam=true;break;
    case Taskbar:{
      auto&o=p.options[a.index];
      if(!bars::change(o.target,o.n[0]!=0))warn(L"Could not change taskbar on "+o.label+L". Check that this screen has its own Windows taskbar.");
      break;
    }
    case Temporary:minutes=p.options[a.index].n[0];break;
    case Chain:{
      if(!p.steam&&!handledSteam){steamStep();handledSteam=true;}
      int j=named(profiles,p.options[a.index].target);
      safety::log(L"Profile trigger=chain");
      if(j<0||!runProfile(j,prefs,before,minutes,destination))return false;
      break;
    }
    default:{
      auto&o=p.options[a.index];
      if(o.kind>=Streaming){
        if(!desktopAction(o,prefs))warn(L"Could not apply "+describe(o));
      }else{one.options.push_back(o);extras(one);}
    }
   }
   if(warning.size()!=previousWarnings)safety::log(S(L"Action warning: ")+title(a.kind));
 }
 if(!p.steam&&!handledSteam)steamStep();
 return !resetPending;
}
void finishSwitch(){
 busy=false;
 safety::poll();
 if(resetPending){resetPending=false;factoryReset();return;}
 last=warning;notify(last);
 if(auto w=editorWindow())PostMessageW(w,statusMsg,active,!last.empty());
}
void undoSwitch(){
 if(busy)return;
 displayMemory::release();
 if(!undo){notify(L"No switch to undo this session.");return;}
 busy=true;warning.clear();
 safety::log(L"Undo started"+safety::shellStatus());
 auto snap=move(undo);forgetSwitch();
 snap->exchange();
 if(snap->display){
   swap(initial,snap->layout);swap(initialModes,snap->modes);
   if(!restoreStartup())warn(last);else if(!displayMemory::store(snap->home))warn(L"Could not restore display history.");
   swap(initial,snap->layout);swap(initialModes,snap->modes);
 }
 restoreFunctions();snap->exchange();
 lastSteam=snap->steam;
 active=named(profiles,snap->name);applied=active>=0&&snap->wasApplied;
 if(active<0)active=0;
 restored=snap->wasRestored;previous=-1;
 ignoreAppEdgesUntil=GetTickCount64()+5000;
 resetPending=false;busy=false;
 last=warning;notify(last);
 if(auto w=editorWindow())PostMessageW(w,restoredMsg,last.empty(),active);
}
void activate(int i,const wchar_t* trigger=L"editor"){
 if(busy||i<0||i>=int(profiles.size())||!validChains(profiles))return;
 busy=true;warning.clear();
 auto before=make_unique<Snapshot>();
 safety::log(S(L"Profile trigger=")+trigger);
 KillTimer(host,81);
 before->home=displayMemory::saved;before->layout=current();before->modes=observe(before->layout);
 before->name=profiles[active].name;before->wasApplied=applied;before->wasRestored=restored;before->steam=lastSteam;
 Snapshot baseline;baseline.exchange();
 captureFunctions(false);
 int minutes=0;
 auto prefs=preferences();safety::logging=prefs.logging;
 auto startTick=GetTickCount64();
 int destination=i;
 startupSwitch=wcscmp(trigger,L"sign-in")==0;
 bool ok=runProfile(i,prefs,*before,minutes,destination);
 startupSwitch=false;
 if(ok&&!before->display)displayMemory::release();
 if(safety::logging){safety::log(L"Switch elapsedMs="+to_wstring(GetTickCount64()-startTick));safety::sample();}
 safety::log(L"Switch completed="+to_wstring(ok)+L" warning="+to_wstring(!warning.empty())+safety::shellStatus());
 before->exchange();baseline.exchange();before->mergeChanges();
 // Cancelling the initial layout prompt or a delay before any action
 // already leaves the system as it was. Never undo the preceding switch.
 if(resetPending&&!before->display&&!before->started){
   resetPending=false;busy=false;last=warning;notify(last);
   if(auto w=editorWindow())PostMessageW(w,restoredMsg,last.empty(),active);
   return;
 }
 if(ok||before->display||before->started){
   forgetSwitch();undo=move(before);
   if(ok){
     if(profiles[destination].steam==1&&!restored&&profiles[active].steam!=1)previous=active;
     active=destination;applied=true;restored=false;
     if(minutes){
       deadline=GetTickCount64()+minutes*60000;
       if(!SetTimer(host,96,minutes*60000,nullptr))warn(L"Could not schedule automatic undo.");
     }
   }
 }
 finishSwitch();
}

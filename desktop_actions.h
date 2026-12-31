#pragma once
#include <shlwapi.h>
bool waitAction(DWORD ms);
struct Timeout { GUID plan; DWORD ac,dc; };
map<S,Timeout> savedTimeout;
set<S> touchedTimeout;
S readTimeout(){
 GUID*g=nullptr;
 if(PowerGetActiveScheme(nullptr,&g)||!g)return {};
 Timeout t{*g,0,0};LocalFree(g);
 wchar_t id[48];StringFromGUID2(t.plan,id,48);
 if(PowerReadACValueIndex(nullptr,&t.plan,&GUID_VIDEO_SUBGROUP,&GUID_VIDEO_POWERDOWN_TIMEOUT,&t.ac)||
    PowerReadDCValueIndex(nullptr,&t.plan,&GUID_VIDEO_SUBGROUP,&GUID_VIDEO_POWERDOWN_TIMEOUT,&t.dc))return {};
 savedTimeout.emplace(id,t);return id;
}
bool writeTimeout(Timeout t){
 if(PowerWriteACValueIndex(nullptr,&t.plan,&GUID_VIDEO_SUBGROUP,&GUID_VIDEO_POWERDOWN_TIMEOUT,t.ac)||
    PowerWriteDCValueIndex(nullptr,&t.plan,&GUID_VIDEO_SUBGROUP,&GUID_VIDEO_POWERDOWN_TIMEOUT,t.dc))return false;
 GUID*g=nullptr;
 if(PowerGetActiveScheme(nullptr,&g)||!g)return false;
 bool current=IsEqualGUID(*g,t.plan);LocalFree(g);
 return !current||!PowerSetActiveScheme(nullptr,&t.plan);
}
constexpr auto themePath=L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
map<S,int> savedTheme;
bool changedTheme=false,changedNight=false,ranWall=false,ranStream=false;
void captureDesktop(){
 readTimeout();
 for(auto name:{L"AppsUseLightTheme",L"SystemUsesLightTheme"}){
   DWORD n=0,size=sizeof(n);
   auto r=RegGetValueW(HKEY_CURRENT_USER,themePath,name,RRF_RT_REG_DWORD,nullptr,&n,&size);
   if(!r||r==ERROR_FILE_NOT_FOUND)savedTheme.emplace(name,r?-1:int(n));
 }
}
bool theme(int value){
 if(savedTheme.size()!=2)return false;
 bool ok=true;
 for(auto&[name,old]:savedTheme){
   int n=value<0?old:value;
   auto r=n<0?RegDeleteKeyValueW(HKEY_CURRENT_USER,themePath,name.c_str()):
     RegSetKeyValueW(HKEY_CURRENT_USER,themePath,name.c_str(),REG_DWORD,&n,sizeof(n));
   if(r&&!(n<0&&r==ERROR_FILE_NOT_FOUND))ok=false;
 }
 SendMessageTimeoutW(HWND_BROADCAST,WM_SETTINGCHANGE,0,(LPARAM)L"ImmersiveColorSet",SMTO_ABORTIFHUNG,300,nullptr);
 return ok;
}
void restoreDesktop(){
 for(auto&id:touchedTimeout)if(!writeTimeout(savedTimeout.at(id)))warn(L"Check the screen timeout in Windows.");
 touchedTimeout.clear();
 if(changedTheme&&!theme(-1))warn(L"Check Windows colors.");
 if(changedNight&&(originalNight<0||!setQuiet(originalNight,true)))warn(L"Check Night light in Windows.");
 if(ranWall)warn(L"Restore Wallpaper Engine manually.");
 if(ranStream)warn(L"Browser tabs were left open.");
 changedTheme=changedNight=ranWall=ranStream=false;
}
bool stream(const Option&o){
 if(!webAddress(o.target))return false;
 S browser=o.data;
 if(!browser.empty()){
   if(!exe(browser)||!exists(browser)||browser.find(L'"')!=S::npos||
     (INT_PTR)ShellExecuteW(nullptr,L"open",browser.c_str(),(L"\""+o.target+L"\"").c_str(),nullptr,SW_SHOWNORMAL)<=32)return false;
 }else{
   wchar_t buf[2048];DWORD len=2048;
   if(AssocQueryStringW(ASSOCF_IS_PROTOCOL,ASSOCSTR_EXECUTABLE,o.target[4]=='s'?L"https":L"http",L"open",buf,&len)==S_OK)browser=buf;
   if(!launchApp(o.target))return false;
 }
 ranStream=true;
 if(!o.n[0])return true;
 for(int i=0;i<25&&waitAction(200);i++){
   HWND w=GetForegroundWindow();DWORD pid=0;GetWindowThreadProcessId(w,&pid);
   if(browser.empty()||!sameProgram(pid,browser)||i<3)continue;
   RECT r;MONITORINFO mon{};mon.cbSize=sizeof(mon);
   if(!GetWindowRect(w,&r)||!GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&mon))return false;
   if(EqualRect(&r,&mon.rcMonitor))return true;
   INPUT input[2]{};for(auto&key:input){key.type=INPUT_KEYBOARD;key.ki.wVk=VK_F11;}
   input[1].ki.dwFlags=KEYEVENTF_KEYUP;
   return GetForegroundWindow()==w&&SendInput(2,input,sizeof(INPUT))==2;
 }
 warn(L"Could not verify the foreground browser. Use F11 for fullscreen.");return false;
}
#include "wall_library.h"
// Resolve the saved target after profile display changes. Never reuse a
// Windows display suffix as a zero-based Wallpaper Engine monitor index.
BOOL CALLBACK listScreens(HMONITOR h,HDC,LPRECT,LPARAM data){
 MONITORINFOEXW info{};info.cbSize=sizeof(info);
 if(GetMonitorInfoW(h,&info))((vector<S>*)data)->push_back(info.szDevice);
 return TRUE;
}
int monitorIndex(const S&id){
 vector<S> screens;
 if(!EnumDisplayMonitors(nullptr,nullptr,listScreens,(LPARAM)&screens))return -1;
 for(auto&p:current().paths)if(identity(p)==id){
   DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
   source.header={DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,sizeof(source),p.sourceInfo.adapterId,p.sourceInfo.id};
   if(DisplayConfigGetDeviceInfo(&source.header))return -1;
   for(int i=0;i<int(screens.size());i++)if(matchApp(screens[i],source.viewGdiDeviceName))return i;
 }
 return -1;
}
bool wallpaper(const Option&o,const Preferences&pref){
 if(!pref.wall)return true;
 auto engine=[](S path){return matchApp(leaf(path),L"wallpaper32.exe")||matchApp(leaf(path),L"wallpaper64.exe");};
 S path=pref.engine;bool running=false;
 for(auto&[pid,file]:processes().paths)if(engine(file)&&(path.empty()||matchApp(file,path))){path=file;running=true;break;}
 if(path.empty())path=walls::installed();
 if(!engine(path)||!exists(path)||o.data.find(L'"')!=S::npos)return false;
 auto wd=path.substr(0,path.find_last_of(L'\\'));
 if(!running&&(!launchApp(path,wd)||!waitAction(3000)))return false;
 static LPCWSTR commands[]={L"openWallpaper -file",L"openPlaylist -playlist",L"openProfile -profile",L"pause",L"play",L"stop",L"mute",L"unmute",L"nextWallpaper",L"closeWallpaper",L"hideIcons",L"showIcons"};
 int n=o.n[0];S args=S(L"-control ")+commands[n];
 if(n<3)args+=L" \""+o.target+L"\"";
 if(!n&&!o.n[2]&&!o.data.empty())args+=L" -preset \""+o.data+L"\"";
 if(o.n[2]){
   int index=monitorIndex(o.data);if(index<0){warn(L"The selected wallpaper display is unavailable.");return false;}
   args+=L" -monitor "+to_wstring(index);
 }
 if(o.n[1]&&(n<=1||n==8||n==9))args+=L" -monitor "+to_wstring(o.n[1]-1);
 ranWall=true;
 return (INT_PTR)ShellExecuteW(nullptr,L"open",path.c_str(),args.c_str(),wd.c_str(),SW_SHOWNORMAL)>32;
}
bool desktopAction(const Option&o,const Preferences&pref){
 int n=o.n[0];
 switch(o.kind){
 case Streaming:return stream(o);
 case ThemeMode:changedTheme=true;return theme(n);
 case NightMode:changedNight=true;return setQuiet(n,true);
 case Wallpaper:return wallpaper(o,pref);
 case ScreenTime:{
   auto id=readTimeout();if(id.empty())return false;
   touchedTimeout.insert(id);auto t=savedTimeout.at(id);t.ac=t.dc=n*60;
   if(writeTimeout(t))return true;
   writeTimeout(savedTimeout.at(id));return false;
 }
 default:return false;
 }
}

#pragma once
bool waitAction(DWORD ms);
namespace activation {
struct Target {
 map<DWORD,S> paths;
 bool steam=false,foreground=true;
 HWND window=nullptr;
 int best=-1;
};
BOOL CALLBACK candidate(HWND w,LPARAM param){
 auto& target=*reinterpret_cast<Target*>(param);
 if(!target.paths.count(safety::ownerPid(w))||!IsWindowEnabled(w))return TRUE;
 auto ex=GetWindowLongPtrW(w,GWL_EXSTYLE);
 if(ex&(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE))return TRUE;
 wchar_t caption[512]{};
 if(!GetWindowTextW(w,caption,512))return TRUE;
 bool main=target.steam&&appswitch::steamWindowTitle(caption);
 if(target.steam&&!main)return TRUE;
 if(GetWindow(w,GW_OWNER)&&!(ex&WS_EX_APPWINDOW)&&!main)return TRUE;
 auto style=GetWindowLongPtrW(w,GWL_STYLE);
 bool visible=IsWindowVisible(w);
 // Hidden Chromium hosts are not restorable Steam UI. Let the client
 // create/show its main window through the Steam protocol instead.
 if(target.steam){
   DWORD cloaked=0;
   if(!visible||(SUCCEEDED(DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloaked,sizeof(cloaked)))&&cloaked))return TRUE;
 }
 if(!visible&&!main&&!(ex&WS_EX_APPWINDOW)&&(style&WS_CAPTION)!=WS_CAPTION)return TRUE;
 WINDOWPLACEMENT placement{sizeof(placement)};
 if(!GetWindowPlacement(w,&placement))return TRUE;
 auto r=placement.rcNormalPosition;
 auto width=r.right-r.left,height=r.bottom-r.top;
 if(!visible&&(width<160||height<90))return TRUE;
 int score=(visible?100:0)+(IsIconic(w)?0:5)+(ex&WS_EX_APPWINDOW?10:0)+
           min(50LL,max(0LL,(long long)width*height/20000));
 if(score>target.best){target.window=w;target.best=score;}
 return TRUE;
}
inline bool restore(Target&target){
 target.window=nullptr;target.best=-1;
 EnumWindows(candidate,(LPARAM)&target);
 auto w=target.window;
 if(!w)return false;
 DWORD pid=safety::ownerPid(w);
 auto item=target.paths.find(pid);
 if(item==target.paths.end())return false;
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
 if(!h)return false;
 bool verified=appswitch::equal(imagePath(h),item->second)&&appswitch::owned(h);
 CloseHandle(h);
 if(!verified||safety::ownerPid(w)!=pid)return false;
 if(IsIconic(w))ShowWindowAsync(w,SW_RESTORE);
 else if(!IsWindowVisible(w))ShowWindowAsync(w,SW_SHOW);
 if(IsWindowVisible(w)&&!IsIconic(w)){
   if(!target.foreground)return true;
   if(GetForegroundWindow()!=w){
     SetWindowPos(w,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_ASYNCWINDOWPOS|SWP_NOACTIVATE);
     SetForegroundWindow(w);
   }
   if(GetForegroundWindow()==w){
     safety::log(L"Foreground verified pid="+to_wstring(pid));return true;
   }
 }
 return false;
}
inline bool focus(const S&file,const appswitch::Snapshot&scan,const set<DWORD>&ids,bool foreground=true){
 S client=appswitch::steamClient(file);
 Target target;
 target.steam=!client.empty();target.foreground=foreground;
 auto update=[&](const appswitch::Snapshot&s){
   target.paths.clear();
   for(auto&[pid,path]:s.paths){
     if(target.steam?appswitch::equal(appswitch::steamClient(path),client):ids.count(pid)!=0)
       target.paths.emplace(pid,path);
   }
 };
 update(scan);
 safety::log(foreground?L"Request foreground":L"Request existing Steam window");
 if(target.steam){
   if(restore(target))return true;
   if(foreground)for(auto&[pid,path]:target.paths)if(appswitch::equal(path,client))AllowSetForegroundWindow(pid);
   safety::log(L"Request Steam main window");
   if(!launchApp(L"steam://open/main"))safety::log(L"Steam main command unavailable");
 }
 // Give tray clients time to create their window, including a new Steam helper.
 for(int i=0;i<(target.steam?32:10);i++){
   if(i&&!waitAction(125))return false;
   if(target.steam&&i&&i%4==0)update(processes());
   if(target.steam&&i==12&&(!target.window||!IsWindowVisible(target.window)||IsIconic(target.window))){
     safety::log(L"Steam main window absent, requesting Library");
     launchApp(L"steam://open/games");
   }
   if(restore(target))return true;
 }
 if(target.window&&IsWindowVisible(target.window)&&!IsIconic(target.window)){
   FlashWindow(target.window,TRUE);
   safety::log(L"Foreground not granted");
   warn(L"Windows did not bring "+leaf(file)+L" to the foreground.");
   return true;
 }else{
   safety::log(L"No restorable application window");
   warn(leaf(file)+L" has no restorable window. Check its tray menu.");
   return false;
 }
}
}

#pragma once
#include "shell_guard.h"
namespace safety {
bool logging=true;
void log(S message){
 if(!logging)return;
 SYSTEMTIME t{};GetLocalTime(&t);
 wchar_t stamp[64]{};
 swprintf(stamp,64,L"%04u-%02u-%02u %02u:%02u:%02u.%03u  ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
 for(auto&ch:message)if(ch<32)ch=L' ';
 S line=stamp+message.substr(0,512)+L"\r\n";
 char buf[2400];
 int bytes=WideCharToMultiByte(CP_UTF8,0,line.data(),int(line.size()),buf,sizeof(buf),nullptr,nullptr);
 if(!bytes)return;
 S path=logPath();
 WIN32_FILE_ATTRIBUTE_DATA a{};
 if(GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&a)&&
    (a.nFileSizeHigh||a.nFileSizeLow+DWORD(bytes)>1024*1024u))
   if(!MoveFileExW(path.c_str(),(path+L".old").c_str(),MOVEFILE_REPLACE_EXISTING))return;
 HANDLE f=CreateFileW(path.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                      OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
 if(f==INVALID_HANDLE_VALUE)return;
 DWORD written;WriteFile(f,buf,bytes,&written,nullptr);CloseHandle(f);
}
S shellStatus(){return L" shell="+to_wstring(desktopPid())+L" taskbar="+to_wstring(taskbarPid());}
S marker(){return dir+L"\\display-pending.dat";}
S notice(){return dir+L"\\stabilization-notice.dat";}
constexpr UINT watchID=115,noticeID=116;
bool pending=false;
void problem(S reason){
 log(L"Display issue: "+reason+shellStatus());
 auto prefs=preferences();
 if(prefs.stabilize)return;
 prefs.stabilize=true;
 if(!savePrefs(prefs)){
   log(L"Saving stabilization failed");warn(L"Could not enable display stabilization. Check Options.");return;
 }
 log(L"Display stabilization automatically enabled");
 pending=true;
 putText(notice(),reason);
 SetTimer(host,noticeID,500,nullptr);
}
void notifyChange(){
 if(!pending||busy)return;
 KillTimer(host,noticeID);pending=false;
 if(preferences().stabilize)
   info(L"Display stabilization was turned on after a display switch encountered a problem. This does not establish what caused it.\n\nFuture switches will wait for the displays to settle. You can turn this off in Options.");
 DeleteFileW(notice().c_str());
}
void start(){
 logging=preferences().logging;
 log(L"Core 0.9.6 started"+shellStatus());
 if(readText(marker())==L"DisplayChange1"){
   problem(L"Previous display operation interrupted");
   DeleteFileW(marker().c_str());
 }
 if(GetFileAttributesW(notice().c_str())!=INVALID_FILE_ATTRIBUTES)pending=true;
 if(pending)SetTimer(host,noticeID,500,nullptr);
}
ShellWatch shell;
ULONGLONG deadline=0;
void poll(){
 if(!deadline)return;
 auto now=GetTickCount64();
 if(now>deadline+10000){KillTimer(host,watchID);deadline=0;log(L"Shell observation expired");return;}
 bool lost=shell.sample(desktopPid());
 if(!lost&&shell.missing&&now>=deadline){deadline=now+1200;return;}
 if(lost||now>=deadline){
   KillTimer(host,watchID);deadline=0;
   log(L"Display follow-up"+shellStatus());
   if(lost)problem(L"Shell exited or restarted near display change");
 }
}
struct Change {
 bool stable;
 Change(size_t before,size_t after):stable(preferences().stabilize){
   poll();
   KillTimer(host,watchID);deadline=0;
   shell={desktopPid(),0};
   log(L"Display paths "+to_wstring(before)+L" -> "+to_wstring(after)+L" stabilization="+to_wstring(stable)+shellStatus());
   if(!putText(marker(),L"DisplayChange1"))log(L"Could not save interruption marker");
 }
 ~Change(){
   DeleteFileW(marker().c_str());
   log(L"Display operation ended"+shellStatus());
   deadline=GetTickCount64()+5000;
   SetTimer(host,watchID,500,nullptr);
 }
};
LONG submit(Layout&layout,bool persist=true){
 LONG result=apply(layout,persist);
 for(auto &p:layout.paths){
   auto i=p.sourceInfo.modeInfoIdx;
   if(i>=layout.modes.size())continue;
   const auto &src=layout.modes[i].sourceMode;
   auto rate=p.targetInfo.refreshRate;
   log(L"Target "+to_wstring(p.targetInfo.id)+L" "+to_wstring(src.width)+L"x"+to_wstring(src.height)+
       L" at "+to_wstring(src.position.x)+L","+to_wstring(src.position.y)+L" Hz="+
       to_wstring(rate.Numerator)+L"/"+to_wstring(rate.Denominator)+L" rotation="+to_wstring(p.targetInfo.rotation));
 }
 log(S(persist?L"Save layout":L"Preview layout")+L" result="+to_wstring(result)+shellStatus());
 return result;
}
}

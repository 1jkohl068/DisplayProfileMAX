#pragma once
#include "safety.h"
namespace safety {
inline DWORD ownerPid(HWND w){
 DWORD pid=0;if(w)GetWindowThreadProcessId(w,&pid);return pid;
}
inline DWORD desktopPid(){return ownerPid(GetShellWindow());}
inline DWORD taskbarPid(){return ownerPid(FindWindowW(L"Shell_TrayWnd",nullptr));}
inline bool protectedProcess(DWORD pid){
 return protectedPid(pid,desktopPid(),taskbarPid());
}
}

#pragma once
#include <psapi.h>
namespace safety {
void memory(HANDLE process,S role){
 PROCESS_MEMORY_COUNTERS_EX c{};c.cb=sizeof(c);
 if(GetProcessMemoryInfo(process,(PROCESS_MEMORY_COUNTERS*)&c,sizeof(c)))
   log(role+L" workingKiB="+to_wstring(c.WorkingSetSize/1024)+L" privateKiB="+
       to_wstring(c.PrivateUsage/1024)+L" peakWorkingKiB="+to_wstring(c.PeakWorkingSetSize/1024));
}
void sample(){
 if(!logging)return;
 memory(GetCurrentProcess(),L"Tray");
 DWORD pid=ownerPid(editorWindow());
 if(pid){
   HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
   if(h){memory(h,L"Editor");CloseHandle(h);}
 }
 MEMORYSTATUSEX ram{};ram.dwLength=sizeof(ram);
 if(GlobalMemoryStatusEx(&ram))log(L"RAM GiB="+to_wstring((ram.ullTotalPhys+(1ull<<29))>>30)+
  L" loadPercent="+to_wstring(ram.dwMemoryLoad)+L" displays="+to_wstring(GetSystemMetrics(SM_CMONITORS))+
  L" systemDpi="+to_wstring(GetDpiForSystem()));
}
void specs(){
 if(!logging)return;
 SYSTEM_INFO sys{};GetNativeSystemInfo(&sys);
 auto build=reg(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",L"CurrentBuildNumber");
 log(L"Windows build="+to_wstring(_wtoi(build.c_str()))+L" logicalCPUs="+to_wstring(sys.dwNumberOfProcessors)+
     L" architecture="+to_wstring(sys.wProcessorArchitecture));
 set<S> vendors;
 for(DWORD i=0;i<32;i++){
   DISPLAY_DEVICEW d{};d.cb=sizeof(d);
   if(!EnumDisplayDevicesW(nullptr,i,&d,0))break;
   if(!(d.StateFlags&DISPLAY_DEVICE_ACTIVE))continue;
   S id=d.DeviceID;
   vendors.insert(id.find(L"VEN_10DE")!=S::npos?L"NVIDIA":id.find(L"VEN_1002")!=S::npos?L"AMD":
     id.find(L"VEN_8086")!=S::npos?L"Intel":L"Other");
 }
 for(auto&v:vendors)log(L"Graphics vendor="+v);
 sample();
}
}

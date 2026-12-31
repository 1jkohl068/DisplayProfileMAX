#pragma once
#include "shell_guard.h"
#include "client_paths.h"
namespace appswitch {
inline const S& discordRoot(){
 static const S path=[](){
   wchar_t dir[MAX_PATH]{};
   if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,dir)))return S{};
   return S(dir)+L"\\Discord\\";
 }();
 return path;
}
}
#include "app_groups.h"
S imagePath(HANDLE h) {
  wchar_t b[32768];
  DWORD n = 32768;
  return QueryFullProcessImageNameW(h, 0, b, &n) ? S(b, n) : L"";
}
#include <winver.h>
namespace appswitch {
inline uint64_t creation(HANDLE h){
  FILETIME t{},exit{},kernel{},user{};
  if(!GetProcessTimes(h,&t,&exit,&kernel,&user))return 0;
  return (uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime;
}
inline bool owned(HANDLE process){
  HANDLE token=nullptr;
  if(!OpenProcessToken(process,TOKEN_QUERY,&token))return false;
  BYTE user[SECURITY_MAX_SID_SIZE+sizeof(TOKEN_USER)]{};
  DWORD bytes=0;
  bool ok=GetTokenInformation(token,TokenUser,user,sizeof(user),&bytes);
  CloseHandle(token);
  if(!ok)return false;
  static const auto own=[](){
    vector<BYTE> data(SECURITY_MAX_SID_SIZE+sizeof(TOKEN_USER));
    DWORD n=0;HANDLE h=nullptr;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&h))return vector<BYTE>{};
    if(!GetTokenInformation(h,TokenUser,data.data(),DWORD(data.size()),&n))data.clear();
    CloseHandle(h);return data;
  }();
  return !own.empty()&&EqualSid(((TOKEN_USER*)user)->User.Sid,((const TOKEN_USER*)own.data())->User.Sid);
}
inline bool allowed(const S&path){
  static const S windows=[](){wchar_t b[MAX_PATH]{};GetWindowsDirectoryW(b,MAX_PATH);return S(b)+L"\\";}();
  return exe(path)&&!under(path,windows)&&!sharedHost(path)&&!equal(path,core)&&!equal(path,ui);
}
inline bool safeProcess(HANDLE h){
  BOOL critical=TRUE;
  return !safety::protectedProcess(GetProcessId(h))&&IsProcessCritical(h,&critical)&&!critical&&owned(h);
}
inline Product readProduct(const S&file){
  DWORD dummy=0,n=GetFileVersionInfoSizeW(file.c_str(),&dummy);
  if(!n||n>4*1024*1024)return {};
  vector<BYTE> data(n);
  if(!GetFileVersionInfoW(file.c_str(),0,n,data.data()))return {};
  struct Translation{WORD lang,code;};
  UINT bytes=0;void* value=nullptr;
  if(!VerQueryValueW(data.data(),L"\\VarFileInfo\\Translation",&value,&bytes)||bytes<sizeof(Translation))return {};
  auto t=*(Translation*)value;
  auto field=[&](LPCWSTR name){
    wchar_t key[128]{};swprintf(key,128,L"\\StringFileInfo\\%04x%04x\\%ls",t.lang,t.code,name);
    void* ptr=nullptr;UINT length=0;
    if(!VerQueryValueW(data.data(),key,&ptr,&length)||!length||length>1024)return S{};
    return S((wchar_t*)ptr,wcsnlen((wchar_t*)ptr,length));
  };
  return {field(L"CompanyName"),field(L"ProductName")};
}
inline vector<Group> groupApps(const vector<Member>&members){
  map<S,Product,IgnoreCase> cache;
  return groups(members,[&](const S&file){
    auto item=cache.try_emplace(file);
    if(item.second)item.first->second=readProduct(file);
    return item.first->second;
  });
}
}
// Only inspect the current Windows session. Remember inaccessible image
// names so that an incomplete scan never counts as proof an app is absent.
appswitch::Snapshot processes(vector<appswitch::Member>*members=nullptr) {
  appswitch::Snapshot scan;
  DWORD session;
  if (!ProcessIdToSessionId(GetCurrentProcessId(), &session))
    return scan;
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE)
    return scan;
  PROCESSENTRY32W p{sizeof(p)};
  BOOL more = Process32FirstW(snap, &p);
  while (more) {
    DWORD pid = p.th32ProcessID, s;
    if (pid) {
      if (!ProcessIdToSessionId(pid, &s))
        scan.unreadable.insert(p.szExeFile);
      else if (s == session) {
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        S path;
        if (h) {
          path = imagePath(h);
          if(members&&appswitch::allowed(path)&&appswitch::safeProcess(h)){
            auto born=appswitch::creation(h);
            if(born)members->push_back({pid,p.th32ParentProcessID,born,path});
          }
          CloseHandle(h);
        }
        if (exe(path))
          scan.paths.emplace_back(pid, path);
        else
          scan.unreadable.insert(p.szExeFile);
      }
    }
    more = Process32NextW(snap, &p);
  }
  scan.complete = GetLastError() == ERROR_NO_MORE_FILES;
  CloseHandle(snap);
  return scan;
}


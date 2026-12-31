#pragma once
#include <atomic>
#include <memory>
#include <thread>
#include "app_groups.h"
namespace installedApps {
using Catalog=map<S,S,appswitch::IgnoreCase>;
inline bool drivePath(const S& p){
 return p.size()>3 && ((p[0]>=L'A'&&p[0]<=L'Z')||(p[0]>=L'a'&&p[0]<=L'z')) &&
   p[1]==L':'&&p[2]==L'\\'&&clean(p)&&p.find_first_of(L"/:*?\"<>|",2)==S::npos &&
   p.find(L"\\..\\")==S::npos;
}
inline bool candidate(const S& p){
 if(!drivePath(p)||!appswitch::equal(p.substr(p.size()-4),L".exe")||appswitch::sharedHost(p))return false;
 auto name=p.substr(p.rfind(L'\\')+1);
 return !appswitch::equal(name,L"update.exe")&&!appswitch::equal(name,L"setup.exe")&&
        !appswitch::equal(name.substr(0,5),L"unins");
}
#ifdef _WIN32
// Check every component before descending, including redirected Start menus.
inline bool local(const S& p,bool folder=false){
 if(!drivePath(p)||GetDriveTypeW(p.substr(0,3).c_str())!=DRIVE_FIXED)return false;
 for(size_t pos=3;;){
   pos=p.find(L'\\',pos);
   auto flags=GetFileAttributesW(p.substr(0,pos).c_str());
   if(flags==INVALID_FILE_ATTRIBUTES||(flags&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)))return false;
   if(pos==S::npos)return bool(flags&FILE_ATTRIBUTE_DIRECTORY)==folder;
   ++pos;
 }
}
struct Scan {
 std::atomic<bool> cancel{false},done{false};
 Catalog results;
 void add(S file,S name){
   if(!candidate(file)||results.count(file)||!local(file))return;
   results.emplace(file,name.empty()?leaf(file):name);
 }
 void shortcuts(const S& dir,int depth){
   if(depth>12||cancel||!local(dir,true))return;
   WIN32_FIND_DATAW item{};
   HANDLE h=FindFirstFileW((dir+L"\\*").c_str(),&item);
   if(h==INVALID_HANDLE_VALUE)return;
   do{
     if(cancel)break;
     S name=item.cFileName;
     if(name==L"."||name==L".."||(item.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)))continue;
     S path=dir+L"\\"+name;
     if(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){shortcuts(path,depth+1);continue;}
     if(name.size()<5||!appswitch::equal(name.substr(name.size()-4),L".lnk"))continue;
     ComPtr<IShellLinkW> link;
     ComPtr<IPersistFile> source;
     if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))||
        FAILED(link.As(&source))||FAILED(source->Load(path.c_str(),STGM_READ)))continue;
     // Never Resolve, run, or copy arguments from a shortcut.
     wchar_t file[1026]{},arguments[512]{};
     if(link->GetPath(file,1026,nullptr,SLGP_RAWPATH)!=S_OK||
        FAILED(link->GetArguments(arguments,512))||*arguments)continue;
     add(file,name.substr(0,name.size()-4));
   }while(FindNextFileW(h,&item));
   FindClose(h);
 }
 void registrations(HKEY root,REGSAM view){
   HKEY key;
   if(RegOpenKeyExW(root,L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths",0,KEY_READ|view,&key))return;
   for(DWORD i=0;!cancel;++i){
     wchar_t name[256]{},value[1026]{};
     DWORD length=256,bytes=sizeof(value);
     if(RegEnumKeyExW(key,i,name,&length,nullptr,nullptr,nullptr,nullptr))break;
     if(RegGetValueW(key,name,nullptr,RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ,nullptr,value,&bytes))continue;
     S path=value;
     if(path.size()>2&&path.front()==L'"'&&path.back()==L'"')path=path.substr(1,path.size()-2);
     add(path,L"");
   }
   RegCloseKey(key);
 }
 void run(){
   if(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))){
     for(auto id:{CSIDL_PROGRAMS,CSIDL_COMMON_PROGRAMS}){
       wchar_t dir[MAX_PATH]{};
       if(SHGetFolderPathW(nullptr,id|CSIDL_FLAG_DONT_VERIFY,nullptr,SHGFP_TYPE_CURRENT,dir)==S_OK)
         shortcuts(dir,0);
     }
     CoUninitialize();
   }
   for(HKEY root:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE})
     for(auto view:{KEY_WOW64_64KEY,KEY_WOW64_32KEY})if(!cancel)registrations(root,view);
   done=true;
 }
};
#endif
}

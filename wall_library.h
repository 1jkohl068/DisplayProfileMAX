#pragma once
// Discover installed projects locally. Steam can place Workshop content
// and the engine itself on a different drive from the Steam client.
#include <filesystem>
#include <fstream>
namespace walls{
namespace fs=std::filesystem;
inline S read(const fs::path&path){
 std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return {};
 auto n=in.tellg();if(n<=0||n>4*1024*1024)return {};
 string bytes(size_t(n),' ');in.seekg(0);if(!in.read(bytes.data(),n))return {};
 S out(bytes.size(),0);
 int size=MultiByteToWideChar(CP_UTF8,0,bytes.data(),int(bytes.size()),out.data(),int(out.size()));
 out.resize(size);return out;
}
inline S value(const S&json,S key){
 size_t pos=0;
 while((pos=json.find(L"\""+key+L"\"",pos))!=S::npos){
   pos+=key.size()+2;auto colon=json.find_first_not_of(L" \t\r\n",pos);
   if(colon==S::npos||json[colon]!=':')continue;
   auto start=json.find_first_not_of(L" \t\r\n",colon+1);
   if(start==S::npos||json[start]!='"')continue;
   S s;
   for(auto i=start+1;i<json.size();i++){
     wchar_t c=json[i];if(c=='"')return s;
     if(c=='\\'&&i+1<json.size()){
       c=json[++i];
       if(c=='u'&&i+4<json.size()){
         wchar_t*end=nullptr;auto hex=json.substr(i+1,4);
         auto code=wcstol(hex.c_str(),&end,16);
         if(end==hex.c_str()+4){c=wchar_t(code);i+=4;}
       }
     }
     s+=c;
   }
 }
 return {};
}
inline set<fs::path> libraries(){
 set<fs::path> roots;
 auto steam=reg(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath");
 if(steam.empty())return roots;
 auto base=fs::path(steam)/L"steamapps";roots.insert(base);
 S s=read(base/L"libraryfolders.vdf");size_t pos=0;
 while((pos=s.find(L"\"path\"",pos))!=S::npos){
   auto a=s.find(L'"',pos+6);if(a==S::npos)break;
   auto b=s.find(L'"',a+1);if(b==S::npos)break;
   S path=s.substr(a+1,b-a-1);pos=b+1;
   for(size_t i=0;(i=path.find(L"\\\\",i))!=S::npos;i++)path.erase(i,1);
   if(path.size()>2&&path[1]==':')roots.insert(fs::path(path)/L"steamapps");
 }
 return roots;
}
inline S installed(){
 for(auto&base:libraries())for(auto file:{L"wallpaper64.exe",L"wallpaper32.exe"}){
   auto path=base/L"common"/L"wallpaper_engine"/file;
   if(exists(path.wstring()))return path.wstring();
 }
 return {};
}
}

#pragma once
#include "app_groups.h"
namespace appswitch {
// Only recognize version folders immediately inside this user's standard
// Discord installation. Never infer a client from a filename alone.
inline bool discordPath(const S&file,const S&root) {
 if(root.empty()||!under(file,root))return false;
 S part=file.substr(root.size());
 if(equal(part,L"Discord.exe"))return true;
 auto slash=part.find(L'\\');
 if(slash==S::npos||!equal(part.substr(slash+1),L"Discord.exe"))return false;
 S dir=part.substr(0,slash);
 if(equal(dir,L"phoenix"))return true;
 auto dash=dir.find(L'-');
 if(dash==S::npos||(!equal(dir.substr(0,dash),L"app")&&!equal(dir.substr(0,dash),L"phoenix")))return false;
 bool digit=false;int dots=0;
 for(size_t i=dash+1;i<dir.size();i++){
   auto c=dir[i];
   if(c==L'.'&&digit){dots++;digit=false;}
   else if(c>=L'0'&&c<=L'9')digit=true;
   else return false;
 }
 return digit&&dots>=1;
}
struct ClientPath {S file;bool ambiguous=false;};
inline ClientPath resolveDiscord(const S&saved,const S&root,const Snapshot&scan) {
 if(!discordPath(saved,root))return {saved};
 set<S,IgnoreCase> found;
 for(const auto&entry:scan.paths){
   if(equal(saved,entry.second))return {saved};
   if(discordPath(entry.second,root))found.insert(entry.second);
 }
 if(found.size()==1)return {*found.begin()};
 return {saved,found.size()>1};
}
inline S steamClient(const S&file) {
 S name=file.substr(file.find_last_of(L'\\')+1);
 if(equal(name,L"steam.exe"))return file;
 if(!equal(name,L"steamwebhelper.exe"))return {};
 S parent=folderOf(file);
 while(parent.size()>3){
   parent.pop_back();
   if(equal(parent.substr(parent.find_last_of(L'\\')+1),L"bin"))return folderOf(parent)+L"steam.exe";
   parent=folderOf(parent);
 }
 return {};
}
// An ordinary Open app rule must reveal Steam when it only has a tray icon.
// Undo never raises a client that was already running.
inline bool requestExistingWindow(bool recovering,bool foreground,const S& client){
 return !recovering&&(foreground||!client.empty());
}
inline bool steamWindowTitle(const S&caption){
 return equal(caption,L"Steam")||equal(caption,L"Steam - Library")||equal(caption,L"Steam - Store");
}
}

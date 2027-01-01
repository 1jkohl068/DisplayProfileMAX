#pragma once
// The profile file carries intent only. Recovery data stays on this machine.
namespace displayMemory {
S path(){return dir+L"\\previous-displays-v1.dat";}
S pending(){return dir+L"\\shutdown-restore.pending";}
States saved;
bool damaged=false;
Layout enforced;
States enforcedModes;
void release(){
 KillTimer(host,81);
 enforced={};enforcedModes.clear();
}
void arm(){
 release();
 auto target=current();
 auto states=observe(target);
 if(states.empty()||states.size()!=target.paths.size())return;
 enforced=move(target);enforcedModes=move(states);
}
vector<Screen> screens(const States& modes){
 vector<Screen> result;
 for(auto &[id,d]:modes){
   auto pos=d.desktop.position;
   result.push_back({id,L"",int(d.source),pos.x,pos.y,int(d.desktop.width),
     int(d.desktop.height),int(d.rotation),d.rate.Numerator,d.rate.Denominator});
 }
 return result;
}
void loadHome(){
 if(!exists(path()))return;
 saved=remembered(path());
 WIN32_FILE_ATTRIBUTE_DATA a{};
 if(!GetFileAttributesExW(path().c_str(),GetFileExInfoStandard,&a)||a.nFileSizeHigh||
    a.nFileSizeLow!=saved.size()*sizeof(DisplayState)||!validHome(screens(saved))){
   saved.clear();damaged=true;safety::log(L"Restore point invalid");return;
 }
 safety::log(L"Loaded previous displays count="+to_wstring(saved.size()));
}
bool store(const States& states){
 if(states.empty()){
   if(!DeleteFileW(path().c_str())&&GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
 }else{
   if(!validHome(screens(states)))return false;
   vector<DisplayState> data;
   for(auto& entry:states)data.push_back(entry.second);
   if(!writeData(path(),data.data(),DWORD(data.size()*sizeof(DisplayState))))return false;
 }
 saved=states;damaged=false;
 safety::log(L"Stored previous displays count="+to_wstring(saved.size()));
 return true;
}
bool capture(const States& modes){
 if(!saved.empty())return true;
 safety::log(L"Display baseline active="+to_wstring(modes.size())+L" detected="+to_wstring(detect().size()));
 if(!damaged&&store(modes))return true;
 safety::log(L"Could not create a safe display restore point");
 warn(L"Could not save previous displays. No layout change made. Check the data folder or save a fixed Default layout.");
 return false;
}
void consumed(){
 if(!store({}))warn(L"Could not clear the saved display restore point.");
 DeleteFileW(pending().c_str());
}
}

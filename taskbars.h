#pragma once
namespace bars {
struct State {
 map<S,bool> original;
 set<S> touched;
 void merge(const State& other){
   original.insert(other.original.begin(),other.original.end());
   touched.insert(other.touched.begin(),other.touched.end());
 }
} state;

// Match a shell-owned bar to a display path, never to its position in a list.
BOOL CALLBACK collect(HWND w,LPARAM param){
 wchar_t name[64]{};
 GetClassNameW(w,name,64);
 if(wcscmp(name,L"Shell_TrayWnd")&&wcscmp(name,L"Shell_SecondaryTrayWnd"))return TRUE;
 if(!safety::desktopPid()||safety::ownerPid(w)!=safety::desktopPid())return TRUE;
 MONITORINFOEXW m{};m.cbSize=sizeof(m);
 if(GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONULL),&m)){
   auto& found=*reinterpret_cast<map<S,HWND>*>(param);
   if(!found.emplace(m.szDevice,w).second)found[m.szDevice]=nullptr;
 }
 return TRUE;
}
map<S,HWND> available(){
 map<S,HWND> found,result;
 EnumWindows(collect,(LPARAM)&found);
 map<S,vector<S>> paths;
 for(auto&p:current().paths){
   DISPLAYCONFIG_SOURCE_DEVICE_NAME d{};
   d.header={DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,sizeof(d),p.sourceInfo.adapterId,p.sourceInfo.id};
   if(!DisplayConfigGetDeviceInfo(&d.header))paths[d.viewGdiDeviceName].push_back(identity(p));
 }
 for(auto&[device,ids]:paths)if(ids.size()==1&&!ids.front().empty()&&found[device])
    result[ids.front()]=found[device];
 return result;
}
void capture(){
 for(auto&[id,w]:available())state.original.emplace(id,!!IsWindowVisible(w));
}
bool change(const S&id,bool show){
 auto w=available()[id];
 if(!w)return false;
 bool visible=IsWindowVisible(w);
 if(visible==show)return true;
 state.original.emplace(id,visible);
 state.touched.insert(id);
 if(!ShowWindowAsync(w,show?SW_SHOWNA:SW_HIDE))return false;
 for(int i=0;i<20;i++){
   Sleep(25);
   if(IsWindow(w)&&!!IsWindowVisible(w)==show)return true;
 }
 return false;
}
void restore(){
 auto pending=state.touched;
 for(auto&id:pending){
   if(change(id,state.original.at(id)))state.touched.erase(id);
   else warn(L"Taskbar unavailable. Check Windows taskbar settings and connected displays.");
 }
}
}

#pragma once
namespace devices {
set<S> screens,candidate;
set<HANDLE> slots,online;
set<pair<USHORT,USHORT>> watching;
bool enabled=false;
PuckEdges puck;
set<S> present(){
 set<S> ids;for(auto&m:detect())ids.insert(m.screen.id);return ids;
}
void displaysChanged(){
 if(busy)return;
 auto now=present();
 if(now.empty()||now==screens){candidate.clear();return;}
 if(candidate!=now){candidate=now;return;}
 auto prior=screens;screens=now;candidate.clear();
 if(prior.empty())return;
 for(int i=0;i<int(profiles.size());i++)for(auto&o:profiles[i].options)
   if(o.kind==DisplayEvent&&prior.count(o.target)!=now.count(o.target)&&now.count(o.target)==size_t(!o.n[0])){
     activate(i,L"display detection");return;
   }
}
void state(HANDLE h,bool on){
 bool was=!online.empty();
 if(on)online.insert(h);else online.erase(h);
 if(was==!online.empty())return;
 if(puck.observe(!online.empty(),GetTickCount64()))SetTimer(host,99,350,nullptr);
 else KillTimer(host,99);
}
// Watch Valve HID collections only. A plugged-in receiver is not evidence
// that a controller is awake. No HID writes or exclusive handles.
void scan(){
 set<pair<USHORT,USHORT>> wanted;
 set<HANDLE> found;
 if(enabled){
   UINT count=0,sz=sizeof(RAWINPUTDEVICELIST);
   if(GetRawInputDeviceList(nullptr,&count,sz)!=0)return;
   vector<RAWINPUTDEVICELIST> list(count);
   if(count&&GetRawInputDeviceList(list.data(),&count,sz)==UINT(-1))return;
   for(auto&d:list)if(d.dwType==RIM_TYPEHID){
     RID_DEVICE_INFO info{};UINT size=info.cbSize=sizeof(info);
     if(GetRawInputDeviceInfoW(d.hDevice,RIDI_DEVICEINFO,&info,&size)==UINT(-1))continue;
     auto&hid=info.hid;
     if(hid.dwVendorId!=0x28de||hid.dwProductId<0x1302||hid.dwProductId>0x1304||hid.usUsagePage<0xff00)continue;
     wanted.emplace(hid.usUsagePage,hid.usUsage);found.insert(d.hDevice);
   }
 }
 for(auto h:slots)if(!found.count(h))state(h,false);
 slots=move(found);
 for(auto key:watching)if(!wanted.count(key)){
   RAWINPUTDEVICE d{key.first,key.second,RIDEV_REMOVE,nullptr};
   RegisterRawInputDevices(&d,1,sizeof(d));
 }
 for(auto key:wanted)if(!watching.count(key)){
   RAWINPUTDEVICE d{key.first,key.second,RIDEV_INPUTSINK|RIDEV_DEVNOTIFY,host};
   if(!RegisterRawInputDevices(&d,1,sizeof(d))){notify(L"Steam Controller detection unavailable.");return;}
 }
 watching=move(wanted);
}
void input(HRAWINPUT h){
 if(!enabled)return;
 UINT len=0,hs=sizeof(RAWINPUTHEADER);
 if(GetRawInputData(h,RID_INPUT,nullptr,&len,hs)!=0||len>65536||len<sizeof(RAWINPUTHEADER)+8)return;
 vector<BYTE> buf(len);
 if(GetRawInputData(h,RID_INPUT,buf.data(),&len,hs)!=len)return;
 auto*r=(RAWINPUT*)buf.data();auto handle=r->header.hDevice;
 if(r->header.dwType!=RIM_TYPEHID||!slots.count(handle))return;
 auto&hid=r->data.hid;
 if(hid.dwSizeHid<2||hid.dwCount>(len-hs-8)/hid.dwSizeHid)return;
 for(UINT i=0;i<hid.dwCount;i++){
   auto p=hid.bRawData+i*hid.dwSizeHid;
   int n=puckReport(p[0],p[1]);if(n>=0)state(handle,n!=0);
 }
}
void configure(){
 for(int n:{97,98,99})KillTimer(host,n);
 bool wasEnabled=enabled;
 enabled=preferences().puck;
 if(!enabled){puck={};online.clear();}
 else if(!wasEnabled)puck.start(GetTickCount64());
 scan();
 if(enabled){SetTimer(host,98,2000,nullptr);if(puck.observe(!online.empty(),GetTickCount64()))SetTimer(host,99,350,nullptr);}
 if(any_of(profiles.begin(),profiles.end(),[](auto&p){return uses(p,DisplayEvent);})){
   screens=present();candidate.clear();SetTimer(host,97,1500,nullptr);
 }
}
void edge(){
 if(busy)return;
 KillTimer(host,99);
 if(!enabled||!puck.commit(!online.empty()))return;
 auto v=preferences();
 if(v.puck)activate(named(profiles,puck.connected?v.connected:v.disconnected),L"Steam Controller");
}
}
void configureAll(){automatic::configure();devices::configure();profileRules::configure();}
bool restoreBackup(){
 Backup b;if(busy||!parseBackup(readText(settings+L".restore"),b))return false;
 Backup old{preferences(),systemKeys,readOrder(),startup(),profiles};
 auto persist=[](const Backup&v){
   return writeData(keysFile(),&v.keys,sizeof(v.keys))&&writeData(featureFile(),&v.order,sizeof(v.order))&&
      savePrefs(v.prefs)&&setStartup(v.startup)&&save(settings,v.profiles);
 };
 if(replaceBindings(b.profiles,b.keys,true,0,[&](){
    if(persist(b))return true;
    if(!persist(old))notify(L"Rollback incomplete. Check options and shortcuts.");
    return false;
 })!=1)return false;
 displayMemory::release();forgetSwitch();profiles=b.profiles;active=0;previous=-1;restored=false;lastSteam=0;last.clear();
 appearance::dark=b.prefs.dark;safety::logging=b.prefs.logging;configureAll();return true;
}

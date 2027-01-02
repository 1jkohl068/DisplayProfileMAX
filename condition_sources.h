#pragma once
#include <roapi.h>
#include <winstring.h>
#include <windows.devices.enumeration.h>
#include <future>
namespace profileRules {
struct DevicesResult{bool ok=false;Devices list;};
struct StringHandle{
 HSTRING h=nullptr;
 ~StringHandle(){WindowsDeleteString(h);}
 S value(){return h?WindowsGetStringRawBuffer(h,nullptr):L"";}
};
// Query paired endpoints, including BLE HID devices. Never pair or initiate a connection.
inline DevicesResult bluetooth(bool connected){
 using namespace ABI::Windows::Devices::Enumeration;
 if(FAILED(RoInitialize(RO_INIT_MULTITHREADED)))return {};
 struct End{~End(){RoUninitialize();}} end;
 StringHandle klass,query;
 S type=L"Windows.Devices.Enumeration.DeviceInformation";
 S filter=LR"((System.Devices.Aep.ProtocolId:="{e0cbf06c-cd8b-4647-bb8a-263b43f0f974}" OR System.Devices.Aep.ProtocolId:="{bb7bb05e-5972-42b5-94fc-76eaa7084d49}") AND System.Devices.Aep.IsPaired:=System.StructuredQueryType.Boolean#True)";
 if(connected)filter+=L" AND System.Devices.Aep.IsConnected:=System.StructuredQueryType.Boolean#True";
 ComPtr<IDeviceInformationStatics2> factory;
 if(FAILED(WindowsCreateString(type.data(),type.size(),&klass.h))||
    FAILED(WindowsCreateString(filter.data(),filter.size(),&query.h))||
    FAILED(RoGetActivationFactory(klass.h,IID_PPV_ARGS(&factory))))return {};
 ComPtr<ABI::Windows::Foundation::IAsyncOperation<DeviceInformationCollection*>> op;
 if(FAILED(factory->FindAllAsyncWithKindAqsFilterAndAdditionalProperties(query.h,nullptr,DeviceInformationKind_AssociationEndpoint,&op)))return {};
 ComPtr<IAsyncInfo> info;
 if(FAILED(op.As(&info)))return {};
 AsyncStatus state=Started;
 for(int i=0;i<150&&state==Started;i++){
   if(FAILED(info->get_Status(&state)))return {};
   if(state==Started)Sleep(20);
 }
 if(state!=Completed){info->Cancel();return {};}
 ComPtr<ABI::Windows::Foundation::Collections::IVectorView<DeviceInformation*>> items;
 unsigned n=0;
 if(FAILED(op->GetResults(&items))||FAILED(items->get_Size(&n)))return {};
 DevicesResult result;
 for(unsigned i=0;i<n;i++){
  ComPtr<IDeviceInformation> d;StringHandle id,name;
  if(FAILED(items->GetAt(i,&d))||FAILED(d->get_Id(&id.h))||FAILED(d->get_Name(&name.h)))return {};
  result.list.emplace_back(id.value(),name.value());
 }
 result.ok=true;return result;
}
struct Sample{
 SYSTEMTIME time{};
 SYSTEM_POWER_STATUS power{};
 bool knownPower=false,gamepad=false,knownPad=true,knownApps=false,knownDisplays=false;
 appswitch::Snapshot scan;
 set<S> screens;
 DevicesResult bt;
 S speaker,mic;
 DWORD foreground=0;
 Truth full=Unknown;
 int idle=-1;
 Sample(const Rules&rules){
   GetLocalTime(&time);
   bool use[Count]{};
   for(auto&r:rules)if(r.enabled)for(auto&t:r.terms)use[t.kind]=true;
   if(use[Speakers]||use[Microphone]){
    auto endpoint=enumerator();
    for(auto kind:{Speakers,Microphone})if(use[kind]&&endpoint){
     ComPtr<IMMDevice> device;
     if(SUCCEEDED(endpoint->GetDefaultAudioEndpoint(kind==Speakers?eRender:eCapture,eConsole,&device)))
       (kind==Speakers?speaker:mic)=deviceId(device.Get());
    }
   }
   if(use[Idle]){
    LASTINPUTINFO input{sizeof(input),0};
    if(GetLastInputInfo(&input))idle=(GetTickCount()-input.dwTime)/60000;
   }
   if(use[Focused]||use[Fullscreen]){
    HWND window=GetForegroundWindow();
    if(window){
     GetWindowThreadProcessId(window,&foreground);
     RECT r{};MONITORINFO monitor{};monitor.cbSize=sizeof(monitor);
     if(GetWindowRect(window,&r)&&GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor))
       full=truth(window!=GetShellWindow()&&window!=GetDesktopWindow()&&!IsIconic(window)&&EqualRect(&r,&monitor.rcMonitor));
    }
   }
   if(use[AC]||use[Battery]||use[ChargeBelow]||use[Charging])knownPower=GetSystemPowerStatus(&power)&&power.ACLineStatus<=1;
   if(use[Running]||use[Stopped]||use[Focused]){scan=processes();knownApps=scan.complete;}
   if(use[ScreenOn]||use[ScreenOff]||use[DisplayCount]){
     auto layout=current();knownDisplays=!layout.paths.empty();
     for(auto&p:layout.paths){auto id=identity(p);if(id.empty())knownDisplays=false;else screens.insert(id);}
   }
   if(use[Pad]||use[NoPad])for(DWORD slot=0;slot<4;++slot){
     XINPUT_STATE s{};DWORD status=XInputGetState(slot,&s);
     if(status==ERROR_SUCCESS){gamepad=true;knownPad=true;break;}
     if(status!=ERROR_DEVICE_NOT_CONNECTED)knownPad=false;
   }
 }
 Truth check(const Term&t)const{
   int now=time.wHour*60+time.wMinute;
   switch(t.kind){
   case Running:case Stopped:{
     for(auto&[pid,file]:scan.paths)if(appswitch::equal(file,t.id))return truth(t.kind==Running);
     if(!knownApps||scan.unreadable.count(leaf(t.id)))return Unknown;
     return truth(t.kind==Stopped);
   }
   case Focused:
    for(auto&[pid,file]:scan.paths)if(pid==foreground)return truth(appswitch::equal(file,t.id));
    return Unknown;
   case Fullscreen:return full;
   case Idle:return idle<0?Unknown:truth(idle>=t.a);
   case ChargeBelow:return knownPower&&power.BatteryLifePercent<=100&&!(power.BatteryFlag&128)?truth(power.BatteryLifePercent<t.a):Unknown;
   case Charging:return knownPower&&power.BatteryFlag!=255&&!(power.BatteryFlag&128)?truth(power.BatteryFlag&8):Unknown;
   case DisplayCount:return knownDisplays?truth(int(screens.size())==t.a):Unknown;
   case Speakers:case Microphone:{
    const auto& endpoint=t.kind==Speakers?speaker:mic;
    return endpoint.empty()?Unknown:truth(appswitch::equal(t.id,endpoint));
   }
   case At:return truth(now==t.a);
   case Between:return truth(between(now,t.a,t.b));
   case Day:return truth(time.wDayOfWeek==t.a);
   case Weekday:case Weekend:return truth((time.wDayOfWeek>0&&time.wDayOfWeek<6)==(t.kind==Weekday));
   case Connected:case Disconnected:
    if(!bt.ok)return Unknown;
    return truth(any_of(bt.list.begin(),bt.list.end(),[&](auto&d){return appswitch::equal(d.first,t.id);})==(t.kind==Connected));
   case Pad:case NoPad:return knownPad?truth(gamepad==(t.kind==Pad)):Unknown;
   case ScreenOn:case ScreenOff:return knownDisplays?truth(bool(screens.count(t.id))==(t.kind==ScreenOn)):Unknown;
   case AC:case Battery:return knownPower?truth((power.ACLineStatus==1)==(t.kind==AC)):Unknown;
   default:return Unknown;
   }
 }
};
inline bool needsBT(const Rule&r){
 return r.enabled&&any_of(r.terms.begin(),r.terms.end(),[](auto&t){return t.kind==Connected||t.kind==Disconnected;});
}
}

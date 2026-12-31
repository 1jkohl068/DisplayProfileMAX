#pragma once
// IDs persist in both exported profiles and local builder preferences.
enum Feature {Basics=1, Displays, Bluetooth, Apps, Review, Sound, Steam,
  Trigger, WindowPos, Hdr, ModeOverride, MicInput, Volume, Controller, Power,
  Script, Rgb, Schedule, Brightness, Deck, Cycle, Quiet, Streaming, ScreenTime, Temporary, ThemeMode, NightMode, Wallpaper, DisplayEvent, Chain, Condition, Delay, Taskbar, EndFeature};
struct FeatureInfo {const wchar_t *name, *help;};
inline FeatureInfo featureInfo(int kind){
 static constexpr FeatureInfo data[]={
 {L"",L""},
 {L"Name and shortcut",L""},
 {L"Choose active and primary displays",L"Turn monitors on or off and choose the primary display."},
 {L"Connect a Bluetooth device",L"Reconnect a paired headset, controller or other supported device."},
 {L"Open or close apps",L"Open a program once, close its windows or quit the app and its background processes."},
 {L"Review profile",L""},
 {L"Choose speakers or headphones",L"Set the default playback and communications output."},
 {L"Steam and Big Picture",L"Open or exit Steam, or enter or leave Big Picture mode."},
 {L"Switch when an app starts or exits",L"Watch a program and apply this profile when it opens or closes."},
 {L"Restore window positions",L"Save a visible window's position and size for later."},
 {L"Turn HDR on or off",L"Change HDR for a supported screen."},
 {L"Resolution, refresh rate and scale",L"Save a screen's current resolution, refresh rate, orientation and scaling."},
 {L"Choose a microphone",L"Set the default input for recording and calls."},
 {L"Set volume by app",L"Adjust an application's active playback sessions."},
 {L"Controller button shortcuts",L"Switch profiles with a button combination on an XInput controller."},
 {L"Change power plan",L"Choose a Windows power plan installed on this PC."},
 {L"Run a script",L"Run a trusted PowerShell or batch file. Reset cannot undo a script."},
 {L"Load OpenRGB lighting",L"Apply a lighting preset with a separate installation of OpenRGB."},
 {L"Switch at a set time",L"Apply this profile at a local time each day while DisplayProfile MAX runs."},
 {L"Adjust monitor brightness",L"Set brightness on an external display that supports DDC/CI."},
 {L"Create a Stream Deck shortcut",L"Allow a Stream Deck button to launch this profile using a Windows shortcut."},
 {L"Cycle through profiles",L"Include this profile when pressing Ctrl + Shift + F9 to cycle."},
 {L"Turn Do not disturb on or off",L"Silence or resume notifications through Windows 11 Settings in English."},
 {L"Streaming mode",L"Open a website in a browser, optionally in full screen."},
 {L"Screen timeout",L"Choose how long Windows waits to turn off idle displays."},
 {L"Temporary profiles",L"Restore the previous settings after a set number of minutes."},
 {L"Light and dark mode",L"Change the appearance of Windows and supported apps."},
 {L"Night light",L"Toggle the blue light filter using English Windows Settings."},
 {L"Wallpaper Engine",L"Choose installed wallpapers by display, control playback or hide desktop icons."},
 {L"Display detection profile switching",L"Apply this profile when a particular monitor connects or disconnects."},
 {L"Apply profile",L"Chain profiles after this one finishes. The last profile becomes active."},
 {L"Conditional actions",L"Run an action only if an app, display or power condition matches."},
 {L"Action delays",L"Wait before individual actions. This step always appears just before review."},
 {L"Taskbar visibility",L"Hide or show an existing Windows taskbar on each display independently."}
 };
 static_assert(sizeof(data)/sizeof(*data)==EndFeature,"Add a feature title and help text");
 return data[kind>0&&kind<EndFeature?kind:0];
}
inline const wchar_t *title(int kind){return featureInfo(kind).name;}
inline int steamAction(int previous,int requested,bool autoClose){
 return autoClose && previous==1 && requested==0 ? 2 : requested;
}
struct Option {
  int kind=0;
  S target,label,data;
  int n[6]{};
};
inline bool webAddress(const S&url){
 size_t start=url.rfind(L"https://",0)==0?8:url.rfind(L"http://",0)==0?7:0;
 return start && url.size()>start && url.find_first_of(L" /?#",start)!=start &&
        url.find_first_of(L" \"\\") == S::npos && clean(url);
}
inline bool sensible(const Option &o){
  auto a=o.n;
  if(o.kind<Trigger||o.kind>=EndFeature||!clean(o.target)||!clean(o.label)||!clean(o.data))return false;
  if(o.kind<Streaming&&o.target.empty()&&o.kind!=Schedule&&o.kind!=Cycle&&o.kind!=Quiet&&o.kind!=Deck&&o.kind!=Controller)return false;
  switch(o.kind){
    case Streaming:return webAddress(o.target)&&(a[0]==0||a[0]==1);
    case ScreenTime:return a[0]>=0&&a[0]<=1440;
    case Temporary:return a[0]>0&&a[0]<=1440;
    case ThemeMode:case NightMode:return a[0]==0||a[0]==1;
    case DisplayEvent:return !o.target.empty()&&(a[0]==0||a[0]==1);
    case Wallpaper:return (a[2]==0||(a[2]==1&&!o.data.empty()&&!a[1]&&(a[0]==0||a[0]==9)))&&a[0]>=0&&a[0]<=11&&a[1]>=0&&a[1]<=16&&
      o.target.find(L'"')==S::npos&&(a[0]>2||!o.target.empty());
    case Chain:return !o.target.empty()&&o.target.size()<=40;
    case Taskbar:return !o.target.empty()&&(a[0]==0||a[0]==1);
    case Delay:return !o.target.empty()&&a[0]>=0&&a[0]<=3600;
    case Condition:return !o.target.empty()&&a[0]>=0&&a[0]<6&&(a[0]>=4||!o.data.empty());
    case Schedule:return a[0]>=0&&a[0]<1440;
    case Trigger:case Hdr:case Quiet:return a[0]==0||a[0]==1;
    case Volume:case Brightness:return a[0]>=0&&a[0]<=100;
    case Controller:return a[0]>0&&a[0]<=65535;
    case WindowPos:return a[2]>0&&a[3]>0&&a[2]<=65536&&a[3]<=65536&&
        a[0]>=-131072&&a[0]<=131072&&a[1]>=-131072&&a[1]<=131072;
    case ModeOverride:return a[0]>0&&a[1]>0&&a[0]<=32768&&a[1]<=32768&&
       a[2]>0&&a[3]>0&&a[4]>=1&&a[4]<=4&&a[5]>=48&&a[5]<=960;
    case Rgb:return !o.data.empty()&&o.data.find(L'"')==S::npos;
    default:return true;
  }
}
inline S describe(const Option&o){
  S text=title(o.kind);text+=L"    ";
  text+=o.label.empty()?o.target:o.label;
  auto a=o.n;
  switch(o.kind){
    case Streaming:text+=o.n[0]?L" (full screen)":L"";if(!o.data.empty())text+=L"  "+o.data;break;
    case Temporary:case ScreenTime:text+=a[0]?to_wstring(a[0])+L" min":L"Never";break;
    case ThemeMode:text+=a[0]?L"Light":L"Dark";break;
    case NightMode:text+=a[0]?L"On":L"Off";break;
    case Taskbar:text+=a[0]?L"   Show":L"   Hide";break;
    case Delay:text+=L"  "+to_wstring(a[0])+L" s";break;
    case Condition:if(!o.data.empty())text+=L"  "+o.data;break;
    case Wallpaper:if(!o.n[2])text+=L"  "+o.target+(o.data.empty()?L"":L" / "+o.data);break;
    case DisplayEvent:text+=a[0]?L" disconnected":L" connected";break;
    case Trigger:text+=a[0]?L" on exit":L" on launch";break;
    case Hdr:case Quiet:text+=a[0]?L" On":L" Off";break;
    case Volume:case Brightness:text+=L"  "+to_wstring(a[0])+L"%";break;
    case Schedule:text+=to_wstring(a[0]/60)+L":"+(a[0]%60<10?L"0":L"")+to_wstring(a[0]%60);break;
    case WindowPos:text+=L"  ("+to_wstring(a[0])+L", "+to_wstring(a[1])+L")  "+to_wstring(a[2])+L" x "+to_wstring(a[3]);break;
    case ModeOverride:text+=L"   "+to_wstring(a[0])+L" x "+to_wstring(a[1])+L"   "+to_wstring((long long)a[2]/a[3])+L" Hz   "+to_wstring((a[4]-1)*90)+L" deg   "+to_wstring(a[5]*100/96)+L"%";break;
    case Rgb:text+=L"   "+o.data;break;
  }
  return text;
}
constexpr int featureCount=EndFeature-3;
using Order=array<int,featureCount>;
inline Order defaultOrder(){
 return {-Displays,-Bluetooth,-Sound,-Apps,-Steam,-Trigger,-WindowPos,-Hdr,-ModeOverride,-MicInput,
 -Volume,-Controller,-Power,-Script,-Rgb,-Schedule,-Brightness,-Deck,-Cycle,-Quiet,-Streaming,-ScreenTime,-Temporary,-ThemeMode,-NightMode,-Wallpaper,-DisplayEvent,-Chain,-Condition,-Delay,-Taskbar};
}
inline bool validOrder(const Order &order){
 set<int> seen;
 for(int n:order)if(n<=-EndFeature||n>=EndFeature||abs(n)<Displays||abs(n)==Review||!seen.insert(abs(n)).second)return false;
 return true;
}

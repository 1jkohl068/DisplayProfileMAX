#pragma once
void render();
Devices targets,choices;
vector<int> optionRows;
S fileDialog(LPCWSTR filter,S suffix,bool saving=false){
 wchar_t file[1024]{};OPENFILENAMEW o{sizeof(o)};
 if(saving&&suffix==L"dpbackup"){
   SYSTEMTIME t{};GetLocalTime(&t);
   swprintf(file,1024,L"DisplayProfile MAX Backup %04u-%02u-%02u %02u-%02u.dpbackup",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute);
 }
 o.hwndOwner=host;o.lpstrFile=file;o.nMaxFile=1024;o.lpstrFilter=filter;o.lpstrDefExt=suffix.c_str();
 o.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(saving?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(saving?GetSaveFileNameW(&o):GetOpenFileNameW(&o))return file;
 return {};
}
void deckLink(){
 auto&p=profiles[selected];
 if(!uses(p,Deck)){info(L"Add a Stream Deck shortcut under Gaming & media in this profile and save.",host);return;}
 S path=fileDialog(L"Windows shortcut\0*.lnk\0",L"lnk",true);
 if(path.empty())return;
 // Use hexadecimal UTF-16 so punctuation in a profile name cannot alter arguments.
 S args=L"--deck ";
 for(auto c:p.name){wchar_t buf[8];swprintf(buf,8,L"%04X",(unsigned)c);args+=buf;}
 ComPtr<IShellLinkW> link;ComPtr<IPersistFile> disk;
 if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))||
    FAILED(link->SetPath(core.c_str()))||FAILED(link->SetArguments(args.c_str()))||
    FAILED(link.As(&disk))||FAILED(disk->Save(path.c_str(),TRUE)))info(L"Could not create shortcut.",host);
 else info(L"In Stream Deck, assign System > Open to the saved .lnk file.",host);
}
struct WindowPick{S path;RECT rect;};
BOOL CALLBACK locate(HWND w,LPARAM param){
 auto &pick=*(WindowPick*)param;
 if(!IsWindowVisible(w)||IsIconic(w)||GetWindow(w,GW_OWNER)||!GetWindowTextLengthW(w))return TRUE;
 DWORD id;GetWindowThreadProcessId(w,&id);
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,id);
 if(!h)return TRUE;
 auto path=imagePath(h);CloseHandle(h);
 if(!appswitch::equal(path,pick.path))return TRUE;
 return !GetWindowRect(w,&pick.rect);
}
S lastBar;
void syncBar(){
 int i=send(100,CB_GETCURSEL);if(i<0||i>=int(targets.size()))return;
 lastBar=targets[i].first;
 int selected=0;
 for(auto&o:draft.options)if(o.kind==Taskbar&&o.target==targets[i].first)selected=o.n[0]+1;
 send(101,CB_SETCURSEL,selected);
}
void extraStep(){
 targets.clear();choices.clear();optionRows.clear();
 S hint,add=L"Add setting";
 switch(page){
 case Taskbar:
   hint=L"Choose a display, then change its taskbar. Repeat for other displays. Each display needs an existing Windows taskbar.";
   for(auto&m:detect())targets.emplace_back(m.screen.id,m.screen.label);
   choices={{L"2",L"Leave unchanged"},{L"0",L"Hide"},{L"1",L"Show"}};add=L"Set for display";break;
 case Trigger:hint=L"Switch to this profile when the selected program starts or exits. DisplayProfile MAX checks the running apps every two seconds.";choices={{L"0",L"On launch"},{L"1",L"On exit"}};add=L"Choose app...";break;
 case WindowPos:hint=L"Position a visible window, then select its app. DisplayProfile MAX will restore the first matching window to the saved coordinates.";add=L"Remember window...";break;
 case Hdr:hint=L"Choose a monitor and the HDR state to request when this profile runs.";break;
 case ModeOverride:hint=L"Set resolution, rotation, scale and refresh in Windows, then save that monitor's current mode here. Screen positions stay local.";add=L"Save current mode";button(106,L"Display settings",36,200,167);break;
 case MicInput:hint=L"Set the default input for recording and communications. DisplayProfile MAX does not record sound.";targets=outputs(eCapture);if(!targets.empty())targets.erase(targets.begin());break;
 case Volume:hint=L"Set playback volume for a running application's audio sessions. Zero silences the app.";add=L"Choose app...";break;
 case Controller:hint=L"Choose a button combination on any XInput controller. These buttons still reach your games.";for(auto &b:buttons)choices.emplace_back(to_wstring(b.first),b.second);break;
 case Power:hint=L"Select one of the power plans installed on this computer.";targets=plans();break;
 case Script:hint=L"Choose a trusted local PowerShell or batch file. It runs with your account when this profile is applied. Scripts are removed from imports.";add=L"Choose script...";break;
 case Rgb:hint=L"Choose OpenRGB.exe, then an OpenRGB .orp lighting profile. Requires a separate OpenRGB installation.";add=L"Choose OpenRGB...";break;
 case Schedule:hint=L"Apply this profile daily at the chosen local time while DisplayProfile MAX is running. Times use the 24-hour clock.";control(102,DATETIMEPICK_CLASSW,L"",36,184,190,31,WS_TABSTOP|DTS_TIMEFORMAT);send(102,DTM_SETFORMATW,0,(LPARAM)L"HH:mm");break;
 case Brightness:hint=L"Set brightness on an external monitor. DDC/CI must be enabled on the monitor.";break;
 case Deck:hint=L"Allow this profile to be launched by a Stream Deck button. After saving, select Settings > Integrations > Create shortcut.";add=L"Enable shortcut";break;
 case Cycle:hint=L"Include this profile in the cycle. Press Ctrl + Shift + F9 to advance through included profiles in list order.";add=L"Include in cycle";break;
 case ScreenTime:case Temporary:
   hint=page==ScreenTime?L"Minutes before idle displays turn off on AC and battery. Enter 0 for Never. Remove the setting to leave Windows unchanged.":L"Restore the previous settings after 1 to 1440 minutes. Applying another profile cancels this timer.";
   control(108,L"EDIT",page==ScreenTime?L"10":L"30",36,176,105,31,WS_TABSTOP|WS_BORDER|ES_NUMBER);send(108,EM_SETLIMITTEXT,4);
   label(L"minutes",154,180,180);break;
 case ThemeMode:hint=L"Choose the Windows and app color mode. Some apps need to reopen.";choices={{L"0",L"Dark"},{L"1",L"Light"}};break;
 case NightMode:hint=L"Control Night light through English Windows 11 Display settings. This opens Settings.";choices={{L"1",L"On"},{L"0",L"Off"}};break;
 case DisplayEvent:hint=L"Select a connected screen and the event that should activate this profile. Attach the screen first to create a disconnect rule.";
   for(auto&m:detect())targets.emplace_back(m.screen.id,m.screen.label);
   choices={{L"0",L"When connected"},{L"1",L"When disconnected"}};break;
 case Chain:hint=L"After this profile finishes, apply the profiles below in order. The last becomes active. Undo reverses the entire switch.";
   for(int i=0;i<int(profiles.size());i++)if(i!=indexEdit)targets.emplace_back(profiles[i].name,profiles[i].name);
   add=L"Add profile";break;
 case Quiet:hint=L"Opens Windows Notifications settings and toggles Do not disturb. Requires an English Windows 11 Settings interface.";break;
 }
 if(page==Hdr||page==Quiet)choices={{L"1",L"On"},{L"0",L"Off"}};
 if(page==Hdr||page==ModeOverride||page==Brightness)
   for(auto&m:detect())if(page!=ModeOverride||m.active)targets.emplace_back(m.screen.id,m.screen.label);
 if(page==Brightness||page==Volume)
   for(int i=0;i<=100;i++)choices.emplace_back(to_wstring(i),to_wstring(i)+L"%");
 label(hint,36,103,643,60);
 bool needs=page==Taskbar||page==DisplayEvent||page==Chain||page==Brightness||page==Hdr||page==ModeOverride||page==Power||page==MicInput;
 if(needs){
   if(targets.empty())label(page==Chain?L"Save a second profile to choose it here.":L"No eligible device or plan found. Refresh to retry.",36,164,452);
   else{
     S current=targets.front().first;
     if(page==Taskbar)for(auto&t:targets)if(t.first==lastBar)current=lastBar;
     combo(100,36,161,506,targets,current);
   }
   button(107,L"Refresh",550,155,125);
 }
 if(!choices.empty())combo(101,36,204,278,choices,choices.size()==101?L"50":choices.front().first);
 if(page==Taskbar)syncBar();
 label(L"Actions in this profile",36,258,270,25,2);
 if(page!=Taskbar)button(103,add,333,245,200);
 button(104,L"Remove",546,245,129);
 EnableWindow(GetDlgItem(parentFor(103),103),!needs||!targets.empty());
 control(105,L"LISTBOX",L"",36,288,640,126,LBS_NOINTEGRALHEIGHT|WS_TABSTOP|WS_VSCROLL|WS_HSCROLL);
 for(int i=0;i<(int)draft.options.size();i++)if(draft.options[i].kind==page){
   optionRows.push_back(i);send(105,LB_ADDSTRING,0,(LPARAM)describe(draft.options[i]).c_str());
 }
 send(105,LB_SETHORIZONTALEXTENT,px(2300));send(105,LB_SETCURSEL,optionRows.size()-1);
 EnableWindow(GetDlgItem(parentFor(104),104),!optionRows.empty());
}
void editExtra(int id){
 if(id==106){launchApp(L"ms-settings:display");return;}
 if(id==107){render();return;}
 auto&v=draft.options;
 if(id==104){
   int i=send(105,LB_GETCURSEL);
   if(i>=0&&i<(int)optionRows.size())v.erase(v.begin()+optionRows[i]);
   render();return;
 }
 if(id!=103)return;
 Option o;o.kind=page;
 if(!targets.empty()){
   int i=send(100,CB_GETCURSEL);if(i<0||i>=(int)targets.size())return;
   o.target=targets[i].first;o.label=targets[i].second;
 }
 if(!choices.empty()){
   int i=send(101,CB_GETCURSEL);if(i<0||i>=(int)choices.size())return;
   o.n[0]=_wtoi(choices[i].first.c_str());if(page==Controller)o.label=choices[i].second;
 }
 if(page==ScreenTime||page==Temporary){
   BOOL ok=FALSE;o.n[0]=GetDlgItemInt(parentFor(108),108,&ok,FALSE);
   if(!ok||!sensible(o)){info(L"Enter a valid number of minutes (maximum 1440).",host);return;}
 }
 if(page==Trigger||page==Volume||page==WindowPos){
   o.target=pickApplication(title(page));if(o.target.empty())return;
   if(page==WindowPos){
     WindowPick pick{o.target,{}};
     auto ctx=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
     EnumWindows(locate,(LPARAM)&pick);if(ctx)SetThreadDpiAwarenessContext(ctx);
     auto r=pick.rect;
     if(r.right<=r.left){info(L"Open and unminimize this app first.",host);return;}
     o.n[0]=r.left;o.n[1]=r.top;o.n[2]=r.right-r.left;o.n[3]=r.bottom-r.top;
   }
 }
 if(page==Schedule){SYSTEMTIME t{};if(send(102,DTM_GETSYSTEMTIME,0,(LPARAM)&t)!=GDT_VALID)return;o.n[0]=t.wHour*60+t.wMinute;}
 if(page==ModeOverride){
   auto all=observe(current());if(!all.count(o.target)){info(L"Refresh and select an active display.",host);return;}
   auto&d=all[o.target];o.n[0]=d.desktop.width;o.n[1]=d.desktop.height;o.n[2]=d.rate.Numerator;o.n[3]=d.rate.Denominator;o.n[4]=d.rotation;o.n[5]=d.dpi;
 }
 if(page==Script){
   o.target=fileDialog(L"PowerShell or batch\0*.ps1;*.cmd;*.bat\0",L"ps1");
   if(o.target.empty()||!ask(host,L"Allow this script to run whenever the profile is applied, including automatic switches?\n\n"+o.target))return;
 }
 if(page==Rgb){
   o.target=choose(host);if(o.target.empty())return;
   if(_wcsicmp(leaf(o.target).c_str(),L"OpenRGB.exe")){info(L"Select OpenRGB.exe first.",host);return;}
   o.data=fileDialog(L"OpenRGB profiles\0*.orp\0",L"orp");if(o.data.empty())return;
 }
 if(page==Taskbar&&o.n[0]==2){
   v.erase(remove_if(v.begin(),v.end(),[&](auto&a){return a.kind==Taskbar&&a.target==o.target;}),v.end());
   render();return;
 }
 if(!sensible(o)){info(L"Could not save these settings. Check your selection.",host);return;}
 v.erase(remove_if(v.begin(),v.end(),[&](auto&a){
   if(a.kind!=page)return false;
   if(page==Trigger||page==DisplayEvent)return a.target==o.target&&a.n[0]==o.n[0];
   if(page==Schedule||page==Controller)return a.n[0]==o.n[0];
   return page==Power||page==MicInput||page==Rgb||a.target==o.target;
 }),v.end());
 v.push_back(o);render();
}

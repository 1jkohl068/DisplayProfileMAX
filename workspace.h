#pragma once
int section=0,category=-1;
int groupFor(int k){
 switch(k){
 case Displays:case Brightness:case Hdr:case ModeOverride:return 0;
 case Sound:case MicInput:case Volume:case Bluetooth:return 1;
 case Apps:case WindowPos:case Taskbar:return 2;
 case Wallpaper:return 3;
 case Steam:case Streaming:case Rgb:case Deck:return 4;
 case Power:case ScreenTime:case ThemeMode:case NightMode:case Quiet:return 5;
 case Trigger:case Controller:case Schedule:case DisplayEvent:case Cycle:return 6;
 default:return 7;
 }
}
void showGroups(bool show){
 for(int i=560;i<568;i++)ShowWindow(GetDlgItem(host,i),show?SW_SHOW:SW_HIDE);
 for(int i:{514,554})ShowWindow(GetDlgItem(host,i),show?SW_HIDE:SW_SHOW);
}
Manager manager{};
vector<int> rows;
S shortName(int k){
 switch(k){
 case Apps:return L"Applications";
 case Displays:return L"Displays";
 case Steam:return L"Steam";
 case Sound:return L"Audio output";
 case Bluetooth:return L"Bluetooth";
 case Delay:return L"Action delays";
 default:return title(k);
 }
}
void header(){
 auto icon=control(599,L"STATIC",L"",21,17,32,32,SS_ICON|SS_REALSIZECONTROL);
 SendMessageW(icon,STM_SETICON,(WPARAM)LoadIconW(app,MAKEINTRESOURCEW(1)),0);
 control(597,L"STATIC",L"DisplayProfile MAX",64,16,200,33,SS_OWNERDRAW);
 control(500,L"BUTTON",L"Profiles",291,0,113,65,BS_OWNERDRAW|WS_TABSTOP);
 control(80,L"BUTTON",L"Shortcuts",408,0,113,65,BS_OWNERDRAW|WS_TABSTOP);
 control(89,L"BUTTON",L"Settings",537,0,113,65,BS_OWNERDRAW|WS_TABSTOP);
 button(598,L"Report a problem",862,14,162);
}
HWND listBox(int id,int x,int y,int width,int height,int row){
 auto w=control(id,L"LISTBOX",L"",x,y,width,height,LBS_NOTIFY|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|LBS_NOINTEGRALHEIGHT|WS_TABSTOP|WS_VSCROLL);
 send(id,LB_SETITEMHEIGHT,0,px(row));return w;
}
void addRow(int id,int k){
 rows.push_back(k);send(id,LB_ADDSTRING,0,(LPARAM)title(k));
}
void populate(int id,S query={}){
 rows.clear();send(id,LB_RESETCONTENT);
 bool integration=id==514&&preferences().wall;
 if(id==514)for(int k=Basics;k<EndFeature;k++){
   if(category>=0&&query.empty()&&groupFor(k)!=category)continue;
   if(k==Wallpaper&&!integration)continue;
   if(k==Basics||k==Review)continue;
   if(!query.empty()&&!StrStrIW(title(k),query.c_str())&&!StrStrIW(shortName(k).c_str(),query.c_str())&&!StrStrIW(featureInfo(k).help,query.c_str()))continue;
   addRow(id,k);
 }
 if(id==514)showGroups(query.empty()&&category<0);
 if(id==510){
   for(int k:steps){
     if(k==Review&&indexEdit>=0)continue;
     if(!query.empty()&&!StrStrIW(title(k),query.c_str())&&!StrStrIW(shortName(k).c_str(),query.c_str()))continue;
     addRow(id,k);
     if(k==page)send(id,LB_SETCURSEL,rows.size()-1);
   }
 }
}
void searchField(int x,int y,int width){
 control(511,L"EDIT",L"",x,y,width,30,ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP);
 send(511,EM_SETCUEBANNER,TRUE,(LPARAM)L"Find a setting");
}
void editorFrame(){
 button(20,L"\u2039   All profiles",18,82,241);
 searchField(22,134,230);
 label(indexEdit<0?L"New profile":draft.name,23,185,228,26,2);
 listBox(510,15,220,248,332,39);populate(510);
 button(512,L"+   Add action",18,565,241);
 button(513,L"Action delays",18,634,241);
 label(indexEdit<0?L"New profile":draft.name+L"    /    Edit profile",316,86,650,26);
 label(shortName(page),316,118,706,44,1);
 button(520,L"Cancel",316,634,105);
 if(indexEdit>=0){
   button(23,L"Save and apply",857,634,165);
   button(22,L"Save",742,634,105);
 }else{
   if(page!=Basics)button(21,L"Back",732,634,103);
   button(22,page==Review?L"Save profile":L"Next",848,634,174);
 }
 shiftX=280;shiftY=page==Displays?164:74;
 if(page==Displays){shiftY=0;control(515,L"STATIC",L"",36,169,640,89,SS_OWNERDRAW);shiftY=164;}
}
HWND home(){
 label(L"My profiles",22,90,230,34,3);
 button(10,L"+   New profile",18,132,240);
 auto first=listBox(12,14,186,248,313,59);
 for(auto&p:profiles)send(12,LB_ADDSTRING,0,(LPARAM)p.name.c_str());
 send(12,LB_SETCURSEL,selected);
 button(11,L"Import profile",18,517,240);
 button(516,L"Undo last switch",18,578,240);
 button(517,L"Reset all functions",18,631,240);
 label(L"",316,87,315,40,1,70);
 control(518,L"STATIC",L"",641,87,176,36,SS_OWNERDRAW);
 button(14,L"Edit profile",829,87,132);button(519,L"\u2026",971,87,52);
 control(515,L"STATIC",L"",316,145,706,175,SS_OWNERDRAW);
 label(L"",316,335,550,32,2,521);
 button(302,L"Edit displays",872,327,150);
 label(L"Profile actions",316,387,335,31,3);
 button(512,L"+   Add action",872,380,150);
 listBox(522,316,427,706,159,52);
 label(L"",316,642,528,42,0,97);
 button(13,L"Apply profile",855,634,167);
 return first;
}
void overview(){
 auto&p=profiles[selected];
 monitors=detect();
 SetDlgItemTextW(host,518,p.key?shortcut(p.key).c_str():L"");
 S caption=p.screens.empty()?selected?L"Displays unchanged":L"Return to previous displays":L"";
 for(auto&d:p.screens)if(!d.x&&!d.y)caption=d.label+L"     "+to_wstring(d.width)+L" \u00d7 "+to_wstring(d.height)+(d.den?L"     "+to_wstring(d.num/d.den)+L" Hz":S());
 SetDlgItemTextW(host,521,caption.c_str());
 rows.clear();send(522,LB_RESETCONTENT);
 for(int k:order)if(abs(k)!=Displays&&uses(p,abs(k)))addRow(522,abs(k));
 if(rows.empty())addRow(522,Basics);
 InvalidateRect(GetDlgItem(host,515),nullptr,TRUE);
}
void drawDisplays(DRAWITEMSTRUCT&d){
 auto dc=d.hDC;auto r=d.rcItem;
 visuals::fill(dc,r,paper);
 visuals::rounded(dc,r,side,10,visuals::border());
 for(int y=px(9);y<r.bottom-px(5);y+=px(14))
   for(int x=px(9);x<r.right-px(5);x+=px(14))SetPixelV(dc,x,y,appearance::dark?RGB(73,82,85):RGB(198,211,212));
 SetBkMode(dc,TRANSPARENT);
 auto&p=profiles[selected];
 int count=int(monitors.size());
 if(!count){SetTextColor(dc,ink);DrawTextW(dc,L"No connected displays detected",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;}
 int cell=min(int(r.right)/count,px(page?148:202)),left=(r.right-cell*count)/2;
 for(int i=0;i<count;i++){
   auto&m=monitors[i];bool on=m.active,main=on&&!m.screen.x&&!m.screen.y;
   if(page&&configuring()){
     on=ListView_GetCheckState(GetDlgItem(host,33),i);main=on&&primaryId()==m.screen.id;
   }else if(!page&&!p.screens.empty()){
     on=main=false;
     for(auto&s:p.screens)if(s.id==m.screen.id){on=true;main=!s.x&&!s.y;}
   }
   int width=min(max(1,cell-px(12)),px(page?(main?128:98):(main?190:146))),height=min(int(r.bottom)-px(12),width*9/16);
   int x=left+i*cell+(cell-width)/2,y=(r.bottom-height)/2;
   RECT box{x,y,x+width,y+height};
   auto inactive=appearance::dark?RGB(47,51,55):RGB(237,242,243);
   visuals::rounded(dc,box,main?RGB(29,72,71):on?paper:inactive,6,main?visuals::accent():muted,!on);
   if(height<px(41)){visuals::text(dc,to_wstring(i+1),box,main?RGB(255,255,255):ink,2,DT_CENTER);continue;}
   SetTextColor(dc,main?RGB(255,255,255):on?ink:muted);
   SelectObject(dc,fonts[page?3:1]);auto num=to_wstring(i+1);box.bottom-=px(18);
   DrawTextW(dc,num.c_str(),-1,&box,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
   SelectObject(dc,fonts[4]);OffsetRect(&box,0,px(page?20:25));
   DrawTextW(dc,main?L"Primary":on?L"On":L"Off",-1,&box,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
 }
}
void settingsPage(){
 const wchar_t* names[]={L"General",L"Profile defaults",L"Steam & controllers",L"Integrations",L"Backups & imports",L"Help & diagnostics"};
 for(int i=0;i<6;i++)button(530+i,names[i],19,91+i*49,238);
 label(names[section-2],316,98,670,45,1);
 auto v=preferences();
 auto check=[](int id,S text,bool value,int y){
   auto box=control(id,L"BUTTON",text,316,y,696,38,BS_AUTOCHECKBOX|WS_TABSTOP);
   SetWindowSubclass(box,visuals::buttonProc,822,1);
   send(id,BM_SETCHECK,value?BST_CHECKED:BST_UNCHECKED);
 };
 switch(section){
 case 2:
   label(L"Appearance",316,171,500,28,2);
   check(540,L"Dark mode for DisplayProfile MAX",v.dark,202);
   label(L"Profile switching",316,259,500,28,2);
   if(!portable)check(17,L"Start at sign-in",startup(),288);
   check(541,L"Press the active profile shortcut to return to Default",v.toggle,329);
   check(542,L"Show profiles in the tray menu",v.tray,370);
   label(L"Display safety",316,430,500,28,2);
   check(543,L"Confirm display changes before keeping them",v.confirm,462);
   check(544,L"Wait for displays to stabilize before continuing",v.stabilize,505);break;
 case 3:
   label(L"Choose which actions appear when creating profiles. Drag to reorder them.",316,173,675,56);
   button(82,L"Choose features...",316,240,210);break;
 case 4:
   check(545,L"Close Steam Big Picture when switching to Leave unchanged",v.steam,175);
   label(L"Choose profiles for Steam Controller connections and disconnections.",316,252,670,53);
   button(547,L"Controller options...",316,309,225);break;
 case 5:
   check(546,L"Enable Wallpaper Engine actions",v.wall,175);
   button(547,L"Installation options...",316,244,230);
   button(87,L"Stream Deck shortcut...",316,301,230);break;
 case 6:
   label(L"Profiles",316,173,660,26,2);
   button(11,L"Import profile",316,212,210);button(15,L"Export selected",539,212,210);
   label(L"All profiles, shortcuts and settings",316,294,660,27,2);
   button(91,L"Create backup",316,328,210);button(92,L"Restore backup",539,328,210);
   button(18,L"Delete all profiles...",316,454,210);break;
 case 7:
   check(548,L"Keep a local diagnostic log",v.logging,175);
   label(L"Includes memory, Windows build, hardware counts, graphics vendor and switch timing. Nothing is uploaded automatically.",316,230,635,72);
   button(549,L"View local log",316,317,193);button(85,L"About",527,317,172);
   button(600,L"Report bugs/request features",316,386,307);break;
 }
 label(L"Changes are saved immediately.",316,565,625,29,0,71);
 button(19,L"Check for updates",316,634,203);button(501,L"Done",905,634,119);
}
void shortcutsPage(){
 button(550,L"Keyboard",18,91,239);button(532,L"Controller",18,141,239);button(87,L"Stream Deck",18,191,239);
 label(L"Keyboard shortcuts",316,98,665,45,1);
 label(L"Select a shortcut to change it.",316,151,640);
 listBox(101,316,193,695,241,40);
 int i=0;for(auto s:{L"Ctrl",L"Alt",L"Shift",L"Win"}){
   control(102+i,L"BUTTON",s,316+83*i,457,80,29,BS_AUTOCHECKBOX|WS_TABSTOP);i++;
 }
 control(106,L"COMBOBOX",L"",661,457,339,230,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
 label(L"",316,515,677,80,0,107);
 button(108,L"Restore default",316,634,162);button(109,L"Clear",489,634,110);
 button(551,L"Save shortcut",841,634,172);
 manager={};manager.w=host;
 for(int vk=0;vk<256;vk++)if(!vk||availableKey(vk)){
   S s=vk?keyName(vk):L"No shortcut";
   auto row=send(106,CB_ADDSTRING,0,(LPARAM)s.c_str());send(106,CB_SETITEMDATA,row,vk);
 }
 manager.refresh();
}
void includeStep(int k){
 if(find(steps.begin(),steps.end(),k)!=steps.end())return;
 auto pos=find_if(steps.begin(),steps.end(),[&](int next){
   return next==Review||(k!=Delay&&(next==Delay||(k!=Condition&&next==Condition)));
 });
 steps.insert(pos,k);
}
void addPage(){
 button(552,L"\u2039   Back to editing",18,87,241);
 label(draft.name,23,154,238,32,2);
 label(L"Choose a category or search for a setting. Enable Wallpaper Engine in Settings to use it here.",23,201,225,142);
 label(L"Add an action",316,94,655,42,1);
 searchField(316,155,690);listBox(514,316,207,698,386,60);
 const wchar_t* groups[]={L"Displays",L"Sound & devices",L"Apps & windows",L"Wallpaper Engine",L"Gaming & media",L"Windows & power",L"Automatic switching",L"Advanced"};
 for(int i=0;i<8;i++)control(560+i,L"BUTTON",groups[i],316+i%2*355,207+i/2*98,341,84,BS_OWNERDRAW|WS_TABSTOP,2);
 EnableWindow(GetDlgItem(host,563),preferences().wall);
 button(553,L"Back",316,634,114);button(554,L"Configure",846,634,162);populate(514);
}
void overflow(){
 button(501,L"\u2039   All profiles",18,91,238);
 label(profiles[selected].name,316,95,695,46,1);
 label(L"Profile options",316,165,560,30,2);
 button(90,L"Duplicate profile",316,205,223);button(15,L"Export profile",555,205,223);
 button(87,L"Stream Deck shortcut",316,262,223);button(16,L"Delete profile",555,262,223);
 EnableWindow(GetDlgItem(host,16),selected!=0);
 button(82,L"Choose features...",316,354,223);button(534,L"Backups & imports",555,354,223);
}

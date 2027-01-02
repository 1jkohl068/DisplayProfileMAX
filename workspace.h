#pragma once
int section=0,category=-1;
bool rightRail(){return page&&section!=9;}
void showGroups(bool show){
 for(int i=560;i<568;i++)ShowWindow(GetDlgItem(host,i),show?SW_SHOW:SW_HIDE);
 for(int i:{514,554})ShowWindow(GetDlgItem(host,i),show?SW_HIDE:SW_SHOW);
}
Manager manager{};
vector<int> rows;
S shortName(int k){
 switch(k){
 case ChooseFeature:return L"Choose a feature";
 case Apps:return L"Applications";
 case Displays:return L"Displays";
 case Steam:return L"Steam";
 case Sound:return L"Audio output";
 case Bluetooth:return L"Bluetooth";
 case Delay:return L"Action delays";
 case DisplayEvent:return L"Display detection";
 case Trigger:return L"App triggers";
 case Deck:return L"Stream Deck shortcut";
 case Controller:return L"Controller shortcuts";
 case Brightness:return L"Brightness";
 case Quiet:return L"Do not disturb";
 case ModeOverride:return L"Display modes";
 case MicInput:return L"Microphone";
 default:return title(k);
 }
}
void header(){
 auto icon=control(599,L"STATIC",L"",21,17,32,32,SS_ICON|SS_REALSIZECONTROL);
 SendMessageW(icon,STM_SETICON,(WPARAM)LoadIconW(app,MAKEINTRESOURCEW(1)),0);
 control(597,L"STATIC",L"DisplayProfile MAX",64,16,200,33,SS_OWNERDRAW);
 control(500,L"BUTTON",L"Profiles",291,0,113,65,BS_OWNERDRAW|WS_TABSTOP);
 control(642,L"BUTTON",L"Conditions",407,0,139,65,BS_OWNERDRAW|WS_TABSTOP);
 control(80,L"BUTTON",L"Shortcuts",558,0,113,65,BS_OWNERDRAW|WS_TABSTOP);
 control(89,L"BUTTON",L"Settings",687,0,113,65,BS_OWNERDRAW|WS_TABSTOP);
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
 bool wall=preferences().wall;
 auto matches=[&](int k){
   int group=groupFor(k);
   return query.empty()||StrStrIW(title(k),query.c_str())||StrStrIW(shortName(k).c_str(),query.c_str())||
          StrStrIW(featureInfo(k).help,query.c_str())||(group>=0&&StrStrIW(categoryNames[group],query.c_str()));
 };
 if(id==514){
   for(int k=Displays;k<EndFeature;k++)
     if(k!=Review&&(category<0||groupFor(k)==category)&&(k!=Wallpaper||wall)&&matches(k))addRow(id,k);
   showGroups(query.empty()&&category<0);
   return;
 }
 rows=groupedRows(order,wall,indexEdit>=0,expanded,!query.empty(),matches);
 for(int k:rows){
   S label=k>0?shortName(k):S(categoryNames[-1-k])+(!query.empty()||expanded.count(-1-k)?L" expanded":L" collapsed");
   send(id,LB_ADDSTRING,0,(LPARAM)label.c_str());
 }
 auto pos=find(rows.begin(),rows.end(),page);
 if(pos!=rows.end())send(id,LB_SETCURSEL,pos-rows.begin());
 SetDlgItemTextW(host,611,rows.empty()?L"No matching settings":L"");
}
void toggleCategory(int row){
 if(row<0||row>=int(rows.size())||rows[row]>=0)return;
 int group=-1-rows[row];
 bool open=!textOf(511).empty()||expanded.count(group);
 if(open)expanded.erase(group);else expanded.insert(group);
 int top=send(510,LB_GETTOPINDEX);
 if(!textOf(511).empty())SetDlgItemTextW(host,511,L"");
 populate(510);
 int header=find(rows.begin(),rows.end(),-1-group)-rows.begin();
 send(510,LB_SETCURSEL,header);
 int last=header;
 while(last+1<int(rows.size())&&rows[last+1]>0&&rows[last+1]!=Review)++last;
 send(510,LB_SETTOPINDEX,min(header,max(top,last-10)));
}
LRESULT CALLBACK navigationProc(HWND w,UINT msg,WPARAM key,LPARAM b,UINT_PTR,DWORD_PTR){
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(w,navigationProc,610);
 if(msg==WM_GETDLGCODE&&b){
   auto vk=((MSG*)b)->wParam;
   if(vk==VK_RETURN||vk==VK_SPACE)return DLGC_WANTMESSAGE;
 }
 if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){
   auto hit=send(510,LB_ITEMFROMPOINT,0,b);int row=LOWORD(hit);
   if(!HIWORD(hit)&&row<int(rows.size())&&rows[row]<0){
     SetFocus(w);if(msg==WM_LBUTTONDOWN)toggleCategory(row);
     return 0;
   }
 }
 if(msg==WM_KEYDOWN){
   int row=send(510,LB_GETCURSEL);
   if(row>=0&&row<int(rows.size())){
     int k=rows[row];
     if(k<0&&(key==VK_SPACE||key==VK_RETURN||key==VK_LEFT||key==VK_RIGHT)){
       bool open=expanded.count(-1-k)||!textOf(511).empty();
       if((key!=VK_LEFT||open)&&(key!=VK_RIGHT||!open))toggleCategory(row);
       return 0;
     }
     if(k>0&&(key==VK_RETURN||key==VK_SPACE)){
       PostMessageW(host,WM_COMMAND,MAKEWPARAM(510,LBN_SELCHANGE),(LPARAM)w);return 0;
     }
   }
 }
 return DefSubclassProc(w,msg,key,b);
}
void searchField(int x,int y,int width){
 control(511,L"EDIT",L"",x,y,width,30,ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP);
 send(511,EM_SETCUEBANNER,TRUE,(LPARAM)L"Find a setting");
}
void editorFrame(){
 if(groupFor(page)>=0)expanded.insert(groupFor(page));
 label(L"Profile settings",762,88,272,33,3);
 searchField(762,131,272);
 auto nav=listBox(510,751,196,296,413,37);
 label(L"",766,171,270,23,0,611);
 SetWindowSubclass(nav,navigationProc,610,0);
 populate(510);
 button(20,L"\u2039   All profiles",756,634,279);
 label(indexEdit<0?L"New profile":draft.name+L"    /    Edit profile",36,86,650,26);
 label(shortName(page),36,118,676,44,1);
 button(520,L"Cancel",36,634,105);
 if(indexEdit>=0){
   button(23,L"Save and apply",536,634,165);
   button(22,L"Save",421,634,105);
 }else{
   if(page!=Basics)button(21,L"Back",411,634,103);
   button(22,page==Review?L"Save profile":page==ChooseFeature&&steps.size()==3?L"Review profile":L"Next",527,634,174);
 }
 shiftX=0;shiftY=page==Displays?164:74;
 if(page==Displays){shiftY=0;control(515,L"STATIC",L"",36,169,640,89,SS_OWNERDRAW);shiftY=164;}
}
HWND home(){
 label(L"My profiles",22,90,230,34,3);
 button(10,L"+   New profile",18,132,240);
 auto first=listBox(12,14,186,248,368,59);
 for(auto&p:profiles)send(12,LB_ADDSTRING,0,(LPARAM)p.name.c_str());
 send(12,LB_SETCURSEL,selected);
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
 S caption=p.screens.empty()?p.restores(selected)?L"Return to previous displays":L"Displays unchanged":L"";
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
   S model=m.screen.label;
   auto split=model.find(L"   ");
   if(split!=S::npos)model=m.active?model.substr(split+3):model.substr(0,split);
   if(model.empty())model=L"Display "+to_wstring(i+1);
   RECT name{left+i*cell+2,r.bottom-px(24),left+(i+1)*cell-2,r.bottom-px(2)};
   visuals::text(dc,model,name,ink,4,DT_CENTER);
   int width=min(max(1,cell-px(12)),px(page?(main?128:98):(main?190:146))),height=min(int(r.bottom)-px(30),width*9/16);
   int x=left+i*cell+(cell-width)/2,y=(r.bottom-px(22)-height)/2;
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
bool storeOrder(const Order& next){
 if(!validOrder(next)||!writeData(featureFile(),next.data(),sizeof(next))){
   info(L"Couldn't save Guided Steps.",host);return false;
 }
 order=next;
 return true;
}
void fillOrder(HWND w,int selected){
 auto items=movableSteps(order,preferences().wall);
 SendMessageW(w,LB_RESETCONTENT,0,0);
 for(int k:items){
   S name=L"\u2261     "+S(title(k));
   SendMessageW(w,LB_ADDSTRING,0,(LPARAM)name.c_str());
 }
 if(!items.empty())SendMessageW(w,LB_SETCURSEL,min(selected,int(items.size())-1),0);
}
void moveDefault(HWND w,int from,int to){
 auto items=movableSteps(order,preferences().wall);
 if(from<0||to<0||from>=int(items.size())||to>=int(items.size())||from==to)return;
 if(storeOrder(reposition(order,items[from],items[to])))fillOrder(w,to);
}
LRESULT CALLBACK orderProc(HWND w,UINT msg,WPARAM key,LPARAM b,UINT_PTR,DWORD_PTR){
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(w,orderProc,621);
 if(msg==WM_SYSKEYDOWN&&(key==VK_UP||key==VK_DOWN)){
   int row=SendMessageW(w,LB_GETCURSEL,0,0);
   moveDefault(w,row,row+(key==VK_UP?-1:1));return 0;
 }
 if(msg==WM_LBUTTONDOWN){
   auto hit=SendMessageW(w,LB_ITEMFROMPOINT,0,b);
   if(!HIWORD(hit)&&LOWORD(hit)<SendMessageW(w,LB_GETCOUNT,0,0)){
     SetFocus(w);SendMessageW(w,LB_SETCURSEL,LOWORD(hit),0);
     SetCapture(w);return 0;
   }
 }
 if(msg==WM_MOUSEMOVE&&GetCapture()==w){
   RECT r{};GetClientRect(w,&r);int y=short(HIWORD(b));
   if(y<0||y>=r.bottom)SendMessageW(w,WM_VSCROLL,y<0?SB_LINEUP:SB_LINEDOWN,0);
   return 0;
 }
 if(msg==WM_LBUTTONUP&&GetCapture()==w){
   int from=SendMessageW(w,LB_GETCURSEL,0,0);
   auto hit=SendMessageW(w,LB_ITEMFROMPOINT,0,b);ReleaseCapture();
   if(!HIWORD(hit))moveDefault(w,from,LOWORD(hit));
   return 0;
 }
 return DefSubclassProc(w,msg,key,b);
}
void settingsSwitch(int id,S text,bool value,int y){
 auto box=control(id,L"BUTTON",text,316,y,696,38,BS_AUTOCHECKBOX|WS_TABSTOP);
 SetWindowSubclass(box,visuals::buttonProc,822,1);
 send(id,BM_SETCHECK,value?BST_CHECKED:BST_UNCHECKED);
}
void guidedSteps(bool wall){
 label(L"Choose the steps shown by Next in new profiles. All actions stay available in the sidebar.",316,150,695,46);
 control(620,L"COMBOBOX",L"",316,199,362,335,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
 for(auto group:categoryNames)send(620,CB_ADDSTRING,0,(LPARAM)group);
 send(620,CB_ADDSTRING,0,(LPARAM)L"Guided step order");
 send(620,CB_SETCURSEL,defaultsGroup);
 button(622,L"Clear guided steps",802,194,210);
 if(defaultsGroup==groupCount){
   label(L"Drag a step or use Alt + Up / Down. Conditions and delays always come just before Review.",316,244,691,48);
   auto list=control(621,L"LISTBOX",L"",316,294,691,244,WS_TABSTOP|WS_VSCROLL|LBS_NOINTEGRALHEIGHT|WS_BORDER);
   SetWindowSubclass(list,orderProc,621,0);fillOrder(list,0);
   if(movableSteps(order,wall).empty())label(L"No movable steps enabled.",330,545,630);
   return;
 }
 if(defaultsGroup==groupFor(Wallpaper)&&!wall){
   label(L"Enable Wallpaper Engine under Integrations to include this step.",316,267,686,50);return;
 }
 int y=243;
 for(int entry:order){
   int k=abs(entry);if(groupFor(k)!=defaultsGroup)continue;
   settingsSwitch(700+k,title(k),entry>0,y);
   label(featureInfo(k).help,327,y+39,680,33,4);
   y+=73;
 }
}
void savePreference(const Preferences& v){
 if(!savePrefs(v))info(L"Could not save settings.",host);
 else PostMessageW(trayWindow(),optionsChanged,0,0);
 render();
}
bool settingsCommand(int id,int code){
 if(section==3){
   if(id==620&&code==CBN_SELCHANGE){
     int value=send(620,CB_GETCURSEL);
     if(value>=0&&value<=groupCount){defaultsGroup=value;render();SetFocus(GetDlgItem(host,620));}
     return true;
   }
   if(id==622){
     if(ask(host,L"Reset the guided steps and their order? Your saved profiles will stay unchanged.")){
       storeOrder(defaultOrder());render();
     }
     return true;
   }
   if(id>700&&id<700+EndFeature&&code==BN_CLICKED){
     auto next=order;
     for(int& entry:next)if(abs(entry)==id-700)entry=checked(id)?id-700:700-id;
     if(!storeOrder(next))render();
     return true;
   }
 }
 if(section==4&&(id==630||id==631)&&code==CBN_SELCHANGE){
   auto v=preferences();int row=send(id,CB_GETCURSEL);
   if(row>=0&&row<=int(profiles.size())){
     (id==630?v.connected:v.disconnected)=row?profiles[row-1].name:S();
     savePreference(v);SetFocus(GetDlgItem(host,id));
   }
   return true;
 }
 if(section==5&&(id==632||id==633)){
   auto v=preferences();
   if(id==633)v.engine.clear();
   else{
     auto file=choose(host);if(file.empty())return true;
     if(_wcsicmp(leaf(file).c_str(),L"wallpaper32.exe")&&_wcsicmp(leaf(file).c_str(),L"wallpaper64.exe")){
       info(L"Choose wallpaper32.exe or wallpaper64.exe.",host);return true;
     }
     v.engine=file;
   }
   savePreference(v);return true;
 }
 return false;
}

void settingsPage(){
 const wchar_t* names[]={L"General",L"Guided Steps",L"Steam & controllers",L"Integrations",L"Backups & imports",L"Help & diagnostics"};
 for(int i=0;i<6;i++)button(530+i,names[i],19,91+i*49,238);
 label(names[section-2],316,98,670,45,1);
 auto v=preferences();
 auto check=settingsSwitch;
 switch(section){
 case 2:
   label(L"Appearance",316,171,500,28,2);
   check(540,L"Dark mode for DisplayProfile MAX",v.dark,202);
   label(L"Profile switching",316,259,500,28,2);
   if(!portable)check(17,L"Start at sign-in",startup(),288);
   check(541,L"Press the active profile shortcut to return to Default",v.toggle,329);
   check(542,L"Show profiles in the tray menu",v.tray,370);
   label(L"Display safety",316,412,500,28,2);
   check(543,L"Confirm display changes before keeping them",v.confirm,438);
   check(544,L"Wait for displays to stabilize before continuing",v.stabilize,475);
   check(640,L"App override  -  reapply the active layout after manual changes",v.overrideDisplays,512);
   check(641,L"Restore default displays on shutdown (Experimental)",v.shutdownDisplays,549);break;
 case 3:guidedSteps(v.wall);break;
 case 4:{
   check(545,L"Close Steam Big Picture when switching to Leave unchanged",v.steam,170);
   label(L"Steam Controller",316,239,650,27,2);
   check(547,L"Detect Steam Controller connections",v.puck,270);
   for(int id:{630,631}){
     int y=id==630?340:425;
     label(id==630?L"When connected, switch to":L"When disconnected, switch to",316,y,670);
     auto box=control(id,L"COMBOBOX",L"",316,y+28,495,245,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
     send(id,CB_ADDSTRING,0,(LPARAM)L"None");
     for(auto&p:profiles)send(id,CB_ADDSTRING,0,(LPARAM)p.name.c_str());
     send(id,CB_SETCURSEL,named(profiles,id==630?v.connected:v.disconnected)+1);
     EnableWindow(box,v.puck);
   }
   break;
 }
 case 5:
   check(546,L"Enable Wallpaper Engine actions",v.wall,175);
   label(L"Wallpaper Engine installation",316,245,660,25,2);
   control(634,L"EDIT",v.engine.empty()?L"Auto-detect installation":v.engine,316,281,685,30,ES_READONLY|ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP);
   button(632,L"Browse...",316,330,155);button(633,L"Use auto-detection",484,330,205);
   EnableWindow(GetDlgItem(host,632),v.wall);EnableWindow(GetDlgItem(host,633),v.wall&&!v.engine.empty());
   label(L"Stream Deck",316,421,660,26,2);
   button(87,L"Create shortcut...",316,456,230);break;
 case 6:
   label(L"Profiles",316,173,660,26,2);
   button(11,L"Import profile",316,212,210);button(15,L"Export selected",539,212,210);
   label(L"All profiles, shortcuts and settings",316,294,660,27,2);
   button(91,L"Create backup",316,328,210);button(92,L"Restore backup",539,328,210);
   button(18,L"Delete all profiles...",316,454,210);break;
 case 7:
   check(548,L"Keep a local diagnostic log",v.logging,175);
   label(L"Includes memory, Windows build, hardware counts, graphics vendor and switch timing. Nothing is uploaded automatically.",316,230,635,72);
   button(549,L"Show log in Explorer",316,317,238);button(85,L"About",570,317,172);
   button(600,L"Report bugs/request features",316,386,307);break;
 }
 label(L"Changes are saved immediately.",316,590,625,29,0,71);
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
 label(L"Add an action",316,94,450,42,1);
 button(555,L"Apply profile",829,94,177);
 searchField(316,155,690);listBox(514,316,207,698,386,60);
 for(int i=0;i<8;i++)control(560+i,L"BUTTON",categoryNames[i],316+i%2*355,207+i/2*98,341,84,BS_OWNERDRAW|WS_TABSTOP,2);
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
 button(556,L"Add profile action...",316,315,223);
 button(531,L"Guided Steps",316,364,223);button(534,L"Backups & imports",555,364,223);
}

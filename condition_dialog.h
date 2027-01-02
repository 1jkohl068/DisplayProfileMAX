#pragma once
#include "condition_picker.h"
namespace profileRules {
struct Conditions {
 HWND w{};
 int index=-1,offset=0;
 Rule rule,original;
 Devices radios,monitors;
 bool loaded=false,building=false;
 DevicesResult probeBluetooth(bool connected){
  try{return async(launch::async,bluetooth,connected).get();}
  catch(...){return {};}
 }
 static constexpr int perPage=5;
 static int base(int row){return 200+10*row;}
 HWND make(int id,LPCWSTR type,S text,int x,int y,int width,int height,DWORD flags){
  bool button=!_wcsicmp(type,L"BUTTON")&&(flags&BS_TYPEMASK)==BS_PUSHBUTTON;
  if(button)flags|=BS_OWNERDRAW;
  auto c=control(id,type,text,290+x*144/100,advanced?180+y*2:216+(y-60)*53/34,
    width*144/100,height*16/10,flags);
  if(appearance::dark)appearance::child(c,0);
  return c;
 }
 HWND dropdown(int id,int x,int y,int width){
  return make(id,L"COMBOBOX",L"",x,y,width,155,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
 }
 void clock(int id,int x,int y,int time){
  auto c=make(id,DATETIMEPICK_CLASS,L"",x,y,80,21,WS_TABSTOP|DTS_TIMEFORMAT|DTS_UPDOWN);
  SYSTEMTIME st{};GetLocalTime(&st);st.wHour=time/60;st.wMinute=time%60;
  DateTime_SetSystemtime(c,GDT_VALID,&st);
  SendMessageW(c,DTM_SETFORMATW,0,(LPARAM)L"h:mm tt");
 }
 int minute(int id){
  SYSTEMTIME t{};DateTime_GetSystemtime(GetDlgItem(w,id),&t);
  return t.wHour*60+t.wMinute;
 }
 bool advanced=false;
 Devices speakers,mics;
 future<DevicesResult> pending;
 DevicesResult latest;
 Devices& devicesFor(int k){
  if(k==Speakers||k==Microphone){
   auto& list=k==Speakers?speakers:mics;
   if(list.empty()){list=outputs(k==Speakers?eRender:eCapture);list.erase(list.begin());}
   return list;
  }
  return k==Connected||k==Disconnected?radios:monitors;
 }
 void number(int id,int x,int y,int value){
  auto box=make(id,L"EDIT",to_wstring(value),x,y,55,19,WS_TABSTOP|ES_NUMBER|ES_CENTER|WS_BORDER);
  SendMessageW(box,EM_SETLIMITTEXT,5,0);
 }
 void options(){
  int id=301;
  for(auto label:{L"Return to the previous setup when the rule stops matching",L"Evaluate this rule when the tray app starts",L"Only switch from Default"}){
   make(id,L"BUTTON",label,14,41+22*(id-301),475,19,WS_TABSTOP|BS_AUTOCHECKBOX);
   CheckDlgButton(w,id,(id==301?rule.restore:id==302?rule.startup:rule.onlyDefault)?BST_CHECKED:BST_UNCHECKED);
   ++id;
  }
  make(304,L"STATIC",L"Match for (seconds)",14,117,145,16,0);
  make(305,L"STATIC",L"Cooldown (seconds)",180,117,145,16,0);
  make(306,L"STATIC",L"Priority (10 is highest)",345,117,145,16,0);
  number(307,14,137,rule.duration);number(308,180,137,rule.cooldown);number(309,345,137,rule.priority);
  make(310,L"STATIC",L"0 to 3600",14,162,145,16,0);
  make(311,L"STATIC",L"0 to 86400",180,162,145,16,0);
  make(312,L"STATIC",L"1 to 10",345,162,145,16,0);
 }
 void live(){
  if(building||advanced||!IsWindowEnabled(w)||rule.terms.empty())return;
  collect();
  auto test=rule;test.enabled=true;
  if(needsBT(test)){
   if(pending.valid()&&pending.wait_for(chrono::seconds(0))==future_status::ready){
    try{latest=pending.get();}catch(...){latest={};}
   }
   if(!pending.valid()){
    try{pending=async(launch::async,bluetooth,true);}catch(...){latest={};}
   }
  }
  Sample sample({test});sample.bt=latest;
  for(int i=0;i<perPage&&offset+i<int(test.terms.size());++i){
   auto&t=test.terms[offset+i];
   bool missing=((appKind(t.kind)||deviceKind(t.kind))&&t.id.empty())||(limit(t.kind)&&(t.a<1||t.a>limit(t.kind)));
   auto value=missing?Unknown:sample.check(t);
   auto c=GetDlgItem(w,base(i)+6);
   SetWindowTextW(c,missing?L"Set up":value==Yes?L"Met":value==No?L"Unmet":L"Unknown");
   InvalidateRect(c,nullptr,TRUE);
  }
 }
 static void paint(DRAWITEMSTRUCT& d){
  wchar_t text[24]{};GetWindowTextW(d.hwndItem,text,24);
  auto dc=d.hDC;
  FillRect(dc,&d.rcItem,bg);
  auto col=S(text)==L"Met"?RGB(44,179,115):S(text)==L"Unmet"?RGB(146,149,154):RGB(228,159,46);
  auto dot=CreateSolidBrush(col);
  auto pen=SelectObject(dc,GetStockObject(NULL_PEN)),old=SelectObject(dc,dot);
  int y=d.rcItem.bottom/2,r=max(3,y/4);
  Ellipse(dc,1,y-r,2*r+1,y+r);SelectObject(dc,old);SelectObject(dc,pen);DeleteObject(dot);
  RECT b=d.rcItem;b.left+=2*r+5;
  SetTextColor(dc,appearance::dark?appearance::text:GetSysColor(COLOR_BTNTEXT));SetBkMode(dc,TRANSPARENT);
  DrawTextW(dc,text,-1,&b,DT_SINGLELINE|DT_VCENTER);
 }
 void collect(){
  rule.name=textOf(100);
  int chosen=send(102,CB_GETCURSEL);
  if(chosen>=0&&chosen<int(profiles.size()))rule.profile=profiles[chosen].name;
  if(advanced){
   rule.restore=IsDlgButtonChecked(w,301)==BST_CHECKED;
   rule.startup=IsDlgButtonChecked(w,302)==BST_CHECKED;
   rule.onlyDefault=IsDlgButtonChecked(w,303)==BST_CHECKED;
   rule.duration=GetDlgItemInt(w,307,nullptr,FALSE);
   rule.cooldown=GetDlgItemInt(w,308,nullptr,FALSE);
   rule.priority=GetDlgItemInt(w,309,nullptr,FALSE);
   return;
  }

  for(int i=0;i<perPage&&offset+i<int(rule.terms.size());++i){
   auto&t=rule.terms[offset+i];int id=base(i);
   if(limit(t.kind))t.a=GetDlgItemInt(w,id+2,nullptr,FALSE);
   if(t.kind==At||t.kind==Between)t.a=minute(id+2);
   if(t.kind==Between)t.b=minute(id+3);
  }
 }
 void hint(S text){SetDlgItemTextW(w,110,text.c_str());}
 void row(int i){
  int n=offset+i,id=base(i),y=60+34*i;
  auto&t=rule.terms[n];
  if(!n)make(id,L"STATIC",L"When",14,y+4,45,16,0);
  else {
   auto op=dropdown(id,14,y,51);
   for(auto s:{L"AND",L"OR"})SendMessageW(op,CB_ADDSTRING,0,(LPARAM)s);
   SendMessageW(op,CB_SETCURSEL,t.either,0);
  }
  auto grip=make(id+1,L"STATIC",names[t.kind],68,y,145,21,SS_OWNERDRAW|SS_NOTIFY|WS_TABSTOP);
  SetWindowSubclass(grip,pointer,651,(DWORD_PTR)this);
  make(id+6,L"STATIC",L"Unknown",399,y,67,21,SS_OWNERDRAW);
  if(limit(t.kind)){
   number(id+2,216,y,t.a);
   make(id+3,L"STATIC",t.kind==Idle?L"minutes (1-720)":t.kind==ChargeBelow?L"% (1-100)":L"displays (1-32)",279,y+4,115,16,0);
  }else if(t.kind==At||t.kind==Between){
   clock(id+2,216,y,t.a);
   if(t.kind==Between){
    make(id+4,L"STATIC",L"to",296,y+4,16,17,SS_CENTER);clock(id+3,312,y,t.b);
   }
  }else if(appKind(t.kind)){
   make(id+2,L"BUTTON",t.id.empty()?L"Choose app...":leaf(t.id),216,y,176,21,WS_TABSTOP|BS_PUSHBUTTON);
  }else if(t.kind==Day){
   auto box=dropdown(id+2,216,y,176);
   for(auto day:{L"Sunday",L"Monday",L"Tuesday",L"Wednesday",L"Thursday",L"Friday",L"Saturday"})
     SendMessageW(box,CB_ADDSTRING,0,(LPARAM)day);
   SendMessageW(box,CB_SETCURSEL,t.a,0);
  }else if(deviceKind(t.kind)){
   bool bt=t.kind==Connected||t.kind==Disconnected;
   if(bt&&!loaded){
     loaded=true;hint(L"Reading paired Bluetooth devices...");
     auto result=probeBluetooth(false);
     radios=move(result.list);
     if(radios.empty())hint(L"No paired devices found. For an Xbox controller, try Xbox / XInput connected.");
   }
   auto& list=devicesFor(t.kind);
   auto box=dropdown(id+2,216,y,176);
   if(!t.id.empty()&&none_of(list.begin(),list.end(),[&](auto&d){return d.first==t.id;}))
     list.emplace_back(t.id,t.label);
   int pick=0;
   SendMessageW(box,CB_ADDSTRING,0,(LPARAM)L"Choose device...");
   for(auto&[key,name]:list){
     S label=name;
     if(bt&&key.size()>5)label+=L"  ("+key.substr(key.size()-5)+L")";
     int r=SendMessageW(box,CB_ADDSTRING,0,(LPARAM)label.c_str());
     if(key==t.id)pick=r;
   }
   SendMessageW(box,CB_SETCURSEL,pick,0);
  }else make(id+2,L"STATIC",t.kind==Pad||t.kind==NoPad?L"Any XInput controller":L"Windows system state",216,y+4,176,16,0);
  make(id+5,L"BUTTON",L"\u00d7",471,y,23,21,WS_TABSTOP|BS_PUSHBUTTON);
 }
 Rules saved;
 vector<int> library;
 int split=425,mask=1,dragKind=-1,source=-1,drop=-1,searchTop=0;
 POINT start{};
 bool moving=false;
 S statePath(){return dir+L"\\conditions-view.txt";}
 void remember(){putText(statePath(),to_wstring(split)+L" "+to_wstring(mask));}
 void layoutLists(){
  auto place=[](int id,int y,int h){
   MoveWindow(GetDlgItem(host,id),px(14),px(y),px(250),px(h),TRUE);
  };
  int top=send(651,LB_GETTOPINDEX),bottom=send(653,LB_GETTOPINDEX);
  place(651,125,split-125);place(652,split,18);place(654,split+22,25);
  place(653,split+53,623-split);
  send(651,LB_SETTOPINDEX,top);send(653,LB_SETTOPINDEX,bottom);
  InvalidateRect(w,nullptr,TRUE);
 }
 void populate(int top){
  auto query=textOf(650);
  auto box=GetDlgItem(w,651);
  SendMessageW(box,WM_SETREDRAW,FALSE,0);
  send(651,LB_RESETCONTENT);library.clear();
  auto add=[&](int i,LPCWSTR label){library.push_back(i);send(651,LB_ADDSTRING,0,(LPARAM)label);};
  if(query.empty()){
   for(int g=0;g<10;g++){
    if(g==1)continue;
    add(-g-1,categories[g]);
    if(!(mask&(1<<g)))continue;
    for(int k=0;k<Count;k++){
     if(g==0?(k==Running||k==Pad||k==Connected||k==Between||k==At||k==ScreenOn):descriptions[k].group==g)
       add(k,names[k]);
    }
   }
  }else{
   for(int k=0;k<Count;k++){
    auto& d=descriptions[k];
    auto match=S(names[k])+L" "+categories[d.group]+L" "+d.help;
    if(StrStrIW(match.c_str(),query.c_str()))add(k,names[k]);
   }
   if(library.empty())add(-99,L"No matching conditions");
  }
  send(651,LB_SETTOPINDEX,top);
  SendMessageW(box,WM_SETREDRAW,TRUE,0);InvalidateRect(box,nullptr,TRUE);
 }
 void savedRows(bool reveal=false){
  int top=send(653,LB_GETTOPINDEX);
  send(653,LB_RESETCONTENT);
  for(auto&r:saved)send(653,LB_ADDSTRING,0,(LPARAM)titleOf(r).c_str());
  if(saved.empty())send(653,LB_ADDSTRING,0,(LPARAM)L"No saved rules yet");
  send(653,LB_SETCURSEL,index);
  if(!reveal)send(653,LB_SETTOPINDEX,top);
 }
 void draw(){
  building=true;
  for(int i=0;i<perPage;i++)for(int j=0;j<=6;j++)if(auto c=GetDlgItem(w,base(i)+j))DestroyWindow(c);
  for(int j=301;j<=312;j++)if(auto c=GetDlgItem(w,j))DestroyWindow(c);
  int n=rule.terms.size();
  offset=clamp(offset,0,max(0,n-perPage));
  for(int id:{104,106,107,108,109,655})ShowWindow(GetDlgItem(w,id),advanced?SW_HIDE:SW_SHOW);
  SetDlgItemTextW(w,113,advanced?L"Back to conditions":L"Advanced options");
  SetDlgItemTextW(w,108,n?(to_wstring(offset+1)+L" - "+to_wstring(min(n,offset+perPage))+L" of "+to_wstring(n)).c_str():L"");
  EnableWindow(GetDlgItem(w,107),offset>0);
  EnableWindow(GetDlgItem(w,109),offset+perPage<n);
  EnableWindow(GetDlgItem(w,112),index>=0);
  SetDlgItemTextW(w,106,orNext?L"Next uses OR":L"+ OR group");
  EnableWindow(GetDlgItem(w,106),n!=0&&n<32);
  if(advanced)options();
  else for(int i=0;i<perPage&&offset+i<n;i++)row(i);
  hint(advanced?L"Automatic return uses Undo. A manual switch cancels it.":L"AND joins conditions. OR starts an alternative group.");
  building=false;live();
  InvalidateRect(w,nullptr,TRUE);
 }
 bool orNext=false;
 void load(int i){
  advanced=orNext=false;offset=0;index=i;
  rule=i<0?Rule{}:saved[i];
  if(i<0)rule.profile=profiles[selected].name;
  else rule.name=titleOf(rule);
  SetDlgItemTextW(w,100,rule.name.c_str());
  send(102,CB_SETCURSEL,named(profiles,rule.profile));
  original=rule;draw();savedRows();
 }
 bool dirty(){
  collect();
  return rule.name!=original.name||encoded({rule})!=encoded({original});
 }
 bool discard(){return !dirty()||ask(w,L"Discard unsaved condition changes?");}
 bool persist(Rules next){
  auto prefs=preferences();
  if(encoded(prefs.rules)!=encoded(saved)){hint(L"Rules changed elsewhere. Reopen Conditions before saving.");return false;}
  prefs.rules=next;
  if(!savePrefs(prefs)){hint(L"Could not save conditions.");return false;}
  saved=move(next);
  PostMessageW(trayWindow(),WM_APP+118,0,0);
  return true;
 }
 void toggle(int i){
  if(i<0||i>=int(saved.size()))return;
  auto next=saved;next[i].enabled=!next[i].enabled;
  if(!persist(move(next)))return;
  if(i==index)original.enabled=rule.enabled=saved[i].enabled;
  InvalidateRect(GetDlgItem(w,653),nullptr,FALSE);
  hint(titleOf(saved[i])+(saved[i].enabled?L" enabled.":L" paused."));
 }
 void save(){
  if(rule.name.find_first_not_of(L" ")==S::npos){
   hint(L"Give this configuration a name.");SetFocus(GetDlgItem(w,100));return;
  }
  for(int i=0;i<int(saved.size());i++)if(i!=index&&!_wcsicmp(titleOf(saved[i]).c_str(),rule.name.c_str())){
   hint(L"That name is already in use. Choose another.");return;
  }
  if(index<0&&saved.size()>=64){hint(L"Up to 64 configurations can be saved.");return;}
  auto next=saved;
  if(index<0)next.push_back(rule);else next[index]=rule;
  if(!persist(move(next)))return;
  if(index<0)index=int(saved.size())-1;
  original=rule;savedRows(true);hint(rule.enabled?L"Saved and enabled.":L"Saved. Use the switch on the left to enable it.");
 }
 void insert(int k,int slot,int from=-1){
  collect();
  int n=int(rule.terms.size());slot=clamp(slot,0,n);
  if(from>=0){
   moveTerm(rule.terms,from,slot);
   if(slot>from)--slot;
  }else{
   if(n>=32){hint(L"Each configuration can have up to 32 conditions.");return;}
   Term t;t.kind=k;t.either=slot>0&&orNext;
   if(k==Between){t.a=1140;t.b=1380;}
   if(limit(k))t.a=k==Idle?5:k==ChargeBelow?20:1;
   rule.terms.insert(rule.terms.begin()+slot,t);
  }
  orNext=advanced=false;
  offset=clamp(offset,max(0,slot-perPage+1),slot);
  draw();
 }
 void chooseRow(int i){
  if(i<0||i>=int(library.size()))return;
  int k=library[i];
  if(k==-99)return;
  if(k<0){
   int top=send(651,LB_GETTOPINDEX);
   mask^=1<<(-1-k);remember();
   populate(top);send(651,LB_SETCURSEL,i);send(651,LB_SETTOPINDEX,top);
  }else insert(k,rule.terms.size());
 }
 void scroll(int direction){
  if(advanced)return;
  int next=clamp(offset+direction,0,max(0,int(rule.terms.size())-perPage));
  if(next!=offset){collect();offset=next;draw();}
 }
 int picked=-1;
 void selectSaved(int i){
  if(i>=int(saved.size())||i==index)return;
  if(discard())load(i);
 }
 static LRESULT CALLBACK pointer(HWND c,UINT msg,WPARAM key,LPARAM b,UINT_PTR,DWORD_PTR data){
  auto& d=*(Conditions*)data;int id=GetDlgCtrlID(c);
  if(msg==WM_NCDESTROY)RemoveWindowSubclass(c,pointer,651);
  if(msg==WM_SETCURSOR&&id!=651&&id!=653){
   SetCursor(LoadCursorW(nullptr,id==652?IDC_SIZENS:IDC_SIZEALL));return TRUE;
  }
  if(msg==WM_GETDLGCODE&&b){
   auto k=((MSG*)b)->wParam;
   if(k==VK_RETURN||k==VK_SPACE||k==VK_UP||k==VK_DOWN)return DLGC_WANTMESSAGE;
  }
  if(msg==WM_KEYDOWN){
   int dir=key==VK_UP?-1:key==VK_DOWN?1:0;
   if(dir&&id==652){d.split=clamp(d.split+dir*12,235,535);d.layoutLists();d.remember();return 0;}
   if(dir&&id<250){
    int i=d.offset+(id-201)/10;
    d.insert(-1,i+(dir>0?2:-1),i);SetFocus(GetDlgItem(host,base(clamp(i+dir-d.offset,0,perPage-1))+1));return 0;
   }
   if(key==VK_SPACE||key==VK_RETURN){
    if(id==651)d.chooseRow(send(id,LB_GETCURSEL));
    if(id==653){
     int i=send(id,LB_GETCURSEL);
     if(key==VK_SPACE)d.toggle(i);else if(i>=0)d.selectSaved(i);
    }
    return 0;
   }
  }
  if(msg==WM_MOUSEMOVE&&id==651){
   auto hit=send(id,LB_ITEMFROMPOINT,0,b);
   if(!HIWORD(hit)&&LOWORD(hit)<d.library.size()){
    int k=d.library[LOWORD(hit)];
    if(k>=0)d.hint(descriptions[k].help);
   }
  }
  if(msg==WM_LBUTTONDBLCLK)return 0;
  if(msg==WM_LBUTTONDOWN){
   SetFocus(c);
   d.source=d.dragKind=d.picked=-1;d.moving=false;
   GetCursorPos(&d.start);ScreenToClient(host,&d.start);
   if(id==652)d.dragKind=-2;
   else if(id==651||id==653){
    auto hit=send(id,LB_ITEMFROMPOINT,0,b);
    int i=LOWORD(hit);RECT rect{};
    if(HIWORD(hit)||send(id,LB_GETITEMRECT,i,(LPARAM)&rect)==LB_ERR||short(HIWORD(b))>=rect.bottom)return 0;
    if(id==653){
     if(short(LOWORD(b))>=rect.right-px(51))d.toggle(i);
     else d.selectSaved(i);
     return 0;
    }
    if(i>=int(d.library.size()))return 0;
    int top=send(id,LB_GETTOPINDEX);
    send(id,LB_SETCURSEL,i);send(id,LB_SETTOPINDEX,top);
    if(d.library[i]<0){d.chooseRow(i);return 0;}
    d.dragKind=d.library[i];d.picked=i;
   }else{
    d.source=d.offset+(id-201)/10;
    d.dragKind=d.rule.terms[d.source].kind;
   }
   SetCapture(host);return 0;
  }
  return DefSubclassProc(c,msg,key,b);
 }
 void cancel(){
  if(dragKind==-2)remember();
  dragKind=source=picked=drop=-1;moving=false;
  InvalidateRect(w,nullptr,TRUE);
 }
 bool mouse(UINT msg){
  if(dragKind==-1)return false;
  if(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE){cancel();return false;}
  if(msg!=WM_MOUSEMOVE&&msg!=WM_LBUTTONUP)return false;
  POINT p;GetCursorPos(&p);ScreenToClient(w,&p);
  int x=MulDiv(p.x,96,dpi),y=MulDiv(p.y,96,dpi);
  if(dragKind==-2){
   SetCursor(LoadCursorW(nullptr,IDC_SIZENS));
   int next=clamp(y-9,235,535);
   if(next!=split){split=next;layoutLists();}
  }else{
   moving=moving||abs(p.x-start.x)>px(4)||abs(p.y-start.y)>px(4);
   int next=moving&&x>=289&&x<1047&&y>=193&&y<=527&&!advanced?
    clamp(offset+max(0,(y-206)/53),offset,min(int(rule.terms.size()),offset+perPage)):-1;
   if(moving)SetCursor(LoadCursorW(nullptr,next>=0?IDC_SIZEALL:IDC_NO));
   if(next!=drop){drop=next;InvalidateRect(w,nullptr,TRUE);}
  }
  if(msg==WM_LBUTTONUP){
   int k=dragKind,slot=drop,i=source,row=picked;bool click=!moving;
   cancel();ReleaseCapture();
   if(k>=0&&slot>=0)insert(k,slot,i);
   else if(click&&row>=0)chooseRow(row);
  }
  return true;
 }
 void line(HDC dc){
  if(drop<0)return;
  int y=px(206+53*(drop-offset));
  visuals::fill(dc,{px(306),y,px(1030),y+px(3)},visuals::accent());
 }
 bool paintItem(DRAWITEMSTRUCT& d){
  using namespace visuals;
  int id=d.CtlID,i=int(d.itemID);auto dc=d.hDC;auto r=d.rcItem;int y=(r.top+r.bottom)/2;
  if(id>=200&&id<250&&id%10==6){paint(d);return true;}
  if(id==652){
   fill(dc,r,side);fill(dc,{0,y,r.right,y+1},border());
   rounded(dc,{px(99),y-px(2),px(151),y+px(3)},muted,3);return true;
  }
  if(id==655){
   fill(dc,r,paper);InflateRect(&r,-1,-1);
   rounded(dc,r,paper,8,border(),true);
   text(dc,rule.terms.empty()?L"Drag a condition here or click one in the sidebar":L"Drop another condition here",r,muted,0,DT_CENTER);return true;
  }
  bool grip=id>=201&&id<250&&id%10==1;
  if(!grip&&id!=651&&id!=653)return false;
  fill(dc,r,grip?paper:side);
  if(!grip&&i<0)return true;
  if((id==653&&index==i)||(d.itemState&ODS_SELECTED&&id==651)){
   InflateRect(&r,-1,-1);rounded(dc,r,selection,7);
  }
  if(d.itemState&ODS_FOCUS)DrawFocusRect(dc,&r);
  r.left+=px(8);r.right-=px(6);
  if(id==653){
   if(i>=int(saved.size())){text(dc,L"No saved rules yet",r,muted,4);return true;}
   auto& v=saved[i];RECT pill{r.right-px(38),y-px(11),r.right,y+px(11)};
   rounded(dc,pill,v.enabled?teal:muted,11);
   int left=pill.left+px(v.enabled?19:3);
   rounded(dc,{left,y-px(8),left+px(16),y+px(8)},RGB(255,255,255),8);
   r.right-=px(44);auto a=r;a.bottom=y+px(1);r.top=y;
   text(dc,titleOf(v),a,ink,2);text(dc,v.profile,r,muted,4);return true;
  }
  if(!grip&&i>=int(library.size()))return true;
  int k=grip?offset+(id-201)/10:library[i];
  if(k==-99){text(dc,L"No matching conditions",r,muted);return true;}
  if(k<0){
   int group=-1-k;
   icon(dc,mask&(1<<group)?Icon::down:Icon::right,r.left,y,muted,14);
   r.left+=px(23);text(dc,categories[group],r,ink,2);return true;
  }
  if(grip){
   if(k>=int(rule.terms.size()))return true;
   k=rule.terms[k].kind;
  }
  if(!grip&&textOf(650).empty())r.left+=px(13);
  for(int v:{-2,2})fill(dc,{r.left,y+px(v),r.left+px(11),y+px(v)+max(1,px(1))},muted);
  r.left+=px(19);text(dc,names[k],r,ink,grip?2:0);return true;
 }
 HWND show(){
  w=host;loaded=false;radios.clear();monitors.clear();mics.clear();speakers.clear();latest={};
  saved=preferences().rules;
  for(auto&m:detect())monitors.emplace_back(m.screen.id,m.screen.label);
  wistringstream input(readText(statePath()));int s,g;
  if(input>>s>>g){split=clamp(s,235,535);mask=g&1023;}
  auto first=control(650,L"EDIT",L"",16,83,246,29,ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP);
  send(650,EM_SETCUEBANNER,TRUE,(LPARAM)L"Search conditions");
  listBox(651,14,125,250,split-125,32);
  control(652,L"STATIC",L"Resize lists",14,split,250,18,SS_OWNERDRAW|SS_NOTIFY|WS_TABSTOP);
  label(L"Saved configurations",14,split+22,250,25,2,654);
  listBox(653,14,split+53,250,623-split,49);
  for(int id:{651,652,653})SetWindowSubclass(GetDlgItem(w,id),pointer,651,(DWORD_PTR)this);
  populate(0);
  label(L"Conditions",308,84,335,45,1);
  button(656,L"+ New configuration",844,89,183);
  label(L"Configuration name",309,141,306,22,2);
  label(L"Apply profile",679,141,290,22,2);
  control(100,L"EDIT",L"",309,164,345,31,ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP);
  send(100,EM_SETLIMITTEXT,48);send(100,EM_SETCUEBANNER,TRUE,(LPARAM)L"e.g. Evening gaming");
  control(102,L"COMBOBOX",L"",679,164,348,320,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
  for(auto&p:profiles)send(102,CB_ADDSTRING,0,(LPARAM)p.name.c_str());
  control(655,L"STATIC",L"",309,480,718,43,SS_OWNERDRAW);
  button(106,L"+ OR group",309,537,123);
  button(113,L"Advanced options",445,537,158);
  button(107,L"Up",797,537,55);label(L"",866,546,98,22,4,108);
  button(109,L"Down",965,537,62);
  label(L"",309,584,718,34,4,110);
  button(112,L"Delete",309,637,98);
  button(111,L"Test rule",734,637,125);
  button(657,L"Save configuration",872,637,155);
  load(-1);SetTimer(w,119,1500,nullptr);
  return first;
 }
 void command(int id,int code){
  if(building)return;
  if(id==650&&code==EN_CHANGE){
   bool clear=textOf(650).empty();
   if(!searching&&!clear)searchTop=send(651,LB_GETTOPINDEX);
   searching=!clear;populate(clear?searchTop:0);return;
  }
  if(code!=BN_CLICKED&&code!=CBN_SELCHANGE)return;
  collect();
  if(id==656){if(discard())load(-1);return;}
  if(id==113){advanced=!advanced;draw();return;}
  if(id==106){
   orNext=!orNext;SetDlgItemTextW(w,106,orNext?L"Next uses OR":L"+ OR group");
   hint(orNext?L"Add the first condition of the new group from the sidebar.":L"Next condition joins with AND.");return;
  }
  if(id==107||id==109){scroll(id==107?-1:1);return;}
  if(id==112&&index>=0){
   if(ask(w,L"Delete "+titleOf(saved[index])+L"? The profile will stay.")){
    auto next=saved;next.erase(next.begin()+index);if(persist(move(next)))load(-1);
   }
   return;
  }
  if(id==111||id==657){
   if(rule.duration>3600||rule.cooldown>86400||rule.priority<1||rule.priority>10){hint(L"Check timing and priority in Advanced options.");return;}
   if(rule.terms.empty()){hint(L"Choose a condition from the sidebar first.");return;}
   if(!validRule(rule)){hint(L"Check the configuration name, app or device selections, times and numeric limits.");return;}
   if(id==657){save();return;}
   auto test=rule;test.enabled=true;Sample s({test});
   if(needsBT(test))s.bt=probeBluetooth(true);
   auto result=match(test,[&](auto&t){return s.check(t);});
   hint(result==Yes?L"Matches now. No profile was applied.":result==No?L"Does not match now. No profile was applied.":L"Windows could not report one or more states.");return;
  }
  if(id<200||id>=250)return;
  int n=offset+(id-200)/10,j=id%10;
  if(n>=int(rule.terms.size()))return;
  auto&t=rule.terms[n];
  if(j==5&&code==BN_CLICKED){
   bool start=t.either;rule.terms.erase(rule.terms.begin()+n);
   if(n<int(rule.terms.size())&&(start||!n))rule.terms[n].either=n!=0;
   if(rule.terms.empty())orNext=false;
   draw();return;
  }
  if(j==2&&appKind(t.kind)&&code==BN_CLICKED){
   auto file=pickApplication(L"Choose trigger application",false,false,w);
   if(!file.empty()){t.id=file;t.label=leaf(file);SetDlgItemTextW(w,id,t.label.c_str());}
   return;
  }
  if(code!=CBN_SELCHANGE)return;
  int k=send(id,CB_GETCURSEL);
  if(k<0)return;
  if(!j)t.either=k==1;
  else if(j==2){
   if(t.kind==Day)t.a=k;
   else{
    auto& list=devicesFor(t.kind);
    if(k>0&&k<=int(list.size())){t.id=list[k-1].first;t.label=list[k-1].second;}
    else if(!k){t.id.clear();t.label.clear();}
   }
  }
 }
 bool searching=false;
};
inline Conditions tab;
}

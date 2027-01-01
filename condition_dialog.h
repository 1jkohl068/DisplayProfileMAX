#pragma once
#include "condition_picker.h"
namespace profileRules {
struct Dialog {
 HWND w{};
 int index=0,offset=0;
 Rule rule,original;
 Devices radios,monitors;
 bool loaded=false,building=false;
 DevicesResult probeBluetooth(bool connected){
  try{return async(launch::async,bluetooth,connected).get();}
  catch(...){return {};}
 }
 static constexpr int perPage=3;
 static int base(int row){return 200+10*row;}
 HWND make(int id,LPCWSTR type,S text,int x,int y,int width,int height,DWORD flags){
  RECT r{x,y,x+width,y+height};MapDialogRect(w,&r);
  auto c=CreateWindowW(type,text.c_str(),WS_CHILD|WS_VISIBLE|flags,r.left,r.top,r.right-r.left,r.bottom-r.top,w,(HMENU)(INT_PTR)id,app,nullptr);
  SendMessageW(c,WM_SETFONT,SendMessageW(w,WM_GETFONT,0,0),TRUE);return c;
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
  FillRect(dc,&d.rcItem,appearance::dark?appearance::brush():GetSysColorBrush(COLOR_3DFACE));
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
  rule.enabled=IsDlgButtonChecked(w,103)==BST_CHECKED;
  if(advanced){
   rule.restore=IsDlgButtonChecked(w,301)==BST_CHECKED;
   rule.startup=IsDlgButtonChecked(w,302)==BST_CHECKED;
   rule.onlyDefault=IsDlgButtonChecked(w,303)==BST_CHECKED;
   rule.duration=GetDlgItemInt(w,307,nullptr,FALSE);
   rule.cooldown=GetDlgItemInt(w,308,nullptr,FALSE);
   rule.priority=GetDlgItemInt(w,309,nullptr,FALSE);
   return;
  }
  rule.enabled=IsDlgButtonChecked(w,103)==BST_CHECKED;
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
  make(id+1,L"BUTTON",names[t.kind],70,y,139,21,WS_TABSTOP|BS_PUSHBUTTON);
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
 void draw(){
  building=true;
  for(int i=0;i<perPage;i++)for(int j=0;j<=6;j++)if(auto c=GetDlgItem(w,base(i)+j))DestroyWindow(c);
  for(int j=301;j<=312;j++)if(auto c=GetDlgItem(w,j))DestroyWindow(c);
  for(int j=104;j<=109;j++)ShowWindow(GetDlgItem(w,j),advanced?SW_HIDE:SW_SHOW);
  SetDlgItemTextW(w,113,advanced?L"Back to conditions":L"Advanced options  +");
  SetDlgItemTextW(w,114,(to_wstring(rule.terms.size())+L" conditions     /     Priority "+to_wstring(rule.priority)).c_str());
  if(advanced){
    options();hint(L"Return uses Undo. A later manual switch cancels automatic return.");
    appearance::dialog(w);building=false;return;
  }
  int n=rule.terms.size();
  offset=min(offset,max(0,(n-1)/perPage*perPage));
  EnableWindow(GetDlgItem(w,107),offset>0);
  EnableWindow(GetDlgItem(w,109),offset+perPage<n);
  EnableWindow(GetDlgItem(w,105),n<32);
  EnableWindow(GetDlgItem(w,106),n>0&&n<32);
  EnableWindow(GetDlgItem(w,112),!original.terms.empty());
  SetDlgItemTextW(w,108,(to_wstring(offset/perPage+1)+L" / "+to_wstring(max(1,(n+perPage-1)/perPage))).c_str());
  hint(n?L"Runs once when the rule becomes true. Test rule checks without applying.":L"Add a condition to begin.");
  for(int i=0;i<perPage&&offset+i<n;i++)row(i);
  appearance::dialog(w);
  building=false;live();
 }
 void load(int i){
  advanced=false;index=i;offset=0;rule={};rule.profile=profiles[i].name;
  for(auto&r:preferencesCopy())if(r.profile==rule.profile)rule=r;
  original=rule;
  CheckDlgButton(w,103,rule.enabled?BST_CHECKED:BST_UNCHECKED);draw();
 }
 Rules preferencesCopy(){return preferences().rules;}
 void save(bool remove){
  auto v=preferences();auto& all=v.rules;
  all.erase(remove_if(all.begin(),all.end(),[&](auto&r){return r.profile==rule.profile;}),all.end());
  if(!remove)all.push_back(rule);
  if(!savePrefs(v)){hint(L"Could not save settings.");return;}
  PostMessageW(trayWindow(),WM_APP+118,0,0);EndDialog(w,IDOK);
 }
 bool discard(){
  wostringstream a,b;write(a,{original});write(b,{rule});
  return a.str()==b.str()||ask(w,L"Discard unsaved rule changes?");
 }
 void command(int id,int code){
  if(building||(code!=BN_CLICKED&&code!=CBN_SELCHANGE))return;
  collect();
  if(id==113){advanced=!advanced;draw();return;}
  if(id==IDCANCEL){if(discard())EndDialog(w,IDCANCEL);return;}
  if(id==102&&code==CBN_SELCHANGE){
    int i=SendDlgItemMessageW(w,102,CB_GETCURSEL,0,0);
    if(i<0||i==index)return;
    if(discard())load(i);else SendDlgItemMessageW(w,102,CB_SETCURSEL,index,0);
  }else if(id==105||id==106){
    if(rule.terms.size()>=32)return;
    int kind=Picker::choose(w);if(kind<0)return;
    Term t;t.kind=kind;t.either=id==106&&!rule.terms.empty();
    if(kind==Between){t.a=1140;t.b=1380;}
    if(limit(kind))t.a=kind==Idle?5:kind==ChargeBelow?20:1;
    offset=rule.terms.size()/perPage*perPage;
    rule.terms.push_back(t);draw();SetFocus(GetDlgItem(w,base((rule.terms.size()-1)%perPage)+1));
  }else if(id==107||id==109){offset=max(0,offset+(id==107?-perPage:perPage));draw();}
  else if(id==112){if(ask(w,L"Delete the rule for "+rule.profile+L"? The profile will stay."))save(true);}
  else if(id==111||id==IDOK){
   if(rule.duration>3600||rule.cooldown>86400||rule.priority<1||rule.priority>10){hint(L"Check duration, cooldown and priority in Advanced options.");return;}
   if(!validRule(rule)){hint(L"Complete each row. Check numeric limits and use different start and end times.");return;}
   if(id==IDOK){save(false);return;}
   auto test=rule;test.enabled=true;Sample s({test});
   if(needsBT(test))s.bt=probeBluetooth(true);
   auto result=match(test,[&](auto&t){return s.check(t);});
   hint(result==Yes?L"Matches now. No profile was applied.":result==No?L"Does not match now. No profile was applied.":L"Windows could not report one or more device or app states.");
  }else if(id>=200&&id<240){
   int n=offset+(id-200)/10,j=id%10;
   if(n>=int(rule.terms.size()))return;
   auto&t=rule.terms[n];
   if(j==5&&code==BN_CLICKED){
    bool start=t.either;rule.terms.erase(rule.terms.begin()+n);
    if(n<int(rule.terms.size())&&(start||!n))rule.terms[n].either=n!=0;
    draw();return;
   }
   if(j==2&&appKind(t.kind)&&code==BN_CLICKED){
    auto file=pickApplication(L"Choose trigger application",false,false,w);
    if(!file.empty()){t.id=file;t.label=leaf(file);SetDlgItemTextW(w,id,t.label.c_str());}
    return;
   }
   if(j==1&&code==BN_CLICKED){
    int k=Picker::choose(w);if(k<0||k==t.kind)return;
    bool either=t.either;t={};t.either=either;t.kind=k;
    if(k==Between){t.a=1140;t.b=1380;}
    if(limit(k))t.a=k==Idle?5:k==ChargeBelow?20:1;
    draw();SetFocus(GetDlgItem(w,id));return;
   }
   if(code!=CBN_SELCHANGE)return;
   int k=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);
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
 }
 static INT_PTR CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
  if(m==WM_INITDIALOG){
   auto&d=*(Dialog*)b;d.w=w;SetWindowLongPtrW(w,DWLP_USER,b);
   for(auto&p:profiles)SendDlgItemMessageW(w,102,CB_ADDSTRING,0,(LPARAM)p.name.c_str());
   for(auto&m:detect())d.monitors.emplace_back(m.screen.id,m.screen.label);
   SendDlgItemMessageW(w,102,CB_SETCURSEL,selected,0);d.load(selected);SetTimer(w,1,1500,nullptr);return TRUE;
  }
  auto d=(Dialog*)GetWindowLongPtrW(w,DWLP_USER);
  if(!d)return FALSE;
  if(m==WM_TIMER&&a==1){d->live();return TRUE;}
  if(m==WM_DRAWITEM&&a>=200&&a<230&&a%10==6){paint(*(DRAWITEMSTRUCT*)b);return TRUE;}
  if(m==WM_CLOSE){d->command(IDCANCEL,0);return TRUE;}
  if(m==WM_COMMAND){d->command(LOWORD(a),HIWORD(a));return TRUE;}
  return FALSE;
 }
};
inline void open(){Dialog d;if(DialogBoxParamW(app,MAKEINTRESOURCEW(33),host,Dialog::proc,(LPARAM)&d)==-1)info(L"Unable to open conditional profiles.",host);}
}

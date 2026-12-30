#pragma once
S textOf(int id){
 wchar_t buf[1025]{};GetDlgItemTextW(host,id,buf,1025);return buf;
}
void entry(int id,S value,int x,int y,int width,bool numeric=false){
 control(id,L"EDIT",value,x,y,width,31,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL|(numeric?ES_NUMBER:0));
 send(id,EM_SETLIMITTEXT,numeric?4:1024);
}
void hintFor(int id,LPCWSTR text){send(id,EM_SETCUEBANNER,TRUE,(LPARAM)text);}
bool checked(int id){return send(id,BM_GETCHECK)==BST_CHECKED;}
void check(int id,S name,int y,bool on){
 control(id,L"BUTTON",name,36,y,638,30,BS_AUTOCHECKBOX|WS_TABSTOP);
 send(id,BM_SETCHECK,on?BST_CHECKED:BST_UNCHECKED);
}
void enableStream(){
 for(int i:{121,122,123,124,125,126,127})EnableWindow(GetDlgItem(host,i),checked(120));
}
S browserPath;
vector<Action> actions;
Devices conditions,connectedScreens;
int row9=-1;
bool loadingRow=false;
void showAction(){
 int row=send(130,LB_GETCURSEL);
 if(row<0||row>=int(actions.size()))return;
 loadingRow=true;row9=row;
 auto o=optionOf(draft,page,actions[row].id);
 if(page==Delay)SetDlgItemTextW(host,131,to_wstring(o?o->n[0]:0).c_str());
 else{
   int n=o?o->n[0]+1:0;
   send(132,CB_SETCURSEL,n);
   SetDlgItemTextW(host,133,o?o->data.c_str():L"");
   EnableWindow(GetDlgItem(host,133),n>=1&&n<=4);
   EnableWindow(GetDlgItem(host,134),n>=1&&n<=4);
 }
 loadingRow=false;
}
void updateAction(){
 if(loadingRow||row9<0||row9>=int(actions.size()))return;
 auto&a=actions[row9];
 int n=page==Delay?_wtoi(textOf(131).c_str()):int(send(132,CB_GETCURSEL));
 removeOption(draft,page,a.id);
 if(n<=0)return;
 Option o;o.kind=page;o.target=a.id;o.label=a.label.substr(0,950);
 if(page==Delay)o.n[0]=n;
 else{
   o.n[0]=n-1;o.label+=L" / "+conditions[n].second;
   if(n<=4)o.data=textOf(133);
 }
 draft.options.push_back(o);
}
void wizard9(){
 auto o=optionOf(draft,page);
 if(page==Streaming){
   check(120,L"Enable streaming mode",108,o);
   browserPath=o?o->data:L"";
   label(L"Browser",36,155,570,25,2,121);
   control(122,L"EDIT",browserPath.empty()?L"Default browser":browserPath,36,184,346,31,WS_BORDER|ES_READONLY|ES_AUTOHSCROLL);
   button(123,L"Browse...",392,182,125);button(124,L"Use default",527,182,146);
   check(125,L"Fullscreen browser",236,o&&o->n[0]);
   label(L"Website URL",36,282,465,26,2,126);
   entry(127,o?o->target:S(),36,311,637);hintFor(127,L"Example: https://www.youtube.com/");
   enableStream();return;
 }
 if(page==Delay||page==Condition){
   pruneRules(draft);actions=actionList(draft);row9=-1;
   label(actions.empty()?L"No actions yet. Go back to add an action first.":page==Delay?
     L"Select an action and enter a wait in seconds before it runs. Zero means no delay.":
     L"Select an action, then choose when it should run. Other actions will still run.",36,104,640,52);
   control(130,L"LISTBOX",L"",36,161,635,132,WS_BORDER|WS_TABSTOP|WS_VSCROLL|WS_HSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT);
   for(auto&a:actions)send(130,LB_ADDSTRING,0,(LPARAM)a.label.c_str());
   send(130,LB_SETHORIZONTALEXTENT,px(2300));
   if(actions.empty())return;
   if(page==Delay){
     label(L"Delay before selected action (0 to 3600 seconds)",36,322,450);
     entry(131,L"0",506,318,140,true);
   }else{
     conditions={{L"0",L"Always"},{L"1",L"Only if app is running"},{L"2",L"Only if app is closed"},
        {L"3",L"Only if display is connected"},{L"4",L"Only if display is disconnected"},
        {L"5",L"Only on AC power"},{L"6",L"Only on battery"}};
     combo(132,36,305,635,conditions,L"0");
     control(133,L"EDIT",L"",36,355,455,32,WS_BORDER|ES_READONLY|ES_AUTOHSCROLL);
     button(134,L"Choose...",502,353,169);
   }
   send(130,LB_SETCURSEL,0);showAction();return;
 }
 if(page==Wallpaper){
   label(L"Choose a saved preset or a playback command. Use the monitor number shown in Wallpaper Engine.",36,103,640,48);
   choices.clear();
   for(auto name:{L"Open wallpaper file",L"Load playlist",L"Load display profile",L"Pause",L"Resume",L"Stop",L"Mute",L"Unmute",L"Next wallpaper",L"Remove wallpaper",L"Hide desktop icons",L"Show desktop icons"})
     choices.emplace_back(to_wstring(choices.size()),name);
   combo(140,36,158,311,choices,L"0");
   Devices screens{{L"0",L"Default / all screens"}};
   for(int i=1;i<=16;i++)screens.emplace_back(to_wstring(i),L"Monitor "+to_wstring(i));
   combo(141,362,158,310,screens,L"0");
   entry(142,L"",36,202,493);hintFor(142,L"File path, playlist name or display profile name");
   button(143,L"Browse...",539,199,134);
   entry(144,L"",36,244,323);hintFor(144,L"Wallpaper preset (optional)");
   button(145,L"Add",374,241,135);button(146,L"Remove",522,241,151);
   control(147,L"LISTBOX",L"",36,293,637,120,WS_BORDER|LBS_NOINTEGRALHEIGHT|WS_TABSTOP|WS_VSCROLL|WS_HSCROLL);
   optionRows.clear();
   for(int i=0;i<int(draft.options.size());i++)if(draft.options[i].kind==Wallpaper){
     optionRows.push_back(i);send(147,LB_ADDSTRING,0,(LPARAM)describe(draft.options[i]).c_str());
   }
   send(147,LB_SETHORIZONTALEXTENT,px(2600));send(147,LB_SETCURSEL,optionRows.size()-1);return;
 }
}
bool collect9(bool validate){
 if(page==Streaming){
   if(!checked(120))removeOption(draft,Streaming);
   if(checked(120)){
     Option o;o.kind=Streaming;o.target=textOf(127);o.data=browserPath;o.n[0]=checked(125);
     auto existing=find_if(draft.options.begin(),draft.options.end(),[](auto&x){return x.kind==Streaming;});
     if(existing==draft.options.end())draft.options.push_back(o);else *existing=o;
     if(validate&&!sensible(o)){info(L"Enter a complete http:// or https:// website address.",host);return false;}
   }
 }
 if(validate&&(page==Delay||page==Condition)){
   for(auto&o:draft.options)if(o.kind==page&&!sensible(o)){
     info(page==Delay?L"Use a delay from 0 to 3600 seconds.":L"Choose the app or display for each condition.",host);return false;
   }
 }
 return true;
}
void command9(int id,int code){
 if(id==120)enableStream();
 if(id==123||id==124){
   S file=id==123?choose(host):S();
   if(id==123&&!exe(file))return;
   browserPath=file;SetDlgItemTextW(host,122,file.empty()?L"Default browser":file.c_str());
 }
 if(id==130&&code==LBN_SELCHANGE)showAction();
 if(id==131&&code==EN_CHANGE)updateAction();
 if(id==132&&code==CBN_SELCHANGE){
   int n=send(132,CB_GETCURSEL);
   SetDlgItemTextW(host,133,L"");
   EnableWindow(GetDlgItem(host,133),n>=1&&n<=4);
   EnableWindow(GetDlgItem(host,134),n>=1&&n<=4);
   updateAction();
 }
 if(id==134){
   int n=send(132,CB_GETCURSEL);S value;
   if(n<=2)value=pickApplication(L"Choose an app");
   else{
     auto list=detect();HMENU menu=CreatePopupMenu();int i=0;
     for(auto&m:list)AppendMenuW(menu,MF_STRING,++i,m.screen.label.c_str());
     if(!i)info(L"No displays were detected.",host);
     RECT r;GetWindowRect(GetDlgItem(host,134),&r);
     int k=TrackPopupMenu(menu,TPM_RETURNCMD,r.left,r.bottom,0,host,nullptr);
     DestroyMenu(menu);if(k>0)value=list[k-1].screen.id;
   }
   if(!value.empty()){SetDlgItemTextW(host,133,value.c_str());updateAction();}
 }
 if(id==140&&code==CBN_SELCHANGE){
   int n=send(140,CB_GETCURSEL);
   EnableWindow(GetDlgItem(host,141),n<2||n==8||n==9);
   EnableWindow(GetDlgItem(host,142),n<3);
   for(int i:{143,144})EnableWindow(GetDlgItem(host,i),!n);
 }
 if(id==143){
   auto f=fileDialog(L"Wallpaper projects and media\0*.json;*.mp4;*.webm;*.jpg;*.png;*.html\0All files\0*.*\0",L"json");
   if(!f.empty())SetDlgItemTextW(host,142,f.c_str());
 }
 if(id==145){
   Option o;o.kind=Wallpaper;int n=o.n[0]=send(140,CB_GETCURSEL);
   if(n<0||n>=int(choices.size()))return;
   o.n[1]=n>=2&&n!=8&&n!=9?0:send(141,CB_GETCURSEL);
   o.label=choices[n].second;
   if(o.n[1])o.label+=L" / Monitor "+to_wstring(o.n[1]);
   if(n<3)o.target=textOf(142);
   if(!n)o.data=textOf(144);
   if(!sensible(o)||o.data.find(L'"')!=S::npos||(!n&&!exists(o.target))){info(L"Choose an existing wallpaper file or enter a saved name.",host);return;}
   auto&v=draft.options;
   v.erase(remove_if(v.begin(),v.end(),[&](auto&a){return a.kind==Wallpaper&&a.n[0]==n&&a.n[1]==o.n[1];}),v.end());
   v.push_back(o);render();
 }
 if(id==146){
   int i=send(147,LB_GETCURSEL);if(i>=0&&i<int(optionRows.size())){draft.options.erase(draft.options.begin()+optionRows[i]);render();}
 }
}

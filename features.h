#pragma once
Order order=defaultOrder();
vector<int> steps;

Profile original;
void beginBuilder(){
  original=draft;
  steps=stepsFor(order,draft,preferences().wall);
  page=Basics;
}
struct Chooser{
  Order list;
  bool wallpaper=preferences().wall;
  int count(){return featureCount-int(!wallpaper);}
  void filter(){
    if(wallpaper)return;
    auto it=find_if(list.begin(),list.end(),[](int k){return abs(k)==Wallpaper;});
    if(it!=list.end())rotate(it,it+1,list.end());
  }
  HWND view=nullptr;
  int drag=-1;
  HWND tip=nullptr;
  // A tracking tooltip follows the help column, including after rows move.
  int hover=-1;
  void help(int row){
    if(hover==row)return;
    TOOLINFOW tool{sizeof(tool)};
    tool.hwnd=view;tool.uId=1;tool.uFlags=TTF_TRACK|TTF_ABSOLUTE;
    SendMessageW(tip,TTM_TRACKACTIVATE,FALSE,(LPARAM)&tool);
    hover=row;
    if(row<0)return;
    tool.lpszText=const_cast<wchar_t*>(featureInfo(abs(list[row])).help);
    SendMessageW(tip,TTM_UPDATETIPTEXTW,0,(LPARAM)&tool);
    POINT pt;GetCursorPos(&pt);
    SendMessageW(tip,TTM_TRACKPOSITION,0,MAKELPARAM(pt.x+10,pt.y+18));
    SendMessageW(tip,TTM_TRACKACTIVATE,TRUE,(LPARAM)&tool);
  }
  static LRESULT CALLBACK track(HWND w,UINT m,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR data){
    auto &p=*(Chooser*)data;
    if(m==WM_SYSKEYDOWN&&(a==VK_UP||a==VK_DOWN)){
      int i=ListView_GetNextItem(w,-1,LVNI_SELECTED);
      p.move(i,i+(a==VK_UP?-1:1));return 0;
    }
    if(m==WM_MOUSEMOVE&&p.drag<0){
      TRACKMOUSEEVENT ev{sizeof(ev),TME_LEAVE,w,0};TrackMouseEvent(&ev);
      LVHITTESTINFO hit{};GetCursorPos(&hit.pt);ScreenToClient(w,&hit.pt);
      int row=ListView_SubItemHitTest(w,&hit);
      p.help(hit.iSubItem==1?row:-1);
    }else if(m==WM_MOUSELEAVE||m==WM_MOUSEWHEEL||m==WM_VSCROLL||m==WM_LBUTTONDOWN||m==WM_KEYDOWN)p.help(-1);
    if(m==WM_NCDESTROY)RemoveWindowSubclass(w,track,1);
    return DefSubclassProc(w,m,a,b);
  }
  void sync(){
    for(int i=0;i<count();i++)
      list[i]=(ListView_GetCheckState(view,i)?1:-1)*abs(list[i]);
  }
  void refresh(int row){
    help(-1);ListView_DeleteAllItems(view);
    for(int i=0;i<count();i++){
      LVITEMW item{};item.iItem=i;item.mask=LVIF_TEXT;
      S caption=S(L"\u2550   ")+title(abs(list[i]));
      item.pszText=caption.data();
      ListView_InsertItem(view,&item);wchar_t mark[]=L"?";ListView_SetItemText(view,i,1,mark);ListView_SetCheckState(view,i,list[i]>0);
    }
    ListView_SetItemState(view,row,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    ListView_EnsureVisible(view,row,FALSE);
  }
  void move(int a,int b){
    if(a<0||b<0||a>=count()||b>=count()||a==b)return;
    sync();
    if(a<b)rotate(list.begin()+a,list.begin()+a+1,list.begin()+b+1);
    else rotate(list.begin()+b,list.begin()+a,list.begin()+a+1);
    refresh(b);
  }
  static INT_PTR CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_INITDIALOG){
      auto &p=*(Chooser*)b;SetWindowLongPtrW(w,DWLP_USER,b);
      p.filter();p.view=GetDlgItem(w,201);
      ListView_SetExtendedListViewStyle(p.view,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
      RECT r;GetClientRect(p.view,&r);
      LVCOLUMNW col{};col.mask=LVCF_WIDTH;col.cx=r.right-GetSystemMetrics(SM_CXVSCROLL)-4;
      int width=GetSystemMetrics(SM_CXVSCROLL)*2;
      col.cx-=width;ListView_InsertColumn(p.view,0,&col);
      col.cx=width;col.mask|=LVCF_FMT;col.fmt=LVCFMT_CENTER;ListView_InsertColumn(p.view,1,&col);
      p.tip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
          CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,w,nullptr,app,nullptr);
      TOOLINFOW tool{sizeof(tool)};tool.hwnd=p.view;tool.uId=1;tool.uFlags=TTF_TRACK|TTF_ABSOLUTE;
      wchar_t initial[]=L"Help";tool.lpszText=initial;
      SendMessageW(p.tip,TTM_ADDTOOLW,0,(LPARAM)&tool);
      SendMessageW(p.tip,TTM_SETMAXTIPWIDTH,0,px(300));
      SetWindowSubclass(p.view,track,1,(DWORD_PTR)&p);
      p.refresh(0);return TRUE;
    }
    auto p=(Chooser*)GetWindowLongPtrW(w,DWLP_USER);if(!p)return FALSE;
    if(m==WM_NOTIFY && a==201 && ((NMHDR*)b)->code==LVN_BEGINDRAG){
      p->drag=((NMLISTVIEW*)b)->iItem;SetCapture(w);return TRUE;
    }
    if(m==WM_MOUSEMOVE&&p->drag>=0){
      LVHITTESTINFO hit{};GetCursorPos(&hit.pt);ScreenToClient(p->view,&hit.pt);
      int i=ListView_HitTest(p->view,&hit);
      if(i>=0&&i!=p->drag){p->move(p->drag,i);p->drag=i;}
      RECT r;GetClientRect(p->view,&r);
      if(hit.pt.y<8||hit.pt.y>r.bottom-8)
        SendMessageW(p->view,WM_VSCROLL,hit.pt.y<8?SB_LINEUP:SB_LINEDOWN,0);
      return TRUE;
    }
    if(m==WM_LBUTTONUP||m==WM_CAPTURECHANGED){
      p->drag=-1;if(GetCapture()==w)ReleaseCapture();
    }
    if(m==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(m!=WM_COMMAND)return FALSE;
    int id=LOWORD(a);

    if(id==204){p->list=defaultOrder();p->filter();p->refresh(0);}
    if(id==IDCANCEL)EndDialog(w,0);
    if(id==IDOK){
      p->sync();
      if(!validOrder(p->list)||!writeData(featureFile(),&p->list,sizeof(Order)))info(L"Couldn't save builder preferences.",w);
      else {order=p->list;EndDialog(w,1);}
    }
    return TRUE;
  }
};
void chooseFeatures(){
  Chooser c{order};DialogBoxParamW(app,MAKEINTRESOURCEW(17),host,Chooser::proc,(LPARAM)&c);
}
void menus(){
  HMENU bar=CreateMenu(),file=CreatePopupMenu(),edit=CreatePopupMenu();
  if(!portable)AppendMenuW(file,MF_STRING|(startup()?MF_CHECKED:0),17,L"Start at sign-in");
  AppendMenuW(file,MF_STRING,19,L"Check for updates");
  AppendMenuW(file,MF_STRING,85,L"About DisplayProfile MAX");
  AppendMenuW(file,MF_SEPARATOR,0,nullptr);
  AppendMenuW(file,MF_STRING,18,L"Delete all profiles...");
  AppendMenuW(file,MF_STRING,86,L"Close editor");
  AppendMenuW(edit,MF_STRING,90,L"Duplicate profile...");
  AppendMenuW(edit,MF_STRING,91,L"Back up settings...");
  AppendMenuW(edit,MF_STRING,92,L"Restore backup...");
  AppendMenuW(edit,MF_SEPARATOR,0,nullptr);
  AppendMenuW(edit,MF_STRING,11,L"Import...");
  AppendMenuW(edit,MF_STRING,15,L"Export...");
  AppendMenuW(edit,MF_STRING,87,L"Create Stream Deck shortcut...");
  AppendMenuW(edit,MF_SEPARATOR,0,nullptr);
  AppendMenuW(edit,MF_STRING,82,L"Choose features...");
  AppendMenuW(edit,MF_STRING,80,L"Shortcut Manager...");
  AppendMenuW(bar,MF_POPUP,(UINT_PTR)file,L"&File");
  AppendMenuW(bar,MF_POPUP,(UINT_PTR)edit,L"&Edit");
  AppendMenuW(bar,MF_STRING,89,L"&Options...");
  SetMenu(host,bar);
}

void enableOptions(HWND w){
 for(int id:{107,108,203,204})EnableWindow(GetDlgItem(w,id),IsDlgButtonChecked(w,105)==BST_CHECKED);
 for(int id:{109,110})EnableWindow(GetDlgItem(w,id),IsDlgButtonChecked(w,106)==BST_CHECKED);
}
INT_PTR CALLBACK generalOptions(HWND w,UINT m,WPARAM a,LPARAM){
 static Preferences v;
 if(m==WM_INITDIALOG){
   v=preferences();int id=101;
   CheckDlgButton(w,111,v.stabilize?BST_CHECKED:BST_UNCHECKED);
   CheckDlgButton(w,112,v.logging?BST_CHECKED:BST_UNCHECKED);
   for(bool b:{v.steam,v.toggle,v.tray,v.confirm,v.puck,v.wall})CheckDlgButton(w,id++,b?BST_CHECKED:BST_UNCHECKED);
   for(int i:{107,108}){
     auto box=GetDlgItem(w,i);
     SendMessageW(box,CB_ADDSTRING,0,(LPARAM)L"None");
     for(auto&p:profiles)SendMessageW(box,CB_ADDSTRING,0,(LPARAM)p.name.c_str());
     SendMessageW(box,CB_SETCURSEL,named(profiles,i==107?v.connected:v.disconnected)+1,0);
   }
   SetDlgItemTextW(w,109,v.engine.empty()?L"Auto-detect installation":v.engine.c_str());
   enableOptions(w);return TRUE;
 }
 if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(a)==IDCANCEL)){EndDialog(w,0);return TRUE;}
 if(m!=WM_COMMAND)return FALSE;
 if(LOWORD(a)==105||LOWORD(a)==106){enableOptions(w);return TRUE;}
 if(LOWORD(a)==110){
   auto file=choose(w);if(file.empty())return TRUE;
   if(_wcsicmp(leaf(file).c_str(),L"wallpaper32.exe")&&_wcsicmp(leaf(file).c_str(),L"wallpaper64.exe")){
     info(L"Choose wallpaper32.exe or wallpaper64.exe.",w);return TRUE;
   }
   v.engine=file;SetDlgItemTextW(w,109,file.c_str());return TRUE;
 }
 if(LOWORD(a)==113){
   if(GetFileAttributesW(logPath().c_str())==INVALID_FILE_ATTRIBUTES)info(L"No diagnostic log yet. Enable logging and switch profiles first.",w);
   else if(!launchApp(logPath()))info(L"Open the log with a text editor.\n"+logPath(),w);
   return TRUE;
 }
 if(LOWORD(a)!=IDOK)return FALSE;
 int id=101;
 bool stable=IsDlgButtonChecked(w,111)==BST_CHECKED;
 if(stable==v.stabilize)stable=preferences().stabilize;
 v.stabilize=stable;
 v.logging=IsDlgButtonChecked(w,112)==BST_CHECKED;
 for(bool*b:{&v.steam,&v.toggle,&v.tray,&v.confirm,&v.puck,&v.wall})*b=IsDlgButtonChecked(w,id++)==BST_CHECKED;
 auto get=[&](int control){
   int n=SendDlgItemMessageW(w,control,CB_GETCURSEL,0,0)-1;
   return n>=0&&n<int(profiles.size())?profiles[n].name:S();
 };
 v.connected=get(107);v.disconnected=get(108);
 if(savePrefs(v)){PostMessageW(trayWindow(),optionsChanged,0,0);EndDialog(w,1);}
 else info(L"Could not save options.",w);
 return TRUE;
}

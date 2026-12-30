#pragma once
Order order=defaultOrder();
vector<int> steps;
S featureFile(){return dir+L"\\builder.dat";}
Profile original;
void beginBuilder(){
  original=draft;
  steps=stepsFor(order,draft);
  page=Basics;
}
struct Chooser{
  Order list;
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
    for(int i=0;i<featureCount;i++)
      list[i]=(ListView_GetCheckState(view,i)?1:-1)*abs(list[i]);
  }
  void refresh(int row){
    help(-1);ListView_DeleteAllItems(view);
    for(int i=0;i<featureCount;i++){
      LVITEMW item{};item.iItem=i;item.mask=LVIF_TEXT;
      item.pszText=const_cast<wchar_t*>(title(abs(list[i])));
      ListView_InsertItem(view,&item);wchar_t mark[]=L"?";ListView_SetItemText(view,i,1,mark);ListView_SetCheckState(view,i,list[i]>0);
    }
    ListView_SetItemState(view,row,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    ListView_EnsureVisible(view,row,FALSE);
  }
  void move(int a,int b){
    if(a<0||b<0||a>=featureCount||b>=featureCount||a==b)return;
    sync();
    if(a<b)rotate(list.begin()+a,list.begin()+a+1,list.begin()+b+1);
    else rotate(list.begin()+b,list.begin()+a,list.begin()+a+1);
    refresh(b);
  }
  static INT_PTR CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_INITDIALOG){
      auto &p=*(Chooser*)b;SetWindowLongPtrW(w,DWLP_USER,b);
      p.view=GetDlgItem(w,201);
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
    int id=LOWORD(a),i=ListView_GetNextItem(p->view,-1,LVNI_SELECTED);
    if(id==202||id==203)p->move(i,i+(id==202?-1:1));
    if(id==204){p->list=defaultOrder();p->refresh(0);}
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
  AppendMenuW(file,MF_STRING|(startup()?MF_CHECKED:0),17,L"Start at sign-in");
  AppendMenuW(file,MF_STRING,19,L"Check for updates");
  AppendMenuW(file,MF_STRING,85,L"About DisplayProfile MAX");
  AppendMenuW(file,MF_SEPARATOR,0,nullptr);
  AppendMenuW(file,MF_STRING,18,L"Reset all profiles...");
  AppendMenuW(file,MF_STRING,86,L"Close editor");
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

INT_PTR CALLBACK generalOptions(HWND w,UINT m,WPARAM a,LPARAM){
 if(m==WM_INITDIALOG){
   CheckDlgButton(w,101,autoCloseSteam()?BST_CHECKED:BST_UNCHECKED);
   return TRUE;
 }
 if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(a)==IDCANCEL)){EndDialog(w,0);return TRUE;}
 if(m!=WM_COMMAND||LOWORD(a)!=IDOK)return FALSE;
 DWORD value=IsDlgButtonChecked(w,101)==BST_CHECKED;
 if(writeData(optionsPath(),&value,sizeof(value)))EndDialog(w,1);
 else info(L"Could not save options.",w);
 return TRUE;
}

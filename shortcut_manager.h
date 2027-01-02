#pragma once
SystemKeys readSystemKeys() {
  SystemKeys keys{};
  for (int i=0;i<4;++i) keys[i]=int(SendMessageW(trayWindow(),getKeyMsg,i,0));
  return keys;
}
S keyConflict(int key,int skip) {
  if(!key)return {};
  if(key==cycleKey&&any_of(profiles.begin(),profiles.end(),[](auto&p){return p.cycles();})) return L"Profile cycling";
  auto keys=readSystemKeys();
  for(int i=0;i<4;++i)
    if(i!=skip && keys[i]==key)return systemName(i);
  for(int i=0;i<(int)profiles.size();++i)
    if(i+4!=skip && profiles[i].key==key)return profiles[i].name;
  return {};
}
S saveError(LRESULT status) {
  if(status<0) return shortcut(int(-status))+
    L" is already assigned or unavailable in Windows. Choose another combination.";
  return L"Couldn't save. Wait for switching to finish and try again.";
}
LRESULT storeProfiles(const Profiles &next,int retry=0,bool clearRules=false) {
  S tmp=settings+L".pending";
  if(!valid(next)||!save(tmp,next))return 0;
  auto result=SendMessageW(trayWindow(),reloadMsg,retry,clearRules);
  DeleteFileW(tmp.c_str());
  return result;
}
struct Manager {
  HWND w;
  SystemKeys keys;
  int row=0;
  LRESULT sendTo(int id,UINT msg,WPARAM a=0,LPARAM b=0) {
    return SendDlgItemMessageW(w,id,msg,a,b);
  }
  int keyFor(int i) {return i<4?keys[i]:profiles[i-4].key;}
  void show(int key) {
    int mods=modifiers(key);
    for(int i=0;i<4;++i)
      CheckDlgButton(w,102+i,(mods&(i==0?2:i==1?1:1<<i))?BST_CHECKED:BST_UNCHECKED);
    for(int i=0;i<sendTo(106,CB_GETCOUNT);++i)
      if(sendTo(106,CB_GETITEMDATA,i)==(key&255))sendTo(106,CB_SETCURSEL,i);
    EnableWindow(GetDlgItem(w,109),row!=0);
    EnableWindow(GetDlgItem(w,108),row<4);
    SetDlgItemTextW(w,107,row==0?
      L"Restore startup displays and supported settings changed by DisplayProfile MAX. Profiles are kept. Scripts and lost work cannot be undone.":
      L"Choose a key and modifiers, then save. A shortcut marked unavailable is not active. Clear it or choose another combination.");
  }
  void refresh() {
    keys=readSystemKeys();
    sendTo(101,LB_RESETCONTENT);
    for(int i=0;i<(int)profiles.size()+4;++i) {
      int k=keyFor(i);
      S text=i<4?S(systemName(i)):L"Profile   "+profiles[i-4].name;
      text+=L"     /     "+(k?shortcut(k):S(L"Unassigned"));
      if(i==1&&k&&!hasBigPicture(profiles))text+=L"   (inactive)";
      else if(k&&!SendMessageW(trayWindow(),boundMsg,k,0))text+=L"   (unavailable)";
      sendTo(101,LB_ADDSTRING,0,(LPARAM)text.c_str());
    }
    sendTo(101,LB_SETHORIZONTALEXTENT,1100);
    sendTo(101,LB_SETCURSEL,row);
    show(keyFor(row));
  }
  void saveRow() {
    int index=sendTo(106,CB_GETCURSEL);
    if(index<0)return;
    int mods=0;
    for(int i=0;i<4;++i)
      if(IsDlgButtonChecked(w,102+i)==BST_CHECKED)mods|=i==0?2:i==1?1:1<<i;
    int key=chord(mods,int(sendTo(106,CB_GETITEMDATA,index)));
    if(!key&&!row){info(L"Choose a shortcut for emergency display recovery.",w);return;}
    if(!validChord(key)){
      info(L"Choose a modifier such as Ctrl or Alt. Reserved shortcuts and plain typing keys cannot be assigned.",w);
      return;
    }
    S conflict=keyConflict(key,row);
    if(!conflict.empty()){
      info(shortcut(key)+L" is already used by "+conflict+L".",w);return;
    }
    LRESULT status;
    if(row<4)status=SendMessageW(trayWindow(),changeKeyMsg,row,key);
    else {
      auto next=profiles;next[row-4].key=key;
      status=storeProfiles(next,key);
      if(status==1)profiles=next;
    }
    if(status!=1){info(saveError(status),w);return;}
    refresh();
    SetDlgItemTextW(w,107,row==1&&!hasBigPicture(profiles)?
      L"Saved. This shortcut activates when a profile opens Big Picture.":
      L"Shortcut saved. The change is active now.");
  }
  static INT_PTR CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b) {
    if(m==WM_INITDIALOG) {
    appearance::dialog(w);
      auto &self=*(Manager*)b;
      self.w=w;
      SetWindowLongPtrW(w,DWLP_USER,b);
      for(int vk=0;vk<256;++vk)if(!vk||availableKey(vk)){
        S label=vk?keyName(vk):L"No shortcut";
        int i=self.sendTo(106,CB_ADDSTRING,0,(LPARAM)label.c_str());
        self.sendTo(106,CB_SETITEMDATA,i,vk);
      }
      self.refresh();
      return TRUE;
    }
    if(m==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(m!=WM_COMMAND)return FALSE;
    auto p=(Manager*)GetWindowLongPtrW(w,DWLP_USER);
    if(!p)return FALSE;
    int id=LOWORD(a);
    if(id==IDCANCEL)EndDialog(w,0);
    else if(id==101&&HIWORD(a)==LBN_SELCHANGE){
      int i=p->sendTo(101,LB_GETCURSEL);
      if(i>=0){p->row=i;p->show(p->keyFor(i));}
    } else if(id==108&&p->row<4)p->show(defaultKeys[p->row]);
    else if(id==109&&p->row)p->show(0);
    else if(id==IDOK)p->saveRow();
    else return FALSE;
    return TRUE;
  }
};
void manageKeys(){
  Manager manager{};
  DialogBoxParamW(app,MAKEINTRESOURCEW(16),host,Manager::proc,(LPARAM)&manager);
}

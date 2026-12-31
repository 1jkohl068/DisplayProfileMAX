#pragma once
#include "processes.h"
struct AppPicker {
  S title, choice;
  bool closing=false,expanded=false,opening=false;
  vector<appswitch::Group> apps;
  bool complete = false;
  static BOOL CALLBACK window(HWND w, LPARAM ptr) {
    if (IsWindowVisible(w) && GetWindowTextLengthW(w) &&
        !(GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)) {
      DWORD pid = 0;
      GetWindowThreadProcessId(w, &pid);
      reinterpret_cast<set<DWORD> *>(ptr)->insert(pid);
    }
    return TRUE;
  }
  void refresh() {
    vector<appswitch::Member> members;
    auto scan=processes(closing?&members:nullptr);
    complete=scan.complete;
    set<DWORD> visible;
    EnumWindows(window,(LPARAM)&visible);
    if(closing)apps=appswitch::groupApps(members);
    else{
      apps.clear();
      map<S,size_t,appswitch::IgnoreCase> ids;
      for(auto&[pid,file]:scan.paths){
        if(file.size()>1024||appswitch::equal(file,core)||appswitch::equal(file,ui))continue;
        auto client=opening?appswitch::steamClient(file):S();
        auto row=ids.emplace(!client.empty()&&exists(client)?client:file,apps.size());
        if(row.second)apps.push_back({row.first->first,{},false});
        apps[row.first->second].members.push_back({pid,0,0,file});
      }
    }
    for(auto&g:apps)for(auto&m:g.members)if(visible.count(m.pid))g.visible=true;
    stable_sort(apps.begin(),apps.end(),[](auto&a,auto&b){
      if(a.visible!=b.visible)return a.visible>b.visible;
      return appswitch::IgnoreCase{}(leaf(a.file),leaf(b.file));
    });
  }
  void expand(HWND w){
    expanded=!expanded;
    RECT r{12,55,348,expanded?135:207};MapDialogRect(w,&r);
    MoveWindow(GetDlgItem(w,103),r.left,r.top,r.right-r.left,r.bottom-r.top,TRUE);
    ShowWindow(GetDlgItem(w,108),expanded?SW_SHOW:SW_HIDE);
    SetDlgItemTextW(w,107,expanded?L"Hide processes":L"Show processes");
    details(w);
  }
  int selection(HWND w) {
    HWND list = GetDlgItem(w, 103);
    int i = SendMessageW(list, LB_GETCURSEL, 0, 0);
    return i == LB_ERR ? -1 : (int)SendMessageW(list, LB_GETITEMDATA, i, 0);
  }
  void details(HWND w) {
    int i = selection(w);
    bool valid = i >= 0 && i < (int)apps.size();
    EnableWindow(GetDlgItem(w, IDOK), valid);
    EnableWindow(GetDlgItem(w,107),valid||expanded);
    S list;
    if(valid&&expanded){
      auto roots=appswitch::mainProcesses(apps[i]);
      for(auto&m:apps[i].members){
        bool root=any_of(roots.begin(),roots.end(),[&](auto&x){return m.pid==x.pid;});
        list+=to_wstring(m.pid)+(closing&&root?L" (main)   ":L"   ")+m.file+L"\r\n";
      }
    }
    SetDlgItemTextW(w,108,list.c_str());
    SetDlgItemTextW(w, 105, valid ? apps[i].file.c_str() : L"");
    SetDlgItemTextW(
        w, 104,
        valid ? L"Executable path"
        : !complete
            ? L"Try Refresh or Browse."
            : L"No matches. Try Browse.");
  }
  void filter(HWND w) {
    wchar_t q[256]{};
    GetDlgItemTextW(w, 101, q, 256);
    HWND list = GetDlgItem(w, 103);
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    int count = 0;
    for (int i = 0; i < (int)apps.size(); i++) {
      auto &[file, members, visible] = apps[i];
      if (*q &&
          FindStringOrdinal(FIND_FROMSTART, file.c_str(), -1, q, -1, TRUE) < 0)
        continue;
      S text=leaf(file)+L"    "+to_wstring(members.size())+(members.size()==1?L" process":L" processes")+(visible ? L"" : L"    (background)");
      int row = SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)text.c_str());
      if (row >= 0) {
        SendMessageW(list, LB_SETITEMDATA, row, i);
        ++count;
      }
    }
    if (count)
      SendMessageW(list, LB_SETCURSEL, 0, 0);
    SendMessageW(list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(list, nullptr, TRUE);
    SetDlgItemTextW(w, 110,
                    (L"Running apps   (" + to_wstring(count) + L")").c_str());
    details(w);
  }
  static INT_PTR CALLBACK dialog(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_INITDIALOG) {
    appearance::dialog(w);
      SetWindowLongPtrW(w, DWLP_USER, b);
      auto &picker = *(AppPicker *)b;
      SetWindowTextW(w, picker.title.c_str());
      SendDlgItemMessageW(w, 101, EM_SETCUEBANNER, TRUE,
                          (LPARAM)L"Search by app name or path");
      SendDlgItemMessageW(w, 101, EM_SETLIMITTEXT, 255, 0);
      ShowWindow(GetDlgItem(w,108),SW_HIDE);
      picker.refresh();
      picker.filter(w);
      SetFocus(GetDlgItem(w, 101));
      return FALSE;
    }
    if (m == WM_CLOSE) {
      EndDialog(w, IDCANCEL);
      return TRUE;
    }
    if (m != WM_COMMAND)
      return FALSE;
    auto self = (AppPicker *)GetWindowLongPtrW(w, DWLP_USER);
    if (!self)
      return FALSE;
    int id = LOWORD(a), code = HIWORD(a);
    if (id == IDCANCEL)
      EndDialog(w, IDCANCEL);
    else if (id == 101 && code == EN_CHANGE)
      self->filter(w);
    else if(id==107)self->expand(w);
    else if (id == 102) {
      self->refresh();
      self->filter(w);
    } else if (id == 103 && code == LBN_SELCHANGE)
      self->details(w);
    else if (id == 106) {
      S path = choose(w);
      if (!path.empty()) {
        self->choice = path;
        EndDialog(w, IDOK);
      }
    } else if (id == IDOK || (id == 103 && code == LBN_DBLCLK)) {
      int i = self->selection(w);
      if (i >= 0 && i < (int)self->apps.size()) {
        self->choice = self->apps[i].file;
        EndDialog(w, IDOK);
      }
    } else
      return FALSE;
    return TRUE;
  }
};
S pickApplication(S action,bool closing=false,bool opening=false) {
  AppPicker picker;picker.closing=closing;picker.opening=opening;
  picker.title = L"DisplayProfile MAX   /   " + action;
  auto result = DialogBoxParamW(app, MAKEINTRESOURCEW(14), host,
                                AppPicker::dialog, (LPARAM)&picker);
  if (result == -1)
    return choose(host);
  return result == IDOK ? picker.choice : L"";
}

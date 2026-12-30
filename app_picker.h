#pragma once
#include "processes.h"
struct AppPicker {
  S title, choice;
  vector<pair<S, bool>> apps;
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
    auto scan = processes();
    complete = scan.complete;
    set<DWORD> visible;
    EnumWindows(window, (LPARAM)&visible);
    map<S, bool, appswitch::IgnoreCase> unique;
    for (auto &[id, path] : scan.paths) {
      if (path.size() > 1024 || appswitch::equal(path, core) ||
          appswitch::equal(path, ui))
        continue;
      unique[path] |= visible.count(id) != 0;
    }
    apps.assign(unique.begin(), unique.end());
    stable_sort(apps.begin(), apps.end(), [](auto &a, auto &b) {
      if (a.second != b.second)
        return a.second > b.second;
      return appswitch::IgnoreCase{}(leaf(a.first), leaf(b.first));
    });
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
    SetDlgItemTextW(w, 105, valid ? apps[i].first.c_str() : L"");
    SetDlgItemTextW(
        w, 104,
        valid ? L"Executable path"
        : !complete
            ? L"Couldn't list all apps. Try Refresh or browse for an "
              L"executable."
            : L"No matches. Try another search or browse for an executable.");
  }
  void filter(HWND w) {
    wchar_t q[256]{};
    GetDlgItemTextW(w, 101, q, 256);
    HWND list = GetDlgItem(w, 103);
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    int count = 0;
    for (int i = 0; i < (int)apps.size(); i++) {
      auto &[file, visible] = apps[i];
      if (*q &&
          FindStringOrdinal(FIND_FROMSTART, file.c_str(), -1, q, -1, TRUE) < 0)
        continue;
      S text = leaf(file) + (visible ? L"" : L"    (background)");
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
      SetWindowLongPtrW(w, DWLP_USER, b);
      auto &picker = *(AppPicker *)b;
      SetWindowTextW(w, picker.title.c_str());
      SendDlgItemMessageW(w, 101, EM_SETCUEBANNER, TRUE,
                          (LPARAM)L"Search by app name or path");
      SendDlgItemMessageW(w, 101, EM_SETLIMITTEXT, 255, 0);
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
        self->choice = self->apps[i].first;
        EndDialog(w, IDOK);
      }
    } else
      return FALSE;
    return TRUE;
  }
};
S pickApplication(S action) {
  AppPicker picker;
  picker.title = L"DisplayProfile MAX   /   " + action;
  auto result = DialogBoxParamW(app, MAKEINTRESOURCEW(14), host,
                                AppPicker::dialog, (LPARAM)&picker);
  if (result == -1)
    return choose(host);
  return result == IDOK ? picker.choice : L"";
}

#pragma once
#include "app_rules.h"
S imagePath(HANDLE h) {
  wchar_t b[32768];
  DWORD n = 32768;
  return QueryFullProcessImageNameW(h, 0, b, &n) ? S(b, n) : L"";
}
// Only inspect the current Windows session. Remember inaccessible image
// names so that an incomplete scan never counts as proof an app is absent.
appswitch::Snapshot processes() {
  appswitch::Snapshot scan;
  DWORD session;
  if (!ProcessIdToSessionId(GetCurrentProcessId(), &session))
    return scan;
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE)
    return scan;
  PROCESSENTRY32W p{sizeof(p)};
  BOOL more = Process32FirstW(snap, &p);
  while (more) {
    DWORD pid = p.th32ProcessID, s;
    if (pid) {
      if (!ProcessIdToSessionId(pid, &s))
        scan.unreadable.insert(p.szExeFile);
      else if (s == session) {
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        S path;
        if (h) {
          path = imagePath(h);
          CloseHandle(h);
        }
        if (exe(path))
          scan.paths.emplace_back(pid, path);
        else
          scan.unreadable.insert(p.szExeFile);
      }
    }
    more = Process32NextW(snap, &p);
  }
  scan.complete = GetLastError() == ERROR_NO_MORE_FILES;
  CloseHandle(snap);
  return scan;
}

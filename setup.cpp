#include "common.h"
S linkPath, installDir, installed;
const S appKey=L"Software\\DisplayProfile MAX";
bool shortcut() {
  ComPtr<IShellLinkW> link;
  ComPtr<IPersistFile> file;
  return SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr,
                                    CLSCTX_INPROC_SERVER,
                                    IID_PPV_ARGS(&link))) &&
         SUCCEEDED(link->SetPath(core.c_str())) &&
         SUCCEEDED(link->SetWorkingDirectory(installDir.c_str())) &&
         SUCCEEDED(link.As(&file)) &&
         SUCCEEDED(file->Save(linkPath.c_str(), TRUE));
}

const S classes=L"Software\\Classes\\", ext=classes+L".dpmax";
const S type=L"DisplayProfileMAX.Profile", prog=classes+type;
const S openCmd=prog+L"\\shell\\open\\command";
bool setValue(const S &key,const S &name,const S &value) {
  return RegSetKeyValueW(HKEY_CURRENT_USER,key.c_str(),name.c_str(),REG_SZ,
                         value.c_str(),DWORD((value.size()+1)*2))==ERROR_SUCCESS;
}
bool associate(bool on) {
  S old=reg(HKEY_CURRENT_USER,ext,L"");
  bool ok=true;
  if (on) {
    if (old!=type && !setValue(appKey,L"PreviousFileType",old)) return false;
    ok=setValue(prog,L"",L"DisplayProfile MAX profile") &&
       setValue(prog+L"\\DefaultIcon",L"",L"\""+ui+L"\",0") &&
       setValue(openCmd,L"",L"\""+ui+L"\" --import \"%1\"") &&
       setValue(ext+L"\\OpenWithProgids",type,L"") &&
       setValue(ext,L"",type);
  } else {
    if (old==type) {
      auto prior=reg(HKEY_CURRENT_USER,appKey,L"PreviousFileType");
      if (prior.empty()) ok=!RegDeleteKeyValueW(HKEY_CURRENT_USER,ext.c_str(),L"");
      else ok=setValue(ext,L"",prior);
    }
    RegDeleteKeyValueW(HKEY_CURRENT_USER,(ext+L"\\OpenWithProgids").c_str(),type.c_str());
    if (ok) RegDeleteTreeW(HKEY_CURRENT_USER,prog.c_str());
  }
  SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,nullptr,nullptr);
  return ok;
}
bool targetFolder(S path) {
  if (path.size()<4 || path.size()>220 || !iswalpha(path[0]) ||
      path.substr(1,2)!=L":\\" || path.find_first_of(L"\"*?<>|/")!=S::npos ||
      path.find(L':',2)!=S::npos) return false;
  wchar_t absolute[MAX_PATH];
  DWORD n=GetFullPathNameW(path.c_str(),MAX_PATH,absolute,nullptr);
  if (!n || n>=MAX_PATH) return false;
  installDir=absolute;
  while (installDir.size()>3 && installDir.back()=='\\') installDir.pop_back();
  if (installDir.size()<=3 || installDir.back()==L'.' || installDir.back()==L' ') return false;
  core=installDir+L"\\DisplayProfileMAX.exe";
  ui=installDir+L"\\DisplayProfileMAX.UI.exe";
  return true;
}
bool unpack(int id,const S &path) {
  auto r=FindResourceW(app,MAKEINTRESOURCEW(id),RT_RCDATA);
  if (!r) return false;
  auto data=LockResource(LoadResource(app,r));
  if (!data) return false;
  HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  if (f==INVALID_HANDLE_VALUE) return false;
  DWORD size=SizeofResource(app,r),done=0;
  bool ok=WriteFile(f,data,size,&done,nullptr)&&done==size;
  CloseHandle(f);
  if (!ok) DeleteFileW(path.c_str());
  return ok;
}
bool changeFiles(bool remove) {
  if (!remove && !exists(installDir)) SHCreateDirectoryExW(nullptr,installDir.c_str(),nullptr);
  DWORD attrs=GetFileAttributesW(installDir.c_str());
  if (attrs==INVALID_FILE_ATTRIBUTES || !(attrs&FILE_ATTRIBUTE_DIRECTORY) ||
      (attrs&FILE_ATTRIBUTE_REPARSE_POINT)) return false;
  const S marker=installDir+L"\\.dpmax-install";
  bool ours=exists(marker);
  if (!ours && (remove || exists(core) || exists(ui))) return false;
  if (remove) {
    for (const auto &file:{ui,core,marker})
      if (exists(file)&&!DeleteFileW(file.c_str())) return false;
    return true;
  }
  S suffix=L".stage-"+to_wstring(GetCurrentProcessId());
  S a=core+suffix,b=ui+suffix,backup=a+L".old";
  if (!unpack(101,a)) return false;
  if (!unpack(102,b)) {DeleteFileW(a.c_str());return false;}
  bool hadCore=exists(core);
  if (!ours) {
    HANDLE f=CreateFileW(marker.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_HIDDEN,nullptr);
    if (f==INVALID_HANDLE_VALUE) {
      DeleteFileW(a.c_str());DeleteFileW(b.c_str());return false;
    }
    CloseHandle(f);
  }
  bool ok=!hadCore || MoveFileW(core.c_str(),backup.c_str());
  if (ok) {
    ok=MoveFileW(a.c_str(),core.c_str());
    if (ok && !MoveFileExW(b.c_str(),ui.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING)) {
      DeleteFileW(core.c_str());ok=false;
    }
    if (hadCore) {
      if (ok) DeleteFileW(backup.c_str());
      else MoveFileW(backup.c_str(),core.c_str());
    }
  }
  if (!ok && !ours) DeleteFileW(marker.c_str());
  DeleteFileW(a.c_str());DeleteFileW(b.c_str());
  return ok;
}
// Run only the file copy/removal with admin rights if the folder needs it.
// The original process owns the user's registry, data, shortcut and app launch.
bool deploy(HWND w,bool remove) {
  if (changeFiles(remove)) return true;
  if (IsUserAnAdmin()) return false;
  wchar_t path[1024]{};
  GetModuleFileNameW(nullptr,path,1024);
  S args=S(remove?L"--remove-files \"":L"--install-files \"")+installDir+L"\"";
  SHELLEXECUTEINFOW op{sizeof(op)};
  op.hwnd=w;op.fMask=SEE_MASK_NOCLOSEPROCESS;
  op.lpVerb=L"runas";op.lpFile=path;op.lpParameters=args.c_str();op.nShow=SW_NORMAL;
  if (!ShellExecuteExW(&op) || !op.hProcess) return false;
  WaitForSingleObject(op.hProcess,INFINITE);
  DWORD code=1;GetExitCodeProcess(op.hProcess,&code);CloseHandle(op.hProcess);
  return code==0;
}
void browse(HWND w) {
  ComPtr<IFileOpenDialog> dlg;
  if (FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,
                               IID_PPV_ARGS(&dlg)))) return;
  dlg->SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST);
  dlg->SetTitle(L"Choose a folder for DisplayProfile MAX");
  ComPtr<IShellItem> folder;
  PWSTR value=nullptr;
  if (SUCCEEDED(dlg->Show(w)) && SUCCEEDED(dlg->GetResult(&folder)) &&
      SUCCEEDED(folder->GetDisplayName(SIGDN_FILESYSPATH,&value))) {
    S path=value;
    CoTaskMemFree(value);
    if (_wcsicmp(leaf(path).c_str(),L"DisplayProfile MAX") && !exists(path+L"\\.dpmax-install"))
      path+=(path.back()=='\\'?L"DisplayProfile MAX":L"\\DisplayProfile MAX");
    SetDlgItemTextW(w,57,path.c_str());
  }
}
INT_PTR CALLBACK dialog(HWND w,UINT m,WPARAM a,LPARAM) {
  if (m==WM_INITDIALOG) {
    CheckDlgButton(w,53,startup()?BST_CHECKED:BST_UNCHECKED);
    CheckDlgButton(w,59,reg(HKEY_CURRENT_USER,ext,L"")==type?BST_CHECKED:BST_UNCHECKED);
    SendDlgItemMessageW(w,57,EM_SETLIMITTEXT,220,0);
    SetDlgItemTextW(w,57,installDir.c_str());
    EnableWindow(GetDlgItem(w,55),!installed.empty());
    if (!installed.empty()) SetDlgItemTextW(w,1,L"Update");
    return TRUE;
  }
  if (m==WM_CLOSE || (m==WM_COMMAND && LOWORD(a)==IDCANCEL)) {
    EndDialog(w,0);return TRUE;
  }
  if (m!=WM_COMMAND) return FALSE;
  if (LOWORD(a)==58) {browse(w);return TRUE;}
  bool remove=LOWORD(a)==55;
  if (!remove && LOWORD(a)!=IDOK) return FALSE;
  if (trayWindow()||editorWindow()) {
    info(L"Right-click the tray icon and choose Exit DisplayProfile MAX first.",w);
    return TRUE;
  }
  wchar_t path[256]{};
  GetDlgItemTextW(w,57,path,256);
  if (!targetFolder(remove?installed:S(path))) {
    info(L"Choose a local installation folder, such as C:\\Program Files\\DisplayProfile MAX.",w);
    return TRUE;
  }
  if (remove && !ask(w,L"Remove DisplayProfile MAX from "+installed+L"? Your profiles will stay on this PC.")) return TRUE;
  if (!deploy(w,remove)) {
    info(L"Setup could not change the program files. Check permissions and choose a dedicated DisplayProfile MAX folder.",w);
    return TRUE;
  }
  if (remove) {
    bool ok=associate(false);
    if (!setStartup(false)) ok=false;
    if (exists(linkPath)&&!DeleteFileW(linkPath.c_str())) ok=false;
    RegDeleteKeyValueW(HKEY_CURRENT_USER,appKey.c_str(),L"InstallDir");
    info(ok?L"DisplayProfile MAX removed. Your profiles were kept.":L"Programs removed. Check startup and file associations.",w);
    EndDialog(w,0);return TRUE;
  }
  if (!setValue(appKey,L"InstallDir",installDir)) info(L"Unable to remember the installation path.",w);
  if (!shortcut()) info(L"Couldn't create a shortcut. Open "+core,w);
  if (!setStartup(IsDlgButtonChecked(w,53)==BST_CHECKED)) info(L"Couldn't change startup.",w);
  if (!associate(IsDlgButtonChecked(w,59)==BST_CHECKED)) info(L"Check the .dpmax association in Windows Default apps.",w);
  // Start the visible editor from the foreground setup dialog. The editor
  // starts its matching tray core in the current user's session.
  SHELLEXECUTEINFOW start{sizeof(start)};
  start.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_FLAG_NO_UI;
  start.hwnd=w;start.lpFile=ui.c_str();start.lpDirectory=installDir.c_str();
  start.lpParameters=L"--after-setup";start.nShow=SW_SHOWNORMAL;
  if(!ShellExecuteExW(&start)){
    if(!launchApp(core))info(L"Open DisplayProfile MAX from the Start menu.",w);
  }else if(start.hProcess){
    DWORD pid=GetProcessId(start.hProcess);
    if(pid)AllowSetForegroundWindow(pid);
    CloseHandle(start.hProcess);
  }
  EndDialog(w,1);return TRUE;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int) {
  int argc=0;
  auto args=CommandLineToArgvW(GetCommandLineW(),&argc);
  if (args && argc==3 && (S(args[1])==L"--install-files" || S(args[1])==L"--remove-files")) {
    app=h;
    bool ok=targetFolder(args[2]) && changeFiles(S(args[1])==L"--remove-files");
    LocalFree(args);return ok?0:1;
  }
  if (args) LocalFree(args);
  if (!init(h,true)) return 1;
  wchar_t path[MAX_PATH];
  if (FAILED(SHGetFolderPathW(nullptr,CSIDL_PROGRAM_FILES,nullptr,0,path))) return 1;
  installed=reg(HKEY_CURRENT_USER,appKey,L"InstallDir");
  if (installed.empty() || !targetFolder(installed) || !exists(installDir+L"\\.dpmax-install")) {
    installed.clear();targetFolder(S(path)+L"\\DisplayProfile MAX");
  }
  if (FAILED(SHGetFolderPathW(nullptr,CSIDL_PROGRAMS|CSIDL_FLAG_CREATE,nullptr,0,path))) return 1;
  linkPath=S(path)+L"\\DisplayProfile MAX.lnk";
  HANDLE lock=CreateMutexW(nullptr,TRUE,L"Local\\DisplayProfileMAXSetup2");
  if (!lock || GetLastError()==ERROR_ALREADY_EXISTS) {
    info(L"DisplayProfile MAX Setup is already open.");return 1;
  }
  auto result=DialogBoxW(h,MAKEINTRESOURCEW(20),nullptr,dialog);
  CoUninitialize();return result==-1;
}

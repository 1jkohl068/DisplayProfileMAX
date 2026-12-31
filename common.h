#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <mmdeviceapi.h>
#include <initguid.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <set>
#include "profiles.h"
using Microsoft::WRL::ComPtr;
HINSTANCE app;
HWND host, popup, confirm;
#include "appearance.h"
void info(S msg, HWND w = nullptr) {
  if(appearance::dark&&DialogBoxParamW(app,MAKEINTRESOURCEW(31),w,appearance::prompt,(LPARAM)msg.c_str())!=-1)return;
  MessageBoxW(w, msg.c_str(), L"DisplayProfile MAX",
              MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
}
bool ask(HWND w, S msg) {
  if(appearance::dark)return DialogBoxParamW(app,MAKEINTRESOURCEW(32),w,appearance::prompt,(LPARAM)msg.c_str())==IDOK;
  return MessageBoxW(w, msg.c_str(), L"DisplayProfile MAX",
                     MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}
S warning;
void warn(S s) { warning += s + L"\n"; }
bool launchApp(S path, S dir = L"") {
  return (INT_PTR)ShellExecuteW(nullptr, L"open", path.c_str(), nullptr,
                                dir.empty() ? nullptr : dir.c_str(),
                                SW_SHOWNORMAL) > 32;
}
bool writeData(S path, const void *ptr, DWORD n) {
  S temp = path + L".tmp";
  HANDLE f = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                         FILE_ATTRIBUTE_NORMAL, nullptr);
  if (f == INVALID_HANDLE_VALUE)
    return false;
  DWORD done;
  bool ok = WriteFile(f, ptr, n, &done, nullptr) && done == n;
  CloseHandle(f);
  return ok && MoveFileExW(temp.c_str(), path.c_str(),
                           MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
bool readData(S path, void *ptr, DWORD n) {
  HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                         OPEN_EXISTING, 0, nullptr);
  if (f == INVALID_HANDLE_VALUE)
    return false;
  DWORD done;
  bool ok = GetFileSize(f, nullptr) == n &&
            ReadFile(f, ptr, n, &done, nullptr) && done == n;
  CloseHandle(f);
  return ok;
}
bool save(S path, const Profiles &v) {
  auto s = serialize(v);
  return s.size()<=9000000&&writeData(path, s.data(), s.size() * 2);
}
Profiles load(S path,bool manual=false) {
  WIN32_FILE_ATTRIBUTE_DATA a{};
  if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a) ||
      a.nFileSizeHigh || a.nFileSizeLow > 18000000 || a.nFileSizeLow % 2)
    return {};
  S s(a.nFileSizeLow / 2, 0);
  if (!readData(path, s.data(), a.nFileSizeLow))
    return {};
  return parse(s,manual);
}
bool exists(S s) {
  return GetFileAttributesW(s.c_str()) != INVALID_FILE_ATTRIBUTES;
}
S leaf(S s) { return s.substr(s.find_last_of(L"\\/") + 1); }
bool exe(S s) {
  return s.size() > 6 && s[1] == ':' && s[2] == '\\' &&
         !_wcsicmp(s.c_str() + s.size() - 4, L".exe") &&
         s.find_first_of(L"\"\r\n") == S::npos && s.find(wchar_t(0)) == S::npos;
}
S reg(HKEY root, S sub, S value) {
  wchar_t buf[1024]{};
  DWORD n = sizeof(buf);
  if (RegGetValueW(root, sub.c_str(), value.c_str(), RRF_RT_REG_SZ, nullptr,
                   buf, &n))
    return {};
  return buf;
}
S choose(HWND w, bool backup = false, bool output = false,S name={}) {
  wchar_t file[1024]{};
  if(output){
    for(auto &c:name)if(c<32||wcschr(L"<>:\"/\\|?*",c))c=L'_';
    while(!name.empty()&&(name.back()=='.'||name.back()==' '))name.pop_back();
    if(name.empty())name=L"Profile";
    auto base=name.substr(0,name.find('.'));
    for(auto &c:base)c=towupper(c);
    if(base==L"CON"||base==L"NUL"||base==L"AUX"||base==L"PRN"||
       (base.size()==4&&(base.substr(0,3)==L"COM"||base.substr(0,3)==L"LPT")&&iswdigit(base[3])))name=L"_"+name;
    lstrcpynW(file,(name+L".dpmax").c_str(),1024);
  }
  OPENFILENAMEW o{sizeof(o)};
  o.hwndOwner = w;
  o.lpstrFile = file;
  o.nMaxFile = 1024;
  o.lpstrFilter = backup ? (output ? L"DisplayProfile MAX profiles\0*.dpmax\0"
                               : L"DisplayProfile MAX profiles\0*.dpmax\0Older exports (all files)\0*.*\0")
                         : L"Applications\0*.exe\0";
  o.lpstrDefExt = backup ? L"dpmax" : L"exe";
  o.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST |
            (output ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
  if (output ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o))
    return file;
  return {};
}
struct Policy : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE a() = 0;
  virtual HRESULT STDMETHODCALLTYPE b() = 0;
  virtual HRESULT STDMETHODCALLTYPE c() = 0;
  virtual HRESULT STDMETHODCALLTYPE d() = 0;
  virtual HRESULT STDMETHODCALLTYPE e() = 0;
  virtual HRESULT STDMETHODCALLTYPE f() = 0;
  virtual HRESULT STDMETHODCALLTYPE g() = 0;
  virtual HRESULT STDMETHODCALLTYPE h() = 0;
  virtual HRESULT STDMETHODCALLTYPE i() = 0;
  virtual HRESULT STDMETHODCALLTYPE j() = 0;
  virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(LPCWSTR, ERole) = 0;
};
const GUID cls = {0x870af99c,
                  0x171d,
                  0x4f9e,
                  {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}};
const GUID iid = {0xf8679f50,
                  0x850a,
                  0x41cf,
                  {0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8}};
using Devices = vector<pair<S, S>>;
ComPtr<IMMDeviceEnumerator> enumerator() {
  ComPtr<IMMDeviceEnumerator> e;
  CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                   IID_PPV_ARGS(e.GetAddressOf()));
  return e;
}
S deviceId(IMMDevice *d) {
  LPWSTR id = nullptr;
  if (!d || FAILED(d->GetId(&id)))
    return {};
  S s = id;
  CoTaskMemFree(id);
  return s;
}
Devices outputs(EDataFlow flow=eRender) {
  Devices v = {{L"", L"Leave unchanged"}};
  auto e = enumerator();
  ComPtr<IMMDeviceCollection> list;
  if (!e || FAILED(e->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &list)))
    return v;
  UINT n = 0;
  list->GetCount(&n);
  for (UINT i = 0; i < n; i++) {
    ComPtr<IMMDevice> d;
    ComPtr<IPropertyStore> props;
    PROPVARIANT a{};
    if (SUCCEEDED(list->Item(i, &d)) &&
        SUCCEEDED(d->OpenPropertyStore(STGM_READ, &props)) &&
        SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &a)) &&
        a.vt == VT_LPWSTR)
      v.emplace_back(deviceId(d.Get()), a.pwszVal);
    PropVariantClear(&a);
  }
  return v;
}
#include <bluetoothapis.h>
#include <commctrl.h>
S dir, settings, core, ui;
bool portable=false;
const wchar_t *runKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
bool startup() {
  if(portable)return false;
  return !reg(HKEY_CURRENT_USER, runKey, L"DisplayProfile MAX").empty();
}
bool setStartup(bool on) {
  if(portable)return true; // Backups must never register a portable copy.
  S cmd = L"\"" + core + L"\" --startup";
  if (!on)
    return !startup() ||
           !RegDeleteKeyValueW(HKEY_CURRENT_USER, runKey, L"DisplayProfile MAX");
  return !RegSetKeyValueW(HKEY_CURRENT_USER, runKey, L"DisplayProfile MAX", REG_SZ,
                          cmd.c_str(), (cmd.size() + 1) * 2);
}
bool init(HINSTANCE h,bool setup=false) {
  app = h;
  SetProcessDPIAware();
  CoInitialize(nullptr);
  wchar_t b[1024]{};
  DWORD length=GetModuleFileNameW(nullptr,b,1024);
  if(!length||length>=1024)return false;
  S root=S(b).substr(0,S(b).find_last_of(L'\\')+1);
  portable=!setup&&exists(root+L"Portable.txt");
  if(portable){
    dir=root+L"Data";
    if((!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)||
       !exists(root+L"DisplayProfileMAX.exe")||!exists(root+L"DisplayProfileMAX.UI.exe")){
      info(L"Extract the entire portable ZIP into a writable folder first.");return false;
    }
    S probe=dir+L"\\.write-"+to_wstring(GetCurrentProcessId());
    HANDLE test=CreateFileW(probe.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_FLAG_DELETE_ON_CLOSE,nullptr);
    if(test==INVALID_HANDLE_VALUE){
      info(L"Portable mode needs a writable Data folder. Move the extracted files to a folder you own.");return false;
    }
    CloseHandle(test);
  }else{
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,b)))return false;
    dir=S(b)+L"\\DisplayProfileMAXData";
    CreateDirectoryW(dir.c_str(),nullptr);
  }
  settings=dir+L"\\profiles.dat";
  core = root + L"DisplayProfileMAX.exe";
  ui = root + L"DisplayProfileMAX.UI.exe";
  return true;
}
Profiles readProfiles() {
  if (!exists(settings))
    return {Profile{}};
  auto v = load(settings);
  if (v.empty())
    info(L"Cannot read profiles.dat. Back it up before saving or resetting.");
  return v.empty() ? Profiles{Profile{}} : v;
}
constexpr UINT reloadMsg = WM_APP + 10, applyMsg = WM_APP + 11,
               statusMsg = WM_APP + 12;
HWND trayWindow() { return FindWindowW(L"DisplayProfileMAXCore2", nullptr); }
HWND editorWindow() { return FindWindowW(L"DisplayProfileMAXEditor2", nullptr); }
bool sameCopy(HWND w,const S&expected){
  if(!w)return true;
  DWORD pid=0;GetWindowThreadProcessId(w,&pid);
  HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
  wchar_t path[1024]{};DWORD len=1024;
  bool match=process&&QueryFullProcessImageNameW(process,0,path,&len)&&!_wcsicmp(path,expected.c_str());
  if(process)CloseHandle(process);
  if(!match)info(L"Exit the other copy of DisplayProfile MAX from its tray menu before opening this one.");
  return match;
}
void focusWindow(HWND w) {
  if (IsIconic(w))
    ShowWindow(w, SW_RESTORE);
  SetForegroundWindow(GetLastActivePopup(w));
}
#include <ks.h>
#include <devicetopology.h>
struct Endpoint {
  S id, name;
  ComPtr<IMMDevice> filter;
  DWORD state;
};
vector<Endpoint> headsets() {
  vector<Endpoint> v;
  auto e = enumerator();
  ComPtr<IMMDeviceCollection> c;
  if (!e || FAILED(e->EnumAudioEndpoints(
                eRender, DEVICE_STATE_ACTIVE | DEVICE_STATE_UNPLUGGED, &c)))
    return v;
  UINT n = 0;
  c->GetCount(&n);
  for (UINT i = 0; i < n; i++) {
    ComPtr<IMMDevice> d, f;
    ComPtr<IDeviceTopology> t;
    ComPtr<IConnector> pin;
    LPWSTR path = nullptr;
    if (FAILED(c->Item(i, &d)) ||
        FAILED(d->Activate(__uuidof(IDeviceTopology), CLSCTX_ALL, nullptr,
                           (void **)t.GetAddressOf())) ||
        FAILED(t->GetConnector(0, &pin)) ||
        FAILED(pin->GetDeviceIdConnectedTo(&path)) || !path)
      continue;
    S id = path;
    CoTaskMemFree(path);
    S upper = id;
    transform(upper.begin(), upper.end(), upper.begin(), ::towupper);
    if (upper.find(L"BTHENUM") == S::npos &&
        upper.find(L"BTHHFENUM") == S::npos)
      continue;
    if (FAILED(e->GetDevice(id.c_str(), &f)))
      continue;
    ComPtr<IPropertyStore> props;
    PROPVARIANT a{};
    DWORD state = 0;
    d->GetState(&state);
    if (SUCCEEDED(d->OpenPropertyStore(STGM_READ, &props)) &&
        SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &a)) &&
        a.vt == VT_LPWSTR)
      v.push_back({deviceId(d.Get()), a.pwszVal, f, state});
    PropVariantClear(&a);
  }
  return v;
}
vector<BLUETOOTH_DEVICE_INFO> paired() {
  vector<BLUETOOTH_DEVICE_INFO> v;
  BLUETOOTH_DEVICE_SEARCH_PARAMS params{sizeof(params), TRUE,  TRUE, FALSE,
                                        TRUE,           FALSE, 0,    nullptr};
  BLUETOOTH_DEVICE_INFO d{sizeof(d)};
  auto f = BluetoothFindFirstDevice(&params, &d);
  if (f) {
    do {
      if (d.fAuthenticated || d.fRemembered)
        v.push_back(d);
    } while (BluetoothFindNextDevice(f, &d));
    BluetoothFindDeviceClose(f);
  }
  return v;
}

constexpr UINT factoryMsg=WM_APP+60, getKeyMsg=WM_APP+61, changeKeyMsg=WM_APP+62,
               boundMsg=WM_APP+63, resultMsg=WM_APP+64, restoredMsg=WM_APP+65;

S logPath(){return dir+L"\\diagnostics.log";}
S optionsPath(){return dir+L"\\options.dat";}
#include "actions.h"
constexpr UINT undoMsg=WM_APP+161,sampleMsg=WM_APP+162;
constexpr UINT optionsChanged=WM_APP+80,backupMsg=WM_APP+81;
S featureFile(){return dir+L"\\builder.dat";}
Order readOrder(){
 auto order=defaultOrder();
 if(!readData(featureFile(),&order,sizeof(order))){
   order=defaultOrder();if(!readData(featureFile(),order.data(),30*sizeof(int)))readData(featureFile(),order.data(),20*sizeof(int));
 }
 return validOrder(order)?order:defaultOrder();
}
S readText(S path){
 WIN32_FILE_ATTRIBUTE_DATA a{};
 if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&a)||a.nFileSizeHigh||a.nFileSizeLow%2||a.nFileSizeLow>20000000)return {};
 S s(a.nFileSizeLow/2,0);
 return readData(path,s.data(),a.nFileSizeLow)?s:S();
}
bool putText(S path,const S&s){return s.size()<=10000000&&writeData(path,s.data(),DWORD(s.size()*2));}
Preferences preferences(){
 Preferences v;
 DWORD old=0;
 if(readData(optionsPath(),&old,sizeof(old))){v.steam=old==1;return v;}
 wistringstream in(readText(optionsPath()));S tag;
 if((in>>tag)&&tag==L"Options9"&&getPrefs(in,v))return v;
 return {};
}
bool savePrefs(const Preferences&v){
 wostringstream out;out<<L"Options9 ";putPrefs(out,v);
 return putText(optionsPath(),out.str());
}

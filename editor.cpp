#include "common.h"
#include "display.h"
#include "extra_common.h"
#include "updater.h"
Profiles profiles;
Profile draft;
int selected = 0, active = 0, page = 0, indexEdit = -1;
bool building = false, hasWarning = false;
Devices devices, bluetooth;
HFONT fonts[5];
int dpi;
int px(int x) { return MulDiv(x, dpi, 96); }
COLORREF ink,muted,paper,side,selection;
constexpr COLORREF teal=RGB(0,105,92);
HBRUSH bg=(HBRUSH)GetStockObject(WHITE_BRUSH);
#include "rounded.h"
int shiftX=0,shiftY=0;
HWND parentFor(int){return host;}
HWND control(int id, LPCWSTR type, S s, int x, int y, int width, int height,
             DWORD style = 0, int font = 0) {
  HWND w = CreateWindowExW(0, type, s.c_str(), WS_CHILD | WS_VISIBLE | style,
                           px(x+shiftX), px(y+shiftY), px(width), px(height), host,
                           (HMENU)(INT_PTR)id, app, nullptr);
  SendMessageW(w, WM_SETFONT, (WPARAM)fonts[font], TRUE);
  if(!_wcsicmp(type,L"BUTTON")&&(style&BS_TYPEMASK)==BS_OWNERDRAW)
    SetWindowSubclass(w,visuals::buttonProc,822,0);
  return w;
}
void label(S s, int x, int y, int width, int height = 26, int font = 0,
           int id = 0) {
  control(id, L"STATIC", s, x, y, width, height, SS_NOPREFIX | SS_EDITCONTROL,
          font);
}
void button(int id, S text, int x, int y, int width) {
  control(id, L"BUTTON", text, x, y, width, 36, BS_OWNERDRAW | WS_TABSTOP, 2);
}
LRESULT send(int id, UINT msg, WPARAM a = 0, LPARAM b = 0) {
  return SendDlgItemMessageW(parentFor(id), id, msg, a, b);
}
void combo(int id, int x, int y, int width, Devices &items, S current,
           S missing = L"") {
  if (!current.empty() && none_of(items.begin(), items.end(),
                                  [&](auto &d) { return d.first == current; }))
    items.emplace_back(current, L"Unavailable - " + missing);
  control(id, L"COMBOBOX", L"", x, y, width, 260,
          CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP);
  int i = 0;
  for (auto &d : items) {
    send(id, CB_ADDSTRING, 0, (LPARAM)d.second.c_str());
    if (d.first == current)
      send(id, CB_SETCURSEL, i);
    i++;
  }
}
S keys = L" 1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ";
S steam[] = {L"Leave unchanged", L"Open Big Picture", L"Exit Big Picture", L"Open Steam", L"Close Steam"};

#include "shortcut_manager.h"
bool showingReset=false;
#include "picker.h"
#include "app_picker.h"
#include "condition_sources.h"
#include "features.h"
#include "extra_editor.h"
#include "wizard9.h"
S layout(const Profile &p) {
  S text;
  for (auto &d : p.screens)
    text += S(!d.x && !d.y ? L"Primary   " : L"Enabled   ") + d.label +
            L"\r\n";
  return text;
}
S summary(const Profile &p, bool full = false) {
  S s = shortcut(p.key) + L"\r\n\r\n";
  if(p.restores(&p==&draft?indexEdit:(!profiles.empty()&& &p==&profiles.front()?0:1)))s+=L"Return to the original screens after a profile changes them.\r\n";
  if (p.empty()&&!p.restores(&p==&draft?indexEdit:1)&&(profiles.empty()|| &p!=&profiles.front()))
    return s + L"No system changes.\r\n\r\nSwitching here leaves your current "
               L"settings in place.";
  if (!p.screens.empty()) {
    if (full) s += layout(p);
    else for (const auto &screen : p.screens)
      if (!screen.x && !screen.y) s += L"Primary   " + screen.label + L"\r\n";
  }
  if (p.bt.size())
    s += L"Connect   " + p.btName + L"\r\n";
  if (p.audio.size())
    s += L"Play through   " + p.audioName + L"\r\n";
  if (p.steam)
    s += steam[p.steam] + L"\r\n";
  for(auto&o:p.options)s+=describe(o)+L"\r\n";
  for (auto &r : p.rules)
    s += S(appLabel(r.action)) + L"   " + (full ? r.file : leaf(r.file)) + L"\r\n";
  return s;
}
void readout(S s, int x, int y, int width, int height) {
  auto w = control(
      88, L"EDIT", s, x, y, width, height,
      ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, 0);
  SendMessageW(w, EM_SETSEL, 0, 0);
}
#include "accordion.h"
#include "workspace.h"
#include "condition_dialog.h"
void details() {
  if(section||page)return;
  overview();
  auto &p = profiles[selected];
  SetDlgItemTextW(host, 70,
                  (p.name + (selected == 0 ? L"  (default)" : L"")).c_str());
  SetDlgItemTextW(host, 88, summary(p).c_str());
  EnableWindow(GetDlgItem(host, 16), selected != 0 && !updater::running);
}
int appRow=0;
void syncAppControls(){
 int i=send(44,LB_GETCURSEL);
 int a=i>=0&&i<int(draft.rules.size())?draft.rules[i].action:0;
 bool opening=a==OpenApp||a==OpenForeground;
 auto show=[](int id,bool visible){ShowWindow(GetDlgItem(parentFor(id),id),visible?SW_SHOW:SW_HIDE);};
 show(46,opening);send(46,BM_SETCHECK,a==OpenForeground?BST_CHECKED:BST_UNCHECKED);
 show(47,a&&!opening);show(49,a&&!opening);
 send(47,CB_SETCURSEL,a==CloseWindowOnly?0:a==ForceGroup?2:a==LegacyForce?-1:1);
 SetDlgItemTextW(parentFor(49),49,a==LegacyForce?L"Legacy force exit":L"Close method");
 show(48,a==CloseFully||a==CloseWithFallback);
 bool discord=a&&appswitch::discordPath(draft.rules[i].file,appswitch::discordRoot());
 show(50,discord&&(a==CloseFully||a==CloseWindowOnly));
 if(discord)SetDlgItemTextW(parentFor(50),50,a==CloseWindowOnly?
   L"Discord can stay in the tray. Choose Fully close application to quit.":
   L"If Discord stays in the tray, enable force termination above.");
 send(48,BM_SETCHECK,a==CloseWithFallback?BST_CHECKED:BST_UNCHECKED);
}
void render() {
  KillTimer(host,95);KillTimer(host,119);
  bool preserveRail=rightRail()&&GetDlgItem(host,510);
  int railTop=preserveRail?int(send(510,LB_GETTOPINDEX)):0;
  S railQuery=preserveRail?textOf(511):S();
  building = true;
  SendMessageW(host, WM_SETREDRAW, FALSE, 0);
  shiftX=shiftY=0;
  bool dark=appearance::dark=preferences().dark;
  appearance::caption(host);
  paper=dark?appearance::surface:RGB(255,255,255);
  side=dark?RGB(38,40,43):RGB(246,248,248);
  selection=dark?RGB(65,67,71):RGB(227,230,231);
  ink=dark?appearance::text:RGB(28,38,44);
  muted=dark?RGB(184,193,201):RGB(85,101,110);
  bg=dark?appearance::brush():(HBRUSH)GetStockObject(WHITE_BRUSH);
  while (HWND w = GetWindow(host, GW_CHILD))
    DestroyWindow(w);
  walls::gallery.reset();
  HWND first = nullptr;
  header();
  if(section==10)first=profileRules::tab.show();
  else if(section==9)addPage();
  else if(!page&&section==1)shortcutsPage();
  else if(!page&&section==8)overflow();
  else if(!page&&section)settingsPage();
  else if(!page){
    first=home();details();
    label(hasWarning ? L"Some actions failed. See the tray menu for details."
                     : showingReset ? L"Previous settings restored. Saved profiles are unchanged."
                     : L"Double-click a profile to apply it.",
          316,591,690,23,4,71);
    int resetKey=readSystemKeys()[0];
    S hint=resetKey&&SendMessageW(trayWindow(),boundMsg,resetKey,0)
      ? L"Use "+shortcut(resetKey)+L" to reset everything to default in case of a mistake."
      : L"Reset shortcut unavailable. Use Reset all functions in the tray menu.";
    SetDlgItemTextW(host,97,hint.c_str());
  }else{
    editorFrame();
    if(preserveRail){
      if(!railQuery.empty()){
        SetDlgItemTextW(host,511,railQuery.c_str());populate(510,railQuery);
      }
      send(510,LB_SETTOPINDEX,max(0,railTop));
    }
    if (page == 1) {
      label(L"Profile name", 36, 124, 450, 26, 2);
      first = control(30, L"EDIT", draft.name, 36, 154, 640, 34,
                      ES_AUTOHSCROLL | WS_TABSTOP | WS_BORDER);
      send(30, EM_SETLIMITTEXT, 40);
      send(30, EM_SETSEL, 0, -1);
      label(L"Keyboard shortcut (optional)", 36, 221, 500, 26, 2);
      Devices k;
      for (auto c : keys)
        k.emplace_back(S(1, c), shortcut(c == ' ' ? 0 : c));
      bool custom=draft.key&&!legacyKey(draft.key);
      if(custom)k.emplace_back(L"custom",shortcut(draft.key));
      combo(31,36,252,355,k,custom?S(L"custom"):S(1,draft.key?draft.key:' '));
      label(L"More in Shortcut Manager",407,256,269);
      label(indexEdit == 0
                ? L"If startup is enabled, Windows will apply this profile "
                  L"each time you sign in. Review every action before saving."
                : L"All actions are optional. Skip any step to leave those "
                  L"settings alone.",
            36, 334, 636, 70);
    }
    if(page==ChooseFeature){
      label(L"Select a feature from the list on the right, or start with one of these suggestions.",36,112,652,60);
      button(300+Displays,L"Displays",36,192,304);
      button(300+Sound,L"Choose audio output",355,192,304);
      button(300+Volume,L"Set app volume",36,244,304);
      button(300+ScreenTime,L"Screen timeout",355,244,304);
      label(L"Want the same steps every time?",36,334,644,32,2);
      label(L"Go to Settings \u2192 Guided Steps to choose which features appear when you press Next in a new profile.",36,370,644,76);
    }
    if (page == 2)
      showDisplays();
    if (page == 3) {
      bluetooth = {{L"", L"Do not connect a device"}};
      for (auto &d : headsets())
        bluetooth.emplace_back(d.id, d.name + L" (audio)");
      for (auto &d : paired())
        bluetooth.emplace_back(to_wstring(d.Address.ullLong),
                               S(d.szName) + L" (classic)");

      label(L"Connect a paired Bluetooth device", 36, 116, 615, 24, 2);
      combo(35, 36, 146, 637, bluetooth, draft.bt, draft.btName);
      label(L"Choose the audio entry for headphones. Some controllers and low "
            L"energy devices require a manual connection.",
            36, 190, 636, 55);
      button(37,L"Bluetooth settings",36,288,180);
      button(38,L"Refresh devices",228,288,162);
    }
    if(page==Sound){
      devices=outputs();
      label(L"Default audio output",36,118,600,24,2);
      combo(36, 36, 161, 637, devices, draft.audio, draft.audioName);

      button(38, L"Refresh devices", 36, 230, 162);
    }
    if (page == 4) {
      label(L"Select an action below to change how the app opens or closes.",36,104,640);
      button(40,L"Open app",36,137,143);
      button(41,L"Close app",190,137,143);
      button(43,L"Remove",536,137,138);
      first=control(44,L"LISTBOX",L"",36,185,638,113,
          LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_TABSTOP|WS_VSCROLL|WS_HSCROLL);
      for(auto&r:draft.rules)
        send(44,LB_ADDSTRING,0,(LPARAM)(leaf(r.file)+L"    /    "+appLabel(r.action)+L"    "+r.file).c_str());
      send(44,LB_SETHORIZONTALEXTENT,px(1800));
      send(44,LB_SETCURSEL,min(appRow,max(0,int(draft.rules.size())-1)));
      check(46,L"Bring this app to the foreground if already running",319,false);
      label(L"Close method",36,315,175,28,2,49);
      Devices methods={{L"0",L"Close window"},{L"1",L"Fully close application"},{L"2",L"Force terminate application"}};
      combo(47,218,311,456,methods,L"1");
      check(48,L"Force terminate if the application fails to close normally",353,false);
      label(L"",36,387,629,44,0,50);
      syncAppControls();
    }
    if(page==Streaming||page==Condition||page==Delay||page==Wallpaper)wizard9();else if(page>=Trigger)extraStep();
    if(page==Steam){
      label(L"Choose what Steam should do when this profile runs.",36,124,640);
      Devices choices = {{L"0", steam[0]}, {L"1", steam[1]}, {L"2", steam[2]}, {L"3", steam[3]}, {L"4", steam[4]}};
      combo(45, 36, 167, 360, choices, to_wstring(draft.steam));
    }
    if (page == 5) {
      label(draft.name, 36, 108, 634, 49, 3);
      readout(summary(draft, true), 36, 160, 636, 157);
      control(78, L"BUTTON", L"Apply immediately after saving", 36, 326, 620, 32,
              BS_AUTOCHECKBOX | WS_TABSTOP);
      send(78, BM_SETCHECK, BST_UNCHECKED);
      label(indexEdit == 0 ? L"If startup is enabled, these actions also run at sign-in."
                           : uses(draft,Trigger)||uses(draft,Schedule)||uses(draft,Controller)||uses(draft,DisplayEvent) ? L"Saving enables automatic triggers even if Apply is unchecked." : L"Leave unchecked to save without switching profiles.",
            36, 371, 635, 55);
    }
  }
  shiftX=shiftY=0;
  if(dark)EnumChildWindows(host,appearance::child,0);
  SendMessageW(host, WM_SETREDRAW, TRUE, 0);
  RedrawWindow(host, nullptr, nullptr,
               RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
  building = false;
  if(!first)first=GetDlgItem(host,section==9?511:section==1?101:page?22:501);
  SetFocus(first?first:GetDlgItem(host,500));
}
bool commit(Profiles next, int pick,bool clearRules=false) {
  if(!validChains(next)){info(L"Check chained profiles for loops, deleted targets or more than 64 steps.",host);return false;}
  auto conflict=triggerConflict(next);
  if(!conflict.empty()){info(L"Another profile uses this trigger. Choose a different one.\n"+conflict,host);return false;}
  if (!valid(next)) {
    info(L"Use a unique name, shortcut and app path. Check the profile limits "
         L"and try again.",
         host);
    return false;
  }
  auto result=storeProfiles(next,0,clearRules);
  if(result!=1){
    info(saveError(result),host);
    return false;
  }
  profiles = next;
  active = max(0, (int)SendMessageW(trayWindow(), statusMsg, 0, 0) - 1);
  hasWarning = false;
  selected = pick;
  section=0;page = 0;
  render();
  return true;
}
void collectDevices() {
  auto pick = [](Devices &v, int id, S &value, S &label) {
    int n = send(id, CB_GETCURSEL);
    if (n < 0 || n >= (int)v.size())
      return;
    if (value != v[n].first) {
      value = v[n].first;
      label = n ? v[n].second : L"";
    }
  };
  if(page==Bluetooth)pick(bluetooth, 35, draft.bt, draft.btName);
  if(page==Sound)pick(devices, 36, draft.audio, draft.audioName);
}
// Compare the actions, not incidental changes to display ordering or timing.
bool hasEdits(){
 if(section==10)return profileRules::tab.dirty();
 if(!page)return false;
 if(section==9)return !sameDraft(draft,original);
 Profile now=draft;
 if(page==Streaming){collect9(false);swap(now,draft);}
 if(page==Basics){
   wchar_t name[41]{};GetDlgItemTextW(host,30,name,41);now.name=name;
   int i=send(31,CB_GETCURSEL);
   if(i>=0&&i<(int)keys.size())now.key=i?keys[i]:0;
 }
 if(page==Steam)now.steam=send(45,CB_GETCURSEL);
 if(page==Bluetooth||page==Sound){
   collectDevices();swap(now,draft);
 }
 if(page==Displays){
   if(!collectDisplays(false))return true;
   swap(now,draft);
 }
 return !sameDraft(now,original);
}
void applySelected() {
  KillTimer(host,95);
  HWND tray = trayWindow();
  if(tray){
    DWORD pid=0;GetWindowThreadProcessId(tray,&pid);
    if(pid)AllowSetForegroundWindow(pid);
  }
  if (tray && PostMessageW(tray, applyMsg, selected, 0))
    SetDlgItemTextW(host, 71, L"Applying profile...");
  else
    info(L"Profile saved. Reopen DisplayProfile MAX to apply it.", host);
}
#include "import_preview.h"
constexpr UINT openProfileMsg = WM_APP + 50;
constexpr ULONG_PTR profileToken = 0x44504D58;
vector<S> pendingImports;

INT_PTR CALLBACK importPreview(HWND w, UINT m, WPARAM a, LPARAM b) {
  if (m == WM_INITDIALOG) {
    appearance::dialog(w);
    SendDlgItemMessageW(w, 121, EM_SETLIMITTEXT, 300000, 0);
    SetDlgItemTextW(w, 121, reinterpret_cast<LPCWSTR>(b));
    SendDlgItemMessageW(w, 121, EM_SETSEL, 0, 0);
    SetFocus(GetDlgItem(w, IDCANCEL));
    return FALSE;
  }
  if (m == WM_CLOSE || (m == WM_COMMAND && LOWORD(a) == IDCANCEL)) {
    EndDialog(w, IDCANCEL);
    return TRUE;
  }
  if (m == WM_COMMAND && LOWORD(a) == IDOK) {
    EndDialog(w, IDOK);
    return TRUE;
  }
  return FALSE;
}

void requestImport(const S &path,bool manual=false) {
  if (path.empty()) return;
  if (profiles.size() >= 64) {
    info(L"Delete a profile before adding another.", host);
    return;
  }
  constexpr wchar_t ext[]=L".dpmax";
  constexpr size_t length=sizeof(ext)/sizeof(*ext)-1;
  if (!manual && (path.size()<=length || _wcsicmp(path.c_str()+path.size()-length,ext))) {
    info(L"Please select a .dpmax file.",host);
    return;
  }
  auto incoming = load(path,manual);
  if (incoming.size() != 1) {
    info(L"This file does not contain a valid DisplayProfile MAX profile.",host);
    return;
  }
  auto &p = incoming.front();
  auto text = previewImport(p);
  if (DialogBoxParamW(app, MAKEINTRESOURCEW(15), host, importPreview,
                      reinterpret_cast<LPARAM>(text.c_str())) != IDOK) return;
  if (hasEdits() && !ask(host,L"Discard the current unsaved edits and review this import?"))
    return;
  indexEdit = -1;
  draft = p;
  section=0;beginBuilder();
  render();
}
void queueImport(const S &path) {
  if (path.empty() || pendingImports.size() >= 16) return;
  pendingImports.push_back(path);
  PostMessageW(host,openProfileMsg,0,0);
}

void backupSettings(bool saving){
 auto path=fileDialog(L"DisplayProfile MAX backup\0*.dpbackup\0",L"dpbackup",saving);
 if(path.empty())return;
 if(saving){
   if(!putText(path,backupText({preferences(),readSystemKeys(),order,startup(),profiles})))info(L"Could not write backup.",host);
   return;
 }
 Backup b;
 auto data=readText(path);
 if(!parseBackup(data,b)){info(L"Invalid backup or conflicting shortcuts.",host);return;}
 if(!ask(host,S(portable?L"Replace portable profiles, shortcuts and options (sign-in ignored) with ":L"Replace all profiles, shortcuts, options and sign-in settings with ")+to_wstring(b.profiles.size())+
   L" backed-up profiles?\n\nOnly restore your own trusted backups. They can run programs and scripts automatically, open websites and close apps. Make a backup first to keep current settings."))return;
 auto temp=settings+L".restore";
 bool ok=putText(temp,data)&&SendMessageW(trayWindow(),backupMsg,0,0)==1;
 DeleteFileW(temp.c_str());
 if(!ok){info(L"Restore failed. Check shortcuts, permissions or a switch in progress.",host);return;}
 section=0;profiles=b.profiles;order=b.order;selected=active=0;hasWarning=showingReset=false;
 render();
}
void command(int id, int code) {
  if (building)
    return;
  if(id==598||id==600){launchApp(L"https://forms.gle/aQJszEdCQRHU16uD6");return;}
  if(updater::running&&id!=12)return;
  if(id==IDCANCEL)id=section==9?552:page?20:501;
  if(id==520)id=20;
  if(id==500||id==501||id==89||id==80||id==642){
    if(id==642&&section==10)return;
    if(hasEdits()&&!ask(host,L"Discard your changes?"))return;
    page=0;section=id==80?1:id==89?2:id==642?10:0;render();return;
  }
  if(section==10){profileRules::tab.command(id,code);return;}
  if(id==511&&code==EN_CHANGE){category=-1;populate(section==9?514:510,textOf(511));return;}
  if(section==9){
    if(id==555){includeStep(Chain);page=Chain;section=0;render();return;}
    if(id>=560&&id<=567){category=id-560;populate(514);SetFocus(GetDlgItem(host,514));return;}
    if(id==553&&(category>=0||!textOf(511).empty())){category=-1;SetDlgItemTextW(host,511,L"");populate(514);return;}
    if(id==552||id==553){section=0;render();return;}
    if(id==554||(id==514&&code==LBN_DBLCLK)){
      int row=send(514,LB_GETCURSEL);
      if(row<0&&rows.size()==1)row=0;
      if(row<0||row>=int(rows.size())){info(L"Select an action first.",host);return;}
      page=rows[row];includeStep(page);section=0;render();
    }
    return;
  }
  if(id==510&&code==LBN_SELCHANGE){
    int row=send(510,LB_GETCURSEL);if(row<0||row>=int(rows.size()))return;
    if(rows[row]<0)return;
    id=300+rows[row];
    auto old=find(rows.begin(),rows.end(),page);
    int top=send(510,LB_GETTOPINDEX);
    send(510,LB_SETCURSEL,old==rows.end()?-1:int(old-rows.begin()));
    send(510,LB_SETTOPINDEX,top);
  }
  bool add=id==512;category=-1;
  int target=0;
  if (!page) {
    if(id==519){section=8;render();return;}
    if(id==516){if(!SendMessageW(trayWindow(),undoMsg,0,0))info(L"No switch is available to undo right now.",host);return;}
    if(id==517){if(ask(host,L"Reset all functions to their startup state? Saved profiles are kept."))PostMessageW(trayWindow(),factoryMsg,0,0);return;}
    if(id>=530&&id<=535){section=id-528;render();return;}
    if(settingsCommand(id,code))return;
    if(id>=540&&id<=548&&code==BN_CLICKED){
      auto v=preferences();bool* values[]={&v.dark,&v.toggle,&v.tray,&v.confirm,&v.stabilize,&v.steam,&v.wall,&v.puck,&v.logging};
      *values[id-540]=checked(id);
      savePreference(v);return;
    }
    if((id==640||id==641)&&code==BN_CLICKED){
      auto v=preferences();
      (id==640?v.overrideDisplays:v.shutdownDisplays)=checked(id);
      savePreference(v);return;
    }
    if(id==549){
      SendMessageW(trayWindow(),sampleMsg,0,0);
      if(!exists(logPath()))info(L"Enable logging to create a diagnostic log.",host);
      else {
        auto file=ILCreateFromPathW(logPath().c_str());
        HRESULT result=file?SHOpenFolderAndSelectItems(file,0,nullptr,0):E_FAIL;
        if(file)ILFree(file);
        if(FAILED(result)&&!launchApp(dir))info(L"Could not open the diagnostic folder.",host);
      }
      return;
    }
    if(section==1){
      if(id==101&&code==LBN_SELCHANGE){
        int row=send(101,LB_GETCURSEL);
        if(row>=0){manager.row=row;manager.show(manager.keyFor(row));}
      }else if(id==108&&manager.row<4)manager.show(defaultKeys[manager.row]);
      else if(id==109&&manager.row)manager.show(0);
      else if(id==551)manager.saveRow();
      if(id!=87)return;
    }
    if(id==522&&code==LBN_SELCHANGE){
      int row=send(522,LB_GETCURSEL);if(row<0||row>=int(rows.size()))return;
      target=rows[row];add=target==Basics;id=14;
    }
    if(id==556){target=Chain;id=14;}
    if(id==302){target=Displays;id=14;}
    if(add)id=14;
    if(id==86){PostMessageW(host,WM_CLOSE,0,0);return;}
    if(updater::running&&id!=12)return;
    if(id==85){info(L"DisplayProfile MAX Beta 0.11.0\nCopyright (C) 2026 1jkohl068\nGNU GPL version 3. No warranty.\nhttps://github.com/1jkohl068/DisplayProfileMAX",host);return;}
    if(id==87){deckLink();return;}
    if (id == 19) {
      updater::start();
      return;
    }
    if (updater::running && id != 12)
      return;
    if (id == 12 && (code == LBN_SELCHANGE || code == LBN_DBLCLK)) {
      int i = send(12, LB_GETCURSEL);
      if (i >= 0) {
        selected = i;
        details();
        if(code==LBN_DBLCLK&&!updater::running)applySelected();
      }
    }
    if (id == 11) {
      requestImport(choose(host, true),true);
      return;
    }
    if(id==91||id==92){backupSettings(id==91);return;}
    if (id == 10 || id == 14||id==90) {
      indexEdit = id == 14 ? selected : -1;
      if (indexEdit < 0 && profiles.size() >= 64) {
        info(L"Delete a profile before adding another.", host);
        return;
      }
      draft = indexEdit < 0 ? Profile{} : profiles[selected];
      if (indexEdit < 0)
        draft.name.clear();
      if(id==90)draft=duplicateProfile(profiles,selected);
      appRow=0;section=0;beginBuilder();
      if(target){includeStep(target);page=target;}
      if(add) section=9;
      render();
    }
    if (id == 13) applySelected();
    if (id == 15) {
      S path = choose(host, true, true,profiles[selected].name);
      if (!path.empty() && !save(path, {profiles[selected]}))
        info(L"Couldn't export this profile.", host);
    }
    if (id == 16 && selected &&
        ask(host, L"Delete " + profiles[selected].name + L"?")) {
      auto v = profiles;
      v.erase(v.begin() + selected);
      commit(v, 0);
    }
    if (id == 17&&!portable) {
      bool on=!startup();
      if (on && !profiles[0].empty() &&
          !ask(host, L"Apply " + profiles[0].name +
                         L" automatically each time you sign in?"))
        on = false;
      if (!setStartup(on))
        info(L"Could not change startup.", host);
      render();
    }
    if (id == 18 &&
        ask(host, L"Delete all profiles and their shortcuts? A blank Default "
                  L"will replace them. Exported files and current Windows "
                  L"settings stay unchanged."))
      commit({Profile{}}, 0,true);
    return;
  }
  if(page==Wallpaper&&walls::gallery&&((id==201&&code==EN_CHANGE)||id==203||id==204||(id>=210&&id<216))){
    walls::gallery->navigate(id);return;
  }
  if(page==Taskbar&&id==100&&code==CBN_SELCHANGE){syncBar();return;}
  if(page==Taskbar&&id==101&&code==CBN_SELCHANGE){editExtra(103);return;}
  if(id>=120&&id<=147){command9(id,code);return;}
  if(page>=Trigger&&id>=103&&id<=107){editExtra(id);return;}
  if (id == 20) {
    if (!hasEdits() || ask(host, L"Discard your changes?")) {
      section=0;page = 0;
      render();
    }
    return;
  }
  if (page == 2 && id == 77) makePrimary();
  if (page == 2 && id == 34 && code == CBN_SELCHANGE) syncDisplayRoles();
  if (page == 2 && id == 32 && code==CBN_SELCHANGE)
    updatePrimary(primaryId());
  if (page == 2 && id == 39)
    showDisplays(true);
  if (id == 37)
    launchApp(L"ms-settings:bluetooth");
  if (id == 38) {
    collectDevices();
    render();
  }
  if(page==Apps&&(id==44||id==46||id==47||id==48)){
    appRow=send(44,LB_GETCURSEL);
    if(id==44){syncAppControls();return;}
    if(appRow<0||appRow>=int(draft.rules.size()))return;
    auto&r=draft.rules[appRow];
    int desired=r.action;
    if(id==46)desired=checked(46)?OpenForeground:OpenApp;
    if(id==47){
      if(code!=CBN_SELCHANGE)return;
      int method=send(47,CB_GETCURSEL);
      desired=method==0?CloseWindowOnly:method==1?CloseFully:ForceGroup;
    }
    if(id==48)desired=checked(48)?CloseWithFallback:CloseFully;
    if(desired!=r.action&&forceApproved(desired)){
      S when=desired==ForceGroup?L" immediately":L" if normal shutdown fails";
      if(!ask(host,L"Force terminate all verified processes for "+leaf(r.file)+when+
          L" whenever this profile runs? Unsaved work can be lost.")){
        syncAppControls();return;
      }
    }
    r.action=desired;
    S text=leaf(r.file)+L"    /    "+appLabel(r.action)+L"    "+r.file;
    send(44,LB_DELETESTRING,appRow);send(44,LB_INSERTSTRING,appRow,(LPARAM)text.c_str());
    send(44,LB_SETCURSEL,appRow);syncAppControls();return;
  }
  if(page==Apps&&(id==40||id==41||id==43)){
    auto&v=draft.rules;
    if(id==43){
      int i=send(44,LB_GETCURSEL);
      if(i>=0&&i<int(v.size()))v.erase(v.begin()+i);
    }else{
      S path=pickApplication(id==41?L"Close app":L"Open app",id==41,id==40);
      if(!exe(path))return;
      if(id==41&&!appswitch::allowed(path)){
        info(L"Choose a standalone desktop app. Windows components and shared hosts are excluded.",host);return;
      }
      v.erase(remove_if(v.begin(),v.end(),[&](auto&r){return appswitch::equal(path,r.file);}),v.end());
      v.push_back({path,id==41?CloseFully:OpenApp});appRow=int(v.size())-1;
    }
    render();return;
  }
  bool jump=add||(id>300&&id<300+EndFeature);
  if(!jump&&id!=21&&id!=22&&!(indexEdit>=0&&id==23))return;
  bool forward=jump||indexEdit>=0||id==22;
  if(!collect9(forward))return;
  if (page==Basics) {
    wchar_t name[41]{};
    GetDlgItemTextW(host, 30, name, 41);
    draft.name = name;
    int i = send(31, CB_GETCURSEL);
    if(i>=0&&i<(int)keys.size())draft.key=i?keys[i]:0;
    auto conflict=keyConflict(draft.key,indexEdit<0?-1:indexEdit+4);
    if(!conflict.empty()){
      info(shortcut(draft.key)+L" is already used by "+conflict+L".",host);
      return;
    }
    if (draft.name.find_first_not_of(L" ") == S::npos) {
      info(L"Enter a name for this profile.", host);
      return;
    }
    for (int j = 0; j < (int)profiles.size(); j++)
      if (j != indexEdit && (!_wcsicmp(profiles[j].name.c_str(), name) ||
                             (draft.key && profiles[j].key == draft.key))) {
        info(L"That name or shortcut is already used by " + profiles[j].name +
                 L".",
             host);
        return;
      }
  }
  if (page == 2 && !collectDisplays(forward) && forward)
    return;
  if(page==Bluetooth||page==Sound)collectDevices();
  if (page == Steam)
    draft.steam = send(45, CB_GETCURSEL);
  if(jump){
    if(add)section=9;
    else {includeStep(id-300);page=id-300;}
    bool fromRail=GetFocus()==GetDlgItem(host,510);render();if(fromRail&&!add)SetFocus(GetDlgItem(host,510));return;
  }
  if (indexEdit>=0||(page == 5 && id == 22)) {
    if (indexEdit == 0 &&
        !ask(host, L"Save your default profile? If startup is enabled, these "
                   L"actions will run every time you sign in."))
      return;
    pruneRules(draft);
    auto v = profiles;
    if (indexEdit < 0)
      v.push_back(draft);
    else
      v[indexEdit] = draft;
    if(indexEdit>=0)renameChains(v,profiles[indexEdit].name,draft.name);
    bool applyNow=indexEdit>=0?id==23:send(78,BM_GETCHECK)==BST_CHECKED;
    if (commit(v, indexEdit < 0 ? (int)v.size() - 1 : indexEdit) && applyNow)
      applySelected();
    return;
  }
  page=*(find(steps.begin(),steps.end(),page)+(id==22?1:-1));
  render();
}
void draw(DRAWITEMSTRUCT &d) {
  using visuals::Icon;
  auto dc=d.hDC;auto r=d.rcItem;int id=d.CtlID,cy=(r.top+r.bottom)/2;
  if(section==10&&profileRules::tab.paintItem(d))return;
  if(id>=210&&id<216&&walls::gallery){walls::gallery->drawTile(d);return;}
  if(id==515){drawDisplays(d);return;}
  bool down=d.itemState&ODS_SELECTED;
  bool disabled=d.itemState&ODS_DISABLED;
  bool hovered=visuals::hot(d.hwndItem)&&!disabled;
  auto accent=visuals::accent();
  if(id==518||id==597){
    visuals::fill(dc,r,paper);
    if(id==518){
      if(profiles[selected].key)visuals::keycaps(dc,shortcut(profiles[selected].key),r);
    }else{
      visuals::text(dc,L"DisplayProfile",r,ink,2);
      r.left+=visuals::measure(dc,L"DisplayProfile ",2);visuals::text(dc,L"MAX",r,accent,2);
    }
    return;
  }
  if(id==510&&d.itemID<rows.size()){
    int k=rows[d.itemID];visuals::fill(dc,r,side);
    auto row=r;InflateRect(&row,-px(2),-px(2));
    bool activeRow=k==page;
    if(activeRow||down)visuals::rounded(dc,row,activeRow?selection:visuals::hover(),7);
    row.left+=px(11);row.right-=px(9);
    if(k<0){
      int group=-1-k;
      static constexpr Icon glyph[]={Icon::monitor,Icon::sound,Icon::apps,Icon::wall,Icon::game,Icon::power,Icon::bolt,Icon::settings};
      bool open=expanded.count(group)||GetWindowTextLengthW(GetDlgItem(host,511));
      visuals::icon(dc,glyph[group],row.left,cy,muted,17);
      row.left+=px(28);row.right-=px(17);
      visuals::text(dc,categoryNames[group],row,ink,2);
      visuals::icon(dc,open?Icon::down:Icon::right,row.right,cy,muted,15);
    }else{
      bool fixed=k==Basics||k==Review;
      if(fixed)visuals::icon(dc,visuals::featureIcon(k),row.left,cy,muted,17);
      row.left+=px(fixed?28:39);
      if(!fixed&&uses(draft,k)){
        visuals::icon(dc,Icon::check,row.right-px(16),cy,accent,15);
        row.right-=px(21);
      }
      visuals::text(dc,shortName(k),row,activeRow?ink:muted,activeRow?2:0);
    }
  }else if(id==12){
    visuals::fill(dc,r,side);
    RECT row=r;InflateRect(&row,-px(2),-px(3));
    if(down)visuals::rounded(dc,row,selection,8);
    row.left+=px(13);row.right-=px(12);
    Icon symbol=Icon::profiles;
    S name;
    if(id==12&&d.itemID<profiles.size()){
      auto&p=profiles[d.itemID];name=p.name;
      symbol=!d.itemID?Icon::home:p.steam||uses(p,Controller)?Icon::game:uses(p,Streaming)?Icon::movie:
        uses(p,Apps)?Icon::work:Icon::monitor;
      if(!showingReset&&d.itemID==UINT(active)){
        RECT pill{row.right-px(68),cy-px(12),row.right,cy+px(12)};
        visuals::rounded(dc,pill,appearance::dark?RGB(32,78,67):RGB(225,243,234),12);
        RECT dot{pill.left+px(9),cy-px(4),pill.left+px(17),cy+px(4)};
        visuals::rounded(dc,dot,accent,4);pill.left+=px(21);
        visuals::text(dc,L"Active",pill,accent,4);row.right-=px(75);
      }
    }else return;
    visuals::icon(dc,symbol,row.left,cy,down?ink:muted,19);
    row.left+=px(31);visuals::text(dc,name,row,ink,down?2:0);
  }else if(id==514||id==522||id==101){
    visuals::fill(dc,r,paper);
    if(d.itemID==UINT(-1))return;
    if(id!=101&&d.itemID>=rows.size())return;
    auto box=r;InflateRect(&box,0,-px(1));
    visuals::rounded(dc,box,down?selection:paper,7,visuals::border());
    box.left+=px(15);box.right-=px(14);
    if(id==101){
      auto len=send(101,LB_GETTEXTLEN,d.itemID);
      if(len<0||len>1024)return;
      S value(len+1,L' ');send(101,LB_GETTEXT,d.itemID,(LPARAM)value.data());value.resize(len);
      auto sep=value.rfind(L"     /     ");
      visuals::icon(dc,d.itemID==0?Icon::refresh:d.itemID==3?Icon::undo:Icon::key,box.left,cy,muted);
      box.left+=px(32);
      if(sep!=S::npos){
        auto caps=box;caps.left=box.right-px(230);visuals::keycaps(dc,value.substr(sep+11),caps);
        box.right=caps.left-px(8);value.resize(sep);
      }
      visuals::text(dc,value,box,ink,down?2:0);
    }else{
      int k=rows[d.itemID];
      visuals::icon(dc,k==Basics?Icon::plus:visuals::featureIcon(k),box.left,cy,muted,19);
      visuals::icon(dc,Icon::right,box.right-px(15),cy,muted,15);
      box.left+=px(33);box.right-=px(29);
      if(id==514){
        auto hint=box;box.bottom=cy;hint.top=cy;
        visuals::text(dc,shortName(k),box,ink,2);
        visuals::text(dc,featureInfo(k).help,hint,muted,4);
      }else{
        auto detail=box;box.right=box.left+px(226);detail.left=box.right+px(5);
        visuals::text(dc,k==Basics?L"No actions configured":shortName(k),box,ink);
        visuals::text(dc,k==Basics?L"Add an action":stepSummary(profiles[selected],k),detail,muted,0,DT_RIGHT);
      }
    }
  }else if(id>=560&&id<568){
    static constexpr Icon icons[]={Icon::monitor,Icon::sound,Icon::apps,Icon::wall,Icon::game,Icon::power,Icon::bolt,Icon::settings};
    const wchar_t* hints[]={L"Layout, HDR and brightness",L"Speakers, microphones and Bluetooth",L"Apps, windows and taskbars",L"Wallpapers, playback and sound",L"Steam, streaming and RGB",L"Theme, night light and sleep",L"Devices, apps and schedules",L"Delays, conditions and scripts"};
    wchar_t name[80]{};GetWindowTextW(d.hwndItem,name,80);
    visuals::fill(dc,r,paper);visuals::rounded(dc,r,down?selection:hovered?side:paper,10,hovered?accent:visuals::border());
    visuals::icon(dc,icons[id-560],px(15),cy,disabled?muted:accent,21);
    visuals::icon(dc,Icon::right,r.right-px(29),cy,muted,15);
    auto box=r;box.left+=px(50);box.top+=px(17);box.right-=px(34);box.bottom=cy;
    visuals::text(dc,name,box,disabled?muted:ink,2);
    box.top=cy;box.bottom+=px(25);visuals::text(dc,hints[id-560],box,muted,4);
  }else{
    RECT pos{};GetWindowRect(d.hwndItem,&pos);MapWindowPoints(nullptr,host,(POINT*)&pos,2);
    bool rail=(rightRail()?pos.left>=px(740):pos.left<px(278))&&pos.top>=px(66);
    bool tab=id==642||id==500||id==80||id==89;
    bool chosen=(id==642&&section==10)||(id==500&&(!section||section==8||section==9))||(id==80&&section==1)||(id==89&&section>=2&&section<=7);
    bool nav=rail&&((id>=530&&id<=535&&section==id-528)||(id==550&&section==1));
    bool primary=id==657||id==10||id==13||id==23||(id==22&&indexEdit<0)||id==551||id==554||id==501||id==145;
    bool link=id==512||id==302||id==20||id==552||id==598||id==520;
    auto base=rail?side:paper;
    visuals::fill(dc,r,base);
    if(primary)visuals::rounded(dc,r,disabled?muted:down?RGB(5,78,67):hovered?RGB(4,130,108):teal,7);
    else if(down||nav||hovered)visuals::rounded(dc,r,down||nav?selection:visuals::hover(),7);
    else if(!rail&&!link&&!tab)visuals::rounded(dc,r,paper,7,visuals::border());
    if(chosen){RECT line=r;line.top=line.bottom-px(3);visuals::fill(dc,line,accent);}
    auto color=primary?RGB(255,255,255):disabled?muted:chosen||id==512||id==302||id==20||id==552?accent:
      id==18||id==16?(appearance::dark?RGB(253,156,148):RGB(155,53,45)):nav?ink:tab||rail||id==598?muted:ink;
    wchar_t buf[160]{};GetWindowTextW(d.hwndItem,buf,160);
    S name=buf;
    int font=chosen||nav||primary||id==512||id==302?2:0;
    static const map<int,Icon> glyphs={{500,Icon::profiles},{80,Icon::key},{89,Icon::settings},{598,Icon::help},
      {642,Icon::bolt},{10,Icon::plus},{11,Icon::in},{13,Icon::check},{14,Icon::edit},{20,Icon::left},{23,Icon::check},
      {512,Icon::plus},{513,Icon::clock},{516,Icon::undo},{517,Icon::refresh},{530,Icon::settings},
      {531,Icon::list},{532,Icon::game},{533,Icon::apps},{534,Icon::folder},{535,Icon::help},{550,Icon::key},
      {552,Icon::left},{19,Icon::refresh},{90,Icon::copy},{87,Icon::apps}};
    auto symbol=glyphs.find(id);bool hasIcon=symbol!=glyphs.end();
    if(hasIcon&&!name.empty()&&(name.front()==L'+'||name.front()==0x2039))name.erase(0,name.find_first_not_of(L" ",1));
    int gap=px(rail?31:24);
    auto box=r;
    box.left=rail&&!primary?px(15):max(0,int(r.right-visuals::measure(dc,name,font)-(hasIcon?gap:0))/2);
    if(hasIcon){visuals::icon(dc,symbol->second,box.left,cy,color,rail?19:17);box.left+=gap;}
    visuals::text(dc,name,box,color,font);
  }
  if((d.itemState&ODS_FOCUS)&&!(d.itemState&ODS_NOFOCUSRECT)){
    InflateRect(&r,-px(4),-px(4));DrawFocusRect(dc,&r);
  }
}
LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  if(appearance::menuEvent(m,b))return TRUE;
  if(section==10&&!building){
    if(m==WM_TIMER&&a==119){profileRules::tab.live();return 0;}
    if(profileRules::tab.mouse(m))return 0;
  }
  if(m==restoredMsg){
    KillTimer(host,95);
    showingReset=SendMessageW(trayWindow(),resultMsg,0,0)!=0;
    if(b>=0&&b<int(profiles.size()))active=int(b);
    hasWarning=!a;
    if(!page) {
      if(!section)InvalidateRect(GetDlgItem(host,12),nullptr,TRUE);
      SetDlgItemTextW(host,71,a?L"Previous settings restored. Saved profiles are unchanged.":
                              L"Some settings could not be restored. See tray warnings.");
    }
    return 0;
  }
  if (m == WM_COPYDATA) {
    auto c = reinterpret_cast<COPYDATASTRUCT*>(b);
    if (!c || c->dwData != profileToken || !c->lpData || c->cbData < 4 ||
        c->cbData > 65536 || c->cbData % sizeof(wchar_t)) return FALSE;
    S path(static_cast<LPCWSTR>(c->lpData), c->cbData / sizeof(wchar_t));
    if (path.back() || path.find(wchar_t(0)) != path.size()-1) return FALSE;
    path.pop_back();
    queueImport(path);
    return TRUE;
  }
  if (m == openProfileMsg || (m == WM_TIMER && a == 91)) {
    KillTimer(w,91);
    if (pendingImports.empty()) return 0;
    if (!IsWindowEnabled(w) || building || updater::running) {
      SetTimer(w,91,300,nullptr);
      return 0;
    }
    auto path=pendingImports.front();
    pendingImports.erase(pendingImports.begin());
    focusWindow(w);
    requestImport(path);
    if (!pendingImports.empty()) PostMessageW(w,openProfileMsg,0,0);
    return 0;
  }
  if (m == WM_NOTIFY && !building && page == 2 && a == 33) {
    auto item = (NMLISTVIEW *)b;
    if (item->hdr.code == LVN_ITEMCHANGED &&
        ((item->uOldState ^ item->uNewState) & LVIS_STATEIMAGEMASK))
      updatePrimary(primaryId());
    else if (item->hdr.code == LVN_ITEMCHANGED &&
             ((item->uOldState ^ item->uNewState) & LVIS_SELECTED))
      syncDisplayRoles();
  }
  if(m==WM_ERASEBKGND){
    auto dc=(HDC)a;RECT r{};GetClientRect(w,&r);FillRect(dc,&r,bg);
    int split=px(rightRail()?740:278);
    visuals::fill(dc,{rightRail()?split:0,px(66),rightRail()?r.right:split,r.bottom},side);
    visuals::fill(dc,{0,px(65),r.right,px(65)+1},visuals::border());
    visuals::fill(dc,{split-1,px(66),split,r.bottom},visuals::border());
    visuals::fill(dc,{rightRail()?0:split,px(620),r.right,px(620)+1},visuals::border());
    if(section==10)profileRules::tab.line(dc);
    if(!page&&!section)visuals::fill(dc,{px(21),px(563),px(255),px(563)+1},visuals::border());
    return 1;
  }
  if (m == WM_COMMAND) {
    command(LOWORD(a), HIWORD(a));
    return 0;
  }
  if (m == updater::done) {
    auto result = updater::take();
    if (!result)
      return 0;
    updater::finish();
    details();
    if (!result->message.empty())
      info(result->message, w);
    else if(portable){
      if(ask(w,L"DisplayProfile MAX "+updater::wide(result->release.tag)+L" is available. Open GitHub to download the portable ZIP? Exit the tray app and replace the two programs. Keep your Data folder."))
        launchApp(L"https://github.com/1jkohl068/DisplayProfileMAX/releases/tag/"+updater::wide(result->release.tag));
    }else if (result->path.empty()) {
      if (ask(w, L"DisplayProfile MAX " + updater::wide(result->release.tag) +
                     L" is available. Download and verify the installer from "
                     L"GitHub? DisplayProfile MAX will close and setup will open. Your "
                     L"profiles will be kept."))
        updater::start(result->release);
    } else if (launchApp(result->path))
      PostMessageW(trayWindow(), WM_CLOSE, 0, 0);
    else
      info(L"Unable to open setup. DisplayProfile MAX is still running.", w);
    return 0;
  }
  if (m == WM_CLOSE && updater::running) {
    info(L"Please wait for the update check or download to finish.", w);
    return 0;
  }
  if (m == WM_DRAWITEM) {
    auto dc=((DRAWITEMSTRUCT*)b)->hDC;int saved=SaveDC(dc);
    draw(*(DRAWITEMSTRUCT *)b);
    RestoreDC(dc,saved);
    return TRUE;
  }
  if (m == WM_MEASUREITEM) {
    ((MEASUREITEMSTRUCT *)b)->itemHeight = px(56);
    return TRUE;
  }
  if(m==WM_CTLCOLORLISTBOX||m==WM_CTLCOLOREDIT){
    auto dc=(HDC)a;auto id=GetDlgCtrlID((HWND)b);
    auto c=(id==12||id==510||id==651||id==653)?side:(id==522||id==514||(id==101&&section==1))?paper:appearance::dark?appearance::field:paper;
    SetDCBrushColor(dc,c);SetBkColor(dc,c);SetTextColor(dc,ink);
    return (LRESULT)GetStockObject(DC_BRUSH);
  }
  if (m == WM_CTLCOLORSTATIC || m == WM_CTLCOLORBTN) {
    auto dc = (HDC)a;
    RECT pos{};GetWindowRect((HWND)b,&pos);MapWindowPoints(nullptr,w,(POINT*)&pos,2);
    auto c=(rightRail()?pos.left>=px(740):pos.left<px(278))&&pos.top>=px(66)?side:paper;
    SetDCBrushColor(dc,c);SetBkColor(dc,c);
    SetTextColor(dc, (GetDlgCtrlID((HWND)b)==71||GetDlgCtrlID((HWND)b)==97) ? muted : ink);
    return (LRESULT)GetStockObject(DC_BRUSH);
  }
  if(m==WM_NOTIFY&&a==93){
    auto c=((NMHDR*)b)->code;
    if(c==NM_CLICK||c==NM_RETURN)launchApp(L"https://forms.gle/aQJszEdCQRHU16uD6");
    return 0;
  }
  if(m==WM_TIMER&&a==95){
    KillTimer(host,95);
    if(!page)SetDlgItemTextW(host,71,L"Double-click a profile to apply it.");
    return 0;
  }
  if (m == statusMsg) {
    KillTimer(host,95);
    if(!page&&!b)SetTimer(host,95,5000,nullptr);
    showingReset=SendMessageW(trayWindow(),resultMsg,0,0)!=0;
    if (a < profiles.size())
      active = a;
    hasWarning = b;
    if (!page) {
      if(!section)InvalidateRect(GetDlgItem(host, 12), nullptr, TRUE);
      SetDlgItemTextW(host, 71,
                      b ? L"Some actions failed. See the tray menu for details."
                        : L"Profile applied.");
    }
    return 0;
  }
  if (m == WM_CLOSE && hasEdits() &&
      !ask(w, L"Discard changes and close the editor?"))
    return 0;
  if (m == WM_DESTROY) {
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(w, m, a, b);
}
int WINAPI wWinMain(HINSTANCE h, HINSTANCE, PWSTR, int) {
  if (!init(h))
    return 1;
  int argc=0;
  auto args=CommandLineToArgvW(GetCommandLineW(), &argc);
  bool afterSetup=args&&argc==2&&S(args[1])==L"--after-setup";
  S incoming;
  if (args && argc==3 && S(args[1])==L"--import") incoming=args[2];
  if (args) LocalFree(args);
  if (!CreateMutexW(nullptr, TRUE, L"Local\\DisplayProfileMAXEditor2") ||
      GetLastError() == ERROR_ALREADY_EXISTS) {
    HWND other=nullptr;
    for (int n=0;n<100 && !(other=editorWindow());++n) Sleep(50);
    if(!sameCopy(other,ui))return 1;
    if (other) focusWindow(other);
    if (!incoming.empty()) {
      COPYDATASTRUCT c{profileToken,DWORD((incoming.size()+1)*sizeof(wchar_t)),incoming.data()};
      DWORD_PTR accepted=0;
      if (!other || !SendMessageTimeoutW(other,WM_COPYDATA,0,(LPARAM)&c,
                                        SMTO_ABORTIFHUNG,5000,&accepted) || !accepted)
        info(L"DisplayProfile MAX is busy. Try opening this profile again.");
    }
    return 0;
  }
  if (!trayWindow()) {
    ShellExecuteW(nullptr, L"open", core.c_str(), L"--tray", nullptr,
                  SW_SHOWNORMAL);
    for (int i = 0; i < 200 && !trayWindow(); i++)
      Sleep(50);
  }
  if (!trayWindow()) {
    info(L"Cannot start DisplayProfile MAX. Run setup again.");
    return 1;
  }
  if(!sameCopy(trayWindow(),core))return 1;
  INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_LINK_CLASS|ICC_LISTVIEW_CLASSES|ICC_DATE_CLASSES};
  InitCommonControlsEx(&controls);
  // Remove a prior downloaded setup once it has exited.
  if(!portable)DeleteFileW((dir + L"\\DisplayProfileMAXUpdate.exe").c_str());
  profiles = readProfiles();
  int n = SendMessageW(trayWindow(), statusMsg, 0, 0) - 1;
  showingReset=SendMessageW(trayWindow(),resultMsg,0,0)!=0;
  selected = active = n >= 0 && n < (int)profiles.size() ? n : 0;
  WNDCLASSW wc{};
  wc.hInstance = h;
  wc.hbrBackground = bg;
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.lpfnWndProc = proc;
  wc.hIcon = LoadIconW(h, MAKEINTRESOURCEW(1));
  wc.lpszClassName = L"DisplayProfileMAXEditor2";
  RegisterClassW(&wc);
  RECT work{};
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
  dpi = min((int)GetDpiForSystem(),
            max(72, (int)min((work.bottom - work.top - 60) * 96 / 696,
                             (work.right - work.left - 28) * 96 / 1060)));
  visuals::Rendering graphics;
  if(!graphics.token){info(L"Windows graphics initialization failed.");return 1;}
  int sizes[] = {15, 30, 15, 20, 13};
  for (int i = 0; i < 5; i++)
    fonts[i] =
        CreateFontW(-px(sizes[i]), 0, 0, 0, (i&&i!=4) ? 600 : 400, 0, 0, 0,
                    DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
  DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
  RECT r{0, 0, px(1060), px(696)};
  AdjustWindowRect(&r, style, FALSE);
  int width = r.right - r.left, height = r.bottom - r.top;
  host = CreateWindowW(wc.lpszClassName, portable?L"DisplayProfile MAX Beta 0.11.0 - Portable":L"DisplayProfile MAX Beta 0.11.0", style,
                       (work.left + work.right - width) / 2,
                       (work.top + work.bottom - height) / 2, width, height,
                       nullptr, nullptr, h, nullptr);
  if (!host)
    return 1;
  order=readOrder();
  PostMessageW(trayWindow(),sampleMsg,0,0);
  render();
  ShowWindow(host, SW_SHOW);
  if(afterSetup){
    ShowWindow(host,SW_RESTORE);
    SetWindowPos(host,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_SHOWWINDOW);
    SetWindowPos(host,HWND_NOTOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE);
  }
  SetForegroundWindow(host);
  queueImport(incoming);
  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {

    if(section==10&&IsWindowEnabled(host)){
      if(msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE&&GetCapture()==host){
        ReleaseCapture();continue;
      }
      if(msg.message==WM_MOUSEWHEEL){
        POINT p=msg.pt;ScreenToClient(host,&p);
        if(p.x>=0&&p.x<px(278)&&p.y>=px(82)&&p.y<=px(680)){
          send(p.y<px(profileRules::tab.split)?651:653,WM_MOUSEWHEEL,msg.wParam,msg.lParam);continue;
        }
        if(p.x>=px(278)&&p.x<px(1060)&&p.y>=px(200)&&p.y<px(530)&&GetCapture()!=host){
          profileRules::tab.scroll(short(HIWORD(msg.wParam))>0?-1:1);continue;
        }
      }
    }
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN && page &&
        GetFocus() == GetDlgItem(host, 30)) {
      command(22, 0);
      continue;
    }
    if (!IsDialogMessageW(host, &msg)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
  }
  walls::gallery.reset();
  for(auto font:fonts)DeleteObject(font);
  CoUninitialize();
  return 0;
}

#include "common.h"
#include "display.h"
#include "extra_common.h"
#include "updater.h"
Profiles profiles;
Profile draft;
int selected = 0, active = 0, page = 0, indexEdit = -1;
bool building = false, hasWarning = false;
Devices devices, bluetooth;
HFONT fonts[4];
int dpi;
int px(int x) { return MulDiv(x, dpi, 96); }
constexpr COLORREF ink = RGB(27, 38, 45), muted = RGB(85, 102, 112),
                   teal = RGB(0, 103, 91), paper = RGB(248, 250, 250);
HBRUSH bg = CreateSolidBrush(paper);
HWND pane=nullptr;
int shiftY=0;
HWND parentFor(int id){return pane&&id!=30&&id!=31&&id!=94?pane:host;}
HWND control(int id, LPCWSTR type, S s, int x, int y, int width, int height,
             DWORD style = 0, int font = 0) {
  HWND w = CreateWindowExW(0, type, s.c_str(), WS_CHILD | WS_VISIBLE | style,
                           px(x), px(y+shiftY), px(width), px(height), pane?pane:host,
                           (HMENU)(INT_PTR)id, app, nullptr);
  SendMessageW(w, WM_SETFONT, (WPARAM)fonts[font], TRUE);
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
  if(!profiles.empty()&& &p==&profiles.front()&&p.screens.empty()&&!uses(p,ModeOverride))s+=L"Return to the original screens after a profile changes them.\r\n";
  if (p.empty()&&(profiles.empty()|| &p!=&profiles.front()))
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
void details() {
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
#include "accordion.h"
void render() {
  KillTimer(host,95);
  building = true;
  SendMessageW(host, WM_SETREDRAW, FALSE, 0);
  pane=nullptr;shiftY=0;
  while (HWND w = GetWindow(host, GW_CHILD))
    DestroyWindow(w);
  HWND first = nullptr;
  if (!page) {
    label(L"Profiles", 30, 22, 160, 44, 1);
    label(L"Beta 0.9.6", 163, 36, 110);
    button(82,L"Choose features...",321,24,178);
    button(10, L"Create new profile", 513, 24, 177);
    first = control(12, L"LISTBOX", L"", 30, 88, 242, 306,
                    LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS |
                        LBS_NOINTEGRALHEIGHT | WS_TABSTOP | WS_VSCROLL);
    send(12, LB_SETITEMHEIGHT, 0, px(56));
    for (auto &p : profiles)
      send(12, LB_ADDSTRING, 0, (LPARAM)p.name.c_str());
    send(12, LB_SETCURSEL, selected);
    label(L"", 300, 96, 385, 54, 3, 70);
    readout(L"", 300, 156, 388, 165);
    button(13,L"Apply",300,350,124);
    button(14,L"Edit",437,350,114);
    button(16,L"Delete",564,350,124);
    details();
    button(80,L"Shortcut Manager",30,405,200);
    label(L"Manage profile and recovery shortcuts",250,414,425);
    label(hasWarning ? L"Some actions failed. See the tray menu for details."
                     : showingReset ? L"Previous settings restored. Saved profiles are unchanged."
                     : L"Double-click a profile to apply it.",
          30, 449, 660, 23, 0, 71);
    int resetKey=readSystemKeys()[0];
    S hint=resetKey&&SendMessageW(trayWindow(),boundMsg,resetKey,0)
      ? L"Use "+shortcut(resetKey)+L" to reset everything to default in case of a mistake."
      : L"Reset shortcut unavailable. Use Reset all functions in the tray menu.";
    label(hint,30,474,660,42,0,97);
    control(93,WC_LINK,L"<a>Report bugs/request features</a>",430,516,263,26,WS_TABSTOP);
  } else {
    if(indexEdit>=0)editFrame();
    else{
    int step=int(find(steps.begin(),steps.end(),page)-steps.begin())+1;
    label((indexEdit == 0  ? S(L"EDIT DEFAULT")
           : indexEdit < 0 ? S(L"NEW PROFILE")
                           : S(L"EDIT PROFILE")) +
              L"       /       " + to_wstring(step) + L" OF " + to_wstring(steps.size()),
          36, 23, 520, 24, 2);
    label(title(page), 36, 53, 640, 45, 1);
    button(20, L"Cancel", 36, 438, 94);
    if (page > 1)
      button(21, L"Back", 444, 438, 100);
    button(22, page == 5 ? L"Save profile" : L"Next", 556, 438, 128);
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
  if(pane){finishEditFrame();int target=offset;offset=0;scrollEdit(target);first=page==Basics?GetDlgItem(host,30):GetDlgItem(pane,300+page);}
  for(int i=0;i<3;i++)EnableMenuItem(GetMenu(host),i,MF_BYPOSITION|(page?MF_GRAYED:MF_ENABLED));
  DrawMenuBar(host);
  SendMessageW(host, WM_SETREDRAW, TRUE, 0);
  RedrawWindow(host, nullptr, nullptr,
               RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
  building = false;
  SetFocus(first ? first : GetDlgItem(host, 22));
}
bool commit(Profiles next, int pick) {
  if(!validChains(next)){info(L"Check chained profiles for loops, deleted targets or more than 64 steps.",host);return false;}
  auto conflict=triggerConflict(next);
  if(!conflict.empty()){info(L"Another profile uses this trigger. Choose a different one.\n"+conflict,host);return false;}
  if (!valid(next)) {
    info(L"Use a unique name, shortcut and app path. Check the profile limits "
         L"and try again.",
         host);
    return false;
  }
  auto result=storeProfiles(next);
  if(result!=1){
    info(saveError(result),host);
    return false;
  }
  profiles = next;
  active = max(0, (int)SendMessageW(trayWindow(), statusMsg, 0, 0) - 1);
  hasWarning = false;
  selected = pick;
  page = 0;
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
 if(!page)return false;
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
   if(configuring()&&!collectDisplays(false))return true;
   if(!configuring())draft.screens.clear();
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
  beginBuilder();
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
 profiles=b.profiles;order=b.order;selected=active=0;hasWarning=showingReset=false;
 CheckMenuItem(GetSubMenu(GetMenu(host),0),17,MF_BYCOMMAND|(startup()?MF_CHECKED:MF_UNCHECKED));
 render();
}
void command(int id, int code) {
  if (building)
    return;
  if (id == IDCANCEL)
    id = page ? 20 : 0;
  if (!page) {
    if(id==86){PostMessageW(host,WM_CLOSE,0,0);return;}
    if(updater::running&&id!=12)return;
    if(id==89){DialogBoxW(app,MAKEINTRESOURCEW(18),host,generalOptions);return;}
    if(id==82){chooseFeatures();return;}
    if(id==85){info(L"DisplayProfile MAX Beta 0.9.6\nCopyright (C) 2026 1jkohl068\nGNU GPL version 3. No warranty.\nhttps://github.com/1jkohl068/DisplayProfileMAX",host);return;}
    if(id==87){deckLink();return;}
    if(id==80&&!updater::running){
      manageKeys();
      render();
      return;
    }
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
      appRow=offset=anchor=0;hideUnused=false;beginBuilder();
      render();
    }
    if (id == 13) applySelected();
    if (id == 15) {
      S path = choose(host, true, true);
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
      CheckMenuItem(GetSubMenu(GetMenu(host),0),17,MF_BYCOMMAND|(startup()?MF_CHECKED:MF_UNCHECKED));
    }
    if (id == 18 &&
        ask(host, L"Delete all profiles and their shortcuts? A blank Default "
                  L"will replace them. Exported files and current Windows "
                  L"settings stay unchanged."))
      commit({Profile{}}, 0);
    return;
  }
  if(pane&&id==30&&code==EN_CHANGE){draft.name=textOf(30);return;}
  if(pane&&id==31&&code==CBN_SELCHANGE){
    int i=send(31,CB_GETCURSEL);draft.key=i>=0&&i<int(keys.size())?(i?keys[i]:0):original.key;return;
  }
  if(id>=120&&id<=147){command9(id,code);return;}
  if(page>=Trigger&&id>=103&&id<=107){editExtra(id);return;}
  if (id == 20) {
    if (!hasEdits() || ask(host, L"Discard your changes?")) {
      page = 0;
      render();
    }
    return;
  }
  if (page == 2 && id == 77) makePrimary();
  if (page == 2 && id == 34 && code == CBN_SELCHANGE) syncDisplayRoles();
  if (page == 2 && id == 32)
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
  bool jump=pane&&(id==94||(id>300&&id<300+EndFeature));
  if(!jump&&id!=21&&id!=22&&!(pane&&id==23))return;
  bool forward=pane||id==22;
  if(!collect9(forward))return;
  if (!jump&&(page==1||pane)) {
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
    if(id==94){hideUnused=checked(94);offset=0;page=Basics;}
    else{rememberHeader(id-300);page=page==anchor?int(Basics):anchor;}
    render();return;
  }
  if (pane||(page == 5 && id == 22)) {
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
    bool applyNow=pane?id==23:send(78,BM_GETCHECK)==BST_CHECKED;
    if (commit(v, indexEdit < 0 ? (int)v.size() - 1 : indexEdit) && applyNow)
      applySelected();
    return;
  }
  page=*(find(steps.begin(),steps.end(),page)+(id==22?1:-1));
  render();
}
void draw(DRAWITEMSTRUCT &d) {
  auto dc = d.hDC;
  auto r = d.rcItem;
  bool list = d.CtlID == 12;
  bool primary = d.CtlID == 10 || d.CtlID == 13 || d.CtlID == 22;
  bool down = d.itemState & ODS_SELECTED;
  COLORREF color = list      ? (down ? RGB(219, 239, 235) : RGB(255, 255, 255))
                   : primary ? (down ? RGB(0, 76, 68) : teal)
                             : (down ? RGB(208, 220, 221) : RGB(230, 236, 237));
  SetDCBrushColor(dc, color);
  FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
  SetBkMode(dc, TRANSPARENT);
  auto line = [&](S s, int font, COLORREF c, RECT box, UINT flags) {
    SelectObject(dc, fonts[font]);
    SetTextColor(dc, c);
    DrawTextW(dc, s.c_str(), -1, &box,
              flags | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
  };
  if(d.CtlID>300&&d.CtlID<300+EndFeature){
    int k=d.CtlID-300;
    SetDCBrushColor(dc,k==page||down?RGB(218,238,234):RGB(255,255,255));
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    auto box=r;box.left=px(12);
    line(k==page?L"\u25be":L"\u25b8",2,teal,box,DT_VCENTER);
    box.left=px(34);box.right=px(343);
    line(title(k),2,ink,box,DT_VCENTER);
    box.left=px(350);box.right=r.right-px(28);
    Profile saved;
    bool preview=!building&&page==k&&(k==Sound||k==Bluetooth||k==Steam||k==Streaming||k==Displays);
    if(preview){
      saved=draft;
      if(k==Steam)draft.steam=max(0,int(send(45,CB_GETCURSEL)));
      if(k==Streaming)collect9(false);
      if(k==Displays)collectDisplays(false);
      if(k==Sound||k==Bluetooth)collectDevices();
    }
    line(stepSummary(draft,k),0,muted,box,DT_VCENTER);
    if(changedStep(k)){box.left=r.right-px(21);box.right=r.right;line(L"\u2022",3,teal,box,DT_VCENTER);}
    if(preview)swap(saved,draft);
  }else if (list && d.itemID < profiles.size()) {
    auto box = r;
    box.left += px(14);
    box.right -= px(8);
    box.top += px(6);
    auto &p = profiles[d.itemID];
    line(p.name, 2, ink, box, DT_LEFT);
    box.top += px(24);
    line((!showingReset && d.itemID == (UINT)active ? S(L"Selected   ") : S()) + shortcut(p.key),
         0, teal, box, DT_LEFT);
  } else if (!list) {
    wchar_t buf[128]{};
    GetWindowTextW(d.hwndItem, buf, 128);
    line(buf, 2,
         d.itemState & ODS_DISABLED         ? RGB(144, 152, 152)
         : primary                          ? RGB(255, 255, 255)
         : (d.CtlID == 18 || d.CtlID == 16) ? RGB(155, 53, 45)
                                            : ink,
         r, DT_CENTER | DT_VCENTER);
  }
  if (d.itemState & ODS_FOCUS) {
    InflateRect(&r, -3, -3);
    DrawFocusRect(dc, &r);
  }
}
LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  if(m==restoredMsg){
    KillTimer(host,95);
    showingReset=SendMessageW(trayWindow(),resultMsg,0,0)!=0;
    if(b>=0&&b<int(profiles.size()))active=int(b);
    hasWarning=!a;
    if(!page) {
      InvalidateRect(GetDlgItem(host,12),nullptr,TRUE);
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
  if(pane&&!building&&page!=Basics&&(m==WM_COMMAND||m==WM_NOTIFY)){
    if(auto header=GetDlgItem(pane,300+page))InvalidateRect(header,nullptr,FALSE);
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
    draw(*(DRAWITEMSTRUCT *)b);
    return TRUE;
  }
  if (m == WM_MEASUREITEM) {
    ((MEASUREITEMSTRUCT *)b)->itemHeight = px(56);
    return TRUE;
  }
  if (m == WM_CTLCOLORSTATIC || m == WM_CTLCOLORBTN) {
    auto dc = (HDC)a;
    SetBkColor(dc, paper);
    SetTextColor(dc, (GetDlgCtrlID((HWND)b)==71||GetDlgCtrlID((HWND)b)==97) ? muted : ink);
    return (LRESULT)bg;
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
      InvalidateRect(GetDlgItem(host, 12), nullptr, TRUE);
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
            max(72, (int)min((work.bottom - work.top - 60) * 96 / 548,
                             (work.right - work.left - 28) * 96 / 720)));
  int sizes[] = {15, 30, 15, 20};
  for (int i = 0; i < 4; i++)
    fonts[i] =
        CreateFontW(-px(sizes[i]), 0, 0, 0, i ? 600 : 400, 0, 0, 0,
                    DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
  DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
  RECT r{0, 0, px(720), px(548)};
  AdjustWindowRect(&r, style, TRUE);
  int width = r.right - r.left, height = r.bottom - r.top;
  host = CreateWindowW(wc.lpszClassName, portable?L"DisplayProfile MAX Beta 0.9.6 - Portable":L"DisplayProfile MAX Beta 0.9.6", style,
                       (work.left + work.right - width) / 2,
                       (work.top + work.bottom - height) / 2, width, height,
                       nullptr, nullptr, h, nullptr);
  if (!host)
    return 1;
  order=readOrder();
  menus();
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
    if(editWheel(msg))continue;
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN && page &&
        GetFocus() == GetDlgItem(host, 30)) {
      command(22, 0);
      continue;
    }
    if (!IsDialogMessageW(host, &msg)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }else if(pane&&msg.message==WM_KEYDOWN&&msg.wParam==VK_TAB)revealFocus();
  }
  CoUninitialize();
  return 0;
}

vector<Monitor> monitors;
vector<S> primaryIds;
bool configuring() { return send(32, CB_GETCURSEL) == 2; }
S primaryId() {
  int i = send(34, CB_GETCURSEL);
  return i >= 0 && i < (int)primaryIds.size() ? primaryIds[i] : L"";
}
void syncDisplayRoles() {
  if(auto w=GetDlgItem(host,515))InvalidateRect(w,nullptr,FALSE);
  HWND list = GetDlgItem(parentFor(33),33);
  auto primary = primaryId();
  for (int i = 0; i < (int)monitors.size(); ++i) {
    S state = !configuring() ? L"Unchanged"
              : monitors[i].screen.id == primary ? L"Primary"
              : ListView_GetCheckState(list, i) ? L"Enabled" : L"Disabled";
    ListView_SetItemText(list, i, 2, state.data());
  }
  int row = ListView_GetNextItem(list, -1, LVNI_SELECTED);
  EnableWindow(GetDlgItem(parentFor(77),77), configuring() && row >= 0 &&
    row < (int)monitors.size() && monitors[row].screen.id != primary);
}
void updatePrimary(S wanted) {
  primaryIds.clear();
  send(34, CB_RESETCONTENT);
  auto list = GetDlgItem(parentFor(33),33);
  int selected = 0;
  for (int i = 0; i < (int)monitors.size(); i++)
    if (ListView_GetCheckState(list, i)) {
      auto &d = monitors[i].screen;
      if (d.id == wanted)
        selected = primaryIds.size();
      primaryIds.push_back(d.id);
      send(34, CB_ADDSTRING, 0, (LPARAM)d.label.c_str());
    }
  if (!primaryIds.empty())
    send(34, CB_SETCURSEL, selected);
  // A disabled system list paints a light background even in dark mode.
  for(int id:{33,34,75,77})ShowWindow(GetDlgItem(host,id),configuring()?SW_SHOW:SW_HIDE);
  ShowWindow(GetDlgItem(host,79),configuring()?SW_HIDE:SW_SHOW);
  SetDlgItemTextW(host,79,send(32,CB_GETCURSEL)==1?
    L"Return to the displays and primary monitor saved before profile switching, even after restarting Windows.":
    L"Keep the current Windows display layout. This profile will not select monitors.");
  EnableWindow(GetDlgItem(parentFor(34),34), configuring() && !primaryIds.empty());
  syncDisplayRoles();
  SetDlgItemTextW(
      parentFor(76),76,
      !configuring() ? L""
      : primaryIds.empty()
          ? L"Enable at least one display to continue."
          : L"Pick a primary above or select a row and click Make primary. Unchecked displays turn off.");
}
void makePrimary() {
  HWND list = GetDlgItem(parentFor(33),33);
  int i = ListView_GetNextItem(list, -1, LVNI_SELECTED);
  if (!configuring() || i < 0 || i >= (int)monitors.size()) return;
  ListView_SetCheckState(list, i, TRUE);
  updatePrimary(monitors[i].screen.id);
}
void showDisplays(bool refresh = false) {
  set<S> enabled;
  S primary;
  bool edit = !draft.screens.empty();
  if (refresh) {
    edit = configuring();
    primary = primaryId();
    for (auto &id : primaryIds)
      enabled.insert(id);
  } else
    for (auto &d : draft.screens) {
      enabled.insert(d.id);
      if (!d.x && !d.y)
        primary = d.id;
    }
  monitors = detect();
  bool previous = building;
  building = true;
  if (!refresh) {
    control(32,L"COMBOBOX",L"",36,102,498,180,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
    for(auto name:{L"Leave unchanged",L"Restore previous displays",L"Use selected displays"})
      send(32,CB_ADDSTRING,0,(LPARAM)name);
    send(32,CB_SETCURSEL,edit?2:draft.restores(indexEdit)?1:0);
    label(L"",36,160,628,110,0,79);
    button(39, L"Refresh", 562, 102, 115);
    auto list = control(33, WC_LISTVIEW, L"", 36, 151, 640, 150,
                        LVS_REPORT | LVS_SINGLESEL | WS_TABSTOP | WS_BORDER |
                            LVS_SHOWSELALWAYS);
    ListView_SetExtendedListViewStyle(
        list, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    int col = 0;
    for (auto title : {L"Enable display", L"Windows now", L"This profile"}) {
      LVCOLUMNW c{};
      c.mask = LVCF_TEXT | LVCF_WIDTH;
      c.cx = px(col ? 128 : 350);
      c.pszText = const_cast<wchar_t *>(title);
      ListView_InsertColumn(list, col, &c);
      ++col;
    }
    label(L"Primary display", 36, 323, 160, 30, 2,75);
    control(34, L"COMBOBOX", L"", 191, 320, 322, 230,
            CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL);
    button(77, L"Make primary", 526, 315, 150);
    label(L"", 36, 373, 635, 48, 0, 76);
  }

  auto list = GetDlgItem(parentFor(33),33);
  ListView_DeleteAllItems(list);
  for (int i = 0; i < (int)monitors.size(); ++i) {
    auto &m = monitors[i];
    auto &d = m.screen;
    bool on = refresh || edit ? enabled.count(d.id) > 0 : m.active;
    if (!refresh && !edit && on && !d.x && !d.y)
      primary = d.id;
    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = i;
    item.pszText = d.label.data();
    ListView_InsertItem(list, &item);
    S state = !m.active ? L"Disabled" : !d.x && !d.y ? L"Primary" : L"Enabled";
    ListView_SetItemText(list, i, 1, state.data());
    ListView_SetCheckState(list, i, on);
    enabled.erase(d.id);
  }
  updatePrimary(primary);
  if (monitors.empty())
    SetDlgItemTextW(parentFor(76),76,
                    L"No displays detected. Check connections and refresh.");
  else if (edit && !enabled.empty())
    SetDlgItemTextW(parentFor(76),76,
                    L"A saved display is missing. Refresh or choose a "
                    L"replacement before saving.");
  building = previous;
}
bool collectDisplays(bool forward) {
  if (!configuring()) {
    int choice=send(32,CB_GETCURSEL)==1?1:0;
    if(draft.displayChoice>=0||!draft.screens.empty()||choice!=(indexEdit==0?1:0))
      draft.displayChoice=choice;
    draft.screens.clear();
    return true;
  }
  vector<Screen> chosen;
  for (auto &m : monitors)
    if (find(primaryIds.begin(), primaryIds.end(), m.screen.id) !=
        primaryIds.end()) {
      auto d = m.screen;
      if (!m.active)
        for (auto &old : draft.screens)
          if (old.id == d.id)
            d = old;
      chosen.push_back(d);
    }
  if (!arrange(chosen, primaryId())) {
    if (forward)
      info(L"Enable between 1 and 16 displays and pick a primary, or choose Leave unchanged.",
           host);
    return false;
  }
  // Only the selected primary has the origin marker. Coordinates in an
  // imported profile are never used to position the local displays.
  for(size_t i=1;i<chosen.size();++i)
    if(!chosen[i].x&&!chosen[i].y)chosen[i].x=1;
  draft.displayChoice=-1;draft.screens = chosen;
  return true;
}

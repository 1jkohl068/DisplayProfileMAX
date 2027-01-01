// This cache is local to the PC. Imported profiles only choose monitors,
// primary and placement. They cannot supply monitor timings or DPI.
struct DisplayState {
  wchar_t id[128];
  UINT dpi, source;
  DISPLAYCONFIG_SOURCE_MODE desktop;
  DISPLAYCONFIG_TARGET_MODE signal;
  DISPLAYCONFIG_ROTATION rotation;
  DISPLAYCONFIG_SCALING scaling;
  DISPLAYCONFIG_RATIONAL rate;
  DISPLAYCONFIG_SCANLINE_ORDERING scan;
};
using States = map<S,DisplayState>;
S cachePath() { return dir + L"\\display-modes-v1.dat"; }

// Get the effective DPI from a hidden per-monitor-aware window. Do not
// change the process-wide DPI behavior of the tray or confirmation dialog.
UINT displayDpi(POINTL pos) {
  auto old = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  if (!old) return 0;
  POINT pt{pos.x+4, pos.y+4};
  HWND probe = CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"",
      WS_POPUP,pt.x,pt.y,2,2,nullptr,nullptr,app,nullptr);
  UINT dpi = 0;
  auto monitor = MonitorFromPoint(pt, MONITOR_DEFAULTTONULL);
  if (probe && monitor && MonitorFromWindow(probe,MONITOR_DEFAULTTONULL)==monitor)
    dpi = GetDpiForWindow(probe);
  if (probe) DestroyWindow(probe);
  SetThreadDpiAwarenessContext(old);
  return dpi;
}
States observe(const Layout &layout) {
  States result;
  for (auto &p:layout.paths) {
    auto &s=p.sourceInfo;
    auto &t=p.targetInfo;
    if (s.modeInfoIdx>=layout.modes.size() || t.modeInfoIdx>=layout.modes.size())
      return {};
    auto &src=layout.modes[s.modeInfoIdx];
    auto &dst=layout.modes[t.modeInfoIdx];
    S id=identity(p);
    if (id.empty() || id.size()>=128 || src.infoType!=DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE ||
        dst.infoType!=DISPLAYCONFIG_MODE_INFO_TYPE_TARGET) return {};
    DisplayState d{};
    lstrcpynW(d.id,id.c_str(),128);
    d.source=s.id;
    d.desktop=src.sourceMode;
    d.signal=dst.targetMode;
    d.rotation=t.rotation;
    d.scaling=t.scaling;
    d.rate=t.refreshRate;
    d.scan=t.scanLineOrdering;
    d.dpi=displayDpi(d.desktop.position);
    if (!d.dpi) return {};
    result[id]=d;
  }
  return result;
}
States remembered(S file=cachePath()) {
  States states;
  WIN32_FILE_ATTRIBUTE_DATA a{};
  if (!GetFileAttributesExW(file.c_str(),GetFileExInfoStandard,&a) ||
      a.nFileSizeHigh || !a.nFileSizeLow || a.nFileSizeLow>256*sizeof(DisplayState) ||
      a.nFileSizeLow%sizeof(DisplayState)) return {};
  vector<DisplayState> data(a.nFileSizeLow/sizeof(DisplayState));
  if (!readData(file,data.data(),a.nFileSizeLow)) return {};
  for (auto &d:data) {
    if (!d.id[0] || d.id[127] || d.dpi<48 || d.dpi>960 ||
        !d.desktop.width || !d.desktop.height || d.desktop.width>32768 ||
        d.desktop.height>32768 || d.desktop.position.x < -131072 || d.desktop.position.x > 131072 || d.desktop.position.y < -131072 || d.desktop.position.y > 131072 || d.rotation<1 || d.rotation>4) continue;
    states[d.id]=d;
  }
  return states;
}
bool remember(States &states, const States &live) {
  if (live.empty()) return false;
  if (states.size()+live.size()>256) states.clear();
  if(!mergePositions(states,live))return false;
  vector<DisplayState> data;
  for (auto &item:states) data.push_back(item.second);
  return writeData(cachePath(),data.data(),data.size()*sizeof(DisplayState));
}

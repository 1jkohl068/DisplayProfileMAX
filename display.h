using Path = DISPLAYCONFIG_PATH_INFO;
using Mode = DISPLAYCONFIG_MODE_INFO;
struct Layout {
  vector<Path> paths;
  vector<Mode> modes;
};
Layout current(UINT flags = QDC_ONLY_ACTIVE_PATHS) {
  for (int i = 0; i < 4; i++) {
    UINT32 n = 0, m = 0;
    if (GetDisplayConfigBufferSizes(flags, &n, &m))
      break;
    Layout x;
    x.paths.resize(n);
    x.modes.resize(m);
    auto e = QueryDisplayConfig(flags, &n, x.paths.data(), &m, x.modes.data(),
                                nullptr);
    if (e == ERROR_INSUFFICIENT_BUFFER)
      continue;
    if (e)
      break;
    x.paths.resize(n);
    x.modes.resize(m);
    return x;
  }
  return {};
}
S identity(Path p, S *label = nullptr) {
  DISPLAYCONFIG_TARGET_DEVICE_NAME d{};
  d.header = {DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, sizeof(d),
              p.targetInfo.adapterId, p.targetInfo.id};
  if (DisplayConfigGetDeviceInfo(&d.header))
    return {};
  if (label) {
    DISPLAYCONFIG_SOURCE_DEVICE_NAME s{};
    s.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof(s),
                p.sourceInfo.adapterId, p.sourceInfo.id};
    DisplayConfigGetDeviceInfo(&s.header);
    *label = S(s.viewGdiDeviceName)
                 .substr(min<size_t>(4, wcslen(s.viewGdiDeviceName))) +
             L"   " + d.monitorFriendlyDeviceName;
    if (!(p.flags & DISPLAYCONFIG_PATH_ACTIVE))
      *label = S(d.monitorFriendlyDeviceName[0] ? d.monitorFriendlyDeviceName
                                                : L"Monitor") +
               L"   (port " + to_wstring(d.connectorInstance) + L", target " +
               to_wstring(p.targetInfo.id) + L")";
  }
  return d.monitorDevicePath;
}
#include "placement.h"
struct Monitor {
  Screen screen;
  bool active;
};
vector<Monitor> detect() {
  auto l = current(QDC_ALL_PATHS);
  vector<Monitor> v;
  set<S> known;
  for (bool on : {true, false})
    for (auto &p : l.paths) {
      auto &t = p.targetInfo;
      if (bool(p.flags & DISPLAYCONFIG_PATH_ACTIVE) != on ||
          (!on && !t.targetAvailable))
        continue;
      S label, id = identity(p, &label);
      if (id.empty() || !known.insert(id).second)
        continue;
      Screen d{id, label, (int)p.sourceInfo.id, 0, 0, 0, 0, 1, 0, 1};
      if (on && p.sourceInfo.modeInfoIdx < l.modes.size()) {
        auto &s = l.modes[p.sourceInfo.modeInfoIdx].sourceMode;
        d.x = s.position.x;
        d.y = s.position.y;
        d.width = s.width;
        d.height = s.height;
        d.rotation = t.rotation;
        if (t.refreshRate.Denominator) {
          d.num = t.refreshRate.Numerator;
          d.den = t.refreshRate.Denominator;
        }
      } else {
        DISPLAYCONFIG_TARGET_PREFERRED_MODE m{};
        m.header = {DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_PREFERRED_MODE,
                    sizeof(m), t.adapterId, t.id};
        if (!DisplayConfigGetDeviceInfo(&m.header)) {
          d.width = m.width;
          d.height = m.height;
        }
        // Zero refresh numerator tells the driver to choose its preferred
        // timing.
        if (!d.width || !d.height) {
          d.width = 1920;
          d.height = 1080;
        }
      }
      v.push_back({d, on});
    }
  return v;
}
#include "display_state.h"
Layout desired(vector<Screen> v, const States &states, const set<S>& custom={}) {
  if (!useLocalModes(v,states)) return {};
  Layout l;
  auto all = current(QDC_ALL_PATHS);
  vector<vector<Source>> options(v.size());
  vector<vector<Path>> routes(v.size());
  for (auto &p : all.paths) {
    if (!p.targetInfo.targetAvailable && !(p.flags & DISPLAYCONFIG_PATH_ACTIVE))
      continue;
    auto id = identity(p);
    for (size_t i = 0; i < v.size(); ++i)
      if (v[i].id == id)
        routes[i].push_back(p);
  }
  for (size_t i = 0; i < v.size(); ++i) {
    auto rank = [&](const Path &p) {
      return (p.flags & DISPLAYCONFIG_PATH_ACTIVE)  ? 0
             : p.sourceInfo.id == (UINT)v[i].source ? 1
                                                    : 2;
    };
    stable_sort(routes[i].begin(), routes[i].end(),
                [&](auto &a, auto &b) { return rank(a) < rank(b); });
    for (auto &p : routes[i]) {
      auto a = p.sourceInfo.adapterId;
      options[i].push_back(
          {(static_cast<unsigned long long>(a.HighPart) << 32) | a.LowPart,
           p.sourceInfo.id});
    }
  }
  auto picks = assignSources(options);
  if (picks.empty())
    return {};
  for (size_t i = 0; i < v.size(); ++i) {
    auto &d = v[i];
    auto p = routes[i][picks[i]];
    p.flags = DISPLAYCONFIG_PATH_ACTIVE;
    const auto &state = states.at(d.id);
    p.targetInfo.rotation = state.rotation;
    p.targetInfo.refreshRate = state.rate;
    p.targetInfo.scanLineOrdering = state.scan;
    p.targetInfo.scaling = state.scaling;
    p.sourceInfo.modeInfoIdx = l.modes.size();
    Mode source{};
    source.infoType = DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE;
    source.adapterId = p.sourceInfo.adapterId;
    source.id = p.sourceInfo.id;
    source.sourceMode = state.desktop;
    source.sourceMode.position = {d.x,d.y};
    l.modes.push_back(source);
    if(custom.count(d.id)){
      p.targetInfo.modeInfoIdx=DISPLAYCONFIG_PATH_MODE_IDX_INVALID;
      p.targetInfo.scanLineOrdering=DISPLAYCONFIG_SCANLINE_ORDERING_UNSPECIFIED;
      l.paths.push_back(p);
      continue;
    }
    p.targetInfo.modeInfoIdx = l.modes.size();
    Mode target{};
    target.infoType = DISPLAYCONFIG_MODE_INFO_TYPE_TARGET;
    target.adapterId = p.targetInfo.adapterId;
    target.id = p.targetInfo.id;
    target.targetMode = state.signal;
    l.modes.push_back(target);
    l.paths.push_back(p);
  }
  return l;
}
bool same(LUID a, LUID b) {
  return a.LowPart == b.LowPart && a.HighPart == b.HighPart;
}
LONG apply(Layout &l, bool save = true) {
  if (l.paths.empty())
    return ERROR_NOT_FOUND;
  auto run = [&](UINT flags) {
    return SetDisplayConfig(l.paths.size(), l.paths.data(), l.modes.size(),
                            l.modes.data(),
                            SDC_USE_SUPPLIED_DISPLAY_CONFIG | flags);
  };
  LONG e = run(SDC_VALIDATE);
  if (e)
    return e;
  return run(SDC_APPLY | (save ? SDC_SAVE_TO_DATABASE : 0));
}
bool matches(const Layout &l, const Layout &c) {
  if (c.paths.size() != l.paths.size() || c.paths.empty())
    return false;
  for (auto &p : l.paths) {
    bool ok = false;
    for (auto &q : c.paths)
      if (same(q.targetInfo.adapterId, p.targetInfo.adapterId) &&
          p.targetInfo.id == q.targetInfo.id &&
          q.sourceInfo.modeInfoIdx < c.modes.size()) {
        auto a = l.modes[p.sourceInfo.modeInfoIdx].sourceMode,
             b = c.modes[q.sourceInfo.modeInfoIdx].sourceMode;
        auto f = p.targetInfo.refreshRate, g = q.targetInfo.refreshRate;
        bool timing = sameRate(f,g);
        ok = timing && a.width == b.width && a.height == b.height &&
             a.position.x == b.position.x && a.position.y == b.position.y &&
             p.targetInfo.rotation == q.targetInfo.rotation;
      }
    if (!ok)
      return false;
  }
  return true;
}

#pragma once
#include "profiles.h"
#include <cwchar>
#include <map>
#include <cstdint>
namespace appswitch {
struct IgnoreCase {
  bool operator()(const S &a, const S &b) const {
#ifdef _WIN32
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) ==
           CSTR_LESS_THAN;
#else
    return wcscasecmp(a.c_str(), b.c_str()) < 0;
#endif
  }
};
bool equal(const S &a, const S &b) {
  return !IgnoreCase{}(a, b) && !IgnoreCase{}(b, a);
}
struct Snapshot {
  bool complete = false;
  vector<pair<unsigned long, S>> paths;
  set<S, IgnoreCase> unreadable;
};
enum class Decision { Open, Running, Unknown, Pending };
struct LaunchGuard {
  map<S, uint64_t, IgnoreCase> recent;
  template <class Same>
  Decision check(const Snapshot &scan, const S &file, uint64_t now, Same same) {
    for (auto &entry : scan.paths)
      if (equal(file, entry.second) || same(file, entry.second))
        return Decision::Running;
    if (!scan.complete ||
        scan.unreadable.count(file.substr(file.find_last_of(L"\\/") + 1)))
      return Decision::Unknown;
    for (auto i = recent.begin(); i != recent.end();) {
      if (now - i->second >= 5000)
        i = recent.erase(i);
      else if (equal(file, i->first) || same(file, i->first))
        return Decision::Pending;
      else
        ++i;
    }
    return Decision::Open;
  }
};
} // namespace appswitch

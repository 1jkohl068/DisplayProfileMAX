#pragma once
#include "profiles.h"
#include <map>
#include <functional>

inline bool validHome(const vector<Screen>& screens){
 if(screens.empty()||screens.size()>16)return false;
 set<S> ids;
 int primary=0;
 for(auto& d:screens){
   if(d.id.empty()||!ids.insert(d.id).second||d.width<=0||d.height<=0||!d.den||d.source<0||d.source>65535)return false;
   if(!d.x&&!d.y)++primary;
 }
 return primary==1;
}
// Assign distinct adapter sources even if an inactive target lists a source
// that is currently driving a different screen.
using Source = pair<unsigned long long, unsigned>;
vector<int> assignSources(const vector<vector<Source>> &options) {
  map<Source, int> used;
  vector<int> picks(options.size(), -1);
  set<Source> visited;
  function<bool(int)> place = [&](int i) {
    for (int j = 0; j < (int)options[i].size(); ++j) {
      auto source = options[i][j];
      if (!visited.insert(source).second)
        continue;
      if (!used.count(source) || place(used[source])) {
        used[source] = i;
        picks[i] = j;
        return true;
      }
    }
    return false;
  };
  for (int i = (int)options.size() - 1; i >= 0; --i) {
    visited.clear();
    if (!place(i))
      return {};
  }
  return picks;
}
// Translate the origin only. Never pack screens or invent new positions.
bool arrange(vector<Screen>& screens,const S&primary){
  if(screens.empty()||screens.size()>16)return false;
  auto it=find_if(screens.begin(),screens.end(),[&](auto&d){return d.id==primary;});
  if(it==screens.end())return false;
  rotate(screens.begin(),it,it+1);
  int x=screens[0].x,y=screens[0].y;
  for(auto&d:screens){d.x-=x;d.y-=y;}
  return true;
}
// Maintain a common origin for disconnected monitors. Windows renumbers
// coordinates when the primary changes, even when nothing physically moved.
template<class States>
bool mergePositions(States &saved,const States&live){
  long long x=0,y=0;
  for(auto &[id,d]:live)if(saved.count(id)){
    auto a=saved.at(id).desktop.position,b=d.desktop.position;
    x=(long long)a.x-b.x;y=(long long)a.y-b.y;break;
  }
  for(auto &[id,d]:live){
    auto pos=d.desktop.position;
    if(abs(x+pos.x)>131072||abs(y+pos.y)>131072)return false;
    auto&copy=saved[id];copy=d;
    copy.desktop.position.x+=x;copy.desktop.position.y+=y;
  }
  return true;
}
// Preserve the profile's primary and use local positions and the
// monitor's current local dimensions when calculating screen boundaries.
template<class States>
bool useLocalModes(vector<Screen> &v, const States &states) {
  S primary;
  for (auto &d:v) {
    if (!d.x && !d.y) {
      if (!primary.empty()) return false;
      primary=d.id;
    }
    auto i=states.find(d.id);
    if (i==states.end()) return false;
    auto &mode=i->second;
    d.x=mode.desktop.position.x;
    d.y=mode.desktop.position.y;
    d.source=mode.source;
    d.width=mode.desktop.width;
    d.height=mode.desktop.height;
    d.rotation=mode.rotation;
    d.num=mode.rate.Numerator;
    d.den=mode.rate.Denominator;
  }
  if(primary.empty()||!arrange(v,primary))return false;
  for(auto&a:v)for(auto&b:v)if(&a!=&b &&
    a.x<b.x+b.width && b.x<a.x+a.width && a.y<b.y+b.height && b.y<a.y+a.height)return false;
  return true;
}

#include <cstdint>
template<class Rate>
bool sameRate(Rate a, Rate b) {
  if (!a.Denominator || !b.Denominator)
    return a.Numerator==b.Numerator && a.Denominator==b.Denominator;
  return uint64_t(a.Numerator)*b.Denominator==uint64_t(b.Numerator)*a.Denominator;
}
template<class States>
bool preserved(const States &expected, const States &actual) {
  if (actual.empty()) return false;
  for (auto &[id,b]:actual) {
    auto i=expected.find(id);
    if (i==expected.end()) return false;
    auto &a=i->second;
    if (a.dpi!=b.dpi || a.desktop.width!=b.desktop.width ||
        a.desktop.height!=b.desktop.height || a.rotation!=b.rotation ||
        !sameRate(a.rate,b.rate) ||
        !sameRate(a.signal.targetVideoSignalInfo.vSyncFreq,
                  b.signal.targetVideoSignalInfo.vSyncFreq)) return false;
  }
  return true;
}

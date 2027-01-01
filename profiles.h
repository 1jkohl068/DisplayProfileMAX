#pragma once
#include "bindings.h"
#include <algorithm>
#include <iomanip>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
using S = wstring;
struct Screen {
  S id, label;
  int source, x, y, width, height, rotation;
  unsigned num, den;
};
// Values 1-4 are persisted by older releases. Keep old force rules scoped
// to their exact executable until the owner explicitly chooses a new mode.
enum AppAction {OpenApp=1,CloseWindowOnly=2,LegacyForce=3,OpenForeground=4,
                CloseFully=5,CloseWithFallback=6,ForceGroup=7};
inline bool forceApproved(int a){return a==LegacyForce||a==CloseWithFallback||a==ForceGroup;}
inline const wchar_t* appLabel(int a){
  static const wchar_t* names[]={L"",L"Open",L"Close window",L"Force exit (legacy)",L"Open and bring forward",
    L"Fully close application",L"Fully close, then force if needed",L"Force terminate application"};
  return a>=1&&a<=ForceGroup?names[a]:L"";
}
struct Rule {
  S file;
  int action;
};
bool clean(const S &s) {
  return s.size() <= 1024 &&
         none_of(s.begin(), s.end(), [](wchar_t c) { return c < 32; });
}
#include "options.h"
struct Profile {
  vector<Option> options;
  S name = L"Default";
  int key = 0, steam = 0;
  S audio, audioName, bt, btName;
  vector<Rule> rules;
  vector<Screen> screens;
  // Legacy profiles infer the behavior from their position in the list.
  int displayChoice=-1;
  bool restores(int index)const{
    return screens.empty()&&!any_of(options.begin(),options.end(),[](auto&o){return o.kind==ModeOverride;})&&
           (displayChoice==1||(displayChoice<0&&index==0));
  }
  bool cycles()const{return any_of(options.begin(),options.end(),[](auto&o){return o.kind==Cycle;});}
  bool empty() const {
    return displayChoice!=1 && options.empty() && !steam && audio.empty() && bt.empty() && rules.empty() &&
           screens.empty();
  }
};
using Profiles = vector<Profile>;
bool valid(const Profiles &v) {
  if (v.empty() || v.size() > 64)
    return false;
  set<S> names;
  set<int> keys;
  for (auto &p : v) {
    if (!clean(p.name) || p.name.size() > 40 ||
        p.name.find_first_not_of(L" ") == S::npos ||
        !names.insert(p.name).second)
      return false;
    if (!validChord(p.key) || (p.key && !keys.insert(p.key).second))
      return false;
    if (p.steam < 0 || p.steam > 4 || !clean(p.audio) || !clean(p.audioName) ||
        !clean(p.btName) || !clean(p.bt) || p.rules.size() > 48 ||
        p.screens.size() > 16)
      return false;
    if(p.displayChoice < -1 || p.displayChoice>1 || (p.displayChoice>=0&&!p.screens.empty()))return false;
    if(p.options.size()>256)return false;
    for(auto&o:p.options)if(!sensible(o))return false;
    set<S> ids;
    for (auto &d : p.screens)
      if (!clean(d.id) || d.id.empty() || !ids.insert(d.id).second ||
          !clean(d.label) || d.source < 0 || d.source > 65535 || d.width <= 0 ||
          d.height <= 0 || d.width > 32768 || d.height > 32768 ||
          d.x < -131072 || d.x > 131072 || d.y < -131072 || d.y > 131072 ||
          d.rotation < 1 || d.rotation > 4 || !d.den)
        return false;
    for (auto &r : p.rules) {
      S f = r.file;
      transform(f.begin(), f.end(), f.begin(), ::towlower);
      if (!clean(f) || f.size() < 7 || f.substr(1, 2) != L":\\" ||
          f.substr(f.size() - 4) != L".exe" || f.find(L'"') != S::npos ||
          r.action < 1 || r.action > ForceGroup || !ids.insert(f).second)
        return false;
    }
  }
  return true;
}
S serialize(const Profiles &v) {
  wostringstream out;
  bool explicitMode=any_of(v.begin(),v.end(),[](auto&p){return p.displayChoice>=0;});
  bool extended=explicitMode||any_of(v.begin(),v.end(),[](auto&p){return !p.options.empty();});
  out << (explicitMode?L"DisplayProfileMAX4 ":extended?L"DisplayProfileMAX3 ":L"DisplayProfileMAX2 ") << v.size() << '\n';
  for (auto &p : v) {
    out << quoted(p.name) << ' ' << p.key << ' ' << p.steam << ' '
        << quoted(p.audio) << ' ' << quoted(p.audioName) << ' ' << quoted(p.bt)
        << ' ' << quoted(p.btName) << ' ' << p.rules.size() << ' '
        << p.screens.size() << '\n';
    if(explicitMode)out<<p.displayChoice<<' ' ;
    if(extended){
      out<<p.options.size()<<'\n';
      for(auto&o:p.options){
        out<<o.kind<<' '<<quoted(o.target)<<' '<<quoted(o.label)<<' '<<quoted(o.data);
        for(int n:o.n)out<<' '<<n;
        out<<'\n';
      }
    }
    for (auto &r : p.rules)
      out << quoted(r.file) << ' ' << r.action << '\n';
    for (auto &d : p.screens)
      out << quoted(d.id) << ' ' << quoted(d.label) << ' ' << d.source << ' '
          << d.x << ' ' << d.y << ' ' << d.width << ' ' << d.height << ' '
          << d.rotation << ' ' << d.num << ' ' << d.den << '\n';
  }
  return out.str();
}
Profiles parse(const S &data,bool manual=false) {
  wistringstream in(data);
  S magic;
  int n;
  if (!(in >> magic >> n) || n<1 || n>64) return {};
  // Only the explicit import dialog can read a single older tagged export.
  // Keep strict format checks for settings, Explorer and tray reloads.
  if(manual && n==1 && magic.size()==11 &&
     all_of(magic.begin(),magic.end()-1,[](wchar_t c){
       return (c>=L'A'&&c<=L'Z')||(c>=L'a'&&c<=L'z');
     })) magic=S(L"DisplayProfileMAX")+magic.back();
  if(magic!=L"DisplayProfileMAX2" && magic!=L"DisplayProfileMAX3" && magic!=L"DisplayProfileMAX4")return {};
  Profiles v(n);
  for (auto &p : v) {
    int a, b;
    if (!(in >> quoted(p.name) >> p.key >> p.steam >> quoted(p.audio) >>
          quoted(p.audioName) >> quoted(p.bt) >> quoted(p.btName) >> a >> b) ||
        a < 0 || a > 48 || b < 0 || b > 16)
      return {};
    if(magic==L"DisplayProfileMAX4"&&!(in>>p.displayChoice))return {};
    if(magic==L"DisplayProfileMAX3"||magic==L"DisplayProfileMAX4"){
      int count;
      if(!(in>>count)||count<0||count>256)return {};
      p.options.resize(count);
      for(auto&o:p.options){
        if(!(in>>o.kind>>quoted(o.target)>>quoted(o.label)>>quoted(o.data)))return {};
        for(int &n:o.n)if(!(in>>n))return {};
      }
    }
    p.rules.resize(a);
    p.screens.resize(b);
    for (auto &r : p.rules)
      if (!(in >> quoted(r.file) >> r.action))
        return {};
    for (auto &d : p.screens)
      if (!(in >> quoted(d.id) >> quoted(d.label) >> d.source >> d.x >> d.y >>
            d.width >> d.height >> d.rotation >> d.num >> d.den))
        return {};
  }
  in >> ws;
  return in.eof() && valid(v) ? v : Profiles{};
}

inline bool uses(const Profile&p,int kind){
 switch(kind){
 case Displays:return p.displayChoice==1||!p.screens.empty();
 case Apps:return !p.rules.empty();
 case Steam:return p.steam!=0;
 case Bluetooth:return !p.bt.empty();
 case Sound:return !p.audio.empty();
 default:return any_of(p.options.begin(),p.options.end(),[&](auto&o){return o.kind==kind;});
 }
}
inline vector<int> stepsFor(const Order &order,const Profile&p,bool wallpaper=false){
 vector<int> pages{Basics};
 for(int k:order)if(abs(k)!=Delay&&abs(k)!=Condition&&(abs(k)!=Wallpaper||wallpaper)&&(k>0||uses(p,-k)))pages.push_back(abs(k));
 for(int kind:{Condition,Delay})if(find(order.begin(),order.end(),kind)!=order.end()||uses(p,kind))pages.push_back(kind);
 pages.push_back(Review);
 return pages;
}
inline S triggerConflict(const Profiles &all){
 set<pair<int,int>> keys;set<pair<S,int>> apps;
 for(auto&p:all)for(auto&o:p.options){
 if((o.kind==Schedule||o.kind==Controller)&&!keys.emplace(o.kind,o.n[0]).second)return describe(o);
 if(o.kind==Trigger||o.kind==DisplayEvent){S id=o.target;transform(id.begin(),id.end(),id.begin(),::towlower);
 if(!apps.emplace(id,o.n[0]+o.kind*2).second)return describe(o);}
 }
 return {};
}

inline bool sameDraft(Profile a,Profile b){
 auto selected=[](const Profile&p){
   set<pair<S,bool>> result;
   for(auto&d:p.screens)result.emplace(d.id,!d.x&&!d.y);
   return result;
 };
 if(selected(a)!=selected(b))return false;
 a.screens.clear();b.screens.clear();
 return serialize({a})==serialize({b});
}

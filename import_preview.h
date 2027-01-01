#pragma once
#include "profiles.h"

// The wizard receives exactly the reviewed copy, even if the file changes.
S previewImport(Profile &p) {
  S s = L"Profile    " + p.name + L"\r\nShortcut    ";
  s += shortcut(p.key);
  s += L"\r\n\r\n";
  if (p.empty()) return s + L"This profile makes no system changes.";
  if (!p.screens.empty()) {
    for (auto &d:p.screens)
      s += S(!d.x && !d.y ? L"Primary display    " : L"Enable display    ") +
           d.label + L"\r\n";
    s += L"All other displays will turn off.\r\n\r\n";
  } else if(p.restores(1))s+=L"Restore previous displays on this PC.\r\n";
  else s += L"Displays unchanged\r\n";
  if (!p.bt.empty())
    s += L"Connect Bluetooth    " + (p.btName.empty()?p.bt:p.btName) + L"\r\n";
  if (!p.audio.empty())
    s += L"Default audio output    " + (p.audioName.empty()?p.audio:p.audioName) + L"\r\n";
  if (p.steam==1) s += L"Open Steam Big Picture\r\n";
  if (p.steam==2) s += L"Exit Steam Big Picture\r\n";
  if (p.steam==3) s += L"Open Steam\r\n";
  if (p.steam==4) s += L"Close Steam\r\n";
  if (!p.rules.empty()) s += L"\r\nApplications\r\n";
  for (auto &r:p.rules) {
    if (forceApproved(r.action)) {
      r.action=2;
      s += L"Close (converted from Force exit)    ";
    } else if(r.action==CloseFully)s+=L"Fully close application    ";
    else s += r.action==4 ? L"Open and bring forward    " : r.action==1 ? L"Open    " : L"Close    ";
    s += r.file + L"\r\n";
  }
  for(auto&o:p.options){
    if(o.kind==Streaming){
      if(!o.data.empty())s+=L"Custom browser removed. Uses default browser.\r\n";
      o.label.clear();o.data.clear();
    }
    bool local=o.kind==DisplayEvent||o.kind==Chain||o.kind==Wallpaper||o.kind==Script||o.kind==Rgb||o.kind==Trigger||o.kind==Schedule||o.kind==Controller||o.kind==Cycle||o.kind==Deck;
    s+=S(local?L"Removed on import: ":L"")+describe(o)+L"\r\n";
  }
  p.options.erase(remove_if(p.options.begin(),p.options.end(),[](auto&o){
    return o.kind==DisplayEvent||o.kind==Chain||o.kind==Wallpaper||o.kind==Script||o.kind==Rgb||o.kind==Trigger||o.kind==Schedule||o.kind==Controller||o.kind==Cycle||o.kind==Deck;
  }),p.options.end());
  return s;
}

#pragma once
namespace displayMemory {
// Handle only the display target verified by the last switch. Never replay a
// profile's programs, scripts, automatic triggers or delayed actions here.
void changed(){
 auto now=current();
 auto live=observe(now);
 auto modes=remembered();
 safety::log(L"Display trigger=Windows change active="+to_wstring(now.paths.size())+
             L" detected="+to_wstring(detect().size()));
 if(!remember(modes,live))safety::log(L"External display mode cache update failed");
 if(enforced.paths.empty()||!preferences().overrideDisplays||busy||live.empty())return;
 if(matches(enforced,now)&&preserved(enforcedModes,live))return;
 if(!matches(now,current())){SetTimer(host,81,1200,nullptr);return;}
 auto target=desired(screens(enforcedModes),enforcedModes);
 if(target.paths.empty()){
   release();safety::log(L"App override suspended: missing target or route");
   notify(L"App override paused. Reconnect the displays and apply the profile again.");return;
 }
 busy=true;
 safety::log(L"Display trigger=App override");
 safety::Change change(now.paths.size(),target.paths.size());
 bool ok=!safety::submit(target,false)&&matchScale(target,enforcedModes)&&
   verifyCustom(target,enforcedModes,{},change.stable)&&!safety::submit(target)&&verified(target,enforcedModes);
 if(!ok){
   release();
   safety::problem(L"App override failed and was suspended");
   if(safety::submit(now)||!matchScale(now,live)||!verified(now,live))
     notify(L"App override failed. Use Extend all displays in the tray to recover.");
   else notify(L"App override paused. Previous Windows layout restored.");
 }else enforced=target;
 busy=false;
}
// WM_ENDSESSION is time limited. Persist the retry intent before making a
// single validated request. No waits, confirmation dialog or other actions.
void shutdown(){
 auto prefs=preferences();
 if(!prefs.shutdownDisplays||profiles.empty())return;
 release();
 if(!putText(pending(),L"restore"))safety::log(L"Cannot save shutdown retry request");
 safety::log(L"Display trigger=experimental shutdown");
 if(busy)return;
 auto& p=profiles.front();
 bool restore=p.restores(0);
 auto selected=restore?screens(saved):p.screens;
 if(selected.empty()){
   DeleteFileW(pending().c_str());
   safety::log(L"Shutdown skipped: no default screen selection or saved layout");return;
 }
 auto modes=restore?saved:remembered();
 auto target=desired(selected,modes);
 safety::log(L"Shutdown requested="+to_wstring(selected.size())+L" detected="+to_wstring(detect().size()));
 if(target.paths.empty()){safety::log(L"Shutdown layout unavailable, retry pending");return;}
 if(!safety::submit(target)&&matches(target,current())&&preserved(modes,observe(current()))){
   consumed();
   safety::log(L"Shutdown layout applied");
 }
}
void resume(){
 if(!exists(pending()))return;
 if(!preferences().shutdownDisplays){DeleteFileW(pending().c_str());return;}
 Profile p=profiles.front();
 bool restore=p.restores(0);
 p.options.clear();
 if(restore)p.screens=screens(saved);
 if(p.screens.empty()){
   DeleteFileW(pending().c_str());
   if(restore)notify(L"No saved display layout for shutdown recovery. Use Extend all displays in the tray.");
   return;
 }
 safety::log(L"Display trigger=shutdown fallback");
 busy=true;warning.clear();
 if(displays(p,restore))consumed();
 busy=false;
 notify(warning);
}
}

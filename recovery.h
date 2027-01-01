// This snapshot belongs to the tray process, never to the editor. Keep an
// independent in-memory copy so deleting or replacing a file can't redirect
// the emergency shortcut to an untrusted display layout.
Layout initial;
States initialModes;
ULONGLONG ignoreAppEdgesUntil=0;
bool resetPending=false;
bool restored=false;
S snapshotFile(){return dir+L"\\startup-displays.bin";}
bool captureStartup() {
  for(int attempt=0;attempt<6;++attempt){
    auto layout=current();
    auto states=observe(layout);
    if(!states.empty()&&states.size()==layout.paths.size()&&matches(layout,current())){
      initial=layout;initialModes=states;
      break;
    }
    Sleep(350);
  }
  if(initialModes.empty())return false;
  struct Header {DWORD format,paths,modes,devices;FILETIME time;};
  Header h{0x584D5044,DWORD(initial.paths.size()),DWORD(initial.modes.size()),DWORD(initialModes.size()),{}};
  GetSystemTimeAsFileTime(&h.time);
  string data(reinterpret_cast<const char*>(&h),sizeof(h));
  data.append(reinterpret_cast<const char*>(initial.paths.data()),initial.paths.size()*sizeof(Path));
  data.append(reinterpret_cast<const char*>(initial.modes.data()),initial.modes.size()*sizeof(Mode));
  for(auto&entry:initialModes)
    data.append(reinterpret_cast<const char*>(&entry.second),sizeof(DisplayState));
  return writeData(snapshotFile(),data.data(),DWORD(data.size()));
}
bool restoreStartup() {
  if(initialModes.empty()){
    last=L"No valid display snapshot was captured this session. Check Windows Display settings.";
    return false;
  }
  auto before=current();
  auto live=observe(before);
  auto target=initial;
  // Adapter routing can change after sleep. Never apply a path to a
  // different physical monitor just because Windows recycled its number.
  for(auto&p:target.paths) {
    auto it=initialModes.find(identity(p));
    if(it==initialModes.end() || it->second.source!=p.sourceInfo.id) {
      vector<Screen> screens;
      for(auto &[id,d]:initialModes) {
        auto pos=d.desktop.position;
        screens.push_back({id,L"",int(d.source),pos.x,pos.y,int(d.desktop.width),
            int(d.desktop.height),int(d.rotation),d.rate.Numerator,d.rate.Denominator});
      }
      target=desired(screens,initialModes);
      break;
    }
  }
  safety::Change change(before.paths.size(),target.paths.size());
  if(target.paths.empty() || safety::submit(target,false)){
    safety::problem(L"Undo layout failed");
    last=L"Could not restore previous displays. Reconnect the original monitors and try again.";
    return false;
  }
  if(matchScale(target,initialModes)&&verified(target,initialModes)&&!safety::submit(target)&&verifyCustom(target,initialModes,{},change.stable)){
    last.clear();previous=-1;restored=true;
    return true;
  }
  safety::problem(L"Undo verification failed");
  bool reverted=!before.paths.empty()&&!safety::submit(before)&&matchScale(before,live)&&verifyCustom(before,live,{},change.stable);
  last=reverted?L"Previous settings did not match. Returned to the previous layout.":
      L"Could not verify display recovery. Use Win + P or Extend all displays in the tray.";
  return false;
}
void undoSwitch();
void factoryReset() {
  displayMemory::release();
  safety::log(L"Reset all functions requested");
  if(busy){
    resetPending=true;
    if(confirm)EndDialog(confirm,0);
    return;
  }
  undoSwitch();
}

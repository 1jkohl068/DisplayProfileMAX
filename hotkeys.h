SystemKeys systemKeys=defaultKeys;
Bindings registered;
S keysFile() { return dir+L"\\shortcuts.dat"; }
bool bind(int key) {
  return RegisterHotKey(host,key,modifiers(key)|MOD_NOREPEAT,key&255)!=FALSE;
}
void hotkeys() {
  Bindings planned;
  SystemKeys saved{};
  if((readData(keysFile(),&saved,sizeof(saved))||readData(keysFile(),&saved,3*sizeof(int))) &&
     all_of(saved.begin(),saved.end(),validChord) && saved[0] &&
     !buildBindings(profiles,saved,planned)) systemKeys=saved;
  if(buildBindings(profiles,systemKeys,planned)) {
    for(auto&k:systemKeys)for(auto&p:profiles)if(p.key==k)k=0;
    buildBindings(profiles,systemKeys,planned);
  }
  if(!hasBigPicture(profiles))planned.erase(systemKeys[1]);
  S errors;
  for(auto [key,id]:planned) {
    if(bind(key)) registered[key]=id;
    else errors+=L"\n"+shortcut(key)+L"    "+(id==cycleAction?S(L"Profile cycle"):id>=65?S(systemName(id-65)):profiles[id-1].name);
  }
  if(!errors.empty()){
    last=L"Shortcut unavailable. Choose another in Shortcut Manager."+errors;
    notify(last);
  }
}
// Acquire new combinations before releasing any working binding. Registration
// failures or write failures leave both the current file and hotkeys intact.
int replaceBindings(const Profiles &next,const SystemKeys &keys,bool system,int retry=0,function<bool()> persist={}) {
  Bindings planned,old;
  int duplicate=buildBindings(next,keys,planned);
  if(duplicate)return -duplicate;
  buildBindings(profiles,systemKeys,old);
  if(!hasBigPicture(next))planned.erase(keys[1]);
  if(!hasBigPicture(profiles))old.erase(systemKeys[1]);
  vector<int> acquired;
  auto rollback=[&](){for(int k:acquired)UnregisterHotKey(host,k);};
  for(auto it=planned.begin();it!=planned.end();) {
    int k=it->first;
    if(!registered.count(k)) {
      if(!bind(k)) {
        if(old.count(k)&&k!=retry){it=planned.erase(it);continue;}
        rollback();return -k;
      }
      acquired.push_back(k);
    }
    ++it;
  }
  if(!(persist?persist():system?writeData(keysFile(),&keys,sizeof(keys)):save(settings,next))) {
    rollback();return 0;
  }
  for(auto [key,id]:registered)if(!planned.count(key))UnregisterHotKey(host,key);
  registered=planned;systemKeys=keys;
  return 1;
}

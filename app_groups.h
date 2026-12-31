#pragma once
#include "app_rules.h"
namespace appswitch {
struct Member {
  unsigned long pid, parent;
  uint64_t born;
  S file;
};
struct Product { S company, name; };
struct Group {
  S file;
  vector<Member> members;
  bool visible=false;
};
inline S folderOf(const S&path){
  return path.substr(0,path.find_last_of(L'\\')+1);
}
inline bool under(const S&file,const S&folder){
  return folder.size()>3&&file.size()>folder.size()&&equal(file.substr(0,folder.size()),folder);
}
inline bool sharedHost(const S&file){
  S name=file.substr(file.find_last_of(L'\\')+1);
  for(auto host:{L"explorer.exe",L"svchost.exe",L"rundll32.exe",L"dllhost.exe",
      L"RuntimeBroker.exe",L"ApplicationFrameHost.exe",L"conhost.exe",L"msedgewebview2.exe",
      L"java.exe",L"javaw.exe",L"python.exe",L"pythonw.exe",L"node.exe",L"dotnet.exe",
      L"powershell.exe",L"pwsh.exe",L"cmd.exe",L"wscript.exe",L"cscript.exe",
      L"DisplayProfileMAX.exe",L"DisplayProfileMAX.UI.exe",L"DisplayProfileMAXSetup.exe"})
    if(equal(name,host))return true;
  return false;
}
// Process IDs are transient. Parent links are accepted only when the parent
// existed at the child's creation. Product metadata is corroboration only.
inline bool sameInstance(const Member&a,const Member&b){
  return a.pid==b.pid&&a.born&&a.born==b.born&&equal(a.file,b.file);
}
template<class Lookup>
vector<Group> groups(const vector<Member>&members,Lookup product){
  map<unsigned long,const Member*> byPid;
  for(auto&m:members)byPid[m.pid]=&m;
  map<S,size_t,IgnoreCase> index;
  vector<Group> result;
  for(auto&m:members){
    auto root=&m;
    set<unsigned long> seen{m.pid};
    while(root->parent&&byPid.count(root->parent)&&seen.insert(root->parent).second){
      auto parent=byPid.at(root->parent);
      if(!parent->born||parent->born>root->born)break;
      if(!equal(parent->file,root->file)){
        if(sharedHost(root->file)||sharedHost(parent->file)||!under(root->file,folderOf(parent->file)))break;
        auto a=product(parent->file),b=product(root->file);
        if(a.company.empty()||a.name.empty()||!equal(a.company,b.company)||!equal(a.name,b.name))break;
      }
      root=parent;
    }
    auto it=index.emplace(root->file,result.size());
    if(it.second)result.push_back({root->file,{},false});
    result[it.first->second].members.push_back(m);
  }
  return result;
}
inline vector<Member> mainProcesses(const Group&g){
  set<unsigned long> ids;
  for(auto&m:g.members)ids.insert(m.pid);
  vector<Member> roots;
  for(auto&m:g.members)if(equal(m.file,g.file)&&!ids.count(m.parent))roots.push_back(m);
  if(roots.empty())for(auto&m:g.members)if(equal(m.file,g.file))roots.push_back(m);
  return roots;
}
}

#include "client_paths.h"
#include "safety.h"
#include "actions.h"
#include "categories.h"
#include "edit_scroll.h"
#include "import_preview.h"
#include "profiles.h"
#include "app_groups.h"
#include "installed_apps.h"
#include "placement.h"
#include "release.h"
#include <cassert>
#include <iostream>
namespace bindingTests {
Profiles profiles{Profile{}};
int host=1;
constexpr bool FALSE=false;
constexpr int MOD_NOREPEAT=0x4000;
S last,settings,dir;
set<int> held;
int blocked=0;
bool writable=true;
bool RegisterHotKey(int,int id,int mods,int vk){
  assert(chord(mods&15,vk)==id);
  return id!=blocked&&held.insert(id).second;
}
void UnregisterHotKey(int,int id){held.erase(id);}
bool readData(S,void*,size_t){return false;}
bool writeData(S,const void*,size_t){return writable;}
bool save(S,const Profiles&){return writable;}
void notify(S){}
#include "hotkeys.h"
void check(){
  assert(shortcut(defaultKeys[0])==L"Ctrl + Alt + F11");
  assert(chord(3,'Z')=='Z'&&validChord('Z')&&validChord(chord(6,'Z')));
  assert(!validChord(chord(0,'Z'))&&!validChord(chord(1,0x73)));
  assert(!validChord(chord(3,0x7b))&&!validChord(chord(3,46)));
  assert(!validChord(-1)&&!validChord(0x123456));
  profiles[0].key='1';
  hotkeys();
  auto original=held;
  assert(held.size()==2&&held.count(defaultKeys[0])&&held.count('1'));
  assert(!held.count(defaultKeys[1]));
  auto next=systemKeys;
  next[0]='1';
  assert(replaceBindings(profiles,next,true)==-'1'&&held==original);
  next[0]=blocked=chord(6,'R');
  assert(replaceBindings(profiles,next,true)==-blocked&&held==original);
  blocked=0;writable=false;
  assert(replaceBindings(profiles,next,true)==0&&held==original);
  writable=true;
  assert(replaceBindings(profiles,next,true)==1&&held.count(next[0]));
  assert(!held.count(defaultKeys[0]));
  auto updated=profiles;
  updated[0].key=next[0];
  assert(replaceBindings(updated,next,false)==-next[0]);
  updated[0].key=chord(6,'G');
  updated[0].steam=1;
  assert(replaceBindings(updated,next,false)==1);
  assert(held.count(next[1])&&held.count(updated[0].key)&&!held.count('1'));
  assert(parse(serialize(updated))[0].key==updated[0].key);
  assert(previewImport(updated[0]).find(L"Ctrl + Shift + G")!=S::npos);
}
}
void beta9(){
 Preferences pref;
 assert(pref.confirm&&pref.tray&&pref.toggle&&!pref.puck&&!pref.wall&&pref.connected.empty()&&pref.disconnected.empty());
 assert(!defaultKeys[3]&&keyboardTarget(2,2,true,true)==0);
 assert(keyboardTarget(1,2,true,true)==1&&keyboardTarget(2,2,false,true)==2&&keyboardTarget(2,2,true,false)==2);
 assert(puckReport(0x79,2)==1&&puckReport(0x79,1)==0&&puckReport(0x79,5)<0);
 assert(puckReport(0x42,0)==1&&puckReport(0x45,0)==1&&puckReport(0x7b,0)<0);
 auto order=defaultOrder();
 for(int k:{Temporary,ThemeMode,NightMode,Wallpaper,DisplayEvent,Chain,Condition})
   assert(find(order.begin(),order.end(),-k)!=order.end());
 for(int k:{Streaming,ScreenTime,Delay,Wallpaper})*find(order.begin(),order.end(),-k)=k;
 auto pages=stepsFor(order,{});assert(find(pages.begin(),pages.end(),Wallpaper)==pages.end());
 auto with=stepsFor(order,{},true);
 assert(with.size()==pages.size()+1&&with[with.size()-2]==Delay);
 for(int k:{Streaming,ScreenTime,Delay})assert(find(pages.begin(),pages.end(),k)!=pages.end());
 Profile tv;tv.name=L"TV";tv.key='Q';
 tv.options={{Streaming,L"https://www.youtube.com/",L"",L"C:\\Browser.exe",{1}},
   {Temporary,L"",L"",L"",{15}},{ScreenTime,L"",L"",L"",{0}},
   {ThemeMode,L"",L"",L"",{0}},{NightMode,L"",L"",L"",{1}},
   {Wallpaper,L"Movies",L"",L"",{1,1}},{DisplayEvent,L"ID",L"TV",L"",{1}},
   {Chain,L"Default",L"Default",L"",{}}};
 auto actions=actionList(tv);
 assert(actions.size()==7&&actions.back().kind==Chain);
 tv.options.push_back({Delay,actions.front().id,L"",L"",{10}});
 tv.options.push_back({Condition,actions.front().id,L"",L"",{4}});
 assert(valid({tv})&&!validChains({tv})&&validChains({{},tv}));
 auto copy=duplicateProfile({tv},0);
 assert(!copy.key&&!uses(copy,DisplayEvent)&&uses(copy,Streaming)&&copy.name==L"TV copy");
 assert(!triggerConflict({tv,tv}).empty());
 previewImport(copy);assert(optionOf(copy,Streaming)->data.empty()&&!uses(copy,Chain)&&!uses(copy,Wallpaper));
 removeOption(copy,Streaming);pruneRules(copy);assert(!uses(copy,Delay)&&!uses(copy,Condition));
 assert(!webAddress(L"file:///test")&&!webAddress(L"https://")&&!webAddress(L"https://a b"));
 assert(!sensible({Delay,L"id",L"",L"",{3601}})&&!sensible({Temporary,L"",L"",L"",{0}}));
 Backup b,tmp;b.profiles={{},tv};b.startup=true;b.order=order;b.prefs.puck=true;b.prefs.connected=L"TV";
 b.keys[3]=chord(6,'U');
 auto s=backupText(b);assert(parseBackup(s,tmp)&&backupText(tmp)==s);
 b.prefs.stabilize=true;b.prefs.logging=false;
 assert(parseBackup(backupText(b),tmp)&&tmp.prefs.stabilize&&!tmp.prefs.logging);
 b.prefs.dark=true;assert(parseBackup(backupText(b),tmp)&&tmp.prefs.dark);
 Option bar;bar.kind=Taskbar;bar.target=L"screen";assert(sensible(bar));bar.n[0]=1;assert(sensible(bar));bar.n[0]=2;assert(!sensible(bar));
 auto legacy=s;legacy.erase(legacy.find(L"Safety3 "),S(L"Safety3 0 0 1 0 1 ").size());
 assert(parseBackup(legacy,tmp)&&!tmp.prefs.stabilize&&tmp.prefs.logging&&tmp.prefs.connected==L"TV");
 assert(!parseBackup(s+L"oops",tmp)&&!parseBackup(s.substr(0,s.size()/2),tmp));
 auto v=b.profiles;v[0].name=L"Desk";renameChains(v,L"Default",L"Desk");assert(validChains(v));
 v[0].options.push_back({Chain,L"TV",L"",L"",{}});assert(!validChains(v));
 b.keys[3]='Q';assert(!parseBackup(backupText(b),tmp));
}
void beta96(){
 using namespace appswitch;
 const S root=L"C:\\Users\\Tester\\AppData\\Local\\Discord\\";
 const S old=root+L"app-1.0.9275\\Discord.exe";
 const S phoenix=root+L"phoenix-2.0.101652\\Discord.exe";
 const S latest=root+L"app-1.0.9999\\Discord.exe";
 assert(discordPath(old,root)&&discordPath(phoenix,root));
 assert(discordPath(root+L"Phoenix\\DISCORD.EXE",root));
 assert(!discordPath(root+L"phoenix-1.\\Discord.exe",root));
 assert(!discordPath(root+L"app-..\\Discord.exe",root));
 assert(!discordPath(root+L"app-2.1\\other\\Discord.exe",root));
 assert(!discordPath(root+L"app-2.1\\NotDiscord.exe",root));
 assert(!discordPath(L"D:\\Discord\\app-1.2\\Discord.exe",root));
 assert(!discordPath(phoenix,L""));
 Snapshot scan{true,{{11,phoenix},{12,phoenix},{13,L"D:\\Discord.exe"}},{}};
 auto live=resolveDiscord(old,root,scan);
 assert(live.file==phoenix&&!live.ambiguous);
 LaunchGuard guard;
 assert(guard.check(scan,live.file,0,[](S,S){return false;})==Decision::Running);
 scan.paths.push_back({14,latest});
 assert(resolveDiscord(old,root,scan).ambiguous);
 assert(resolveDiscord(phoenix,root,scan).file==phoenix);
 assert(resolveDiscord(L"D:\\other\\Discord.exe",root,scan).file==L"D:\\other\\Discord.exe");
 scan.paths.clear();
 assert(resolveDiscord(old,root,scan).file==old);
 S steam=L"D:\\Steam\\steam.exe";
 assert(steamClient(steam)==steam);
 assert(steamClient(L"D:\\Steam\\bin\\cef\\cef.win7x64\\steamwebhelper.exe")==steam);
 assert(steamClient(L"D:\\Steam\\steamapps\\game.exe").empty());
 assert(steamClient(L"C:\\Temp\\steamwebhelper.exe").empty());
 assert(steamWindowTitle(L"Steam")&&!steamWindowTitle(L"Friends List")&&!steamWindowTitle(L"Steam Big Picture Mode"));
 assert(!forceApproved(CloseFully)&&!forceApproved(CloseWindowOnly)&&forceApproved(CloseWithFallback));
}
void beta95(){
 using namespace safety;
 assert(protectedPid(0,10,20)&&protectedPid(10,10,20)&&protectedPid(20,10,20));
 assert(!protectedPid(30,10,20)&&!protectedPid(30,0,0));
 assert(appswitch::sharedHost(L"C:\\Windows\\EXPLORER.exe"));
 ShellWatch watch{41};
 assert(!watch.sample(0)&&!watch.sample(0)&&!watch.sample(41));
 assert(!watch.sample(0)&&!watch.sample(0)&&watch.sample(0));
 assert(watch.sample(42));
 ShellWatch absent{};
 assert(!absent.sample(0)&&!absent.sample(42));
 Stability s;
 for(int j=0;j<4;j++)assert(!s.sample(true));
 assert(!s.sample(false));
 for(int j=0;j<4;j++)assert(!s.sample(true));
 assert(s.sample(true));
 Preferences p;
 assert(!p.stabilize&&p.logging);
 p.stabilize=true;p.logging=false;
 wostringstream out;putPrefs(out,p);wistringstream input(out.str());
 Preferences round;assert(getPrefs(input,round)&&round.stabilize&&!round.logging);
 wistringstream old(L"1 1 0 1 0 0 \"\" \"\" \"\"\n");
 assert(getPrefs(old,round)&&round.steam&&!round.stabilize&&round.logging&&!round.confirm);
 wistringstream malformed(L"Safety1 2 1 1 1 1 1 1 1 \"\" \"\" \"\"");
 assert(!getPrefs(malformed,round));
}
void beta94(){
  using namespace appswitch;
  S discord=LR"(C:\Apps\Discord\Discord.exe)",medal=LR"(C:\Apps\Medal\Medal.exe)";
  vector<Member> m={{2,1,11,discord},{1,0,10,discord},{3,1,12,LR"(c:\apps\discord\Discord.exe)"},
    {4,1,13,LR"(C:\Other\Discord.exe)"},{5,0,10,medal},
    {6,5,11,LR"(C:\Apps\Medal\tools\capture.exe)"},{7,6,12,LR"(C:\Apps\Medal\tools\support.exe)"},
    {8,5,12,LR"(C:\Apps\Medal\other.exe)"},{9,5,12,LR"(C:\Apps\Medal\msedgewebview2.exe)"},
    {10,5,9,LR"(C:\Apps\Medal\stale.exe)"},{11,0,12,LR"(C:\Apps\Medal\unrelated.exe)"}};
  auto grouped=groups(m,[](const S&f){return Product{f.find(L"other.exe")==S::npos?L"Company":L"Other",L"Medal"};});
  assert(grouped.size()==7&&grouped[0].members.size()==3&&grouped[2].members.size()==3);
  assert(mainProcesses(grouped[0]).size()==1&&mainProcesses(grouped[0])[0].pid==1);
  assert(mainProcesses(grouped[2])[0].pid==5);
  assert(groups(m,[](const S&){return Product{};}).size()==9);
  assert(groups(m,[](const S&f){return Product{L"Company",f};}).size()==9);
  assert(sharedHost(L"NODE.EXE")&&sharedHost(m[8].file)&&!sharedHost(medal));
  auto replacement=m[0]; replacement.born++;
  assert(!sameInstance(replacement,m[0])&&sameInstance(m[0],m[0]));
  m[1].parent=2;m[1].born=11;
  assert(groups(m,[](const S&){return Product{};}).size()==9);
  for(int a=1;a<=7;a++){
    Profile p;p.rules={{discord,a}};
    auto q=parse(serialize({p}));assert(q.size()==1&&q[0].rules.at(0).action==a);
    previewImport(q[0]);assert(q[0].rules.at(0).action==((a==3||a==6||a==7)?2:a));
  }
}
void beta92(){
  Profile p;
  vector<Screen> desk={{L"A",L"Desktop",0,0,0,1920,1080,1,60,1},
                       {L"B",L"TV",1,1920,0,1920,1080,1,60,1}};
  assert(validHome(desk)&&!validHome({}));
  auto duplicate=desk;duplicate[1].id=desk[0].id;assert(!validHome(duplicate));
  duplicate=desk;duplicate[1].x=duplicate[1].y=0;assert(!validHome(duplicate));
  Profile manual;manual.displayChoice=0;assert(withDefaultScreens(manual,0,desk).screens.empty());
  manual.displayChoice=1;assert(withDefaultScreens(manual,1,desk).screens.size()==2);
  assert(withDefaultScreens(p,0,{}).empty());
  assert(withDefaultScreens(p,0,desk).screens.size()==2);
  assert(withDefaultScreens(p,1,desk).screens.empty());
  p.screens={desk.front()};
  assert(withDefaultScreens(p,0,desk).screens.size()==1);
  p.rules={{L"C:\\Apps\\Steam.exe",4}};
  p.options={{Wallpaper,L"C:\\Art\\project.json",L"Desktop",L"A",{0,0,1}},
             {Wallpaper,L"C:\\Art\\project.json",L"TV",L"B",{0,0,1}}};
  auto q=parse(serialize({p}));assert(q.size()==1&&q[0].rules[0].action==4);
  assert(q[0].options[1].data==L"B"&&actionList(p)[2].id!=actionList(p)[3].id);
  assert(previewImport(q[0]).find(L"bring forward")!=S::npos&&!uses(q[0],Wallpaper));
  p.rules[0].action=8;assert(!valid({p}));
  p.rules.clear();p.options[0].data.clear();assert(!valid({p}));
  using namespace releases;
  Release r;
  string digest(64,'a');
  string beta=R"({"prerelease":true,"tag_name":"v0.9.3-beta","assets":[{"name":"DisplayProfileMAXSetup.exe","digest":"sha256:)"+
      digest+R"("}],"body":"} \" { \\ "})";
  string stable=R"({"prerelease":false,"tag_name":"v1.0.0"})";
  string rc=R"({"prerelease":true,"tag_name":"v1.0.0-rc.1"})";
  string next=R"({"prerelease":true,"tag_name":"v1.0.0-rc.2"})";
  Version installed{};
  assert(parseVersion("1.0.0-rc.2",installed));
  assert(selectUpdate(R"([{"prerelease":true,"tag_name":"v1.0.0-rc.3"}])",installed,r)&&r.tag=="v1.0.0-rc.3");
  assert(parseVersion("1.0.0-rc.1",installed));
  assert(selectUpdate("["+rc+","+next+"]",installed,r)&&r.tag=="v1.0.0-rc.2");
  assert(selectUpdate("["+next+","+stable+"]",installed,r)&&r.tag=="v1.0.0");
  assert(selectUpdate("["+rc+"]",installed,r)&&r.tag.empty());
  assert(selectUpdate("["+next+"]",{1,0,0},r)&&r.tag.empty());
  for(auto bad:{"1.0.0-rc.0","1.0.0-rc.01","1.0.0-rc.","1.0.0-rc.65536","1.0.0-rc.2/"})
    assert(!parseVersion(bad,installed));
  string bridge=R"({"prerelease":true,"tag_name":"v1.0.0-rc.4"})";
  string newer=R"({"prerelease":true,"tag_name":"v0.10.0-beta"})";
  string feed="["+bridge+","+next+","+newer+","+beta+"]";
  assert(parseVersion("1.0.0-rc.3",installed)&&selectUpdate(feed,installed,r)&&r.tag=="v1.0.0-rc.4");
  assert(parseVersion("1.0.0-rc.4",installed)&&selectUpdate(feed,installed,r)&&r.tag=="v0.10.0-beta");
  assert(selectUpdate("["+bridge+","+beta+"]",installed,r)&&r.tag.empty());
  assert(selectUpdate(feed,{0,10,0},r)&&r.tag.empty());
  assert(selectUpdate("["+newer+","+stable+"]",installed,r)&&r.tag=="v1.0.0");
  string conditions=R"({"prerelease":true,"tag_name":"v0.11.0-beta"})";
  string latest="["+bridge+","+newer+","+conditions+"]";
  assert(selectUpdate(latest,{0,10,0},r)&&r.tag=="v0.11.0-beta");
  assert(selectUpdate(latest,{0,11,0},r)&&r.tag.empty());
  assert(selectUpdate(latest,{1,0,0},r)&&r.tag.empty());
  string draft=R"({"draft":true,"prerelease":true,"tag_name":"v0.9.9-beta"})";
  string future=R"({"prerelease":true,"tag_name":"v1.2.0-beta"})";
  assert(selectUpdate("["+draft+","+beta+"]",{0,9,2},r)&&r.tag=="v0.9.3-beta"&&r.digest==digest);
  assert(selectUpdate("["+beta+","+stable+"]",{0,9,2},r)&&r.tag=="v1.0.0");
  assert(selectUpdate("["+beta+","+future+"]",{1,0,0},r)&&r.tag.empty());
  assert(selectUpdate("["+beta+"]",{0,9,3},r)&&r.tag.empty());
  assert(selectUpdate("["+stable+"]",{0,9,3},r)&&r.tag=="v1.0.0");
  assert(!selectUpdate("["+beta,{0,9,2},r));
}
void testProfileCategories(){
  auto order=defaultOrder();
  assert(movableSteps(order,true).empty());
  assert((builderPages(order,{},true,true)==vector<int>{Basics,ChooseFeature,Review}));
  assert((builderPages(order,{},false,false)==vector<int>{Basics,Review}));
  for(int k:{Displays,Bluetooth,Sound,Apps,Steam,Delay})*find(order.begin(),order.end(),-k)=k;
  assert(builderPages(order,{},false,true)==stepsFor(order,{}));
  auto all=[](int){return true;};
  set<int> open;
  auto folded=groupedRows(order,true,false,open,false,all);
  assert(folded.size()==groupCount+2&&folded.front()==Basics&&folded.back()==Review);
  for(int group=0;group<groupCount;group++){
    open.insert(group);
    auto single=groupedRows(order,true,true,{group},false,all);
    assert(count(single.begin(),single.end(),-group-1)==1);
    int n=0;
    for(int k:single)if(k>Basics){assert(groupFor(k)==group);++n;}
    assert(n>0&&n<=5);
  }
  auto expanded=groupedRows(order,true,true,open,false,all);
  assert(!count(expanded.begin(),expanded.end(),Review));
  for(int k:order)assert(count(expanded.begin(),expanded.end(),abs(k))==1);
  auto search=groupedRows(order,true,true,{},true,[](int k){return k==Taskbar;});
  assert((search==vector<int>{-1-groupFor(Taskbar),Taskbar}));
  auto noWall=groupedRows(order,false,false,open,false,all);
  assert(!count(noWall.begin(),noWall.end(),Wallpaper));
  assert(!count(noWall.begin(),noWall.end(),-groupFor(Wallpaper)-1));
  auto moved=reposition(order,Apps,Displays);
  assert(validOrder(moved)&&movableSteps(moved,true).front()==Apps);
  assert(movableSteps(reposition(moved,Apps,Steam),true)[4]==Apps);
  assert(reposition(order,Apps,Taskbar)==order);
  Profile profile;Option bar;bar.kind=Taskbar;bar.target=L"desk";profile.options.push_back(bar);
  auto steps=stepsFor(moved,profile,false);
  assert(steps[1]==Apps&&steps[steps.size()-2]==Delay&&steps.back()==Review);
  assert(count(steps.begin(),steps.end(),Taskbar)==1);
}
void testSteamAndSequences(){
  auto steam=appswitch::steamClient(L"C:\\Steam\\steam.exe");
  auto helper=appswitch::steamClient(L"C:\\Steam\\bin\\cef\\steamwebhelper.exe");
  assert(steam==helper&&!steam.empty());
  assert(appswitch::requestExistingWindow(false,false,steam));
  assert(appswitch::requestExistingWindow(false,false,helper));
  assert(!appswitch::requestExistingWindow(true,false,steam));
  assert(!appswitch::requestExistingWindow(false,false,L""));
  assert(appswitch::requestExistingWindow(false,true,L""));

  PuckEdges edges;
  edges.start(100);
  assert(!edges.observe(false,100));
  assert(!edges.observe(true,300));
  assert(!edges.observe(true,3500)&&!edges.commit(true));
  assert(edges.observe(false,4000)&&edges.commit(false));
  assert(!edges.commit(false));
  assert(edges.observe(true,5100)&&edges.commit(true));
  edges.start(10000);
  assert(!edges.observe(false,11000));
  assert(edges.observe(true,13500));
  assert(!edges.observe(false,13600)&&!edges.commit(false));

  Profile a,b,c;a.name=L"Desk";b.name=L"TV";c.name=L"Movie";
  a.options={{Chain,b.name,b.name,L"",{}},{ScreenTime,L"",L"",L"",{10}},{Chain,c.name,c.name,L"",{}}};
  b.options={{Chain,c.name,c.name,L"",{}}};
  auto list=actionList(a);
  assert(list.size()==3&&list[0].kind==ScreenTime);
  assert(a.options[list[1].index].target==b.name&&a.options[list[2].index].target==c.name);
  assert(validChains({a,b,c})&&!validChains({a,b}));
  c.options={{Chain,a.name,a.name,L"",{}}};
  assert(!validChains({a,b,c}));
}
void conditionalTests(){
 namespace pr=profileRules;
 pr::Rule r{L"Default",true,{{pr::Pad,L"",L""},{pr::Between,L"",L"",1140,1380},{pr::Running,L"Steam.exe",L"Steam",0,0,true}}};
 assert(pr::validRule(r));
 for(int bits=0;bits<8;bits++){
   auto result=pr::match(r,[&](auto&t){return pr::truth(bits&(t.kind==pr::Pad?1:t.kind==pr::Between?2:4));});
   assert(result==pr::truth((bits&3)==3||(bits&4)));
 }
 assert(pr::match(r,[](auto&t){return t.kind==pr::Running?pr::No:pr::Unknown;})==pr::Unknown);
 assert(pr::match(r,[](auto&t){return t.kind==pr::Running?pr::Yes:pr::Unknown;})==pr::Yes);
 pr::Edge e;
 assert(!e.accept(pr::Yes)&&!e.accept(pr::Unknown)&&!e.accept(pr::Yes));
 assert(!e.accept(pr::No)&&!e.accept(pr::Unknown)&&e.accept(pr::Yes)&&!e.accept(pr::Yes));
 assert(pr::between(1140,1140,1380)&&!pr::between(1380,1140,1380));
 assert(pr::between(0,1320,120)&&pr::between(1439,1320,120)&&!pr::between(120,1320,120));
 pr::Gate g;
 assert(!g.poll(r,pr::Yes,100,true)); // startup baseline
 assert(!g.poll(r,pr::No,200,true));
 r.duration=2;
 assert(!g.poll(r,pr::Yes,300,true));
 assert(!g.poll(r,pr::Unknown,1800,true));
 assert(!g.poll(r,pr::Yes,2400,true));
 assert(!g.poll(r,pr::Yes,4399,true));
 assert(g.poll(r,pr::Yes,4400,true));
 assert(!g.poll(r,pr::Yes,5000,true));
 g.until=15000;
 assert(!g.poll(r,pr::No,5500,true)&&!g.poll(r,pr::Yes,6000,true));
 assert(!g.poll(r,pr::Yes,8100,true)&&!g.poll(r,pr::Yes,16000,true));
 assert(!g.poll(r,pr::No,17000,true)&&!g.poll(r,pr::Yes,18000,false));
 assert(!g.poll(r,pr::Yes,21000,true));
 pr::Gate start;start.edge.last=pr::No;
 assert(!start.poll(r,pr::Yes,100,true)&&start.poll(r,pr::Yes,2100,true));
 assert(pr::preferred(9,2,8,0)&&pr::preferred(5,0,5,1)&&!pr::preferred(3,0,4,1));
 r.restore=r.startup=r.onlyDefault=true;r.priority=9;r.cooldown=90;
 auto trial=r;trial.terms={{pr::ChargeBelow,L"",L"",101}};
 assert(!pr::validRule(trial));trial.terms[0].a=20;assert(pr::validRule(trial));
 trial.priority=11;assert(!pr::validRule(trial));
 wistringstream legacy(L"Safety4 1 \"Default\" 1 1 6 \"\" \"\" 0 0 0 0 0 1 0 1 0 1 1 1 0 0 \"\" \"\" \"\"");
 Preferences old;assert(getPrefs(legacy,old)&&old.rules.size()==1&&!old.rules[0].startup&&old.rules[0].cooldown==4);
 r.enabled=false;
 assert(pr::match(r,[](auto&){return pr::Yes;})==pr::No);
 Backup b,out;b.profiles={Profile{}};b.prefs.rules={r};
 assert(parseBackup(backupText(b),out)&&backupText(out)==backupText(b));
 // Preserve named configurations independently, even with the same target.
 auto morning=r,evening=r;morning.name=L"Morning";evening.name=L"Evening";
 morning.enabled=true;evening.enabled=false;
 Backup shared=b;shared.prefs.rules={morning,evening};
 assert(parseBackup(backupText(shared),out));
 assert(out.prefs.rules.size()==2&&out.prefs.rules[0].enabled&&!out.prefs.rules[1].enabled);
 assert(out.prefs.rules[1].name==L"Evening");
 shared.prefs.rules[1].name=L"Morning";assert(!parseBackup(backupText(shared),out));
 wistringstream prev(L"Safety5 1 \"Default\" 1 0 0 0 10 15 9 1 6 \"\" \"\" 0 0 0 0 0 1 0 1 0 1 1 1 0 0 \"\" \"\" \"\"");
 Preferences converted;assert(getPrefs(prev,converted));
 assert(pr::titleOf(converted.rules.front())==L"Default"&&converted.rules.front().priority==9);
 auto originalTerms=r.terms;
 for(int src=0;src<3;++src)for(int dst=0;dst<=3;++dst){
  auto ordered=originalTerms;pr::moveTerm(ordered,src,dst);
  assert(ordered[dst-(src<dst)].kind==originalTerms[src].kind);
  for(int i=0;i<3;++i)assert(ordered[i].either==originalTerms[i].either);
 }
 auto next=b.profiles;next[0].name=L"Desk";
 reconcileRules(b.prefs.rules,b.profiles,next,false);
 assert(b.prefs.rules.at(0).profile==L"Desk");
 assert(!parseBackup(backupText(b),out));
 next.push_back(Profile{});
 reconcileRules(b.prefs.rules,next,b.profiles,false);
 assert(b.prefs.rules.empty());
 b.prefs.rules={r};reconcileRules(b.prefs.rules,b.profiles,b.profiles,true);assert(b.prefs.rules.empty());
 r.terms.front().either=true;assert(!pr::validRule(r));
 wistringstream bad(L"1 \"Default\" 1 1 999 \"\" \"\" 0 0 0");
 assert(!pr::read(bad,b.prefs.rules));
}
int main() {
  conditionalTests();
  using installedApps::candidate;
  assert(candidate(LR"(C:\Program Files\Example\App.EXE)"));
  for(auto path:{LR"(\\server\app.exe)",LR"(C:\apps\..\app.exe)",LR"(C:\app.exe --flag)",LR"(C:\app.cmd)",LR"(C:\Windows\explorer.exe)",LR"(C:\app\Update.exe)",LR"(C:\app\unins000.exe)",LR"(C:\a.exe:app.exe)"})
    assert(!candidate(path));
  installedApps::Catalog found;
  found.emplace(LR"(C:\Apps\Game.exe)",L"Game");
  found.emplace(LR"(c:\apps\game.EXE)",L"Duplicate");
  assert(found.size()==1);
  {
  Preferences defaults;
  assert(defaults.dark&&!defaults.overrideDisplays&&!defaults.shutdownDisplays);
  defaults.overrideDisplays=defaults.shutdownDisplays=true;defaults.dark=false;
  wstringstream pref;putPrefs(pref,defaults);Preferences copy;
  assert(getPrefs(pref,copy)&&!copy.dark&&copy.overrideDisplays&&copy.shutdownDisplays);
  wistringstream oldPrefs(L"Safety2 0 0 1 0 1 1 1 0 0 \"\" \"\" \"\"");
  assert(getPrefs(oldPrefs,copy)&&!copy.dark&&!copy.overrideDisplays&&!copy.shutdownDisplays);
  Profile home;assert(home.restores(0)&&!home.restores(1));
  home.displayChoice=0;
  assert(!parse(serialize({home})).at(0).restores(0));
  home.displayChoice=1;
  assert(parse(serialize({home})).at(0).restores(1));
  home.displayChoice=3;assert(parse(serialize({home})).empty());
  }
  testSteamAndSequences();
  testProfileCategories();
  {
    Backup old,parsed;old.profiles={Profile{}};
    auto text=backupText(old);
    text.replace(text.find(L"Safety3 0 0 1 "),14,L"Safety1 ");
    auto last=text.find(L"-"+to_wstring(Taskbar)+L" DisplayProfileMAX");
    assert(last!=S::npos);
    text.erase(last,text.find(L"DisplayProfileMAX",last)-last);
    assert(parseBackup(text,parsed)&&parsed.order==defaultOrder()&&!parsed.prefs.dark);
    Profile p;Option bar;bar.kind=Taskbar;bar.target=L"one";bar.label=L"Left";
    p.options.push_back(bar);bar.target=L"two";bar.label=L"Right";bar.n[0]=1;p.options.push_back(bar);
    assert(valid({p})&&sameDraft(p,parse(serialize({p})).at(0)));
    auto actions=actionList(p);assert(actions.size()==2&&actions[0].id!=actions[1].id);
    auto pages=stepsFor(defaultOrder(),p);
    assert(find(pages.begin(),pages.end(),Taskbar)!=pages.end()&&pages[pages.size()-2]==Taskbar);
    assert(previewImport(p).find(L"Hide")!=S::npos&&previewImport(p).find(L"Show")!=S::npos);
  }
  beta94();
  beta95();
  beta96();
  // Expanded headers stay in place, including when another row collapses.
  assert(editOffset(245-147,850,378)==98);
  assert(editOffset(98-147,650,378)==0);
  assert(editOffset(245,500,378)==122);
  assert(editOffset(110,300,378)==0);
  assert(!scrollInside(-120,0,0,3,4));
  assert(scrollInside(-120,0,0,8,4));
  assert(!scrollInside(-120,5,0,8,4));
  assert(scrollInside(120,5,0,8,4));
  assert(!scrollInside(120,0,0,8,4));
  beta92();
  beta9();
  bindingTests::check();
  for(bool extended:{false,true}){
    Profile test;test.name=L"Media";
    if(extended)test.options.push_back({Cycle,L"",L"",L"",{}});
    auto saved=serialize({test});
    assert(saved.find(L"DisplayProfileMAX")==0);
    auto legacy=S(L"OldProfile")+saved.substr(S(L"DisplayProfileMAX").size());
    assert(parse(legacy).empty());
    assert(serialize(parse(legacy,true))==saved);
    assert(parse(legacy+L"invalid",true).empty());
    assert(parse(L"OldProfile9 1",true).empty());
  }
  for(int prev=0;prev<=4;prev++)for(int next=0;next<=4;next++){
    assert(steamAction(prev,next,false)==next);
    assert(steamAction(prev,next,true)==(prev==1&&next==0?2:next));
  }
  for(int action=3;action<=4;action++){
    Profile p;p.steam=action;
    auto copy=parse(serialize({p})).at(0);
    assert(copy.steam==action && sameDraft(copy,p));
    assert(previewImport(copy).find(action==3?L"Open Steam":L"Close Steam")!=S::npos);
    copy.steam=5;assert(!valid({copy}));
    copy.steam=0;assert(!sameDraft(copy,p));
  }
  Profile blank;
  assert(sameDraft(blank,blank));
  auto edit=blank;edit.name=L"Changed";
  assert(!sameDraft(blank,edit));
  edit=blank;edit.key='X';assert(!sameDraft(blank,edit));
  edit=blank;edit.rules={{L"C:\\Apps\\app.exe",1}};assert(!sameDraft(blank,edit));
  for(int step:defaultOrder()){
    auto data=featureInfo(abs(step));assert(*data.name&&*data.help);
  }

  auto order=defaultOrder();
  assert(validOrder(order) && stepsFor(order,{}).size()==2);
  for(auto &k:order)k=-abs(k);
  assert((stepsFor(order,{})==vector<int>{Basics,Review}));
  swap(order.front(),order[19]);
  order.front()=Quiet;
  order[19]=Displays;
  Profile opt;
  opt.options={{Schedule,L"",L"",L"",{660}},{Script,L"C:\\test.ps1",L"",L"",{}},{Cycle,L"",L"",L"",{}}};
  assert((stepsFor(order,opt)==vector<int>{Basics,Quiet,Script,Schedule,Cycle,Displays,Review}));
  order.front()=Displays;
  assert(!validOrder(order));
  assert(!triggerConflict({opt,opt}).empty());
  auto copy=parse(serialize({opt})).at(0);
  assert(copy.cycles()&&copy.options.size()==3);
  Bindings bindings;
  assert(buildBindings(Profiles{copy},defaultKeys,bindings)==0 && bindings.at(cycleKey)==cycleAction);
  copy.key=cycleKey;
  assert(buildBindings(Profiles{copy},defaultKeys,bindings)==cycleKey);
  previewImport(copy);
  assert(copy.options.empty());
  Profile incoming;
  incoming.name=L"Living room";
  assert(previewImport(incoming).find(L"no system changes")!=S::npos);
  incoming.key='G';
  incoming.bt=L"123";
  incoming.btName=L"Gamepad";
  incoming.audio=L"endpoint";
  incoming.audioName=L"Speakers";
  incoming.steam=1;
  incoming.screens={{L"a",L"TV",0,0,0,1920,1080,1,60,1},
                    {L"b",L"Desk",1,1920,0,1920,1080,1,60,1}};
  incoming.rules={{L"C:\\Program Files\\Test\\Game.exe",1},
                  {L"C:\\Tools\\Capture.exe",3},{L"C:\\Apps\\Chat.exe",2}};
  auto edited=incoming;
  swap(edited.screens[0],edited.screens[1]);edited.screens[0].x+=10;
  assert(sameDraft(incoming,edited));
  edited.screens[0].x=0;edited.screens[1].x=-1920;
  assert(!sameDraft(incoming,edited));
  auto testImport=parse(serialize({incoming})).at(0);
  auto prompt=previewImport(testImport);
  for (auto expected:{L"Living room",L"Ctrl + Alt + G",L"Gamepad",L"Speakers",
                      L"Open Steam Big Picture",L"Primary display    TV",
                      L"Enable display    Desk",L"All other displays will turn off",
                      L"Open    C:\\Program Files\\Test\\Game.exe",
                      L"converted from Force exit",L"Close    C:\\Apps\\Chat.exe"})
    assert(prompt.find(expected)!=S::npos);
  assert(testImport.rules[1].action==2 && incoming.rules[1].action==3);
  testImport.steam=2;
  assert(previewImport(testImport).find(L"Exit Steam Big Picture")!=S::npos);
  using appswitch::Decision;
  appswitch::LaunchGuard guard;
  appswitch::Snapshot snap;
  S file = L"C:\\Apps\\Player.exe";
  auto alias = [](const S &, const S &path) {
    return path == L"C:\\Links\\Alternate.exe";
  };
  auto state = [&](uint64_t now) {
    return guard.check(snap, file, now, alias);
  };
  assert(state(0) == Decision::Unknown);
  snap.complete = true;
  assert(state(0) == Decision::Open);
  snap.unreadable.insert(L"PLAYER.EXE");
  assert(state(0) == Decision::Unknown);
  snap.unreadable.clear();
  snap.paths = {{55, L"D:\\Other\\Player.exe"}};
  assert(state(0) == Decision::Open);
  snap.paths.emplace_back(57, L"c:\\APPS\\player.EXE");
  snap.paths.emplace_back(60, file);
  assert(state(0) == Decision::Running);
  snap.paths.pop_back();
  assert(state(0) == Decision::Running);
  snap.paths = {{58, L"C:\\Links\\Alternate.exe"}};
  assert(state(0) == Decision::Running);
  snap.paths.clear();
  guard.recent[L"c:\\Apps\\player.exe"] = 1000;
  assert(state(1100) == Decision::Pending);
  assert(state(5999) == Decision::Pending);
  assert(state(6000) == Decision::Open);
  snap.paths = {{99, file}};
  assert(state(9000) == Decision::Running);
  Profiles v(1);
  assert(valid(v) && v.front().empty() && !v.front().key);
  Profile p;
  p.name = L"Games \"A\" 🎮";
  p.key = '1';
  p.audio = L"test";
  p.bt = L"123";
  p.rules = {{L"C:\\Apps\\Example.exe", 1}};
  p.screens = {{L"id", L"Monitor", 0, 0, 0, 1920, 1080, 1, 60, 1}};
  v.push_back(p);
  auto serialized = serialize(v);
  assert(serialize(parse(serialized)) == serialized);
  assert(parse(serialize({p})).size() == 1);
  assert(parse(serialized + L"junk").empty() &&
         parse(serialized.substr(0, serialized.size() / 2)).empty());
  assert(parse(L"DisplayProfileMAX2 999999").empty());
  v[0].key = '1';
  assert(!valid(v));
  v[0].key = 0;
  v[0].name = p.name;
  assert(!valid(v));
  p.rules[0].file = L"bad.cmd";
  assert(!valid({p}));
  p.rules.clear();
  p.screens[0].den = 0;
  assert(!valid({p}));
  assert(!valid(Profiles{}));
  vector<Screen> group{{L"A", L"left", 1, -1920, 0, 1920, 1080, 1, 60, 1},
                       {L"B", L"middle", 2, 0, 0, 2560, 1440, 1, 60, 1},
                       {L"C", L"right", 3, 2560, 0, 1080, 1920, 2, 60, 1}};
  assert(arrange(group, L"B"));
  struct Rate { unsigned Numerator, Denominator; };
  struct Mode {
    unsigned dpi, source;
    struct { int width, height; struct { int x,y; } position; } desktop;
    struct { struct { Rate vSyncFreq; } targetVideoSignalInfo; } signal;
    int rotation;
    Rate rate;
  };
  map<S,Mode> local;
  for (auto &d:group)
    local[d.id]={144, (unsigned)d.source, {d.width,d.height,{d.x,d.y}},
                 {{{60000,1001}}},d.rotation,{60000,1001}};
  auto cached=local, live=local;
  live.erase(L"B");
  for(auto &entry:live) entry.second.desktop.position.x-=2560;
  assert(mergePositions(cached,live));
  assert(cached[L"A"].desktop.position.x==-1920&&cached[L"B"].desktop.position.x==0);
  auto overlap=local;
  overlap[L"A"].desktop.position.x=-1;
  auto collision=group;
  assert(!useLocalModes(collision,overlap));
  auto plan=group;
  plan[1].x=1234;
  plan[0].width=800;
  plan[2].rotation=1;
  assert(useLocalModes(plan,local));
  assert(plan.front().id==L"B" && plan.front().x==0 && plan.front().y==0);
  assert(plan[1].width==1920 && plan[2].rotation==2 && plan[2].den==1001);
  assert(arrange(plan,L"C"));
  Profile saved;
  saved.screens=plan;
  auto roundtrip=parse(serialize({saved})).at(0).screens;
  assert(useLocalModes(roundtrip,local) && roundtrip.front().id==L"C");
  assert(roundtrip.front().x==0 && roundtrip.front().y==0);
  auto actual=local;
  actual.erase(L"A");
  assert(preserved(local,actual));
  assert(!useLocalModes(plan,actual));
  auto original=actual[L"B"];
  auto &m=actual[L"B"];
  m.dpi=120; assert(!preserved(local,actual)); m=original;
  m.rotation=2; assert(!preserved(local,actual)); m=original;
  m.desktop.height=1080; assert(!preserved(local,actual)); m=original;
  m.rate={60,1}; assert(!preserved(local,actual)); m=original;
  m.signal.targetVideoSignalInfo.vSyncFreq={30,1};
  assert(!preserved(local,actual)); m=original;
  m.rate={120000,2002}; assert(preserved(local,actual));
  assert(group[0].id == L"B" && group[1].x == -1920 && group[2].x == 2560);
  group.erase(group.begin());
  assert(arrange(group, L"C"));
  assert(group[0].id == L"C" && group[0].x == 0 && group[1].x == -4480);
  group[1].x = 0;
  group[1].y = 0;
  assert(arrange(group, L"C") && group[1].x == 0);
  assert(!arrange(group, L"missing"));
  group.resize(1);
  assert(arrange(group, L"C"));
  group.clear();
  assert(!arrange(group, L"C"));
  vector<vector<Source>> options = {{{0, 1}, {0, 2}}, {{0, 1}}, {{1, 1}}};
  assert((assignSources(options) == vector<int>{1, 0, 0}));
  options[0].pop_back();
  assert(assignSources(options).empty());
  releases::Version a{}, b{};
  assert(releases::parseVersion("v0.10.1", a) &&
         releases::parseVersion("0.3.0", b) && a > b);
  for (auto bad : {"", "0.2", "v0.3.1-beta", "../1.2.3", "1.2.3/", "v1.2.3.exe",
                   "1.00000001.2"})
    assert(!releases::parseVersion(bad, a));
  releases::Release release;
  string digest(64, 'a');
  string sample =
      R"({"tag_name":"v0.4.0","assets":[{"name":"other.zip"},{"name":"DisplayProfileMAXSetup.exe","uploader":{"name":"test"},"digest":"sha256:)" +
      digest + R"("}],"body":"test \"quotes\" { }"})";
  assert(releases::metadata(sample, release) && release.digest == digest &&
         release.tag == "v0.4.0");
  assert(!releases::metadata(sample.substr(0, sample.size() - 2), release));
  sample.replace(sample.find(digest), 64, "invalid");
  assert(releases::metadata(sample, release) && release.digest.empty());
  std::cout << "Beta 0.11.0 conditions, display policies, preferences, updater bridge, Steam tray policy, controller initialization, profile sequencing, category navigation, step ordering, Discord paths, Steam helpers, shell protection, stabilization, preferences, app grouping, close modes, automation, backup, Steam transitions, drafts, feature help, shortcuts, profile import, display, app launch and update tests passed\n";
}

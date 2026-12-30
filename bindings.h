#pragma once
#include <array>
#include <map>
#include <string>
using SystemKeys = std::array<int,4>;
constexpr int resetAction=65, returnAction=66, extendAction=67, undoAction=68, cycleAction=69;
constexpr bool legacyKey(int vk) {
  return (vk>='0'&&vk<='9')||(vk>='A'&&vk<='Z');
}
// Old profiles encoded Ctrl+Alt+letter/digit as just the character.
constexpr int chord(int mods,int vk) {
  return !vk?0:mods==3 && legacyKey(vk)?vk:0x1000|(mods<<8)|vk;
}
constexpr int modifiers(int code) {return legacyKey(code)?3:(code>>8)&15;}
constexpr SystemKeys defaultKeys{chord(3,0x7a),chord(3,0x79),0};
inline bool availableKey(int vk) {
  return legacyKey(vk) || (vk>=0x70&&vk<=0x87&&vk!=0x7b) ||
         (vk>=0x60&&vk<=0x6f) || (vk>=0x21&&vk<=0x28) ||
         (vk>=0xa6&&vk<=0xb7) || (vk>=0xba&&vk<=0xc0) ||
         (vk>=0xdb&&vk<=0xdf) || vk==0xe2 || vk==8 || vk==9 || vk==13 ||
         vk==19 || vk==20 || vk==27 || vk==32 || vk==44 || vk==45 ||
         vk==46 || vk==93 || vk==144 || vk==145;
}
inline bool validChord(int code) {
  if (!code) return true;
  int vk=code&255,m=modifiers(code);
  if (code!=chord(m,vk)||!availableKey(vk)) return false;
  if (!m && !(vk>=0x70&&vk<=0x87) && !(vk>=0xa6&&vk<=0xb7)) return false;
  if (m==4 && (legacyKey(vk)||vk==32||vk==9||vk>=0xba)) return false;
  if ((vk==46&&m==3)||(vk==9&&(m==1||m==5))||(vk==0x73&&m==1)||
      (vk==27&&(m==1||m==2||m==6))||(vk=='L'&&m==8)) return false;
  return true;
}
inline std::wstring keyName(int vk) {
  if (legacyKey(vk)) return std::wstring(1,wchar_t(vk));
  if (vk>=0x70&&vk<=0x87) return L"F"+std::to_wstring(vk-0x6f);
  if (vk>=0x60&&vk<=0x69) return L"Num "+std::to_wstring(vk-0x60);
  if (vk>=0xa6&&vk<=0xb7) {
    static const wchar_t* media[]={L"Browser Back",L"Browser Forward",L"Browser Refresh",
      L"Browser Stop",L"Browser Search",L"Browser Favorites",L"Browser Home",L"Mute",
      L"Volume Down",L"Volume Up",L"Next Track",L"Previous Track",L"Stop",L"Play/Pause",
      L"Mail",L"Media",L"App 1",L"App 2"};
    return media[vk-0xa6];
  }
#ifdef _WIN32
  wchar_t buf[96]{};
  UINT scan=MapVirtualKeyW(vk,MAPVK_VK_TO_VSC_EX);
  LONG bits=((scan&255)<<16)|((scan&0xff00)==0xe000?(1<<24):0);
  if (scan && GetKeyNameTextW(bits,buf,96)) return buf;
#endif
  return L"Key "+std::to_wstring(vk);
}
inline std::wstring shortcut(int code) {
  if (!code) return L"No shortcut";
  int m=modifiers(code);
  std::wstring s;
  if (m&2) s+=L"Ctrl + ";
  if (m&1) s+=L"Alt + ";
  if (m&4) s+=L"Shift + ";
  if (m&8) s+=L"Win + ";
  return s+keyName(code&255);
}
inline const wchar_t *systemName(int slot) {
  static const wchar_t *names[]={L"Reset all functions",L"Return from Big Picture",L"Extend all displays",L"Undo last switch"};
  return names[slot];
}
constexpr int cycleKey=chord(6,0x78);
using Bindings=std::map<int,int>;
template<class Profiles>
bool hasBigPicture(const Profiles &v) {
  for (const auto &p:v) if(p.steam==1)return true;
  return false;
}
template<class Profiles>
int buildBindings(const Profiles &v,const SystemKeys &keys, Bindings &out) {
  out.clear();
  for(int i=0;i<4;++i) if(keys[i]&&!out.emplace(keys[i],resetAction+i).second) return keys[i];
  int i=0;
  for(auto&p:v) {
    ++i;
    if(p.cycles()&&!out.emplace(cycleKey,cycleAction).second&&out[cycleKey]!=cycleAction)return cycleKey;
    if(p.key&&!out.emplace(p.key,i).second)return p.key;
  }
  return 0;
}

#pragma once
#include <cstdint>
namespace safety {
inline bool protectedPid(unsigned long pid,unsigned long shell,unsigned long taskbar){
 return !pid||pid==shell||pid==taskbar;
}
struct ShellWatch {
 unsigned long initial=0;
 unsigned missing=0;
 bool sample(unsigned long now){
   if(!initial)return false;
   if(now==initial){missing=0;return false;}
   return now!=0||++missing>=3;
 }
};
struct Stability {
 int consecutive=0;
 bool sample(bool match){consecutive=match?consecutive+1:0;return consecutive>=5;}
};
}

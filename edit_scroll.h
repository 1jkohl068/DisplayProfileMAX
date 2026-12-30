#pragma once
#include <algorithm>
// All coordinates are pixels. Keep the clicked header stationary, including
// when the formerly expanded section above it collapses.
inline int editOffset(int target,int content,int viewport){
 return std::clamp(target,0,std::max(0,content-viewport));
}
inline bool scrollInside(int delta,int pos,int low,int high,unsigned pageSize){
 return delta>0?pos>low:pos<high-std::max(0,int(pageSize)-1);
}

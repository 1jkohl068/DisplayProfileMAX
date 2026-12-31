#pragma once
// Windows does not publish a general DPI setter. Only request a supported
// relative step and verify the resulting effective DPI before accepting.
bool matchScale(const Layout &target,const States &modes){
  static constexpr int percentages[]={100,125,150,175,200,225,250,300,350,400,450,500};
  for(auto&p:target.paths){
    auto it=modes.find(identity(p));if(it==modes.end())return false;
    auto&src=p.sourceInfo;
    if(src.modeInfoIdx>=target.modes.size())return false;
    auto pos=target.modes[src.modeInfoIdx].sourceMode.position;
    if(displayDpi(pos)==it->second.dpi)continue;
    int index=-1;
    for(int i=0;i<12;i++)if(percentages[i]*96==int(it->second.dpi)*100)index=i;
    if(index<0)return false;
    struct Range{DISPLAYCONFIG_DEVICE_INFO_HEADER h;int low,current,high;} range{};
    range.h={(DISPLAYCONFIG_DEVICE_INFO_TYPE)-3,sizeof(range),src.adapterId,src.id};
    if(DisplayConfigGetDeviceInfo(&range.h)||range.low>0||range.low< -11||index+range.low>range.high)return false;
    struct Scale{DISPLAYCONFIG_DEVICE_INFO_HEADER h;int offset;} scale{};
    scale.h={(DISPLAYCONFIG_DEVICE_INFO_TYPE)-4,sizeof(scale),src.adapterId,src.id};
    scale.offset=index+range.low;
    if(DisplayConfigSetDeviceInfo(&scale.h))return false;
  }
  return true;
}
bool verifyCustom(const Layout &target,const States&expected,const set<S>&changed,bool stabilize=false){
  if(!stabilize&&changed.empty())return verified(target,expected);
  safety::Stability samples;
  for(int i=0;i<(stabilize?17:7);i++){
    if(i)Sleep(stabilize?250:200);
    auto actual=current();
    if(!matches(target,actual)){samples.sample(false);continue;}
    auto live=observe(actual);
    auto check=expected;
    // The chosen desktop mode determines its new physical signal timing.
    for(auto&id:changed)if(live.count(id))check[id].signal=live[id].signal;
    bool valid=live.size()==target.paths.size()&&preserved(check,live);
    if(!stabilize&&valid)return true;
    if(stabilize&&samples.sample(valid)){
      safety::log(L"Stable display samples=5 checks="+to_wstring(i+1));return true;
    }
  }
  return false;
}

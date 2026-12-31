#pragma once
#include "profiles.h"
inline constexpr const wchar_t *categoryNames[]={
 L"Displays",L"Sound & devices",L"Apps & windows",L"Wallpaper Engine",
 L"Gaming & media",L"Windows & power",L"Automatic switching",L"Advanced"
};
inline constexpr int groupCount=sizeof(categoryNames)/sizeof(*categoryNames);
// Transient navigation page. Never serialize this as an action.
constexpr int ChooseFeature = -1000;
inline vector<int> builderPages(const Order& order,const Profile& p,bool wall,bool creating){
 auto result=stepsFor(order,p,wall);
 if(creating && result.size()==2)result.insert(result.begin()+1,ChooseFeature);
 return result;
}
inline int groupFor(int k){
 switch(k){
 case ChooseFeature:case Basics:case Review:return -1;
 case Displays:case Brightness:case Hdr:case ModeOverride:return 0;
 case Sound:case MicInput:case Volume:case Bluetooth:return 1;
 case Apps:case WindowPos:case Taskbar:return 2;
 case Wallpaper:return 3;
 case Steam:case Streaming:case Rgb:case Deck:return 4;
 case Power:case ScreenTime:case ThemeMode:case NightMode:case Quiet:return 5;
 case Trigger:case Controller:case Schedule:case DisplayEvent:case Cycle:return 6;
 default:return 7;
 }
}
// Positive IDs are actions. Negative IDs represent expandable category headers.
template<class Match>
vector<int> groupedRows(const Order& order,bool wall,bool editing,const set<int>& expanded,
                        bool searching,Match matches){
 vector<int> result;
 if(matches(Basics))result.push_back(Basics);
 for(int group=0;group<groupCount;group++){
   vector<int> children;
   for(int entry:order){
     int k=abs(entry);
     if(groupFor(k)==group&&(wall||k!=Wallpaper)&&matches(k))children.push_back(k);
   }
   if(children.empty())continue;
   result.push_back(-1-group);
   if(searching||expanded.count(group))result.insert(result.end(),children.begin(),children.end());
 }
 if(!editing&&matches(Review))result.push_back(Review);
 return result;
}
inline vector<int> movableSteps(const Order& order,bool wall){
 vector<int> result;
 for(int k:order)if(k>0&&k!=Delay&&k!=Condition&&(wall||k!=Wallpaper))result.push_back(k);
 return result;
}
inline Order reposition(Order order,int from,int to){
 auto a=find(order.begin(),order.end(),from),b=find(order.begin(),order.end(),to);
 if(a==order.end()||b==order.end())return order;
 if(a<b)rotate(a,a+1,b+1);
 if(b<a)rotate(b,a,a+1);
 return order;
}

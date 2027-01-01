#pragma once
S stepSummary(const Profile&p,int k){
 if(k==Displays&&p.restores(indexEdit))return L"Return to previous screens";
 if(!uses(p,k))return L"Not configured";
 if(k==Steam)return steam[p.steam];
 if(k==Sound)return p.audioName;
 if(k==Bluetooth)return p.btName;
 if(k==Apps){
   int opens=0;for(auto&r:p.rules)if(r.action==1||r.action==4)opens++;
   return to_wstring(opens)+L" opening, "+to_wstring(p.rules.size()-opens)+L" closing";
 }
 if(k==Displays){
   for(auto&d:p.screens)if(!d.x&&!d.y)return to_wstring(p.screens.size())+L" enabled, primary "+d.label;
 }
 int count=0;S text;
 for(auto&o:p.options)if(o.kind==k){
   if(!count++)text=describe(o).substr(wcslen(title(k))+4);
 }
 return count>1?to_wstring(count)+L" actions":text;
}

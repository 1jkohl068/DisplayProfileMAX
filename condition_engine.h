#pragma once
#include "condition_sources.h"
namespace profileRules {
Rules targets;
vector<Gate> gates;
int owner=-1;
ULONGLONG ownedGeneration=0;
bool firstLoad=true;
future<DevicesResult> pending;
bool discard=false;

void evaluate(){
 if(busy||targets.empty())return;
 bool bluetoothRequired=any_of(targets.begin(),targets.end(),needsBT);
 DevicesResult devices;
 if(pending.valid()&&pending.wait_for(chrono::seconds(0))==future_status::ready){
   try{devices=pending.get();}catch(...){devices={};}
   if(discard)devices={};
   discard=false;
 }
 if(bluetoothRequired&&!pending.valid()){
   try{pending=async(launch::async,bluetooth,true);}catch(const system_error&){}
 }
 Sample sample(targets);
 sample.bt=move(devices);
 auto now=GetTickCount64();
 int target=-1,which=-1,best=0;
 bool revert=false;
 if(ownedGeneration!=switchGeneration||!applied||!undo)owner=-1;
 for(size_t i=0;i<targets.size();i++){
   auto& rule=targets[i];
   auto state=match(rule,[&](auto&t){return sample.check(t);});
   if(owner==int(i)&&state==No)revert=true;
   bool allowed=now>=ignoreAppEdgesUntil&&(!rule.onlyDefault||!applied||active==0);
   if(gates[i].poll(rule,state,now,allowed)){
     int found=named(profiles,rule.profile);
     if(preferred(rule.priority,found,best,target)){
       target=found;best=rule.priority;which=int(i);
     }
   }
 }
 if(target<0){
   if(revert){owner=-1;undoSwitch();}
   return;
 }
 auto before=switchGeneration;
 auto cooldown=targets[which].cooldown;
 auto restore=targets[which].restore;
 activate(target,L"conditional rule");
 if(switchGeneration!=before&&applied&&undo){
   gates[which].until=GetTickCount64()+1000ULL*cooldown;
   owner=restore?which:-1;
   ownedGeneration=switchGeneration;
 }
}
void configure(){
 if(busy){SetTimer(host,118,300,nullptr);return;}
 KillTimer(host,118);
 KillTimer(host,117);
 discard=pending.valid();
 auto prior=move(targets);auto saved=move(gates);int previousOwner=owner;
 targets=preferences().rules;
 gates.assign(targets.size(),Gate{});
 owner=-1;
 // Editing one configuration must not restart unrelated cooldowns or cancel their returns.
 for(size_t i=0;i<targets.size();++i){
   for(size_t j=0;j<prior.size();++j){
     if(titleOf(prior[j])!=titleOf(targets[i])||encoded({prior[j]})!=encoded({targets[i]}))continue;
     gates[i]=saved[j];
     if(int(j)==previousOwner)owner=int(i);
     break;
   }
 }
 if(firstLoad)for(size_t i=0;i<targets.size();i++)
   if(targets[i].startup)gates[i].edge.last=No;
 firstLoad=false;
 if(any_of(targets.begin(),targets.end(),[](auto&r){return r.enabled;})){
   SetTimer(host,117,1500,nullptr);
   PostMessageW(host,WM_TIMER,117,0);
 }
}
}

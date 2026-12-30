#pragma once
#include <powrprof.h>
#include <powersetting.h>
#include <xinput.h>
Devices plans(){
  Devices result;
  for(ULONG i=0;i<256;i++){
    GUID g{};DWORD size=sizeof(g);
    if(PowerEnumerate(nullptr,nullptr,nullptr,ACCESS_SCHEME,i,(BYTE*)&g,&size))break;
    wchar_t id[64]{},name[512]{};size=sizeof(name);
    StringFromGUID2(g,id,64);
    if(!PowerReadFriendlyName(nullptr,&g,nullptr,nullptr,(BYTE*)name,&size))result.emplace_back(id,name);
  }
  return result;
}
const vector<pair<int,S>> buttons={
 {0x300,L"Both bumpers"},{0x1010,L"Start + A"},{0x2010,L"Start + B"},
 {0x4010,L"Start + X"},{0x8010,L"Start + Y"},{0x30,L"Back + Start"},
 {0x21,L"Back + Up"},{0x22,L"Back + Down"},{0x24,L"Back + Left"},{0x28,L"Back + Right"}};

constexpr UINT deckMsg=WM_APP+78;

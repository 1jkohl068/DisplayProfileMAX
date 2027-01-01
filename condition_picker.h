#pragma once
#include <shlwapi.h>
namespace profileRules {
inline constexpr const wchar_t* categories[]={L"Frequently used",L"All conditions",L"Applications",L"Gaming & controllers",L"Bluetooth",L"Displays",L"Audio",L"Time & date",L"Power",L"System"};
struct Description {int group;const wchar_t* help;};
inline constexpr Description descriptions[]={
 {2,L"Match the chosen executable, even if it runs in the background."},
 {2,L"Match when the app has no remaining process at the chosen path."},
 {7,L"Match during a specific minute of the day, using local time."},
 {7,L"Match a time range. The end is excluded. Overnight ranges are supported."},
 {4,L"Match one paired Bluetooth device, such as a headset or Xbox controller."},
 {4,L"Match when the paired device is no longer reported as connected."},
 {3,L"Any XInput gamepad, including Xbox controllers using USB, wireless or Bluetooth."},
 {3,L"Match when all XInput gamepads are disconnected."},
 {7,L"Monday through Friday, using the Windows calendar."},
 {7,L"Saturday or Sunday, using the Windows calendar."},
 {8,L"Match when Windows reports external power."},
 {8,L"Match when the computer is running on battery."},
 {5,L"Match when Windows is using this display in its current layout."},
 {5,L"Match when Windows is no longer using this display."},
 {7,L"Choose a single day of the week."},
 {2,L"Match while the selected app owns the foreground window."},
 {3,L"Match a foreground window covering a complete screen, including borderless games."},
 {9,L"Match after a number of minutes without keyboard or mouse input."},
 {8,L"Match below a chosen battery percentage on systems with a battery."},
 {5,L"Match an exact number of active displays."},
 {6,L"Match the Windows default playback device, such as speakers or headphones."},
 {6,L"Match the default input device. No audio is recorded."},
 {8,L"Match while Windows reports the battery is charging."}
};
static_assert(sizeof(descriptions)/sizeof(*descriptions)==Count);
struct Picker{
 HWND w{};
 vector<int> results;
 void explain(int i){
  SetDlgItemTextW(w,104,i>=0&&i<int(results.size())?descriptions[results[i]].help:L"No matches. Try a different keyword.");
 }
 static LRESULT CALLBACK hover(HWND c,UINT m,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR data){
  auto p=(Picker*)data;
  if(m==WM_MOUSEMOVE){
   auto hit=SendMessageW(c,LB_ITEMFROMPOINT,0,b);
   if(!HIWORD(hit))p->explain(LOWORD(hit));
   TRACKMOUSEEVENT request{sizeof(request),TME_LEAVE,c,0};TrackMouseEvent(&request);
  }
  if(m==WM_MOUSELEAVE)p->explain(SendMessageW(c,LB_GETCURSEL,0,0));
  if(m==WM_NCDESTROY)RemoveWindowSubclass(c,hover,1);
  return DefSubclassProc(c,m,a,b);
 }
 void filter(){
  wchar_t key[128]{};GetDlgItemTextW(w,101,key,128);
  int group=SendDlgItemMessageW(w,102,LB_GETCURSEL,0,0);
  results.clear();SendDlgItemMessageW(w,103,LB_RESETCONTENT,0,0);
  for(int i=0;i<Count;++i){
   auto& d=descriptions[i];
   if(*key){
    auto text=S(names[i])+L" "+categories[d.group]+L" "+d.help;
    if(!StrStrIW(text.c_str(),key))continue;
   }else if(!group){
    if(i!=Running&&i!=Connected&&i!=Pad&&i!=Between&&i!=At&&i!=ScreenOn)continue;
   }else if(group!=1&&d.group!=group)continue;
   results.push_back(i);
   SendDlgItemMessageW(w,103,LB_ADDSTRING,0,(LPARAM)names[i]);
  }
  SendDlgItemMessageW(w,103,LB_SETCURSEL,0,0);explain(0);
  EnableWindow(GetDlgItem(w,IDOK),!results.empty());
 }
 static INT_PTR CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
  if(m==WM_INITDIALOG){
   auto& p=*(Picker*)b;p.w=w;SetWindowLongPtrW(w,DWLP_USER,b);
   for(auto name:categories)SendDlgItemMessageW(w,102,LB_ADDSTRING,0,(LPARAM)name);
   SendDlgItemMessageW(w,102,LB_SETCURSEL,0,0);
   SendDlgItemMessageW(w,101,EM_SETCUEBANNER,TRUE,(LPARAM)L"Search all conditions...");
   SetWindowSubclass(GetDlgItem(w,103),hover,1,b);
   appearance::dialog(w);p.filter();return TRUE;
  }
  auto p=(Picker*)GetWindowLongPtrW(w,DWLP_USER);
  if(!p)return FALSE;
  if(m==WM_CLOSE){EndDialog(w,0);return TRUE;}
  if(m!=WM_COMMAND)return FALSE;
  int id=LOWORD(a),code=HIWORD(a);
  int pos=SendDlgItemMessageW(w,103,LB_GETCURSEL,0,0);
  if(id==IDCANCEL)EndDialog(w,0);
  else if(id==101&&code==EN_CHANGE){
   if(GetWindowTextLengthW(GetDlgItem(w,101)))SendDlgItemMessageW(w,102,LB_SETCURSEL,1,0);
   p->filter();
  }else if(id==102&&code==LBN_SELCHANGE){SetDlgItemTextW(w,101,L"");p->filter();}
  else if(id==103&&code==LBN_SELCHANGE)p->explain(pos);
  else if((id==IDOK||(id==103&&code==LBN_DBLCLK))&&pos>=0&&pos<int(p->results.size()))EndDialog(w,p->results[pos]+1);
  return TRUE;
 }
 static int choose(HWND parent){
  Picker p;return int(DialogBoxParamW(app,MAKEINTRESOURCEW(34),parent,proc,(LPARAM)&p))-1;
 }
};
}

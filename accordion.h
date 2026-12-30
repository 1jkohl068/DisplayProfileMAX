#pragma once
#include "edit_scroll.h"
bool hideUnused=false;
int offset=0,total=0,anchor=0,anchorTop=0;
void rememberHeader(int k){
 anchor=k;
 RECT r{};GetWindowRect(GetDlgItem(pane,300+k),&r);
 MapWindowPoints(nullptr,pane,(POINT*)&r,2);
 anchorTop=r.top;
}
constexpr int viewHeight=378, rowHeight=49;
S stepSummary(const Profile&p,int k){
 if(!uses(p,k))return k==Displays&&indexEdit==0?L"Return to previous screens":L"Not configured";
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
bool changedStep(int k){
 Profile a,b;
 if(k==Displays){a.screens=draft.screens;b.screens=original.screens;}
 else if(k==Apps){a.rules=draft.rules;b.rules=original.rules;}
 else if(k==Steam)return draft.steam!=original.steam;
 else if(k==Sound)return draft.audio!=original.audio;
 else if(k==Bluetooth)return draft.bt!=original.bt;
 else{
   for(auto&o:draft.options)if(o.kind==k)a.options.push_back(o);
   for(auto&o:original.options)if(o.kind==k)b.options.push_back(o);
 }
 return !sameDraft(a,b);
}
void scrollEdit(int target){
 if(!pane)return;
 int old=offset;offset=editOffset(target,total,px(viewHeight));
 SetScrollPos(pane,SB_VERT,offset,TRUE);
 if(old==offset)return;
 for(HWND child=GetWindow(pane,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
   RECT r;GetWindowRect(child,&r);MapWindowPoints(nullptr,pane,(POINT*)&r,2);
   SetWindowPos(child,nullptr,r.left,r.top+old-offset,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
 }
 RedrawWindow(pane,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
LRESULT CALLBACK paneProc(HWND w,UINT m,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR){
 if(m==WM_COMMAND||m==WM_NOTIFY||m==WM_DRAWITEM||m==WM_CTLCOLORSTATIC||m==WM_CTLCOLORBTN)
   return SendMessageW(host,m,a,b);
 if(m==WM_VSCROLL&&!b){
   SCROLLINFO si{};si.cbSize=sizeof(si);si.fMask=SIF_TRACKPOS;GetScrollInfo(w,SB_VERT,&si);
   switch(LOWORD(a)){
     case SB_LINEUP:scrollEdit(offset-px(rowHeight));break;
     case SB_LINEDOWN:scrollEdit(offset+px(rowHeight));break;
     case SB_PAGEUP:scrollEdit(offset-px(320));break;
     case SB_PAGEDOWN:scrollEdit(offset+px(320));break;
     case SB_THUMBPOSITION:case SB_THUMBTRACK:scrollEdit(si.nTrackPos);break;
   }
   return 0;
 }
 if(m==WM_ERASEBKGND){RECT r;GetClientRect(w,&r);FillRect((HDC)a,&r,bg);return 1;}
 return DefSubclassProc(w,m,a,b);
}
void editFrame(){
 label(indexEdit?L"Profile name":L"Default profile name",28,9,285,21,2);
 label(L"Shortcut",365,9,315,21,2);
 control(30,L"EDIT",draft.name,28,33,320,32,WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL);
 send(30,EM_SETLIMITTEXT,40);
 Devices k;
 for(auto c:keys)k.emplace_back(S(1,c),shortcut(c==' '?0:c));
 bool custom=draft.key&&!legacyKey(draft.key);
 if(custom)k.emplace_back(L"custom",shortcut(draft.key));
 combo(31,365,33,325,k,custom?S(L"custom"):S(1,draft.key?draft.key:' '));
 control(94,L"BUTTON",L"Hide unused features",28,70,280,28,WS_TABSTOP|BS_AUTOCHECKBOX);
 send(94,BM_SETCHECK,hideUnused?BST_CHECKED:BST_UNCHECKED);
 label(L"\u2022  Unsaved change",509,75,185,22,0,95);
 button(20,L"Cancel",28,493,104);
 button(22,L"Save",404,493,108);button(23,L"Save and apply",524,493,166);
 pane=CreateWindowExW(WS_EX_CONTROLPARENT,L"STATIC",L"",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN|WS_VSCROLL,
    px(15),px(101),px(693),px(viewHeight),host,(HMENU)96,app,nullptr);
 SetWindowSubclass(pane,paneProc,1,0);
 // Render feature controls first, then fit the remaining rows around them.
 int y=0;
 for(int k:steps){
   if(k==Basics||k==Review||(hideUnused&&!uses(draft,k)&&page!=k))continue;
   y+=rowHeight;
   if(k==page){shiftY=y-97;break;}
 }
}
void finishEditFrame(){
 shiftY=0;
 int bottom=0;
 for(HWND child=GetWindow(pane,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
   RECT r{};GetWindowRect(child,&r);MapWindowPoints(nullptr,pane,(POINT*)&r,2);
   bottom=max(bottom,int(r.bottom));
 }
 int y=0;
 for(int k:steps){
   if(k==Basics||k==Review||(hideUnused&&!uses(draft,k)&&page!=k))continue;
   if(anchor==k)offset=px(y)-anchorTop;
   control(300+k,L"BUTTON",title(k),8,y,656,rowHeight-3,WS_TABSTOP|BS_OWNERDRAW);
   y+=rowHeight;
   if(k==page)y=max(y,MulDiv(bottom,96,dpi)+10);
 }
 if(!y)label(L"No configured features. Uncheck Hide unused features to add one.",24,30,620,50);
 total=px(y);SCROLLINFO si{};si.cbSize=sizeof(si);si.fMask=SIF_RANGE|SIF_PAGE;
 si.nMax=max(0,total-1);si.nPage=px(viewHeight);SetScrollInfo(pane,SB_VERT,&si,TRUE);
 anchor=0;
}
bool editWheel(const MSG&msg){
 if(!pane||!IsWindowEnabled(host)||msg.message!=WM_MOUSEWHEEL)return false;
 HWND under=WindowFromPoint(msg.pt);
 if(under!=host&&!IsChild(host,under))return false;
 int delta=GET_WHEEL_DELTA_WPARAM(msg.wParam);
 for(HWND child=under;child&&child!=pane&&child!=host;child=GetParent(child)){
   wchar_t cls[48]{};GetClassNameW(child,cls,48);
   if(!_wcsicmp(cls,L"ComboBox")&&SendMessageW(child,CB_GETDROPPEDSTATE,0,0))return false;
   if(!_wcsicmp(cls,L"ListBox")||!_wcsicmp(cls,WC_LISTVIEW)){
     SCROLLINFO si{};si.cbSize=sizeof(si);si.fMask=SIF_ALL;
     if(GetScrollInfo(child,SB_VERT,&si)&&scrollInside(delta,si.nPos,si.nMin,si.nMax,si.nPage)){
       SendMessageW(child,WM_MOUSEWHEEL,msg.wParam,msg.lParam);return true;
     }
   }
 }
 scrollEdit(offset-MulDiv(delta,px(72),WHEEL_DELTA));return true;
}
void revealFocus(){
 HWND f=GetFocus();
 if(!pane||!f||!IsChild(pane,f))return;
 RECT r;GetWindowRect(f,&r);MapWindowPoints(nullptr,pane,(POINT*)&r,2);
 if(r.top<0)scrollEdit(offset+r.top);
 else if(r.bottom>px(viewHeight))scrollEdit(offset+r.bottom-px(viewHeight));
}

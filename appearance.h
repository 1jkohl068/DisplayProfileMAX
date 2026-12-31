#include <memory>
#pragma once
#include <commctrl.h>
#include <uxtheme.h>
#include <dwmapi.h>
namespace appearance {
inline bool dark=false;
constexpr COLORREF surface=RGB(31,32,35),field=RGB(47,49,53),text=RGB(238,239,241);
HBRUSH brush(bool input=false){
 static HBRUSH panel=CreateSolidBrush(surface),entry=CreateSolidBrush(field);
 return input?entry:panel;
}
void caption(HWND w){
 BOOL on=dark;
 DwmSetWindowAttribute(w,20,&on,sizeof(on));
}
BOOL CALLBACK child(HWND w,LPARAM){
 wchar_t name[64]{};GetClassNameW(w,name,64);
 if(!_wcsicmp(name,WC_LISTVIEWW)){
   ListView_SetBkColor(w,surface);ListView_SetTextBkColor(w,surface);ListView_SetTextColor(w,text);
 }
 if(!_wcsicmp(name,L"Button")||!_wcsicmp(name,L"Static"))
   SetWindowTheme(w,L"",L"");
 else SetWindowTheme(w,L"DarkMode_Explorer",nullptr);
 return TRUE;
}
LRESULT CALLBACK palette(HWND w,UINT m,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR){
 if(m==WM_NCDESTROY)RemoveWindowSubclass(w,palette,912);
 if(m>=WM_CTLCOLORMSGBOX&&m<=WM_CTLCOLORSTATIC){
   bool input=m==WM_CTLCOLOREDIT||m==WM_CTLCOLORLISTBOX;
   SetTextColor((HDC)a,text);SetBkColor((HDC)a,input?field:surface);
   return (LRESULT)brush(input);
 }
 if(m==WM_NOTIFY&&b&&((NMHDR*)b)->code==NM_CUSTOMDRAW){
   auto d=(NMCUSTOMDRAW*)b;
   wchar_t name[64]{};GetClassNameW(d->hdr.hwndFrom,name,64);
   if(!_wcsicmp(name,WC_HEADERW)){
     if(d->dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
     if(d->dwDrawStage==CDDS_ITEMPREPAINT){
       wchar_t s[160]{};HDITEMW item{};item.mask=HDI_TEXT;item.pszText=s;item.cchTextMax=160;
       Header_GetItem(d->hdr.hwndFrom,d->dwItemSpec,&item);
       RECT r=d->rc;FillRect(d->hdc,&r,brush(true));r.left+=5;
       SetTextColor(d->hdc,text);SetBkMode(d->hdc,TRANSPARENT);
       DrawTextW(d->hdc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
       return CDRF_SKIPDEFAULT;
     }
   }
 }
 if(m==WM_DRAWITEM&&b){
   auto&d=*(DRAWITEMSTRUCT*)b;
   if(d.CtlType==ODT_BUTTON&&GetPropW(d.hwndItem,L"DPMPush")){
     RECT r=d.rcItem;FillRect(d.hDC,&r,brush(true));
     FrameRect(d.hDC,&r,(HBRUSH)GetStockObject(d.itemState&ODS_SELECTED?WHITE_BRUSH:GRAY_BRUSH));
     wchar_t label[256]{};GetWindowTextW(d.hwndItem,label,256);
     SetTextColor(d.hDC,d.itemState&ODS_DISABLED?RGB(155,155,155):text);SetBkMode(d.hDC,TRANSPARENT);
     DrawTextW(d.hDC,label,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
     if(d.itemState&ODS_FOCUS){InflateRect(&r,-3,-3);DrawFocusRect(d.hDC,&r);}
     return TRUE;
   }
 }
 return DefSubclassProc(w,m,a,b);
}
void dialog(HWND w){
 if(!dark)return;
 caption(w);SetWindowSubclass(w,palette,912,0);
 EnumChildWindows(w,child,0);
 for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
   wchar_t name[64]{};GetClassNameW(c,name,64);
   if(!_wcsicmp(name,WC_LISTVIEWW))SetWindowSubclass(c,palette,912,0);
   if(_wcsicmp(name,L"Button"))continue;
   auto style=GetWindowLongPtrW(c,GWL_STYLE);
   if((style&BS_TYPEMASK)<=BS_DEFPUSHBUTTON){
     SetPropW(c,L"DPMPush",(HANDLE)1);
     SetWindowLongPtrW(c,GWL_STYLE,(style&~BS_TYPEMASK)|BS_OWNERDRAW);
   }
 }
}
INT_PTR CALLBACK prompt(HWND w,UINT m,WPARAM a,LPARAM b){
 if(m==WM_INITDIALOG){
   dialog(w);SetDlgItemTextW(w,201,(LPCWSTR)b);
   SetFocus(GetDlgItem(w,GetDlgItem(w,IDCANCEL)?IDCANCEL:IDOK));return FALSE;
 }
 if(m==WM_CLOSE){EndDialog(w,IDCANCEL);return TRUE;}
 if(m==WM_COMMAND&&(LOWORD(a)==IDOK||LOWORD(a)==IDCANCEL)){EndDialog(w,LOWORD(a));return TRUE;}
 return FALSE;
}
}

namespace appearance {
// Keep native menu navigation and accessibility. Style only our menu items.
struct MenuStyle {
 vector<unique_ptr<S>> labels;
 explicit MenuStyle(HMENU menu){if(dark)apply(menu);}
 void apply(HMENU menu){
   MENUINFO info{sizeof(info)};info.fMask=MIM_BACKGROUND;info.hbrBack=brush();
   SetMenuInfo(menu,&info);
   for(int i=0;i<GetMenuItemCount(menu);i++){
     MENUITEMINFOW item{sizeof(item)};item.fMask=MIIM_FTYPE|MIIM_SUBMENU;
     if(!GetMenuItemInfoW(menu,i,TRUE,&item))continue;
     if(item.hSubMenu)apply(item.hSubMenu);
     if(item.fType&MFT_SEPARATOR)continue;
     wchar_t title[512]{};
     if(!GetMenuStringW(menu,i,title,512,MF_BYPOSITION))continue;
     labels.push_back(make_unique<S>(title));
     item.fMask=MIIM_FTYPE|MIIM_DATA;item.fType|=MFT_OWNERDRAW;
     item.dwItemData=(ULONG_PTR)labels.back().get();
     SetMenuItemInfoW(menu,i,TRUE,&item);
   }
 }
};
inline bool menuEvent(UINT m,LPARAM b){
 if(!b)return false;
 if(m==WM_MEASUREITEM){
   auto&d=*(MEASUREITEMSTRUCT*)b;if(d.CtlType!=ODT_MENU)return false;
   d.itemHeight=MulDiv(31,GetDpiForSystem(),96);d.itemWidth=MulDiv(325,GetDpiForSystem(),96);
   return true;
 }
 if(m!=WM_DRAWITEM)return false;
 auto&d=*(DRAWITEMSTRUCT*)b;if(d.CtlType!=ODT_MENU)return false;
 if(!d.itemData)return false;
 auto title=reinterpret_cast<const S*>(d.itemData)->c_str();
 RECT r=d.rcItem;FillRect(d.hDC,&r,brush(d.itemState&ODS_SELECTED));
 SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,d.itemState&ODS_DISABLED?RGB(144,144,144):text);
 r.left+=6;
 if(d.itemState&ODS_CHECKED)DrawTextW(d.hDC,L"\u2713",-1,&r,DT_SINGLELINE|DT_VCENTER);
 r.left+=21;r.right-=19;
 DrawTextW(d.hDC,title,-1,&r,DT_SINGLELINE|DT_EXPANDTABS|DT_VCENTER|DT_END_ELLIPSIS);
 return true;
}
}

#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include "icons.h"
namespace visuals {
using namespace Gdiplus;
struct Rendering {
 ULONG_PTR token=0;
 Rendering(){GdiplusStartupInput options;GdiplusStartup(&token,&options,nullptr);}
 ~Rendering(){if(token)GdiplusShutdown(token);}
};
COLORREF accent(){return appearance::dark?RGB(111,213,189):RGB(6,113,95);}
COLORREF border(){return appearance::dark?RGB(65,72,76):RGB(214,224,225);}
COLORREF hover(){return appearance::dark?RGB(52,56,60):RGB(235,240,241);}
Color rgb(COLORREF c){return Color(GetRValue(c),GetGValue(c),GetBValue(c));}
void fill(HDC dc,RECT r,COLORREF c){
 SetDCBrushColor(dc,c);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
void rounded(HDC dc,RECT r,COLORREF color,int radius=7,COLORREF outline=CLR_INVALID,bool dashed=false){
 float w=r.right-r.left-1,h=r.bottom-r.top-1;
 if(w<1||h<1)return;
 float x=r.left+.5f,y=r.top+.5f,d=min(float(px(2*radius)),min(w,h));
 Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
 GraphicsPath path;
 path.AddArc(x,y,d,d,180,90);
 path.AddArc(x+w-d,y,d,d,270,90);
 path.AddArc(x+w-d,y+h-d,d,d,0,90);
 path.AddArc(x,y+h-d,d,d,90,90);
 path.CloseFigure();
 SolidBrush brush(rgb(color));g.FillPath(&brush,&path);
 if(outline!=CLR_INVALID){
   Pen pen(rgb(outline),max(1.f,dpi/96.f));
   if(dashed)pen.SetDashStyle(DashStyleDash);
   g.DrawPath(&pen,&path);
 }
}
void text(HDC dc,S value,RECT box,COLORREF color,int font=0,UINT align=DT_LEFT){
 SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);SelectObject(dc,fonts[font]);
 DrawTextW(dc,value.c_str(),-1,&box,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
}
int measure(HDC dc,const S& value,int font){
 SelectObject(dc,fonts[font]);SIZE size{};
 GetTextExtentPoint32W(dc,value.c_str(),int(value.size()),&size);return size.cx;
}
void keycaps(HDC dc,S keys,RECT r){
 int cy=(r.top+r.bottom)/2;
 while(!keys.empty()){
   auto split=keys.rfind(L" + ");
   S k=split==S::npos?keys:keys.substr(split+3);
   int width=max(px(24),measure(dc,k,4)+px(14));
   if(r.right-width<r.left){text(dc,keys,r,muted,4,DT_RIGHT);break;}
   RECT box{r.right-width,cy-px(12),r.right,cy+px(12)};
   rounded(dc,box,side,5,border());text(dc,k,box,muted,4,DT_CENTER);
   if(split==S::npos)break;
   keys.resize(split);r.right=box.left-px(5);
 }
}
Icon featureIcon(int k){
 switch(k){
 case Basics:return Icon::edit;
 case Bluetooth:return Icon::bt;
 case Apps:case WindowPos:case Taskbar:return Icon::apps;
 case Sound:case Volume:case MicInput:return Icon::sound;
 case Wallpaper:return Icon::wall;
 case Steam:case Controller:return Icon::game;
 case Streaming:return Icon::movie;
 case Delay:case Temporary:case Schedule:case ScreenTime:return Icon::clock;
 case Displays:case Hdr:case Brightness:case ModeOverride:return Icon::monitor;
 case Power:return Icon::power;
 case Review:return Icon::check;
 default:return Icon::settings;
 }
}
bool hot(HWND w){return GetPropW(w,L"DPM.Hover")!=nullptr;}
LRESULT CALLBACK buttonProc(HWND w,UINT m,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR toggle){
 if(m==WM_MOUSEMOVE&&!hot(w)){
   TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,w,0};
   if(TrackMouseEvent(&t)){SetPropW(w,L"DPM.Hover",(HANDLE)1);InvalidateRect(w,nullptr,FALSE);}
 }
 if(m==WM_MOUSELEAVE||m==WM_NCDESTROY){
   RemovePropW(w,L"DPM.Hover");
   if(m==WM_MOUSELEAVE)InvalidateRect(w,nullptr,FALSE);
   else RemoveWindowSubclass(w,buttonProc,822);
 }
 if(toggle&&m==WM_PAINT){
   PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);RECT r;GetClientRect(w,&r);
   bool on=SendMessageW(w,BM_GETCHECK,0,0)==BST_CHECKED;
   fill(dc,r,paper);rounded(dc,r,hot(w)?side:paper,7,GetFocus()==w?accent():border());
   int cy=r.bottom/2;wchar_t label[256]{};GetWindowTextW(w,label,256);
   auto id=GetDlgCtrlID(w);
   icon(dc,id==17?Icon::power:id==543||id==544?Icon::monitor:id==545?Icon::game:id==546?Icon::wall:Icon::settings,px(14),cy,muted);
   RECT words{px(46),0,r.right-px(72),r.bottom};
   text(dc,label,words,ink);
   RECT track{r.right-px(54),cy-px(10),r.right-px(14),cy+px(10)};
   rounded(dc,track,on?teal:RGB(133,147,151),10);
   InflateRect(&track,-px(3),-px(3));int d=track.bottom-track.top;
   if(on)track.left=track.right-d;else track.right=track.left+d;
   rounded(dc,track,RGB(255,255,255),9);
   EndPaint(w,&ps);return 0;
 }
 if(toggle&&(m==WM_SETFOCUS||m==WM_KILLFOCUS||m==BM_SETCHECK))InvalidateRect(w,nullptr,FALSE);
 return DefSubclassProc(w,m,a,b);
}
}

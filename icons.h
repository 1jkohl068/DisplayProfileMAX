#pragma once
// Original line icons from the design, in a 24-unit coordinate system.
namespace visuals {
enum class Icon {profiles,key,settings,home,game,work,movie,plus,in,undo,edit,more,monitor,bt,apps,sound,wall,clock,right,down,left,check,copy,search,close,refresh,folder,help,bolt,power,list,heart};
void icon(HDC dc,Icon id,int x,int y,COLORREF color,int size=18){
 using namespace Gdiplus;
 Graphics g(dc);
 g.SetSmoothingMode(SmoothingModeAntiAlias);
 g.TranslateTransform(x,y-px(size)*0.5f);
 g.ScaleTransform(px(size)/24.f,px(size)/24.f);
 GraphicsPath path;
 PointF pt;
 auto M=[&](float x,float y){path.StartFigure();pt=PointF(x,y);};
 auto L=[&](float x,float y){path.AddLine(pt,PointF(x,y));pt=PointF(x,y);};
 auto C=[&](float a,float b,float c,float d,float x,float y){
   path.AddBezier(pt,PointF(a,b),PointF(c,d),PointF(x,y));pt=PointF(x,y);
 };
 switch(id){
 case Icon::profiles: M(3,5);L(21,5);L(21,19);L(3,19);L(3,5);path.CloseFigure();M(9,5);L(9,19);M(12,10);L(18,10);M(12,14);L(16,14);break;
 case Icon::key: M(2,5);L(22,5);L(22,19);L(2,19);L(2,5);path.CloseFigure();M(5,9);L(6,9);M(9,9);L(10,9);M(13,9);L(14,9);M(17,9);L(18,9);M(5,12);L(6,12);M(9,12);L(10,12);M(13,12);L(14,12);M(17,12);L(18,12);M(8,15);L(16,15);break;
 case Icon::settings: M(4,7);L(9,7);M(13,7);L(20,7);M(4,17);L(13,17);M(17,17);L(20,17);M(9,4);L(13,4);L(13,10);L(9,10);L(9,4);path.CloseFigure();M(13,14);L(17,14);L(17,20);L(13,20);L(13,14);path.CloseFigure();break;
 case Icon::home: M(3,11);L(12,3);L(21,11);M(5,10);L(5,20);L(10,20);L(10,14);L(14,14);L(14,20);L(19,20);L(19,10);break;
 case Icon::game: M(8,6);L(16,6);C(18.667,6.0,20.333,8.0,21.0,12.0);L(22,17);C(22.0,19.667,20.667,20.333,18.0,19.0);L(15,16);L(9,16);L(6,19);C(3.333,20.333,2.0,19.667,2.0,17.0);L(3,12);C(3.667,8.0,5.333,6.0,8.0,6.0);path.CloseFigure();M(6,11);L(10,11);M(8,9);L(8,13);M(15,12);L(15.3,12);M(17.3,10);L(17.6,10);break;
 case Icon::work: M(3,7);L(21,7);L(21,20);L(3,20);L(3,7);path.CloseFigure();M(8,7);L(8,4);L(16,4);L(16,7);M(3,11);C(9.0,14.333,15.0,14.333,21.0,11.0);M(12,12);L(12,15);break;
 case Icon::movie: M(3,5);L(21,5);L(21,19);L(3,19);L(3,5);path.CloseFigure();M(10,9);L(15,12);L(10,15);L(10,9);path.CloseFigure();break;
 case Icon::plus: M(12,4);L(12,20);M(4,12);L(20,12);break;
 case Icon::in: M(12,3);L(12,15);M(7,10);L(12,15);L(17,10);M(4,15);L(4,20);L(20,20);L(20,15);break;
 case Icon::undo: M(4,10);L(14,10);C(18.0,10.0,20.0,11.667,20.0,15.0);C(20.0,18.333,18.0,20.0,14.0,20.0);L(11,20);M(9,5);L(4,10);L(9,15);break;
 case Icon::edit: M(4,16);L(16,4);C(16.667,3.333,17.333,3.333,18.0,4.0);L(20,6);C(20.667,6.667,20.667,7.333,20.0,8.0);L(8,20);L(3,21);L(4,16);path.CloseFigure();M(14,6);L(18,10);break;
 case Icon::more: M(5,11);C(4.448,11.0,4.0,11.448,4.0,12.0);C(4.0,12.552,4.448,13.0,5.0,13.0);C(5.552,13.0,6.0,12.552,6.0,12.0);C(6.0,11.448,5.552,11.0,5.0,11.0);M(12,11);C(11.448,11.0,11.0,11.448,11.0,12.0);C(11.0,12.552,11.448,13.0,12.0,13.0);C(12.552,13.0,13.0,12.552,13.0,12.0);C(13.0,11.448,12.552,11.0,12.0,11.0);M(19,11);C(18.448,11.0,18.0,11.448,18.0,12.0);C(18.0,12.552,18.448,13.0,19.0,13.0);C(19.552,13.0,20.0,12.552,20.0,12.0);C(20.0,11.448,19.552,11.0,19.0,11.0);break;
 case Icon::monitor: M(2,4);L(22,4);L(22,17);L(2,17);L(2,4);path.CloseFigure();M(12,17);L(12,20);M(8,20);L(16,20);break;
 case Icon::bt: M(5,6);L(18,18);L(12,22);L(12,2);L(18,7);L(5,18);break;
 case Icon::apps: M(3,3);L(10,3);L(10,10);L(3,10);L(3,3);path.CloseFigure();M(14,3);L(21,3);L(21,10);L(14,10);L(14,3);path.CloseFigure();M(3,14);L(10,14);L(10,21);L(3,21);L(3,14);path.CloseFigure();M(14,14);L(21,14);L(21,21);L(14,21);L(14,14);path.CloseFigure();break;
 case Icon::sound: M(3,9);L(7,9);L(12,4);L(12,20);L(7,15);L(3,15);L(3,9);path.CloseFigure();M(16,8);C(18.667,10.667,18.667,13.333,16.0,16.0);M(19,5);C(23.667,9.667,23.667,14.333,19.0,19.0);break;
 case Icon::wall: M(3,4);L(21,4);L(21,20);L(3,20);L(3,4);path.CloseFigure();M(3,17);L(9,11);L(14,16);L(17,13);L(21,17);M(15,8);C(15.0,8.552,15.448,9.0,16.0,9.0);C(16.552,9.0,17.0,8.552,17.0,8.0);C(17.0,7.448,16.552,7.0,16.0,7.0);C(15.448,7.0,15.0,7.448,15.0,8.0);break;
 case Icon::clock: M(12,2);C(17.523,2.0,22.0,6.477,22.0,12.0);C(22.0,17.523,17.523,22.0,12.0,22.0);C(6.477,22.0,2.0,17.523,2.0,12.0);C(2.0,6.477,6.477,2.0,12.0,2.0);M(12,6);L(12,12);L(16,14);break;
 case Icon::right: M(9,6);L(15,12);L(9,18);break;
 case Icon::down: M(6,9);L(12,15);L(18,9);break;
 case Icon::left: M(15,6);L(9,12);L(15,18);break;
 case Icon::check: M(4,12);L(9,17);L(20,6);break;
 case Icon::copy: M(8,8);L(20,8);L(20,21);L(8,21);L(8,8);path.CloseFigure();M(15,5);L(15,3);L(3,3);L(3,16);L(5,16);break;
 case Icon::search: M(10,3);C(13.866,3.0,17.0,6.134,17.0,10.0);C(17.0,13.866,13.866,17.0,10.0,17.0);C(6.134,17.0,3.0,13.866,3.0,10.0);C(3.0,6.134,6.134,3.0,10.0,3.0);M(15,15);L(21,21);break;
 case Icon::close: M(6,6);L(18,18);M(18,6);L(6,18);break;
 case Icon::refresh: M(20,10);C(18.772,6.267,15.015,3.979,11.135,4.601);C(7.255,5.223,4.401,8.57,4.401,12.5);C(4.401,16.43,7.255,19.777,11.135,20.399);C(15.015,21.021,18.772,18.733,20.0,15.0);M(20,4);L(20,10);L(14,10);break;
 case Icon::folder: M(2,5);L(9,5);L(12,8);L(22,8);L(22,20);L(2,20);L(2,5);path.CloseFigure();break;
 case Icon::help: M(12,2);C(17.523,2.0,22.0,6.477,22.0,12.0);C(22.0,17.523,17.523,22.0,12.0,22.0);C(6.477,22.0,2.0,17.523,2.0,12.0);C(2.0,6.477,6.477,2.0,12.0,2.0);M(9,9);C(8.893,7.599,9.773,6.311,11.118,5.902);C(12.463,5.493,13.911,6.072,14.603,7.296);C(15.295,8.519,15.044,10.059,14.0,11.0);L(12,13);L(12,14);M(12,17);L(12,17.2);break;
 case Icon::bolt: M(14,2);L(4,14);L(11,14);L(10,22);L(20,10);L(13,10);L(14,2);path.CloseFigure();break;
 case Icon::power: M(12,3);L(12,12);M(7,6);C(4.348,8.123,3.326,11.689,4.451,14.895);C(5.577,18.1,8.603,20.245,12.0,20.245);C(15.397,20.245,18.423,18.1,19.549,14.895);C(20.674,11.689,19.652,8.123,17.0,6.0);break;
 case Icon::list: M(4,6);L(5,6);M(9,6);L(20,6);M(4,12);L(5,12);M(9,12);L(20,12);M(4,18);L(5,18);M(9,18);L(20,18);break;
 case Icon::heart: M(12,20);L(3,11);C(-1.0,4.0,8.0,1.0,12.0,7.0);C(16.0,1.0,25.0,4.0,21.0,11.0);L(12,20);path.CloseFigure();break;
 }
 Pen pen(Color(GetRValue(color),GetGValue(color),GetBValue(color)),1.75f);
 pen.SetLineJoin(LineJoinRound);
 pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
 g.DrawPath(&pen,&path);
}
}

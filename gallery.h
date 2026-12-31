#pragma once
#include <shlwapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include "wall_library.h"
namespace walls{
struct Project{S title,path,preview;};
struct Browser{
 vector<Project> all;
 vector<size_t> filtered;
 int start=0;
 Project choice;
 void scan(){
   set<fs::path> dirs;
   auto add=[&](fs::path base){
     for(auto name:{L"myprojects",L"defaultprojects",L"projects",L"backup"})dirs.insert(base/L"projects"/name);
     dirs.insert(base.parent_path().parent_path()/L"workshop"/L"content"/L"431960");
   };
   auto pref=preferences();if(!pref.engine.empty())add(fs::path(pref.engine).parent_path());
   for(auto&root:libraries())add(root/L"common"/L"wallpaper_engine");
   for(auto&[pid,path]:processes().paths)
     if(!_wcsicmp(leaf(path).c_str(),L"wallpaper64.exe")||!_wcsicmp(leaf(path).c_str(),L"wallpaper32.exe"))add(fs::path(path).parent_path());
   set<S> seen;
   for(auto&dir:dirs){
     error_code ec;
     for(fs::directory_iterator it(dir,fs::directory_options::skip_permission_denied,ec),end;!ec&&it!=end;it.increment(ec)){
       auto folder=it->path();auto project=(folder/L"project.json").lexically_normal();
       if(!it->is_directory(ec)||!exists(project.wstring())||!seen.insert(project.wstring()).second)continue;
       auto json=read(project);S name=value(json,L"title"),preview=value(json,L"preview");
       if(name.empty()||!clean(name))name=folder.filename().wstring();
       if(preview.empty()||!clean(preview)||preview.find_first_of(L"/\\:")!=S::npos||!exists((folder/preview).wstring())){
         preview.clear();
         for(auto f:{L"preview.jpg",L"preview.png",L"preview.gif",L"preview.jpeg"})if(exists((folder/f).wstring())){preview=f;break;}
       }
       all.push_back({name,project.wstring(),preview.empty()?S():(folder/preview).wstring()});
     }
   }
   sort(all.begin(),all.end(),[](auto&a,auto&b){return _wcsicmp(a.title.c_str(),b.title.c_str())<0;});
 }
 void show(HWND w){
   int count=int(filtered.size());
   EnableWindow(GetDlgItem(w,145),selected>=0&&SendDlgItemMessageW(w,141,CB_GETCURSEL,0,0)!=CB_ERR);
   S msg=all.empty()?L"No installed projects found. Check the Wallpaper Engine path in Settings > Integrations.":!count?L"No matches":
          to_wstring(start+1)+L" - "+to_wstring(min(count,start+6))+L" of "+to_wstring(count);
   SetDlgItemTextW(w,202,msg.c_str());
   EnableWindow(GetDlgItem(w,203),start>0);EnableWindow(GetDlgItem(w,204),start+6<count);
   for(int i=0;i<6;i++){
     HWND tile=GetDlgItem(w,210+i);bool valid=start+i<count;
     ShowWindow(tile,valid?SW_SHOW:SW_HIDE);
     if(valid){SetWindowTextW(tile,all[filtered[start+i]].title.c_str());InvalidateRect(tile,nullptr,TRUE);}
   }
 }
 void drawTile(DRAWITEMSTRUCT&d){
   int i=start+int(d.CtlID)-210;if(i<0||i>=int(filtered.size()))return;
   auto&item=all[filtered[i]];auto r=d.rcItem;
   visuals::fill(d.hDC,r,paper);
   visuals::rounded(d.hDC,r,side,8,selected==i?visuals::accent():visuals::border());
   int clip=SaveDC(d.hDC);
   auto region=CreateRoundRectRgn(px(2),px(2),r.right-px(1),r.bottom-px(1),px(14),px(14));
   ExtSelectClipRgn(d.hDC,region,RGN_AND);DeleteObject(region);
   int h=r.bottom-px(27);
   error_code ec;
   SetBkMode(d.hDC,TRANSPARENT);SetTextColor(d.hDC,muted);
   DrawTextW(d.hDC,L"Preview unavailable",-1,&r,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
   if(!item.preview.empty()&&fs::file_size(item.preview,ec)<=16*1024*1024&&!ec){
     Gdiplus::Image image(item.preview.c_str());
     if(image.GetLastStatus()==Gdiplus::Ok&&image.GetWidth()&&image.GetHeight()&&uint64_t(image.GetWidth())*image.GetHeight()<=16777216){
       Gdiplus::Graphics g(d.hDC);
       double scale=min(double(r.right)/image.GetWidth(),double(h)/image.GetHeight());
       int width=int(image.GetWidth()*scale),height=int(image.GetHeight()*scale);
       FillRect(d.hDC,&r,appearance::dark?appearance::brush(true):GetSysColorBrush(COLOR_WINDOW));
       g.DrawImage(&image,(int(r.right)-width)/2,(h-height)/2,width,height);
     }
   }
   RECT label=r;label.top=h;InflateRect(&label,-4,0);
   SetTextColor(d.hDC,ink);SetBkMode(d.hDC,TRANSPARENT);
   DrawTextW(d.hDC,item.title.c_str(),-1,&label,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
   RestoreDC(d.hDC,clip);
   if(selected==i){
     RECT badge{r.right-px(30),px(6),r.right-px(6),px(30)};
     visuals::rounded(d.hDC,badge,teal,12);visuals::icon(d.hDC,visuals::Icon::check,badge.left+px(4),px(18),RGB(255,255,255),16);
   }
   if(d.itemState&(ODS_FOCUS|ODS_SELECTED))DrawFocusRect(d.hDC,&r);
 }

 int selected=-1;

 void filter(){
   auto query=textOf(201);
   start=0;filtered.clear();selected=-1;
   for(size_t i=0;i<all.size();i++)if(query.empty()||StrStrIW(all[i].title.c_str(),query.c_str()))filtered.push_back(i);
   show(host);
 }
 void navigate(int id){
   if(id==201){filter();return;}
   if(id==203&&start>0)start=max(0,start-6);
   if(id==204&&start+6<int(filtered.size()))start+=6;
   if(id>=210&&id<216&&start+id-210<int(filtered.size())){
      selected=start+id-210;choice=all[filtered[selected]];
   }else selected=-1;
   show(host);
 }
 void open(){

   auto old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
   try{scan();}catch(const std::exception&){info(L"Some wallpaper projects could not be read.",host);}
   SetCursor(old);
 }
};
inline unique_ptr<Browser> gallery;
}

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
   S msg=all.empty()?L"No installed projects found. Check the Wallpaper Engine path in Options.":!count?L"No matches":
          to_wstring(start+1)+L" - "+to_wstring(min(count,start+9))+L" of "+to_wstring(count);
   SetDlgItemTextW(w,202,msg.c_str());
   EnableWindow(GetDlgItem(w,203),start>0);EnableWindow(GetDlgItem(w,204),start+9<count);
   for(int i=0;i<9;i++){
     HWND tile=GetDlgItem(w,210+i);bool valid=start+i<count;
     ShowWindow(tile,valid?SW_SHOW:SW_HIDE);
     if(valid){SetWindowTextW(tile,all[filtered[start+i]].title.c_str());InvalidateRect(tile,nullptr,TRUE);}
   }
 }
 void drawTile(DRAWITEMSTRUCT&d){
   int i=start+int(d.CtlID)-210;if(i<0||i>=int(filtered.size()))return;
   auto&item=all[filtered[i]];auto r=d.rcItem;
   FillRect(d.hDC,&r,GetSysColorBrush(COLOR_WINDOW));
   int h=r.bottom-px(27);
   if(!item.preview.empty()){
     Gdiplus::Image image(item.preview.c_str());
     if(image.GetLastStatus()==Gdiplus::Ok&&image.GetWidth()&&image.GetHeight()){
       Gdiplus::Graphics g(d.hDC);
       double scale=min(double(r.right)/image.GetWidth(),double(h)/image.GetHeight());
       int width=int(image.GetWidth()*scale),height=int(image.GetHeight()*scale);
       g.DrawImage(&image,(int(r.right)-width)/2,(h-height)/2,width,height);
     }
   }
   RECT label=r;label.top=h;InflateRect(&label,-4,0);
   SetTextColor(d.hDC,ink);SetBkMode(d.hDC,TRANSPARENT);
   DrawTextW(d.hDC,item.title.c_str(),-1,&label,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
   if(d.itemState&(ODS_FOCUS|ODS_SELECTED))DrawFocusRect(d.hDC,&r);
 }
 static INT_PTR CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
   if(m==WM_INITDIALOG){
     SetWindowLongPtrW(w,DWLP_USER,b);
     SendDlgItemMessageW(w,201,EM_SETCUEBANNER,TRUE,(LPARAM)L"Search installed wallpapers");
     SendMessageW(w,WM_COMMAND,MAKEWPARAM(201,EN_CHANGE),0);return TRUE;
   }
   auto p=(Browser*)GetWindowLongPtrW(w,DWLP_USER);if(!p)return FALSE;
   if(m==WM_DRAWITEM){p->drawTile(*(DRAWITEMSTRUCT*)b);return TRUE;}
   if(m==WM_CLOSE){EndDialog(w,0);return TRUE;}
   if(m!=WM_COMMAND)return FALSE;
   int id=LOWORD(a);
   if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
   if(id==201&&HIWORD(a)==EN_CHANGE){
     wchar_t query[200]{};GetDlgItemTextW(w,201,query,200);
     p->start=0;p->filtered.clear();
     for(size_t i=0;i<p->all.size();i++)if(!*query||StrStrIW(p->all[i].title.c_str(),query))p->filtered.push_back(i);
   }else if(id==203)p->start=max(0,p->start-9);
   else if(id==204&&p->start+9<int(p->filtered.size()))p->start+=9;
   else if(id>=210&&id<=218&&p->start+id-210<int(p->filtered.size())){
     p->choice=p->all[p->filtered[p->start+id-210]];EndDialog(w,1);return TRUE;
   }else return FALSE;
   p->show(w);return TRUE;
 }
};
Project chooseProject(){
 Browser picker;
 auto old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
 picker.scan();SetCursor(old);
 Gdiplus::GdiplusStartupInput options;ULONG_PTR token=0;
 if(Gdiplus::GdiplusStartup(&token,&options,nullptr)!=Gdiplus::Ok){info(L"Could not start the thumbnail viewer.",host);return {};}
 DialogBoxParamW(app,MAKEINTRESOURCEW(19),host,Browser::proc,(LPARAM)&picker);
 Gdiplus::GdiplusShutdown(token);
 return picker.choice;
}
}

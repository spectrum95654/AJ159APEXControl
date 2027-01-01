#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#include "Version.h"
#include "Text.h"
#include "App.h"
#include "Automation.h"
#include "Protocol.h"
#include "Settings.h"
#include "ExtraUi.h"
#include "Resource.h"
#include "DeviceManager.h"
#include "UiDialog.h"
#include "EditorPage.h"
#include "GDIWindow.hpp"
#include "GDITheme.hpp"
#include "GDIAction.hpp"
#include "GDIDropdown.hpp"
#include "GDIScrollBar.hpp"
#include "GDIList.hpp"
#include "GDIGrid.hpp"
#include "GDIDialog.hpp"
#include "GDIToast.hpp"
#include "GDILoading.hpp"
#include "GDIPopup.hpp"
#include "GDIPredator.hpp"
#include "GDIResources.hpp"
#include <thread>
#include <filesystem>
#include <windows.h>
#include <dbt.h>
#include <hidsdi.h>
#include <shellapi.h>
#include <commdlg.h>
#include <commctrl.h>
#include <vector>
#include <array>
#include <sstream>
#include <string>
#include <string_view>
#include <algorithm>
#include <cwchar>
#include <exception>
#include <utility>
namespace {
using aj159apexcontrol::widen;
constexpr int Apply=102, Rate=108, ModeBox=118, FactoryReset=IDC_FACTORY_RESET, RefreshButton=130, RateLabel=131, Credits=132, TransportLabel=135;
using aj159apexcontrol::Mode;
HWND combo=nullptr,connection=nullptr,batteryLabel=nullptr,dpiLabel=nullptr,lodLabel=nullptr;
constexpr int CompactWidth=660, ClientHeight=480;
constexpr int NavBase=150, ThemeButton=156, ProfileBox=157, PageHint=158, ScrollId=160;
using namespace gdi_engine;
using aj159apexcontrol::EditorPage;
WindowHeader header;
FloatingNotice notice;
ScrollBar pageScroll;
std::array<EditorPage,5> pages{};
HWND viewport=nullptr,profileBox=nullptr,pageHint=nullptr;

HFONT uiFont=nullptr;
bool dark=false,baseAvailable=false,refreshing=false,created=false,loading=true;
std::thread startupWorker; aj159apexcontrol::Devices startupDevices,headerDevices; std::wstring startupError;
HWND metricsWindow=nullptr,brandWindow=nullptr; bool refreshAfterStartup=false;
constexpr UINT StartupFinished=WM_APP+3,StartupPhase=WM_APP+4;
const wchar_t* startupLabel=L"Sincronizando reloj TFT…";
RECT loadingRing(HWND w){RECT r{};GetClientRect(w,&r);auto n=scale(34,window_dpi(w));const int x=(r.right-n)/2,y=(r.bottom-n)/2-scale(15,window_dpi(w));return {x,y,x+n,y+n};}
int currentPage=0;
std::optional<unsigned> observedProfile;
std::wstring settingsPath;
void layout(HWND w);
// Paleta propia: grafito + turquesa, en claro y oscuro.
gdi_engine::Theme appTheme(bool isDark){
    auto t=gdi_engine::window_theme(isDark);
    if(isDark){t.background=RGB(19,22,26);t.surface=RGB(29,34,40);t.border=RGB(50,58,67);t.accent=RGB(52,211,186);t.selected=RGB(22,62,58);}
    else{t.background=RGB(255,255,255);t.surface=RGB(245,247,249);t.border=RGB(222,228,233);t.accent=RGB(0,128,112);t.selected=RGB(222,243,239);}
    return t;
}
void updatePage(HWND w);
void invalidateMousePages();
bool tftBusy(){return aj159apexcontrol::isTftBusy(pages[4]);}
std::wstring themePath() noexcept {try{
    const DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",nullptr,0);if(!size)return {};
    std::wstring env(size,L'\0');const auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",env.data(),size);if(!n||n>=size)return {};env.resize(n);
    std::error_code ec;auto dir=std::filesystem::path(env)/L"GDIEngineApps"/L"AjazzControl";std::filesystem::create_directories(dir,ec);if(ec)return {};
    return (dir/L"settings.ini").wstring();
}catch(...){return {};}}
void themeIcon(HDC dc,RECT r,COLORREF ink,COLORREF paper,void*){draw_list_glyph(dc,dark?ListGlyph::Sun:ListGlyph::Moon,r,ink,paper);}
void infoIcon(HDC dc,RECT r,COLORREF ink,COLORREF paper,void*){draw_list_glyph(dc,ListGlyph::Info,r,ink,paper);}
constexpr const wchar_t* navNames[]={L"Botones",L"DPI",L"Parámetros",L"Macros",L"TFT"};
constexpr Glyph navGlyphs[]={Glyph::Mouse,Glyph::Gauge,Glyph::Wrench,Glyph::Report,Glyph::Monitor};
ActionPresentation navPresentation(int page){ActionPresentation a{};a.custom_glyph=navGlyphs[page];a.layout.position=ActionIconPosition::Left;a.layout.radius=8;a.layout.icon_size=16;a.layout.padding=4;a.layout.gap=6;a.selected=currentPage==page;return a;}

HDEVNOTIFY notifications=nullptr;
std::optional<Mode> active;
constexpr UINT Refresh=WM_APP+1, Startup=WM_APP+2;
Mode selectedMode(){return active.value_or(Mode::Receiver);}
void showBattery(std::optional<unsigned> value){
    const bool visible=active&&aj159apexcontrol::supportsBattery(*active);
    const auto text=value?L"Batería: "+std::to_wstring(*value)+L" %":std::wstring(L"Batería: —");
    SetWindowTextW(batteryLabel,text.c_str());
    ShowWindow(batteryLabel,visible?SW_SHOW:SW_HIDE);
}
void showDpiLod(const aj159apexcontrol::Devices& d){
    std::wstring dpi=L"DPI: —",lod=L"LOD: —";
    if(active&&d.dpi){dpi=L"DPI: "+std::to_wstring(d.dpi->x);if(d.dpi->x!=d.dpi->y)dpi+=L"/"+std::to_wstring(d.dpi->y);}
    if(active&&d.lod){constexpr const wchar_t* values[]={L"0,7 mm",L"1 mm",L"2 mm"};lod=L"LOD: "+std::wstring(values[*d.lod]);}
    SetWindowTextW(dpiLabel,dpi.c_str());SetWindowTextW(lodLabel,lod.c_str());
}
void selectRate(int hz);
LRESULT CALLBACK metricsProc(HWND h,UINT m,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
    if(m==WM_NCDESTROY){RemoveWindowSubclass(h,metricsProc,id);return DefSubclassProc(h,m,wp,lp);}
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_ERASEBKGND)return 1;
    if(m==gdi_engine_theme_changed()){InvalidateRect(h,nullptr,FALSE);return 0;}
    if(m==WM_PAINT){PaintScope ps(h);paint_frame(h,ps.dc(),[&](HDC dc){RECT b{};GetClientRect(h,&b);auto t=theme_for_window(h);auto dpi=window_dpi(h);auto px=[dpi](int n){return scale(n,dpi);};fill(dc,b,t.background);GdiOwner<HFONT> f(create_font(dpi));DrawContext c(dc,dpi,t);
        struct Metric {Glyph glyph;std::wstring text;bool battery=false;};std::array<Metric,5> ms{};unsigned n=0;
        if(headerDevices.active){auto mode=*headerDevices.active;ms[n++]={mode==Mode::Receiver?Glyph::Radio:mode==Mode::Cable?Glyph::Usb:Glyph::Bluetooth,mode==Mode::Receiver?L"2.4 GHz":mode==Mode::Cable?L"USB":L"BT"};
          if(headerDevices.battery&&aj159apexcontrol::supportsBattery(mode))ms[n++]={Glyph::Count,std::to_wstring(*headerDevices.battery)+L"%",true};
          if(headerDevices.dpi)ms[n++]={Glyph::Crosshair,std::to_wstring(headerDevices.dpi->x)+(headerDevices.dpi->x==headerDevices.dpi->y?L"":L"/"+std::to_wstring(headerDevices.dpi->y))};
          if(headerDevices.rate&&aj159apexcontrol::supportsRate(mode))ms[n++]={Glyph::Activity,std::to_wstring(*headerDevices.rate)+L" Hz"};
          if(headerDevices.lod&&*headerDevices.lod<3){constexpr const wchar_t* l[]={L"0,7 mm",L"1 mm",L"2 mm"};ms[n++]={Glyph::LiftOff,l[*headerDevices.lod]};}
        }else {c.text(b,loading?L"Detectando…":L"Sin mouse",f.get(),t.muted,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);return;}
        DcState guard(dc);if(!guard)return;SelectObject(dc,f.get());std::array<int,5> widths{};int total=0;for(unsigned i=0;i<n;++i){SIZE a{};GetTextExtentPoint32W(dc,ms[i].text.c_str(),static_cast<int>(ms[i].text.size()),&a);widths[i]=px(21)+a.cx;total+=widths[i]+(i?px(7):0);}
        int x=std::max(0,(static_cast<int>(b.right)-total)/2);for(unsigned i=0;i<n;++i){if(x+widths[i]>b.right)break;const auto cy=b.bottom/2;if(ms[i].battery)draw_predator(dc,x+px(7),cy,px(14),PredatorGlyph::ExtraBatteryLevel,t.text,t.background,*headerDevices.battery);else draw_ui_glyph(dc,x+px(7),cy,px(14),ms[i].glyph,t.text,t.background);c.text({x+px(18),0,x+widths[i],b.bottom},ms[i].text.c_str(),f.get(),t.text);x+=widths[i]+px(7);}
    });return 0;}
    return DefSubclassProc(h,m,wp,lp);
}

bool refreshDevices(HWND w,bool manualStatus=false,const aj159apexcontrol::Devices* prepared=nullptr){
    if(tftBusy()||refreshing)return true;
    refreshing=true;struct RefreshGuard{~RefreshGuard(){refreshing=false;}} guard;
    const auto previous=active;const auto previousProfile=observedProfile;
    const auto n=0;
    aj159apexcontrol::Devices devices;
    std::wstring status;
    try{
        devices=prepared?*prepared:aj159apexcontrol::detectDevices(n==0,manualStatus);
        if(n==0)active=devices.active;
        else {const auto mode=n==1?Mode::Receiver:n==2?Mode::Cable:Mode::Bluetooth;
            active=devices.count[static_cast<unsigned>(mode)]==1?std::optional<Mode>(mode):std::nullopt;}
        status=active?std::wstring(aj159apexcontrol::modeName(*active)):devices.ambiguous?L"Varias interfaces; desconecta las que no uses":L"Sin respuesta; mueve el mouse";
        status+=devices.base()?L" | Base: conectada":L" | Base: no disponible";
    }catch(const std::exception& e){active.reset();status=L"Detección: "+widen(e.what());}
    SetWindowTextW(connection,status.c_str());
    const bool updateDetails=manualStatus||previous!=active;
    if(!prepared&&active&&((n!=0&&updateDetails)||(n==0&&!manualStatus&&previous!=active))){
        try{auto summary=aj159apexcontrol::readDeviceSummary(*active);devices.battery=summary.battery;devices.rate=summary.rate;devices.lod=summary.lod;devices.dpi=summary.dpi;devices.profile=summary.profile;}
        catch(const std::exception&){devices.battery.reset();devices.rate.reset();devices.lod.reset();devices.dpi.reset();devices.profile.reset();}
    }
    if(n==0||updateDetails||!active||!aj159apexcontrol::supportsBattery(*active))showBattery(devices.battery);
    if(updateDetails||!active)showDpiLod(devices);
    const bool rate=active&&aj159apexcontrol::supportsRate(*active);
    if(previous!=active||SendMessageW(combo,CB_GETCOUNT,0,0)==0){
        std::vector<std::wstring> values;std::vector<const wchar_t*> labels;
        if(rate)for(int hz:aj159apexcontrol::Rates)if(aj159apexcontrol::supportsRate(*active,hz))values.push_back(std::to_wstring(hz));
        for(const auto& v:values)labels.push_back(v.c_str());
        replace_dropdown_items(combo,labels.data(),static_cast<int>(labels.size()),-1);
    }
    if(rate&&(updateDetails||SendMessageW(combo,CB_GETCURSEL,0,0)==CB_ERR))selectRate(devices.rate.value_or(0));
    if(!updateDetails&&active==headerDevices.active){if(!devices.dpi)devices.dpi=headerDevices.dpi;if(!devices.rate)devices.rate=headerDevices.rate;if(!devices.lod)devices.lod=headerDevices.lod;if(!devices.battery)devices.battery=headerDevices.battery;}
    headerDevices=devices;headerDevices.active=active;if(metricsWindow)InvalidateRect(metricsWindow,nullptr,FALSE);
    baseAvailable=devices.base();
    if(!active)observedProfile.reset();else if(devices.profile)observedProfile=devices.profile;
    if(previous!=active&&!devices.profile)observedProfile.reset();
    if(previous!=active||(previousProfile&&observedProfile&&previousProfile!=observedProfile))invalidateMousePages();
    if(profileBox){EnableWindow(profileBox,active&&observedProfile.has_value());SendMessageW(profileBox,CB_SETCURSEL,observedProfile?static_cast<WPARAM>(*observedProfile):static_cast<WPARAM>(-1),0);}
    for(int id:{RateLabel,Rate,Apply})EnableWindow(GetDlgItem(w,id),rate);
    if(created)updatePage(w);
    return previous==active;
}
void show(const std::wstring& s){if(s.empty())return;auto owner=GetAncestor(combo,GA_ROOT);if(!owner)return;
    const bool error=s.rfind(L"ERROR:",0)==0;
    if(error||s.size()>240){notice.close();aj159apexcontrol::uiMessage(owner,s.c_str(),L"AjazzControl",MB_OK|(error?MB_ICONERROR:MB_ICONINFORMATION));return;}
    FloatingNoticeConfig c{};c.title=L"AjazzControl";c.message=s.c_str();c.position=NoticePosition::TopRight;c.duration_ms=3500;c.auto_height=true;notice.show(owner,c);
}
void write(const std::wstring& s){HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);if(!h||h==INVALID_HANDLE_VALUE){if(!AttachConsole(ATTACH_PARENT_PROCESS))return;h=GetStdHandle(STD_OUTPUT_HANDLE);}if(!h||h==INVALID_HANDLE_VALUE)return;std::wstring line=s+L"\r\n";DWORD mode=0,n=0;if(GetConsoleMode(h,&mode)){WriteConsoleW(h,line.data(),static_cast<DWORD>(line.size()),&n,nullptr);return;}const auto b=aj159apexcontrol::utf8(line);if(!b.empty())WriteFile(h,b.data(),static_cast<DWORD>(b.size()),&n,nullptr);}
HWND control(HWND parent,LPCWSTR type,LPCWSTR text,DWORD style,int x,int y,int w,int h,int id=0,DWORD ex=0){
    HWND c=nullptr;
    if(lstrcmpiW(type,L"BUTTON")==0&&id>0){ActionPresentation a{};a.show_icon=false;a.layout.radius=6;if(id==Apply){a.glyph=Action::Apply;a.role=ActionRole::Primary;}c=create_action_button(parent,id,text,a);}
    else if(lstrcmpiW(type,L"COMBOBOX")==0)c=create_rounded_dropdown(parent,id,theme_for_window(parent),WS_VISIBLE|WS_TABSTOP);
    else c=CreateWindowExW(ex,type,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    if(c){place(c,x,y,w,h);if(uiFont)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(uiFont),FALSE);}return c;
}
void selectRate(int hz) {
    const auto count=SendMessageW(combo,CB_GETCOUNT,0,0);
    const auto text=std::to_wstring(hz);
    const auto index=hz>0?SendMessageW(combo,CB_FINDSTRINGEXACT,static_cast<WPARAM>(-1),reinterpret_cast<LPARAM>(text.c_str())):CB_ERR;
    SendMessageW(combo,CB_SETCURSEL,index>=0&&index<count?static_cast<WPARAM>(index):static_cast<WPARAM>(-1),0);
}
void perform(const wchar_t* cmd,int hz=0) {
    HCURSOR old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
    const std::wstring_view command(cmd);
    const bool readsBattery=command==L"--device-info"||command==L"--status"||command==L"--diagnostic"||command==L"--diagnostic-all";
    try {
        int observedRate=0;
        std::optional<unsigned> observedBattery;
        auto result=aj159apexcontrol::execute(cmd,hz,selectedMode(),&observedRate,readsBattery?&observedBattery:nullptr);
        if(readsBattery)showBattery(observedBattery);
        if(observedRate)selectRate(observedRate);
        show(result);
    } catch(const std::exception& e) {
        if(readsBattery)showBattery(std::nullopt);
        if(std::wstring_view(cmd)==L"--get-rate"||std::wstring_view(cmd)==L"--set-rate")selectRate(0);
        show(L"ERROR: "+widen(e.what()));
    }
    SetCursor(old);
}
// One attempt per GUI launch, independent of the selected mouse transport.
// The scheduled --auto-clock path retains its existing bounded retry policy.
void syncGuiClock(){try{aj159apexcontrol::execute(L"--sync-clock");}catch(const std::exception&){} }
void invalidateMousePages(){for(unsigned i=0;i<4;++i)aj159apexcontrol::destroyEditorPage(pages[i]);}
void showControl(HWND w,int id,bool visible){if(auto h=GetDlgItem(w,id))ShowWindow(h,visible?SW_SHOW:SW_HIDE);}
void updatePage(HWND w){
    for(int i=0;i<5;++i)if(i!=currentPage&&pages[i].window)ShowWindow(pages[i].window,SW_HIDE);
    bool available=currentPage==4?baseAvailable:active.has_value();
    if(currentPage<5&&available&&!pages[currentPage].window){
        if(currentPage==4)pages[4]=aj159apexcontrol::createTftPage(viewport);
        else if(currentPage==3)pages[3]=aj159apexcontrol::createMacroPage(viewport,*active);
        else pages[currentPage]=aj159apexcontrol::createEditorPage(viewport,*active,currentPage==0?aj159apexcontrol::Editor::Buttons:currentPage==1?aj159apexcontrol::Editor::Dpi:aj159apexcontrol::Editor::General);
        pageScroll.set_position(0);
    }
    for(int i=0;i<5;++i)set_action_presentation(GetDlgItem(w,NavBase+i),navPresentation(i));
    if(currentPage<5){
        SetWindowTextW(pageHint,!available?(currentPage==4?L"Conecta la base TFT por USB.":L"Conecta o mueve el mouse. Pulsa Reintentar."):L"No se pudo crear el editor.");
        if(pages[currentPage].window){EnableWindow(pages[currentPage].window,available);ShowWindow(pages[currentPage].window,available?SW_SHOW:SW_HIDE);}
    }
    layout(w);
}
void positionPage(){
    if(currentPage>=5||!pages[currentPage].window||!IsWindowVisible(viewport))return;
    auto h=pages[currentPage].window;RECT r{},v{};GetWindowRect(h,&r);GetClientRect(viewport,&v);
    const int width=r.right-r.left,height=r.bottom-r.top;
    SetWindowPos(h,nullptr,std::max(0,static_cast<int>(v.right-width)/2),-pageScroll.position(),width,height,SWP_NOZORDER|SWP_NOACTIVATE);
}
LRESULT CALLBACK brandProc(HWND h,UINT m,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
    if(m==WM_NCDESTROY){RemoveWindowSubclass(h,brandProc,id);return DefSubclassProc(h,m,wp,lp);}
    if(m==WM_ERASEBKGND)return 1;
    if(m==gdi_engine_theme_changed()){InvalidateRect(h,nullptr,FALSE);return 0;}
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_PAINT){PaintScope ps(h);paint_frame(h,ps.dc(),[&](HDC dc){RECT b{};GetClientRect(h,&b);auto t=theme_for_window(h);fill(dc,b,t.background);draw_ui_glyph(dc,b.right/2,b.bottom/2,(std::min)(b.right,b.bottom),Glyph::Crosshair,t.text,t.background);});return 0;}
    return DefSubclassProc(h,m,wp,lp);
}
void layout(HWND w){
    if(!created)return;RECT r{};GetClientRect(w,&r);const auto dpi=window_dpi(w);auto px=[dpi](int n){return scale(n,dpi);};
    const int W=r.right,H=r.bottom,margin=px(10),inner=W-2*margin;
    auto pos=[&](int id,int x,int y,int a,int b){if(auto h=GetDlgItem(w,id))place(h,x,y,a,b);};
    header.place(W,dpi);
    if(brandWindow)place(brandWindow,px(header_margin),(px(header_height)-px(header_icon_size))/2,px(header_icon_size),px(header_icon_size));
    if(metricsWindow){const int left=px(174),right=W-px(96);place(metricsWindow,left,0,std::max(1,right-left),px(header_height));}
    if(loading){for(int i=0;i<5;++i)showControl(w,NavBase+i,false);for(int id:{TransportLabel,ModeBox,RefreshButton,RateLabel,Rate,Apply,ProfileBox,PageHint})showControl(w,id,false);for(auto h:{connection,batteryLabel,dpiLabel,lodLabel,viewport})ShowWindow(h,SW_HIDE);pageScroll.set_range(0,1);if(loading_animation_active(w))set_loading_animation(w,true,loadingRing(w));InvalidateRect(w,nullptr,FALSE);return;}
    for(int i=0;i<5;++i)showControl(w,NavBase+i,true);
    const int top=px(header_height)+px(4);
    for(int id:{TransportLabel,ModeBox,RefreshButton})showControl(w,id,false);
    for(auto h:{connection,batteryLabel,dpiLabel,lodLabel})ShowWindow(h,SW_HIDE);
    const int navY=top,navH=px(34),gap=px(4);
    for(int i=0;i<5;++i){const int x=margin+(inner+gap)*i/5;const int right=margin+(inner+gap)*(i+1)/5-gap;pos(NavBase+i,x,navY,right-x,navH);}
    const int y=navY+navH+px(6);const bool general=currentPage==2,rate=active&&aj159apexcontrol::supportsRate(*active);
    const bool showProfile=(currentPage==0||general)&&active&&pages[currentPage].window;
    showControl(w,ProfileBox,showProfile);
    for(int id:{RateLabel,Rate})showControl(w,id,general&&rate&&pages[2].window);showControl(w,Apply,false);
    const int bottom=H-px(6);const int area=std::max(px(40),bottom-y);
    const bool editor=currentPage<5&&pages[currentPage].window&&IsWindowEnabled(pages[currentPage].window);
    ShowWindow(viewport,editor?SW_SHOW:SW_HIDE);ShowWindow(pageHint,!editor?SW_SHOW:SW_HIDE);
    place(pageHint,margin,y,inner,px(38));
    if(editor){if(currentPage>=1)aj159apexcontrol::layoutEditorPage(pages[currentPage].window,MulDiv(area,96,dpi));RECT pr{};GetWindowRect(pages[currentPage].window,&pr);const int ph=pr.bottom-pr.top;
        pageScroll.set_range(ph,area,px(28));const int scrollW=pageScroll.visible()?px(16):0;
        place(viewport,margin,y,inner-scrollW,area);pageScroll.place(W-margin-px(14),y,area,dpi);positionPage();
        const int pageLeft=margin+(std::max)(0,(inner-scrollW-px(620))/2);
        if(showProfile)SetWindowPos(profileBox,HWND_TOP,pageLeft+px(512),y,px(108),px(24),SWP_NOACTIVATE);
        if(general&&rate){SetWindowPos(GetDlgItem(w,RateLabel),HWND_TOP,pageLeft,y+px(54),px(138),px(24),SWP_NOACTIVATE);SetWindowPos(combo,HWND_TOP,pageLeft+px(144),y+px(54),px(157),px(24),SWP_NOACTIVATE);}
    }else{pageScroll.set_range(0,1);}
    InvalidateRect(w,nullptr,FALSE);
    // Borra restos de controles recién ocultados (p. ej. el selector de perfil).
    if(editor)RedrawWindow(viewport,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
LRESULT CALLBACK viewportProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    if(m==WM_ERASEBKGND){RECT r{};GetClientRect(w,&r);fill(reinterpret_cast<HDC>(wp),r,theme_for_window(w).background);return 1;}
    return DefWindowProcW(w,m,wp,lp);
}
LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM wp,LPARAM lp){
    LRESULT frameResult=0;if(window_frame_message(w,m,wp,lp,frameResult))return frameResult;
    if(m==gdi_engine_theme_changed()){
        dark=wp!=0;header.set_dark(dark);header.invalidate_button(0);apply_window_frame(w,dark);
        static bool applying=false;if(!applying){applying=true;set_window_palette(w,appTheme(dark));applying=false;}
        set_container_background(w,theme_for_window(w).background);pageScroll.set_theme(theme_for_window(w));RedrawWindow(w,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);return 0;}
    switch(m){case WM_CREATE:{
    settingsPath=themePath();dark=!settingsPath.empty()&&GetPrivateProfileIntW(L"UI",L"Dark",0,settingsPath.c_str())!=0;
    set_window_theme(w,dark);apply_window_frame(w,dark);uiFont=create_font(window_dpi(w));
    const HeaderButton hb[]={{ThemeButton,L"Cambiar tema",HeaderCommand::Action,themeIcon},{Credits,L"Créditos",HeaderCommand::Action,infoIcon},{0,L"Cerrar",HeaderCommand::Close}};
    if(!header.create(w,{L"AjazzControl",L"",LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDI_APP_ICON)),dark,hb,3}))return -1;
    brandWindow=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_VISIBLE,0,0,1,1,header.hwnd(),nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!brandWindow||!SetWindowSubclass(brandWindow,brandProc,1,0))return -1;
    metricsWindow=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_VISIBLE,0,0,1,1,header.hwnd(),nullptr,GetModuleHandleW(nullptr),nullptr);if(!metricsWindow||!SetWindowSubclass(metricsWindow,metricsProc,1,0))return -1;
    control(w,L"STATIC",L"Transporte",0,0,0,1,1,TransportLabel);
    connection=control(w,L"STATIC",L"Detectando...",SS_CENTERIMAGE|SS_ENDELLIPSIS,0,0,1,1);
    batteryLabel=control(w,L"STATIC",L"Batería: —",SS_LEFT,0,0,1,1);
    dpiLabel=control(w,L"STATIC",L"DPI: —",SS_LEFT,0,0,1,1);lodLabel=control(w,L"STATIC",L"LOD: —",SS_LEFT,0,0,1,1);ShowWindow(batteryLabel,SW_HIDE);
    profileBox=control(w,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,0,0,1,1,ProfileBox);for(unsigned i=1;i<=8;++i){auto name=L"Perfil "+std::to_wstring(i);SendMessageW(profileBox,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));}EnableWindow(profileBox,FALSE);
    for(int i=0;i<5;++i){auto h=create_action_button(w,NavBase+i,navNames[i],navPresentation(i));if(!h)return -1;if(uiFont)SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(uiFont),FALSE);}
    WNDCLASSW vc{};vc.lpfnWndProc=viewportProc;vc.hInstance=GetModuleHandleW(nullptr);vc.lpszClassName=L"AjazzControl.Viewport";RegisterClassW(&vc);
    viewport=CreateWindowExW(WS_EX_CONTROLPARENT,vc.lpszClassName,L"",WS_CHILD|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,1,1,w,nullptr,vc.hInstance,nullptr);
    if(!viewport||!pageScroll.create(w,ScrollId,Axis::Vertical,theme_for_window(w)))return -1;
    pageHint=control(w,L"BUTTON",L"Detectando...",WS_TABSTOP,0,0,1,1,PageHint);
    control(w,L"STATIC",L"Frecuencia (Hz)",SS_CENTERIMAGE,0,0,1,1,RateLabel);
    combo=control(w,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,0,0,1,1,Rate);control(w,L"BUTTON",L"Aplicar frecuencia",WS_TABSTOP,0,0,1,1,Apply);
    if(!combo||!profileBox||!connection||!batteryLabel||!dpiLabel||!lodLabel||!pageHint)return -1;
    created=true;set_window_palette(w,appTheme(dark));updatePage(w);
    DEV_BROADCAST_DEVICEINTERFACE_W filter{};filter.dbcc_size=sizeof(filter);filter.dbcc_devicetype=DBT_DEVTYP_DEVICEINTERFACE;HidD_GetHidGuid(&filter.dbcc_classguid);
    notifications=RegisterDeviceNotificationW(w,&filter,DEVICE_NOTIFY_WINDOW_HANDLE);PostMessageW(w,Startup,0,0);return 0;}
case WM_SIZE:if(wp!=SIZE_MINIMIZED){LiveLayoutScope scope;layout(w);}return 0;
case WM_DPICHANGED:{const auto r=reinterpret_cast<RECT*>(lp);SetWindowPos(w,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);layout(w);return 0;}
case WM_GETMINMAXINFO:{auto info=reinterpret_cast<MINMAXINFO*>(lp);const auto dpi=window_dpi(w);info->ptMinTrackSize.x=scale(660,dpi);info->ptMinTrackSize.y=scale(480,dpi);return 0;}
case WM_NOTIFY:{const auto* n=reinterpret_cast<const NMHDR*>(lp);if(n&&n->idFrom==ScrollId&&n->code==GDI_ENGINE_SCROLL_CHANGED){positionPage();return 0;}break;}
case WM_MOUSEWHEEL:if(currentPage<5&&pageScroll.wheel(GET_WHEEL_DELTA_WPARAM(wp))){positionPage();return 0;}break;
case WM_ERASEBKGND:return 1;
case WM_PAINT:{PaintScope ps(w);if(ps.dc()){auto t=theme_for_window(w);paint_region(ps.dc(),ps.dirty(),[&](HDC dc){fill(dc,ps.dirty(),t.background);if(loading){auto b=loadingRing(w);auto dpi=window_dpi(w);LoadingStyle st{};paint_loading_indicator(dc,b,dpi,t.accent,t.background,t.border,st,loading_phase(GetTickCount64(),st));RECT text{};GetClientRect(w,&text);text.top=b.bottom+scale(12,dpi);text.bottom=text.top+scale(24,dpi);DrawContext c(dc,dpi,t);c.text(text,startupLabel,uiFont,t.text,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}});}return 0;}
case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:case WM_CTLCOLORBTN:{auto t=theme_for_window(w);auto dc=reinterpret_cast<HDC>(wp);auto h=reinterpret_cast<HWND>(lp);auto bg=t.background;SetTextColor(dc,h&&!IsWindowEnabled(h)?t.muted:t.text);SetBkColor(dc,bg);SetDCBrushColor(dc,bg);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));}
case WM_CLOSE:if(loading||tftBusy()){MessageBeep(MB_ICONWARNING);return 0;}break;
case WM_QUERYENDSESSION:return loading||tftBusy()?FALSE:TRUE;
case Startup:{
    set_loading_animation(w,true,loadingRing(w));
    try{startupWorker=std::thread([w]{try{syncGuiClock();PostMessageW(w,StartupPhase,1,0);try{aj159apexcontrol::ensureClockTask();}catch(const std::exception& e){startupError=L"No se pudo registrar el reloj automático: "+widen(e.what());}PostMessageW(w,StartupPhase,2,0);startupDevices=aj159apexcontrol::detectDevices(true,true);}catch(const std::exception& e){startupError=L"ERROR: "+widen(e.what());}PostMessageW(w,StartupFinished,0,0);});}
    catch(const std::exception& e){startupError=L"ERROR: "+widen(e.what());PostMessageW(w,StartupFinished,0,0);}return 0;}
case StartupPhase:startupLabel=wp==1?L"Comprobando inicio automático…":L"Detectando dispositivo…";InvalidateRect(w,nullptr,FALSE);return 0;
case StartupFinished:{if(startupWorker.joinable())startupWorker.join();set_loading_animation(w,false);loading=false;refreshDevices(w,true,&startupDevices);if(!startupError.empty())show(startupError);if(refreshAfterStartup){refreshAfterStartup=false;PostMessageW(w,Refresh,0,0);}return 0;}
case WM_DEVICECHANGE:if(wp==DBT_DEVICEARRIVAL||wp==DBT_DEVICEREMOVECOMPLETE||wp==DBT_DEVNODES_CHANGED)PostMessageW(w,Refresh,0,0);break;
case WM_ACTIVATE:break;
case aj159apexcontrol::PageLayoutChanged:layout(w);return 0;
case aj159apexcontrol::PageStatus:if(currentPage<5&&lp&&(pages[currentPage].window==reinterpret_cast<HWND>(wp)||(!pages[currentPage].window&&GetParent(reinterpret_cast<HWND>(wp))==viewport))){const std::wstring text=reinterpret_cast<const wchar_t*>(lp);if(!text.empty()&&text.rfind(L"Leyendo",0)!=0&&text.rfind(L"Enviados",0)!=0&&text.rfind(L"Borrando",0)!=0&&text.rfind(L"Enviando",0)!=0&&text.rfind(L"Combinación capturada",0)!=0&&text!=L"Sin cambios.")show(text);}return 0;
case aj159apexcontrol::PageChanged:case Refresh:{if(loading){refreshAfterStartup=true;return 0;}MSG pending{};while(PeekMessageW(&pending,w,Refresh,Refresh,PM_REMOVE)){}if(IsWindowEnabled(w))refreshDevices(w,true);return 0;}
case WM_COMMAND:
    if(loading&&LOWORD(wp)!=ThemeButton&&LOWORD(wp)!=Credits)return 0;
    if(LOWORD(wp)==ProfileBox&&HIWORD(wp)==CBN_SELCHANGE){
        auto i=SendMessageW(profileBox,CB_GETCURSEL,0,0);if(tftBusy()||!active||!observedProfile||i<0||i>7){SendMessageW(profileBox,CB_SETCURSEL,observedProfile?static_cast<WPARAM>(*observedProfile):static_cast<WPARAM>(-1),0);return 0;}
        if(static_cast<unsigned>(i)==*observedProfile)return 0;
        if(!refreshDevices(w,true)||!active)return 0;try{aj159apexcontrol::execute(L"--set-profile",static_cast<int>(i)+1,*active);invalidateMousePages();}catch(const std::exception& e){show(L"ERROR: "+widen(e.what()));}refreshDevices(w,true);return 0;
    }
    if(LOWORD(wp)==Rate&&HIWORD(wp)==CBN_SELCHANGE){if(!tftBusy()&&active){auto i=SendMessageW(combo,CB_GETCURSEL,0,0);wchar_t value[16]{};if(i>=0&&SendMessageW(combo,CB_GETLBTEXT,i,reinterpret_cast<LPARAM>(value))>0){const auto hz=static_cast<int>(wcstol(value,nullptr,10));if(aj159apexcontrol::supportsRate(*active,hz)){perform(L"--set-rate",hz);PostMessageW(w,Refresh,0,0);}}}return 0;}
    if(HIWORD(wp)!=BN_CLICKED)break;
    {const int id=LOWORD(wp);
    if(id==ThemeButton){if(set_window_theme(w,!dark)&&!settingsPath.empty())WritePrivateProfileStringW(L"UI",L"Dark",dark?L"1":L"0",settingsPath.c_str());return 0;}
    if(id>=NavBase&&id<NavBase+5){if(tftBusy()){MessageBeep(MB_ICONWARNING);return 0;}notice.close();if(currentPage==id-NavBase&&currentPage<4){aj159apexcontrol::destroyEditorPage(pages[currentPage]);refreshDevices(w,true);}currentPage=id-NavBase;pageScroll.set_position(0);updatePage(w);return 0;}
    if(id==Credits){
        PopupPanelConfig cfg{};cfg.title=L"Créditos";cfg.width=374;cfg.height=114;
        cfg.initialize=[](HWND panel,RECT b,unsigned dpi,void*) noexcept {ActionPresentation a{};a.glyph=Action::Close;a.show_icon=true;a.show_text=false;a.layout.radius=6;a.layout.icon_size=12;a.layout.padding=2;auto close=create_action_button(panel,301,L"Cerrar",a);if(!close)return false;place(close,b.right-scale(24,dpi),b.top,scale(24,dpi),scale(24,dpi));return true;};
        cfg.message=[](HWND panel,UINT m,WPARAM wp,LPARAM,LRESULT& result,void*) noexcept {if(m==WM_COMMAND&&LOWORD(wp)==301){PostMessageW(panel,WM_CLOSE,0,0);result=0;return true;}return false;};
        cfg.paint=[](HDC dc,RECT b,unsigned dpi,const Theme& t,void*) noexcept {auto px=[dpi](int n){return scale(n,dpi);};GdiOwner<HFONT> f(create_font(dpi)),small(create_font(dpi,11)),slogan(create_font(dpi,13));DrawContext c(dc,dpi,t);
          c.text({b.left+px(5),b.top,b.right-px(30),b.top+px(24)},L"AjazzControl v" AJ_VERSION_WIDE L" x64",f.get(),t.text);
          draw_ui_glyph(dc,b.left+px(36),b.top+px(66),px(58),Glyph::Crosshair,t.text,t.surface);
          const wchar_t* lines[]={L"Control integral. Eficiencia nativa.",L"Desarrollado por Abel Elias Ledo Amachi",L"C++ nativo · Win32 · x64 · GDIEngine",L"a.ledo.amachi@gmail.com",L"Proyecto independiente, no afiliado a AJAZZ."};
          for(int i=0;i<5;++i){const int y=b.top+px(26+15*i);c.text({b.left+px(72),y,b.right-px(2),y+px(15)},lines[i],i==0?slogan.get():i==4?small.get():f.get(),i==0?t.accent:i==4?t.muted:t.text,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}};
        show_popup_panel(header.button(1),cfg);return 0;
    }
    if(tftBusy()){MessageBeep(MB_ICONWARNING);return 0;}
    if(id==RefreshButton||id==PageHint){
        // Explicit refresh discards the local draft and reloads the current mouse editor.
        if(currentPage<4)aj159apexcontrol::destroyEditorPage(pages[currentPage]);
        
        refreshDevices(w,true);return 0;
    }

    if(id==Apply||id==FactoryReset){
        const bool unchanged=refreshDevices(w);
        if(!active||(id==Apply&&!IsWindowEnabled(GetDlgItem(w,id)))||(id==FactoryReset&&currentPage!=0)){show(L"Transporte no disponible. Mueve el mouse y reintenta.");return 0;}
        if(!unchanged){show(id==Apply?L"El transporte cambió. Selecciona nuevamente la frecuencia.":L"El transporte cambió. Revisa la conexión antes de restaurar.");return 0;}
    }}
    switch(LOWORD(wp)){

    case FactoryReset:{
        const auto mode=selectedMode();
        const wchar_t* transport=aj159apexcontrol::modeName(mode);
        const std::wstring prompt=std::wstring(L"Transporte: ")+transport+L"\n\nSe perderán los ajustes personalizados del mouse y de sus ocho perfiles. La pantalla de la base se gestiona por separado.\n\n¿Restaurar configuración de fábrica?";
        if(aj159apexcontrol::uiMessage(w,prompt.c_str(),L"Confirmar restauración de fábrica",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return 0;
        SendMessageW(combo,CB_SETCURSEL,static_cast<WPARAM>(-1),0);
        invalidateMousePages();

        const auto old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
        try{show(aj159apexcontrol::restoreFactory(mode));if(aj159apexcontrol::supportsRate(mode))selectRate(1000);PostMessageW(w,Refresh,0,0);}
        catch(const std::exception& e){show(L"ERROR: "+widen(e.what()));}
        SetCursor(old);return 0;
    }
    case Apply:{auto i=SendMessageW(combo,CB_GETCURSEL,0,0);if(i<0){show(L"Selecciona primero una frecuencia.");return 0;}wchar_t value[16]{};if(SendMessageW(combo,CB_GETLBTEXT,i,reinterpret_cast<LPARAM>(value))>0){const int hz=static_cast<int>(wcstol(value,nullptr,10));if(active&&aj159apexcontrol::supportsRate(*active,hz))perform(L"--set-rate",hz);}return 0;}
    }break;
case WM_DESTROY:created=false;set_loading_animation(w,false);if(startupWorker.joinable())startupWorker.join();notice.close();for(auto& p:pages)aj159apexcontrol::destroyEditorPage(p);pageScroll.destroy();header.destroy();if(notifications)UnregisterDeviceNotification(notifications);PostQuitMessage(0);return 0;}return DefWindowProcW(w,m,wp,lp);}
bool editorGridChild(HWND h){for(auto p=h;p&&p!=viewport;p=GetParent(p)){const int id=GetDlgCtrlID(p);if(id==IDC_TFT_THUMBS||id==IDC_MACRO_LIST)return true;}return false;}
int gui(HINSTANCE instance,int showCmd){
    INITCOMMONCONTROLSEX controls{sizeof(INITCOMMONCONTROLSEX),ICC_BAR_CLASSES|ICC_STANDARD_CLASSES};if(!InitCommonControlsEx(&controls))return 1;
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=wnd;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_APP_ICON));wc.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(IDI_APP_ICON),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));if(!wc.hIconSm)wc.hIconSm=wc.hIcon;wc.lpszClassName=L"AjazzControlWindow";if(!RegisterClassExW(&wc))return 1;
    DWORD style=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;const auto dpi=GetDpiForSystem();HWND w=CreateWindowW(wc.lpszClassName,L"AjazzControl",style,CW_USEDEFAULT,CW_USEDEFAULT,scale(CompactWidth,dpi),scale(ClientHeight,dpi),nullptr,nullptr,instance,nullptr);if(!w){if(uiFont){DeleteObject(uiFont);uiFont=nullptr;}return 1;}
    ShowWindow(w,showCmd);MSG msg{};BOOL rc;
    while((rc=GetMessageW(&msg,nullptr,0,0))>0){
        update_focus_input(msg);
        if(msg.message==WM_MOUSEWHEEL&&currentPage<5&&pageScroll.visible()&&viewport&&(msg.hwnd==viewport||IsChild(viewport,msg.hwnd))){wchar_t cls[64]{};GetClassNameW(msg.hwnd,cls,64);if(!is_rounded_dropdown(msg.hwnd)&&lstrcmpiW(cls,L"Edit")!=0&&!editorGridChild(msg.hwnd)&&lstrcmpiW(cls,TRACKBAR_CLASSW)!=0&&pageScroll.wheel(GET_WHEEL_DELTA_WPARAM(msg.wParam))){positionPage();continue;}}
        const auto beforeFocus=GetFocus();
        if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        if(GetFocus()!=beforeFocus&&currentPage<5&&pageScroll.visible()&&pages[currentPage].window){auto focused=GetFocus();if(focused&&IsChild(pages[currentPage].window,focused)){RECT fr{},vr{};GetWindowRect(focused,&fr);GetWindowRect(viewport,&vr);const int old=pageScroll.position();int next=old;if(fr.top<vr.top)next+=fr.top-vr.top;else if(fr.bottom>vr.bottom)next+=fr.bottom-vr.bottom;if(pageScroll.set_position(next)!=old)positionPage();}}
    }
    if(IsWindow(w))DestroyWindow(w);if(uiFont){DeleteObject(uiFont);uiFont=nullptr;}return rc==-1?1:static_cast<int>(msg.wParam);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int showCmd){
    int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);if(!argv)return 1;int result=0;
    try{if(argc==1){result=gui(instance,showCmd);LocalFree(argv);return result;}
        int pos=1;auto mode=Mode::Receiver;bool automatic=true;std::wstring cmd=argv[pos++];
        if(cmd==L"--usb"||cmd==L"--bluetooth"||cmd==L"--receiver"){automatic=false;mode=cmd==L"--usb"?Mode::Cable:cmd==L"--bluetooth"?Mode::Bluetooth:Mode::Receiver;if(pos>=argc)throw std::runtime_error("Falta comando.");cmd=argv[pos++];}
        if(cmd==L"--auto-clock"&&pos==argc){LocalFree(argv);return aj159apexcontrol::autoClock();}
        int hz=0;const bool numeric=cmd==L"--set-rate"||cmd==L"--set-debounce"||cmd==L"--set-profile"||cmd==L"--set-dpi1";
        if(numeric){if(pos+1!=argc)throw std::runtime_error("Falta valor numérico.");wchar_t* end=nullptr;long n=wcstol(argv[pos],&end,10);if(end==argv[pos]||*end||n<1||n>65535)throw std::runtime_error("Valor inválido.");hz=static_cast<int>(n);}else if(pos!=argc)throw std::runtime_error("Argumentos inválidos.");
        if(cmd==L"--version")write(L"AjazzControl " AJ_VERSION_WIDE L" (x64)");else if(cmd==L"--help")write(L"AjazzControl [--receiver | --usb | --bluetooth] comando: --sync-clock | --tft-info | --get-rate | --set-rate Hz | --list | --status | --get-d3 | --get-dpi | --get-buttons | --get-profile | --diagnostic-all | --set-debounce ms | --set-profile 1-8 | --set-dpi1 DPI | --mute-forward | --restore-forward | --firmware | --identity | --device-info | --version | --enable-clock-task | --disable-clock-task");else {if(automatic&&cmd!=L"--tft-info"&&cmd!=L"--sync-clock"&&cmd!=L"--list"&&cmd!=L"--enable-clock-task"&&cmd!=L"--disable-clock-task"){
            const auto devices=aj159apexcontrol::detectDevices();if(!devices.active)throw std::runtime_error("Sin transporte activo unico; especifica --receiver, --usb o --bluetooth.");mode=*devices.active;}
            write(aj159apexcontrol::execute(cmd,hz,mode));}
    }catch(const std::exception& e){write(L"ERROR: "+widen(e.what()));result=1;}LocalFree(argv);return result;
}

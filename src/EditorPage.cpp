#include "GDIWindow.hpp"
#include "GDIWidgets.hpp"
#include "EditorPage.h"
#include "Resource.h"
#include "GDIAction.hpp"
#include "GDIPopup.hpp"
#include "UiDialog.h"
#include "GDIControls.hpp"
#include "GDIWidgets.hpp"
#include "GDIDropdown.hpp"
#include "GDIInput.hpp"
#include "GDIRoundedCheckbox.hpp"
#include <vector>
#include <string>
#include <algorithm>
namespace aj159apexcontrol {
namespace {
using namespace gdi_engine;
void paintCards(HWND h,HDC dc){
    using namespace gdi_engine;
    const auto dpi=window_dpi(h);const auto t=theme_for_window(h);RECT r{};GetClientRect(h,&r);const int H=MulDiv(r.bottom,96,dpi);
    auto card=[&](int x,int y,int right,int bottom){rounded(dc,RECT{scale(x,dpi),scale(y,dpi),scale(right,dpi),scale(bottom,dpi)},scale(16,dpi),t.background,t.border);};
    if(GetDlgItem(h,IDC_GEN_DEBOUNCE)){const int g=(std::clamp)((H-358)/6,0,14);card(0,30,620,186+3*g);card(0,194+4*g,620,288+5*g);card(0,296+6*g,620,358+6*g);}
    else if(GetDlgItem(h,IDC_MACRO_LIST))card(0,0,620,74);
    else if(GetDlgItem(h,IDC_TFT_PREVIEW)){card(0,0,620,42);card(266,48,620,H-32);}
}
LRESULT CALLBACK pageTheme(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
    if(msg==WM_NCDESTROY){RemoveWindowSubclass(h,pageTheme,id);return DefSubclassProc(h,msg,wp,lp);}
    if(msg==WM_DRAWITEM&&wp>=630&&wp<=632){auto d=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);if(d){fill(d->hDC,d->rcItem,theme_for_window(h).border);return TRUE;}}
    if(msg==WM_ERASEBKGND){RECT r{};GetClientRect(h,&r);fill(reinterpret_cast<HDC>(wp),r,theme_for_window(h).background);paintCards(h,reinterpret_cast<HDC>(wp));return 1;}
    if(msg==WM_DPICHANGED_AFTERPARENT){layoutEditorPage(h);PostMessageW(GetAncestor(h,GA_ROOT),PageLayoutChanged,0,0);}
    if(msg==gdi_engine_theme_changed()){RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);return 0;}
    if(msg==WM_CTLCOLORDLG||msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX||msg==WM_CTLCOLORBTN){
        const auto t=theme_for_window(h);auto dc=reinterpret_cast<HDC>(wp);auto child=reinterpret_cast<HWND>(lp);
        const auto bg=(msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX)?t.surface:t.background;
        SetBkColor(dc,bg);SetTextColor(dc,child&&!IsWindowEnabled(child)?t.muted:t.text);SetDCBrushColor(dc,bg);const int cid=child?GetDlgCtrlID(child):0;if(cid==IDC_GROUP_SENSOR||cid==IDC_GROUP_POWER||cid==IDC_GROUP_PROFILES||cid==IDC_GROUP_TFT_FRAMES)SetTextColor(dc,t.accent);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    return DefSubclassProc(h,msg,wp,lp);
}
template<Glyph G> void menuIcon(HDC dc,RECT r,COLORREF ink,COLORREF paper) noexcept {
    const int h=r.bottom-r.top,cy=(r.top+r.bottom)/2;const int n=(std::max)(1,h*2/3);
    draw_ui_glyph(dc,r.left+n/2,cy,n,G,ink,paper);
    draw_ui_glyph(dc,r.right-h/6,cy,(std::max)(1,h/3),Glyph::ArrowDown,ink,paper);
}
ActionPresentation presentation(int id){
    ActionPresentation a{};a.show_icon=false;a.layout.radius=6;
    if(id==IDC_APPLY){a.glyph=Action::Apply;a.role=ActionRole::Primary;}
    if(id==IDC_READ){a.glyph=Action::Refresh;}
    if(id==IDC_RESET_BUTTON||id==IDC_RESET_DPI||id==IDC_RESET_PARAMETERS){a.glyph=Action::Restore;}
    if(id==IDC_FACTORY_RESET||id==IDC_RESET_DPI||id==IDC_RESET_PARAMETERS){a.glyph=Action::Restore;a.role=ActionRole::Danger;a.show_icon=true;a.show_text=false;a.icon_color=RGB(209,52,56);a.layout.icon_size=14;a.layout.padding=2;}
    if(id==IDC_MENU_PROFILE||id==IDC_MENU_BACKUP||id==IDC_MENU_TFT_FILE||id==IDC_MENU_MACRO_FILE||id==IDC_MENU_MACRO_CLIP){a.show_icon=true;a.custom_glyph=Glyph::ArrowDown;a.layout.position=ActionIconPosition::Right;a.layout.icon_size=12;a.layout.gap=4;}
    if(id==IDC_MACRO_RECORD){a.custom_glyph=Glyph::Record;a.show_icon=true;a.icon_color=RGB(209,52,56);a.layout.icon_size=14;}
    if(id==IDC_COUNTDOWN_APPLY){a.glyph=Action::Apply;a.role=ActionRole::Primary;}
    if(id==IDC_MACRO_ERASE||id==IDC_TFT_CLEAR_DEVICE){a.glyph=Action::Delete;a.role=ActionRole::Danger;}
    auto icon=[&](Glyph g){a.show_icon=true;a.show_text=false;a.custom_glyph=g;a.layout.icon_size=14;a.layout.padding=2;};
    switch(id){
    case IDC_MACRO_ADD:icon(Glyph::Add);break;case IDC_MACRO_UPDATE:icon(Glyph::Edit);break;case IDC_MACRO_REMOVE:icon(Glyph::Remove);break;
    case IDC_MACRO_UP:icon(Glyph::ArrowUp);break;case IDC_MACRO_MOVE_DOWN:icon(Glyph::ArrowDown);break;case IDC_MACRO_CLEAR:icon(Glyph::Eraser);break;
    case IDC_MACRO_ERASE:icon(Glyph::Delete);a.icon_color=RGB(209,52,56);break;
    case IDC_MENU_MACRO_FILE:icon(Glyph::FolderOpen);a.painter=menuIcon<Glyph::FolderOpen>;a.layout.icon_size=22;break;
    case IDC_MENU_MACRO_CLIP:icon(Glyph::Copy);a.painter=menuIcon<Glyph::Copy>;a.layout.icon_size=22;break;
    case IDC_MENU_TFT_FILE:icon(Glyph::FolderOpen);break;
    case IDC_PROFILE_COPY:a.show_icon=true;a.custom_glyph=Glyph::Copy;a.layout.icon_size=14;break;
    case IDC_TFT_CLEAR_DEVICE:a.show_icon=true;a.show_text=true;a.custom_glyph=Glyph::Delete;a.layout.icon_size=14;break;
    case IDC_TFT_PARTIAL:a.show_icon=true;a.custom_glyph=Glyph::Selection;a.layout.icon_size=14;break;
    case IDC_TFT_NEW:icon(Glyph::FileAdd);break;case IDC_TFT_PEN:icon(Glyph::Brush);break;case IDC_TFT_ERASER:icon(Glyph::Eraser);break;
    case IDC_TFT_RECT:icon(Glyph::Rectangle);break;case IDC_TFT_TEXT:icon(Glyph::Text);break;case IDC_TFT_CROP:icon(Glyph::Crop);break;case IDC_TFT_COLOR:icon(Glyph::Palette);break;
    case IDC_TFT_UNDO:icon(Glyph::Undo);break;case IDC_TFT_REDO:icon(Glyph::Redo);break;case IDC_TFT_ROTATE:icon(Glyph::RotateRight);break;case IDC_TFT_FLIP:icon(Glyph::FlipHorizontal);break;
    case IDC_TFT_CLEAR_LOCAL:icon(Glyph::Delete);break;case IDC_TFT_APPEND:icon(Glyph::Add);break;case IDC_TFT_DUP:icon(Glyph::Copy);break;case IDC_TFT_REMOVE:icon(Glyph::Remove);break;
    case IDC_TFT_LEFT:case IDC_TFT_PREV:icon(Glyph::ChevronLeft);break;case IDC_TFT_RIGHT:case IDC_TFT_NEXT:icon(Glyph::ChevronRight);break;case IDC_TFT_PLAY:icon(Glyph::Play);break;
    default:break;}
    return a;
}
void replaceControl(HWND page,HWND old,const wchar_t* cls){
    const int id=GetDlgCtrlID(old);if(id<=0)return;
    const auto style=static_cast<DWORD>(GetWindowLongPtrW(old,GWL_STYLE));
    const bool button=lstrcmpiW(cls,L"Button")==0,combo=lstrcmpiW(cls,L"ComboBox")==0,slider=lstrcmpiW(cls,TRACKBAR_CLASSW)==0;
    const bool toggle=button&&(id==IDC_GEN_RIPPLE||id==IDC_GEN_STRAIGHT||id==IDC_GEN_POWER);const bool radio=button&&id>=IDC_DPI_ACTIVE_BASE&&id<IDC_DPI_ACTIVE_BASE+8;
    if(button&&!toggle&&!radio){const auto kind=style&BS_TYPEMASK;if(kind==BS_AUTOCHECKBOX||kind==BS_AUTO3STATE||kind==BS_CHECKBOX||kind==BS_3STATE){rounded_checkbox::attach(old);return;}if(kind!=BS_PUSHBUTTON&&kind!=BS_DEFPUSHBUTTON)return;}
    if(!button&&!combo&&!slider){if(lstrcmpiW(cls,L"Edit")==0&&!(style&ES_MULTILINE))style_input(old);return;}
    RECT r{};GetWindowRect(old,&r);MapWindowPoints(nullptr,page,reinterpret_cast<POINT*>(&r),2);
    const auto font=SendMessageW(old,WM_GETFONT,0,0);wchar_t text[512]{};GetWindowTextW(old,text,512);
    SetWindowLongPtrW(old,GWLP_ID,0);HWND next=nullptr;
    if(toggle)next=create_toggle(page,id,text,false);else if(radio)next=create_radio(page,id,text,id==IDC_DPI_ACTIVE_BASE,false);else if(button){auto a=presentation(id);if(id==IDC_APPLY&&GetDlgItem(page,IDC_TFT_PREVIEW)){a.show_icon=true;a.custom_glyph=Glyph::Monitor;a.layout.icon_size=14;}next=create_action_button(page,id,text,a);}
    if(combo)next=create_rounded_dropdown(page,id,theme_for_window(page),style&(WS_VISIBLE|WS_TABSTOP|WS_DISABLED|WS_GROUP|CBS_SORT));
    if(slider)next=create_slider(page,id,1,255,1);
    if(!next){SetWindowLongPtrW(old,GWLP_ID,id);return;}
    if(font)SendMessageW(next,WM_SETFONT,font,FALSE);
    const int height=combo?scale(dropdown_anchor_height,window_dpi(page)):r.bottom-r.top;
    SetWindowPos(next,old,r.left,r.top,r.right-r.left,height,SWP_NOACTIVATE);
    EnableWindow(next,(style&WS_DISABLED)==0);ShowWindow(next,(style&WS_VISIBLE)?SW_SHOW:SW_HIDE);
    DestroyWindow(old);
}
}
void layoutEditorPage(HWND page,int availableHeight){
    using namespace gdi_engine;
    const auto dpi=window_dpi(page);auto px=[dpi](int n){return scale(n,dpi);};
    auto p=[&](int id,int x,int y,int w,int h=24){if(auto c=GetDlgItem(page,id))place(c,px(x),px(y),px(w),px(h));};
    auto size=[&](int h){RECT old{};GetWindowRect(page,&old);if(old.right-old.left!=px(620)||old.bottom-old.top!=px(h))SetWindowPos(page,nullptr,0,0,px(620),px(h),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);};
    if(GetDlgItem(page,IDC_MACRO_LIST)){
        const int height=(std::max)(360,availableHeight);size(height);p(IDC_MACRO_SLOT_LABEL,12,8,36);p(IDC_MACRO_SLOT,54,8,90);p(IDC_MACRO_REPEAT_LABEL,156,8,85);p(IDC_MACRO_REPEAT,247,8,72);p(IDC_MACRO_RECORD,496,8,112);
        const int ids[]={IDC_MACRO_ADD,IDC_MACRO_REMOVE,IDC_MACRO_UPDATE,IDC_MACRO_UP,IDC_MACRO_MOVE_DOWN,IDC_MACRO_CLEAR};for(int i=0;i<6;++i)p(ids[i],12+i*32,42,26);
        p(IDC_MENU_MACRO_FILE,490,42,40);p(IDC_MENU_MACRO_CLIP,536,42,40);p(IDC_MACRO_ERASE,582,42,26);p(IDC_MACRO_LIST,0,82,620,height-116);p(IDC_APPLY,235,height-26,150);
    }else if(GetDlgItem(page,IDC_TFT_PREVIEW)){
        const int height=(std::max)(360,availableHeight);RECT previousThumb{};GetClientRect(GetDlgItem(page,IDC_TFT_THUMBS),&previousThumb);size(height);const int ids[]={IDC_MENU_TFT_FILE,IDC_TFT_NEW,IDC_TFT_PEN,IDC_TFT_ERASER,IDC_TFT_RECT,IDC_TFT_TEXT,IDC_TFT_CROP,IDC_TFT_COLOR,IDC_TFT_UNDO,IDC_TFT_REDO,IDC_TFT_ROTATE,IDC_TFT_FLIP,IDC_TFT_CLEAR_LOCAL};for(int i=0;i<13;++i)p(ids[i],10+i*32+(i>7?18:0),9,i==7?44:26);
        p(IDC_TFT_LAYER_LABEL,480,9,44);p(IDC_TFT_LAYER,530,9,80);p(IDC_TFT_PREVIEW,0,48,256,256);p(IDC_GROUP_TFT_FRAMES,278,56,150);p(IDC_TFT_FRAME,434,56,174);
        const int frame[]={IDC_TFT_APPEND,IDC_TFT_DUP,IDC_TFT_REMOVE,IDC_TFT_LEFT,IDC_TFT_RIGHT};for(int i=0;i<5;++i)p(frame[i],278+i*32,86,26);
        const int playY=height-64,footerY=height-24;
        static HFONT title=CreateFontW(-px(13),0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");SendDlgItemMessageW(page,IDC_GROUP_TFT_FRAMES,WM_SETFONT,reinterpret_cast<WPARAM>(title),FALSE);
        if(!GetDlgItem(page,590))ShowWindow(create_progress(page,590,0,100,0),SW_HIDE);
        p(590,124,footerY,220);
        p(IDC_TFT_THUMBS,278,118,330,height-192);p(IDC_TFT_PREV,343,playY,26);p(IDC_TFT_PLAY,375,playY,26);p(IDC_TFT_NEXT,407,playY,26);p(IDC_TFT_DELAY,439,playY,70);p(IDC_TFT_MS_LABEL,515,playY,28);p(IDC_TFT_CLEAR_DEVICE,0,footerY,116);p(IDC_TFT_PARTIAL,352,footerY,126);p(IDC_APPLY,484,footerY,136);
        if(previousThumb.bottom!=px(height-192)||previousThumb.right!=px(330))PostMessageW(page,PageTftLayout,0,0);
    }else if(GetDlgItem(page,IDC_DPI_LIMIT)){
        const int step=30+(std::clamp)((availableHeight-294)/7,0,14);size(294+7*(step-30));p(IDC_RESET_DPI,0,0,26);p(IDC_DPI_LIMIT_LABEL,34,0,80);p(IDC_DPI_LIMIT,120,0,280);p(IDC_DPI_LIMIT_VALUE,406,0,70);
        const int xs[]={0,68,160,218,454,524},ws[]={62,86,52,230,64,96};for(int i=0;i<6;++i)p(610+i,xs[i],30,ws[i],18);
        for(int i=0;i<8;++i){const int y=54+step*i;p(600+i,0,y,62);p(IDC_DPI_ENABLED_BASE+i,97,y,28);p(IDC_DPI_ACTIVE_BASE+i,174,y,28);p(IDC_DPI_X_BASE+i,218,y,230);p(IDC_DPI_Y_BASE+i,454,y,64);p(IDC_DPI_RGB_BASE+i,524,y,96);}
    }else if(GetDlgItem(page,IDC_GEN_DEBOUNCE)){
        // Tres tarjetas; las medidas deben coincidir con paintCards().
        const int g=(std::clamp)((availableHeight-358)/6,0,14);size(358+6*g);p(IDC_RESET_PARAMETERS,0,0,26);
        static HFONT title=CreateFontW(-px(13),0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
        for(int id:{IDC_GROUP_SENSOR,IDC_GROUP_POWER,IDC_GROUP_PROFILES})SendDlgItemMessageW(page,id,WM_SETFONT,reinterpret_cast<WPARAM>(title),FALSE);
        for(int id:{630,631,632})ShowWindow(GetDlgItem(page,id),SW_HIDE);
        p(IDC_GROUP_SENSOR,12,36,200,20);
        p(621,322,64,132);p(IDC_GEN_LOD,460,64,148);
        p(620,12,94+g,132);p(IDC_GEN_DEBOUNCE,150,94+g,90);p(IDC_GEN_DEBOUNCE_VALUE,244,94+g,44);p(624,322,94+g,132);p(IDC_GEN_DOUBLE,460,94+g,148);
        p(622,12,124+2*g,132);p(IDC_GEN_SCROLL,150,124+2*g,90);p(IDC_GEN_SCROLL_VALUE,244,124+2*g,44);p(623,322,124+2*g,132);p(IDC_GEN_BTNWHEEL,460,124+2*g,148);
        p(627,12,154+3*g,230);p(IDC_GEN_RIPPLE,248,154+3*g,40);p(628,322,154+3*g,230);p(IDC_GEN_STRAIGHT,568,154+3*g,40);
        p(IDC_GROUP_POWER,12,200+4*g,200,20);
        p(625,12,226+4*g,132);p(IDC_GEN_SLEEP_BT,150,226+4*g,138);p(626,322,226+4*g,132);p(IDC_GEN_SLEEP_RF,460,226+4*g,148);
        p(629,12,256+5*g,230);p(IDC_GEN_POWER,248,256+5*g,40);
        p(IDC_GROUP_PROFILES,12,302+6*g,200,20);p(IDC_PROFILE_COPY,12,326+6*g,190);p(IDC_MENU_PROFILE,214,326+6*g,190);p(IDC_MENU_BACKUP,416,326+6*g,192);
    }
}
// Sustituye la barra de título de Windows por el encabezado de GDIEngine.
struct PopupHeader{gdi_engine::WindowHeader header;wchar_t title[96]{};};
LRESULT CALLBACK popupHeaderProc(HWND h,UINT m,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data){
    if(m==WM_NCDESTROY){RemoveWindowSubclass(h,popupHeaderProc,id);const auto result=DefSubclassProc(h,m,wp,lp);delete reinterpret_cast<PopupHeader*>(data);return result;}
    return DefSubclassProc(h,m,wp,lp);
}
void attachHeader(HWND w){
    using namespace gdi_engine;
    const auto dpi=window_dpi(w);const int top=scale(header_height,dpi);
    auto* p=new PopupHeader;GetWindowTextW(w,p->title,96);
    RECT client{};GetClientRect(w,&client);
    std::vector<HWND> children;for(auto c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))children.push_back(c);
    for(auto c:children){RECT r{};GetWindowRect(c,&r);MapWindowPoints(nullptr,w,reinterpret_cast<POINT*>(&r),2);SetWindowPos(c,nullptr,r.left,r.top+top,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);}
    const auto style=(GetWindowLongPtrW(w,GWL_STYLE)&~static_cast<LONG_PTR>(WS_CAPTION))|WS_BORDER;
    const auto ex=GetWindowLongPtrW(w,GWL_EXSTYLE)&~static_cast<LONG_PTR>(WS_EX_DLGMODALFRAME);
    SetWindowLongPtrW(w,GWL_STYLE,style);SetWindowLongPtrW(w,GWL_EXSTYLE,ex);
    RECT outer{0,0,client.right,client.bottom+top};AdjustWindowRectEx(&outer,static_cast<DWORD>(style),FALSE,static_cast<DWORD>(ex));
    SetWindowPos(w,nullptr,0,0,outer.right-outer.left,outer.bottom-outer.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    const auto bg=theme_for_window(w).background;const bool dark=GetRValue(bg)<128;
    const HeaderButton close[]={{0,L"Cerrar",HeaderCommand::Close}};
    if(!p->header.create(w,{p->title,L"",nullptr,dark,close,1})||!SetWindowSubclass(w,popupHeaderProc,0xA15A,reinterpret_cast<DWORD_PTR>(p))){delete p;return;}
    p->header.place(client.right,dpi);
}
void styleEditorPage(HWND page,bool embedded){
    SetWindowSubclass(page,pageTheme,0xA159,0);
    if(!(GetWindowLongPtrW(page,GWL_STYLE)&WS_CHILD))if(auto owner=GetWindow(page,GW_OWNER))gdi_engine::set_window_palette(page,gdi_engine::theme_for_window(owner));
    std::vector<HWND> children;for(auto h=GetWindow(page,GW_CHILD);h;h=GetWindow(h,GW_HWNDNEXT))children.push_back(h);
    for(auto h:children){wchar_t cls[64]{};GetClassNameW(h,cls,64);const auto st=GetWindowLongPtrW(h,GWL_STYLE);if(lstrcmpiW(cls,L"Static")==0&&((st&SS_TYPEMASK)==SS_LEFT||(st&SS_TYPEMASK)==SS_CENTER||(st&SS_TYPEMASK)==SS_RIGHT))SetWindowLongPtrW(h,GWL_STYLE,st|SS_CENTERIMAGE);replaceControl(page,h,cls);}
    if(!(GetWindowLongPtrW(page,GWL_STYLE)&WS_CHILD))attachHeader(page);
    if(embedded){layoutEditorPage(page);ShowWindow(GetDlgItem(page,IDCANCEL),SW_HIDE);EnableWindow(GetDlgItem(page,IDCANCEL),FALSE);}
}
void editorActionMenu(HWND page,int anchor,std::initializer_list<int> ids){
    std::vector<std::wstring> labels;std::vector<gdi_engine::PopupItem> items;
    labels.reserve(ids.size());items.reserve(ids.size());
    for(auto id:ids){auto h=GetDlgItem(page,id);if(!h)continue;wchar_t label[128]{};GetWindowTextW(h,label,128);labels.emplace_back(label);items.push_back({static_cast<unsigned>(id),labels.back().c_str(),IsWindowEnabled(h)!=FALSE});}
    if(items.empty())return;
    const auto id=gdi_engine::popup_menu(GetDlgItem(page,anchor),items.data(),static_cast<int>(items.size()));
    if(id&&IsWindow(page)&&IsWindowVisible(page)&&IsWindowEnabled(GetDlgItem(page,id)))PostMessageW(page,WM_COMMAND,MAKEWPARAM(id,BN_CLICKED),0);
}
void destroyEditorPage(EditorPage& page){if(page.window&&IsWindow(page.window))DestroyWindow(page.window);page.window=nullptr;page.state.reset();}
}

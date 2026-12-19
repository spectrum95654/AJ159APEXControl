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
LRESULT CALLBACK pageTheme(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
    if(msg==WM_NCDESTROY){RemoveWindowSubclass(h,pageTheme,id);return DefSubclassProc(h,msg,wp,lp);}
    if(msg==WM_ERASEBKGND){RECT r{};GetClientRect(h,&r);fill(reinterpret_cast<HDC>(wp),r,theme_for_window(h).background);return 1;}
    if(msg==WM_DPICHANGED_AFTERPARENT){layoutEditorPage(h);PostMessageW(GetAncestor(h,GA_ROOT),PageLayoutChanged,0,0);}
    if(msg==gdi_engine_theme_changed()){RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);return 0;}
    if(msg==WM_CTLCOLORDLG||msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX||msg==WM_CTLCOLORBTN){
        const auto t=theme_for_window(h);auto dc=reinterpret_cast<HDC>(wp);auto child=reinterpret_cast<HWND>(lp);
        const auto bg=(msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX)?t.surface:t.background;
        SetBkColor(dc,bg);SetTextColor(dc,child&&!IsWindowEnabled(child)?t.muted:t.text);SetDCBrushColor(dc,bg);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    return DefSubclassProc(h,msg,wp,lp);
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
    case IDC_MENU_MACRO_FILE:case IDC_MENU_TFT_FILE:icon(Glyph::FolderOpen);break;case IDC_MENU_MACRO_CLIP:icon(Glyph::Copy);break;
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
    if(toggle)next=create_toggle(page,id,text,false);else if(radio)next=create_radio(page,id,text,id==IDC_DPI_ACTIVE_BASE,false);else if(button)next=create_action_button(page,id,text,presentation(id));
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
void layoutEditorPage(HWND page){
    using namespace gdi_engine;
    const auto dpi=window_dpi(page);auto px=[dpi](int n){return scale(n,dpi);};
    auto p=[&](int id,int x,int y,int w,int h=24){if(auto c=GetDlgItem(page,id))place(c,px(x),px(y),px(w),px(h));};
    auto size=[&](int h){SetWindowPos(page,nullptr,0,0,px(620),px(h),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);};
    if(GetDlgItem(page,IDC_MACRO_LIST)){
        size(360);p(IDC_MACRO_SLOT_LABEL,0,0,36);p(IDC_MACRO_SLOT,42,0,90);p(IDC_MACRO_REPEAT_LABEL,144,0,85);p(IDC_MACRO_REPEAT,235,0,72);p(IDC_MACRO_RECORD,508,0,112);
        const int ids[]={IDC_MACRO_ADD,IDC_MACRO_REMOVE,IDC_MACRO_UPDATE,IDC_MACRO_UP,IDC_MACRO_MOVE_DOWN,IDC_MACRO_CLEAR};for(int i=0;i<6;++i)p(ids[i],i*32,30,26);
        p(IDC_MENU_MACRO_FILE,524,30,26);p(IDC_MENU_MACRO_CLIP,556,30,26);p(IDC_MACRO_ERASE,594,30,26);p(IDC_MACRO_LIST,0,60,620,270);p(IDC_APPLY,235,336,150);
    }else if(GetDlgItem(page,IDC_TFT_PREVIEW)){
        size(324);const int ids[]={IDC_MENU_TFT_FILE,IDC_TFT_NEW,IDC_TFT_PEN,IDC_TFT_ERASER,IDC_TFT_RECT,IDC_TFT_TEXT,IDC_TFT_CROP,IDC_TFT_COLOR,IDC_TFT_UNDO,IDC_TFT_REDO,IDC_TFT_ROTATE,IDC_TFT_FLIP,IDC_TFT_CLEAR_LOCAL};for(int i=0;i<13;++i)p(ids[i],i*32,0,26);
        p(IDC_TFT_LAYER_LABEL,490,0,44);p(IDC_TFT_LAYER,540,0,80);p(IDC_TFT_PREVIEW,0,30,256,256);p(IDC_GROUP_TFT_FRAMES,266,30,154);p(IDC_TFT_FRAME,426,30,194);
        const int frame[]={IDC_TFT_APPEND,IDC_TFT_DUP,IDC_TFT_REMOVE,IDC_TFT_LEFT,IDC_TFT_RIGHT};for(int i=0;i<5;++i)p(frame[i],266+i*32,60,26);
        p(IDC_TFT_THUMBS,266,90,338,166);p(IDC_TFT_PREV,290,262,26);p(IDC_TFT_PLAY,322,262,26);p(IDC_TFT_NEXT,354,262,26);p(IDC_TFT_DELAY,398,262,70);p(IDC_TFT_MS_LABEL,474,262,28);p(IDC_TFT_CLEAR_DEVICE,0,292,116);p(IDC_TFT_PARTIAL,352,292,126);p(IDC_APPLY,484,292,136);
    }else if(GetDlgItem(page,IDC_DPI_LIMIT)){
        size(294);p(IDC_RESET_DPI,0,0,26);p(IDC_DPI_LIMIT_LABEL,278,0,80);p(IDC_DPI_LIMIT,364,0,174);p(IDC_DPI_LIMIT_VALUE,544,0,76);
        const int xs[]={0,68,160,218,454,524},ws[]={62,86,52,230,64,96};for(int i=0;i<6;++i)p(610+i,xs[i],30,ws[i],18);
        for(int i=0;i<8;++i){const int y=54+30*i;p(600+i,0,y,62);p(IDC_DPI_ENABLED_BASE+i,97,y,28);p(IDC_DPI_ACTIVE_BASE+i,174,y,28);p(IDC_DPI_X_BASE+i,218,y,230);p(IDC_DPI_Y_BASE+i,454,y,64);p(IDC_DPI_RGB_BASE+i,524,y,96);}
    }else if(GetDlgItem(page,IDC_GEN_DEBOUNCE)){
        size(270);p(IDC_RESET_PARAMETERS,0,0,26);p(IDC_GROUP_SENSOR,38,0,270);
        p(620,0,30,118);p(IDC_GEN_DEBOUNCE,124,30,124);p(IDC_GEN_DEBOUNCE_VALUE,254,30,50);p(621,316,30,112);p(IDC_GEN_LOD,434,30,186);
        p(622,0,60,118);p(IDC_GEN_SCROLL,124,60,124);p(IDC_GEN_SCROLL_VALUE,254,60,50);p(623,316,60,140);p(IDC_GEN_BTNWHEEL,462,60,158);
        p(624,0,90,118);p(IDC_GEN_DOUBLE,124,90,180);p(IDC_GEN_RIPPLE,0,120,304);p(IDC_GEN_STRAIGHT,316,120,304);
        p(IDC_GROUP_POWER,0,150,620,18);p(625,0,174,118);p(IDC_GEN_SLEEP_BT,124,174,180);p(626,316,174,140);p(IDC_GEN_SLEEP_RF,462,174,158);p(IDC_GEN_POWER,0,204,310);
        p(IDC_GROUP_PROFILES,316,204,304);p(IDC_PROFILE_COPY,0,234,202);p(IDC_MENU_PROFILE,208,234,202);p(IDC_MENU_BACKUP,416,234,204);
    }
}
void styleEditorPage(HWND page,bool embedded){
    SetWindowSubclass(page,pageTheme,0xA159,0);
    std::vector<HWND> children;for(auto h=GetWindow(page,GW_CHILD);h;h=GetWindow(h,GW_HWNDNEXT))children.push_back(h);
    for(auto h:children){wchar_t cls[64]{};GetClassNameW(h,cls,64);const auto st=GetWindowLongPtrW(h,GWL_STYLE);if(lstrcmpiW(cls,L"Static")==0&&((st&SS_TYPEMASK)==SS_LEFT||(st&SS_TYPEMASK)==SS_CENTER||(st&SS_TYPEMASK)==SS_RIGHT))SetWindowLongPtrW(h,GWL_STYLE,st|SS_CENTERIMAGE);replaceControl(page,h,cls);}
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

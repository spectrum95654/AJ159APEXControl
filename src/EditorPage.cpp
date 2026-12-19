#include "EditorPage.h"
#include "Resource.h"
#include "GDIAction.hpp"
#include "GDIPopup.hpp"
#include "UiDialog.h"
#include "GDIControls.hpp"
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
    if(msg==gdi_engine_theme_changed()){InvalidateRect(h,nullptr,TRUE);return 0;}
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
    if(id==IDC_FACTORY_RESET){a.glyph=Action::Restore;a.role=ActionRole::Danger;a.show_icon=true;a.show_text=false;a.icon_color=RGB(209,52,56);a.layout.icon_size=14;a.layout.padding=2;}
    if(id==IDC_MENU_PROFILE||id==IDC_MENU_BACKUP||id==IDC_MENU_TFT_FILE||id==IDC_MENU_MACRO_FILE||id==IDC_MENU_MACRO_CLIP){a.show_icon=true;a.custom_glyph=Glyph::ArrowDown;a.layout.position=ActionIconPosition::Right;a.layout.icon_size=12;a.layout.gap=4;}
    if(id==IDC_COUNTDOWN_APPLY){a.glyph=Action::Apply;a.role=ActionRole::Primary;}
    if(id==IDC_MACRO_ERASE||id==IDC_TFT_CLEAR_DEVICE){a.glyph=Action::Delete;a.role=ActionRole::Danger;}
    return a;
}
void replaceControl(HWND page,HWND old,const wchar_t* cls){
    const int id=GetDlgCtrlID(old);if(id<=0)return;
    const auto style=static_cast<DWORD>(GetWindowLongPtrW(old,GWL_STYLE));
    const bool button=lstrcmpiW(cls,L"Button")==0,combo=lstrcmpiW(cls,L"ComboBox")==0,slider=lstrcmpiW(cls,TRACKBAR_CLASSW)==0;
    if(button){const auto kind=style&BS_TYPEMASK;if(kind==BS_AUTOCHECKBOX||kind==BS_AUTO3STATE||kind==BS_CHECKBOX||kind==BS_3STATE){rounded_checkbox::attach(old);return;}if(kind!=BS_PUSHBUTTON&&kind!=BS_DEFPUSHBUTTON)return;}
    if(!button&&!combo&&!slider){if(lstrcmpiW(cls,L"Edit")==0&&!(style&ES_MULTILINE))style_input(old);return;}
    RECT r{};GetWindowRect(old,&r);MapWindowPoints(nullptr,page,reinterpret_cast<POINT*>(&r),2);
    const auto font=SendMessageW(old,WM_GETFONT,0,0);wchar_t text[512]{};GetWindowTextW(old,text,512);
    SetWindowLongPtrW(old,GWLP_ID,0);HWND next=nullptr;
    if(button)next=create_action_button(page,id,text,presentation(id));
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
void styleEditorPage(HWND page,bool embedded){
    SetWindowSubclass(page,pageTheme,0xA159,0);
    std::vector<HWND> children;for(auto h=GetWindow(page,GW_CHILD);h;h=GetWindow(h,GW_HWNDNEXT))children.push_back(h);
    for(auto h:children){wchar_t cls[64]{};GetClassNameW(h,cls,64);replaceControl(page,h,cls);}
    if(embedded){ShowWindow(GetDlgItem(page,IDCANCEL),SW_HIDE);EnableWindow(GetDlgItem(page,IDCANCEL),FALSE);}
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

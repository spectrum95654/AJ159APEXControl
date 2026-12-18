#include "EditorPage.h"
#include "Resource.h"
#include "GDIAction.hpp"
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
    if(msg==WM_COMMAND&&LOWORD(wp)==IDC_RESULT&&HIWORD(wp)==BN_CLICKED){try{auto c=GetDlgItem(h,IDC_RESULT);const auto n=GetWindowTextLengthW(c);if(n>0){std::wstring text(static_cast<size_t>(n)+1,L'\0');text.resize(GetWindowTextW(c,text.data(),n+1));uiMessage(h,text.c_str(),L"Resultado de la operación",MB_OK);}}catch(...){}return 0;}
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
    if(id==IDC_RESULT){a.layout.alignment=ActionAlignment::Start;a.layout.padding=6;}
    if(id==IDC_APPLY){a.glyph=Action::Apply;a.role=ActionRole::Primary;}
    if(id==IDC_READ){a.glyph=Action::Refresh;}
    if(id==IDC_RESET_BUTTON||id==IDC_RESET_DPI||id==IDC_RESET_PARAMETERS){a.glyph=Action::Restore;}
    if(id==IDC_TFT_CLEAR_DEVICE){a.glyph=Action::Delete;a.role=ActionRole::Danger;}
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
void destroyEditorPage(EditorPage& page){if(page.window&&IsWindow(page.window))DestroyWindow(page.window);page.window=nullptr;page.state.reset();}
}

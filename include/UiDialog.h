#pragma once
#include "GDIDialog.hpp"
namespace aj159apexcontrol {
// Dialogs in the application use GDIEngine. Fail closed on confirmation errors.
// Only ownerless setup/CLI notices retain the Windows system message box.
inline int uiMessage(HWND owner,const wchar_t* text,const wchar_t* title,UINT flags) noexcept {
    if(!owner)return MessageBoxW(nullptr,text,title,flags);
    gdi_engine::DialogConfig c{};c.title=title;c.message=text;
    const bool ask=(flags&MB_TYPEMASK)==MB_YESNO;
    c.kind=ask?gdi_engine::DialogKind::Confirmation:((flags&MB_ICONMASK)==MB_ICONERROR?gdi_engine::DialogKind::Error:gdi_engine::DialogKind::Information);
    if(ask){c.accept_action=gdi_engine::Action::Yes;c.cancel_action=gdi_engine::Action::No;}
    const auto r=gdi_engine::show_dialog(GetAncestor(owner,GA_ROOT),c);
    if(ask)return r==gdi_engine::DialogResult::Accepted?IDYES:IDNO;
    return r==gdi_engine::DialogResult::Failed?0:IDOK;
}
inline bool confirmUi(HWND w,const wchar_t* title,const wchar_t* msg) noexcept{return uiMessage(w,msg,title,MB_YESNO|MB_DEFBUTTON2)==IDYES;}
}

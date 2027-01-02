#include "../SettingsInternal.hpp"


namespace aj159apexcontrol::settings {

INT_PTR CALLBACK buttonDialogCore(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){
        s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);styleEditorPage(w);{static HFONT big=create_font(window_dpi(w),18);SendDlgItemMessageW(w,IDC_BUTTON_MATRIX,WM_SETFONT,reinterpret_cast<WPARAM>(big),FALSE);}
        SendDlgItemMessageW(w,IDC_COUNTDOWN_SECONDS,TBM_SETRANGE,TRUE,MAKELPARAM(1,90));gdi_engine::set_slider(GetDlgItem(w,IDC_COUNTDOWN_SECONDS),s->countdown);
        for(int id:{IDC_KEY_COMBO1,IDC_KEY_COMBO2,IDC_KEY_COMBO3}){addKey(w,id,0);for(unsigned k=4;k<=0x73;++k)addKey(w,id,k);for(unsigned k=0xE0;k<=0xE7;++k)addKey(w,id,k);select(w,id,0);}
        for(unsigned i=0;i<7;++i)SetWindowPos(GetDlgItem(w,IDC_BUTTON_DOT_BASE+i),HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        for(int i=0;i<8;++i){auto h=gdi_engine::create_action_button(w,i<7?ButtonRow+i:ButtonUndo,i<7?L"":L"Deshacer");SendMessageW(h,WM_SETFONT,SendMessageW(w,WM_GETFONT,0,0),FALSE);ShowWindow(h,SW_SHOW);}
        visible(w,IDC_BUTTON_SELECTED,false);visible(w,IDC_BUTTON_MATRIX,false);
        SetWindowSubclass(GetDlgItem(w,IDC_KEY_CAPTURE),captureProc,1,0);SendDlgItemMessageW(w,IDC_VALUE,EM_SETLIMITTEXT,48,0);buttonsEnabled(w,*s,false);categoryPopulate(w,*s,0);set(w,IDC_CONTEXT,L"Leyendo dispositivo...");PostMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;
    }
    if(!s)return FALSE;if(msg==WM_CLOSE)return TRUE;
    if(msg==WM_DPICHANGED_AFTERPARENT){buttonLayout(w,*s);return TRUE;}
    if(msg==WM_DRAWITEM&&wp==IDC_BUTTON_MOUSE){drawMouse(*reinterpret_cast<const DRAWITEMSTRUCT*>(lp),s->selected);return TRUE;}
    if(msg==WM_NOTIFY){const auto* n=reinterpret_cast<const NMHDR*>(lp);if(n&&n->idFrom==IDC_BUTTON_MATRIX&&n->code==GDI_ENGINE_GRID_SELECTION&&s->loaded){const auto row=reinterpret_cast<const GridNotification*>(lp)->row;if(row>=0&&row<7){s->selected=static_cast<unsigned>(row);buttonPopulate(w,*s);}return TRUE;}return FALSE;}
    if(msg==WM_HSCROLL&&reinterpret_cast<HWND>(lp)==GetDlgItem(w,IDC_COUNTDOWN_SECONDS)){s->countdown=static_cast<unsigned>(gdi_engine::slider_value(GetDlgItem(w,IDC_COUNTDOWN_SECONDS)));set(w,IDC_COUNTDOWN_VALUE,std::to_wstring(s->countdown)+L" s");return TRUE;}
    if(msg==CapturedKey&&s->loaded&&s->category==1){unsigned count=0;for(unsigned i=0;i<4;++i){const bool on=(lp&(1<<i))!=0;count+=on;CheckDlgButton(w,IDC_BUTTON_MOD_BASE+i,on?BST_CHECKED:BST_UNCHECKED);}selectKey(w,IDC_KEY_COMBO1,static_cast<unsigned>(wp));selectKey(w,IDC_KEY_COMBO2,0);selectKey(w,IDC_KEY_COMBO3,0);set(w,IDC_KEY_CAPTURE,keyName(static_cast<unsigned>(wp)));set(w,IDC_RESULT,count>2?L"Máximo tres códigos HID.":L"Combinación capturada; pulsa Confirmar.");return TRUE;}
    if(msg!=WM_COMMAND||HIWORD(wp)!=BN_CLICKED)return FALSE;const int id=LOWORD(wp);if(id==IDCANCEL)return TRUE;
    if(id==IDC_FACTORY_RESET){PostMessageW(GetAncestor(w,GA_ROOT),WM_COMMAND,MAKEWPARAM(IDC_FACTORY_RESET,BN_CLICKED),0);return TRUE;}
    if(s->loaded&&id>=IDC_BUTTON_DOT_BASE&&id<IDC_BUTTON_DOT_BASE+7){s->selected=id-IDC_BUTTON_DOT_BASE;buttonPopulate(w,*s);return TRUE;}
    if(s->loaded&&id>=IDC_BUTTON_CATEGORY_BASE&&id<IDC_BUTTON_CATEGORY_BASE+9){categoryPopulate(w,*s,id-IDC_BUTTON_CATEGORY_BASE);return TRUE;}
    if(id==IDC_COUNTDOWN_APPLY&&s->loaded&&s->mode!=Mode::Bluetooth&&s->category==7){try{WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);p.setCountdown(s->countdown);set(w,IDC_RESULT,L"Duración enviada: "+std::to_wstring(s->countdown)+L" s.");}catch(const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}return TRUE;}
    if(id!=IDC_READ&&id!=IDC_APPLY&&id!=IDC_RESET_BUTTON&&id!=IDC_BUTTON_DISABLE&&id!=ButtonUndo)return FALSE;
    if(id!=IDC_READ&&!s->loaded)return TRUE;bool io=false;
    try{
        if(id==IDC_READ){io=true;buttonsEnabled(w,*s,false);WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);const auto d3=p.readBlock();s->profile=d3[8];const auto b=p.readStableButtons(s->profile);if(!b.consistent||p.readBlock()[8]!=s->profile)throw std::runtime_error("D0 inconsistente o perfil cambiado.");s->block=b.block;s->undoRow=-1;set(w,IDC_CONTEXT,editorContext(s->mode,d3));buttonsEnabled(w,*s,true);matrixPopulate(w,*s);buttonPopulate(w,*s);set(w,IDC_RESULT,L"");return TRUE;}
        if(id==ButtonUndo){if(s->undoRow<0)return TRUE;s->selected=static_cast<unsigned>(s->undoRow);}
        const auto previous=selectedAction(*s);
        const auto slot=ApexButtonSlots[s->selected];if(!writableButtonSlot(slot))return TRUE;
        const auto a=id==ButtonUndo?s->undoAction:id==IDC_RESET_BUTTON?defaultButtonAction(slot):id==IDC_BUTTON_DISABLE?ButtonAction{}:draftAction(w,*s);
        auto expected=s->block;std::copy(a.begin(),a.end(),expected.begin()+4*slot);
        if(expected!=s->block&&!hasUsableLeftClick(expected)){set(w,IDC_RESULT,L"Conserva al menos un botón pulsable con clic izquierdo.");return TRUE;}
        if(slot>=14&&a[0]==9&&a[1]==2)throw std::runtime_error("La rueda no admite macros mientras se pulsa.");
        if(a[0]==0x0A&&s->mode==Mode::Bluetooth)throw std::runtime_error("Asignación no habilitada por BLE.");
        io=true;WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);const bool changed=id==IDC_RESET_BUTTON?p.resetButton(s->profile,s->block,slot):p.applyButton(s->profile,s->block,slot,a);
        s->block=expected;if(changed){s->undoAction=previous;s->undoRow=validButtonAction(previous)?static_cast<int>(s->selected):-1;}matrixPopulate(w,*s);buttonPopulate(w,*s);set(w,IDC_RESULT,changed?L"Asignación guardada.":L"Sin cambios.");return TRUE;
    }catch(const std::exception& e){if(io)buttonsEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+(io?L". Pulsa nuevamente la pestaña.":L""));return TRUE;}
}

}

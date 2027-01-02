#include "MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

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
        if(!aj159apexcontrol::confirmRestore(w,L"Restaurar de fábrica",mode,L"Todos los ajustes personalizados del mouse y sus ocho perfiles.",L"La pantalla de la base, que se gestiona por separado."))return 0;
        SendMessageW(combo,CB_SETCURSEL,static_cast<WPARAM>(-1),0);
        invalidateMousePages();

        const auto old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
        try{
            const auto done=aj159apexcontrol::restoreFactory(mode);show(done);if(aj159apexcontrol::supportsRate(mode))selectRate(1000);
            SetCursor(old);aj159apexcontrol::uiMessage(w,done.c_str(),L"Restauración completada",MB_OK|MB_ICONINFORMATION);PostMessageW(w,Refresh,0,0);
        }catch(const std::exception& e){
            const auto error=widen(e.what());show(L"ERROR: "+error);SetCursor(old);
            aj159apexcontrol::uiMessage(w,error.c_str(),L"No se completó la restauración",MB_OK|MB_ICONERROR);
        }
        return 0;
    }
    case Apply:{auto i=SendMessageW(combo,CB_GETCURSEL,0,0);if(i<0){show(L"Selecciona primero una frecuencia.");return 0;}wchar_t value[16]{};if(SendMessageW(combo,CB_GETLBTEXT,i,reinterpret_cast<LPARAM>(value))>0){const int hz=static_cast<int>(wcstol(value,nullptr,10));if(active&&aj159apexcontrol::supportsRate(*active,hz))perform(L"--set-rate",hz);}return 0;}
    }break;
case WM_DESTROY:created=false;set_loading_animation(w,false);if(startupWorker.joinable())startupWorker.join();notice.close();for(auto& p:pages)aj159apexcontrol::destroyEditorPage(p);pageScroll.destroy();header.destroy();if(notifications)UnregisterDeviceNotification(notifications);PostQuitMessage(0);return 0;}return DefWindowProcW(w,m,wp,lp);}

}

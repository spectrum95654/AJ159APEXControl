#include "../SettingsInternal.hpp"


namespace aj159apexcontrol::settings {

INT_PTR CALLBACK generalDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){
        styleEditorPage(w);
        s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);
        for(int id:{IDC_GEN_SLEEP_BT,IDC_GEN_SLEEP_RF})SendDlgItemMessageW(w,id,EM_SETLIMITTEXT,5,0);
        for(int id:{IDC_GEN_DOUBLE,IDC_GEN_BTNWHEEL})SendDlgItemMessageW(w,id,EM_SETLIMITTEXT,3,0);
        generalEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Leyendo configuración...");
        PostMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;
    }
    if(msg==WM_CLOSE){return TRUE;}
    if(!s)return FALSE;
    if(msg==WM_HSCROLL){
        if(reinterpret_cast<HWND>(lp)==GetDlgItem(w,IDC_GEN_DEBOUNCE))sliderLabel(w,IDC_GEN_DEBOUNCE,IDC_GEN_DEBOUNCE_VALUE);
        else if(reinterpret_cast<HWND>(lp)==GetDlgItem(w,IDC_GEN_SCROLL))sliderLabel(w,IDC_GEN_SCROLL,IDC_GEN_SCROLL_VALUE);
        if(s->loaded&&LOWORD(wp)!=TB_THUMBTRACK)SendMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_APPLY,BN_CLICKED),0);
        return TRUE;
    }
    if(msg!=WM_COMMAND)return FALSE;
    const int id=LOWORD(wp);if(id==IDCANCEL){return TRUE;}
    if(s->loaded&&((HIWORD(wp)==CBN_SELCHANGE&&(id==IDC_GEN_LOD||id==IDC_GEN_SLEEP_BT||id==IDC_GEN_SLEEP_RF))||(HIWORD(wp)==BN_CLICKED&&(id==IDC_GEN_RIPPLE||id==IDC_GEN_STRAIGHT))||(HIWORD(wp)==EN_KILLFOCUS&&(id==IDC_GEN_DOUBLE||id==IDC_GEN_BTNWHEEL)))){SendMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_APPLY,BN_CLICKED),0);return TRUE;}
    if(id==IDC_MENU_PROFILE&&s->loaded){editorActionMenu(w,id,{IDC_PROFILE_EXPORT_ONE,IDC_PROFILE_IMPORT_ONE,IDC_GEN_EXPORT,IDC_GEN_IMPORT});return TRUE;}
    if(id==IDC_MENU_BACKUP&&s->loaded){editorActionMenu(w,id,{IDC_PROFILE_BACKUP,IDC_PROFILE_RESTORE});return TRUE;}
    if(id==IDC_PROFILE_EXPORT_ONE||id==IDC_PROFILE_IMPORT_ONE){if(!s->loaded)return TRUE;try{if(s->mode==Mode::Bluetooth)throw std::runtime_error("Usa USB o 2.4 GHz.");const bool save=id==IDC_PROFILE_EXPORT_ONE;auto path=backupPath(w,save,true);if(path.empty())return TRUE;ProfileData data;if(!save){std::ifstream f(std::filesystem::path(path),std::ios::binary);std::vector<std::uint8_t> bytes(4+3*64);f.read(reinterpret_cast<char*>(bytes.data()),bytes.size());if(!f||f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Longitud AJF inválida.");data=deserializeSingleProfile(bytes);if(uiMessage(GetAncestor(w,GA_ROOTOWNER),L"Importar parámetros, DPI y botones al perfil activo. Las referencias de macro se conservan, pero no se reemplazan los slots compartidos. Puede quedar parcialmente aplicado si hay un error. ¿Continuar?",L"Importar perfil",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return TRUE;}generalEnabled(w,*s,false);WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);const auto target=s->block[8];if(p.readBlock()[8]!=target)throw std::runtime_error("Perfil cambiado; actualiza.");if(save){auto bytes=serializeSingleProfile(readProfile(p,target));std::ofstream f(std::filesystem::path(path),std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());if(!f)throw std::runtime_error("No se guardó el perfil.");}else restoreSingleProfile(p,s->mode,data,target);s->block=p.readBlock();generalPopulate(w,*s);set(w,IDC_RESULT,save?L"Perfil AJF guardado; slots de macro no incluidos.":L"Perfil importado con relecturas.");PostMessageW(GetAncestor(w,GA_ROOT),PageChanged,0,0);}catch(const std::exception& e){generalEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+L". Pulsa nuevamente la pestaña.");}return TRUE;}
    if(id==IDC_PROFILE_BACKUP||id==IDC_PROFILE_RESTORE||id==IDC_PROFILE_COPY){if(!s->loaded)return TRUE;try{
        if(s->mode==Mode::Bluetooth)throw std::runtime_error("Usa USB o 2.4 GHz para operaciones de perfiles y respaldo integral.");
        auto owner=GetAncestor(w,GA_ROOTOWNER);TargetState target{s->block[8],0};std::wstring path;ProfileBackup backup;
        if(id==IDC_PROFILE_COPY){if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_PROFILE_TARGET),owner,targetDialog,reinterpret_cast<LPARAM>(&target))!=IDOK)return TRUE;}
        else {path=backupPath(w,id==IDC_PROFILE_BACKUP);if(path.empty())return TRUE;if(id==IDC_PROFILE_RESTORE){std::ifstream f(std::filesystem::path(path),std::ios::binary);std::vector<std::uint8_t> data(5+8*3*64+MacroSlots*256);f.read(reinterpret_cast<char*>(data.data()),data.size());if(!f||f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Longitud AJB inválida.");backup=deserializeProfileBackup(data);}}
        if(id==IDC_PROFILE_RESTORE?!confirmRestore(owner,L"Restaurar respaldo",s->mode,L"Parámetros, DPI, botones y macros de los ocho perfiles. Los slots vacíos pueden borrarse.",L"El archivo de respaldo. Si la operación falla, revisa el estado del mouse."):uiMessage(owner,id==IDC_PROFILE_BACKUP?L"Se seleccionarán temporalmente los ocho perfiles y se leerán 20 slots. Guarda los cambios pendientes antes de continuar.":L"Se copiarán parámetros, DPI y botones al destino. Los slots de macro son compartidos. No es una transacción atómica.",L"Operación de perfiles",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return TRUE;
        generalEnabled(w,*s,false);WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);if(p.readBlock()[8]!=target.from)throw std::runtime_error("El perfil activo cambió; actualiza.");
        if(id==IDC_PROFILE_BACKUP){auto data=serializeProfileBackup(readProfileBackup(p));std::ofstream f(std::filesystem::path(path),std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(data.data()),data.size());if(!f)throw std::runtime_error("No se guardó el respaldo.");}
        else if(id==IDC_PROFILE_COPY)copyProfile(p,s->mode,target.from,target.to);else restoreProfileBackup(p,s->mode,backup);
        s->block=p.readBlock();generalPopulate(w,*s);set(w,IDC_RESULT,id==IDC_PROFILE_BACKUP?L"Respaldo AJB guardado.":L"Operación completada con relecturas.");PostMessageW(GetAncestor(w,GA_ROOT),PageChanged,0,0);
        }catch(const std::exception& e){generalEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+L". Pulsa nuevamente la pestaña; no hay reversión automática de escrituras.");}return TRUE;}
    if(id==IDC_GEN_EXPORT||id==IDC_GEN_IMPORT){if(!s->loaded)return TRUE;try{auto path=parameterPath(w,id==IDC_GEN_EXPORT);if(path.empty())return TRUE;if(id==IDC_GEN_EXPORT){auto v=generalValues(w,*s);buildGeneralWrite(s->block,v);std::ofstream f(std::filesystem::path(path),std::ios::trunc);f<<"AJAPEX-PARAMETERS-1\n";for(auto n:v)f<<n<<'\n';if(!f)throw std::runtime_error("No se pudo exportar.");set(w,IDC_RESULT,L"Parámetros exportados. No incluye DPI, botones ni macros.");}else{std::ifstream f{std::filesystem::path(path)};std::string header;std::getline(f,header);if(header!="AJAPEX-PARAMETERS-1")throw std::runtime_error("Archivo de parámetros inválido.");GeneralValues v{};for(auto& n:v)if(!(f>>n))throw std::runtime_error("Archivo incompleto.");std::string extra;if(f>>extra)throw std::runtime_error("Datos adicionales inesperados.");v[1]=settingValue(s->block,Setting::Profile);if(uiMessage(GetAncestor(w,GA_ROOTOWNER),L"¿Aplicar los parámetros importados al perfil activo?",L"Importar parámetros",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES){stageParameters(w,*s,v);SendMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_APPLY,BN_CLICKED),0);}}}catch(const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}return TRUE;}
    if(id==IDC_RESET_PARAMETERS){
        if(!s->loaded)return TRUE;
        if(!confirmRestore(GetAncestor(w,GA_ROOTOWNER),L"Restaurar parámetros",s->mode,L"Los parámetros del perfil activo.",L"Perfil activo, frecuencia de sondeo, DPI y botones."))return TRUE;
        try{WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);Block verified{};const bool changed=p.resetParameters(s->block,&verified);s->block=verified;generalPopulate(w,*s);set(w,IDC_RESULT,changed?L"Parámetros restaurados.":L"Sin cambios.");PostMessageW(GetAncestor(w,GA_ROOT),PageChanged,0,0);}catch(const std::exception& e){generalEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+L". Pulsa nuevamente la pestaña.");}return TRUE;
    }
    if(id!=IDC_READ&&id!=IDC_APPLY)return FALSE;
    if(id==IDC_APPLY&&!s->loaded)return TRUE;
    GeneralValues draft{};
    if(id==IDC_APPLY){try{draft=generalValues(w,*s);buildGeneralWrite(s->block,draft);}catch(const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));return TRUE;}}
    WaitCursor cursor;
    try{
        OperationLock lock;Hid h(s->mode);Protocol p(h);
        if(id==IDC_READ){generalEnabled(w,*s,false);s->block=p.readBlock();generalPopulate(w,*s);set(w,IDC_RESULT,L"");}
        else {Block verified{};const bool changed=p.applyGeneral(s->block,draft,&verified);s->block=verified;generalPopulate(w,*s);set(w,IDC_RESULT,changed?L"Parámetros guardados.":L"Sin cambios.");PostMessageW(GetAncestor(w,GA_ROOT),PageChanged,0,0);}
    }catch(const std::exception& e){generalEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Configuración sin verificar. Pulsa nuevamente la pestaña.");set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}
    return TRUE;
}

}

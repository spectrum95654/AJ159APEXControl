#include "NativeUi.h"
#include "Text.h"
#include "Settings.h"
#include "Resource.h"
#include "Hid.h"
#include "DeviceManager.h"
#include <algorithm>
#include <array>
#include <sstream>
#include <iomanip>
#include <string>
#include <cwchar>
#include <commdlg.h>
#include <commctrl.h>
namespace aj159apexcontrol {
namespace {
struct State { Mode mode; Editor editor; Block block{}; unsigned profile=0; bool loaded=false; DpiTable dpi{}; };
struct Preset {const wchar_t* label; ButtonAction action;};
constexpr Preset presets[]={
    {L"Personalizado (4 bytes HEX)",{}},{L"Deshabilitar",{0,0,0,0}},
    {L"Clic izquierdo",{1,0,0xF0,0}},{L"Clic derecho",{1,0,0xF1,0}},{L"Clic central",{1,0,0xF2,0}},
    {L"Atrás",{1,0,0xF3,0}},{L"Adelante",{1,0,0xF4,0}},
    {L"Silenciar",{3,0,0xE2,0}},{L"Subir volumen",{3,0,0xE9,0}},{L"Bajar volumen",{3,0,0xEA,0}},
    {L"Pista anterior",{3,0,0xB6,0}},{L"Pista siguiente",{3,0,0xB5,0}},{L"Reproducir / pausa",{3,0,0xCD,0}},{L"Detener reproducción",{3,0,0xB7,0}},
    {L"Calculadora",{3,0,0x92,1}},{L"Correo",{3,0,0x8A,1}},{L"Mi PC",{3,0,0x94,1}},{L"Buscar",{3,0,0x21,2}},{L"Inicio navegador",{3,0,0x23,2}},{L"Atrás navegador",{3,0,0x24,2}},{L"Actualizar navegador",{3,0,0x27,2}},
    {L"Cuenta regresiva (experimental)",{0x0A,24,0,0}},
    {L"DPI Cycle",{0x14,0,0,0}},{L"DPI +",{0x14,0,1,0}},{L"DPI -",{0x14,0,2,0}},
    {L"Tecla A",{0,4,0,0}},{L"Ctrl+C",{0,0xE0,6,0}},{L"Ctrl+Shift+Esc",{0,0xE0,0xE1,0x29}},
    {L"Rapid-fire A (100 ms, 10 rep.)",{0x0B,4,100,10}}
};
constexpr unsigned presetCount=sizeof(presets)/sizeof(presets[0]);
constexpr unsigned macroActionCount=60;
ButtonAction presetAction(unsigned i){if(i<presetCount)return presets[i].action;const auto n=i-presetCount;return {9,static_cast<std::uint8_t>(n%3),static_cast<std::uint8_t>(n/3),0};}
void set(HWND w,int id,const std::wstring& s){SetDlgItemTextW(w,id,s.c_str());}
void add(HWND w,int id,const wchar_t* s){SendDlgItemMessageW(w,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));}
void select(HWND w,int id,unsigned i){SendDlgItemMessageW(w,id,CB_SETCURSEL,i,0);}
unsigned index(HWND w,int id,unsigned count){auto i=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);if(i<0||static_cast<unsigned>(i)>=count)throw std::runtime_error("Selección inválida.");return static_cast<unsigned>(i);}
std::wstring get(HWND w,int id){wchar_t b[128]{};GetDlgItemTextW(w,id,b,128);return b;}
std::wstring hex(unsigned v,unsigned width){std::wostringstream o;o<<std::uppercase<<std::hex<<std::setw(width)<<std::setfill(L'0')<<v;return o.str();}
void chooseDpiColor(HWND w,State& s,unsigned row){
    const auto rgb=s.dpi[row].rgb;
    static std::array<COLORREF,16> custom{};
    CHOOSECOLORW cc{};cc.lStructSize=sizeof(cc);cc.hwndOwner=w;
    cc.rgbResult=RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);
    cc.lpCustColors=custom.data();cc.Flags=CC_RGBINIT|CC_FULLOPEN;
    if(ChooseColorW(&cc)){
        s.dpi[row].rgb=(unsigned(GetRValue(cc.rgbResult))<<16)|(unsigned(GetGValue(cc.rgbResult))<<8)|unsigned(GetBValue(cc.rgbResult));
        set(w,IDC_DPI_RGB_BASE+row,L"#"+hex(s.dpi[row].rgb,6));
    }else if(CommDlgExtendedError()!=0)throw std::runtime_error("No se pudo abrir el selector de colores.");
}
std::wstring actionText(const ButtonAction& a){std::wstring s;for(auto v:a){if(!s.empty())s+=L" ";s+=hex(v,2);}return s;}
ButtonAction parseAction(HWND w){std::wistringstream in(get(w,IDC_VALUE));std::wstring token;ButtonAction a{};for(auto& v:a){if(!(in>>token)||token.size()!=2||token.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos)throw std::runtime_error("Introduce exactamente 4 bytes HEX, separados por espacios.");v=static_cast<std::uint8_t>(std::stoul(token,nullptr,16));}if(in>>token)throw std::runtime_error("Demasiados bytes.");if(!validButtonAction(a))throw std::runtime_error("Asignación no validada. Usa una acción conocida.");return a;}
struct WaitCursor { HCURSOR old=SetCursor(LoadCursorW(nullptr,IDC_WAIT)); ~WaitCursor(){SetCursor(old);} };
std::wstring editorContext(Mode mode,const Block& d3){
    auto text=std::wstring(modeName(mode))+L" | Perfil "+std::to_wstring(d3[8]+1);
    if(supportsRate(mode))text+=L" | Frecuencia almacenada: "+std::to_wstring(decode(d3))+L" Hz";
    return text;
}
bool checked(HWND w,int id){return IsDlgButtonChecked(w,id)==BST_CHECKED;}
void dpiRowEnabled(HWND w,unsigned i,bool loaded){
    const auto on=loaded&&checked(w,IDC_DPI_ENABLED_BASE+i);
    for(int base:{IDC_DPI_X_BASE,IDC_DPI_Y_BASE,IDC_DPI_ACTIVE_BASE})EnableWindow(GetDlgItem(w,base+i),on);
    for(int base:{IDC_DPI_ENABLED_BASE,IDC_DPI_RGB_BASE})EnableWindow(GetDlgItem(w,base+i),loaded);
}
void dpiEnabled(HWND w,State& s,bool enabled){
    s.loaded=enabled;
    for(unsigned i=0;i<8;++i)dpiRowEnabled(w,i,enabled);
    EnableWindow(GetDlgItem(w,IDC_APPLY),enabled);
}
void dpiPopulate(HWND w,State& s){
    s.dpi=readDpiTable(s.block);
    for(unsigned i=0;i<8;++i){
        const auto& row=s.dpi[i];
        CheckDlgButton(w,IDC_DPI_ENABLED_BASE+i,(row.x||row.y)?BST_CHECKED:BST_UNCHECKED);
        CheckDlgButton(w,IDC_DPI_ACTIVE_BASE+i,s.block[2]==i&&row.x&&row.y?BST_CHECKED:BST_UNCHECKED);
        set(w,IDC_DPI_X_BASE+i,std::to_wstring(row.x));set(w,IDC_DPI_Y_BASE+i,std::to_wstring(row.y));
        set(w,IDC_DPI_RGB_BASE+i,L"#"+hex(row.rgb,6));
    }
    dpiEnabled(w,s,true);
}
unsigned dpiNumber(HWND w,int id){
    const auto text=get(w,id);
    if(text.empty()||text.size()>5||text.find_first_not_of(L"0123456789")!=std::wstring::npos)throw std::runtime_error("Introduce valores DPI numéricos.");
    return static_cast<unsigned>(std::stoul(text));
}
DpiTable dpiDraft(HWND w,const State& s,unsigned& active){
    auto values=s.dpi;active=8;
    for(unsigned i=0;i<8;++i){
        if(checked(w,IDC_DPI_ENABLED_BASE+i)){
            values[i].x=dpiNumber(w,IDC_DPI_X_BASE+i);values[i].y=dpiNumber(w,IDC_DPI_Y_BASE+i);
            if(!values[i].x||!values[i].y)throw std::runtime_error("Nivel "+std::to_string(i+1)+": introduce DPI X e Y mayores que cero.");
        }else values[i].x=values[i].y=0;
        if(checked(w,IDC_DPI_ACTIVE_BASE+i)){
            if(active!=8)throw std::runtime_error("Selecciona un único nivel activo.");
            active=i;
        }
    }
    if(active==8||!values[active].x||!values[active].y)throw std::runtime_error("Selecciona un nivel habilitado como activo.");
    return values;
}
INT_PTR CALLBACK dpiDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){
        preferRoundedCorners(w);
        s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);
        for(unsigned i=0;i<8;++i)for(int base:{IDC_DPI_X_BASE,IDC_DPI_Y_BASE})SendDlgItemMessageW(w,base+i,EM_SETLIMITTEXT,5,0);
        dpiEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Leyendo dispositivo...");PostMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;
    }
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND||!s)return FALSE;
    const int id=LOWORD(wp);if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
    if(HIWORD(wp)!=BN_CLICKED)return FALSE;
    if(id==IDC_READ){
        try{
            dpiEnabled(w,*s,false);WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);
            const auto d3=p.readBlock();s->profile=d3[8];s->block=p.readProbe(Probe::Dpi,s->profile);
            if(s->block[0]!=0xD4||s->block[1]!=s->profile||s->block==probeRequest(Probe::Dpi,s->profile)||p.readBlock()[8]!=s->profile)throw std::runtime_error("D4 inválido o perfil cambiado.");
            set(w,IDC_CONTEXT,editorContext(s->mode,d3));dpiPopulate(w,*s);set(w,IDC_RESULT,L"Modifica los niveles y pulsa Aplicar cambios.");
        }catch(const std::exception& e){dpiEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Sin lectura válida.");set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}
        return TRUE;
    }
    if(!s->loaded)return FALSE;
    if(id>=IDC_DPI_ENABLED_BASE&&id<IDC_DPI_ENABLED_BASE+8){
        const auto i=static_cast<unsigned>(id-IDC_DPI_ENABLED_BASE);
        if(!checked(w,id))CheckDlgButton(w,IDC_DPI_ACTIVE_BASE+i,BST_UNCHECKED);
        dpiRowEnabled(w,i,true);return TRUE;
    }
    if(id>=IDC_DPI_ACTIVE_BASE&&id<IDC_DPI_ACTIVE_BASE+8){
        // Checkbox appearance, mutually exclusive selection. No hardware writes.
        const auto i=static_cast<unsigned>(id-IDC_DPI_ACTIVE_BASE);
        for(unsigned j=0;j<8;++j)CheckDlgButton(w,IDC_DPI_ACTIVE_BASE+j,j==i?BST_CHECKED:BST_UNCHECKED);
        return TRUE;
    }
    if(id>=IDC_DPI_RGB_BASE&&id<IDC_DPI_RGB_BASE+8){
        try{chooseDpiColor(w,*s,static_cast<unsigned>(id-IDC_DPI_RGB_BASE));}catch(const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}return TRUE;
    }
    if(id!=IDC_APPLY)return FALSE;
    DpiTable values{};unsigned active=8;
    try{values=dpiDraft(w,*s,active);buildDpiTableWrite(s->block,s->profile,values,active);}
    catch(const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));return TRUE;}
    try{
        WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);Block verified{};
        const bool changed=p.applyDpiTable(s->block,values,active,&verified);
        s->block=verified;dpiPopulate(w,*s);set(w,IDC_RESULT,changed?L"VERIFICADO por relectura. Tabla actualizada.":L"Sin cambios; no se envió escritura.");
    }catch(const std::exception& e){dpiEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+L"\r\nVuelve a leer antes de escribir.");}
    return TRUE;
}
void buttonPopulate(HWND w,const State& s){
    if(!s.loaded)return;
    const auto i=index(w,IDC_ITEM,4);
    ButtonAction a{};std::copy_n(s.block.begin()+4*(i+1),4,a.begin());set(w,IDC_VALUE,actionText(a));
    unsigned preset=0;for(unsigned j=1;j<presetCount+macroActionCount;++j)if(a==presetAction(j)){preset=j;break;}
    select(w,IDC_ACTION,preset);
}
void buttonsEnabled(HWND w,State& s,bool enabled){s.loaded=enabled;for(int id:{IDC_ITEM,IDC_ACTION,IDC_VALUE,IDC_APPLY})EnableWindow(GetDlgItem(w,id),enabled);}
INT_PTR CALLBACK buttonDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){
        preferRoundedCorners(w);
        s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);SetWindowTextW(w,L"Asignaciones de botones");
        for(auto name:{L"Clic derecho (slot 1)",L"Clic central (slot 2)",L"Lateral delantero (slot 3)",L"Lateral trasero (slot 4)"})add(w,IDC_ITEM,name);
        for(const auto& preset:presets)add(w,IDC_ACTION,preset.label);
        for(unsigned n=0;n<20;++n)for(auto mode:{L"Repeticiones",L"Alternar",L"Mientras se pulsa"}){const auto label=L"Macro "+std::to_wstring(n+1)+L" — "+mode;add(w,IDC_ACTION,label.c_str());}
        select(w,IDC_ITEM,0);select(w,IDC_ACTION,0);SendDlgItemMessageW(w,IDC_VALUE,EM_SETLIMITTEXT,48,0);
        set(w,IDC_HINT,L"Selecciona un botón y una acción, o introduce 4 bytes HEX. El clic izquierdo está protegido.");
        buttonsEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Leyendo dispositivo...");PostMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;
    }
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND||!s)return FALSE;
    const int id=LOWORD(wp),notify=HIWORD(wp);if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
    try{
        if(id==IDC_ITEM&&notify==CBN_SELCHANGE){buttonPopulate(w,*s);return TRUE;}
        if(id==IDC_ACTION&&notify==CBN_SELCHANGE&&s->loaded){const auto i=index(w,IDC_ACTION,presetCount+macroActionCount);if(i)set(w,IDC_VALUE,actionText(presetAction(i)));return TRUE;}
        if(id!=IDC_READ&&id!=IDC_APPLY)return FALSE;
        if(id==IDC_APPLY&&!s->loaded)return TRUE;
        WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);
        if(id==IDC_READ){
            buttonsEnabled(w,*s,false);const auto d3=p.readBlock();s->profile=d3[8];const auto b=p.readStableButtons(s->profile);
            if(!b.consistent||p.readBlock()[8]!=s->profile)throw std::runtime_error("D0 inconsistente o perfil cambiado.");
            s->block=b.block;set(w,IDC_CONTEXT,editorContext(s->mode,d3));buttonsEnabled(w,*s,true);buttonPopulate(w,*s);set(w,IDC_RESULT,L"Selecciona una acción y pulsa Aplicar cambio.");return TRUE;
        }
        const auto i=index(w,IDC_ITEM,4);const auto action=parseAction(w);
        if((action[0]==9||action[0]==0x0A)&&s->mode==Mode::Bluetooth)throw std::runtime_error("Esta asignación experimental aún no está habilitada por BLE.");
        if((action[0]==9||action[0]==0x0A)&&MessageBoxW(w,L"Asignación experimental. Para macros, configura primero el contenido del slot. ¿Continuar?",L"Confirmación",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return TRUE;
        const bool changed=p.applyButton(s->profile,s->block,i+1,action);
        buttonsEnabled(w,*s,false);set(w,IDC_RESULT,changed?L"VERIFICADO por relectura. Pulsa Leer dispositivo antes de otra escritura.":L"Sin cambios. Pulsa Leer dispositivo.");return TRUE;
    }catch(const std::exception& e){buttonsEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+L"\r\nVuelve a leer antes de escribir.");return TRUE;}
}
// Native controls represent the same eight D3 fields as the protocol.
constexpr int generalIds[]={IDC_GEN_DEBOUNCE,IDC_GEN_PROFILE,IDC_GEN_SCROLL,IDC_GEN_RIPPLE,IDC_GEN_LOD,IDC_GEN_STRAIGHT,IDC_GEN_SLEEP_BT,IDC_GEN_SLEEP_RF};
void generalEnabled(HWND w,State& s,bool enabled){
    s.loaded=enabled;
    for(int id:generalIds)EnableWindow(GetDlgItem(w,id),enabled);
    EnableWindow(GetDlgItem(w,IDC_APPLY),enabled);
}
void option(HWND w,int id,const std::wstring& label,unsigned value){
    const auto row=SendDlgItemMessageW(w,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
    if(row<0||SendDlgItemMessageW(w,id,CB_SETITEMDATA,row,value)==CB_ERR)throw std::runtime_error("No se pudo cargar una opción.");
}
void selectOption(HWND w,int id,unsigned value){
    const auto count=SendDlgItemMessageW(w,id,CB_GETCOUNT,0,0);
    for(LRESULT i=0;i<count;++i)if(SendDlgItemMessageW(w,id,CB_GETITEMDATA,i,0)==static_cast<LRESULT>(value)){select(w,id,static_cast<unsigned>(i));return;}
    // Preserve existing values outside the tested range, without inventing writable options.
    option(w,id,L"Actual (sin validar): "+std::to_wstring(value),value);
    select(w,id,static_cast<unsigned>(count));
}
unsigned optionValue(HWND w,int id){
    const auto row=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);
    const auto value=row==CB_ERR?CB_ERR:SendDlgItemMessageW(w,id,CB_GETITEMDATA,row,0);
    if(value<0)throw std::runtime_error("Selecciona una opción válida.");
    return static_cast<unsigned>(value);
}
void sliderLabel(HWND w,int id,int label){set(w,label,std::to_wstring(SendDlgItemMessageW(w,id,TBM_GETPOS,0,0))+L" ms");}
void sliderValue(HWND w,int id,int label,unsigned value,unsigned max){
    SendDlgItemMessageW(w,id,TBM_SETRANGEMIN,FALSE,value==0?0:1);
    SendDlgItemMessageW(w,id,TBM_SETRANGEMAX,TRUE,(std::max)(max,value));
    SendDlgItemMessageW(w,id,TBM_SETPOS,TRUE,value);
    sliderLabel(w,id,label);
}
void checkValue(HWND w,int id,unsigned value){
    SendDlgItemMessageW(w,id,BM_SETSTYLE,value>1?BS_AUTO3STATE:BS_AUTOCHECKBOX,TRUE);
    CheckDlgButton(w,id,value>1?BST_INDETERMINATE:value?BST_CHECKED:BST_UNCHECKED);
}
unsigned checkedValue(HWND w,int id,unsigned old){
    const auto state=IsDlgButtonChecked(w,id);
    return state==BST_INDETERMINATE?old:state==BST_CHECKED?1u:0u;
}
void generalPopulate(HWND w,State& s){
    for(int id:{IDC_GEN_PROFILE,IDC_GEN_LOD})SendDlgItemMessageW(w,id,CB_RESETCONTENT,0,0);
    for(unsigned i=0;i<8;++i)option(w,IDC_GEN_PROFILE,L"Perfil "+std::to_wstring(i+1),i);
    option(w,IDC_GEN_LOD,L"0,7 mm",0);option(w,IDC_GEN_LOD,L"1 mm",1);option(w,IDC_GEN_LOD,L"2 mm",2);
    selectOption(w,IDC_GEN_PROFILE,settingValue(s.block,Setting::Profile));
    selectOption(w,IDC_GEN_LOD,settingValue(s.block,Setting::Lod));
    set(w,IDC_GEN_SLEEP_BT,std::to_wstring(settingValue(s.block,Setting::SleepBluetooth)));
    set(w,IDC_GEN_SLEEP_RF,std::to_wstring(settingValue(s.block,Setting::SleepReceiver)));
    sliderValue(w,IDC_GEN_DEBOUNCE,IDC_GEN_DEBOUNCE_VALUE,settingValue(s.block,Setting::Debounce),10);
    sliderValue(w,IDC_GEN_SCROLL,IDC_GEN_SCROLL_VALUE,settingValue(s.block,Setting::Scroll),255);
    checkValue(w,IDC_GEN_RIPPLE,settingValue(s.block,Setting::Ripple));
    checkValue(w,IDC_GEN_STRAIGHT,settingValue(s.block,Setting::Straight));
    set(w,IDC_CONTEXT,std::wstring(modeName(s.mode))+L" | Perfil "+std::to_wstring(s.block[8]+1));
    generalEnabled(w,s,true);
}
unsigned sleepNumber(HWND w,int id,unsigned old){
    const auto text=get(w,id);
    if(text.empty()||text.size()>5||text.find_first_not_of(L"0123456789")!=std::wstring::npos)throw std::runtime_error("Introduce los segundos de suspensión con números.");
    const auto value=static_cast<unsigned>(std::stoul(text));
    if(value!=old&&!validSleep(value))throw std::runtime_error("Suspensión: 0, 20 o múltiplos de 60 hasta 3600 segundos.");
    return value;
}
GeneralValues generalValues(HWND w,const State& s){
    return {static_cast<unsigned>(SendDlgItemMessageW(w,IDC_GEN_DEBOUNCE,TBM_GETPOS,0,0)),
        optionValue(w,IDC_GEN_PROFILE),static_cast<unsigned>(SendDlgItemMessageW(w,IDC_GEN_SCROLL,TBM_GETPOS,0,0)),
        checkedValue(w,IDC_GEN_RIPPLE,settingValue(s.block,Setting::Ripple)),optionValue(w,IDC_GEN_LOD),
        checkedValue(w,IDC_GEN_STRAIGHT,settingValue(s.block,Setting::Straight)),sleepNumber(w,IDC_GEN_SLEEP_BT,settingValue(s.block,Setting::SleepBluetooth)),sleepNumber(w,IDC_GEN_SLEEP_RF,settingValue(s.block,Setting::SleepReceiver))};
}
INT_PTR CALLBACK generalDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){
        preferRoundedCorners(w);
        s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);
        for(int id:{IDC_GEN_SLEEP_BT,IDC_GEN_SLEEP_RF})SendDlgItemMessageW(w,id,EM_SETLIMITTEXT,5,0);
        generalEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Leyendo configuración...");
        PostMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;
    }
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(!s)return FALSE;
    if(msg==WM_HSCROLL){
        if(reinterpret_cast<HWND>(lp)==GetDlgItem(w,IDC_GEN_DEBOUNCE))sliderLabel(w,IDC_GEN_DEBOUNCE,IDC_GEN_DEBOUNCE_VALUE);
        else if(reinterpret_cast<HWND>(lp)==GetDlgItem(w,IDC_GEN_SCROLL))sliderLabel(w,IDC_GEN_SCROLL,IDC_GEN_SCROLL_VALUE);
        return TRUE;
    }
    if(msg!=WM_COMMAND)return FALSE;
    const int id=LOWORD(wp);if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
    if(id!=IDC_READ&&id!=IDC_APPLY)return FALSE;
    if(id==IDC_APPLY&&!s->loaded)return TRUE;
    GeneralValues draft{};
    if(id==IDC_APPLY){try{draft=generalValues(w,*s);buildGeneralWrite(s->block,draft);}catch(const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));return TRUE;}}
    WaitCursor cursor;
    try{
        OperationLock lock;Hid h(s->mode);Protocol p(h);
        if(id==IDC_READ){generalEnabled(w,*s,false);s->block=p.readBlock();generalPopulate(w,*s);set(w,IDC_RESULT,L"Lectura correcta. Cambia los ajustes y pulsa Aplicar cambios.");}
        else {Block verified{};const bool changed=p.applyGeneral(s->block,draft,&verified);s->block=verified;generalPopulate(w,*s);set(w,IDC_RESULT,changed?L"VERIFICADO por relectura.":L"Sin cambios; no se envió escritura.");}
    }catch(const std::exception& e){generalEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Configuración sin verificar. Pulsa Actualizar.");set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}
    return TRUE;
}
}
void openEditor(HWND owner,Mode mode,Editor editor){State state{mode,editor};if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(editor==Editor::General?IDD_GENERAL_EDITOR:editor==Editor::Dpi?IDD_DPI_EDITOR:IDD_EDITOR),owner,editor==Editor::General?generalDialog:editor==Editor::Dpi?dpiDialog:buttonDialog,reinterpret_cast<LPARAM>(&state))==-1)MessageBoxW(owner,L"No se pudo abrir el editor.",L"AJ159APEXControl",MB_OK|MB_ICONERROR);}
}

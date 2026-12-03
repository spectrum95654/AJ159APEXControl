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
struct State { Mode mode; Editor editor; Block block{}; unsigned profile=0; bool loaded=false; };
struct Preset {const wchar_t* label; ButtonAction action;};
constexpr Preset presets[]={
    {L"Personalizado (4 bytes HEX)",{}},{L"Deshabilitar",{0,0,0,0}},
    {L"Clic izquierdo",{1,0,0xF0,0}},{L"Clic derecho",{1,0,0xF1,0}},{L"Clic central",{1,0,0xF2,0}},
    {L"Atrás",{1,0,0xF3,0}},{L"Adelante",{1,0,0xF4,0}},
    {L"Silenciar",{3,0,0xE2,0}},{L"Subir volumen",{3,0,0xE9,0}},{L"Bajar volumen",{3,0,0xEA,0}},
    {L"DPI Cycle",{0x14,0,0,0}},{L"DPI +",{0x14,0,1,0}},{L"DPI -",{0x14,0,2,0}},
    {L"Tecla A",{0,4,0,0}},{L"Ctrl+C",{0,0xE0,6,0}},{L"Ctrl+Shift+Esc",{0,0xE0,0xE1,0x29}},
    {L"Rapid-fire A (100 ms, 10 rep.)",{0x0B,4,100,10}}
};
void set(HWND w,int id,const std::wstring& s){SetDlgItemTextW(w,id,s.c_str());}
void add(HWND w,int id,const wchar_t* s){SendDlgItemMessageW(w,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));}
void select(HWND w,int id,unsigned i){SendDlgItemMessageW(w,id,CB_SETCURSEL,i,0);}
unsigned index(HWND w,int id,unsigned count){auto i=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);if(i<0||static_cast<unsigned>(i)>=count)throw std::runtime_error("Selección inválida.");return static_cast<unsigned>(i);}
std::wstring get(HWND w,int id){wchar_t b[128]{};GetDlgItemTextW(w,id,b,128);return b;}
unsigned rgbValue(HWND w){auto s=get(w,IDC_EXTRA);if(s.size()==7&&s[0]==L'#')s.erase(0,1);if(s.size()!=6||s.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos)throw std::runtime_error("RGB: seis dígitos hexadecimales RRGGBB.");return static_cast<unsigned>(std::stoul(s,nullptr,16));}
std::wstring hex(unsigned v,unsigned width){std::wostringstream o;o<<std::uppercase<<std::hex<<std::setw(width)<<std::setfill(L'0')<<v;return o.str();}
void chooseDpiColor(HWND w){
    const auto rgb=rgbValue(w);
    static std::array<COLORREF,16> custom{};
    CHOOSECOLORW cc{};cc.lStructSize=sizeof(cc);cc.hwndOwner=w;
    cc.rgbResult=RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);
    cc.lpCustColors=custom.data();cc.Flags=CC_RGBINIT|CC_FULLOPEN;
    if(ChooseColorW(&cc)){
        const auto color=(unsigned(GetRValue(cc.rgbResult))<<16)|(unsigned(GetGValue(cc.rgbResult))<<8)|unsigned(GetBValue(cc.rgbResult));
        set(w,IDC_EXTRA,hex(color,6));
    }else if(CommDlgExtendedError()!=0){throw std::runtime_error("No se pudo abrir el selector de colores.");}
}
std::wstring actionText(const ButtonAction& a){std::wstring s;for(auto v:a){if(!s.empty())s+=L" ";s+=hex(v,2);}return s;}
ButtonAction parseAction(HWND w){std::wistringstream in(get(w,IDC_VALUE));std::wstring token;ButtonAction a{};for(auto& v:a){if(!(in>>token)||token.size()!=2||token.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos)throw std::runtime_error("Introduce exactamente 4 bytes HEX, separados por espacios.");v=static_cast<std::uint8_t>(std::stoul(token,nullptr,16));}if(in>>token)throw std::runtime_error("Demasiados bytes.");if(!validButtonAction(a))throw std::runtime_error("Asignación no validada. Usa una acción conocida.");return a;}
unsigned selectedLevel(HWND w){
    const auto i=SendDlgItemMessageW(w,IDC_DPI_LEVELS,LB_GETCURSEL,0,0);
    return i>=0&&i<8?static_cast<unsigned>(i):0;
}
unsigned dpiColor(const Block& b,unsigned i){return (unsigned(b[40+3*i])<<16)|(unsigned(b[41+3*i])<<8)|b[42+3*i];}
void dpiTable(HWND w,const State& s,unsigned selected){
    const auto list=GetDlgItem(w,IDC_DPI_LEVELS);
    SendMessageW(list,WM_SETREDRAW,FALSE,0);
    SendMessageW(list,LB_RESETCONTENT,0,0);
    for(unsigned i=0;i<8;++i){
        auto line=L"Nivel "+std::to_wstring(i+1)+L"\t";
        if(s.loaded){
            const auto x=readLe16(s.block,8+2*i),y=readLe16(s.block,24+2*i);
            const wchar_t* status=(!x&&!y)?L"Deshabilitado":(!x||!y)?L"Inconsistente":s.block[2]==i?L"Activo":L"Habilitado";
            line+=std::to_wstring(x)+L"\t"+std::to_wstring(y)+L"\t#"+hex(dpiColor(s.block,i),6)+L"\t"+status;
        }else line+=L"—\t—\t—\tSin lectura";
        SendMessageW(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(line.c_str()));
    }
    SendMessageW(list,LB_SETCURSEL,selected,0);
    SendMessageW(list,WM_SETREDRAW,TRUE,0);
    InvalidateRect(list,nullptr,TRUE);
}
void invalidate(HWND w,State& s){
    s.loaded=false;EnableWindow(GetDlgItem(w,IDC_APPLY),FALSE);EnableWindow(GetDlgItem(w,IDC_COLOR_PICK),FALSE);
    if(s.editor==Editor::Dpi){
        dpiTable(w,s,selectedLevel(w));
        set(w,IDC_VALUE,L"");set(w,IDC_EXTRA,L"");CheckDlgButton(w,IDC_SELECT,BST_UNCHECKED);
        for(int id:{IDC_VALUE,IDC_EXTRA,IDC_SELECT})EnableWindow(GetDlgItem(w,id),FALSE);
    }
}
void visible(HWND w,int id,bool yes){ShowWindow(GetDlgItem(w,id),yes?SW_SHOW:SW_HIDE);}
void populate(HWND w,State& s){
    if(!s.loaded)return;
    const unsigned i=s.editor==Editor::Dpi?selectedLevel(w):index(w,IDC_ITEM,4);
    if(s.editor==Editor::Dpi){unsigned d=readLe16(s.block,8+2*i);set(w,IDC_VALUE,std::to_wstring(d)+L"/"+std::to_wstring(readLe16(s.block,24+2*i)));unsigned rgb=dpiColor(s.block,i);set(w,IDC_EXTRA,hex(rgb,6));CheckDlgButton(w,IDC_SELECT,s.block[2]==i?BST_CHECKED:BST_UNCHECKED);set(w,IDC_HINT,L"8 niveles. X/Y (ej. 800/1200); 0/0 = desactivar. 400-12800, paso 50. Los colores pueden afectar otros perfiles.");}
    else{ButtonAction a{};std::copy_n(s.block.begin()+4*(i+1),4,a.begin());set(w,IDC_VALUE,actionText(a));unsigned p=0;for(unsigned j=1;j<sizeof(presets)/sizeof(presets[0]);++j)if(a==presets[j].action){p=j;break;}select(w,IDC_ACTION,p);set(w,IDC_HINT,L"HEX: 00 K1 K2 K3 (teclado); 0B K intervalo rep. (Rapid-fire). Izquierdo protegido.");}
}
void load(HWND w,State& s,Protocol& p){
    const auto d3=p.readBlock();s.profile=d3[8];
    if(s.editor==Editor::Dpi){s.block=p.readProbe(Probe::Dpi,s.profile);if(s.block[0]!=0xD4||s.block[1]!=s.profile||s.block[2]>7)throw std::runtime_error("D4 inválido.");}
    else{auto b=p.readStableButtons(s.profile);if(!b.consistent)throw std::runtime_error("D0 inconsistente.");s.block=b.block;}
    if(p.readBlock()[8]!=s.profile)throw std::runtime_error("El perfil cambió durante la lectura.");
    const auto mode=modeName(s.mode);
    std::wstring context=std::wstring(mode)+L" | Perfil "+std::to_wstring(s.profile+1);
    if(supportsRate(s.mode))context+=L" | Frecuencia almacenada: "+std::to_wstring(decode(d3))+L" Hz"+(s.mode==Mode::Cable?L" (USB máx. 1000)":L"");
    s.loaded=true;set(w,IDC_CONTEXT,context);
    if(s.editor==Editor::Dpi){dpiTable(w,s,selectedLevel(w));for(int id:{IDC_VALUE,IDC_EXTRA,IDC_SELECT})EnableWindow(GetDlgItem(w,id),TRUE);}
    populate(w,s);EnableWindow(GetDlgItem(w,IDC_APPLY),TRUE);EnableWindow(GetDlgItem(w,IDC_COLOR_PICK),s.editor==Editor::Dpi);
}
INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);SetWindowTextW(w,s->editor==Editor::Dpi?L"DPI y colores":L"Asignaciones de botones");
        for(int id:{IDC_EXTRA,IDC_LABEL_EXTRA,IDC_SELECT,IDC_COLOR_PICK})visible(w,id,s->editor==Editor::Dpi);
        for(int id:{IDC_ACTION,IDC_LABEL_ACTION})visible(w,id,s->editor==Editor::Buttons);
        if(s->editor==Editor::Dpi){int tabs[]={46,106,166,230};SendDlgItemMessageW(w,IDC_DPI_LEVELS,LB_SETTABSTOPS,4,reinterpret_cast<LPARAM>(tabs));}
        else{for(auto name:{L"Clic derecho (slot 1)",L"Clic central (slot 2)",L"Lateral delantero (slot 3)",L"Lateral trasero (slot 4)"})add(w,IDC_ITEM,name);for(const auto& p:presets)add(w,IDC_ACTION,p.label);select(w,IDC_ACTION,0);set(w,IDC_LABEL_VALUE,L"Bytes HEX");}
        select(w,IDC_ITEM,0);SendDlgItemMessageW(w,IDC_VALUE,EM_SETLIMITTEXT,48,0);SendDlgItemMessageW(w,IDC_EXTRA,EM_SETLIMITTEXT,7,0);invalidate(w,*s);set(w,IDC_CONTEXT,L"Leyendo dispositivo...");PostMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;}
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND||!s)return FALSE;
    const int id=LOWORD(wp),notify=HIWORD(wp);if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
    if(id==IDC_COLOR_PICK&&notify==BN_CLICKED&&s->loaded&&s->editor==Editor::Dpi){
        try{chooseDpiColor(w);}catch(const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}
        return TRUE;
    }
    try{
        if((id==IDC_ITEM&&notify==CBN_SELCHANGE)||(id==IDC_DPI_LEVELS&&notify==LBN_SELCHANGE)){populate(w,*s);return TRUE;}
        if(id==IDC_ACTION&&notify==CBN_SELCHANGE&&s->loaded){auto i=index(w,IDC_ACTION,static_cast<unsigned>(sizeof(presets)/sizeof(presets[0])));if(i)set(w,IDC_VALUE,actionText(presets[i].action));return TRUE;}
        if(id!=IDC_READ&&id!=IDC_APPLY)return FALSE;
        if(id==IDC_APPLY&&!s->loaded)return TRUE;
        if(id==IDC_APPLY&&MessageBoxW(w,L"¿Aplicar el cambio seleccionado? Se verificará mediante relectura.",L"Confirmar escritura",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return TRUE;
        const auto prev=SetCursor(LoadCursorW(nullptr,IDC_WAIT));struct Cursor {HCURSOR old;~Cursor(){SetCursor(old);}} cursor{prev};
        OperationLock lock;Hid h(s->mode);Protocol p(h);
        if(id==IDC_READ){invalidate(w,*s);load(w,*s,p);set(w,IDC_RESULT,s->editor==Editor::Dpi?L"Lectura correcta. Selecciona una fila para editar su DPI y color.":L"Lectura correcta. Edita un campo y aplica. No hay escrituras automáticas.");return TRUE;}
        const unsigned i=s->editor==Editor::Dpi?selectedLevel(w):index(w,IDC_ITEM,4);bool changed=false;
        if(s->editor==Editor::Dpi){auto v=get(w,IDC_VALUE);auto slash=v.find(L'/');auto axis=[](const std::wstring& t){if(t.empty()||t.size()>5||t.find_first_not_of(L"0123456789")!=std::wstring::npos)throw std::runtime_error("DPI: introduce X/Y.");return static_cast<unsigned>(std::stoul(t));};auto x=axis(v.substr(0,slash));auto y=slash==std::wstring::npos?x:axis(v.substr(slash+1));Block verified{};changed=p.applyLevelXY(s->block,i,x,y,rgbValue(w),IsDlgButtonChecked(w,IDC_SELECT)==BST_CHECKED,&verified);s->block=verified;dpiTable(w,*s,i);populate(w,*s);set(w,IDC_RESULT,changed?L"VERIFICADO por relectura. Tabla actualizada.":L"Sin cambios; no se envió escritura.");return TRUE;}
        else changed=p.applyButton(s->profile,s->block,i+1,parseAction(w));
        invalidate(w,*s);set(w,IDC_RESULT,changed?L"VERIFICADO por relectura. Pulsa Leer dispositivo antes de otra escritura.":L"Sin cambios; no se envió escritura. Pulsa Leer dispositivo.");return TRUE;
    }catch(const std::exception& e){invalidate(w,*s);std::wstring t=L"ERROR: ";t+=widen(e.what());t+=L"\r\nVuelve a leer antes de intentar otra escritura.";set(w,IDC_RESULT,t);return TRUE;}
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
    for(int id:{IDC_GEN_PROFILE,IDC_GEN_LOD,IDC_GEN_SLEEP_BT,IDC_GEN_SLEEP_RF})SendDlgItemMessageW(w,id,CB_RESETCONTENT,0,0);
    for(unsigned i=0;i<8;++i)option(w,IDC_GEN_PROFILE,L"Perfil "+std::to_wstring(i+1),i);
    option(w,IDC_GEN_LOD,L"0,7 mm",0);option(w,IDC_GEN_LOD,L"1 mm",1);option(w,IDC_GEN_LOD,L"2 mm",2);
    for(int id:{IDC_GEN_SLEEP_BT,IDC_GEN_SLEEP_RF}){option(w,id,L"Desactivada",0);option(w,id,L"20 segundos",20);}
    option(w,IDC_GEN_SLEEP_BT,L"120 segundos",120);option(w,IDC_GEN_SLEEP_RF,L"60 segundos",60);
    selectOption(w,IDC_GEN_PROFILE,settingValue(s.block,Setting::Profile));
    selectOption(w,IDC_GEN_LOD,settingValue(s.block,Setting::Lod));
    selectOption(w,IDC_GEN_SLEEP_BT,settingValue(s.block,Setting::SleepBluetooth));
    selectOption(w,IDC_GEN_SLEEP_RF,settingValue(s.block,Setting::SleepReceiver));
    sliderValue(w,IDC_GEN_DEBOUNCE,IDC_GEN_DEBOUNCE_VALUE,settingValue(s.block,Setting::Debounce),10);
    sliderValue(w,IDC_GEN_SCROLL,IDC_GEN_SCROLL_VALUE,settingValue(s.block,Setting::Scroll),255);
    checkValue(w,IDC_GEN_RIPPLE,settingValue(s.block,Setting::Ripple));
    checkValue(w,IDC_GEN_STRAIGHT,settingValue(s.block,Setting::Straight));
    set(w,IDC_CONTEXT,std::wstring(modeName(s.mode))+L" | Perfil "+std::to_wstring(s.block[8]+1));
    generalEnabled(w,s,true);
}
GeneralValues generalValues(HWND w,const State& s){
    return {static_cast<unsigned>(SendDlgItemMessageW(w,IDC_GEN_DEBOUNCE,TBM_GETPOS,0,0)),
        optionValue(w,IDC_GEN_PROFILE),static_cast<unsigned>(SendDlgItemMessageW(w,IDC_GEN_SCROLL,TBM_GETPOS,0,0)),
        checkedValue(w,IDC_GEN_RIPPLE,settingValue(s.block,Setting::Ripple)),optionValue(w,IDC_GEN_LOD),
        checkedValue(w,IDC_GEN_STRAIGHT,settingValue(s.block,Setting::Straight)),optionValue(w,IDC_GEN_SLEEP_BT),optionValue(w,IDC_GEN_SLEEP_RF)};
}
INT_PTR CALLBACK generalDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){
        s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);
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
    if(id==IDC_APPLY&&MessageBoxW(w,L"¿Aplicar los cambios de configuración? Se verificará el bloque D3.",L"Confirmar escritura",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return TRUE;
    const auto prev=SetCursor(LoadCursorW(nullptr,IDC_WAIT));struct Cursor {HCURSOR old;~Cursor(){SetCursor(old);}} cursor{prev};
    try{
        OperationLock lock;Hid h(s->mode);Protocol p(h);
        if(id==IDC_READ){generalEnabled(w,*s,false);s->block=p.readBlock();generalPopulate(w,*s);set(w,IDC_RESULT,L"Lectura correcta. Cambia los ajustes y pulsa Aplicar cambios.");}
        else {const auto values=generalValues(w,*s);Block verified{};const bool changed=p.applyGeneral(s->block,values,&verified);s->block=verified;generalPopulate(w,*s);set(w,IDC_RESULT,changed?L"VERIFICADO por relectura.":L"Sin cambios; no se envió escritura.");}
    }catch(const std::exception& e){generalEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Configuración sin verificar. Pulsa Actualizar.");set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}
    return TRUE;
}
}
void openEditor(HWND owner,Mode mode,Editor editor){State state{mode,editor};if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(editor==Editor::General?IDD_GENERAL_EDITOR:editor==Editor::Dpi?IDD_DPI_EDITOR:IDD_EDITOR),owner,editor==Editor::General?generalDialog:dialog,reinterpret_cast<LPARAM>(&state))==-1)MessageBoxW(owner,L"No se pudo abrir el editor.",L"AJ159APEXControl",MB_OK|MB_ICONERROR);}
}

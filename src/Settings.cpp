#include "Text.h"
#include "Settings.h"
#include "Resource.h"
#include "Hid.h"
#include <algorithm>
#include <array>
#include <sstream>
#include <iomanip>
#include <string>
#include <cwchar>
namespace aj159apexcontrol {
namespace {
struct State { Mode mode; Editor editor; Block block{}; unsigned profile=0; bool loaded=false; };
constexpr std::array<Setting,8> fields{Setting::Debounce,Setting::Profile,Setting::Scroll,Setting::Ripple,Setting::Lod,Setting::Straight,Setting::SleepBluetooth,Setting::SleepReceiver};
const wchar_t* fieldNames[]={L"Debounce (ms)",L"Perfil activo (1-8)",L"Scroll Emulation (ms)",L"Ripple Correction (0/1)",L"LOD (0/1/2)",L"Straight Correction (0/1)",L"Suspension Bluetooth (s)",L"Suspension 2.4 GHz (s)"};
const wchar_t* fieldHints[]={L"1-10 ms.",L"1-8. Cambiar perfil conserva el resto de D3.",L"1-255 ms.",L"0 = desactivado, 1 = activado. Conserva los otros bits.",L"0 = 0.7 mm; 1 = 1 mm; 2 = 2 mm.",L"0 = desactivado, 1 = activado.",L"Valores observados: 0 (off), 20, 120 segundos.",L"Valores observados: 0 (off), 20, 60 segundos."};
struct Preset {const wchar_t* label; ButtonAction action;};
constexpr Preset presets[]={
    {L"Personalizado (4 bytes HEX)",{}},{L"Deshabilitar",{0,0,0,0}},
    {L"Clic izquierdo",{1,0,0xF0,0}},{L"Clic derecho",{1,0,0xF1,0}},{L"Clic central",{1,0,0xF2,0}},
    {L"Atras",{1,0,0xF3,0}},{L"Adelante",{1,0,0xF4,0}},
    {L"Silenciar",{3,0,0xE2,0}},{L"Subir volumen",{3,0,0xE9,0}},{L"Bajar volumen",{3,0,0xEA,0}},
    {L"DPI Cycle",{0x14,0,0,0}},{L"DPI +",{0x14,0,1,0}},{L"DPI -",{0x14,0,2,0}},
    {L"Tecla A",{0,4,0,0}},{L"Ctrl+C",{0,0xE0,6,0}},{L"Ctrl+Shift+Esc",{0,0xE0,0xE1,0x29}},
    {L"Rapid-fire A (100 ms, 10 rep.)",{0x0B,4,100,10}}
};
void set(HWND w,int id,const std::wstring& s){SetDlgItemTextW(w,id,s.c_str());}
void add(HWND w,int id,const wchar_t* s){SendDlgItemMessageW(w,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));}
void select(HWND w,int id,unsigned i){SendDlgItemMessageW(w,id,CB_SETCURSEL,i,0);}
unsigned index(HWND w,int id,unsigned count){auto i=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);if(i<0||static_cast<unsigned>(i)>=count)throw std::runtime_error("Seleccion invalida.");return static_cast<unsigned>(i);}
std::wstring get(HWND w,int id){wchar_t b[128]{};GetDlgItemTextW(w,id,b,128);return b;}
unsigned number(HWND w,int id,unsigned max){auto s=get(w,id);if(s.empty()||s.find_first_not_of(L"0123456789")!=std::wstring::npos||s.size()>5)throw std::runtime_error("Introduce un entero decimal valido.");auto v=std::stoul(s);if(v>max)throw std::runtime_error("Valor fuera de rango.");return static_cast<unsigned>(v);}
unsigned rgbValue(HWND w){auto s=get(w,IDC_EXTRA);if(s.size()==7&&s[0]==L'#')s.erase(0,1);if(s.size()!=6||s.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos)throw std::runtime_error("RGB: seis digitos hexadecimales RRGGBB.");return static_cast<unsigned>(std::stoul(s,nullptr,16));}
std::wstring hex(unsigned v,unsigned width){std::wostringstream o;o<<std::uppercase<<std::hex<<std::setw(width)<<std::setfill(L'0')<<v;return o.str();}
std::wstring actionText(const ButtonAction& a){std::wstring s;for(auto v:a){if(!s.empty())s+=L" ";s+=hex(v,2);}return s;}
ButtonAction parseAction(HWND w){std::wistringstream in(get(w,IDC_VALUE));std::wstring token;ButtonAction a{};for(auto& v:a){if(!(in>>token)||token.size()!=2||token.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos)throw std::runtime_error("Introduce exactamente 4 bytes HEX, separados por espacios.");v=static_cast<std::uint8_t>(std::stoul(token,nullptr,16));}if(in>>token)throw std::runtime_error("Demasiados bytes.");if(!validButtonAction(a))throw std::runtime_error("Asignacion no validada. Usa una accion conocida.");return a;}
void invalidate(HWND w,State& s){s.loaded=false;EnableWindow(GetDlgItem(w,IDC_APPLY),FALSE);}
void visible(HWND w,int id,bool yes){ShowWindow(GetDlgItem(w,id),yes?SW_SHOW:SW_HIDE);}
void populate(HWND w,State& s){
    if(!s.loaded)return;
    const unsigned i=index(w,IDC_ITEM,s.editor==Editor::Buttons?4:8);
    if(s.editor==Editor::General){auto v=settingValue(s.block,fields[i]);set(w,IDC_VALUE,std::to_wstring(v+(fields[i]==Setting::Profile?1:0)));set(w,IDC_HINT,fieldHints[i]);}
    else if(s.editor==Editor::Dpi){unsigned d=readLe16(s.block,8+2*i);set(w,IDC_VALUE,std::to_wstring(d)+L"/"+std::to_wstring(readLe16(s.block,24+2*i)));unsigned rgb=(unsigned(s.block[40+3*i])<<16)|(unsigned(s.block[41+3*i])<<8)|s.block[42+3*i];set(w,IDC_EXTRA,hex(rgb,6));CheckDlgButton(w,IDC_SELECT,s.block[2]==i?BST_CHECKED:BST_UNCHECKED);set(w,IDC_HINT,L"X/Y (ej. 800/1200). 0/0 = off. 400-12800, paso 50. Los colores pueden afectar otros perfiles.");}
    else{ButtonAction a{};std::copy_n(s.block.begin()+4*(i+1),4,a.begin());set(w,IDC_VALUE,actionText(a));unsigned p=0;for(unsigned j=1;j<sizeof(presets)/sizeof(presets[0]);++j)if(a==presets[j].action){p=j;break;}select(w,IDC_ACTION,p);set(w,IDC_HINT,L"HEX: 00 K1 K2 K3 (teclado); 0B K intervalo rep. (Rapid-fire). Izquierdo protegido.");}
}
void load(HWND w,State& s,Protocol& p){
    const auto d3=p.readBlock();s.profile=d3[8];
    if(s.editor==Editor::General)s.block=d3;
    else if(s.editor==Editor::Dpi){s.block=p.readProbe(Probe::Dpi,s.profile);if(s.block[0]!=0xD4||s.block[1]!=s.profile||s.block[2]>7)throw std::runtime_error("D4 invalido.");}
    else{auto b=p.readStableButtons(s.profile);if(!b.consistent)throw std::runtime_error("D0 inconsistente.");s.block=b.block;}
    if(s.editor!=Editor::General&&p.readBlock()[8]!=s.profile)throw std::runtime_error("Perfil cambio durante la lectura.");
    const auto mode=s.mode==Mode::Receiver?L"2.4 GHz":s.mode==Mode::Cable?L"USB cableado":L"Bluetooth LE";
    std::wstring context=std::wstring(mode)+L" | Perfil "+std::to_wstring(s.profile+1);
    if(supportsRate(s.mode))context+=L" | Frecuencia almacenada: "+std::to_wstring(decode(d3))+L" Hz"+(s.mode==Mode::Cable?L" (USB max. 1000)":L"");
    s.loaded=true;set(w,IDC_CONTEXT,context);
    populate(w,s);EnableWindow(GetDlgItem(w,IDC_APPLY),TRUE);
}
INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);SetWindowTextW(w,s->editor==Editor::General?L"Configuracion general y perfiles":s->editor==Editor::Dpi?L"DPI y colores":L"Asignaciones de botones");
        for(int id:{IDC_EXTRA,IDC_LABEL_EXTRA,IDC_SELECT})visible(w,id,s->editor==Editor::Dpi);
        for(int id:{IDC_ACTION,IDC_LABEL_ACTION})visible(w,id,s->editor==Editor::Buttons);
        if(s->editor==Editor::General)for(auto name:fieldNames)add(w,IDC_ITEM,name);
        else if(s->editor==Editor::Dpi)for(unsigned i=1;i<=8;++i){auto t=L"Nivel "+std::to_wstring(i);add(w,IDC_ITEM,t.c_str());}
        else{for(auto name:{L"Clic derecho (slot 1)",L"Clic central (slot 2)",L"Lateral delantero (slot 3)",L"Lateral trasero (slot 4)"})add(w,IDC_ITEM,name);for(const auto& p:presets)add(w,IDC_ACTION,p.label);select(w,IDC_ACTION,0);set(w,IDC_LABEL_VALUE,L"Bytes HEX");}
        select(w,IDC_ITEM,0);SendDlgItemMessageW(w,IDC_VALUE,EM_SETLIMITTEXT,48,0);SendDlgItemMessageW(w,IDC_EXTRA,EM_SETLIMITTEXT,7,0);invalidate(w,*s);set(w,IDC_CONTEXT,L"Cierra el configurador oficial y pulsa Leer dispositivo.");return TRUE;}
    if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
    if(msg!=WM_COMMAND||!s)return FALSE;
    const int id=LOWORD(wp),notify=HIWORD(wp);if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
    try{
        if(id==IDC_ITEM&&notify==CBN_SELCHANGE){populate(w,*s);return TRUE;}
        if(id==IDC_ACTION&&notify==CBN_SELCHANGE&&s->loaded){auto i=index(w,IDC_ACTION,static_cast<unsigned>(sizeof(presets)/sizeof(presets[0])));if(i)set(w,IDC_VALUE,actionText(presets[i].action));return TRUE;}
        if(id!=IDC_READ&&id!=IDC_APPLY)return FALSE;
        if(id==IDC_APPLY&&!s->loaded)return TRUE;
        if(id==IDC_APPLY&&MessageBoxW(w,L"Aplicar solo el parametro seleccionado? Las funciones ampliadas requieren prueba fisica.",L"Confirmar escritura",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return TRUE;
        const auto prev=SetCursor(LoadCursorW(nullptr,IDC_WAIT));struct Cursor {HCURSOR old;~Cursor(){SetCursor(old);}} cursor{prev};
        OperationLock lock;Hid h(s->mode);Protocol p(h);
        if(id==IDC_READ){invalidate(w,*s);load(w,*s,p);set(w,IDC_RESULT,L"Lectura correcta. Edita un campo y aplica. No hay escrituras automaticas.");return TRUE;}
        const unsigned i=index(w,IDC_ITEM,s->editor==Editor::Buttons?4:8);bool changed=false;
        if(s->editor==Editor::General){auto v=number(w,IDC_VALUE,65535);if(fields[i]==Setting::Profile){if(v<1||v>8)throw std::runtime_error("Perfil: 1-8.");--v;}changed=p.applySetting(s->block,fields[i],v);}
        else if(s->editor==Editor::Dpi){auto v=get(w,IDC_VALUE);auto slash=v.find(L'/');auto axis=[](const std::wstring& t){if(t.empty()||t.size()>5||t.find_first_not_of(L"0123456789")!=std::wstring::npos)throw std::runtime_error("DPI: introduce X/Y.");return static_cast<unsigned>(std::stoul(t));};auto x=axis(v.substr(0,slash));auto y=slash==std::wstring::npos?x:axis(v.substr(slash+1));changed=p.applyLevelXY(s->block,i,x,y,rgbValue(w),IsDlgButtonChecked(w,IDC_SELECT)==BST_CHECKED);}
        else changed=p.applyButton(s->profile,s->block,i+1,parseAction(w));
        invalidate(w,*s);set(w,IDC_RESULT,changed?L"VERIFICADO por relectura. Pulsa Leer dispositivo antes de otra escritura.":L"Sin cambios; no se envio escritura. Pulsa Leer dispositivo.");return TRUE;
    }catch(const std::exception& e){invalidate(w,*s);std::wstring t=L"ERROR: ";t+=widen(e.what());t+=L"\r\nVuelve a leer antes de intentar otra escritura.";set(w,IDC_RESULT,t);return TRUE;}
}
}
void openEditor(HWND owner,Mode mode,Editor editor){State state{mode,editor};if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_EDITOR),owner,dialog,reinterpret_cast<LPARAM>(&state))==-1)MessageBoxW(owner,L"No se pudo abrir el editor.",L"AJ159APEXControl",MB_OK|MB_ICONERROR);}
}

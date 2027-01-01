#include "UiDialog.h"
#include "ButtonEditorModel.h"
#include "GDIGrid.hpp"
#include "GDIAction.hpp"
#include "GDIControls.hpp"
#include "GDIDropdown.hpp"
#include "GDIInput.hpp"
#include "GDIDialog.hpp"
#include "GDIColorPicker.hpp"
#include "Text.h"
#include "Settings.h"
#include "ProfileBackup.h"
#include "Macro.h"
#include "Resource.h"
#include "Hid.h"
#include "DeviceManager.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <vector>
#include <sstream>
#include <iomanip>
#include <string>
#include <utility>
#include <filesystem>
#include <fstream>
#include <cwchar>
#include <commdlg.h>
#include <commctrl.h>
namespace aj159apexcontrol {
namespace {
struct State { Mode mode; Editor editor; Block block{}; unsigned profile=0; bool loaded=false; DpiTable dpi{}; unsigned selected=0,category=0,countdown=30; unsigned limitIndex=1; std::array<unsigned,8> dpiSliderBaseline{}; gdi_engine::ColorPickerPanel picker; HWND dpiPage=nullptr; unsigned colorRow=0; int undoRow=-1; ButtonAction undoAction{}; };
constexpr int ButtonRow=700, ButtonUndo=710;
struct Preset {const wchar_t* label; ButtonAction action;};
constexpr Preset presets[]={
    {L"Personalizado (4 bytes HEX)",{}},{L"Deshabilitar",{0,0,0,0}},
    {L"Clic izquierdo",{1,0,0xF0,0}},{L"Clic derecho",{1,0,0xF1,0}},{L"Clic central",{1,0,0xF2,0}},
    {L"Atrás",{1,0,0xF3,0}},{L"Adelante",{1,0,0xF4,0}},
    {L"Rueda arriba",{1,0,0xF5,1}},{L"Rueda abajo",{1,0,0xF5,255}},
    {L"Silenciar",{3,0,0xE2,0}},{L"Subir volumen",{3,0,0xE9,0}},{L"Bajar volumen",{3,0,0xEA,0}},
    {L"Pista anterior",{3,0,0xB6,0}},{L"Pista siguiente",{3,0,0xB5,0}},{L"Reproducir / pausa",{3,0,0xCD,0}},{L"Detener reproducción",{3,0,0xB7,0}},
    {L"Calculadora",{3,0,0x92,1}},{L"Correo",{3,0,0x8A,1}},{L"Mi PC",{3,0,0x94,1}},{L"Buscar",{3,0,0x21,2}},{L"Inicio navegador",{3,0,0x23,2}},{L"Atrás navegador",{3,0,0x24,2}},{L"Actualizar navegador",{3,0,0x27,2}},
    {L"Abrir reproductor multimedia",{3,0,0x83,1}},{L"Aumentar brillo",{3,0,0x6F,0}},{L"Reducir brillo",{3,0,0x70,0}},
    {L"Reducir zoom",{0,0,0xE3,0x2D}},{L"Aumentar zoom",{0,0,0xE3,0x2E}},{L"Activar / desactivar micrófono",{6,0x80,0,0}},
    {L"Perfil siguiente",{8,0,1,0}},{L"Perfil anterior",{8,0,2,0}},{L"Ciclo de perfiles",{8,0,3,0}},
    {L"Cuenta regresiva",{0x0A,24,0,0}},
    {L"DPI Cycle",{0x14,0,0,0}},{L"DPI +",{0x14,0,1,0}},{L"DPI -",{0x14,0,2,0}},
    {L"Tecla A",{0,4,0,0}},{L"Ctrl+C",{0,0xE0,6,0}},{L"Ctrl+Shift+Esc",{0,0xE0,0xE1,0x29}},
    {L"Rapid-fire A (100 ms, 10 rep.)",{0x0B,4,100,10}}
};
constexpr unsigned presetCount=sizeof(presets)/sizeof(presets[0]);
constexpr unsigned macroActionCount=60;
ButtonAction presetAction(unsigned i){if(i<presetCount)return presets[i].action;const auto n=i-presetCount;return {9,static_cast<std::uint8_t>(n%3),static_cast<std::uint8_t>(n/3),0};}
void set(HWND w,int id,const std::wstring& s){if(id==IDC_RESULT)pageStatus(w,s.c_str());else SetDlgItemTextW(w,id,s.c_str());}
void add(HWND w,int id,const wchar_t* s){SendDlgItemMessageW(w,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));}
void select(HWND w,int id,unsigned i){SendDlgItemMessageW(w,id,CB_SETCURSEL,i,0);}
unsigned index(HWND w,int id,unsigned count){auto i=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);if(i<0||static_cast<unsigned>(i)>=count)throw std::runtime_error("Selección inválida.");return static_cast<unsigned>(i);}
std::wstring get(HWND w,int id){wchar_t b[128]{};GetDlgItemTextW(w,id,b,128);return b;}
std::wstring hex(unsigned v,unsigned width){std::wostringstream o;o<<std::uppercase<<std::hex<<std::setw(width)<<std::setfill(L'0')<<v;return o.str();}
void showDpiColor(HWND w,unsigned row,unsigned rgb){
    set(w,IDC_DPI_RGB_BASE+row,L"#"+hex(rgb,6));
    gdi_engine::ActionPresentation a{};a.show_icon=false;a.sample_color=RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);a.color_style=gdi_engine::ColorButtonStyle::SideStripe;
    gdi_engine::set_action_presentation(GetDlgItem(w,IDC_DPI_RGB_BASE+row),a);
}
void chooseDpiColor(HWND w,State& s,unsigned row){
    const auto rgb=s.dpi[row].rgb;s.colorRow=row;s.dpiPage=w;
    auto owner=GetAncestor(w,GA_ROOTOWNER);RECT wr{};GetWindowRect(owner,&wr);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&mi);
    gdi_engine::color_model::LedColor initial{static_cast<unsigned char>(rgb>>16),static_cast<unsigned char>(rgb>>8),static_cast<unsigned char>(rgb)};
    if(s.picker.hwnd()){s.picker.update_color(initial);return;}
    auto dock=mi.rcWork.right-wr.right>=wr.left-mi.rcWork.left?gdi_engine::ColorPickerDock::Right:gdi_engine::ColorPickerDock::Left;
    s.picker.open(owner,initial,[](void* p,gdi_engine::color_model::LedColor c){auto& st=*static_cast<State*>(p);if(!st.loaded||!IsWindow(st.dpiPage))return;st.dpi[st.colorRow].rgb=(unsigned(c.r)<<16)|(unsigned(c.g)<<8)|unsigned(c.b);showDpiColor(st.dpiPage,st.colorRow,st.dpi[st.colorRow].rgb);PostMessageW(st.dpiPage,WM_COMMAND,MAKEWPARAM(IDC_APPLY,BN_CLICKED),0);},&s,dock,true);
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
    EnableWindow(GetDlgItem(w,IDC_RESET_DPI),enabled);EnableWindow(GetDlgItem(w,IDC_DPI_LIMIT),enabled);
}
constexpr unsigned dpiLimits[]={3000,6000,10000,42000};
std::wstring dpiSettingsPath(){wchar_t root[32768]{};auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",root,static_cast<DWORD>(std::size(root)));if(!n||n>=std::size(root))return {};return (std::filesystem::path(root)/L"GDIEngineApps"/L"AjazzControl"/L"settings.ini").wstring();}
void saveDpiLimit(const State& s){auto path=dpiSettingsPath();if(!path.empty())WritePrivateProfileStringW(L"UI",L"DpiLimit",std::to_wstring(s.limitIndex).c_str(),path.c_str());}
void dpiRange(HWND w,State& s){
    const auto max=dpiLimits[s.limitIndex];
    SendDlgItemMessageW(w,IDC_DPI_LIMIT,TBM_SETRANGE,TRUE,MAKELPARAM(0,3));gdi_engine::set_slider(GetDlgItem(w,IDC_DPI_LIMIT),s.limitIndex);set(w,IDC_DPI_LIMIT_VALUE,std::to_wstring(max));
    for(unsigned i=0;i<8;++i){auto h=GetDlgItem(w,IDC_DPI_X_BASE+i);SendMessageW(h,TBM_SETRANGE,TRUE,MAKELPARAM(1,max/50));const auto n=std::clamp((s.dpi[i].x+25)/50,1u,max/50);gdi_engine::set_slider(h,n);s.dpiSliderBaseline[i]=n;set(w,IDC_DPI_Y_BASE+i,s.dpi[i].x==s.dpi[i].y?std::to_wstring(s.dpi[i].x):std::to_wstring(s.dpi[i].x)+L"/"+std::to_wstring(s.dpi[i].y));}
}
void dpiPopulate(HWND w,State& s){
    s.dpi=readDpiTable(s.block);unsigned largest=0;for(const auto& row:s.dpi)largest=std::max({largest,row.x,row.y});while(s.limitIndex<3&&dpiLimits[s.limitIndex]<largest)++s.limitIndex;saveDpiLimit(s);
    for(unsigned i=0;i<8;++i){const auto& row=s.dpi[i];CheckDlgButton(w,IDC_DPI_ENABLED_BASE+i,(row.x&&row.y)?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(w,IDC_DPI_ACTIVE_BASE+i,s.block[2]==i&&row.x&&row.y?BST_CHECKED:BST_UNCHECKED);showDpiColor(w,i,row.rgb);}
    dpiRange(w,s);dpiEnabled(w,s,true);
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
            const unsigned n=gdi_engine::slider_value(GetDlgItem(w,IDC_DPI_X_BASE+i));if(n!=s.dpiSliderBaseline[i]||!values[i].x||!values[i].y)values[i].x=values[i].y=n*50;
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
        styleEditorPage(w);
        s=reinterpret_cast<State*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);
        auto path=dpiSettingsPath();s->limitIndex=path.empty()?1:std::min(3u,GetPrivateProfileIntW(L"UI",L"DpiLimit",1,path.c_str()));s->dpiPage=w;
        dpiEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Leyendo dispositivo...");PostMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;
    }
    if(msg==WM_CLOSE){return TRUE;}
    if(s&&(msg==WM_DESTROY||(msg==WM_SHOWWINDOW&&!wp)))s->picker.close();
    if(s&&msg==WM_WINDOWPOSCHANGED&&s->picker.hwnd())s->picker.reposition();
    if(s&&s->loaded&&msg==WM_HSCROLL){
        const auto id=GetDlgCtrlID(reinterpret_cast<HWND>(lp));const bool commit=LOWORD(wp)!=TB_THUMBTRACK;
        if(id==IDC_DPI_LIMIT){const auto k=static_cast<unsigned>(gdi_engine::slider_value(GetDlgItem(w,id)));if(k>3)return TRUE;set(w,IDC_DPI_LIMIT_VALUE,std::to_wstring(dpiLimits[k]));if(!commit)return TRUE;
            unsigned largest=0;for(auto& row:s->dpi)largest=std::max({largest,row.x,row.y});if(dpiLimits[k]<largest){
                if(uiMessage(GetAncestor(w,GA_ROOTOWNER),L"Hay niveles guardados por encima del límite. ¿Reducir únicamente los valores que lo superan?",L"Límite DPI",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES){dpiRange(w,*s);return TRUE;}
                try{auto values=s->dpi;for(auto& row:values){row.x=std::min(row.x,dpiLimits[k]);row.y=std::min(row.y,dpiLimits[k]);}const auto active=static_cast<unsigned>(s->block[2]);WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);Block verified{};p.applyDpiTable(s->block,values,active,&verified);s->block=verified;s->limitIndex=k;dpiPopulate(w,*s);PostMessageW(GetAncestor(w,GA_ROOT),PageChanged,0,0);}catch(const std::exception& e){dpiRange(w,*s);dpiEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+L". Pulsa nuevamente la pestaña.");}return TRUE;}
                s->limitIndex=k;saveDpiLimit(*s);dpiRange(w,*s);return TRUE;}
        if(id>=IDC_DPI_X_BASE&&id<IDC_DPI_X_BASE+8){set(w,IDC_DPI_Y_BASE+id-IDC_DPI_X_BASE,std::to_wstring(50*gdi_engine::slider_value(GetDlgItem(w,id))));if(commit)SendMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_APPLY,BN_CLICKED),0);return TRUE;}
    }
    if(msg!=WM_COMMAND||!s)return FALSE;
    const int id=LOWORD(wp);if(id==IDCANCEL){return TRUE;}
    if(HIWORD(wp)!=BN_CLICKED)return FALSE;
    if(id==IDC_READ){
        try{
            dpiEnabled(w,*s,false);WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);
            const auto d3=p.readBlock();s->profile=d3[8];s->block=p.readProbe(Probe::Dpi,s->profile);
            if(s->block[0]!=0xD4||s->block[1]!=s->profile||s->block==probeRequest(Probe::Dpi,s->profile)||p.readBlock()[8]!=s->profile)throw std::runtime_error("D4 inválido o perfil cambiado.");
            set(w,IDC_CONTEXT,editorContext(s->mode,d3));dpiPopulate(w,*s);set(w,IDC_RESULT,L"");
        }catch(const std::exception& e){dpiEnabled(w,*s,false);set(w,IDC_CONTEXT,L"Sin lectura válida.");set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}
        return TRUE;
    }
    if(!s->loaded)return FALSE;
    if(id>=IDC_DPI_ENABLED_BASE&&id<IDC_DPI_ENABLED_BASE+8){
        const auto i=static_cast<unsigned>(id-IDC_DPI_ENABLED_BASE);
        if(!checked(w,id)&&checked(w,IDC_DPI_ACTIVE_BASE+i)){unsigned j=0;for(;j<8;++j)if(j!=i&&checked(w,IDC_DPI_ENABLED_BASE+j))break;if(j==8){CheckDlgButton(w,id,BST_CHECKED);return TRUE;}CheckDlgButton(w,IDC_DPI_ACTIVE_BASE+i,BST_UNCHECKED);CheckDlgButton(w,IDC_DPI_ACTIVE_BASE+j,BST_CHECKED);}
        dpiRowEnabled(w,i,true);SendMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_APPLY,BN_CLICKED),0);return TRUE;
    }
    if(id>=IDC_DPI_ACTIVE_BASE&&id<IDC_DPI_ACTIVE_BASE+8){
        // Radio selection; apply through the verified protocol path.
        const auto i=static_cast<unsigned>(id-IDC_DPI_ACTIVE_BASE);
        for(unsigned j=0;j<8;++j)CheckDlgButton(w,IDC_DPI_ACTIVE_BASE+j,j==i?BST_CHECKED:BST_UNCHECKED);
        SendMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_APPLY,BN_CLICKED),0);return TRUE;
    }
    if(id>=IDC_DPI_RGB_BASE&&id<IDC_DPI_RGB_BASE+8){
        try{chooseDpiColor(w,*s,static_cast<unsigned>(id-IDC_DPI_RGB_BASE));}catch(const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}return TRUE;
    }
    if(id==IDC_RESET_DPI){
        if(!confirmRestore(GetAncestor(w,GA_ROOTOWNER),L"Restaurar DPI",s->mode,L"Los niveles DPI del perfil activo y el nivel seleccionado.",L"Los colores de cada nivel y los demás perfiles."))return TRUE;
        try{WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);Block verified{};const bool changed=p.resetDpi(s->block,&verified);s->block=verified;dpiPopulate(w,*s);set(w,IDC_RESULT,changed?L"DPI restaurados.":L"Sin cambios.");PostMessageW(GetAncestor(w,GA_ROOT),PageChanged,0,0);}catch(const std::exception& e){dpiEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+L". Pulsa nuevamente la pestaña.");}return TRUE;
    }
    if(id!=IDC_APPLY)return FALSE;
    DpiTable values{};unsigned active=8;
    try{values=dpiDraft(w,*s,active);buildDpiTableWrite(s->block,s->profile,values,active);}
    catch(const std::exception& e){dpiPopulate(w,*s);set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));return TRUE;}
    try{
        WaitCursor cursor;OperationLock lock;Hid h(s->mode);Protocol p(h);Block verified{};
        const bool changed=p.applyDpiTable(s->block,values,active,&verified);
        s->block=verified;dpiPopulate(w,*s);set(w,IDC_RESULT,changed?L"DPI guardados.":L"Sin cambios.");PostMessageW(GetAncestor(w,GA_ROOT),PageChanged,0,0);
    }catch(const std::exception& e){dpiEnabled(w,*s,false);set(w,IDC_RESULT,L"ERROR: "+widen(e.what())+L"\r\nPulsa nuevamente la pestaña.");}
    return TRUE;
}
constexpr const wchar_t* buttonNames[]={L"1 Izquierdo",L"2 Derecho",L"3 Central",L"4 Delantero",L"5 Trasero",L"8 Rueda arriba",L"9 Rueda abajo"};
std::wstring keyName(unsigned k){
    if(!k)return L"Ninguna";
    if(k>=4&&k<=29)return std::wstring(1,wchar_t(L'A'+k-4));
    if(k>=30&&k<=39)return std::wstring(1,wchar_t(k==39?L'0':L'1'+k-30));
    if(k>=0x3A&&k<=0x45)return L"F"+std::to_wstring(k-0x39);
    if(k>=0x68&&k<=0x73)return L"F"+std::to_wstring(k-0x68+13);
    if(k>=0xE0&&k<=0xE7){const wchar_t* names[]={L"Ctrl izq.",L"Shift izq.",L"Alt izq.",L"Win izq.",L"Ctrl der.",L"Shift der.",L"Alt der.",L"Win der."};return names[k-0xE0];}
    if(k>=0x2D&&k<=0x38&&k!=0x32){const wchar_t* us[]={L"-",L"=",L"[",L"]",L"\\",L"",L";",L"'",L"`",L",",L".",L"/"};return std::wstring(us[k-0x2D])+L" (US)";}
    if(k>=0x59&&k<=0x62)return L"Num "+std::to_wstring((k-0x58)%10);
    switch(k){case 0x39:return L"Bloq Mayús";case 0x46:return L"Impr Pant";case 0x47:return L"Bloq Despl";case 0x48:return L"Pausa";case 0x49:return L"Insert";case 0x4B:return L"Re Pág";case 0x4E:return L"Av Pág";case 0x54:return L"Num /";case 0x55:return L"Num *";case 0x56:return L"Num -";case 0x57:return L"Num +";case 0x63:return L"Num .";case 0x65:return L"Menú";case 0x28:return L"Enter";case 0x29:return L"Esc";case 0x2A:return L"Retroceso";case 0x2B:return L"Tab";case 0x2C:return L"Espacio";case 0x4F:return L"Derecha";case 0x50:return L"Izquierda";case 0x51:return L"Abajo";case 0x52:return L"Arriba";case 0x4C:return L"Suprimir";case 0x4A:return L"Inicio";case 0x4D:return L"Fin";}
    return L"HID "+hex(k,2);
}
void addKey(HWND w,int id,unsigned k){const auto name=keyName(k);const auto row=SendDlgItemMessageW(w,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));if(row>=0)SendDlgItemMessageW(w,id,CB_SETITEMDATA,row,k);}
unsigned chosenKey(HWND w,int id){auto row=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);if(row<0)throw std::runtime_error("Selecciona una tecla.");return static_cast<unsigned>(SendDlgItemMessageW(w,id,CB_GETITEMDATA,row,0));}
unsigned vkHid(unsigned v){if(v>='A'&&v<='Z')return v-'A'+4;if(v>='1'&&v<='9')return v-'1'+30;if(v=='0')return 39;if(v>=VK_F1&&v<=VK_F12)return v-VK_F1+0x3A;if(v>=VK_F13&&v<=VK_F24)return v-VK_F13+0x68;constexpr unsigned more[][2]={{VK_OEM_MINUS,0x2D},{VK_OEM_PLUS,0x2E},{VK_OEM_4,0x2F},{VK_OEM_6,0x30},{VK_OEM_5,0x31},{VK_OEM_1,0x33},{VK_OEM_7,0x34},{VK_OEM_3,0x35},{VK_OEM_COMMA,0x36},{VK_OEM_PERIOD,0x37},{VK_OEM_2,0x38},{VK_CAPITAL,0x39},{VK_SCROLL,0x47},{VK_PAUSE,0x48},{VK_INSERT,0x49},{VK_PRIOR,0x4B},{VK_NEXT,0x4E},{VK_DIVIDE,0x54},{VK_MULTIPLY,0x55},{VK_SUBTRACT,0x56},{VK_ADD,0x57},{VK_NUMPAD0,0x62},{VK_DECIMAL,0x63},{VK_APPS,0x65}};for(const auto& m:more)if(m[0]==v)return m[1];if(v>=VK_NUMPAD1&&v<=VK_NUMPAD9)return v-VK_NUMPAD1+0x59;switch(v){case VK_RETURN:return 0x28;case VK_ESCAPE:return 0x29;case VK_BACK:return 0x2A;case VK_TAB:return 0x2B;case VK_SPACE:return 0x2C;case VK_LEFT:return 0x50;case VK_RIGHT:return 0x4F;case VK_UP:return 0x52;case VK_DOWN:return 0x51;case VK_DELETE:return 0x4C;case VK_HOME:return 0x4A;case VK_END:return 0x4D;}return 0;}
// Assignment workspace: the grid and the mouse targets share one selection.
using namespace gdi_engine;
constexpr const wchar_t* categoryNames[]={L"Mouse",L"Teclado",L"Multimedia",L"Macros",L"DPI",L"Perfiles",L"Repetición",L"TFT",L"HEX avanzado"};
std::wstring presetLabel(unsigned j){if(j<presetCount)return presets[j].label;const auto n=j-presetCount;constexpr const wchar_t* modes[]={L"Repeticiones",L"Alternar",L"Mientras se pulsa"};return L"Macro "+std::to_wstring(n/3+1)+L" — "+modes[n%3];}
std::wstring actionLabel(const ButtonAction& a){
    for(unsigned j=1;j<presetCount+macroActionCount;++j)if(a==presetAction(j))return presetLabel(j);
    if(buttonActionCategory(a)==1){std::wstring result;for(unsigned j=1;j<4;++j)if(a[j]){if(!result.empty())result+=L" + ";result+=keyName(a[j]);}if(!result.empty())return result;}
    if(a[0]==0x0B)return L"Repetición: "+keyName(a[1])+L" / "+std::to_wstring(a[2])+L" ms / "+std::to_wstring(a[3]);
    return L"Personalizado: "+actionText(a);
}
ButtonAction selectedAction(const State& s){ButtonAction a{};std::copy_n(s.block.begin()+4*ApexButtonSlots[s.selected],4,a.begin());return a;}
void matrixPopulate(HWND w,State& s){set(w,IDC_BUTTON_MATRIX,actionLabel(selectedAction(s)));}
void selectKey(HWND w,int id,unsigned k){const auto n=SendDlgItemMessageW(w,id,CB_GETCOUNT,0,0);for(LRESULT i=0;i<n;++i)if(SendDlgItemMessageW(w,id,CB_GETITEMDATA,i,0)==k){select(w,id,static_cast<unsigned>(i));return;}select(w,id,0);}
void buttonPresentation(HWND w,int id,bool selected){ActionPresentation a{};a.show_icon=false;a.selected=selected;a.layout.radius=id>=IDC_BUTTON_DOT_BASE&&id<IDC_BUTTON_DOT_BASE+7?10:12;if(selected)a.role=ActionRole::Primary;a.layout.padding=2;set_action_presentation(GetDlgItem(w,id),a);}
void visible(HWND w,int id,bool on){ShowWindow(GetDlgItem(w,id),on?SW_SHOW:SW_HIDE);}
void buttonLayout(HWND w,const State& s){
    const auto dpi=window_dpi(w);auto px=[dpi](int n){return scale(n,dpi);};
    auto pos=[&](int id,int x,int y,int width,int height){if(auto h=GetDlgItem(w,id))place(h,px(x),px(y),px(width),px(height));};
    const bool keyboard=s.category==1,rapid=s.category==6,tft=s.category==7;
    const int bottom=keyboard?382:tft?352:322;
    RECT root{};GetClientRect(GetAncestor(w,GA_ROOT),&root);
    const int available=MulDiv(root.bottom,96,dpi)-86;
    const int extra=(std::clamp)(available-bottom,0,120),mouseW=165+extra/2,mouseH=222+extra;
    const int panelX=mouseW+19,panelW=620-panelX,actionsX=panelX+(panelW-300)/2;
    SetWindowPos(w,nullptr,0,0,px(620),px(bottom+extra),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    pos(IDC_FACTORY_RESET,0,0,26,24);pos(IDC_BUTTON_MOUSE,0,30,mouseW,mouseH);
    const int top=30+extra/2,quarter=(panelW-18)/4;
    for(int i=0;i<7;++i)pos(ButtonRow+i,panelX,top+i*26,panelW,24);
    const int actions[]={IDC_BUTTON_DISABLE,IDC_RESET_BUTTON,ButtonUndo,IDC_APPLY};
    for(int i=0;i<4;++i)pos(actions[i],panelX+i*(quarter+6),top+186,quarter,24);
    // Posiciones en las coordenadas de referencia del dibujo (404 x 761).
    constexpr int dots[][2]={{95,170},{310,170},{202,150},{-45,290},{-45,408},{202,55},{202,255}};
    const int ox=(mouseW-mouseH*404/761)/2;
    for(unsigned i=0;i<7;++i)pos(IDC_BUTTON_DOT_BASE+i,(std::max)(0,ox+dots[i][0]*mouseH/761-10),30+dots[i][1]*mouseH/761-10,20,20);
    constexpr int chip[]={62,66,86,66,52,66,80,52,58};for(unsigned i=0,left=0;i<9;left+=chip[i]+4,++i)pos(IDC_BUTTON_CATEGORY_BASE+i,static_cast<int>(left),258+extra,chip[i],24);
    pos(IDC_LABEL_ACTION,0,288+extra,76,24);pos(IDC_ACTION,82,288+extra,538,24);pos(IDC_LABEL_VALUE,0,288+extra,76,24);pos(IDC_VALUE,82,288+extra,538,24);
    if(keyboard){for(unsigned i=0;i<4;++i)pos(IDC_BUTTON_MOD_BASE+i,static_cast<int>(i)*75,288+extra,69,24);pos(IDC_BUTTON_KEY_LABEL,0,318+extra,76,24);pos(IDC_KEY_COMBO1,82,318+extra,175,24);pos(IDC_KEY_COMBO2,263,318+extra,175,24);pos(IDC_KEY_COMBO3,444,318+extra,176,24);pos(IDC_BUTTON_CAPTURE_LABEL,0,348+extra,76,24);pos(IDC_KEY_CAPTURE,82,348+extra,538,24);}
    if(rapid){pos(IDC_BUTTON_KEY_LABEL,0,288+extra,64,24);pos(IDC_KEY_COMBO1,70,288+extra,145,24);pos(IDC_BUTTON_INTERVAL_LABEL,221,288+extra,90,24);pos(IDC_RAPID_INTERVAL,317,288+extra,70,24);pos(IDC_BUTTON_COUNT_LABEL,393,288+extra,104,24);pos(IDC_RAPID_COUNT,503,288+extra,117,24);}
    if(tft){pos(IDC_COUNTDOWN_LABEL,0,318+extra,76,24);pos(IDC_COUNTDOWN_SECONDS,82,318+extra,340,24);pos(IDC_COUNTDOWN_VALUE,428,318+extra,60,24);pos(IDC_COUNTDOWN_APPLY,494,318+extra,126,24);}
    PostMessageW(GetAncestor(w,GA_ROOT),PageLayoutChanged,0,0);
}
void categoryPopulate(HWND w,State& s,unsigned category,const ButtonAction* current=nullptr){
    s.category=category;
    for(unsigned i=0;i<9;++i)buttonPresentation(w,IDC_BUTTON_CATEGORY_BASE+i,i==category);
    const bool keyboard=category==1,rapid=category==6,advanced=category==8,choices=!keyboard&&!rapid&&!advanced;
    for(int id:{IDC_ACTION,IDC_LABEL_ACTION})visible(w,id,choices);
    for(int id:{IDC_VALUE,IDC_LABEL_VALUE})visible(w,id,advanced);
    for(int id:{IDC_KEY_COMBO1,IDC_BUTTON_KEY_LABEL})visible(w,id,keyboard||rapid);
    for(int id:{IDC_KEY_COMBO2,IDC_KEY_COMBO3,IDC_KEY_CAPTURE,IDC_BUTTON_CAPTURE_LABEL})visible(w,id,keyboard);
    for(unsigned i=0;i<4;++i){visible(w,IDC_BUTTON_MOD_BASE+i,keyboard);CheckDlgButton(w,IDC_BUTTON_MOD_BASE+i,BST_UNCHECKED);}
    for(int id:{IDC_RAPID_INTERVAL,IDC_RAPID_COUNT,IDC_BUTTON_INTERVAL_LABEL,IDC_BUTTON_COUNT_LABEL})visible(w,id,rapid);
    if(keyboard||rapid){for(int id:{IDC_KEY_COMBO1,IDC_KEY_COMBO2,IDC_KEY_COMBO3})selectKey(w,id,0);set(w,IDC_KEY_CAPTURE,L"Pulsa una combinación aquí");}
    if(current&&keyboard){unsigned next=0;for(unsigned i=1;i<4;++i){const unsigned k=(*current)[i];if(k>=0xE0&&k<=0xE3){constexpr unsigned bit[]={0,2,1,3};CheckDlgButton(w,IDC_BUTTON_MOD_BASE+bit[k-0xE0],BST_CHECKED);}else if(k)selectKey(w,IDC_KEY_COMBO1+next++,k);}}
    if(rapid){selectKey(w,IDC_KEY_COMBO1,current?(*current)[1]:4);set(w,IDC_RAPID_INTERVAL,std::to_wstring(current?(*current)[2]:100));set(w,IDC_RAPID_COUNT,std::to_wstring(current?(*current)[3]:10));}
    for(int id:{IDC_COUNTDOWN_LABEL,IDC_COUNTDOWN_SECONDS,IDC_COUNTDOWN_VALUE,IDC_COUNTDOWN_APPLY}){visible(w,id,category==7);EnableWindow(GetDlgItem(w,id),s.loaded&&s.mode!=Mode::Bluetooth);}
    if(category==7){gdi_engine::set_slider(GetDlgItem(w,IDC_COUNTDOWN_SECONDS),s.countdown);set(w,IDC_COUNTDOWN_VALUE,std::to_wstring(s.countdown)+L" s");}
    if(advanced)set(w,IDC_VALUE,actionText(current?*current:selectedAction(s)));
    if(choices){std::vector<std::wstring> names;std::vector<unsigned> indices;int chosen=-1;for(unsigned i=1;i<presetCount+macroActionCount;++i){const auto a=presetAction(i);if(buttonActionCategory(a)!=category)continue;if(!buttonActionAvailable(s.mode,s.selected,a))continue;if(current&&a==*current)chosen=static_cast<int>(names.size());names.push_back(presetLabel(i));indices.push_back(i);}if(category==7&&chosen<0&&!names.empty())chosen=0;std::vector<const wchar_t*> ptrs;for(auto& name:names)ptrs.push_back(name.c_str());if(gdi_engine::replace_dropdown_items(GetDlgItem(w,IDC_ACTION),ptrs.data(),static_cast<int>(ptrs.size()),chosen))for(unsigned j=0;j<indices.size();++j)SendDlgItemMessageW(w,IDC_ACTION,CB_SETITEMDATA,j,indices[j]);EnableWindow(GetDlgItem(w,IDC_APPLY),s.loaded&&SendDlgItemMessageW(w,IDC_ACTION,CB_GETCOUNT,0,0)>0);}
    else EnableWindow(GetDlgItem(w,IDC_APPLY),s.loaded);
    buttonLayout(w,s);
}
void buttonPopulate(HWND w,State& s){if(!s.loaded)return;const auto a=selectedAction(s);set(w,IDC_BUTTON_SELECTED,L"Función actual · "+std::wstring(buttonNames[s.selected]));matrixPopulate(w,s);InvalidateRect(GetDlgItem(w,IDC_BUTTON_MOUSE),nullptr,FALSE);for(unsigned i=0;i<7;++i)buttonPresentation(w,IDC_BUTTON_DOT_BASE+i,i==s.selected);categoryPopulate(w,s,buttonActionCategory(a),&a);}
void buttonsEnabled(HWND w,State& s,bool enabled){s.loaded=enabled;for(int id:{IDC_ACTION,IDC_VALUE,IDC_APPLY,IDC_BUTTON_MATRIX,IDC_KEY_COMBO1,IDC_KEY_COMBO2,IDC_KEY_COMBO3,IDC_KEY_CAPTURE,IDC_RAPID_INTERVAL,IDC_RAPID_COUNT,IDC_RESET_BUTTON,IDC_BUTTON_DISABLE,IDC_COUNTDOWN_SECONDS,IDC_COUNTDOWN_APPLY})EnableWindow(GetDlgItem(w,id),enabled);for(unsigned i=0;i<7;++i)EnableWindow(GetDlgItem(w,IDC_BUTTON_DOT_BASE+i),enabled);for(unsigned i=0;i<9;++i)EnableWindow(GetDlgItem(w,IDC_BUTTON_CATEGORY_BASE+i),enabled);for(unsigned i=0;i<4;++i)EnableWindow(GetDlgItem(w,IDC_BUTTON_MOD_BASE+i),enabled);}
constexpr UINT CapturedKey=WM_APP+74;
LRESULT CALLBACK captureProc(HWND h,UINT m,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR){
    if(m==WM_NCDESTROY){RemoveWindowSubclass(h,captureProc,id);return DefSubclassProc(h,m,wp,lp);}
    if(m==WM_GETDLGCODE){const auto* msg=reinterpret_cast<const MSG*>(lp);if(msg&&msg->wParam!=VK_TAB)return DLGC_WANTALLKEYS;}
    if(m==WM_KEYDOWN||m==WM_SYSKEYDOWN){if(wp==VK_TAB)return DefSubclassProc(h,m,wp,lp);const auto k=vkHid(static_cast<unsigned>(wp));if(k){unsigned mods=0;for(unsigned i=0;i<4;++i){const int vks[]={VK_CONTROL,VK_MENU,VK_SHIFT,VK_LWIN};if((GetKeyState(vks[i])&0x8000)||(i==3&&(GetKeyState(VK_RWIN)&0x8000)))mods|=1u<<i;}SendMessageW(GetParent(h),CapturedKey,k,mods);}return 0;}
    if(m==WM_CHAR||m==WM_SYSCHAR)return 0;return DefSubclassProc(h,m,wp,lp);
}
ButtonAction draftAction(HWND w,const State& s){
    if(s.category==8)return parseAction(w);
    if(s.category==1){unsigned mods=0;for(unsigned i=0;i<4;++i)if(checked(w,IDC_BUTTON_MOD_BASE+i))mods|=1u<<i;return keyboardDraft(mods,{chosenKey(w,IDC_KEY_COMBO1),chosenKey(w,IDC_KEY_COMBO2),chosenKey(w,IDC_KEY_COMBO3)}); }
    if(s.category==6){auto num=[&](int field){const auto v=get(w,field);if(v.empty()||v.size()>3||v.find_first_not_of(L"0123456789")!=std::wstring::npos)throw std::runtime_error("Intervalo y repeticiones: 1–255.");const auto x=std::stoul(v);if(!x||x>255)throw std::runtime_error("Intervalo y repeticiones: 1–255.");return static_cast<std::uint8_t>(x);};ButtonAction a{0x0B,static_cast<std::uint8_t>(chosenKey(w,IDC_KEY_COMBO1)),num(IDC_RAPID_INTERVAL),num(IDC_RAPID_COUNT)};if(!validButtonAction(a))throw std::runtime_error("Tecla de repetición no válida.");return a;}
    const auto row=SendDlgItemMessageW(w,IDC_ACTION,CB_GETCURSEL,0,0);if(row<0)throw std::runtime_error("Selecciona una acción.");const auto j=SendDlgItemMessageW(w,IDC_ACTION,CB_GETITEMDATA,row,0);if(j<1||j>=presetCount+macroActionCount)throw std::runtime_error("Acción inválida.");return presetAction(static_cast<unsigned>(j));
}
// AJ159 APEX visto desde arriba, dibujado a 3x y reducido para suavizar.
// Coordenadas de referencia: 404 x 761.
void drawMouse(const DRAWITEMSTRUCT& d,unsigned sel){
    const auto t=theme_for_window(d.hwndItem);const RECT r=d.rcItem;const int W=r.right-r.left,H=r.bottom-r.top,k=3;
    HDC dc=CreateCompatibleDC(d.hDC);HBITMAP bmp=CreateCompatibleBitmap(d.hDC,W*k,H*k);auto oldBmp=SelectObject(dc,bmp);
    const int ox=(W-MulDiv(H,404,761))/2;
    auto X=[&](int u){return k*ox+MulDiv(u,H*k,761);};auto Y=[&](int v){return MulDiv(v,H*k,761);};
    fill(dc,RECT{0,0,W*k,H*k},t.background);
    const int pt[][2]={{202,3},{270,3},{345,8},{372,40},{392,80},{394,230},{386,330},{378,430},{402,480},{402,570},{402,690},{320,758},{202,758},
        {84,758},{2,690},{2,570},{2,480},{26,430},{18,330},{10,230},{12,80},{32,40},{59,8},{134,3},{202,3}};
    POINT body[25];for(int i=0;i<25;++i)body[i]={X(pt[i][0]),Y(pt[i][1])};
    auto path=[&]{BeginPath(dc);PolyBezier(dc,body,25);CloseFigure(dc);EndPath(dc);};
    HBRUSH shell=CreateSolidBrush(RGB(255,88,14)),black=CreateSolidBrush(RGB(26,26,28)),acc=CreateSolidBrush(t.accent);
    HPEN seam=CreatePen(PS_SOLID,2*k,RGB(176,48,0)),none=CreatePen(PS_NULL,0,0);
    path();SelectObject(dc,shell);FillPath(dc);
    if(sel<2){const int save=SaveDC(dc);path();SelectClipPath(dc,RGN_AND);RECT half{X(sel?232:0),0,X(sel?404:172),Y(334)};FillRect(dc,&half,acc);RestoreDC(dc,save);}
    SelectObject(dc,seam);path();StrokePath(dc);
    auto line=[&](int x1,int y1,int x2,int y2){MoveToEx(dc,X(x1),Y(y1),nullptr);LineTo(dc,X(x2),Y(y2));};
    const POINT cut[]={{X(18),Y(324)},{X(60),Y(340)},{X(110),Y(340)},{X(202),Y(340)},{X(294),Y(340)},{X(344),Y(340)},{X(386),Y(324)}};
    PolyBezier(dc,cut,7);
    line(172,4,172,75);line(232,4,232,75);line(202,205,202,340);
    SelectObject(dc,none);
    auto pill=[&](int x1,int y1,int x2,int y2,int radius,HBRUSH b){SelectObject(dc,b);const int d2=MulDiv(radius*2,H*k,761);RoundRect(dc,X(x1),Y(y1),X(x2),Y(y2),d2,d2);};
    pill(170,74,234,209,30,black);
    pill(179,92,225,198,22,sel==2?acc:black);
    for(int y:{55,255})if(sel==(y<150?5u:6u))pill(182,y-22,222,y+22,20,acc);
    pill(178,336,226,347,4,black);
    pill(0,250,24,333,12,sel==3?acc:black);pill(0,362,24,455,12,sel==4?acc:black);
    SetStretchBltMode(d.hDC,HALFTONE);SetBrushOrgEx(d.hDC,0,0,nullptr);StretchBlt(d.hDC,r.left,r.top,W,H,dc,0,0,W*k,H*k,SRCCOPY);
    SelectObject(dc,GetStockObject(BLACK_PEN));SelectObject(dc,GetStockObject(WHITE_BRUSH));SelectObject(dc,oldBmp);
    DeleteObject(bmp);DeleteObject(shell);DeleteObject(black);DeleteObject(acc);DeleteObject(seam);DeleteObject(none);DeleteDC(dc);
}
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
// Lista de las siete asignaciones, con el cambio pendiente de la fila elegida.
void refreshRows(HWND w,State& s){
    bool dirty=false;
    for(unsigned i=0;i<7;++i){
        ButtonAction a{};std::copy_n(s.block.begin()+4*ApexButtonSlots[i],4,a.begin());
        std::wstring text=std::wstring(buttonNames[i])+L"  —  "+(s.loaded?actionLabel(a):std::wstring(L"…"));
        if(s.loaded&&i==s.selected)try{const auto d=draftAction(w,s);if(d!=a){dirty=true;text+=L"  →  "+actionLabel(d)+L" (sin guardar)";}}catch(const std::exception&){}
        SetDlgItemTextW(w,ButtonRow+i,text.c_str());buttonPresentation(w,ButtonRow+i,i==s.selected);EnableWindow(GetDlgItem(w,ButtonRow+i),s.loaded);
    }
    EnableWindow(GetDlgItem(w,IDC_APPLY),dirty);EnableWindow(GetDlgItem(w,ButtonUndo),s.loaded&&s.undoRow>=0);
}
INT_PTR CALLBACK buttonDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(s&&s->loaded&&msg==WM_COMMAND&&HIWORD(wp)==BN_CLICKED&&LOWORD(wp)>=ButtonRow&&LOWORD(wp)<ButtonRow+7){s->selected=LOWORD(wp)-ButtonRow;buttonPopulate(w,*s);refreshRows(w,*s);return TRUE;}
    const auto result=buttonDialogCore(w,msg,wp,lp);
    s=reinterpret_cast<State*>(GetWindowLongPtrW(w,DWLP_USER));
    if(s&&(msg==WM_INITDIALOG||msg==WM_COMMAND||msg==CapturedKey))refreshRows(w,*s);
    return result;
}
// Native controls represent the same ten D3 fields as the protocol.
constexpr int generalIds[]={IDC_GEN_DEBOUNCE,IDC_GEN_SCROLL,IDC_GEN_RIPPLE,IDC_GEN_LOD,IDC_GEN_STRAIGHT,IDC_GEN_SLEEP_BT,IDC_GEN_SLEEP_RF,IDC_GEN_DOUBLE,IDC_GEN_BTNWHEEL};
void generalEnabled(HWND w,State& s,bool enabled){
    s.loaded=enabled;for(int id:{IDC_GEN_EXPORT,IDC_GEN_IMPORT,IDC_RESET_PARAMETERS,IDC_PROFILE_BACKUP,IDC_PROFILE_RESTORE,IDC_PROFILE_COPY,IDC_PROFILE_EXPORT_ONE,IDC_PROFILE_IMPORT_ONE,IDC_MENU_PROFILE,IDC_MENU_BACKUP})EnableWindow(GetDlgItem(w,id),enabled);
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
    // Keep the GDIEngine toggle button style; preserve unknown values if unchanged.
    CheckDlgButton(w,id,value>1?BST_INDETERMINATE:value?BST_CHECKED:BST_UNCHECKED);
}
unsigned checkedValue(HWND w,int id,unsigned old){
    const auto state=IsDlgButtonChecked(w,id);
    return state==BST_INDETERMINATE?old:state==BST_CHECKED?1u:old>1?old:0u;
}
void generalPopulate(HWND w,State& s){
    if(SendDlgItemMessageW(w,IDC_GEN_LOD,CB_GETCOUNT,0,0)==0){option(w,IDC_GEN_LOD,L"0,7 mm",0);option(w,IDC_GEN_LOD,L"1 mm",1);option(w,IDC_GEN_LOD,L"2 mm",2);}
    for(int id:{IDC_GEN_SLEEP_BT,IDC_GEN_SLEEP_RF})if(SendDlgItemMessageW(w,id,CB_GETCOUNT,0,0)==0){option(w,id,L"Desactivado",0);option(w,id,L"20 s",20);for(unsigned m=1;m<=60;++m)option(w,id,std::to_wstring(m)+L" min",m*60);}
    selectOption(w,IDC_GEN_LOD,settingValue(s.block,Setting::Lod));
    set(w,IDC_GEN_DOUBLE,std::to_wstring(settingValue(s.block,Setting::DoubleClick)));
    set(w,IDC_GEN_BTNWHEEL,std::to_wstring(settingValue(s.block,Setting::ButtonToWheel)));
    selectOption(w,IDC_GEN_SLEEP_BT,settingValue(s.block,Setting::SleepBluetooth));
    selectOption(w,IDC_GEN_SLEEP_RF,settingValue(s.block,Setting::SleepReceiver));
    sliderValue(w,IDC_GEN_DEBOUNCE,IDC_GEN_DEBOUNCE_VALUE,settingValue(s.block,Setting::Debounce),10);
    sliderValue(w,IDC_GEN_SCROLL,IDC_GEN_SCROLL_VALUE,settingValue(s.block,Setting::Scroll),255);
    checkValue(w,IDC_GEN_RIPPLE,settingValue(s.block,Setting::Ripple));
    
    checkValue(w,IDC_GEN_STRAIGHT,settingValue(s.block,Setting::Straight));
    set(w,IDC_CONTEXT,std::wstring(modeName(s.mode))+L" | Perfil "+std::to_wstring(s.block[8]+1));
    generalEnabled(w,s,true);
}
unsigned sleepNumber(HWND w,int id,unsigned old){const auto value=optionValue(w,id);if(value!=old&&!validSleep(value))throw std::runtime_error("Suspensión no válida.");return value;}
unsigned parameterNumber(HWND w,int id,unsigned old){
    const auto value=dpiNumber(w,id);
    if(value!=old&&(value<1||value>255))throw std::runtime_error("Parámetro: 1–255.");
    return value;
}
GeneralValues generalValues(HWND w,const State& s){
    return {static_cast<unsigned>(SendDlgItemMessageW(w,IDC_GEN_DEBOUNCE,TBM_GETPOS,0,0)),
        settingValue(s.block,Setting::Profile),static_cast<unsigned>(SendDlgItemMessageW(w,IDC_GEN_SCROLL,TBM_GETPOS,0,0)),
        checkedValue(w,IDC_GEN_RIPPLE,settingValue(s.block,Setting::Ripple)),optionValue(w,IDC_GEN_LOD),
        checkedValue(w,IDC_GEN_STRAIGHT,settingValue(s.block,Setting::Straight)),sleepNumber(w,IDC_GEN_SLEEP_BT,settingValue(s.block,Setting::SleepBluetooth)),sleepNumber(w,IDC_GEN_SLEEP_RF,settingValue(s.block,Setting::SleepReceiver)),
        parameterNumber(w,IDC_GEN_DOUBLE,settingValue(s.block,Setting::DoubleClick)),parameterNumber(w,IDC_GEN_BTNWHEEL,settingValue(s.block,Setting::ButtonToWheel))};
}
std::wstring parameterPath(HWND w,bool save){wchar_t path[32768]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=GetAncestor(w,GA_ROOTOWNER);of.lpstrFilter=L"Parámetros APEX\0*.ajp\0\0";of.lpstrFile=path;of.nMaxFile=32768;of.lpstrDefExt=L"ajp";of.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);return (save?GetSaveFileNameW(&of):GetOpenFileNameW(&of))?path:L"";}
void stageParameters(HWND w,State& s,const GeneralValues& v){
    buildGeneralWrite(s.block,v); // prevalidate without HID IO
    sliderValue(w,IDC_GEN_DEBOUNCE,IDC_GEN_DEBOUNCE_VALUE,v[0],10);sliderValue(w,IDC_GEN_SCROLL,IDC_GEN_SCROLL_VALUE,v[2],255);
    checkValue(w,IDC_GEN_RIPPLE,v[3]);selectOption(w,IDC_GEN_LOD,v[4]);checkValue(w,IDC_GEN_STRAIGHT,v[5]);
    selectOption(w,IDC_GEN_SLEEP_BT,v[6]);selectOption(w,IDC_GEN_SLEEP_RF,v[7]);set(w,IDC_GEN_DOUBLE,std::to_wstring(v[8]));set(w,IDC_GEN_BTNWHEEL,std::to_wstring(v[9]));
}
std::wstring backupPath(HWND w,bool save,bool single=false){wchar_t path[32768]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=GetAncestor(w,GA_ROOTOWNER);of.lpstrFilter=single?L"Perfil APEX\0*.ajf\0\0":L"Respaldo integral APEX\0*.ajb\0\0";of.lpstrFile=path;of.nMaxFile=32768;of.lpstrDefExt=single?L"ajf":L"ajb";of.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);return (save?GetSaveFileNameW(&of):GetOpenFileNameW(&of))?path:L"";}
struct TargetState{unsigned from,to;};
INT_PTR CALLBACK targetDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){auto* s=reinterpret_cast<TargetState*>(GetWindowLongPtrW(w,DWLP_USER));if(msg==WM_INITDIALOG){s=reinterpret_cast<TargetState*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);styleEditorPage(w,false);for(unsigned i=0;i<8;++i)if(i!=s->from)option(w,IDC_PROFILE_TARGET,L"Perfil "+std::to_wstring(i+1),i);select(w,IDC_PROFILE_TARGET,0);return TRUE;}if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,IDCANCEL);return TRUE;}if(s&&msg==WM_COMMAND&&LOWORD(wp)==IDOK){s->to=optionValue(w,IDC_PROFILE_TARGET);EndDialog(w,IDOK);return TRUE;}return FALSE;}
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
EditorPage createEditorPage(HWND owner,Mode mode,Editor editor){
    auto state=std::make_shared<State>();state->mode=mode;state->editor=editor;
    auto w=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(editor==Editor::General?IDD_GENERAL_EDITOR:editor==Editor::Dpi?IDD_DPI_EDITOR:IDD_EDITOR),owner,editor==Editor::General?generalDialog:editor==Editor::Dpi?dpiDialog:buttonDialog,reinterpret_cast<LPARAM>(state.get()));
    return {w,w?state:nullptr};
}
}

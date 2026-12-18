#include "ExtraUi.h"
#include "Hid.h"
#include "NativeUi.h"
#include "Resource.h"
#include "Text.h"
#include "TftImage.h"
#include "Macro.h"
#include <commdlg.h>
#include <objidl.h>
#include <gdiplus.h>
#include <iterator>
#include <algorithm>
#include <array>
#include <memory>
#include <sstream>
#include <iomanip>
#include <thread>
#include <string>
#include <fstream>
#include <filesystem>
namespace aj159apexcontrol {
namespace {
void set(HWND w,int id,const std::wstring& s){SetDlgItemTextW(w,id,s.c_str());}
std::wstring text(HWND w,int id){const int n=GetWindowTextLengthW(GetDlgItem(w,id));std::wstring s(static_cast<size_t>(n)+1,L'\0');const int k=GetDlgItemTextW(w,id,s.data(),n+1);s.resize(k);return s;}
unsigned number(const std::wstring& s,unsigned max){if(s.empty()||s.size()>5||s.find_first_not_of(L"0123456789")!=std::wstring::npos)throw std::runtime_error("Introduce un número válido.");const auto n=std::stoul(s);if(n>max)throw std::runtime_error("Número fuera de rango.");return static_cast<unsigned>(n);}
unsigned selection(HWND w,int id,unsigned count){const auto v=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);if(v<0||static_cast<unsigned>(v)>=count)throw std::runtime_error("Selección inválida.");return static_cast<unsigned>(v);}
void items(HWND w,int id,unsigned count){for(unsigned i=1;i<=count;++i){const auto s=std::to_wstring(i);SendDlgItemMessageW(w,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s.c_str()));}SendDlgItemMessageW(w,id,CB_SETCURSEL,0,0);}
void error(HWND w,const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}
bool confirm(HWND w,const wchar_t* msg){return MessageBoxW(w,msg,L"Operación experimental",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES;}
std::wstring filePath(HWND w,bool save,const wchar_t* filter,const wchar_t* ext){wchar_t path[32768]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=w;of.lpstrFilter=filter;of.lpstrFile=path;of.nMaxFile=static_cast<DWORD>(std::size(path));of.lpstrDefExt=ext;of.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);return (save?GetSaveFileNameW(&of):GetOpenFileNameW(&of))?path:L"";}
struct GdiPlus {ULONG_PTR token=0;GdiPlus(){Gdiplus::GdiplusStartupInput in;if(Gdiplus::GdiplusStartup(&token,&in,nullptr)!=Gdiplus::Ok)throw std::runtime_error("No se inició GDI+.");}~GdiPlus(){Gdiplus::GdiplusShutdown(token);}};
struct TftState {std::vector<TftRgb> frames;unsigned delay=50,index=0;bool busy=false,playing=false;std::thread worker;std::wstring result;};
void gdCheck(Gdiplus::Status s){if(s!=Gdiplus::Ok)throw std::runtime_error("No se pudo decodificar la imagen.");}
std::vector<TftRgb> loadImage(const wchar_t* path,unsigned& delay){
    using namespace Gdiplus;
    GdiPlus gd;Image source(path);gdCheck(source.GetLastStatus());const auto sw=source.GetWidth(),sh=source.GetHeight();
    if(!sw||!sh||sw>8192||sh>8192||static_cast<unsigned long long>(sw)*sh>32000000)throw std::runtime_error("Dimensiones de imagen fuera del límite local.");
    GUID format{};gdCheck(source.GetRawFormat(&format));const bool gif=IsEqualGUID(format,ImageFormatGIF)!=0;
    if(!gif&&!IsEqualGUID(format,ImageFormatPNG)&&!IsEqualGUID(format,ImageFormatJPEG)&&!IsEqualGUID(format,ImageFormatBMP))throw std::runtime_error("Formato no admitido; usa PNG, JPG, BMP o GIF.");
    const UINT n=gif?source.GetFrameCount(&FrameDimensionTime):1;
    if(!n||n>TftMaxFrames)throw std::runtime_error("GIF: máximo 194 fotogramas según descriptor APEX; transferencia experimental.");
    delay=50;
    if(n>1){const auto size=source.GetPropertyItemSize(PropertyTagFrameDelay);if(size&&size<=65536){std::vector<BYTE> mem(size);auto* prop=reinterpret_cast<PropertyItem*>(mem.data());if(source.GetPropertyItem(PropertyTagFrameDelay,size,prop)==Ok&&prop->value&&prop->length>=n*4){const auto* v=static_cast<const BYTE*>(prop->value);unsigned long long sum=0;for(UINT i=0;i<n;++i){unsigned ticks=0;for(unsigned j=0;j<4;++j)ticks|=unsigned(v[4*i+j])<<(8*j);sum+=10ull*ticks;}delay=static_cast<unsigned>((std::min)(255ull,(std::max)(1ull,sum/n)));}}}
    std::vector<TftRgb> frames;frames.reserve(n);
    for(UINT i=0;i<n;++i){if(gif)gdCheck(source.SelectActiveFrame(&FrameDimensionTime,i));Bitmap target(128,128,PixelFormat24bppRGB);gdCheck(target.GetLastStatus());
        {Graphics g(&target);gdCheck(g.Clear(Color(255,0,0,0)));gdCheck(g.SetInterpolationMode(InterpolationModeHighQualityBicubic));const auto scale=(std::min)(128.0/sw,128.0/sh);const int w=(std::max)(1,int(sw*scale+0.5)),h=(std::max)(1,int(sh*scale+0.5));gdCheck(g.DrawImage(&source,Rect((128-w)/2,(128-h)/2,w,h)));}
        TftRgb rgb{};Rect rect(0,0,128,128);BitmapData data{};gdCheck(target.LockBits(&rect,ImageLockModeRead,PixelFormat24bppRGB,&data));
        for(int y=0;y<128;++y){const auto* row=static_cast<const BYTE*>(data.Scan0)+y*data.Stride;for(int x=0;x<128;++x){const auto k=3*(y*128+x);rgb[k]=row[3*x+2];rgb[k+1]=row[3*x+1];rgb[k+2]=row[3*x];}}
        gdCheck(target.UnlockBits(&data));frames.push_back(std::move(rgb));}
    return frames;
}
void saveDesign(const std::wstring& path,const TftState& s){std::ofstream f(std::filesystem::path(path),std::ios::binary|std::ios::trunc);const char header[]={'A','J','T','1',static_cast<char>(s.frames.size()),static_cast<char>(s.delay)};f.write(header,sizeof(header));for(const auto& frame:s.frames)f.write(reinterpret_cast<const char*>(frame.data()),frame.size());if(!f)throw std::runtime_error("No se pudo guardar el diseño.");}
void loadDesign(const std::wstring& path,TftState& s){std::ifstream f(std::filesystem::path(path),std::ios::binary);unsigned char h[6]{};f.read(reinterpret_cast<char*>(h),6);if(!f||h[0]!='A'||h[1]!='J'||h[2]!='T'||h[3]!='1'||!h[4]||h[4]>TftMaxFrames||!h[5])throw std::runtime_error("Diseño inválido.");std::vector<TftRgb> frames(h[4]);for(auto& frame:frames)f.read(reinterpret_cast<char*>(frame.data()),frame.size());if(!f||f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Longitud de diseño inválida.");s.frames=std::move(frames);s.delay=h[5];s.index=0;}
void preview(HWND w,TftState& s){InvalidateRect(GetDlgItem(w,IDC_TFT_PREVIEW),nullptr,FALSE);set(w,IDC_TFT_FRAME,s.frames.empty()?L"Sin imagen":L"Fotograma "+std::to_wstring(s.index+1)+L" / "+std::to_wstring(s.frames.size()));}
constexpr UINT TftProgress=WM_APP+40,TftFinished=WM_APP+41;
void tftProgress(void* context,unsigned done,unsigned total){PostMessageW(static_cast<HWND>(context),TftProgress,done,total);}
void tftEnabled(HWND w,TftState& s){const bool loaded=!s.frames.empty();EnableWindow(GetDlgItem(w,IDC_TFT_OPEN),!s.busy);EnableWindow(GetDlgItem(w,IDC_TFT_LAYER),loaded&&!s.busy&&s.frames.size()==1);EnableWindow(GetDlgItem(w,IDC_TFT_DELAY),loaded&&!s.busy&&s.frames.size()>1);EnableWindow(GetDlgItem(w,IDC_APPLY),loaded&&!s.busy);EnableWindow(GetDlgItem(w,IDCANCEL),!s.busy);for(int id:{IDC_TFT_PREV,IDC_TFT_NEXT,IDC_TFT_PLAY,IDC_TFT_DUP,IDC_TFT_REMOVE,IDC_TFT_LEFT,IDC_TFT_RIGHT,IDC_TFT_SAVE,IDC_TFT_ROTATE,IDC_TFT_FLIP})EnableWindow(GetDlgItem(w,id),loaded&&!s.busy);for(int id:{IDC_TFT_APPEND,IDC_TFT_LOAD})EnableWindow(GetDlgItem(w,id),!s.busy);}
INT_PTR CALLBACK tftDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<TftState*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){s=reinterpret_cast<TftState*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);preferRoundedCorners(w);items(w,IDC_TFT_LAYER,5);set(w,IDC_TFT_DELAY,L"50");set(w,IDC_RESULT,L"Abre una imagen. Cierra el software oficial antes de enviar.");tftEnabled(w,*s);return TRUE;}
    if(!s)return FALSE;
    if(msg==WM_CLOSE){if(!s->busy)EndDialog(w,0);return TRUE;}
    if(msg==WM_TIMER&&wp==1){if(!s->busy&&s->playing&&s->frames.size()>1){s->index=(s->index+1)%static_cast<unsigned>(s->frames.size());preview(w,*s);}return TRUE;}
    if(msg==WM_DRAWITEM&&wp==IDC_TFT_PREVIEW){const auto* di=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);FillRect(di->hDC,&di->rcItem,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));if(!s->frames.empty()){std::array<BYTE,128*128*3> bgr{};const auto& rgb=s->frames[s->index];for(size_t i=0;i<bgr.size();i+=3){bgr[i]=rgb[i+2];bgr[i+1]=rgb[i+1];bgr[i+2]=rgb[i];}BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=128;bi.bmiHeader.biHeight=-128;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=24;bi.bmiHeader.biCompression=BI_RGB;const int n=(std::min)(di->rcItem.right-di->rcItem.left,di->rcItem.bottom-di->rcItem.top);StretchDIBits(di->hDC,di->rcItem.left,di->rcItem.top,n,n,0,0,128,128,bgr.data(),&bi,DIB_RGB_COLORS,SRCCOPY);}return TRUE;}
    if(msg==TftProgress){set(w,IDC_RESULT,L"Enviados "+std::to_wstring(wp)+L" de "+std::to_wstring(lp)+L" fotogramas. No desconectes.");return TRUE;}
    if(msg==TftFinished){if(s->worker.joinable())s->worker.join();s->busy=false;tftEnabled(w,*s);set(w,IDC_RESULT,s->result);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    const auto id=LOWORD(wp);if(s->busy)return TRUE;if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
    if(id==IDC_TFT_DELAY&&HIWORD(wp)==EN_CHANGE){try{auto d=number(text(w,id),255);if(d){s->delay=d;if(s->frames.size()>1)SetTimer(w,1,d,nullptr);}}catch(const std::exception&){}return TRUE;}
    try{
        if(id==IDC_TFT_OPEN||id==IDC_TFT_APPEND){wchar_t path[32768]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=w;of.lpstrFilter=L"Imágenes\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0Todos\0*.*\0";of.lpstrFile=path;of.nMaxFile=static_cast<DWORD>(std::size(path));of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(!GetOpenFileNameW(&of))return TRUE;unsigned delay=50;auto f=loadImage(path,delay);KillTimer(w,1);s->playing=false;if(id==IDC_TFT_APPEND&&!s->frames.empty()){if(s->frames.size()+f.size()>TftMaxFrames)throw std::runtime_error("Máximo 194 fotogramas.");s->index=static_cast<unsigned>(s->frames.size());s->frames.insert(s->frames.end(),f.begin(),f.end());delay=s->delay;}else{s->frames=std::move(f);s->index=0;}s->delay=delay;set(w,IDC_TFT_DELAY,std::to_wstring(delay));if(s->frames.size()>1){SendDlgItemMessageW(w,IDC_TFT_LAYER,CB_SETCURSEL,0,0);s->playing=true;SetTimer(w,1,delay,nullptr);}preview(w,*s);tftEnabled(w,*s);set(w,IDC_RESULT,L"Vista previa lista. Aún no se escribió en el dispositivo.");return TRUE;}
        if(id==IDC_TFT_LOAD||id==IDC_TFT_SAVE){const auto path=filePath(w,id==IDC_TFT_SAVE,L"Diseño TFT APEX\0*.ajt\0\0",L"ajt");if(path.empty())return TRUE;if(id==IDC_TFT_SAVE){if(!s->frames.empty())saveDesign(path,*s);}else{loadDesign(path,*s);s->playing=false;KillTimer(w,1);set(w,IDC_TFT_DELAY,std::to_wstring(s->delay));preview(w,*s);tftEnabled(w,*s);}return TRUE;}
        if(id>=IDC_TFT_PLAY&&id<=IDC_TFT_FLIP&&id!=IDC_TFT_APPEND&&!s->frames.empty()){
            if(id==IDC_TFT_PLAY){s->playing=!s->playing;if(s->playing&&s->frames.size()>1)SetTimer(w,1,s->delay,nullptr);else KillTimer(w,1);return TRUE;}
            s->playing=false;KillTimer(w,1);auto& f=s->frames;auto& i=s->index;
            if(id==IDC_TFT_PREV&&i>0)--i;else if(id==IDC_TFT_NEXT&&i+1<f.size())++i;
            else if(id==IDC_TFT_DUP){if(f.size()>=TftMaxFrames)throw std::runtime_error("Máximo 194 fotogramas.");auto copy=f[i];f.insert(f.begin()+i+1,copy);++i;}
            else if(id==IDC_TFT_REMOVE){f.erase(f.begin()+i);if(i>=f.size())i=f.empty()?0:static_cast<unsigned>(f.size()-1);}
            else if(id==IDC_TFT_LEFT&&i>0){std::swap(f[i],f[i-1]);--i;}else if(id==IDC_TFT_RIGHT&&i+1<f.size()){std::swap(f[i],f[i+1]);++i;}
            else if(id==IDC_TFT_ROTATE||id==IDC_TFT_FLIP){const auto old=f[i];for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){const unsigned sx=id==IDC_TFT_ROTATE?y:127-x,sy=id==IDC_TFT_ROTATE?127-x:y;std::copy_n(old.begin()+3*(sy*128+sx),3,f[i].begin()+3*(y*128+x));}}
            preview(w,*s);tftEnabled(w,*s);return TRUE;
        }
        if(id==IDC_APPLY&&!s->frames.empty()){const auto layer=selection(w,IDC_TFT_LAYER,5);const auto delay=s->frames.size()>1?number(text(w,IDC_TFT_DELAY),255):0;if(s->frames.size()>1&&!delay)throw std::runtime_error("Intervalo GIF mínimo: 1 ms.");if(!confirm(w,L"La transferencia sobrescribe la imagen de la capa. No existe lectura de respaldo ni verificación de píxeles. No desconectes la base. ¿Continuar?"))return TRUE;
            s->busy=true;tftEnabled(w,*s);set(w,IDC_RESULT,L"Preparando A5. No desconectes la base.");
            try{s->worker=std::thread([w,s,layer,delay]{try{OperationLock lock;Hid h(Mode::Receiver);Protocol p(h);p.readTftVersion();uploadTft(h,s->frames,layer,delay,tftProgress,w);s->result=L"Transferencia finalizada. Comprueba físicamente la pantalla.";}catch(const std::exception& e){s->result=L"ERROR: "+widen(e.what())+L" No reintentar sin revisar la base.";}PostMessageW(w,TftFinished,0,0);});}catch(...){s->busy=false;tftEnabled(w,*s);throw;}return TRUE;}
    }catch(const std::exception& e){error(w,e);return TRUE;}return FALSE;
}
struct MacroState{Mode mode;MacroBytes snapshot{};unsigned slot=0;bool loaded=false;};
void macroEnabled(HWND w,MacroState& s,bool loaded){s.loaded=loaded;for(int id:{IDC_MACRO_REPEAT,IDC_MACRO_EVENTS,IDC_APPLY,IDC_MACRO_LIST,IDC_MACRO_CODE,IDC_MACRO_DOWN,IDC_MACRO_DELAY,IDC_MACRO_ADD,IDC_MACRO_REMOVE,IDC_MACRO_UP,IDC_MACRO_MOVE_DOWN,IDC_MACRO_SAVE,IDC_MACRO_LOAD})EnableWindow(GetDlgItem(w,id),loaded);}
std::wstring macroText(const MacroDraft& d){std::wostringstream out;for(auto e:d.events)out<<std::uppercase<<std::hex<<std::setw(2)<<std::setfill(L'0')<<e.code<<L' '<<(e.down?L"down":L"up")<<L' '<<std::dec<<e.delay<<L"\r\n";return out.str();}
MacroDraft draftMacro(HWND w){MacroDraft d;d.repeats=number(text(w,IDC_MACRO_REPEAT),65535);std::wistringstream lines(text(w,IDC_MACRO_EVENTS));std::wstring line;while(std::getline(lines,line)){std::wistringstream row(line);std::wstring key,action,delay,extra;if(!(row>>key))continue;if(!(row>>action>>delay)||row>>extra||key.size()!=2||key.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos||(action!=L"down"&&action!=L"up"))throw std::runtime_error("Formato de evento: 04 down 100.");d.events.push_back({static_cast<unsigned>(std::stoul(key,nullptr,16)),action==L"down",number(delay,65535)});}return d;}
void macroRows(HWND w,const MacroDraft& d){SendDlgItemMessageW(w,IDC_MACRO_LIST,LB_RESETCONTENT,0,0);for(const auto& e:d.events){const auto label=macroText(MacroDraft{0,{e}});SendDlgItemMessageW(w,IDC_MACRO_LIST,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));}}
INT_PTR CALLBACK macroDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){auto* s=reinterpret_cast<MacroState*>(GetWindowLongPtrW(w,DWLP_USER));if(msg==WM_INITDIALOG){s=reinterpret_cast<MacroState*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);preferRoundedCorners(w);items(w,IDC_MACRO_SLOT,MacroSlots);SendDlgItemMessageW(w,IDC_MACRO_EVENTS,EM_SETLIMITTEXT,8192,0);set(w,IDC_MACRO_CODE,L"04");set(w,IDC_MACRO_DELAY,L"100");CheckDlgButton(w,IDC_MACRO_DOWN,BST_CHECKED);macroEnabled(w,*s,false);set(w,IDC_RESULT,L"Selecciona slot y lee antes de editar. USB / 2.4 GHz.");return TRUE;}if(!s)return FALSE;if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}if(msg!=WM_COMMAND)return FALSE;const int id=LOWORD(wp);if(id==IDCANCEL){EndDialog(w,0);return TRUE;}if(id==IDC_MACRO_SLOT&&HIWORD(wp)==CBN_SELCHANGE){macroEnabled(w,*s,false);set(w,IDC_MACRO_EVENTS,L"");set(w,IDC_MACRO_REPEAT,L"");return TRUE;}
    try{
    if(id==IDC_MACRO_EVENTS&&HIWORD(wp)==EN_CHANGE){try{macroRows(w,draftMacro(w));}catch(const std::exception&){}return TRUE;}
    if(s->loaded&&(id==IDC_MACRO_ADD||id==IDC_MACRO_REMOVE||id==IDC_MACRO_UP||id==IDC_MACRO_MOVE_DOWN||id==IDC_MACRO_SAVE||id==IDC_MACRO_LOAD)){
        auto d=draftMacro(w);auto row=SendDlgItemMessageW(w,IDC_MACRO_LIST,LB_GETCURSEL,0,0);
        if(id==IDC_MACRO_SAVE||id==IDC_MACRO_LOAD){auto path=filePath(w,id==IDC_MACRO_SAVE,L"Macro APEX\0*.ajm\0\0",L"ajm");if(path.empty())return TRUE;if(id==IDC_MACRO_SAVE){auto raw=encodeMacro(d);std::ofstream f(std::filesystem::path(path),std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(raw.data()),raw.size());if(!f)throw std::runtime_error("No se guardó la macro.");return TRUE;}else{MacroBytes raw{};std::ifstream f(std::filesystem::path(path),std::ios::binary);f.read(reinterpret_cast<char*>(raw.data()),raw.size());if(!f||f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Archivo macro inválido.");d=decodeMacro(raw);}}
        else if(id==IDC_MACRO_ADD){auto key=text(w,IDC_MACRO_CODE);if(key.size()!=2||key.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos)throw std::runtime_error("Código HID: dos cifras HEX.");d.events.push_back({static_cast<unsigned>(std::stoul(key,nullptr,16)),IsDlgButtonChecked(w,IDC_MACRO_DOWN)==BST_CHECKED,number(text(w,IDC_MACRO_DELAY),65535)});row=static_cast<LRESULT>(d.events.size()-1);}
        else if(row>=0&&static_cast<size_t>(row)<d.events.size()){auto i=static_cast<size_t>(row);if(id==IDC_MACRO_REMOVE)d.events.erase(d.events.begin()+i);else if(id==IDC_MACRO_UP&&i>0){std::swap(d.events[i],d.events[i-1]);--row;}else if(id==IDC_MACRO_MOVE_DOWN&&i+1<d.events.size()){std::swap(d.events[i],d.events[i+1]);++row;}}
        encodeMacro(d);set(w,IDC_MACRO_REPEAT,std::to_wstring(d.repeats));set(w,IDC_MACRO_EVENTS,macroText(d));macroRows(w,d);if(row>=0)SendDlgItemMessageW(w,IDC_MACRO_LIST,LB_SETCURSEL,row,0);return TRUE;
    }
    if(id==IDC_READ){macroEnabled(w,*s,false);const auto slot=selection(w,IDC_MACRO_SLOT,MacroSlots);OperationLock lock;Hid h(s->mode);Protocol p(h);const auto raw=p.readMacro(slot);if(p.readMacro(slot)!=raw)throw std::runtime_error("Dos lecturas macro no coinciden.");const auto d=decodeMacro(raw);s->slot=slot;s->snapshot=raw;set(w,IDC_MACRO_REPEAT,std::to_wstring(d.repeats));set(w,IDC_MACRO_EVENTS,macroText(d));macroRows(w,d);macroEnabled(w,*s,true);set(w,IDC_RESULT,L"Lecturas coincidentes. Edita los eventos y guarda.");return TRUE;}
    if(id==IDC_APPLY&&s->loaded){const auto raw=encodeMacro(draftMacro(w));macroWritePackets(s->slot,raw);if(!confirm(w,L"Este slot puede estar asignado en otros perfiles. ¿Guardar la macro en la memoria del mouse?"))return TRUE;macroEnabled(w,*s,false);OperationLock lock;Hid h(s->mode);Protocol p(h);const auto changed=p.applyMacro(s->slot,s->snapshot,raw);set(w,IDC_RESULT,changed?L"Macro verificada por relectura. Lee antes de otra escritura.":L"Sin cambios. Lee antes de editar.");return TRUE;}}
    catch(const std::exception& e){error(w,e);return TRUE;}return FALSE;}
INT_PTR CALLBACK countdownDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){if(msg==WM_INITDIALOG){SetWindowLongPtrW(w,DWLP_USER,lp);preferRoundedCorners(w);set(w,IDC_COUNTDOWN_SECONDS,L"30");return TRUE;}if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,0);return TRUE;}if(msg==WM_COMMAND&&LOWORD(wp)==IDC_APPLY){try{const auto n=number(text(w,IDC_COUNTDOWN_SECONDS),99);countdownPacket(n);if(!confirm(w,L"Se enviará la duración al mouse sin relectura. ¿Continuar?"))return TRUE;OperationLock lock;Hid h(static_cast<Mode>(GetWindowLongPtrW(w,DWLP_USER)));Protocol p(h);p.setCountdown(n);MessageBoxW(w,L"Comando enviado. Comprueba la cuenta regresiva físicamente.",L"Cuenta regresiva",MB_OK);EndDialog(w,0);}catch(const std::exception& e){MessageBoxW(w,widen(e.what()).c_str(),L"Error",MB_OK|MB_ICONWARNING);}return TRUE;}return FALSE;}
}
void openTftEditor(HWND owner){TftState s;DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_TFT_EDITOR),owner,tftDialog,reinterpret_cast<LPARAM>(&s));if(s.worker.joinable())s.worker.join();}
void openMacroEditor(HWND owner,Mode mode){MacroState s{mode};DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_MACRO_EDITOR),owner,macroDialog,reinterpret_cast<LPARAM>(&s));}
void openCountdownEditor(HWND owner,Mode mode){DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_COUNTDOWN_EDITOR),owner,countdownDialog,static_cast<LPARAM>(mode));}
}

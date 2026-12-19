#include "ExtraUi.h"
#include "Hid.h"
#include "UiDialog.h"
#include "GDIColorPicker.hpp"
#include "GDIGrid.hpp"
#include "GDIWindow.hpp"
#include "Resource.h"
#include "Text.h"
#include "TftImage.h"
#include "Macro.h"
#include <commdlg.h>
#include <commctrl.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <iterator>
#include <cstdlib>
#include <cwchar>
#include <algorithm>
#include <array>
#include <memory>
#include <sstream>
#include <iomanip>
#include <thread>
#include <string>
#include <fstream>
#include <filesystem>
#include <set>
namespace aj159apexcontrol {
namespace {
void set(HWND w,int id,const std::wstring& s){if(id==IDC_RESULT)pageStatus(w,s.c_str());else SetDlgItemTextW(w,id,s.c_str());}
std::wstring text(HWND w,int id){const int n=GetWindowTextLengthW(GetDlgItem(w,id));std::wstring s(static_cast<size_t>(n)+1,L'\0');const int k=GetDlgItemTextW(w,id,s.data(),n+1);s.resize(k);return s;}
unsigned number(const std::wstring& s,unsigned max){if(s.empty()||s.size()>5||s.find_first_not_of(L"0123456789")!=std::wstring::npos)throw std::runtime_error("Introduce un número válido.");const auto n=std::stoul(s);if(n>max)throw std::runtime_error("Número fuera de rango.");return static_cast<unsigned>(n);}
unsigned selection(HWND w,int id,unsigned count){const auto v=SendDlgItemMessageW(w,id,CB_GETCURSEL,0,0);if(v<0||static_cast<unsigned>(v)>=count)throw std::runtime_error("Selección inválida.");return static_cast<unsigned>(v);}
void items(HWND w,int id,unsigned count){for(unsigned i=1;i<=count;++i){const auto s=std::to_wstring(i);SendDlgItemMessageW(w,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s.c_str()));}SendDlgItemMessageW(w,id,CB_SETCURSEL,0,0);}
void error(HWND w,const std::exception& e){set(w,IDC_RESULT,L"ERROR: "+widen(e.what()));}
bool confirm(HWND w,const wchar_t* msg){return aj159apexcontrol::uiMessage(GetAncestor(w,GA_ROOTOWNER),msg,L"Confirmar operación",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES;}
std::wstring libraryFolder(const wchar_t* ext){wchar_t root[32768]{};const auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",root,static_cast<DWORD>(std::size(root)));if(!n||n>=std::size(root))return {};const wchar_t* category=lstrcmpiW(ext,L"ajm")==0?L"Macros":lstrcmpiW(ext,L"ajt")==0?L"TFT":nullptr;if(!category)return {};auto p=std::filesystem::path(root)/L"GDIEngineApps"/L"AJ159APEXControl"/category;std::error_code ec;std::filesystem::create_directories(p,ec);return ec?std::wstring{}:p.wstring();}
std::wstring filePath(HWND w,bool save,const wchar_t* filter,const wchar_t* ext){const auto folder=libraryFolder(ext);wchar_t path[32768]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=GetAncestor(w,GA_ROOTOWNER);of.lpstrFilter=filter;of.lpstrFile=path;of.nMaxFile=static_cast<DWORD>(std::size(path));of.lpstrDefExt=ext;of.lpstrInitialDir=folder.empty()?nullptr:folder.c_str();of.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);return (save?GetSaveFileNameW(&of):GetOpenFileNameW(&of))?path:L"";}
struct GdiPlus {ULONG_PTR token=0;GdiPlus(){Gdiplus::GdiplusStartupInput in;if(Gdiplus::GdiplusStartup(&token,&in,nullptr)!=Gdiplus::Ok)throw std::runtime_error("No se inició GDI+.");}~GdiPlus(){Gdiplus::GdiplusShutdown(token);}};
struct TftState {std::vector<TftRgb> frames;unsigned delay=50,index=0;bool busy=false,playing=false;std::thread worker;std::wstring result;COLORREF color=RGB(255,255,255);std::vector<TftRgb> undo,redo;bool drawing=false,erase=false;int lastX=0,lastY=0; unsigned tool=0; TftRect region{}; bool regionValid=false; int startX=0,startY=0;};
void gdCheck(Gdiplus::Status s){if(s!=Gdiplus::Ok)throw std::runtime_error("No se pudo decodificar la imagen.");}
std::vector<TftRgb> loadImage(const wchar_t* path,unsigned& delay){
    using namespace Gdiplus;
    GdiPlus gd;Image source(path);gdCheck(source.GetLastStatus());const auto sw=source.GetWidth(),sh=source.GetHeight();
    if(!sw||!sh||sw>8192||sh>8192||static_cast<unsigned long long>(sw)*sh>32000000)throw std::runtime_error("Dimensiones de imagen fuera del límite local.");
    GUID format{};gdCheck(source.GetRawFormat(&format));const bool gif=IsEqualGUID(format,ImageFormatGIF)!=0;
    if(!gif&&!IsEqualGUID(format,ImageFormatPNG)&&!IsEqualGUID(format,ImageFormatJPEG)&&!IsEqualGUID(format,ImageFormatBMP))throw std::runtime_error("Formato no admitido; usa PNG, JPG, BMP o GIF.");
    const UINT n=gif?source.GetFrameCount(&FrameDimensionTime):1;
    if(!n||n>TftMaxFrames)throw std::runtime_error("GIF: máximo 194 fotogramas.");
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
void tftEnabled(HWND w,TftState& s);
void rememberFrame(TftState& s){if(s.undo.size()>=20)s.undo.erase(s.undo.begin());s.undo.push_back(s.frames[s.index]);s.redo.clear();}
void resetHistory(TftState& s){s.undo.clear();s.redo.clear();s.regionValid=false;s.tool=0;}
void paintLine(TftState& s,int x,int y){
    auto& rgb=s.frames[s.index];int px=s.lastX,py=s.lastY;
    const int dx=std::abs(x-px),dy=-std::abs(y-py),sx=px<x?1:-1,sy=py<y?1:-1;int err=dx+dy;
    const auto c=s.erase?RGB(0,0,0):s.color;
    for(;;){const auto i=3*(py*128+px);rgb[i]=GetRValue(c);rgb[i+1]=GetGValue(c);rgb[i+2]=GetBValue(c);if(px==x&&py==y)break;const int e=2*err;if(e>=dy){err+=dy;px+=sx;}if(e<=dx){err+=dx;py+=sy;}}
    s.lastX=x;s.lastY=y;
}
LRESULT CALLBACK canvasProc(HWND control,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR ref){
    auto& s=*reinterpret_cast<TftState*>(ref);HWND w=GetParent(control);
    if(msg==WM_NCDESTROY){RemoveWindowSubclass(control,canvasProc,id);return DefSubclassProc(control,msg,wp,lp);}
    if(msg==WM_CAPTURECHANGED){s.drawing=false;s.tool=0;return DefSubclassProc(control,msg,wp,lp);}
    if(msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN||msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP||msg==WM_RBUTTONUP){
        if(s.busy||s.frames.empty())return DefSubclassProc(control,msg,wp,lp);
        RECT r{};GetClientRect(control,&r);const int n=(std::min)(r.right-r.left,r.bottom-r.top);if(n<=0)return 0;
        const int x=std::clamp(GET_X_LPARAM(lp)*128/n,0,127),y=std::clamp(GET_Y_LPARAM(lp)*128/n,0,127);
        if(msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN){if(s.drawing)return 0;try{s.playing=false;KillTimer(w,1);s.drawing=true;s.erase=msg==WM_RBUTTONDOWN;s.lastX=x;s.lastY=y;s.startX=x;s.startY=y;if(!s.tool||s.erase){s.tool=0;rememberFrame(s);}SetCapture(control);}catch(...){s.drawing=false;return 0;}}
        if(s.drawing){
            const bool finish=msg==WM_LBUTTONUP||msg==WM_RBUTTONUP;
            if(!s.tool)paintLine(s,x,y);
            else {s.region={static_cast<unsigned>((std::min)(s.startX,x)),static_cast<unsigned>((std::min)(s.startY,y)),static_cast<unsigned>((std::max)(s.startX,x)+1),static_cast<unsigned>((std::max)(s.startY,y)+1)};s.regionValid=true;
                if(finish){try{if(s.tool==1){rememberFrame(s);auto& f=s.frames[s.index];for(unsigned yy=s.region.top;yy<s.region.bottom;++yy)for(unsigned xx=s.region.left;xx<s.region.right;++xx)if(xx==s.region.left||xx+1==s.region.right||yy==s.region.top||yy+1==s.region.bottom){const auto k=3*(yy*128+xx);f[k]=GetRValue(s.color);f[k+1]=GetGValue(s.color);f[k+2]=GetBValue(s.color);}}
                    else if(s.tool==2){rememberFrame(s);auto& f=s.frames[s.index];const auto old=f;const unsigned rw=s.region.right-s.region.left,rh=s.region.bottom-s.region.top;for(unsigned yy=0;yy<128;++yy)for(unsigned xx=0;xx<128;++xx){const auto src=3*((s.region.top+yy*rh/128)*128+s.region.left+xx*rw/128);std::copy_n(old.begin()+src,3,f.begin()+3*(yy*128+xx));}s.regionValid=false;}
                    }catch(const std::exception& e){error(w,e);}s.tool=0;}}
            preview(w,s);if(finish){s.drawing=false;ReleaseCapture();tftEnabled(w,s);}}

        return 0;
    }
    return DefSubclassProc(control,msg,wp,lp);
}
constexpr UINT TftProgress=WM_APP+40,TftFinished=WM_APP+41;
void tftProgress(void* context,unsigned done,unsigned total){PostMessageW(static_cast<HWND>(context),TftProgress,done,total);}
void tftEnabled(HWND w,TftState& s){const bool loaded=!s.frames.empty();EnableWindow(GetDlgItem(w,IDC_TFT_OPEN),!s.busy);EnableWindow(GetDlgItem(w,IDC_TFT_LAYER),loaded&&!s.busy&&s.frames.size()==1);EnableWindow(GetDlgItem(w,IDC_TFT_DELAY),loaded&&!s.busy&&s.frames.size()>1);EnableWindow(GetDlgItem(w,IDC_APPLY),loaded&&!s.busy);EnableWindow(GetDlgItem(w,IDCANCEL),!s.busy);for(int id:{IDC_TFT_PREV,IDC_TFT_NEXT,IDC_TFT_PLAY,IDC_TFT_DUP,IDC_TFT_REMOVE,IDC_TFT_LEFT,IDC_TFT_RIGHT,IDC_TFT_SAVE,IDC_TFT_ROTATE,IDC_TFT_FLIP,IDC_TFT_EXPORT,IDC_TFT_EXPORT_GIF,IDC_TFT_RECT,IDC_TFT_TEXT,IDC_TFT_CROP})EnableWindow(GetDlgItem(w,id),loaded&&!s.busy);for(int id:{IDC_TFT_APPEND,IDC_TFT_LOAD,IDC_TFT_NEW,IDC_TFT_COLOR,IDC_TFT_CLEAR_DEVICE})EnableWindow(GetDlgItem(w,id),!s.busy);EnableWindow(GetDlgItem(w,IDC_TFT_PARTIAL),loaded&&!s.busy&&s.frames.size()==1);EnableWindow(GetDlgItem(w,IDC_TFT_CLEAR_LOCAL),loaded&&!s.busy);EnableWindow(GetDlgItem(w,IDC_TFT_UNDO),loaded&&!s.busy&&!s.undo.empty());EnableWindow(GetDlgItem(w,IDC_TFT_REDO),loaded&&!s.busy&&!s.redo.empty());}
INT_PTR CALLBACK tftTextDialog(HWND w,UINT m,WPARAM wp,LPARAM lp){if(m==WM_INITDIALOG){SetWindowLongPtrW(w,DWLP_USER,lp);SendDlgItemMessageW(w,IDC_TFT_TEXT_VALUE,EM_SETLIMITTEXT,48,0);return TRUE;}if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,IDCANCEL);return TRUE;}if(m==WM_COMMAND&&LOWORD(wp)==IDOK){auto* out=reinterpret_cast<std::wstring*>(GetWindowLongPtrW(w,DWLP_USER));*out=text(w,IDC_TFT_TEXT_VALUE);EndDialog(w,IDOK);return TRUE;}return FALSE;}
void drawTftText(TftRgb& frame,const std::wstring& value,COLORREF color){using namespace Gdiplus;GdiPlus gd;Bitmap bmp(128,128,PixelFormat24bppRGB);gdCheck(bmp.GetLastStatus());for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){const auto i=3*(y*128+x);gdCheck(bmp.SetPixel(x,y,Color(frame[i],frame[i+1],frame[i+2])));} {Graphics g(&bmp);FontFamily family(L"Segoe UI");Font font(&family,14,FontStyleRegular,UnitPixel);SolidBrush brush(Color(GetRValue(color),GetGValue(color),GetBValue(color)));gdCheck(g.DrawString(value.c_str(),-1,&font,RectF(4,4,120,120),nullptr,&brush));}for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){Color c;gdCheck(bmp.GetPixel(x,y,&c));const auto i=3*(y*128+x);frame[i]=c.GetR();frame[i+1]=c.GetG();frame[i+2]=c.GetB();}}
void exportPng(const std::wstring& path,const TftRgb& frame){using namespace Gdiplus;GdiPlus gd;Bitmap bmp(128,128,PixelFormat24bppRGB);gdCheck(bmp.GetLastStatus());for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){const auto i=3*(y*128+x);gdCheck(bmp.SetPixel(x,y,Color(frame[i],frame[i+1],frame[i+2])));}const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};gdCheck(bmp.Save(path.c_str(),&png,nullptr));}
INT_PTR CALLBACK tftDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<TftState*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){s=reinterpret_cast<TftState*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);styleEditorPage(w);items(w,IDC_TFT_LAYER,5);SetWindowSubclass(GetDlgItem(w,IDC_TFT_PREVIEW),canvasProc,1,reinterpret_cast<DWORD_PTR>(s));set(w,IDC_TFT_DELAY,L"50");set(w,IDC_RESULT,L"");tftEnabled(w,*s);return TRUE;}
    if(!s)return FALSE;
    if(msg==WM_CLOSE)return TRUE;
    if(msg==WM_SHOWWINDOW&&!wp){KillTimer(w,1);s->playing=false;}
    if(msg==WM_DESTROY){KillTimer(w,1);if(s->worker.joinable())s->worker.join();return TRUE;}
    if(msg==WM_TIMER&&wp==1){if(!s->busy&&s->playing&&s->frames.size()>1){s->index=(s->index+1)%static_cast<unsigned>(s->frames.size());resetHistory(*s);preview(w,*s);tftEnabled(w,*s);}return TRUE;}
    if(msg==WM_DRAWITEM&&wp==IDC_TFT_PREVIEW){const auto* di=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);gdi_engine::fill(di->hDC,di->rcItem,RGB(0,0,0));if(!s->frames.empty()){std::array<BYTE,128*128*3> bgr{};const auto& rgb=s->frames[s->index];for(size_t i=0;i<bgr.size();i+=3){bgr[i]=rgb[i+2];bgr[i+1]=rgb[i+1];bgr[i+2]=rgb[i];}BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=128;bi.bmiHeader.biHeight=-128;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=24;bi.bmiHeader.biCompression=BI_RGB;const int n=(std::min)(di->rcItem.right-di->rcItem.left,di->rcItem.bottom-di->rcItem.top);StretchDIBits(di->hDC,di->rcItem.left,di->rcItem.top,n,n,0,0,128,128,bgr.data(),&bi,DIB_RGB_COLORS,SRCCOPY);if(s->regionValid){RECT rr{di->rcItem.left+int(s->region.left*n/128),di->rcItem.top+int(s->region.top*n/128),di->rcItem.left+int(s->region.right*n/128),di->rcItem.top+int(s->region.bottom*n/128)};DrawFocusRect(di->hDC,&rr);}}return TRUE;}
    if(msg==TftProgress){set(w,IDC_RESULT,L"Enviados "+std::to_wstring(wp)+L" de "+std::to_wstring(lp)+L" fotogramas. No desconectes.");return TRUE;}
    if(msg==TftFinished){if(s->worker.joinable())s->worker.join();s->busy=false;tftEnabled(w,*s);set(w,IDC_RESULT,s->result);PostMessageW(GetAncestor(w,GA_ROOT),PageChanged,0,0);return TRUE;}
    if(msg!=WM_COMMAND)return FALSE;
    const auto id=LOWORD(wp);if(s->busy)return TRUE;if(id==IDCANCEL)return TRUE;
    if(id==IDC_TFT_DELAY&&HIWORD(wp)==EN_CHANGE){try{auto d=number(text(w,id),255);if(d){s->delay=d;if(s->playing&&s->frames.size()>1)SetTimer(w,1,d,nullptr);}}catch(const std::exception&){}return TRUE;}
    try{
        if(id==IDC_TFT_CLEAR_DEVICE){
            if(!confirm(w,L"Borrar imágenes y animaciones almacenadas en la base APEX. El software oficial usa borrado del chip de memoria de pantalla (AC); no hay lectura de respaldo ni garantía comprobada del alcance físico. No es reversible. ¿Continuar?"))return TRUE;
            s->playing=false;KillTimer(w,1);s->busy=true;tftEnabled(w,*s);set(w,IDC_RESULT,L"Borrando imágenes. No desconectes la base.");
            try{s->worker=std::thread([w,s]{try{OperationLock lock;Hid h(Mode::Receiver);Protocol p(h);p.clearTftImages();s->result=L"Borrado aceptado por la base.";}catch(const std::exception& e){s->result=L"ERROR: "+widen(e.what());}PostMessageW(w,TftFinished,0,0);});}catch(...){s->busy=false;tftEnabled(w,*s);throw;}return TRUE;
        }
        if(id==IDC_TFT_EXPORT_GIF&&!s->frames.empty()){auto path=filePath(w,true,L"GIF\0*.gif\0\0",L"gif");if(!path.empty()){auto data=encodeTftGif(s->frames,s->delay);std::ofstream f(std::filesystem::path(path),std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(data.data()),data.size());if(!f)throw std::runtime_error("No se guardó GIF.");set(w,IDC_RESULT,L"GIF exportado con paleta de 256 colores.");}return TRUE;}
        if(id==IDC_TFT_EXPORT&&!s->frames.empty()){auto path=filePath(w,true,L"PNG\0*.png\0\0",L"png");if(!path.empty())exportPng(path,s->frames[s->index]);return TRUE;}
        if((id==IDC_TFT_RECT||id==IDC_TFT_CROP)&&!s->frames.empty()){s->playing=false;KillTimer(w,1);s->tool=id==IDC_TFT_RECT?1:2;s->regionValid=false;set(w,IDC_RESULT,L"Arrastra sobre el lienzo para seleccionar el rectángulo.");return TRUE;}
        if(id==IDC_TFT_TEXT&&!s->frames.empty()){std::wstring value;if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_TFT_TEXT),GetAncestor(w,GA_ROOTOWNER),tftTextDialog,reinterpret_cast<LPARAM>(&value))==IDOK&&!value.empty()){s->playing=false;KillTimer(w,1);auto frame=s->frames[s->index];drawTftText(frame,value,s->color);rememberFrame(*s);s->frames[s->index]=frame;preview(w,*s);tftEnabled(w,*s);}return TRUE;}
        if(id==IDC_TFT_PARTIAL&&!s->frames.empty()&&s->frames.size()==1){if(!s->regionValid){s->tool=3;set(w,IDC_RESULT,L"Arrastra una región y pulsa Enviar región de nuevo.");return TRUE;}if(!confirm(w,L"Transferencia parcial experimental. La base podría borrar o reemplazar la capa completa. ¿Continuar?"))return TRUE;const auto rect=s->region;const auto layer=selection(w,IDC_TFT_LAYER,5);s->playing=false;KillTimer(w,1);s->busy=true;tftEnabled(w,*s);try{s->worker=std::thread([w,s,rect,layer]{try{OperationLock lock;Hid h(Mode::Receiver);Protocol p(h);p.readTftVersion();uploadTft(h,s->frames,layer,0,tftProgress,w,rect);s->result=L"Región enviada; verifica visualmente la base.";}catch(const std::exception& e){s->result=L"ERROR: "+widen(e.what());}PostMessageW(w,TftFinished,0,0);});}catch(...){s->busy=false;tftEnabled(w,*s);throw;}return TRUE;}
        if(id==IDC_TFT_COLOR){auto picked=gdi_engine::choose_color(GetAncestor(w,GA_ROOTOWNER),{GetRValue(s->color),GetGValue(s->color),GetBValue(s->color)});if(picked)s->color=RGB(picked->r,picked->g,picked->b);return TRUE;}
        if(id==IDC_TFT_NEW){if(!s->frames.empty()&&!confirm(w,L"Crear un diseño nuevo y descartar el borrador local actual?"))return TRUE;s->playing=false;KillTimer(w,1);s->frames.assign(1,TftRgb{});s->index=0;resetHistory(*s);preview(w,*s);tftEnabled(w,*s);set(w,IDC_RESULT,L"");return TRUE;}
        if(id==IDC_TFT_CLEAR_LOCAL||id==IDC_TFT_UNDO||id==IDC_TFT_REDO){if(s->frames.empty())return TRUE;s->playing=false;KillTimer(w,1);auto& frame=s->frames[s->index];if(id==IDC_TFT_CLEAR_LOCAL){rememberFrame(*s);frame.fill(0);}else if(id==IDC_TFT_UNDO&&!s->undo.empty()){s->redo.push_back(frame);frame=s->undo.back();s->undo.pop_back();}else if(id==IDC_TFT_REDO&&!s->redo.empty()){s->undo.push_back(frame);frame=s->redo.back();s->redo.pop_back();}preview(w,*s);tftEnabled(w,*s);return TRUE;}
        if(id==IDC_TFT_OPEN||id==IDC_TFT_APPEND){wchar_t path[32768]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=GetAncestor(w,GA_ROOTOWNER);of.lpstrFilter=L"Imágenes\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0Todos\0*.*\0";of.lpstrFile=path;of.nMaxFile=static_cast<DWORD>(std::size(path));of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(!GetOpenFileNameW(&of))return TRUE;unsigned delay=50;auto f=loadImage(path,delay);resetHistory(*s);KillTimer(w,1);s->playing=false;if(id==IDC_TFT_APPEND&&!s->frames.empty()){if(s->frames.size()+f.size()>TftMaxFrames)throw std::runtime_error("Máximo 194 fotogramas.");s->index=static_cast<unsigned>(s->frames.size());s->frames.insert(s->frames.end(),f.begin(),f.end());delay=s->delay;}else{s->frames=std::move(f);s->index=0;}s->delay=delay;set(w,IDC_TFT_DELAY,std::to_wstring(delay));if(s->frames.size()>1){SendDlgItemMessageW(w,IDC_TFT_LAYER,CB_SETCURSEL,0,0);s->playing=true;SetTimer(w,1,delay,nullptr);}preview(w,*s);tftEnabled(w,*s);set(w,IDC_RESULT,L"");return TRUE;}
        if(id==IDC_TFT_LOAD||id==IDC_TFT_SAVE){const auto path=filePath(w,id==IDC_TFT_SAVE,L"Diseño TFT APEX\0*.ajt\0\0",L"ajt");if(path.empty())return TRUE;if(id==IDC_TFT_SAVE){if(!s->frames.empty())saveDesign(path,*s);}else{loadDesign(path,*s);resetHistory(*s);s->playing=false;KillTimer(w,1);set(w,IDC_TFT_DELAY,std::to_wstring(s->delay));preview(w,*s);tftEnabled(w,*s);}return TRUE;}
        if((id==IDC_TFT_PLAY||id==IDC_TFT_PREV||id==IDC_TFT_NEXT||id==IDC_TFT_DUP||id==IDC_TFT_REMOVE||id==IDC_TFT_LEFT||id==IDC_TFT_RIGHT||id==IDC_TFT_ROTATE||id==IDC_TFT_FLIP)&&!s->frames.empty()){
            if(id==IDC_TFT_PLAY){s->playing=!s->playing;if(s->playing&&s->frames.size()>1)SetTimer(w,1,s->delay,nullptr);else KillTimer(w,1);return TRUE;}
            s->playing=false;KillTimer(w,1);if(id==IDC_TFT_ROTATE||id==IDC_TFT_FLIP)rememberFrame(*s);else resetHistory(*s);auto& f=s->frames;auto& i=s->index;
            if(id==IDC_TFT_PREV&&i>0)--i;else if(id==IDC_TFT_NEXT&&i+1<f.size())++i;
            else if(id==IDC_TFT_DUP){if(f.size()>=TftMaxFrames)throw std::runtime_error("Máximo 194 fotogramas.");auto copy=f[i];f.insert(f.begin()+i+1,copy);++i;}
            else if(id==IDC_TFT_REMOVE){f.erase(f.begin()+i);if(i>=f.size())i=f.empty()?0:static_cast<unsigned>(f.size()-1);}
            else if(id==IDC_TFT_LEFT&&i>0){std::swap(f[i],f[i-1]);--i;}else if(id==IDC_TFT_RIGHT&&i+1<f.size()){std::swap(f[i],f[i+1]);++i;}
            else if(id==IDC_TFT_ROTATE||id==IDC_TFT_FLIP){const auto old=f[i];for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){const unsigned sx=id==IDC_TFT_ROTATE?y:127-x,sy=id==IDC_TFT_ROTATE?127-x:y;std::copy_n(old.begin()+3*(sy*128+sx),3,f[i].begin()+3*(y*128+x));}}
            preview(w,*s);tftEnabled(w,*s);return TRUE;
        }
        if(id==IDC_APPLY&&!s->frames.empty()){const auto layer=selection(w,IDC_TFT_LAYER,5);const auto delay=s->frames.size()>1?number(text(w,IDC_TFT_DELAY),255):0;if(s->frames.size()>1&&!delay)throw std::runtime_error("Intervalo GIF mínimo: 1 ms.");
            s->playing=false;KillTimer(w,1);s->busy=true;tftEnabled(w,*s);set(w,IDC_RESULT,L"Enviando imágenes. No desconectes la base.");
            try{s->worker=std::thread([w,s,layer,delay]{try{OperationLock lock;Hid h(Mode::Receiver);Protocol p(h);p.readTftVersion();uploadTft(h,s->frames,layer,delay,tftProgress,w);s->result=L"Transferencia completada.";}catch(const std::exception& e){s->result=L"ERROR: "+widen(e.what())+L" Comprueba la conexión antes de reintentar.";}PostMessageW(w,TftFinished,0,0);});}catch(...){s->busy=false;tftEnabled(w,*s);throw;}return TRUE;}
    }catch(const std::exception& e){error(w,e);return TRUE;}return FALSE;
}
struct MacroState{Mode mode;MacroBytes snapshot{};unsigned slot=0;bool loaded=false;std::vector<MacroEvent> rows;};
void macroEnabled(HWND w,MacroState& s,bool loaded){s.loaded=loaded;for(int id:{IDC_MACRO_REPEAT,IDC_MACRO_COPY_TEXT,IDC_MACRO_PASTE_TEXT,IDC_MACRO_UPDATE,IDC_APPLY,IDC_MACRO_LIST,IDC_MACRO_CODE,IDC_MACRO_DOWN,IDC_MACRO_DELAY,IDC_MACRO_ADD,IDC_MACRO_REMOVE,IDC_MACRO_UP,IDC_MACRO_MOVE_DOWN,IDC_MACRO_SAVE,IDC_MACRO_LOAD,IDC_MACRO_CLEAR,IDC_MACRO_RECORD,IDC_MACRO_X,IDC_MACRO_Y,IDC_MACRO_ERASE})EnableWindow(GetDlgItem(w,id),loaded);}
std::wstring macroText(const MacroDraft& d){std::wostringstream out;for(auto e:d.events){if(e.code==0xF9){out<<L"move "<<std::dec<<e.dx<<L' '<<e.dy<<L' '<<e.delay<<L"\r\n";continue;}out<<std::uppercase<<std::hex<<std::setw(2)<<std::setfill(L'0')<<e.code<<L' '<<(e.down?L"down":L"up")<<L' '<<std::dec<<e.delay<<L"\r\n";}return out.str();}
int signedNumber(const std::wstring& value){size_t end=0;const auto n=std::stoi(value,&end);if(end!=value.size()||n< -128||n>127)throw std::runtime_error("X/Y: -128 a 127.");return n;}
MacroDraft parseMacroText(HWND w,const std::wstring& input){MacroDraft d;d.repeats=number(text(w,IDC_MACRO_REPEAT),65535);std::wistringstream lines(input);std::wstring line;while(std::getline(lines,line)){std::wistringstream row(line);std::wstring key,action,delay,extra;if(!(row>>key))continue;if(key==L"move"){std::wstring x,y,ms;if(!(row>>x>>y>>ms)||row>>extra)throw std::runtime_error("Formato: move X Y ms.");d.events.push_back({0xF9,false,number(ms,65535),signedNumber(x),signedNumber(y)});continue;}if(!(row>>action>>delay)||row>>extra||key.size()!=2||key.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos||(action!=L"down"&&action!=L"up"))throw std::runtime_error("Formato de evento: 04 down 100.");d.events.push_back({static_cast<unsigned>(std::stoul(key,nullptr,16)),action==L"down",number(delay,65535)});}return d;}
MacroDraft draftMacro(HWND w){auto* s=reinterpret_cast<MacroState*>(GetWindowLongPtrW(w,DWLP_USER));return {number(text(w,IDC_MACRO_REPEAT),65535),s->rows};}
struct ClipboardClose {~ClipboardClose(){CloseClipboard();}};
std::wstring macroClipboardRead(HWND w){if(!OpenClipboard(w))throw std::runtime_error("Portapapeles ocupado.");ClipboardClose close;auto h=GetClipboardData(CF_UNICODETEXT);if(!h||GlobalSize(h)>65536)throw std::runtime_error("Texto de macro ausente o demasiado largo.");auto b=static_cast<const wchar_t*>(GlobalLock(h));if(!b)throw std::runtime_error("No se leyó el portapapeles.");const auto max=GlobalSize(h)/sizeof(wchar_t);size_t n=0;while(n<max&&b[n])++n;std::wstring result;try{if(n==max)throw std::runtime_error("Texto sin terminador.");result.assign(b,n);}catch(...){GlobalUnlock(h);throw;}GlobalUnlock(h);return result;}
void macroClipboardWrite(HWND w,const std::wstring& value){if(!OpenClipboard(w))throw std::runtime_error("Portapapeles ocupado.");ClipboardClose close;auto h=GlobalAlloc(GMEM_MOVEABLE,(value.size()+1)*sizeof(wchar_t));if(!h)throw std::runtime_error("Sin memoria.");auto b=static_cast<wchar_t*>(GlobalLock(h));if(!b){GlobalFree(h);throw std::runtime_error("No se pudo copiar.");}std::copy(value.c_str(),value.c_str()+value.size()+1,b);GlobalUnlock(h);if(!EmptyClipboard()||!SetClipboardData(CF_UNICODETEXT,h)){GlobalFree(h);throw std::runtime_error("No se pudo copiar.");}}
void macroSelectFields(HWND w,const MacroState& s,int row){if(row<0||static_cast<size_t>(row)>=s.rows.size())return;const auto& e=s.rows[row];wchar_t code[8]{};swprintf_s(code,8,L"%02X",e.code);set(w,IDC_MACRO_CODE,code);CheckDlgButton(w,IDC_MACRO_DOWN,e.down?BST_CHECKED:BST_UNCHECKED);set(w,IDC_MACRO_DELAY,std::to_wstring(e.delay));set(w,IDC_MACRO_X,std::to_wstring(e.dx));set(w,IDC_MACRO_Y,std::to_wstring(e.dy));}
void macroGridText(void* context,int row,int col,wchar_t* b,int cap) noexcept {auto& s=*static_cast<MacroState*>(context);if(cap<1)return;b[0]=0;if(row<0||static_cast<size_t>(row)>=s.rows.size())return;const auto& e=s.rows[row];if(col==0)swprintf_s(b,cap,L"%02X",e.code);else if(col==1){if(e.code==0xF9)swprintf_s(b,cap,L"X %d / Y %d",e.dx,e.dy);else lstrcpynW(b,e.down?L"Pulsar":L"Liberar",cap);}else swprintf_s(b,cap,L"%u ms",e.delay);}
void macroRows(HWND w,const MacroDraft& d){auto* s=reinterpret_cast<MacroState*>(GetWindowLongPtrW(w,DWLP_USER));if(!s)return;s->rows=d.events;auto grid=GetDlgItem(w,IDC_MACRO_LIST);gdi_engine::grid_set_rows(grid,static_cast<int>(s->rows.size()));InvalidateRect(grid,nullptr,FALSE);}
bool createMacroGrid(HWND w,MacroState& s){auto old=GetDlgItem(w,IDC_MACRO_LIST);RECT r{};GetWindowRect(old,&r);MapWindowPoints(nullptr,w,reinterpret_cast<POINT*>(&r),2);const auto font=SendMessageW(old,WM_GETFONT,0,0);DestroyWindow(old);const gdi_engine::GridColumn cols[]={{L"Código HID",100},{L"Evento",132},{L"Retardo",100}};auto h=gdi_engine::create_grid(w,IDC_MACRO_LIST,cols,3,0,macroGridText,&s);if(!h)return false;gdi_engine::GridStyle st{};st.row_height=22;st.header_height=22;st.stretch_last=true;gdi_engine::grid_set_style(h,st);if(font)SendMessageW(h,WM_SETFONT,font,FALSE);SetWindowPos(h,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);ShowWindow(h,SW_SHOW);return true;}
struct RecordState {MacroDraft draft; std::set<unsigned> held; ULONGLONG last=0; bool full=false;};
unsigned recordHid(WPARAM key,LPARAM flags){
    const auto v=static_cast<unsigned>(key);if(v>='A'&&v<='Z')return v-'A'+4;if(v>='1'&&v<='9')return v-'1'+30;if(v=='0')return 39;
    if(v>=VK_F1&&v<=VK_F12)return v-VK_F1+0x3A;if(v>=VK_F13&&v<=VK_F24)return v-VK_F13+0x68;
    if(v>=VK_NUMPAD1&&v<=VK_NUMPAD9)return 0x59+v-VK_NUMPAD1;
    switch(v){case VK_SHIFT:return MapVirtualKeyW((static_cast<unsigned>(flags)>>16)&255,MAPVK_VSC_TO_VK_EX)==VK_RSHIFT?0xE5:0xE1;case VK_CONTROL:return flags&(1L<<24)?0xE4:0xE0;case VK_MENU:return flags&(1L<<24)?0xE6:0xE2;case VK_LWIN:return 0xE3;case VK_RWIN:return 0xE7;
    case VK_RETURN:return flags&(1L<<24)?0x58:0x28;case VK_ESCAPE:return 0x29;case VK_BACK:return 0x2A;case VK_TAB:return 0x2B;case VK_SPACE:return 0x2C;case VK_LEFT:return 0x50;case VK_RIGHT:return 0x4F;case VK_UP:return 0x52;case VK_DOWN:return 0x51;case VK_DELETE:return 0x4C;case VK_HOME:return 0x4A;case VK_END:return 0x4D;case VK_INSERT:return 0x49;case VK_PRIOR:return 0x4B;case VK_NEXT:return 0x4E;case VK_NUMPAD0:return 0x62;case VK_DECIMAL:return 0x63;case VK_ADD:return 0x57;case VK_SUBTRACT:return 0x56;case VK_MULTIPLY:return 0x55;case VK_DIVIDE:return 0x54;case VK_CAPITAL:return 0x39;case VK_OEM_MINUS:return 0x2D;case VK_OEM_PLUS:return 0x2E;case VK_OEM_4:return 0x2F;case VK_OEM_6:return 0x30;case VK_OEM_5:return 0x31;case VK_OEM_1:return 0x33;case VK_OEM_7:return 0x34;case VK_OEM_3:return 0x35;case VK_OEM_COMMA:return 0x36;case VK_OEM_PERIOD:return 0x37;case VK_OEM_2:return 0x38;case VK_OEM_102:return 0x64;}return 0;
}
void recordEvent(HWND control,RecordState& s,unsigned code,bool down){
    if(!code||s.full||down==(s.held.count(code)!=0))return;
    const auto now=GetTickCount64();auto d=s.draft;auto held=s.held;
    if(!d.events.empty()){
        const auto parent=GetParent(control);unsigned ms=static_cast<unsigned>((std::min)(65535ull,now-s.last));
        if(IsDlgButtonChecked(parent,IDC_RECORD_FIXED)==BST_CHECKED){try{ms=number(text(parent,IDC_RECORD_DELAY),65535);}catch(...){SetWindowTextW(control,L"Retardo fijo inválido. Corrígelo.");return;}}
        d.events.back().delay=ms;
    }
    d.events.push_back({code,down,0});if(down)held.insert(code);else held.erase(code);
    // Reserve enough room for releases, so a full buffer cannot leave keys held.
    auto test=d;for(auto k:held)test.events.push_back({k,false,0});
    try{encodeMacro(test);s.draft=std::move(d);s.held=std::move(held);s.last=now;SetWindowTextW(control,(L"Eventos: "+std::to_wstring(s.draft.events.size())+L" | pulsados: "+std::to_wstring(s.held.size())).c_str());}catch(const std::exception&){s.full=true;SetWindowTextW(control,L"Capacidad alcanzada. Guarda para completar liberaciones.");}
}
LRESULT CALLBACK recordProc(HWND h,UINT m,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR ref){auto& s=*reinterpret_cast<RecordState*>(ref);
    if(m==WM_NCDESTROY){RemoveWindowSubclass(h,recordProc,id);return DefSubclassProc(h,m,wp,lp);}
    if(m==WM_GETDLGCODE)return DLGC_WANTALLKEYS|DLGC_WANTCHARS;
    if(m==WM_KEYDOWN||m==WM_SYSKEYDOWN||m==WM_KEYUP||m==WM_SYSKEYUP){recordEvent(h,s,recordHid(wp,lp),m==WM_KEYDOWN||m==WM_SYSKEYDOWN);return 0;}
    if(m==WM_CHAR||m==WM_SYSCHAR||m==WM_CONTEXTMENU)return 0;
    unsigned code=0;bool down=false;switch(m){case WM_LBUTTONDOWN:down=true;[[fallthrough]];case WM_LBUTTONUP:code=0xF0;break;case WM_RBUTTONDOWN:down=true;[[fallthrough]];case WM_RBUTTONUP:code=0xF1;break;case WM_MBUTTONDOWN:down=true;[[fallthrough]];case WM_MBUTTONUP:code=0xF2;break;case WM_XBUTTONDOWN:down=true;[[fallthrough]];case WM_XBUTTONUP:code=GET_XBUTTON_WPARAM(wp)==XBUTTON1?0xF3:0xF4;break;}
    if(code){SetFocus(h);recordEvent(h,s,code,down);return m==WM_XBUTTONDOWN||m==WM_XBUTTONUP?TRUE:0;}return DefSubclassProc(h,m,wp,lp);
}
INT_PTR CALLBACK recordDialog(HWND w,UINT m,WPARAM wp,LPARAM lp){auto* s=reinterpret_cast<RecordState*>(GetWindowLongPtrW(w,DWLP_USER));if(m==WM_INITDIALOG){s=reinterpret_cast<RecordState*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);auto h=GetDlgItem(w,IDC_RECORD_SURFACE);if(!SetWindowSubclass(h,recordProc,1,reinterpret_cast<DWORD_PTR>(s))){EndDialog(w,IDCANCEL);return TRUE;}set(w,IDC_RECORD_DELAY,L"100");SetWindowTextW(h,L"Graba aquí. Solo se capturan eventos de esta área.");SetFocus(h);return FALSE;}if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,IDCANCEL);return TRUE;}if(s&&m==WM_COMMAND&&LOWORD(wp)==IDOK){for(auto code:s->held)s->draft.events.push_back({code,false,0});s->held.clear();EndDialog(w,IDOK);return TRUE;}return FALSE;}
INT_PTR CALLBACK macroDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){auto* s=reinterpret_cast<MacroState*>(GetWindowLongPtrW(w,DWLP_USER));if(msg==WM_INITDIALOG){s=reinterpret_cast<MacroState*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);styleEditorPage(w);if(!createMacroGrid(w,*s)){macroEnabled(w,*s,false);EnableWindow(GetDlgItem(w,IDC_MACRO_SLOT),FALSE);set(w,IDC_RESULT,L"No se pudo crear la matriz GDIEngine.");return TRUE;}items(w,IDC_MACRO_SLOT,MacroSlots);set(w,IDC_MACRO_CODE,L"04");set(w,IDC_MACRO_DELAY,L"100");set(w,IDC_MACRO_X,L"0");set(w,IDC_MACRO_Y,L"0");CheckDlgButton(w,IDC_MACRO_DOWN,BST_CHECKED);macroEnabled(w,*s,false);PostMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;}if(!s)return FALSE;if(msg==WM_CLOSE)return TRUE;if(msg==WM_NOTIFY){auto n=reinterpret_cast<const NMHDR*>(lp);if(n&&n->idFrom==IDC_MACRO_LIST&&n->code==gdi_engine::GDI_ENGINE_GRID_SELECTION&&s->loaded){macroSelectFields(w,*s,reinterpret_cast<const gdi_engine::GridNotification*>(lp)->row);return TRUE;}return FALSE;}if(msg!=WM_COMMAND)return FALSE;const int id=LOWORD(wp);if(id==IDCANCEL)return TRUE;if(id==IDC_MACRO_SLOT&&HIWORD(wp)==CBN_SELCHANGE){macroEnabled(w,*s,false);set(w,IDC_MACRO_REPEAT,L"");macroRows(w,MacroDraft{});SendMessageW(w,WM_COMMAND,MAKEWPARAM(IDC_READ,BN_CLICKED),0);return TRUE;}
    try{
    if(id==IDC_MACRO_RECORD&&s->loaded){RecordState rec;rec.draft.repeats=number(text(w,IDC_MACRO_REPEAT),65535);if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_MACRO_RECORD),GetAncestor(w,GA_ROOTOWNER),recordDialog,reinterpret_cast<LPARAM>(&rec))==IDOK&&!rec.draft.events.empty()){encodeMacro(rec.draft);macroRows(w,rec.draft);set(w,IDC_RESULT,L"Grabación local lista; revisa y guarda en mouse.");}return TRUE;}
    if(id==IDC_MACRO_ERASE&&s->loaded){if(!confirm(w,L"Borrar el slot físico de macro. Las asignaciones que apuntan a este slot dejarán de ejecutar sus eventos. Experimental. ¿Continuar?"))return TRUE;macroEnabled(w,*s,false);OperationLock lock;Hid h(s->mode);Protocol p(h);MacroBytes after{};p.applyMacro(s->slot,s->snapshot,MacroBytes{},&after,true);s->snapshot=after;set(w,IDC_MACRO_REPEAT,L"0");macroRows(w,MacroDraft{});macroEnabled(w,*s,true);set(w,IDC_RESULT,L"Slot vacío verificado.");return TRUE;}
    if(id==IDC_MACRO_CLEAR&&s->loaded){macroRows(w,MacroDraft{});set(w,IDC_RESULT,L"Borrador local vacío; no se borró el slot del mouse.");return TRUE;}
    if(s->loaded&&id==IDC_MACRO_COPY_TEXT){macroClipboardWrite(w,macroText(draftMacro(w)));set(w,IDC_RESULT,L"Eventos copiados en formato HID down/up ms.");return TRUE;}
    if(s->loaded&&id==IDC_MACRO_PASTE_TEXT){auto d=parseMacroText(w,macroClipboardRead(w));encodeMacro(d);macroRows(w,d);set(w,IDC_RESULT,L"Eventos pegados en el borrador local.");return TRUE;}
    if(s->loaded&&(id==IDC_MACRO_ADD||id==IDC_MACRO_UPDATE||id==IDC_MACRO_REMOVE||id==IDC_MACRO_UP||id==IDC_MACRO_MOVE_DOWN||id==IDC_MACRO_SAVE||id==IDC_MACRO_LOAD)){
        auto d=draftMacro(w);auto row=static_cast<LRESULT>(gdi_engine::grid_selection(GetDlgItem(w,IDC_MACRO_LIST)));
        if(id==IDC_MACRO_SAVE||id==IDC_MACRO_LOAD){auto path=filePath(w,id==IDC_MACRO_SAVE,L"Macro APEX\0*.ajm\0\0",L"ajm");if(path.empty())return TRUE;if(id==IDC_MACRO_SAVE){auto raw=encodeMacro(d);std::ofstream f(std::filesystem::path(path),std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(raw.data()),raw.size());if(!f)throw std::runtime_error("No se guardó la macro.");return TRUE;}else{MacroBytes raw{};std::ifstream f(std::filesystem::path(path),std::ios::binary);f.read(reinterpret_cast<char*>(raw.data()),raw.size());if(!f||f.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Archivo macro inválido.");d=decodeMacro(raw);}}
        else if(id==IDC_MACRO_ADD||id==IDC_MACRO_UPDATE){auto key=text(w,IDC_MACRO_CODE);if(key.size()!=2||key.find_first_not_of(L"0123456789abcdefABCDEF")!=std::wstring::npos)throw std::runtime_error("Código HID: dos cifras HEX.");MacroEvent event{static_cast<unsigned>(std::stoul(key,nullptr,16)),IsDlgButtonChecked(w,IDC_MACRO_DOWN)==BST_CHECKED,number(text(w,IDC_MACRO_DELAY),65535)};if(event.code==0xF9){event.down=false;event.dx=signedNumber(text(w,IDC_MACRO_X));event.dy=signedNumber(text(w,IDC_MACRO_Y));}if(id==IDC_MACRO_UPDATE){if(row<0||static_cast<size_t>(row)>=d.events.size())throw std::runtime_error("Selecciona un evento.");d.events[static_cast<size_t>(row)]=event;}else{d.events.push_back(event);row=static_cast<LRESULT>(d.events.size()-1);}}
        else if(row>=0&&static_cast<size_t>(row)<d.events.size()){auto i=static_cast<size_t>(row);if(id==IDC_MACRO_REMOVE)d.events.erase(d.events.begin()+i);else if(id==IDC_MACRO_UP&&i>0){std::swap(d.events[i],d.events[i-1]);--row;}else if(id==IDC_MACRO_MOVE_DOWN&&i+1<d.events.size()){std::swap(d.events[i],d.events[i+1]);++row;}}
        encodeMacro(d);set(w,IDC_MACRO_REPEAT,std::to_wstring(d.repeats));macroRows(w,d);if(row>=0&&!d.events.empty()){const auto selected=static_cast<int>((std::min)(static_cast<size_t>(row),d.events.size()-1));gdi_engine::grid_select(GetDlgItem(w,IDC_MACRO_LIST),selected);macroSelectFields(w,*s,selected);}return TRUE;
    }
    if(id==IDC_READ){macroEnabled(w,*s,false);set(w,IDC_RESULT,L"Leyendo macro...");const auto slot=selection(w,IDC_MACRO_SLOT,MacroSlots);OperationLock lock;Hid h(s->mode);Protocol p(h);const auto raw=p.readMacro(slot);if(p.readMacro(slot)!=raw)throw std::runtime_error("Dos lecturas macro no coinciden.");const auto d=decodeMacro(raw);s->slot=slot;s->snapshot=raw;set(w,IDC_MACRO_REPEAT,std::to_wstring(d.repeats));macroRows(w,d);macroEnabled(w,*s,true);set(w,IDC_RESULT,L"");return TRUE;}
    if(id==IDC_APPLY&&s->loaded){const auto draft=draftMacro(w);if(std::any_of(draft.events.begin(),draft.events.end(),[](const auto& e){return e.code==0xF9;})&&!confirm(w,L"Movimientos F9: formato de retardo extendido inferido del código oficial, pendiente de prueba física. ¿Enviar?"))return TRUE;const auto raw=encodeMacro(draft);macroWritePackets(s->slot,raw);macroEnabled(w,*s,false);OperationLock lock;Hid h(s->mode);Protocol p(h);MacroBytes after{};const auto changed=p.applyMacro(s->slot,s->snapshot,raw,&after);s->snapshot=after;macroEnabled(w,*s,true);set(w,IDC_RESULT,changed?L"Macro guardada.":L"Sin cambios.");return TRUE;}}
    catch(const std::exception& e){error(w,e);return TRUE;}return FALSE;}
struct CountdownState {Mode mode;gdi_engine::WindowHeader header;};
INT_PTR CALLBACK countdownDialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    auto* s=reinterpret_cast<CountdownState*>(GetWindowLongPtrW(w,DWLP_USER));
    if(msg==WM_INITDIALOG){s=reinterpret_cast<CountdownState*>(lp);SetWindowLongPtrW(w,DWLP_USER,lp);const auto dark=gdi_engine::inherited_dark(GetWindow(w,GW_OWNER)).value_or(false);gdi_engine::set_window_theme(w,dark);gdi_engine::apply_window_frame(w,dark);styleEditorPage(w,false);gdi_engine::HeaderButton close{0,L"Cerrar",gdi_engine::HeaderCommand::Close};if(!s->header.create(w,{L"Cuenta regresiva",L"",nullptr,dark,&close,1})){EndDialog(w,0);return TRUE;}RECT r{};GetClientRect(w,&r);s->header.place(r.right,gdi_engine::window_dpi(w));set(w,IDC_COUNTDOWN_SECONDS,L"30");return TRUE;}
    if(!s)return FALSE;
    if(msg==WM_SIZE){RECT r{};GetClientRect(w,&r);s->header.place(r.right,gdi_engine::window_dpi(w));return TRUE;}
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(w,0);return TRUE;}
    if(msg==WM_COMMAND&&LOWORD(wp)==IDC_APPLY&&HIWORD(wp)==BN_CLICKED){try{const auto n=number(text(w,IDC_COUNTDOWN_SECONDS),99);countdownPacket(n);OperationLock lock;Hid h(s->mode);Protocol p(h);p.setCountdown(n);EndDialog(w,0);}catch(const std::exception& e){uiMessage(w,widen(e.what()).c_str(),L"Error",MB_OK|MB_ICONWARNING);}return TRUE;}return FALSE;
}
}
bool isTftBusy(const EditorPage& page) noexcept{return page.window&&page.state&&static_cast<const TftState*>(page.state.get())->busy;}
EditorPage createTftPage(HWND owner){auto s=std::make_shared<TftState>();auto w=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_TFT_EDITOR),owner,tftDialog,reinterpret_cast<LPARAM>(s.get()));return {w,w?s:nullptr};}
EditorPage createMacroPage(HWND owner,Mode mode){auto s=std::make_shared<MacroState>();s->mode=mode;auto w=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_MACRO_EDITOR),owner,macroDialog,reinterpret_cast<LPARAM>(s.get()));return {w,w?s:nullptr};}
void openCountdownEditor(HWND owner,Mode mode){CountdownState state{mode};DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_COUNTDOWN_EDITOR),owner,countdownDialog,reinterpret_cast<LPARAM>(&state));}
}

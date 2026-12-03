#include "Hid.h"
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <cwctype>
#include <string>
#include <algorithm>
namespace aj159apexcontrol {
namespace {
[[noreturn]] void fail(const char* what,DWORD error=GetLastError()) { throw std::runtime_error(std::string(what)+" (Win32 "+std::to_string(error)+")"); }
struct Handle { HANDLE h; ~Handle(){if(h!=INVALID_HANDLE_VALUE) CloseHandle(h);} };
struct Info { HDEVINFO h; ~Info(){if(h!=INVALID_HANDLE_VALUE) SetupDiDestroyDeviceInfoList(h);} };
struct Preparsed { PHIDP_PREPARSED_DATA p=nullptr; ~Preparsed(){if(p) HidD_FreePreparsedData(p);} };
bool inspect(HANDLE h,const std::wstring& path,Interface& out) {
    HIDD_ATTRIBUTES a{}; a.Size=sizeof(a); if(!HidD_GetAttributes(h,&a)||a.VendorID!=0x3151||a.ProductID!=0x5007) return false;
    Preparsed p; if(!HidD_GetPreparsedData(h,&p.p)) return false;
    HIDP_CAPS c{}; if(HidP_GetCaps(p.p,&c)!=HIDP_STATUS_SUCCESS) return false;
    out={path,c.UsagePage,c.Usage,c.FeatureReportByteLength,c.InputReportByteLength,c.OutputReportByteLength,a.VersionNumber}; return true;
}
bool compatible(const Interface& d){return d.page==0xFFFF&&d.usage==2&&d.feature==65;}
HANDLE open(const std::wstring& p){return CreateFileW(p.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);}
}
std::vector<Interface> enumerate() {
    GUID guid{}; HidD_GetHidGuid(&guid); Info list{SetupDiGetClassDevsW(&guid,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE)};
    if(list.h==INVALID_HANDLE_VALUE) fail("Enumerar HID");
    std::vector<Interface> result;
    for(DWORD i=0;;++i){
        SP_DEVICE_INTERFACE_DATA item{}; item.cbSize=sizeof(item);
        if(!SetupDiEnumDeviceInterfaces(list.h,nullptr,&guid,i,&item)){const auto err=GetLastError(); if(err==ERROR_NO_MORE_ITEMS) break; fail("Enumerar interfaz",err);}
        DWORD needed=0; SetupDiGetDeviceInterfaceDetailW(list.h,&item,nullptr,0,&needed,nullptr);
        if(needed<sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)) continue;
        std::vector<unsigned char> mem(needed); auto* detail=reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(mem.data()); detail->cbSize=sizeof(*detail);
        if(!SetupDiGetDeviceInterfaceDetailW(list.h,&item,detail,needed,nullptr,nullptr)) fail("Leer ruta HID");
        std::wstring path=detail->DevicePath, lower=path; std::transform(lower.begin(),lower.end(),lower.begin(),[](wchar_t c){return static_cast<wchar_t>(std::towlower(c));});
        if(lower.find(L"vid_3151&pid_5007")==std::wstring::npos) continue;
        Handle h{open(path)}; Interface d{}; if(h.h!=INVALID_HANDLE_VALUE&&inspect(h.h,path,d)) result.push_back(std::move(d));
    }
    return result;
}
OperationLock::OperationLock(){
    h_=CreateMutexW(nullptr,FALSE,L"Local\\AJ159APEXControl-3151-5007-v1"); if(!h_) fail("Crear exclusion HID");
    const auto r=WaitForSingleObject(h_,0); if(r!=WAIT_OBJECT_0&&r!=WAIT_ABANDONED){CloseHandle(h_);h_=nullptr;throw std::runtime_error("Otra operacion AJ159APEXControl esta activa en esta sesion.");}
}
OperationLock::~OperationLock(){if(h_){ReleaseMutex(h_);CloseHandle(h_);}}
Hid::Hid(){
    std::wstring path; unsigned count=0; for(const auto& d:enumerate()) if(compatible(d)){path=d.path;++count;}
    if(count!=1) throw std::runtime_error("Conecta exactamente una base AJAZZ 3151:5007 compatible y cierra el configurador oficial.");
    Handle h{open(path)}; if(h.h==INVALID_HANDLE_VALUE) fail("Abrir base HID");
    Interface actual{}; if(!inspect(h.h,path,actual)||!compatible(actual)) throw std::runtime_error("La interfaz cambio antes de abrirla.");
    h_=h.h; h.h=INVALID_HANDLE_VALUE;
}
Hid::~Hid(){if(h_!=INVALID_HANDLE_VALUE) CloseHandle(h_);}
void Hid::send(const Report& p){auto copy=p; if(!HidD_SetFeature(h_,copy.data(),static_cast<ULONG>(copy.size()))) fail("HidD_SetFeature");}
Report Hid::receive(){Report p{}; if(!HidD_GetFeature(h_,p.data(),static_cast<ULONG>(p.size()))) fail("HidD_GetFeature"); return p;}
void Hid::delay(unsigned ms){Sleep(ms);}
}

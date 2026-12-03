#include "Hid.h"
#include <setupapi.h>
#include <cfgmgr32.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <cwctype>
#include <string>
#include <algorithm>
namespace aj159apexcontrol {
namespace {
[[noreturn]] void fail(const char* what,DWORD error=GetLastError()) { throw std::runtime_error(std::string(what)+" (Win32 "+std::to_string(error)+")"); }
struct Handle { HANDLE h; ~Handle(){if(h&&h!=INVALID_HANDLE_VALUE) CloseHandle(h);} };
struct Info { HDEVINFO h; ~Info(){if(h!=INVALID_HANDLE_VALUE) SetupDiDestroyDeviceInfoList(h);} };
struct Preparsed { PHIDP_PREPARSED_DATA p=nullptr; ~Preparsed(){if(p) HidD_FreePreparsedData(p);} };
std::wstring lower(std::wstring s){std::transform(s.begin(),s.end(),s.begin(),[](wchar_t c){return static_cast<wchar_t>(std::towlower(c));});return s;}
std::wstring deviceId(DEVINST node){wchar_t id[MAX_DEVICE_ID_LEN]{};return CM_Get_Device_IDW(node,id,MAX_DEVICE_ID_LEN,0)==CR_SUCCESS?id:L"";}
std::wstring busOf(DEVINST node){
    bool usb=false,bt=false,ble=false;
    for(unsigned i=0;i<24;++i){const auto id=lower(deviceId(node));
        if(id.rfind(L"bthle",0)==0)ble=true;
        if(id.rfind(L"bthenum\\",0)==0||id.rfind(L"bth\\",0)==0||id.rfind(L"bthhf",0)==0)bt=true;
        if(id.rfind(L"usb\\",0)==0)usb=true;
        DEVINST parent{};if(CM_Get_Parent(&parent,node,0)!=CR_SUCCESS)break;node=parent;
    }
    return ble?L"Bluetooth LE":bt?L"Bluetooth":usb?L"USB":L"Desconocido";
}
std::wstring property(HDEVINFO set,SP_DEVINFO_DATA& dev,DWORD prop){wchar_t buf[512]{};DWORD type=0;return SetupDiGetDeviceRegistryPropertyW(set,&dev,prop,&type,reinterpret_cast<PBYTE>(buf),sizeof(buf),nullptr)&&type==REG_SZ?std::wstring(buf):L"";}
void inspect(HANDLE h,Interface& d) {
    HIDD_ATTRIBUTES a{}; a.Size=sizeof(a); if(HidD_GetAttributes(h,&a)){d.attributes=true;d.vid=a.VendorID;d.pid=a.ProductID;d.version=a.VersionNumber;}
    wchar_t product[128]{};if(HidD_GetProductString(h,product,sizeof(product))&&product[0])d.name=product;
    Preparsed p; if(!HidD_GetPreparsedData(h,&p.p)){d.error=GetLastError();return;}
    HIDP_CAPS c{}; if(HidP_GetCaps(p.p,&c)!=HIDP_STATUS_SUCCESS)return;
    d.caps=true;d.page=c.UsagePage;d.usage=c.Usage;d.feature=c.FeatureReportByteLength;d.input=c.InputReportByteLength;d.output=c.OutputReportByteLength;
}
bool compatibleBase(const Interface& d){return d.attributes&&d.caps&&d.vid==0x3151&&d.pid==0x5007&&d.page==0xFFFF&&d.usage==2&&d.feature==65&&d.bus!=L"Bluetooth"&&d.bus!=L"Bluetooth LE"&&lower(d.path).find(L"vid_3151&pid_5007")!=std::wstring::npos;}
bool compatible(const Interface& d,Mode m){
    if(m==Mode::Receiver)return compatibleBase(d);
    if(!d.attributes||!d.caps||d.vid!=0x3151)return false;
    if(m==Mode::Cable)return d.pid==0x4026&&d.bus==L"USB"&&d.page==0xFFFF&&d.usage==2&&d.feature==65;
    return d.pid==0x402C&&d.bus==L"Bluetooth LE"&&d.page==0xFF55&&d.usage==0x0202&&d.feature==0&&d.input==66&&d.output==66;
}
HANDLE open(const std::wstring& p){return CreateFileW(p.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);}
}
std::vector<Interface> enumerate(bool all) {
    GUID guid{}; HidD_GetHidGuid(&guid); Info list{SetupDiGetClassDevsW(&guid,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE)};
    if(list.h==INVALID_HANDLE_VALUE) fail("Enumerar HID");
    std::vector<Interface> result;
    for(DWORD i=0;;++i){
        SP_DEVICE_INTERFACE_DATA item{}; item.cbSize=sizeof(item);
        if(!SetupDiEnumDeviceInterfaces(list.h,nullptr,&guid,i,&item)){const auto err=GetLastError(); if(err==ERROR_NO_MORE_ITEMS) break; fail("Enumerar interfaz",err);}
        DWORD needed=0; SetupDiGetDeviceInterfaceDetailW(list.h,&item,nullptr,0,&needed,nullptr);
        if(needed<sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)) continue;
        std::vector<unsigned char> mem(needed); auto* detail=reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(mem.data()); detail->cbSize=sizeof(*detail);
        SP_DEVINFO_DATA dev{};dev.cbSize=sizeof(dev);
        if(!SetupDiGetDeviceInterfaceDetailW(list.h,&item,detail,needed,nullptr,&dev)) continue;
        Interface d{};d.path=detail->DevicePath;
        if(!all&&lower(d.path).find(L"3151")==std::wstring::npos)continue;
        d.instance=deviceId(dev.DevInst);d.bus=busOf(dev.DevInst);d.name=property(list.h,dev,SPDRP_FRIENDLYNAME);if(d.name.empty())d.name=property(list.h,dev,SPDRP_DEVICEDESC);
        Handle h{open(d.path)};if(h.h!=INVALID_HANDLE_VALUE)inspect(h.h,d);else d.error=GetLastError();
        if(all||compatible(d,Mode::Receiver)||compatible(d,Mode::Cable)||compatible(d,Mode::Bluetooth))result.push_back(std::move(d));
    }
    return result;
}
bool matchesMode(const Interface& d,Mode m){return compatible(d,m);}
OperationLock::OperationLock(){
    h_=CreateMutexW(nullptr,FALSE,L"Local\\AJ159APEXControl-3151-5007-v1"); if(!h_) fail("Crear exclusion HID");
    const auto r=WaitForSingleObject(h_,0); if(r!=WAIT_OBJECT_0&&r!=WAIT_ABANDONED){CloseHandle(h_);h_=nullptr;throw std::runtime_error("Otra operacion AJ159APEXControl esta activa en esta sesion.");}
}
OperationLock::~OperationLock(){if(h_){ReleaseMutex(h_);CloseHandle(h_);}}
Hid::Hid(Mode mode):Hid(mode,enumerate()){}
Hid::Hid(Mode mode,const std::vector<Interface>& list):mode_(mode){
    Interface actual{}; unsigned count=0; for(const auto& d:list) if(compatible(d,mode)){actual=d;++count;}
    if(count!=1) throw std::runtime_error("Conecta exactamente un AJAZZ compatible en el modo seleccionado y cierra el configurador oficial.");
    Handle h{mode==Mode::Bluetooth?CreateFileW(actual.path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr):open(actual.path)}; if(h.h==INVALID_HANDLE_VALUE) fail("Abrir HID");
    actual.attributes=false;actual.caps=false;inspect(h.h,actual);if(!compatible(actual,mode)) throw std::runtime_error("La interfaz cambio antes de abrirla.");
    if(mode==Mode::Bluetooth){event_=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(!event_)fail("Crear evento HID");}
    h_=h.h; h.h=INVALID_HANDLE_VALUE;
}
Hid::~Hid(){if(h_!=INVALID_HANDLE_VALUE) CloseHandle(h_);if(event_)CloseHandle(event_); }
void Hid::transfer(BtReport& b,bool writing,DWORD timeout){
    if(!ResetEvent(event_))fail("Reiniciar evento HID");
    OVERLAPPED ov{};ov.hEvent=event_;DWORD n=0;
    BOOL ok=writing?WriteFile(h_,b.data(),static_cast<DWORD>(b.size()),&n,&ov):ReadFile(h_,b.data(),static_cast<DWORD>(b.size()),&n,&ov);
    if(!ok){const DWORD err=GetLastError();if(err!=ERROR_IO_PENDING)fail("I/O Bluetooth",err);
        if(WaitForSingleObject(event_,timeout)!=WAIT_OBJECT_0){CancelIoEx(h_,&ov);GetOverlappedResult(h_,&ov,&n,TRUE);throw std::runtime_error("Tiempo limite Bluetooth; operacion cancelada.");}
        if(!GetOverlappedResult(h_,&ov,&n,FALSE))fail("Completar I/O Bluetooth");}
    if(n!=b.size())throw std::runtime_error("Reporte Bluetooth incompleto.");
}
void Hid::send(const Report& p){
    if(mode_==Mode::Bluetooth){expected_=p[1];auto b=packBluetooth(p);transfer(b,true,1000);return;}
    auto copy=p; if(!HidD_SetFeature(h_,copy.data(),static_cast<ULONG>(copy.size()))) fail("HidD_SetFeature");
}
Report Hid::receive(){Report p{};
    if(mode_==Mode::Bluetooth){const auto start=GetTickCount64();for(unsigned i=0;i<16;++i){const auto elapsed=GetTickCount64()-start;if(elapsed>=1800)break;BtReport b{};transfer(b,false,static_cast<DWORD>(1800-elapsed));if(b[0]!=6)continue;
        if(expected_==0x77&&b[1]==0x88)throw std::runtime_error("Mouse Bluetooth suspendido.");
        if(expected_==0x77&&b[1]==0x77){if(std::all_of(b.begin()+2,b.end(),[](auto v){return v==0;}))continue;std::copy_n(b.begin()+1,64,p.begin()+1);return p;}
        if(expected_!=0x77&&b[1]==0x55&&(expected_==0xD0||b[2]==expected_)){std::copy_n(b.begin()+2,64,p.begin()+1);return p;}}
        throw std::runtime_error("Sin respuesta Bluetooth compatible.");}
    if(!HidD_GetFeature(h_,p.data(),static_cast<ULONG>(p.size()))) fail("HidD_GetFeature"); return p;
}
void Hid::delay(unsigned ms){Sleep(ms);}
}

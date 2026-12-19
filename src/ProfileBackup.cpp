#include "ProfileBackup.h"
#include <algorithm>
namespace aj159apexcontrol {
namespace {
ButtonAction action(const Block& b,unsigned slot){ButtonAction a{};std::copy_n(b.begin()+4*slot,4,a.begin());return a;}
GeneralValues values(const ProfileData& s,unsigned to){GeneralValues v{};for(size_t i=0;i<v.size();++i)v[i]=settingValue(s.general,GeneralFields[i]);v[1]=to;return v;}
void validateProfile(const ProfileData& s,unsigned index){
    if(index>7||s.general[0]!=0xD3||s.general[8]!=index||s.dpi[0]!=0xD4||s.dpi[1]!=index)throw std::runtime_error("Identidad de perfil inválida.");
    auto d=readDpiTable(s.dpi);if(!d[s.dpi[2]].x||!d[s.dpi[2]].y)throw std::runtime_error("Nivel activo deshabilitado.");
    for(auto slot:ApexButtonSlots)buildButtonWrite(index,slot,action(s.buttons,slot));
    if(!hasUsableLeftClick(s.buttons))throw std::runtime_error("Respaldo sin clic izquierdo físico.");
}
void preflight(const ProfileData& src,const ProfileData& dst,Mode mode,unsigned to){
    buildGeneralWrite(dst.general,values(src,to));buildSettingWrite(dst.general,Setting::PowerSave,settingValue(src.general,Setting::PowerSave));buildDpiTableWrite(dst.dpi,to,readDpiTable(src.dpi),src.dpi[2]);
    if(src.general[9]!=dst.general[9]&&!supportsRate(mode,decode(src.general)))throw std::runtime_error("Frecuencia de respaldo no admitida en este transporte.");
    for(auto slot:ApexButtonSlots)buildButtonWrite(to,slot,action(src.buttons,slot));
}
void applyProfile(Protocol& p,const ProfileData& src,unsigned to){
    auto dst=readProfile(p,to);p.applyGeneral(dst.general,values(src,to));
    if(settingValue(src.general,Setting::PowerSave)!=settingValue(dst.general,Setting::PowerSave))p.applySetting(p.readBlock(),Setting::PowerSave,settingValue(src.general,Setting::PowerSave));
    if(src.general[9]!=dst.general[9])p.setRate(decode(src.general));
    p.applyDpiTable(dst.dpi,readDpiTable(src.dpi),src.dpi[2]);
    // Install left-click assignments first; never remove the last physical left click.
    constexpr ButtonAction left{1,0,0xF0,0};
    for(bool first:{true,false})for(auto slot:ApexButtonSlots){const auto a=action(src.buttons,slot);if((a==left)!=first)continue;if(a==action(dst.buttons,slot))continue;p.applyButton(to,dst.buttons,slot,a);std::copy(a.begin(),a.end(),dst.buttons.begin()+4*slot);}
}
void selectOnFailure(Protocol& p,unsigned active) noexcept {try{p.setProfile(active);}catch(...){}}
}
ProfileData readProfile(Protocol& p,unsigned profile){
    if(profile>7)throw std::runtime_error("Perfil: 1–8.");p.setProfile(profile);ProfileData d;d.general=p.readBlock();d.dpi=p.readProbe(Probe::Dpi,profile);const auto second=p.readProbe(Probe::Dpi,profile);auto b=p.readStableButtons(profile);
    if(!b.consistent||second!=d.dpi||p.readBlock()!=d.general)throw std::runtime_error("Lectura de perfil inconsistente.");d.buttons=b.block;validateProfile(d,profile);return d;
}
ProfileBackup readProfileBackup(Protocol& p){
    ProfileBackup b;b.active=p.readBlock()[8];try{for(unsigned i=0;i<8;++i)b.profiles[i]=readProfile(p,i);p.setProfile(b.active);for(unsigned i=0;i<MacroSlots;++i){b.macros[i]=p.readMacro(i);if(p.readMacro(i)!=b.macros[i])throw std::runtime_error("Macro cambió durante respaldo.");}validateProfileBackup(b);return b;}catch(...){selectOnFailure(p,b.active);throw;}
}
void validateProfileBackup(const ProfileBackup& b){if(b.active>7)throw std::runtime_error("Perfil activo inválido.");for(unsigned i=0;i<8;++i)validateProfile(b.profiles[i],i);for(const auto& m:b.macros)decodeMacro(m);}
std::vector<std::uint8_t> serializeProfileBackup(const ProfileBackup& b){validateProfileBackup(b);std::vector<std::uint8_t> out{'A','J','B','1',static_cast<std::uint8_t>(b.active)};for(const auto& p:b.profiles)for(const auto* block:{&p.general,&p.dpi,&p.buttons})out.insert(out.end(),block->begin(),block->end());for(const auto& m:b.macros)out.insert(out.end(),m.begin(),m.end());return out;}
ProfileBackup deserializeProfileBackup(const std::vector<std::uint8_t>& bytes){if(bytes.size()!=5+8*3*64+MacroSlots*256||bytes[0]!='A'||bytes[1]!='J'||bytes[2]!='B'||bytes[3]!='1')throw std::runtime_error("Archivo AJB1 inválido.");ProfileBackup b;b.active=bytes[4];auto i=bytes.begin()+5;for(auto& p:b.profiles)for(auto* block:{&p.general,&p.dpi,&p.buttons}){std::copy_n(i,64,block->begin());i+=64;}for(auto& m:b.macros){std::copy_n(i,256,m.begin());i+=256;}validateProfileBackup(b);return b;}
std::vector<std::uint8_t> serializeSingleProfile(const ProfileData& p){validateProfile(p,p.general[8]);std::vector<std::uint8_t> bytes{'A','J','F','1'};for(const auto* b:{&p.general,&p.dpi,&p.buttons})bytes.insert(bytes.end(),b->begin(),b->end());return bytes;}
ProfileData deserializeSingleProfile(const std::vector<std::uint8_t>& bytes){if(bytes.size()!=4+3*64||bytes[0]!='A'||bytes[1]!='J'||bytes[2]!='F'||bytes[3]!='1')throw std::runtime_error("Archivo AJF inválido.");ProfileData p;auto i=bytes.begin()+4;for(auto* b:{&p.general,&p.dpi,&p.buttons}){std::copy_n(i,64,b->begin());i+=64;}validateProfile(p,p.general[8]);return p;}
void restoreSingleProfile(Protocol& p,Mode mode,const ProfileData& src,unsigned to){if(mode==Mode::Bluetooth||to>7)throw std::runtime_error("Importación de perfil: USB/2.4G.");validateProfile(src,src.general[8]);const auto active=p.readBlock()[8];try{auto dst=readProfile(p,to);preflight(src,dst,mode,to);applyProfile(p,src,to);p.setProfile(active);}catch(...){selectOnFailure(p,active);throw;}}
void copyProfile(Protocol& p,Mode mode,unsigned from,unsigned to){if(mode==Mode::Bluetooth||from>7||to>7||from==to)throw std::runtime_error("Copia: USB/2.4G y dos perfiles distintos.");const auto active=p.readBlock()[8];try{const auto src=readProfile(p,from),dst=readProfile(p,to);preflight(src,dst,mode,to);applyProfile(p,src,to);p.setProfile(active);}catch(...){selectOnFailure(p,active);throw;}}
void restoreProfileBackup(Protocol& p,Mode mode,const ProfileBackup& b){if(mode==Mode::Bluetooth)throw std::runtime_error("Restauración de macros no validada por BLE.");validateProfileBackup(b);const auto old=readProfileBackup(p);try{for(unsigned i=0;i<8;++i)preflight(b.profiles[i],old.profiles[i],mode,i);for(unsigned i=0;i<MacroSlots;++i){const auto d=decodeMacro(b.macros[i]);if(d!=decodeMacro(old.macros[i])){macroWritePackets(i,b.macros[i],true);}}
    for(unsigned i=0;i<MacroSlots;++i)if(decodeMacro(b.macros[i])!=decodeMacro(old.macros[i]))p.applyMacro(i,old.macros[i],b.macros[i],nullptr,true);for(unsigned i=0;i<8;++i)applyProfile(p,b.profiles[i],i);p.setProfile(b.active);
    }catch(...){selectOnFailure(p,old.active);throw;}}
}

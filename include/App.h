#pragma once
#include <string>
#include "Protocol.h"
namespace aj159apexcontrol { std::wstring execute(const std::wstring& cmd,int hz=0,Mode mode=Mode::Receiver,int* observedRate=nullptr,std::optional<unsigned>* observedBattery=nullptr); std::wstring restoreFactory(Mode mode,bool auditMacros=false); int autoClock(); }

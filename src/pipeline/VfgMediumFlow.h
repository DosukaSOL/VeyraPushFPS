#pragma once
#include "veyra/engine/EnhancementSettings.h"
#include <Windows.h>
#include <cstdlib>
#include <mutex>
#include <string>

namespace veyra::pipeline {
namespace medium_flow {
inline std::mutex loading;
// NvVFX reads the dynamic UCRT environment. The application can use a separate CRT.
inline bool set(const char* value){
    constexpr auto key="FGX_LARGE_FLOW_RESOLUTION";
    bool ok=_putenv_s(key,value)==0;
    if(auto crt=GetModuleHandleW(L"ucrtbase.dll")){
        using Put=errno_t(__cdecl*)(const char*,const char*);
        if(auto fn=reinterpret_cast<Put>(GetProcAddress(crt,"_putenv_s")))ok=fn(key,value)==0&&ok;
    }
    if(*value)ok=SetEnvironmentVariableA(key,value)&&ok;
    else SetEnvironmentVariableA(key,nullptr);
    return ok;
}
struct Restore {
    std::string previous;
    ~Restore(){set(previous.c_str());}
};
}
template<class Load>
bool withVfgMediumFlow(unsigned requested,Load load){
    std::lock_guard guard(medium_flow::loading);
    if(requested==540||!engine::validVfgMediumFlowResolution(requested))return load(540);
    {
        char previous[32768]{};
        const auto length=GetEnvironmentVariableA("FGX_LARGE_FLOW_RESOLUTION",previous,sizeof previous);
        if(length>=sizeof previous)return load(540);
        medium_flow::Restore restore{previous};
        if(medium_flow::set(std::to_string(requested).c_str())&&load(requested))return true;
    }
    // The alternate size was rejected. Recreate with the original environment.
    return load(540);
}
}

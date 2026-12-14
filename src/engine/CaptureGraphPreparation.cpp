#include "CaptureGraphPreparation.h"
#include "veyra/gfx/D3D12DeviceContext.h"
#include "veyra/Log.h"
#include <chrono>
#include <format>

namespace veyra::engine {
CaptureGraphPreparation::Result::~Result(){
    graph.reset();
    ring.shutdown();
    if(event) CloseHandle(event);
}

bool CaptureGraphPreparation::start(gfx::D3D12DeviceContext& ctx,const gfx::CommandSlotRing& render,
                                    pipeline::EnhanceGraphDesc desc,const std::atomic<bool>& stop){
    if(pending()||stop||!render.slotCount()||render.queue()!=ctx.directQueue())return false;
    cancelled_=false;
    auto* queue=render.queue();
    const auto slots=render.slotCount();
    try{
        future_=std::async(std::launch::async,[this,&ctx,&stop,queue,slots,desc=std::move(desc)] {
            const auto cancelled=[&]{return stop.load()||cancelled_.load();};
            const auto apartment=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
            struct Cleanup { HRESULT hr; ~Cleanup(){if(SUCCEEDED(hr))CoUninitialize();} } cleanup{apartment};
            auto r=std::make_unique<Result>();
            r->desc=desc;
            Status status=Status::Ok;
            uint64_t budget=0,before=0,after=0;
            const bool measured=ctx.videoMemoryInfo(budget,before);
            const auto hr=ctx.device()->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&r->fence));
            if(SUCCEEDED(hr)) r->event=CreateEventW(nullptr,FALSE,FALSE,nullptr);
            if(!r->event||!r->ring.initialize(ctx.device(),queue,r->fence.Get(),r->event,slots,status)){
                log::warn("capture-switch",std::format("private ring unavailable hr=0x{:X} status={}",unsigned(hr),unsigned(status)));
                return r;
            }
            // No render-thread NGX cache on the worker. The caller excludes
            // simultaneous owners and closes an idle cache before NGX creation.
            r->graph=std::make_unique<pipeline::EnhanceGraph>(ctx,r->ring,nullptr);
            r->ready=!cancelled()&&r->graph->initialize(desc)&&!cancelled()&&
                (!r->graph->fsrSrRequested()||r->graph->fsrSrEnabled())&&
                r->graph->createViews()&&r->ring.waitIdle()&&!cancelled();
            if(measured&&ctx.videoMemoryInfo(budget,after)&&after>before)r->bytes=after-before;
            log::info("capture-switch",std::format("prepared revision={} ready={} bytes={}",desc.settingsRevision,r->ready,r->bytes));
            if(!r->ready)r->graph.reset();
            return r;
        });
        return true;
    }catch(const std::exception& e){
        log::warn("capture-switch",e.what());
        return false;
    }
}
std::unique_ptr<CaptureGraphPreparation::Result> CaptureGraphPreparation::takeReady(){
    if(!pending()||future_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return {};
    try{return future_.get();}
    catch(const std::exception& e){log::warn("capture-switch",e.what());return std::make_unique<Result>();}
}
void CaptureGraphPreparation::finish(){
    cancelled_=true;
    if(pending()){future_.wait();(void)takeReady();}
}
}

#include "../../src/engine/CaptureGraphPreparation.h"
#include "veyra/gfx/D3D12DeviceContext.h"
#include <chrono>
#include "../../src/pipeline/VfgMediumFlow.h"
#include <cstdio>
#include <thread>
extern "C" {
#include <libavutil/frame.h>
#include <libavutil/pixfmt.h>
}
int main(){
    using namespace veyra;
    using Prepare=engine::CaptureGraphPreparation;
    using namespace std::chrono_literals;
    constexpr auto gb=1024ull*1024*1024;
    if(Prepare::enoughMemory(gb,gb,0)||Prepare::enoughMemory(3*gb,gb,2*gb)||
       !Prepare::enoughMemory(4*gb,gb,gb))return 1;
    constexpr auto key="FGX_LARGE_FLOW_RESOLUTION";
    pipeline::medium_flow::set("720");
    const auto value=[&]{
        char buf[64]{};
        GetEnvironmentVariableA(key,buf,sizeof buf);
        return std::string(buf);
    };
    int calls=0;
    const bool loaded=pipeline::withVfgMediumFlow(1080,[&](unsigned size){
        ++calls;
        return size==540 ? value()=="720" : value()!="1080";
    });
    if(!loaded||calls!=2||value()!="720")return 16;
    if(!pipeline::withVfgMediumFlow(864,[&](unsigned size){return size==864&&value()=="864";})||value()!="720")return 17;
    pipeline::medium_flow::set("");
    if(engine::validVfgMediumFlowResolution(640)||engine::vfgUsesMedium(2)||!engine::vfgUsesMedium(5))return 18;
    puts("PASS VFG Medium scope, restoration, retry and tier policy");
    gfx::D3D12DeviceContext ctx;
    gfx::CommandSlotRing render;
    Status st=Status::Ok;
    gfx::DeviceContextDesc device;
    if(!ctx.initialize(device,st)||!render.initialize(ctx.device(),ctx.directQueue(),ctx.fence(),ctx.fenceEvent(),4,st))
        return 2;
    pipeline::EnhanceGraphDesc d;
    d.sourceWidth=d.nrWidth=d.workWidth=320;
    d.sourceHeight=d.nrHeight=d.workHeight=180;
    d.rgbInput=d.noFeatures=d.noNgx=true;
    d.enableNr=d.enableSr=d.enableFg=false;
    if(!Prepare::independent(d))return 3;
    d.enableSr=true;
    if(Prepare::independent(d))return 4;
    d.enableSr=false;
    std::atomic<bool> stop{false};
    Prepare worker;
    auto active=std::make_unique<pipeline::EnhanceGraph>(ctx,render);
    if(!active->initialize(d)||!active->createViews())return 5;
    AVFrame* frame=av_frame_alloc();
    if(!frame)return 6;
    struct FrameGuard{AVFrame** f;~FrameGuard(){av_frame_free(f);}} guard{&frame};
    frame->format=AV_PIX_FMT_RGBA;frame->width=320;frame->height=180;
    if(av_frame_get_buffer(frame,32)<0)return 7;
    for(int y=0;y<180;++y)memset(frame->data[0]+y*frame->linesize[0],0x70,320*4);
    unsigned submitted=0;
    auto draw=[&]{
        pipeline::EnhanceGraph::FrameOutputs out;
        ++submitted;
        return active->process(frame,submitted*33.333,true,out,submitted)&&render.waitIdle();
    };
    for(unsigned round=0;round<4;++round){
        d.settingsRevision=round+2;
        d.workWidth=d.nrWidth=round%2?320:640;
        d.workHeight=d.nrHeight=round%2?180:360;
        if(!worker.start(ctx,render,d,stop)||worker.start(ctx,render,d,stop))return 8;
        auto until=std::chrono::steady_clock::now()+10s;
        std::unique_ptr<Prepare::Result> candidate;
        do {
            if(!draw())return 9;
            candidate=worker.takeReady();
            if(!candidate)std::this_thread::sleep_for(1ms);
        }while(!candidate&&std::chrono::steady_clock::now()<until);
        if(!candidate||!candidate->ready||candidate->desc.settingsRevision!=d.settingsRevision)return 10;
        if(round==1){candidate.reset();if(!draw())return 11;continue;} // superseded by a newer request
        if(!candidate->graph->useRenderRing(render))return 12;
        active=std::move(candidate->graph);
        candidate.reset();
        if(!draw()||active->useRenderRing(render))return 13;
    }
    if(!worker.start(ctx,render,d,stop))return 14;
    worker.finish();
    stop=true;
    if(worker.pending()||worker.start(ctx,render,d,stop)||!draw())return 15;
    printf("PASS capture preparation: three handoffs, stale request, stop, memory guard, %u real GPU frames\n",submitted);
    return 0;
}

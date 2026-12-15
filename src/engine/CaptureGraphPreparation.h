#pragma once
#include "veyra/gfx/CommandSlotRing.h"
#include "veyra/pipeline/EnhanceGraph.h"
#include <atomic>
#include <future>

namespace veyra::engine {
// Bound to one running capture session. The render loop keeps the current graph
// and presenter until the private fence is idle. No second presenter or HWND.
class CaptureGraphPreparation {
public:
    struct Result {
        ~Result();
        pipeline::EnhanceGraphDesc desc;
        Microsoft::WRL::ComPtr<ID3D12Fence> fence;
        HANDLE event=nullptr;
        gfx::CommandSlotRing ring;
        std::unique_ptr<pipeline::EnhanceGraph> graph;
        uint64_t bytes=0;
        bool ready=false;
    };
    static bool independent(const pipeline::EnhanceGraphDesc& d) {
        return !d.enableSr&&!d.enableNr&&!d.antiAliasActive()&&!d.convertVideoHdr()&&
            (!d.enableFg||d.frameGenerationBackend==FrameGenerationBackend::Vfg);
    }
    static bool enoughMemory(uint64_t budget,uint64_t used,uint64_t graphBytes) {
        constexpr uint64_t mb=1024*1024;
        return budget>used&&budget-used>=1024*mb&&budget-used-256*mb>=graphBytes;
    }
    bool start(gfx::D3D12DeviceContext&,const gfx::CommandSlotRing&,pipeline::EnhanceGraphDesc,const std::atomic<bool>& stop);
    bool pending() const { return future_.valid(); }
    std::unique_ptr<Result> takeReady();
    void finish();
    ~CaptureGraphPreparation(){finish();}
private:
    std::atomic<bool> cancelled_{false};
    std::future<std::unique_ptr<Result>> future_;
};
}

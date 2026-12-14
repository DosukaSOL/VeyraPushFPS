#pragma once
#include <algorithm>
#include <cstdint>

namespace veyra::engine {
// Cost samples for one High + one Medium inference stay separate from full High.
// Retrying every pair while over budget makes the display alternate between tiers.
struct VfgTierBudget {
    int64_t until=0;
    unsigned misses=0,shift=0,clean=0;
    double mixedMs=0,nominal=0;
    void reset(){*this={};}
    bool cooling(int64_t now,double intervalMs){
        if(nominal>0&&intervalMs>nominal*1.15)reset();
        return now<until;
    }
    void observeFull(int64_t now,double intervalMs,bool fits){
        if(now<until)return;
        if(fits){
            misses=0;
            if(++clean>=30){shift=0;clean=0;}
            return;
        }
        clean=0;
        if(++misses<3)return;
        misses=0;
        nominal=intervalMs;
        until=now+(int64_t{80000000}<<shift);
        shift=std::min(2u,shift+1);
    }
    bool fits(double highMs,double base,double elapsed,double queue,double blit,
              double firstDue,double lastDue,double interval,double grace,double factor) const{
        if(highMs<=0)return false;
        const double mixed=mixedMs>0?mixedMs:highMs*.675; // half a group High, Medium starts at 35% of High
        const double first=mixedMs>0?std::max(mixedMs-highMs*.5,highMs*.175):highMs*.175;
        const double left=queue+base-std::clamp(elapsed,0.0,base)+std::max(0.0,blit);
        return left+first<=firstDue+grace&&left+mixed<=lastDue+grace&&base+mixed+blit<=interval*factor;
    }
};
}

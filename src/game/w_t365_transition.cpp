// Scene transition milestones.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include <bit>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::load;
using ::ga2::store;
using ::ga2::gptr;

// The thresholds in the instruction stream are truncated single precision values.
constexpr float tenth365=std::bit_cast<float>(0x3dccccccu);
constexpr float third365=std::bit_cast<float>(0x3e999999u);
float ratio365(int32_t numerator,int32_t denominator)
{
    return ::ga2::fdivS(static_cast<float>(numerator),static_cast<float>(denominator));
}
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x17ab28, eigou-1 0x17e890, eigou-2 0x17b648; cluster C01923
// Advance the two post effect milestones as their respective timers elapse.
void C01923(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    const uint32_t s=self.addr;
    constexpr uint32_t total=0x200, elapsed=GA2_DISC_IS(EIGOU_1)?0x208u:0x204u;
    constexpr uint32_t remaining=GA2_DISC_IS(EIGOU_1)?0x218u:0x20cu;
    constexpr uint32_t timer=GA2_DISC_IS(EIGOU_1)?0x21cu:0x210u;
    constexpr uint32_t first=GA2_DISC_IS(EIGOU_1)?0x2c4u:0x2b4u;
    constexpr uint32_t second=first+4;
    constexpr uint32_t type=GA2_DISC_IS(EIGOU_1)?0x354u:0x334u;
    constexpr uint32_t busy=GA2_DISC_IS(EIGOU_1)?0xb74u:0xa74u;
    const auto word=[&](uint32_t off) { return load<int32_t>(s+off); };
    const auto set=[&](uint32_t off,int32_t v) { store<int32_t>(s+off,v); };
    const auto available=[&](uint32_t off) {
        const int32_t slot=word(0x16c);
        return slot==0 || slot==(GA2_DISC_IS(EIGOU_1)?60:50) || word(type)!=6 || (off==first && word(busy)==0);
    };
    const auto claim=[&](uint32_t value) { C01941(self,value); };
    const float progress=ratio365(word(elapsed),word(total));
    if(progress>0.5f) set(first,0);
    const int32_t phase=word(first);
    if(phase==0) {
        if(progress<=tenth365) set(first,2);
        else if(progress<=third365) set(first,1);
        else if(progress<=0.5f) {
            if(ratio365(word(timer),word(remaining))<third365) set(first,1);
            else if(available(first)) {
                claim(2);
                set(first,word(first)+1);
            }
        }
    } else if(phase==1) {
        if(progress<=tenth365) set(first,2);
        else if(progress<=third365 && available(first)) {
            claim(3);
            set(first,word(first)+1);
        }
    } else if(phase==2 && progress<=tenth365) {
        if(available(first)) claim(4);
        set(first,3);
    }

    const float left=ratio365(word(timer),word(remaining));
    if(left>0.5f) set(second,0);
    const int32_t next=word(second);
    if(next==0) {
        if(left>0.5f) return;
        if(left<third365) { set(second,1); return; }
        if(!available(second)) return;
        claim(7);
    } else if(next==1) {
        if(left>third365) return;
        if(available(second)) claim(8);
    } else if(next==2) {
        if(left>tenth365) return;
        if(available(second)) claim(9);
    } else return;

    set(second,word(second)+1);
    if(word(timer)==0) {
        claim(10);
        set(second,word(second)+1);
    }
}
#endif
GA2_END_DISC_NS

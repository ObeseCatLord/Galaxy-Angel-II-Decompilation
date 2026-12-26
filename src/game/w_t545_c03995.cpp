#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t104.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;

namespace {
constexpr uint32_t kSelectors[]{0x2cdb58u,0x2ea188u,0x2cf678u,0x2f8288u,0x2eb238u};
}

// orig zettai 0x1fab30, mugen-1 0x2140e0, mugen-2 0x1fc5d8, eigou-1 0x220a58, eigou-2 0x214e40; cluster C03995
// Add the aligned sizes plus their 16-byte records for the mapped state selector and nine disc data selectors.
int32_t C03995()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kRa);

    uint32_t total=0u;
    const int32_t mapped=Game_MapStateWord4CToCode_C03985();
    const uint32_t initial=Game_AlignedResourceSize_C03983(static_cast<uint32_t>(mapped));
    if(initial!=0u) total=initial+0x10u;

    uint32_t cursor=kSelectors[GA2_DISC];
    for(uint32_t i=0;i<9u;++i) {
        const uint32_t selector=load<uint32_t>(cursor);
        cursor+=4u; // the original increments s1 in the jal delay slot
        const uint32_t size=Game_AlignedResourceSize_C03983(selector);
        if(size!=0u) total+=size+0x10u;
    }
    return static_cast<int32_t>(total);
}
#endif
GA2_END_DISC_NS

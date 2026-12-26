#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x1fb8b0u, kRecordField=0x3eu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x214e60u, kRecordField=0x4au;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x1fd358u, kRecordField=0x3eu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x2217d8u, kRecordField=0x7eu;
#else
constexpr uint32_t kEntry=0x215bc0u, kRecordField=0x4au;
#endif

// orig zettai 0x1fb8b0, mugen-1 0x214e60, mugen-2 0x1fd358, eigou-1 0x2217d8, eigou-2 0x215bc0; cluster C04004
// Append selector 1, add its signed record adjustment, dispatch the eight selected records, and clear the active ring entry.
void C04004(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);

    const uint32_t ring=load<uint32_t>(self.addr+4u);
    const uint32_t aligned=Game_AlignedResourceSize_C03983(1u);
    Axl_AddListedRingNode_C04528(gptr<void>(ring),1u,aligned);
    const uint32_t record=load<uint32_t>(ring+0x20u)+0x20u;
    C03981(1u,gptr<void>(record));
    const int32_t adjust=static_cast<int16_t>(load<uint16_t>(record+kRecordField));
    store<uint32_t>(self.addr+0x10u,load<uint32_t>(self.addr+0x10u)+static_cast<uint32_t>(adjust));
    constexpr uint32_t selectors[]={5u,11u,10u,6u,7u,8u,9u,4u};
    for(const uint32_t selector:selectors) C04037(self,selector);
    Common_ClearActiveEntry(gptr<void>(ring));
}
GA2_END_DISC_NS
#endif

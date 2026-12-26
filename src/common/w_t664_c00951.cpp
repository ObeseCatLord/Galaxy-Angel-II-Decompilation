#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t14.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x134fa0, mugen-1 0x1359f8, mugen-2 0x135738, eigou-1 0x135b58, eigou-2 0x135ad0; cluster C00951
int32_t Common_PollMemoryCard_C00951()
{
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x10u,w114::kS0);
    w114::save(frame,0x18u,w114::kS1);
    w114::save(frame,0x20u,w114::kRa);
    constexpr uint32_t state=kData_State_2bca88, phase=state+0x38u;
    const uint32_t entry=load<uint32_t>(state);
    if(entry==4u && load<uint32_t>(phase)==1u) {
        store<uint32_t>(phase,0u);
        (void)Common_ResetSettingsState();
    } else if(entry==0x22u) {
        const uint32_t action=load<uint32_t>(phase);
        if(action==1u) {
            store<uint32_t>(phase,0u);
            Common_ResetRecordTables_C00950();
        } else if(action==2u) {
            store<uint32_t>(phase,0u);
            store<uint32_t>(kData_State_2bca84,1u);
            store<uint32_t>(state,0u);
        }
    }
    const uint32_t sp=frame.addr();
    const int32_t ready=Sce_TakePendingResult_C05352(1u,sp,sp+4u);
    if(ready==-1)
        Game_StepMemoryCard_C00953();
    else if(ready==1)
        C00954(static_cast<uint64_t>(load<int32_t>(sp)),load<int32_t>(sp+4u));
    const uint32_t current=load<uint32_t>(state);
    if(current<80u) {
        const uint32_t counter=kData_Words_2bcb60+4u*current;
        store<uint32_t>(counter,load<uint32_t>(counter)+1u);
    }
    return load<int32_t>(kData_State_2bca84);
}
GA2_END_DISC_NS

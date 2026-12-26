// Claim a post-effect scene record using its indexed byte and table word.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

// orig eigou-1 0x1c9190; cluster C02933
uint64_t C02933(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,31u);
    const uint32_t owner=load<uint32_t>(0x2f7070u);
    const int32_t index=Common_GetIndexedByte2B(self,0u);
    const uint32_t value=Common_GetTableWord(gptr<uint32_t>(self.addr),0);
    Game_ClaimPostEffectSceneRecord_C01722(gptr<void>(owner),index,value);
    return 1u;
}
GA2_END_DISC_NS
#endif

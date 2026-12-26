#include <optional>
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kRenderGlobal715=0x2d4810u, kEventGlobal715=0x2d4814u, kHandlesGlobal715=0x2b64c0u;
constexpr uint32_t kRenderSize715=0x84u, kEventSize715=0xf8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kRenderGlobal715=0x2f0e64u, kEventGlobal715=0x2f0e68u, kHandlesGlobal715=0x2d29c0u;
constexpr uint32_t kRenderSize715=0x88u, kEventSize715=0x100u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kRenderGlobal715=0x2d6310u, kEventGlobal715=0x2d6314u, kHandlesGlobal715=0x2b7fc0u;
constexpr uint32_t kRenderSize715=0x84u, kEventSize715=0xf8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kRenderGlobal715=0x2feff4u, kEventGlobal715=0x2feff8u, kHandlesGlobal715=0x2e0a40u;
constexpr uint32_t kRenderSize715=0x88u, kEventSize715=0x138u;
#else
constexpr uint32_t kRenderGlobal715=0x2f1f24u, kEventGlobal715=0x2f1f28u, kHandlesGlobal715=0x2d3a40u;
constexpr uint32_t kRenderSize715=0x88u, kEventSize715=0x100u;
#endif

uint32_t event715()
{
    uint32_t value=load<uint32_t>(kEventGlobal715);
    if(!value) {
        value=C00059(kEventSize715).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(value));
        store<uint32_t>(kEventGlobal715,value);
    }
    return value;
}
uint32_t handles715()
{
    uint32_t value=load<uint32_t>(kHandlesGlobal715);
    if(!value) {
        value=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(value));
        store<uint32_t>(kHandlesGlobal715,value);
    }
    return value;
}
uint32_t render715()
{
    uint32_t value=load<uint32_t>(kRenderGlobal715);
    if(!value) {
        value=C00059(kRenderSize715).addr;
        Game_InitObject2D6308(gptr<void>(value));
        store<uint32_t>(kRenderGlobal715,value);
    }
    return value;
}
}

// orig zettai 0x1f9c90, mugen-1 0x213240, mugen-2 0x1fb738, eigou-1 0x21fbb8, eigou-2 0x213fa0; cluster C03982
// Dispatch event-mode selectors to their native handlers, preserving the optional skip and immediate arguments.
void C03982(uint32_t selector,gptr<void> self,uint64_t skip,int64_t immediate)
{
    std::optional<::ga2::GuestFrame> frame(std::in_place,0x30u);
    w114::save(*frame,0x00u,w114::kS0);
    w114::save(*frame,0x08u,w114::kS1);
    w114::save(*frame,0x10u,w114::kS2);
    w114::save(*frame,0x18u,w114::kS3);
    w114::save(*frame,0x20u,w114::kRa);

    switch(selector) {
    case 1u:
        frame.reset();
        C03978(self,skip,immediate);
        return;
    case 2u:
        frame.reset();
        C03980(self,skip,immediate);
        return;
    case 3u:
    case 13u:
        if(skip==0u) { frame.reset(); Game_RequestEventModeResource_C03976(gptr<const int16_t>(self.addr)); }
        return;
    case 4u:
        if(skip==0u) { const auto target=render715(); frame.reset(); (void)C03946(gptr<void>(target),gptr<const int32_t>(self.addr)); }
        return;
    case 5u:
        if(skip==0u) {
            const uint32_t resource=Game_GetWord8_C03725(gptr<void>(event715()));
            frame.reset();
            (void)C04497(gptr<void>(resource),self);
        }
        return;
    case 6u:
        if(skip==0u) {
            const uint32_t resource=Game_GetWord8_C03725(gptr<void>(event715()));
            frame.reset();
            (void)C04498(gptr<void>(resource),self);
        }
        return;
    case 7u:
        if(skip==0u) {
            const uint32_t event=event715();
            const uint32_t handle=Game_GetTableWord14(gptr<void>(event),3u);
            const uint32_t object=HandleTable_GetValue(gptr<void>(handles715()),handle);
            frame.reset();
            C04131(gptr<void>(object),gptr<const int32_t>(self.addr));
        }
        return;
    case 8u:
        if(skip==0u) {
            const uint32_t event=event715();
            const uint32_t handle=Game_GetTableWord14(gptr<void>(event),4u);
            const uint32_t object=HandleTable_GetValue(gptr<void>(handles715()),handle);
            frame.reset();
            Game_SetSoundChannels_C03547(gptr<void>(object),self);
        }
        return;
    case 9u:
    case 10u:
    case 12u: {
        const uint32_t event=event715();
        const uint32_t handles=handles715();
        const uint32_t index=selector==9u?2u:selector==10u?0u:5u;
        const uint32_t object=HandleTable_GetValue(gptr<void>(handles),Game_GetTableWord14(gptr<void>(event),index));
        frame.reset();
        if(selector==9u) Game_RunSlotEffectCommands_C03495(gptr<void>(object),self);
        else if(selector==10u) C03378(gptr<void>(object),self);
        else C03568(gptr<void>(object),self);
        return;
    }
    case 11u: {
        const auto target=event715();
        frame.reset();
        ShortC3_C03731(gptr<void>(target),gptr<const void>(self.addr));
        return;
    }
    default:
        return;
    }
}

GA2_END_DISC_NS
#endif

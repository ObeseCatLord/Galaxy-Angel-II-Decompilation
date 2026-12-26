#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kHandles = 0x2b64c0u, kInterface = 0x2d481cu, kInterfaceBytes = 0x48u;
constexpr uint32_t kRoot = 0x2b6640u, kCompareA = 0x2b6610u, kCompareB = 0x2b6614u;
constexpr uint32_t kText = 0x2b6590u, kFormat = 0x2e5d28u, kTextA = 0x2e5d40u, kTextB = 0x2e5d48u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kHandles = 0x2d29c0u, kInterface = 0x2f0e60u, kInterfaceBytes = 0x48u;
constexpr uint32_t kRoot = 0x2d2b40u, kCompareA = 0x2d2b10u, kCompareB = 0x2d2b14u;
constexpr uint32_t kText = 0x2d2a90u, kFormat = 0x303470u, kTextA = 0x303488u, kTextB = 0x303490u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kHandles = 0x2b7fc0u, kInterface = 0x2d631cu, kInterfaceBytes = 0x48u;
constexpr uint32_t kRoot = 0x2b8140u, kCompareA = 0x2b8170u, kCompareB = 0x2b8174u;
constexpr uint32_t kText = 0x2b8090u, kFormat = 0x2e79c8u, kTextA = 0x2e79e0u, kTextB = 0x2e79e8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kHandles = 0x2e0a40u, kInterface = 0x2feff0u, kInterfaceBytes = 0x4cu;
constexpr uint32_t kRoot = 0x2e0bc0u, kCompareA = 0x2e0b90u, kCompareB = 0x2e0b94u;
constexpr uint32_t kText = 0x2e0b10u, kFormat = 0x311cb0u, kTextA = 0x311cc8u, kTextB = 0x311cd0u;
#else
constexpr uint32_t kHandles = 0x2d3a40u, kInterface = 0x2f1f20u, kInterfaceBytes = 0x48u;
constexpr uint32_t kRoot = 0x2d3bc0u, kCompareA = 0x2d3b90u, kCompareB = 0x2d3b94u;
constexpr uint32_t kText = 0x2d3b10u, kFormat = 0x3048f0u, kTextA = 0x304908u, kTextB = 0x304910u;
#endif

uint64_t signWord(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x1f6760, mugen-1 0x20fc50, mugen-2 0x1f8218, eigou-1 0x21c278, eigou-2 0x2109b0; cluster C03935
// Update the selected interface group, rambling objects, child list, event CG pair and bounded timer using delta.
void Game_UpdateRamblingScene_C03935(gptr<void> self, float delta)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x38u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    struct RestoreF20
    {
        float saved;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20] = saved; }
    } restore{::ga2::g_env.ctx->f[20]};
    ::ga2::g_env.ctx->f[20] = delta;

    uint32_t handles = field<uint32_t>(gptr<void>(kHandles), 0);
    if (handles == 0u)
    {
        handles = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        field<uint32_t>(gptr<void>(kHandles), 0) = handles;
    }
    uint32_t interface = field<uint32_t>(gptr<void>(kInterface), 0);
    if (interface == 0u)
    {
        interface = C00059(kInterfaceBytes).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(interface));
        field<uint32_t>(gptr<void>(kInterface), 0) = interface;
    }
    const uint32_t selectedHandle = Game_GetTableWord4OrDefault(gptr<void>(interface), 6u);
    const uint32_t selected = HandleTable_GetValue(gptr<void>(handles), selectedHandle);

    if (selected != 0u)
    {
        const int32_t count = field<int32_t>(self, 0x68u);
        uint32_t at = self.addr + 0x28u;
        for (int32_t i = 0; i < count; ++i, at += 4u)
        {
            handles = field<uint32_t>(gptr<void>(kHandles), 0);
            if (handles == 0u)
            {
                handles = C00059(0x144cu).addr;
                Common_InitRaHandleTables_C00077(gptr<void>(handles));
                field<uint32_t>(gptr<void>(kHandles), 0) = handles;
            }
            const uint32_t node = HandleTable_GetValue(gptr<void>(handles), field<uint32_t>(gptr<void>(at), 0));
            if (node != 0u)
            {
                const uint32_t key = field<uint32_t>(gptr<void>(node), 0x74u);
                const uint64_t side = signWord(static_cast<uint32_t>(Game_GetWord_C04122(gptr<void>(node))));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                Game_SetGroupReferencePair_C06781(gptr<void>(selected), key, side);
#else
                Game_SetGroupReferencePair_C01495(gptr<void>(selected), key, side);
#endif
            }
        }
    }

    const uint32_t owner = field<uint32_t>(self, 0x10u);
    Game_UpdateRamblingEntries_C03922(gptr<void>(owner), delta);
    ReturnImmediately_C03960();
    const uint32_t root = field<uint32_t>(gptr<void>(kRoot), 0);
    const uint32_t children = field<uint32_t>(gptr<void>(root), 0x0cu);
    Common_EndChildren_C00462(gptr<void>(children), -1, delta);

    if (field<uint32_t>(gptr<void>(kCompareA), 0) == field<uint32_t>(gptr<void>(kCompareB), 0))
    {
        const uint32_t child = field<uint32_t>(gptr<void>(children), 0);
        const uint32_t formatArg = Game_GetWord_C03876(gptr<void>(child)) == 0 ? kTextB : kTextA;
        Common_AppendFormattedText_C00291(gptr<void>(kText), gptr<const char>(kFormat),
                                          formatArg, 0u, 0u, 0u, 0u, 0u,
                                          delta, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    Game_LayoutEventCgPair_C03938(self);
    Game_AdvanceBoundedFloat_C04181(gptr<void>(field<uint32_t>(self, 0x18u)), delta);
}
GA2_END_DISC_NS
#endif

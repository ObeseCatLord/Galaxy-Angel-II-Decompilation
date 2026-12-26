#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kFrameworkSlot2783[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};

struct SavedF20_2783
{
    uint32_t sp;
    float value;
    SavedF20_2783(const ::ga2::GuestFrame &frame, uint32_t offset)
        : sp(frame.addr() + offset), value(::ga2::g_env.ctx->f[20])
    {
        store<float>(sp, value);
    }
    ~SavedF20_2783()
    {
        ::ga2::g_env.ctx->f[20] = load<float>(sp);
    }
};

uint32_t ensureFramework2783()
{
    uint32_t framework = load<uint32_t>(kFrameworkSlot2783[GA2_DISC]);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlot2783[GA2_DISC], framework);
    }
    return framework;
}
}

// orig zettai 0x1bbaf8, mugen-1 0x1bdc38, mugen-2 0x1bd598, eigou-1 0x1c3760, eigou-2 0x1be7d0; cluster C02783
// Seek when a child handles the stream key; otherwise start or advance the fallback timer.
int32_t Game_SeekStreamIfListKeyAndAdvance_C02783(gptr<uint32_t> stream, gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, 16u); w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u); w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 31u);
    SavedF20_2783 savedF20(frame, 0x28u);
    ::ga2::g_env.ctx->f[20] = dt;

    const uint32_t framework = ensureFramework2783();
    const gptr<void> children = Common_ElementAddr50(gptr<void>(framework), 0);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const int32_t handled = children.addr != 0u ? Common_AnyChildVfn10_C00347(children, 0x800u) : 0;
#else
    const int32_t handled = children.addr != 0u ? Common_DispatchKeyToObjects_C00361(children, 0x26) : 0;
#endif
    if (handled != 0)
    {
        store<uint32_t>(self.addr + 8u, 0u);
        store<uint32_t>(self.addr + 0xcu, 0u);
        const uint32_t offset = Common_GetTableWord(stream, 1);
        Common_SeekStream(stream, static_cast<int32_t>(offset));
        return 0;
    }

    if (load<uint32_t>(self.addr + 0xcu) == 0u)
    {
        const float initial = Common_GetTableFloat(stream, 0);
        store<uint32_t>(self.addr + 0xcu, 1u);
        store<float>(self.addr + 8u, initial);
        Common_SetStreamWord10(stream, 0u);
        return 1;
    }

    const float remaining = load<float>(self.addr + 8u) - dt;
    store<float>(self.addr + 8u, remaining); // the original's swc1 delay slot executes before bc1f.
    if (!(0.0f < remaining))
    {
        store<uint32_t>(self.addr + 0xcu, 0u);
        store<float>(self.addr + 8u, 0.0f);
        return 0;
    }

    Common_SetStreamWord10(stream, 0u);
    return 1;
}
GA2_END_DISC_NS

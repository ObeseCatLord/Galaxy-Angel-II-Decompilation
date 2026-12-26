#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t200.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
}

// orig zettai 0x001907b0, mugen-2 0x00192250; cluster C06948
// Advance the probe segment, process a hit, or advance and expire its miss timer.
void C06948(float dt, gptr<void> object)
{
    ::ga2::GuestFrame frame(0xE0u);
    w114::save(frame, 0xA0u, 16u);
    w114::save(frame, 0xA8u, 17u);
    w114::save(frame, 0xB0u, 18u);
    w114::save(frame, 0xB8u, 19u);
    w114::save(frame, 0xC0u, 20u);
    w114::save(frame, 0xC8u, 31u);
    const uint32_t sp = frame.addr();
    store<float>(sp + 0xD0u, ::ga2::g_env.ctx->f[20]);
    store<float>(sp + 0xD8u, ::ga2::g_env.ctx->f[21]);
    ::ga2::g_env.ctx->f[20] = dt;

    const uint32_t s = object.addr;
    const uint32_t state = s + 0x60u;
    store<uint32_t>(s + 0x68u, load<uint32_t>(s + 0x74u));
    store<uint32_t>(s + 0x6Cu, load<uint32_t>(s + 0x78u));
    store<uint32_t>(s + 0x70u, load<uint32_t>(s + 0x7Cu));
    const float dx = load<float>(state + 0x20u) * dt;
    const float dy = load<float>(state + 0x24u) * dt;
    const float dz = load<float>(state + 0x28u) * dt;
    store<float>(s + 0x74u, load<float>(s + 0x74u) + dx);
    store<float>(s + 0x78u, load<float>(s + 0x78u) + dy);
    store<float>(s + 0x7Cu, load<float>(s + 0x7Cu) + dz);
    store<float>(sp, dx);
    store<float>(sp + 4u, dy);
    store<float>(sp + 8u, dz);

    const uint32_t result = Game_GetSlotResult(gptr<void>(load<uint32_t>(s + 0x90u)));
    // The branch tests the return, then reloads the record pointer in its delay slot.
    const uint32_t params = load<uint32_t>(s + 0x64u) + (result != 0u ? 0x24u : 8u);

    store<float>(sp + 0x10u, load<float>(s + 0x68u));
    store<float>(sp + 0x14u, load<float>(s + 0x6Cu));
    store<float>(sp + 0x18u, load<float>(s + 0x70u));
    store<float>(sp + 0x1Cu, 1.0f);
    store<float>(sp + 0x20u, load<float>(s + 0x74u));
    store<float>(sp + 0x24u, load<float>(s + 0x78u));
    store<float>(sp + 0x28u, load<float>(s + 0x7Cu));
    store<float>(sp + 0x2Cu, 1.0f);
    store<uint32_t>(sp + 0x30u, load<uint32_t>(params));
    store<uint32_t>(sp + 0x34u, load<uint32_t>(load<uint32_t>(s + 0x90u) + 0x168u));
    store<uint32_t>(sp + 0x38u, 0u);
    store<uint32_t>(sp + 0x3Cu, 0x40E245A1u);
    ::ga2::g_env.ctx->f[21] = 1.0f;
    store<uint32_t>(sp + 0x40u, 0u);
    store<uint32_t>(sp + 0x44u, 0u);
    store<uint32_t>(sp + 0x48u, 0u);
    store<uint32_t>(sp + 0x4Cu, 0u);

    const uint32_t hit = Game_FindSlotHitByProbe_C06806(
        gptr<void>(load<uint32_t>(kData_GamePtr_2cca6c)), gptr<void>(sp + 0x10u));
    if (hit == 0u) {
        const float timer = load<float>(s + 0x8Cu) + load<float>(params + 0xCu) * dt;
        store<float>(s + 0x8Cu, timer);
        if (load<float>(params + 0x10u) <= timer)
            Common_QueueTreeOfWord30_C00090(object);
    } else {
        store<uint32_t>(sp + 0x70u, load<uint32_t>(hit + 0x168u));
        store<uint32_t>(sp + 0x74u, load<uint32_t>(sp + 0x30u));
        store<uint32_t>(sp + 0x78u, load<uint32_t>(sp + 0x34u));
        store<uint32_t>(sp + 0x80u, 0u);
        Game_StepUnitEntry_C06808(gptr<void>(load<uint32_t>(kData_GamePtr_2cca6c)),
                                  gptr<int32_t>(sp + 0x70u));
        if (result == 0u) {
            store<float>(sp + 0x90u, load<float>(s + 0x68u));
            store<float>(sp + 0x94u, load<float>(s + 0x6Cu));
            store<float>(sp + 0x98u, 1.0f);
            (void)Game_CreateModelAtQuad_C07006(gptr<void>(sp + 0x90u));
        }
        Common_QueueTreeOfWord30_C00090(object);
    }
    ::ga2::g_env.ctx->f[21] = load<float>(sp + 0xD8u);
    ::ga2::g_env.ctx->f[20] = load<float>(sp + 0xD0u);
}
#endif
GA2_END_DISC_NS

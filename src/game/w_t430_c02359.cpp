#include "ga2gen.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/field.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig mugen-1 0x19de90, eigou-1 0x1a3330, eigou-2 0x19ea18; cluster C02359
// Advances the model-colour position, searches for a slot hit, transfers on a hit, or advances its fallback timer.
void C02359(gptr<void> task, float dt)
{
    ::ga2::GuestFrame frame(0xF0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0xB0u, w114::kS0);
    w114::save(frame, 0xB8u, w114::kS1);
    w114::save(frame, 0xC0u, w114::kS2);
    w114::save(frame, 0xC8u, w114::kS3);
    w114::save(frame, 0xD0u, w114::kS4);
    w114::save(frame, 0xD8u, w114::kRa);
    store<float>(sp + 0xE0u, ::ga2::g_env.ctx->f[20]);
    store<float>(sp + 0xE8u, ::ga2::g_env.ctx->f[21]);
    struct Restore {
        uint32_t sp;
        ~Restore() {
            auto *ctx = ::ga2::g_env.ctx;
            for (unsigned i = 0; i < 5; ++i)
                ::ga2::abi::setScalarReg(ctx->r[16+i], load<uint64_t>(sp + 0xb0 + 8*i));
            ::ga2::abi::setScalarReg(ctx->r[31], load<uint64_t>(sp + 0xd8));
            ctx->f[20] = load<float>(sp + 0xe0);
            ctx->f[21] = load<float>(sp + 0xe8);
        }
    } restore{sp};
    auto live = [](unsigned reg, uint32_t value) {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    ::ga2::g_env.ctx->f[20] = dt;
    const uint32_t self = task.addr;
    const uint32_t motion = self + 0x60u;

    const float oldX = load<float>(motion + 0x14u);
    const float oldY = load<float>(motion + 0x18u);
    const float oldZ = load<float>(motion + 0x1Cu);
    const float dx = load<float>(motion + 0x20u) * dt;
    const float dy = load<float>(motion + 0x24u) * dt;
    const float dz = load<float>(motion + 0x28u) * dt;
    store<float>(motion + 0x08u, oldX);
    store<float>(motion + 0x0Cu, oldY);
    store<float>(motion + 0x10u, oldZ);
    store<float>(motion + 0x14u, oldX + dx);
    store<float>(motion + 0x18u, oldY + dy);
    store<float>(motion + 0x1Cu, oldZ + dz);

    store<float>(sp, dx);
    store<float>(sp + 4, dy);
    store<float>(sp + 8, dz);
    live(16, motion);
    live(18, self);
    const uint32_t holderSlot = load<uint32_t>(self + 0x90u);
    const uint32_t selected = Game_GetSlotResult(gptr<void>(holderSlot));
    const uint32_t slotRecord = load<uint32_t>(self + 0x64u);
    constexpr uint32_t alternate = GA2_DISC_IS(EIGOU_1) ? 0x2cu : 0x28u;
    const uint32_t slot = slotRecord + (selected ? alternate : 0x0cu);
    live(17, slot);
    live(19, kData_Holder_t64);
    live(20, selected ? 1u : 0u);
    ::ga2::g_env.ctx->f[21] = 1.f;

    // Probe layout is the stack object at entry sp + 0x10, with the same field stores as the listing.
    store<float>(sp + 0x10u, load<float>(motion + 0x08u));
    store<float>(sp + 0x14u, load<float>(motion + 0x0Cu));
    store<float>(sp + 0x18u, load<float>(motion + 0x10u));
    store<float>(sp + 0x1Cu, 1.0f);
    store<float>(sp + 0x20u, load<float>(motion + 0x14u));
    store<float>(sp + 0x24u, load<float>(motion + 0x18u));
    store<float>(sp + 0x28u, load<float>(motion + 0x1Cu));
    store<float>(sp + 0x2Cu, 1.0f);
    store<uint32_t>(sp + 0x30u, load<uint32_t>(slot));
    const uint32_t owner = load<uint32_t>(self + 0x90u);
    store<uint32_t>(sp + 0x34u, load<uint32_t>(owner + 0x168u));
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x38u, load<uint32_t>(slot + 0x1Cu));
#else
    store<uint32_t>(sp + 0x38u, 0u);
#endif
    store<float>(sp + 0x3Cu, ::ga2::floatFromBits(0x4007C360u));
    store<uint32_t>(sp + 0x40u, 0u);
    store<uint32_t>(sp + 0x44u, 0u);
    store<uint32_t>(sp + 0x48u, 1u);
    store<uint32_t>(sp + 0x4Cu, 0u);
    store<uint32_t>(sp + 0x50u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x54u, 0u);
#endif

    const uint32_t hit = Game_FindSlotHitByProbe_C01652(gptr<void>(load<uint32_t>(kData_Holder_t64)), gptr<void>(sp + 0x10u));
    if (hit == 0u)
    {
        const float timer = load<float>(self + 0x8Cu) + load<float>(slot + 0x0Cu) * dt;
        store<float>(self + 0x8Cu, timer);
        if (load<float>(slot + 0x10u) <= timer)
            Common_QueueTreeOfWord30_C00090(task);
        return;
    }

    store<uint32_t>(sp + 0x80u, load<uint32_t>(hit + 0x168u));
    store<uint32_t>(sp + 0x84u, load<uint32_t>(sp + 0x30u));
    store<uint32_t>(sp + 0x88u, load<uint32_t>(sp + 0x34u));
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x8Cu, load<uint32_t>(sp + 0x38u));
#endif
    store<uint32_t>(sp + 0x90u, 0u);
    Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Holder_t64)), gptr<void>(sp + 0x80u));

    if (selected == 0u)
    {
        store<float>(sp + 0xA0u, load<float>(motion + 0x08u));
        store<float>(sp + 0xA4u, load<float>(motion + 0x0Cu));
        store<float>(sp + 0xA8u, load<float>(motion + 0x10u));
        store<float>(sp + 0xACu, 1.0f);
        (void)Game_CreateScaledVoiceEffect_C02441(gptr<float>(sp + 0xA0u));
    }
    Common_QueueTreeOfWord30_C00090(task);
}
GA2_END_DISC_NS
#endif

#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t71.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
void initModel7171(uint32_t model, uint32_t owner)
{
    const float scale = ::ga2::floatFromBits(0x3a83126eu);
    store<float>(model + 0x10u, scale);
    store<float>(model + 0x24u, scale);
    store<float>(model + 0x38u, scale);
    store<uint32_t>(model + 0x44u, 0u);
    store<float>(model + 0x40u, load<float>(owner + 0x180u) * scale);
    store<float>(model + 0x48u, load<float>(owner + 0x188u) * scale);
}

void transformModel7171(uint32_t model, uint32_t owner)
{
    // Load the model matrix into vf4-vf7 before writing any output rows, as
    // the listing does; the owner rows are the coefficients for each result.
    t35vu::multiplyRows(owner + 0x710u, model + 0x10u, model + 0x10u, 4u);
}

void copyPosition7171(uint32_t model, uint32_t owner)
{
    for (uint32_t i = 0; i != 3u; ++i)
        store<uint32_t>(model + 0x40u + i * 4u, load<uint32_t>(owner + 0x180u + i * 4u));
}

void updateModel7171(uint32_t model, float dt)
{
    EffectModelAnimUpdate(gptr<void>(model), dt);
    Common_UpdateObjectFrames(gptr<void>(model));
}

void createTableEffects7171(uint32_t data, int32_t begin, int32_t end)
{
    for (int32_t index = begin; index < end; ++index)
    {
        if (Game_GetTableWord174(gptr<void>(load<uint32_t>(kData_Holder_t71)), index) == 0u)
            continue;
        const uint32_t record = Game_GetTableWord174(gptr<void>(load<uint32_t>(kData_Holder_t71)), index);
        if (load<uint32_t>(record + 0x364u) == 0u)
            continue;
        const uint32_t target = Game_GetTableWord174(gptr<void>(load<uint32_t>(kData_Holder_t71)), index);
        store<uint32_t>(target + 0x1d0u, load<uint32_t>(target + 0x1ccu));
        const uint32_t owner = load<uint32_t>(data + 8u);
        (void)Game_CreateModelEffect_C02474(target, load<uint32_t>(owner + 0x168u));
    }
}
}

// orig zettai 0x1c83b8, mugen-2 0x1c9e58; cluster C07171
// Create and update the owner-linked model, then process its table effects.
void C07171(gptr<void> self, float dt)
{
    const bool queue = [&]() {
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    const auto *const entry = ::ga2::g_env.ctx;
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 31u);
    store<float>(sp + 0x28u, entry->f[20]);
    const auto restore = [&]() {
        auto *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16], load<uint64_t>(sp + 0x00u));
        ::ga2::abi::setScalarReg(ctx->r[17], load<uint64_t>(sp + 0x08u));
        ::ga2::abi::setScalarReg(ctx->r[18], load<uint64_t>(sp + 0x10u));
        ::ga2::abi::setScalarReg(ctx->r[19], load<uint64_t>(sp + 0x18u));
        ::ga2::abi::setScalarReg(ctx->r[31], load<uint64_t>(sp + 0x20u));
        ctx->f[20] = load<float>(sp + 0x28u);
    };

    const uint32_t s = self.addr;
    const uint32_t data = s + 0x60u;
    uint32_t owner = load<uint32_t>(data + 8u);
    if (load<uint32_t>(owner + 0x160u) != 0u)
        store<float>(data + 0x10u, load<float>(data + 0x10u) + dt);
    ::ga2::g_env.ctx->f[20] = dt;
    if (load<float>(data + 0x10u) <= 2.0f)
    {
        restore();
        return false;
    }

    uint32_t model = load<uint32_t>(data + 4u);
    if (model == 0u)
    {
        uint32_t holder = load<uint32_t>(kData_Holder_t71);
        const uint32_t descriptorTable = load<uint32_t>(holder + 0x5b4u);
        model = Common_CloneModel_C00641(gptr<void>(holder + 0x5c0u),
                                         gptr<void>(load<uint32_t>(descriptorTable + 0xa0u))).addr;
        store<uint32_t>(data + 4u, model); // sw in the bnez delay slot at 1c843c / 1c9edc
        owner = load<uint32_t>(data + 8u);
        if (load<uint32_t>(data + 0x18u) == 0u)
            initModel7171(model, owner);
        else
        {
            transformModel7171(model, owner);
            owner = load<uint32_t>(data + 8u);
            model = load<uint32_t>(data + 4u);
            copyPosition7171(model, owner);
        }
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(model + 4u)), 0.0f);
        model = load<uint32_t>(data + 4u);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(model + 4u)), 1u);
        owner = load<uint32_t>(data + 8u);
        Game_ClaimCurrentSceneRecord_C06848(gptr<void>(owner), 0x1cu);
        owner = load<uint32_t>(data + 8u);
        holder = load<uint32_t>(kData_Holder_t71);
        store<uint32_t>(owner + 0x1dcu,
                        load<uint32_t>(owner + 0x1dcu) - load<uint32_t>(holder + 0x56cu));
    }

    if (load<uint32_t>(data + 0x14u) == 0u)
    {
        Game_UpdateModelVoice_C06833(gptr<void>(0x32u),
                                     static_cast<uint64_t>(static_cast<int64_t>(
                                         static_cast<int32_t>(owner + 0x180u))));
        store<uint32_t>(data + 0x14u, 1u);
    }

    model = load<uint32_t>(data + 4u);
    t35vu::makeIdentity(model + 0x10u);
    const uint32_t active = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Holder_t71)));
    store<uint32_t>(data + 0x18u, active);
    owner = load<uint32_t>(data + 8u);
    if (active == 0u)
        initModel7171(model, owner);
    else
    {
        transformModel7171(model, owner);
        owner = load<uint32_t>(data + 8u);
        model = load<uint32_t>(data + 4u);
        copyPosition7171(model, owner);
    }
    updateModel7171(model, dt);

    if (2.0f <= load<float>(data + 0x10u) && load<uint32_t>(data + 0x0cu) == 0u)
    {
        if (load<uint32_t>(load<uint32_t>(kData_Holder_t71) + 0x54cu) == 0u)
        {
            createTableEffects7171(data, 1, 6);
            createTableEffects7171(data, 0x33, 0x39);
        }
        store<uint32_t>(data + 0x0cu, 1u);
    }

    model = load<uint32_t>(data + 4u);
    if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model + 4u))) != 0u)
    {
        restore();
        return false;
    }
    if (load<uint32_t>(data + 0x0cu) == 0u)
    {
        restore();
        return false;
    }
    owner = load<uint32_t>(data + 8u);
    if (load<uint32_t>(owner + 0x24cu) != 0u)
    {
        restore();
        return false;
    }
    store<uint32_t>(owner + 0x338u, 0u); // store before the tail jump
    restore();
    return true;
    }();
    if (queue) Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS

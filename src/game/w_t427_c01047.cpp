#include "ga2gen.h"
#include "common/w_t115_vcall.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_n6_b.h"

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

uint32_t panel427(uint32_t index)
{
    return load<uint32_t>(load<uint32_t>(kData_Ptr_Array_2bceac) + 8u + index * 4u);
}

uint32_t settings427()
{
    constexpr uint32_t scenes[]{0x2d3be8, 0x2f01e8, 0x2d56e8, 0x2fe2e8, 0x2f12a8};
    constexpr uint32_t offsets[]{0x8b3c, 0x9d85, 0x8b44, 0xae98, 0x9d89};
    uint32_t scene = load<uint32_t>(scenes[GA2_DISC]);
    if (!scene)
    {
        scene = C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(scenes[GA2_DISC], scene);
    }
    return load<uint32_t>(scene + 0x1c) + offsets[GA2_DISC];
}

void apply427(uint32_t self)
{
    const uint32_t dest = settings427();
    // LDL/LDR and SDL/SDR transfer an unaligned eight-byte block.
    const uint64_t block = load<uint64_t>(self + 0x2c);
    const uint8_t ninth = load<uint8_t>(self + 0x34);
#if !GA2_FAMILY_IS(A)
    const uint8_t tenth = load<uint8_t>(self + 0x35);
    const uint8_t eleventh = load<uint8_t>(self + 0x36);
#endif
    store<uint64_t>(dest, block);
    store<uint8_t>(dest + 8, ninth);
#if GA2_FAMILY_IS(A)
    Game_ApplyDirectSoundSettings_C06783(gptr<const uint8_t>(settings427()));
#else
    store<uint8_t>(dest + 9, tenth);
    store<uint8_t>(dest + 10, eleventh);
    Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings427()));
#endif
}

t115::Slot managerSlot427(uint32_t offset)
{
    const uint32_t manager = load<uint32_t>(load<uint32_t>(kData_ObjPtr_2b6640));
    return t115::slotIn(manager, load<uint32_t>(manager + 0x34) + offset);
}

t115::Slot panelSlot427(uint32_t panel)
{
    return t115::slotIn(panel, load<uint32_t>(panel + 0x18) + 0x18);
}

struct RestoreF20
{
    uint32_t address;
    ~RestoreF20()
    {
        t115::context()->f[20] = load<float>(address);
    }
};
} // namespace

// orig zettai 0x13e228, mugen-1 0x1401f0, mugen-2 0x13edd8, eigou-1 0x13fe00, eigou-2 0x141020; cluster C01047
// Activate slots, dispatch the selected panel action and interpolate the two panel positions.
void C01047(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30);
    t115::spill(frame, 8, 17);
    t115::spill(frame, 0x18, 19);
    t115::spillFloat(frame, 0x28, 20);
    RestoreF20 restore{frame.addr() + 0x28};
    t115::context()->f[20] = dt;
    t115::spill(frame, 0, 16);
    t115::spill(frame, 0x10, 18);
    t115::spill(frame, 0x20, 31);

    const uint32_t s = self.addr;
    uint32_t index = load<uint32_t>(s + 0x14);
    const uint32_t flags = load<uint32_t>(s + 8);
    const uint32_t action = load<uint32_t>(panel427(index) + 0xc);
    if (!(flags & 4u))
    {
        if (action)
        {
            Common_ActivateAllSlots(gptr<void>(load<uint32_t>(kData_SlotMgr_2b68e0)));
            const uint32_t updated = load<uint32_t>(s + 8) | 4u;
            store<uint32_t>(s + 0x28, 0u);
            index = load<uint32_t>(s + 0x14);
            store<uint32_t>(s + 8, updated);
        }
    }
    else
    {
        const float elapsed = load<float>(s + 0x28) + dt;
        store<float>(s + 0x28, elapsed);
        if (elapsed >= 0.5f)
        {
            if (!Common_AnyEntryActive_C00670(gptr<void>(load<uint32_t>(kData_SlotMgr_2b68e0))) &&
                (action == 1 || action == 2))
            {
                if (action == 2)
                    apply427(s);
                const auto query = managerSlot427(0x38);
                if (::ga2::call<uint64_t(gptr<void>, uint64_t)>(query.function, gptr<void>(query.self), 1u))
                {
                    const auto dispatch = managerSlot427(0x28);
                    ::ga2::call<void(gptr<void>, uint64_t)>(dispatch.function, gptr<void>(dispatch.self),
                                                            action - 1u);
                    return;
                }
            }
            index = load<uint32_t>(s + 0x14);
        }
    }

    const uint32_t panel = panel427(index);
    const uint32_t delta = load<uint32_t>(panel + 0x14);
    if (delta)
    {
        const auto leave = panelSlot427(panel);
        // The add wraps to a word before the signed remainder.
        const int32_t next = static_cast<int32_t>(index + delta + 2u) % 2;
        store<int32_t>(s + 0x14, next);
        ::ga2::call<void(gptr<void>, uint64_t)>(leave.function, gptr<void>(leave.self), 0u);
        const auto enter = panelSlot427(panel427(load<uint32_t>(s + 0x14)));
        ::ga2::call<void(gptr<void>, uint64_t)>(enter.function, gptr<void>(enter.self), 1u);
        const float target = static_cast<float>(load<int32_t>(s + 0x14)) * 640.f;
        const float start = load<float>(s + 0x18);
        store<uint32_t>(s + 0x24, 0u);
        store<float>(s + 0x20, start);
        store<float>(s + 0x1c, target);
    }
    const float timer = load<float>(s + 0x24);
    if (!(timer >= 0.f))
        return;
    const float progress = timer + dt;
    t115::context()->f[20] = 0.5f;
    store<float>(s + 0x24, progress);
    if (progress > 0.5f)
        store<float>(s + 0x24, 0.5f);
    const float sample = load<float>(s + 0x24);
    const float weight = Cg_SampleCurve(sample + sample, 6);
    const float target = load<float>(s + 0x1c);
    const float start = load<float>(s + 0x20);
    store<float>(s + 0x18, weight * target + (1.f - weight) * start);
    Game_CallPairSlot30_C01096(self);
    if (load<float>(s + 0x24) >= 0.5f)
        store<float>(s + 0x24, -1.f);
}
GA2_END_DISC_NS

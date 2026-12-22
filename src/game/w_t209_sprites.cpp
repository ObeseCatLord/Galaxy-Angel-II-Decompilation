// t209: two tasks that own a seven point display list in the CG manager (C02607, C02616) and the update of a model task
// with a one-shot sprite (C02495).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t209.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The owner's CG manager: C06823 on zettai and mugen-2, the word itself elsewhere.
    uint32_t manager209(uint32_t owner)
    {
#if GA2_FAMILY_IS(A)
        return Game_GetWord458(gptr<void>(owner));
#elif GA2_FAMILY_IS(B)
        return at<uint32_t>(owner + 0x460u);
#else
        return at<uint32_t>(owner + 0x500u);
#endif
    }

    // The task base (group 0x95) with +0x64 set; then the seven {x, y, colour} points built in the frame from the table,
    // the list kept at +0x60, shown and moved to (320, 240).
    uint32_t taskBase209(uint32_t object, uint32_t handler, uint32_t update)
    {
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x95u, handler, 0u);
        const uint32_t serial = at<uint32_t>(kData_Word_ObjSerial_t209);
        at<uint32_t>(object + 0x8u) = kData_Vtbl_Obj8_t209;
        at<uint32_t>(object + 0x24u) = kData_Vtbl_Obj24_t209;
        at<uint32_t>(object + 0x2cu) = kData_Vtbl_Obj2C_t209;
        at<uint32_t>(kData_Word_ObjSerial_t209) = serial + 1u;
        at<uint32_t>(object + 0x50u) = update;
        return object;
    }

    void showList209(uint32_t object, uint32_t frame, uint32_t table)
    {
        for (uint32_t i = 0; i < 7u; ++i)
        {
            const uint32_t x = at<uint32_t>(table + 8u * i);
            const uint32_t y = at<uint32_t>(table + 8u * i + 4u);
            at<uint32_t>(frame + 12u * i) = x;
            at<uint32_t>(frame + 12u * i + 4u) = y;
            at<uint32_t>(frame + 12u * i + 8u) = i < 2u ? 0x00806040u : 0x80806040u;
        }
        uint32_t manager = manager209(at<uint32_t>(kData_Ptr_Owner_t209));
        const uint32_t list = Common_InsertSortedDisplayList_C00548(gptr<void>(manager), 5, 7, gptr<const void>(frame),
                                                                    0x17a3u).addr;
        const uint32_t owner = at<uint32_t>(kData_Ptr_Owner_t209);
        at<uint32_t>(object + 0x60u) = list;
        manager = manager209(owner);
        (void)Cg_SetVisible(gptr<void>(manager), gptr<void>(at<uint32_t>(object + 0x60u)), 1);
        manager = manager209(at<uint32_t>(kData_Ptr_Owner_t209));
        (void)Cg_SetPosition(320.0f, 240.0f, gptr<void>(manager), gptr<void>(at<uint32_t>(object + 0x60u)));
    }
}

// orig zettai 0x001a46d8, mugen-1 0x001b1fa8, mugen-2 0x001a6178, eigou-1 0x001b7b20, eigou-2 0x001b2b40; cluster C02616
// The list task of the table that also keeps value at +0x80. Frame 0x90: the points at +0, s0..s4 +0x60..+0x80, ra +0x88.
gptr<void> Game_CreateListTask_C02616(uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x1a4468u, kUpdate = 0x1a4890u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x1b1df0u, kUpdate = 0x1b2150u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandler = 0x1a5f08u, kUpdate = 0x1a6330u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x1b78b8u, kUpdate = 0x1b7cc8u;
#else
    constexpr uint32_t kHandler = 0x1b2988u, kUpdate = 0x1b2ce8u;
#endif
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x70u, w114::kS2);
    w114::save(frame, 0x60u, w114::kS0);
    w114::save(frame, 0x68u, w114::kS1);
    w114::save(frame, 0x78u, w114::kS3);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x88u, w114::kRa);
    const uint32_t object = taskBase209(C00059(0x160u).addr, kHandler, kUpdate);
    at<uint32_t>(object + 0x80u) = value;
    at<uint32_t>(object + 0x64u) = 1u;
    showList209(object, frame.addr(), kData_Tbl_SpritePointsB_t209);
    return gptr<void>(object);
}

// orig zettai 0x001a4060, mugen-1 0x001b1970, mugen-2 0x001a5b00, eigou-1 0x001b7438, eigou-2 0x001b2508; cluster C02607
// The list task of the other table. Frame 0x90: the points at +0, s0..s3 +0x60..+0x78, ra +0x80.
gptr<void> Game_CreateListTask_C02607()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x1a3a98u, kUpdate = 0x1a4200u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x1b1560u, kUpdate = 0x1b1b08u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandler = 0x1a5538u, kUpdate = 0x1a5ca0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x1b7028u, kUpdate = 0x1b75d0u;
#else
    constexpr uint32_t kHandler = 0x1b20f8u, kUpdate = 0x1b26a0u;
#endif
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x60u, w114::kS0);
    w114::save(frame, 0x68u, w114::kS1);
    w114::save(frame, 0x70u, w114::kS2);
    w114::save(frame, 0x78u, w114::kS3);
    w114::save(frame, 0x80u, w114::kRa);
    const uint32_t object = taskBase209(C00059(0x160u).addr, kHandler, kUpdate);
    at<uint32_t>(object + 0x64u) = 1u;
    showList209(object, frame.addr(), kData_Tbl_SpritePointsA_t209);
    return gptr<void>(object);
}

// orig zettai 0x0019d978, mugen-1 0x001ab6e0, mugen-2 0x0019f418, eigou-1 0x001b0c80, eigou-2 0x001ac268; cluster C02495
// Per frame: the model of the task (+0x64) gets the identity matrix scaled on its diagonal by +0x6c and the position of
// the followed object (+0x68) at +0x180 (+0x190 on mugen-1 and eigou); its animation advances by dt. Once the elapsed
// time at +0x70 has reached 2 a sprite of slot 2 appears there (+0x74 marks it). dt is added to the time; when bit 0 of
// the model's animation word is clear the task queues itself for removal. Frame 0x20: s0, s1, ra +0x10, f20 +0x18.
void Game_UpdateModelTask_C02495(gptr<void> self, float dt)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPlace = 0x180u;
#else
    constexpr uint32_t kPlace = 0x190u;
#endif
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        ::ga2::store<uint32_t>(frame.addr() + 0x18u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t slots = self.addr + 0x60u;
        {
            namespace vu = ::ga2::vu0;
            const uint32_t matrix = at<uint32_t>(slots + 4u) + 0x10u;
            const vu::Vec vf0 = vu::reg(0);
            vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
            vf4 = vu::add<vu::W>(vf4, vf4, vf0);
            const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
            const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
            const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
            vu::sqc2(matrix + 0x30u, vf4);
            vu::sqc2(matrix + 0x20u, vf5);
            vu::sqc2(matrix + 0x10u, vf6);
            vu::sqc2(matrix, vf7);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::set(6, vf6);
            vu::set(7, vf7);
        }
        const uint32_t model = at<uint32_t>(slots + 4u);
        const float x = at<float>(model + 0x10u) * at<float>(slots + 0xcu);
        const float y = at<float>(model + 0x24u);
        const float z = at<float>(model + 0x38u);
        const uint32_t place = at<uint32_t>(slots + 8u) + kPlace;
        at<float>(model + 0x10u) = x;
        const float scaledY = y * at<float>(slots + 0xcu);
        at<float>(model + 0x24u) = scaledY;
        const float scaledZ = z * at<float>(slots + 0xcu);
        at<float>(model + 0x38u) = scaledZ;
        at<uint32_t>(model + 0x40u) = at<uint32_t>(place);
        at<uint32_t>(model + 0x44u) = at<uint32_t>(place + 4u);
        at<uint32_t>(model + 0x48u) = at<uint32_t>(place + 8u);
        EffectModelAnimUpdate(gptr<void>(model), dt);
        Common_UpdateObjectFrames(gptr<void>(at<uint32_t>(slots + 4u)));
        const uint32_t shown = at<uint32_t>(slots + 0x14u);
        float time = at<float>(slots + 0x10u);
        if (shown == 0u && 2.0f <= time)
        {
            const uint32_t followed = at<uint32_t>(slots + 8u);
            const uint32_t at3 = followed + kPlace;
            (void)Game_NewSlotSprite_C02970(2u, followed, at<float>(at3), at<float>(at3 + 4u), at<float>(at3 + 8u));
            at<uint32_t>(slots + 0x14u) = 1u;
            time = at<float>(slots + 0x10u);
        }
        const float next = time + dt;
        const uint32_t clump = at<uint32_t>(at<uint32_t>(slots + 4u) + 4u);
        at<float>(slots + 0x10u) = next;
        if (Axl_GetBit0OfWord0(gptr<void>(clump)) != 0u)
            return;
    }
    // the tail call, after the epilogue
    Common_QueueTreeOfWord30_C00090(self);
}
GA2_END_DISC_NS

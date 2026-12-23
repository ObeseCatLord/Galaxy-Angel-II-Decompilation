// Wave t123, game (zettai, mugen-2): C06915, the per-frame update of a scene object's visual sub-object (the object pointer at
// +0x624). Names are descriptive (no symbols). Every number that differs between the discs is a data address (the two global
// words) taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "common/w_t115_vcall.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // vcall: lw v1,0(obj); addiu v1,v1,slot; lh a0,0(v1); lw v0,4(v1); addu a0,obj,a0; jalr v0. The result is v0.
    uint32_t callSlot(uint32_t object, uint32_t slot)
    {
        const t115::Slot s = t115::slotOf(object, slot);
        return static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>)>(s.function, gptr<void>(s.self)));
    }
    // Slot 0x48 (GetAddr68Elem) takes an index in a1; the listing passes 0.
    uint32_t callSlotIndex(uint32_t object, uint32_t slot, uint32_t index)
    {
        const t115::Slot s = t115::slotOf(object, slot);
        return static_cast<uint32_t>(::ga2::call<uint64_t(gptr<void>, uint32_t)>(s.function, gptr<void>(s.self), index));
    }
    void callUpdate(uint32_t object, float dt)
    {
        const t115::Slot s = t115::slotOf(object, 0x20u);
        ::ga2::call<void(gptr<void>, float)>(s.function, gptr<void>(s.self), dt);
    }
    float floatAt(uint32_t address) { return std::bit_cast<float>(at<uint32_t>(address)); }
    void putFloat(uint32_t address, float value) { at<uint32_t>(address) = std::bit_cast<uint32_t>(value); }
}

// orig zettai 0x00183430, mugen-2 0x00184ed0; cluster C06915
// Descriptive name. `self` (the whole register a0 is tested against 0 once) has the sub-object pointer at +0x624; without one
// nothing happens. The sub-object's vtable slots (halfword adjustment at +0, function at +4; v0 is the address of a word) are:
// 0x68 a float (the alpha), 0x60 an int (the visible flag), 0x40 and 0x48 two words copied from self +0x7d0 / +0x7d4, 0x78 a
// 16-float matrix, 0x20 the update with f12 = a time step. The game object (word kData_GameObjPtr_2cca6c_t30) has the current slot
// number at +0x544 and a mode word at +0x54c; Game_RangeBaseOfWord168 is C06846. The listing's branches are followed in order
// (labels name the listing addresses); the sub-object pointer is read again wherever the listing reads it again. Frame 0x50: s0 .. s4
// at +0 .. +0x20, ra +0x28, f20 .. f23 at +0x30 .. +0x48 (the original uses f20 .. f22 as temporaries and keeps dt in f23).
void Game_StepSceneObjectVisual_C06915(uint64_t self, float dt)
{
    ::ga2::GuestFrame frame(0x50u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    for (unsigned i = 0; i < 5u; ++i)
        t115::spill(frame, 8u * i, 16u + i);
    t115::spill(frame, 0x28u, 31u);
    for (unsigned n = 0; n < 4u; ++n)
        ::ga2::store<uint32_t>(frame.addr() + 0x30u + 8u * n, std::bit_cast<uint32_t>(ctx->f[20u + n]));
    const uint32_t base = static_cast<uint32_t>(self);
    auto S = [&](uint32_t offset) -> uint32_t & { return at<uint32_t>(base + offset); }; // an int word of self
    const gptr<void> selfPointer(base);
    const uint32_t kGameWord = kData_GameObjPtr_2cca6c_t30;
    ctx->f[23] = dt; // mov.s f23, f12 (in the delay slot of the first branch)
    // temporaries of the listing
    uint32_t v0 = 0u, v1 = 0u, a1 = 0u, game = 0u, s0 = 0u;
    int32_t range = 0;
    float f0 = 0.0f, f1 = 0.0f, f20 = 0.0f;
    constexpr float kOne = 1.0f, kThousand = 1000.0f;

    if (S(0x624u) == 0u)
        goto epilogue;
    range = Game_RangeBaseOfWord168(selfPointer);
    if (range == 0xA)
        v1 = 0u;
    else
        v1 = static_cast<int32_t>(S(0x1D0u)) < 1 ? 1u : 0u;
    if (v1 == 0u)
        goto elseBlock; // 183590

    // 18348c: the sub-object is made visible
    game = at<uint32_t>(kGameWord); // v1
    if (S(0x168u) == at<uint32_t>(game + 0x544u))
    {
        v0 = at<uint32_t>(game + 0x54Cu);
        goto afterShow;
    }
    if (S(0x364u) == 0u)
    {
        v0 = at<uint32_t>(game + 0x54Cu);
        goto afterShow;
    }
    putFloat(callSlot(S(0x624u), 0x68u), kOne);
    at<uint32_t>(callSlot(S(0x624u), 0x60u)) = 1u;
    game = at<uint32_t>(kGameWord);
    v0 = at<uint32_t>(game + 0x54Cu);
afterShow: // 183508
    if (v0 == 0u)
        goto update;
    if (S(0x168u) == at<uint32_t>(game + 0x544u))
        goto shown;
    if (Game_RangeBaseOfWord168(selfPointer) == 0)
        goto shown;
    if (Game_RangeBaseOfWord168(selfPointer) != 0x32)
        goto update;
shown: // 183544
    putFloat(callSlot(S(0x624u), 0x68u), kOne);
    at<uint32_t>(callSlot(S(0x624u), 0x60u)) = 1u;
update: // 183aac / 183ab0
    callUpdate(S(0x624u), dt);
    goto epilogue;

elseBlock: // 183590
    v0 = callSlot(S(0x624u), 0x40u);
    v1 = S(0x7D0u);        // a0
    a1 = S(0x624u);        // a2 (read before the store)
    at<uint32_t>(v0) = v1;
    v0 = callSlotIndex(a1, 0x48u, 0u);
    v1 = S(0x7D4u);
    at<uint32_t>(v0) = v1;
    if (self == 0u)
        goto reload;
    if (S(0x364u) == 0u)
        goto visibleTest;
    if (static_cast<int32_t>(S(0x1D0u)) <= 0)
        goto reload;
    game = at<uint32_t>(kGameWord);
    if (S(0x168u) != at<uint32_t>(game + 0x544u))
        goto composeMatrix;
    if (S(0x5ECu) == 7u)
        goto visibleTest;
composeMatrix: // 183620: the sub-object's matrix (slot 0x78) = the matrix at +0x750 times the one at +0x710, then moved by +0x180
{
    const uint32_t destination = callSlot(S(0x624u), 0x78u);
    const uint32_t m1 = base + 0x750u, m0 = base + 0x710u;
    vu0::Vec vf4 = vu0::lqc2(m1), vf5 = vu0::lqc2(m1 + 0x10u), vf6 = vu0::lqc2(m1 + 0x20u), vf7 = vu0::lqc2(m1 + 0x30u);
    vu0::Vec vf8 = vu0::reg(8), vf9 = vu0::reg(9), acc = vu0::acc();
    for (unsigned row = 0; row < 4u; ++row)
    {
        vf8 = vu0::lqc2(m0 + 0x10u * row);
        acc = vu0::mula<vu0::XYZW>(acc, vf4, vu0::bc<0>(vf8));
        acc = vu0::madda<vu0::XYZW>(acc, vf5, vu0::bc<1>(vf8));
        acc = vu0::madda<vu0::XYZW>(acc, vf6, vu0::bc<2>(vf8));
        vf9 = vu0::madd<vu0::XYZW>(vf9, acc, vf7, vu0::bc<3>(vf8));
        vu0::sqc2(destination + 0x10u * row, vf9);
    }
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);
}
    s0 = callSlot(S(0x624u), 0x78u);
    v0 = callSlot(S(0x624u), 0x78u);
    sceVu0TransMatrix(gptr<float>(v0), gptr<float>(s0), gptr<float>(base + 0x180u));
    goto visibleTest;

reload: // 183708: only the game pointer address is reloaded (s3), nothing else
visibleTest: // 18370c
    if (Game_GetWord448(gptr<void>(at<uint32_t>(kGameWord))) == 0u)
    {
        S(0x7D8u) = 0u;
        goto visibleDone;
    }
    game = at<uint32_t>(kGameWord);
    if (S(0x168u) == at<uint32_t>(game + 0x544u))
    {
        S(0x7D8u) = 1u;
        goto visibleDone;
    }
    {
        // 183740: distance from the position at +0x180 to the entry of the table (word +0xc of the holder) picked by the game word 0x448
        const uint32_t holder = at<uint32_t>(kData_Ptr_2b6640_t106);
        const uint32_t table = at<uint32_t>(holder + 0xCu); // s0 (read before the call)
        const uint32_t index = Game_GetWord448(gptr<void>(game));
        const uint32_t entry = at<uint32_t>(table + (index << 2));
        vu0::Vec vf4 = vu0::lqc2(base + 0x180u);
        vu0::Vec vf5 = vu0::lqc2(entry);
        vf5 = vu0::sub<vu0::XYZ>(vf5, vf4, vf5);
        vf5 = vu0::mul<vu0::XYZ>(vf5, vf5, vf5);
        vf5 = vu0::add<vu0::X>(vf5, vf5, vu0::bc<1>(vf5));
        vf5 = vu0::add<vu0::X>(vf5, vf5, vu0::bc<2>(vf5));
        const float q = vu0::sqrt(vu0::lane<0>(vf5));
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::setQ(q);
        f20 = q; // cfc2 vi22 / mtc1
        ctx->f[20] = f20;
    }
    f0 = std::bit_cast<float>(S(0x1C8u));
    if (!(f20 < f0))
        goto farOrNear;
    // distance below the near limit: the alpha is the blend of the slot mode
    S(0x7D8u) = 1u;
    s0 = callSlot(S(0x624u), 0x68u);
    f0 = Game_BlendOfSlotMode_C06816(gptr<void>(at<uint32_t>(kGameWord)), selfPointer);
    putFloat(s0, f0);
    if (static_cast<int32_t>(S(0x1D0u)) > 0)
        goto visibleDone;
    f20 = kOne;
    ctx->f[20] = f20;
    f0 = floatAt(callSlot(S(0x624u), 0x68u));
    if (!(f0 < f20))
        goto visibleDone;
    if (Game_RangeBaseOfWord168(selfPointer) != 10)
        goto visibleDone;
    if (S(0x6B8u) != 0u)
        goto visibleDone;
    putFloat(callSlot(S(0x624u), 0x68u), f20);
    goto visibleDone;

farOrNear: // 183848
    if (!(f0 <= f20))
    {
        S(0x7D8u) = 0u;
        goto visibleDone;
    }
    ctx->f[22] = kThousand;
    f0 = f0 + kThousand;
    if (!(f20 <= f0))
    {
        S(0x7D8u) = 0u;
        goto visibleDone;
    }
    S(0x7D8u) = 1u;
    ctx->f[21] = kOne;
    s0 = callSlot(S(0x624u), 0x68u);
    f0 = Game_BlendOfSlotMode_C06816(gptr<void>(at<uint32_t>(kGameWord)), selfPointer);
    f1 = std::bit_cast<float>(S(0x1C8u));
    v0 = S(0x1D0u);
    f1 = f20 - f1;
    f1 = f1 / kThousand;
    f1 = kOne - f1;
    f1 = f1 * f0;
    putFloat(s0, f1);
    if (static_cast<int32_t>(v0) > 0)
        goto visibleDone;
    f0 = floatAt(callSlot(S(0x624u), 0x68u));
    if (!(f0 < kOne))
        goto visibleDone;
    if (Game_RangeBaseOfWord168(selfPointer) != 10)
        goto visibleDone;
    if (S(0x6B8u) != 0u)
        goto visibleDone;
    v0 = callSlot(S(0x624u), 0x68u);
    f0 = std::bit_cast<float>(S(0x1C8u));
    f0 = f20 - f0;
    f0 = f0 / kThousand;
    f0 = kOne - f0;
    putFloat(v0, f0);

visibleDone: // 183954
    if (S(0x7D8u) == 0u)
        goto hide;
    if (S(0x7DCu) == 0u)
        goto hide;
    if (Game_TestObjectInPlanes(selfPointer) == 0)
        goto hide;
    a1 = callSlot(S(0x624u), 0x68u);
    f1 = 0.0f;
    f0 = floatAt(a1);
    if (f0 == f1)
        goto hide;
    at<uint32_t>(callSlot(S(0x624u), 0x60u)) = 1u;
    goto afterHide;
hide: // 1839d0
    at<uint32_t>(callSlot(S(0x624u), 0x60u)) = 0u;
afterHide: // 1839ec
    if (Game_GetWord448(gptr<void>(at<uint32_t>(kGameWord))) == 2u)
    {
        v0 = at<uint32_t>(kGameWord);
        goto compareSlot;
    }
    if (Game_GetWord448(gptr<void>(at<uint32_t>(kGameWord))) != 5u)
        goto tail;
    f0 = floatAt(callSlot(S(0x624u), 0x68u));
    f1 = std::bit_cast<float>(0x3D851EB8u);
    if (!(f0 <= f1))
        goto tail;
    v0 = at<uint32_t>(kGameWord);
compareSlot: // 183a54
    if (S(0x168u) != at<uint32_t>(v0 + 0x544u))
        goto tail;
    at<uint32_t>(callSlot(S(0x624u), 0x60u)) = 0u;
tail: // 183a84
    if (self == 0u)
        goto update;
    v1 = S(0x364u);
    if (v1 == 0u)
        goto update;
    if (S(0x160u) != 0u)
        goto update;
    // v1 is non-zero here: 183ad8 (the update with a zero time step)
    callUpdate(S(0x624u), 0.0f);
    goto epilogue;

epilogue:
    for (unsigned n = 0; n < 4u; ++n)
        ctx->f[20u + n] = std::bit_cast<float>(::ga2::load<uint32_t>(frame.addr() + 0x30u + 8u * n));
}

GA2_END_DISC_NS
#endif

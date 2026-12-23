// Wave t123, game (mugen-1, eigou-1, eigou-2): C02211, the per-frame update of a scene object's visual sub-object, the sibling of
// C06915 (zettai, mugen-2) in the other disc layout. Names are descriptive (no symbols). Every number that differs between the
// discs is taken from that disc's instruction listing.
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

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSubWord = 0x764u, kLimitWord = 0x208u, kShowWord = 0x3ECu, kCopyA = 0x930u, kCopyB = 0x934u, kMatrixA = 0x8B0u,
                       kMatrixB = 0x870u, kVisibleWord = 0x938u, kPlanesWord = 0x93Cu, kRangeWord = 0x7FCu, kModeWord = 0x720u,
                       kGameMode = 0x4F0u, kGameSlot = 0x5FCu, kKindTarget = 0x14u;
#else
    constexpr uint32_t kSubWord = 0x684u, kLimitWord = 0x204u, kShowWord = 0x3BCu, kCopyA = 0x840u, kCopyB = 0x844u, kMatrixA = 0x7C0u,
                       kMatrixB = 0x780u, kVisibleWord = 0x848u, kPlanesWord = 0x84Cu, kRangeWord = 0x71Cu, kModeWord = 0x648u,
                       kGameMode = 0x450u, kGameSlot = 0x554u, kKindTarget = 0xAu;
#endif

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

// orig mugen-1 0x0018ef90, eigou-1 0x001945f0, eigou-2 0x0018faf0; cluster C02211
// Descriptive name. `self` (the whole register a0 is tested against 0 once) has the sub-object pointer at +kSubWord (0x684; 0x764
// on eigou-1); without one nothing happens. The sub-object's vtable slots (halfword adjustment at +0, function at +4; v0 is the
// address of a word) are: 0x68 a float (the alpha), 0x60 an int (the visible flag), 0x40 and 0x48 two words copied from self
// +kCopyA / +kCopyB, 0x78 a 16-float matrix, 0x20 the update with f12 = a time step. The game object (word
// kData_GameObjPtr_2cca6c_t30) has the mode word +kGameMode and the slot number +kGameSlot. The listing's branches are followed in
// order (labels name the listing addresses of mugen-1); the sub-object pointer is read again wherever the listing reads it again (the
// first calls use the pointer read at entry). Frame 0x50: s0 .. s4 at +0 .. +0x20, ra +0x28, f20 .. f23 at +0x30 .. +0x48.
void Game_StepSceneObjectVisual_C02211(uint64_t self, float dt)
{
    ::ga2::GuestFrame frame(0x50u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    for (unsigned i = 0; i < 5u; ++i)
        t115::spill(frame, 8u * i, 16u + i);
    t115::spill(frame, 0x28u, 31u);
    for (unsigned n = 0; n < 4u; ++n)
        ::ga2::store<uint32_t>(frame.addr() + 0x30u + 8u * n, std::bit_cast<uint32_t>(ctx->f[20u + n]));
    const uint32_t base = static_cast<uint32_t>(self);
    auto S = [&](uint32_t offset) -> uint32_t & { return at<uint32_t>(base + offset); }; // a word of self
    const gptr<void> selfPointer(base);
    const uint32_t kGameWord = kData_GameObjPtr_2cca6c_t30;
    ctx->f[23] = dt; // mov.s f23, f12 (in the delay slot of the first branch)
    uint32_t v0 = 0u, v1 = 0u, a0 = 0u, a1 = 0u, a2 = 0u, game = 0u, s0 = 0u;
    float f0 = 0.0f, f1 = 0.0f, f20 = 0.0f;
    constexpr float kOne = 1.0f, kThousand = 1000.0f;

    a1 = S(kSubWord);
    if (a1 == 0u)
        goto epilogue;
    if (at<uint32_t>(base + 0x16Cu) == kKindTarget)
        v1 = 0u;
    else
        v1 = static_cast<int32_t>(S(kLimitWord)) < 1 ? 1u : 0u;
    if (v1 == 0u)
        goto elseBlock;

#if GA2_DISC_IS(EIGOU_1)
    // 194650: show or hide by the game object's two words
    a0 = 0u;
    if (S(kShowWord) != 0u)
    {
        game = at<uint32_t>(kGameWord);
        if (at<uint32_t>(game + 0x4F0u) != 0u)
            a0 = at<uint32_t>(game + 0x4F4u) != 0u ? 1u : 0u;
    }
    if (a0 == 0u)
    {
        v0 = callSlot(a1, 0x68u); // the pointer read at entry
        a1 = S(kSubWord);
        at<uint32_t>(v0) = 0u;
        v0 = callSlot(a1, 0x60u);
        at<uint32_t>(v0) = 0u;
        goto update;
    }
    putFloat(callSlot(a1, 0x68u), kOne);
    a1 = S(kSubWord);
    at<uint32_t>(callSlot(a1, 0x60u)) = 1u;
    goto update;
#else
    // 18eff0: the sub-object is made visible when +kShowWord is set, then the game object's slot decides
    if (S(kShowWord) != 0u)
    {
        putFloat(callSlot(a1, 0x68u), kOne); // the pointer read at entry
        a1 = S(kSubWord);
        at<uint32_t>(callSlot(a1, 0x60u)) = 1u;
    }
    game = at<uint32_t>(kGameWord);
    if (at<uint32_t>(game + 0x55Cu) == 0u)
        goto update;
    v1 = at<uint32_t>(game + 0x554u);
    if (S(0x168u) == v1)
        goto shown;
    if (Game_IsWord16CZeroOrLimit(selfPointer) == 0u)
        goto update;
shown: // 18f078
    putFloat(callSlot(S(kSubWord), 0x68u), kOne);
    at<uint32_t>(callSlot(S(kSubWord), 0x60u)) = 1u;
    goto update;
#endif

elseBlock: // 18f0c8
    v0 = callSlot(a1, 0x40u); // the pointer read at entry
    v1 = S(kCopyA);           // a0
    a2 = S(kSubWord);         // read before the store
    at<uint32_t>(v0) = v1;
    v0 = callSlotIndex(a2, 0x48u, 0u);
    v1 = S(kCopyB);
    at<uint32_t>(v0) = v1;
    if (self == 0u)
        goto visibleTest;
    if (S(kShowWord) == 0u)
        goto visibleTest;
    if (static_cast<int32_t>(S(kLimitWord)) <= 0)
        goto visibleTest;
    game = at<uint32_t>(kGameWord);
    if (S(0x168u) != at<uint32_t>(game + kGameSlot))
        goto composeMatrix;
    if (S(kModeWord) == 7u)
        goto visibleTest;
composeMatrix: // 18f150: the sub-object's matrix (slot 0x78) = the matrix at +kMatrixA times the one at +kMatrixB, then moved by +0x190
{
    const uint32_t destination = callSlot(S(kSubWord), 0x78u);
    const uint32_t m1 = base + kMatrixA, m0 = base + kMatrixB;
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
    s0 = callSlot(S(kSubWord), 0x78u);
    v0 = callSlot(S(kSubWord), 0x78u);
    sceVu0TransMatrix(gptr<float>(v0), gptr<float>(s0), gptr<float>(base + 0x190u));

visibleTest: // 18f23c
    game = at<uint32_t>(kGameWord);
#if GA2_DISC_IS(EIGOU_1)
    a2 = at<uint32_t>(game + 0x4F0u);
    v0 = a2 == 0u ? 0u : (at<uint32_t>(game + 0x4F4u) != 0u ? 1u : 0u);
    if (v0 == 0u)
    {
        S(kVisibleWord) = 0u;
        goto visibleDone;
    }
#else
    a2 = at<uint32_t>(game + 0x450u);
    if (a2 == 0u)
    {
        S(kVisibleWord) = 0u;
        goto visibleDone;
    }
#endif
    if (S(0x168u) == at<uint32_t>(game + kGameSlot))
    {
        S(kVisibleWord) = 1u;
        goto visibleDone;
    }
    {
        // 18f268: distance from the position at +0x190 to the entry of the table (word +0xc of the holder) indexed by the mode word
        const uint32_t holder = at<uint32_t>(kData_Ptr_2b6640_t106);
        const uint32_t table = at<uint32_t>(holder + 0xCu);
        const uint32_t entry = at<uint32_t>(table + (a2 << 2));
        vu0::Vec vf4 = vu0::lqc2(base + 0x190u);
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
    f0 = std::bit_cast<float>(S(0x1D8u));
    if (!(f20 < f0))
        goto farOrNear;
    // distance below the near limit: the alpha is the blend of the slot kind
    v0 = 1u;
    a1 = S(kSubWord);
    S(kVisibleWord) = v0;
    s0 = callSlot(a1, 0x68u);
    f0 = Game_BlendOfSlotKind_C01680(gptr<void>(at<uint32_t>(kGameWord)), selfPointer);
    v0 = S(kLimitWord);
    putFloat(s0, f0);
    if (static_cast<int32_t>(v0) > 0)
        goto visibleDone;
    f20 = kOne;
    ctx->f[20] = f20;
    f0 = floatAt(callSlot(S(kSubWord), 0x68u));
    if (!(f0 < f20))
        goto visibleDone;
    if (at<uint32_t>(base + 0x16Cu) != kKindTarget)
        goto visibleDone;
    if (S(kRangeWord) != 0u)
        goto visibleDone;
    putFloat(callSlot(S(kSubWord), 0x68u), f20);
    goto visibleDone;

farOrNear: // 18f368
    if (!(f0 <= f20))
    {
        S(kVisibleWord) = 0u;
        goto visibleDone;
    }
    ctx->f[22] = kThousand;
    f0 = f0 + kThousand;
    if (!(f20 <= f0))
    {
        S(kVisibleWord) = 0u;
        goto visibleDone;
    }
    a1 = S(kSubWord);
    S(kVisibleWord) = 1u;
    ctx->f[21] = kOne;
    s0 = callSlot(a1, 0x68u);
    f0 = Game_BlendOfSlotKind_C01680(gptr<void>(at<uint32_t>(kGameWord)), selfPointer);
    f1 = std::bit_cast<float>(S(0x1D8u));
    v0 = S(kLimitWord);
    f1 = f20 - f1;
    f1 = f1 / kThousand;
    f1 = kOne - f1;
    f1 = f1 * f0;
    putFloat(s0, f1);
    if (static_cast<int32_t>(v0) > 0)
        goto visibleDone;
    f0 = floatAt(callSlot(S(kSubWord), 0x68u));
    if (!(f0 < kOne))
        goto visibleDone;
    if (at<uint32_t>(base + 0x16Cu) != kKindTarget)
        goto visibleDone;
    if (S(kRangeWord) != 0u)
        goto visibleDone;
    v0 = callSlot(S(kSubWord), 0x68u);
    f0 = std::bit_cast<float>(S(0x1D8u));
    f0 = f20 - f0;
    f0 = f0 / kThousand;
    f0 = kOne - f0;
    putFloat(v0, f0);

visibleDone: // 18f470
    if (S(kVisibleWord) == 0u)
        goto hide;
    if (S(kPlanesWord) == 0u)
        goto hide;
    if (Game_TestUnitPointAgainstPlanes(selfPointer) == 0)
        goto hide;
    f1 = 0.0f;
    f0 = floatAt(callSlot(S(kSubWord), 0x68u));
    if (f0 == f1)
        goto hide;
    at<uint32_t>(callSlot(S(kSubWord), 0x60u)) = 1u;
    goto afterHide;
hide: // 18f4e8
    at<uint32_t>(callSlot(S(kSubWord), 0x60u)) = 0u;
afterHide: // 18f504
    game = at<uint32_t>(kGameWord);
    a0 = at<uint32_t>(game + kGameMode);
    if (a0 == 2u)
        goto compareSlot;
    if (a0 != 5u)
        goto tail;
    f0 = floatAt(callSlot(S(kSubWord), 0x68u));
    f1 = std::bit_cast<float>(0x3D851EB8u);
    if (!(f0 <= f1))
        goto tail;
    game = at<uint32_t>(kGameWord);
compareSlot: // 18f560
    if (S(0x168u) != at<uint32_t>(game + kGameSlot))
        goto tail;
    at<uint32_t>(callSlot(S(kSubWord), 0x60u)) = 0u;
tail: // 18f590
    if (S(0x160u) == 0u)
        goto updateZero;
update: // 18f59c
    callUpdate(S(kSubWord), dt);
    goto epilogue;
updateZero: // 18f5cc
    callUpdate(S(kSubWord), 0.0f);

epilogue:
    for (unsigned n = 0; n < 4u; ++n)
        ctx->f[20u + n] = std::bit_cast<float>(::ga2::load<uint32_t>(frame.addr() + 0x30u + 8u * n));
}

GA2_END_DISC_NS
#endif

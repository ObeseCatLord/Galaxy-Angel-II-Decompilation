#include "ga2gen.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
struct TypeInit
{
    uint32_t object;
    uint32_t name;
    uint32_t parent;
    uint32_t entry;
    uint32_t lui;
};

#if GA2_DISC_IS(ZETTAI)
constexpr TypeInit kAxo{0x4e6518u, 0x2da1b0u, 0u, 0x283d18u, 0x004e0000u};
constexpr TypeInit kAmt{0x4e6520u, 0x2da1d0u, 0u, 0x283d60u, 0x004e0000u};
constexpr TypeInit kModel{0x4e64d0u, 0x2d9f68u, 0u, 0x281970u, 0x004e0000u};
constexpr TypeInit kView{0x838f18u, 0x2e3710u, 0x838d68u, 0x290560u, 0x00840000u};
constexpr TypeInit kDemo{0x838f48u, 0x2e3d78u, 0x838d68u, 0x290758u, 0x00840000u};
constexpr TypeInit kRear{0x838ed8u, 0x2e32e8u, 0x838d68u, 0x290310u, 0x00840000u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr TypeInit kAxo{0x504098u, 0x2f69c0u, 0u, 0x29fab0u, 0x00500000u};
constexpr TypeInit kAmt{0x5040a0u, 0x2f69e0u, 0u, 0x29faf8u, 0x00500000u};
constexpr TypeInit kModel{0x504050u, 0x2f6778u, 0u, 0x29d4d0u, 0x00500000u};
constexpr TypeInit kView{0x556a68u, 0x300c30u, 0x5568d8u, 0x2aca80u, 0x00550000u};
constexpr TypeInit kDemo{0x556a98u, 0x300e40u, 0x5568d8u, 0x2acc80u, 0x00550000u};
constexpr TypeInit kRear{0x556a28u, 0x300878u, 0x5568d8u, 0x2ac848u, 0x00550000u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr TypeInit kAxo{0x4e8198u, 0x2dbd30u, 0u, 0x2857d8u, 0x004f0000u};
constexpr TypeInit kAmt{0x4e81a0u, 0x2dbd50u, 0u, 0x285820u, 0x004f0000u};
constexpr TypeInit kModel{0x4e8150u, 0x2dbae8u, 0u, 0x283430u, 0x004f0000u};
constexpr TypeInit kView{0x83aba8u, 0x2e53b0u, 0x83a9f8u, 0x292070u, 0x00840000u};
constexpr TypeInit kDemo{0x83abd8u, 0x2e5a18u, 0x83a9f8u, 0x292268u, 0x00840000u};
constexpr TypeInit kRear{0x83ab68u, 0x2e4f88u, 0x83a9f8u, 0x291e20u, 0x00840000u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr TypeInit kAxo{0x512918u, 0x304c40u, 0u, 0x2ac830u, 0x00510000u};
constexpr TypeInit kAmt{0x512920u, 0x304c60u, 0u, 0x2ac878u, 0x00510000u};
constexpr TypeInit kModel{0x5128d0u, 0x3049f8u, 0u, 0x2aa250u, 0x00510000u};
constexpr TypeInit kView{0x565308u, 0x30f1d0u, 0x565178u, 0x2baac8u, 0x00560000u};
constexpr TypeInit kDemo{0x565338u, 0x30f448u, 0x565178u, 0x2bacc8u, 0x00560000u};
constexpr TypeInit kRear{0x5652c8u, 0x30ee18u, 0x565178u, 0x2ba890u, 0x00560000u};
#else
constexpr TypeInit kAxo{0x505518u, 0x2f7ac0u, 0u, 0x2a0b30u, 0x00500000u};
constexpr TypeInit kAmt{0x505520u, 0x2f7ae0u, 0u, 0x2a0b78u, 0x00500000u};
constexpr TypeInit kModel{0x5054d0u, 0x2f7878u, 0u, 0x29e550u, 0x00500000u};
constexpr TypeInit kView{0x557ee8u, 0x302060u, 0x557d58u, 0x2adb00u, 0x00550000u};
constexpr TypeInit kDemo{0x557f18u, 0x302270u, 0x557d58u, 0x2add00u, 0x00550000u};
constexpr TypeInit kRear{0x557ea8u, 0x301ca8u, 0x557d58u, 0x2ad8c8u, 0x00550000u};
#endif

uint64_t reg(const R5900Context &c, unsigned n)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n]));
}
uint32_t word(const R5900Context &c, unsigned n)
{
    return static_cast<uint32_t>(_mm_cvtsi128_si32(c.r[n]));
}
void put(R5900Context &c, unsigned n, uint64_t v)
{
    ::ga2::abi::setScalarReg(c.r[n], v);
}
void putw(R5900Context &c, unsigned n, uint32_t v)
{
    ::ga2::abi::setScalarReg(c.r[n], static_cast<int32_t>(v));
}
void delay(R5900Context &c, uint32_t branch)
{
    c.branch_pc = branch;
    c.pc = branch + 4u;
    c.in_delay_slot = true;
}
void resume(EeScheduler *s, uint64_t epoch)
{
    if (s && s->fiberEpoch() != epoch && !s->fiberVirtualPass(::ga2::g_env.ctx))
    {
        s->fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
}

::ga2::gptr<void> simple(TypeInit x)
{
    auto &c = *::ga2::g_env.ctx;
    const uint32_t entry = x.entry, oldSp = word(c, 29), frame = oldSp - 16u;
    putw(c, 29, frame);
    putw(c, 2, x.lui);
    ::ga2::store<uint64_t>(frame, reg(c, 16));
    putw(c, 16, x.object);
    putw(c, 3, ::ga2::load<uint32_t>(x.object));
    put(c, 4, reg(c, 16));
    delay(c, entry + 0x18u);
    ::ga2::store<uint64_t>(frame + 8u, reg(c, 31));
    c.in_delay_slot = false;
    if (word(c, 3) == 0u)
    {
        auto *runtime = ::ga2::g_env.runtime;
        auto *scheduler = runtime ? &runtime->eeScheduler() : nullptr;
        const uint64_t epoch = scheduler ? scheduler->fiberEpoch() : 0u;
        putw(c, 5, x.name & 0xffff0000u);
        putw(c, 5, x.name);
        put(c, 31, entry + 0x2cu);
        c.branch_pc = entry + 0x24u;
        c.pc = kAddr___user_type_info___user_type_info;
        c.in_delay_slot = false;
        ::ga2::abi::spin(8u);
        c = *::ga2::g_env.ctx;
        __user_type_info___user_type_info(x.object, x.name);
        // C05574's leaf leaves the object's vtable word in v0 after its branch-delay LUI.
        putw(c, 2, ::ga2::load<uint32_t>(x.object + 4u));
        c.branch_pc = kAddr___user_type_info___user_type_info;
        c.pc = entry + 0x2cu;
        resume(scheduler, epoch);
    }
    auto &out = *::ga2::g_env.ctx;
    put(out, 2, reg(out, 16));
    put(out, 16, ::ga2::load<uint64_t>(frame));
    put(out, 31, ::ga2::load<uint64_t>(frame + 8u));
    const uint64_t ra = reg(out, 31);
    delay(out, entry + 0x38u);
    putw(out, 29, frame + 16u);
    out.in_delay_slot = false;
    out.pc = static_cast<uint32_t>(ra);
    return ::ga2::gptr<void>{x.object};
}

::ga2::gptr<void> derived(TypeInit x)
{
    auto &c = *::ga2::g_env.ctx;
    const uint32_t entry = x.entry, frame = word(c, 29) - 16u;
    putw(c, 29, frame);
    putw(c, 2, x.lui);
    ::ga2::store<uint64_t>(frame, reg(c, 16));
    putw(c, 16, x.object);
    putw(c, 3, ::ga2::load<uint32_t>(x.object));
    // Stock does not set a0 before this guard. It is written only in the
    // delay slot of the later C05573 JAL, which the taken path skips.
    delay(c, entry + 0x14u);
    ::ga2::store<uint64_t>(frame + 8u, reg(c, 31));
    c.in_delay_slot = false;
    if (word(c, 3) == 0u)
    {
        auto *runtime = ::ga2::g_env.runtime;
        auto *scheduler = runtime ? &runtime->eeScheduler() : nullptr;
        uint64_t epoch = scheduler ? scheduler->fiberEpoch() : 0u;
        put(c, 31, entry + 0x24u);
        c.branch_pc = entry + 0x1cu;
        c.pc = kAddr_Common_DerivedTypeInfo_C06427;
        ::ga2::abi::spin(8u);
        (void)Common_DerivedTypeInfo_C06427();
        auto &afterParent = *::ga2::g_env.ctx;
        putw(afterParent, 2, x.parent);
        afterParent.pc = entry + 0x24u;
        resume(scheduler, epoch);
        auto &call = *::ga2::g_env.ctx;
        putw(call, 5, x.name);
        putw(call, 6, x.parent);
        put(call, 31, entry + 0x3cu);
        delay(call, entry + 0x34u);
        put(call, 4, reg(call, 16));
        call.in_delay_slot = false;
        call.pc = kAddr_Abi_SiTypeInfoInitialize;
        epoch = scheduler ? scheduler->fiberEpoch() : 0u;
        ::ga2::abi::spin(8u);
        auto &callee = *::ga2::g_env.ctx;
        const int32_t result = Abi_SiTypeInfoInitialize(reg(callee, 4), word(callee, 5), word(callee, 6));
        auto &after = *::ga2::g_env.ctx;
        putw(after, 2, static_cast<uint32_t>(result));
        after.branch_pc = kAddr_Abi_SiTypeInfoInitialize;
        after.pc = entry + 0x3cu;
        resume(scheduler, epoch);
    }
    auto &out = *::ga2::g_env.ctx;
    put(out, 2, reg(out, 16));
    put(out, 16, ::ga2::load<uint64_t>(frame));
    put(out, 31, ::ga2::load<uint64_t>(frame + 8u));
    const uint64_t ra = reg(out, 31);
    delay(out, entry + 0x48u);
    putw(out, 29, frame + 16u);
    out.in_delay_slot = false;
    out.pc = static_cast<uint32_t>(ra);
    return ::ga2::gptr<void>{x.object};
}
}

// orig zettai 0x283d18, mugen-1 0x29fab0, mugen-2 0x2857d8, eigou-1 0x2ac830, eigou-2 0x2a0b30; cluster C06194
// RTTI singleton initializer for __tf4CAxo.
::ga2::gptr<void> Common_TypeInfo_C06194()
{
    return simple(kAxo);
}
// orig zettai 0x283d60, mugen-1 0x29faf8, mugen-2 0x285820, eigou-1 0x2ac878, eigou-2 0x2a0b78; cluster C06195
// RTTI singleton initializer for __tf4CAmt.
::ga2::gptr<void> Common_TypeInfo_C06195()
{
    return simple(kAmt);
}
// orig zettai 0x281970, mugen-1 0x29d4d0, mugen-2 0x283430, eigou-1 0x2aa250, eigou-2 0x29e550; cluster C06154
// RTTI singleton initializer for __tf13CModelManager.
::ga2::gptr<void> Common_TypeInfo_C06154()
{
    return simple(kModel);
}
// orig zettai 0x290560, mugen-1 0x2aca80, mugen-2 0x292070, eigou-1 0x2baac8, eigou-2 0x2adb00; cluster C06508
// RTTI initializer for __tf17CCameraViewCamera.
::ga2::gptr<void> Common_TypeInfo_C06508()
{
    return derived(kView);
}
// orig zettai 0x290758, mugen-1 0x2acc80, mugen-2 0x292268, eigou-1 0x2bacc8, eigou-2 0x2add00; cluster C06515
// RTTI initializer for __tf15CDemoViewCamera.
::ga2::gptr<void> Common_TypeInfo_C06515()
{
    return derived(kDemo);
}
// orig zettai 0x290310, mugen-1 0x2ac848, mugen-2 0x291e20, eigou-1 0x2ba890, eigou-2 0x2ad8c8; cluster C06500
// RTTI initializer for __tf15CRearViewCamera.
::ga2::gptr<void> Common_TypeInfo_C06500()
{
    return derived(kRear);
}
GA2_END_DISC_NS

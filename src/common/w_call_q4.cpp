#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
struct TypeInfoInit
{
    uint32_t object;
    uint32_t name;
    uint32_t parent;
    uint32_t ancestor;
    uint32_t entry;
    uint32_t objectLui;
};

#if GA2_DISC_IS(ZETTAI)
constexpr TypeInfoInit kSlgNowLoading{0x00838c88u, 0x002deb68u, 0x004e6488u, 0u, 0x00286d70u, 0x00840000u};
constexpr TypeInfoInit kAtomicObj{0x00837a00u, 0x002da060u, 0x004e64c8u, 0u, 0x00283a78u, 0x00830000u};
constexpr TypeInfoInit kLight{0x004e64f0u, 0x002da080u, 0u, 0u, 0x00283ad8u, 0x004e0000u};
constexpr TypeInfoInit kHgObjAnime{0x004e65b0u, 0x002e4330u, 0u, 0u, 0x00290810u, 0x004e0000u};
constexpr TypeInfoInit kMapViewCamera{0x00838eb8u, 0x002e3138u, 0x00838d68u, 0x004e64f8u, 0x002901d0u, 0x00840000u};
constexpr TypeInfoInit kHyperWeaponCamera{0x00838f28u, 0x002e3740u, 0x00838d68u, 0x004e64f8u, 0x00290618u, 0x00840000u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr TypeInfoInit kSlgNowLoading{0x005567d8u, 0x002fb6b8u, 0x00504008u, 0u, 0x002a2d00u, 0x00550000u};
constexpr TypeInfoInit kAtomicObj{0x00555540u, 0x002f6870u, 0x00504048u, 0u, 0x0029f5d8u, 0x00550000u};
constexpr TypeInfoInit kLight{0x00504070u, 0x002f6890u, 0u, 0u, 0x0029f870u, 0x00500000u};
constexpr TypeInfoInit kHgObjAnime{0x005040f8u, 0x002fbac8u, 0u, 0u, 0x002a30a8u, 0x00500000u};
constexpr TypeInfoInit kMapViewCamera{0x00556a08u, 0x00300688u, 0x005568d8u, 0x00504078u, 0x002ac708u, 0x00550000u};
constexpr TypeInfoInit kHyperWeaponCamera{0x00556a78u, 0x00300cb0u, 0x005568d8u, 0x00504078u, 0x002acb40u, 0x00550000u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr TypeInfoInit kSlgNowLoading{0x0083a908u, 0x002e0718u, 0x004e8108u, 0u, 0x00288830u, 0x00840000u};
constexpr TypeInfoInit kAtomicObj{0x00839680u, 0x002dbbe0u, 0x004e8148u, 0u, 0x00285538u, 0x00840000u};
constexpr TypeInfoInit kLight{0x004e8170u, 0x002dbc00u, 0u, 0u, 0x00285598u, 0x004f0000u};
constexpr TypeInfoInit kHgObjAnime{0x004e8230u, 0x002e5fd0u, 0u, 0u, 0x00292320u, 0x004f0000u};
constexpr TypeInfoInit kMapViewCamera{0x0083ab48u, 0x002e4dd8u, 0x0083a9f8u, 0x004e8178u, 0x00291ce0u, 0x00840000u};
constexpr TypeInfoInit kHyperWeaponCamera{0x0083abb8u, 0x002e53e0u, 0x0083a9f8u, 0x004e8178u, 0x00292128u, 0x00840000u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr TypeInfoInit kSlgNowLoading{0x00565078u, 0x00309aa8u, 0x00512888u, 0u, 0x002afc50u, 0x00560000u};
constexpr TypeInfoInit kAtomicObj{0x00563dc0u, 0x00304af0u, 0x005128c8u, 0u, 0x002ac358u, 0x00560000u};
constexpr TypeInfoInit kLight{0x005128f0u, 0x00304b10u, 0u, 0u, 0x002ac5f0u, 0x00510000u};
constexpr TypeInfoInit kHgObjAnime{0x00512978u, 0x00309e80u, 0u, 0u, 0x002b0018u, 0x00510000u};
constexpr TypeInfoInit kMapViewCamera{0x005652a8u, 0x0030ec28u, 0x00565178u, 0x005128f8u, 0x002ba750u, 0x00560000u};
constexpr TypeInfoInit kHyperWeaponCamera{0x00565318u, 0x0030f250u, 0x00565178u, 0x005128f8u, 0x002bab88u, 0x00560000u};
#else
constexpr TypeInfoInit kSlgNowLoading{0x00557c58u, 0x002fcad8u, 0x00505488u, 0u, 0x002a3d80u, 0x00550000u};
constexpr TypeInfoInit kAtomicObj{0x005569c0u, 0x002f7970u, 0x005054c8u, 0u, 0x002a0658u, 0x00550000u};
constexpr TypeInfoInit kLight{0x005054f0u, 0x002f7990u, 0u, 0u, 0x002a08f0u, 0x00500000u};
constexpr TypeInfoInit kHgObjAnime{0x00505578u, 0x002fcee0u, 0u, 0u, 0x002a4128u, 0x00500000u};
constexpr TypeInfoInit kMapViewCamera{0x00557e88u, 0x00301ab8u, 0x00557d58u, 0x005054f8u, 0x002ad788u, 0x00550000u};
constexpr TypeInfoInit kHyperWeaponCamera{0x00557ef8u, 0x003020e0u, 0x00557d58u, 0x005054f8u, 0x002adbc0u, 0x00550000u};
#endif

uint64_t scalar(const R5900Context &ctx, unsigned reg)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
}

uint32_t word(const R5900Context &ctx, unsigned reg)
{
    return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[reg]));
}

void setScalar(R5900Context &ctx, unsigned reg, uint64_t value)
{
    ::ga2::abi::setScalarReg(ctx.r[reg], value);
}

void setWord(R5900Context &ctx, unsigned reg, uint32_t value)
{
    ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<int32_t>(value));
}

void enterDelay(R5900Context &ctx, uint32_t branch)
{
    ctx.branch_pc = branch;
    ctx.pc = branch + 4u;
    ctx.in_delay_slot = true;
}

void resumeCaller(EeScheduler *scheduler, uint64_t epoch)
{
    if (scheduler && scheduler->fiberEpoch() != epoch && !scheduler->fiberVirtualPass(::ga2::g_env.ctx))
    {
        scheduler->fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
}

::ga2::gptr<void> initializeSimple(const TypeInfoInit &info)
{
    R5900Context &entryCtx = *::ga2::g_env.ctx;
    const uint32_t entrySp = word(entryCtx, 29);
    const uint32_t frameSp = entrySp - 0x10u;
    setWord(entryCtx, 29, frameSp);
    setWord(entryCtx, 2, info.objectLui);
    ::ga2::store<uint64_t>(frameSp, scalar(entryCtx, 16));
    setWord(entryCtx, 16, info.object);
    setWord(entryCtx, 3, ::ga2::load<uint32_t>(info.object));
    setScalar(entryCtx, 4, scalar(entryCtx, 16));
    enterDelay(entryCtx, info.entry + 0x18u);
    ::ga2::store<uint64_t>(frameSp + 8u, scalar(entryCtx, 31));
    entryCtx.in_delay_slot = false;

    if (word(entryCtx, 3) == 0u)
    {
        auto *runtime = ::ga2::g_env.runtime;
        auto *scheduler = runtime ? &runtime->eeScheduler() : nullptr;
        const uint64_t epoch = scheduler ? scheduler->fiberEpoch() : 0u;
        setWord(entryCtx, 5, info.name);
        setScalar(entryCtx, 31, info.entry + 0x2cu);
        entryCtx.branch_pc = info.entry + 0x24u;
        entryCtx.pc = kAddr___user_type_info___user_type_info;
        entryCtx.in_delay_slot = false;
        ::ga2::abi::spin(8u);

        R5900Context &callee = *::ga2::g_env.ctx;
        __user_type_info___user_type_info(scalar(callee, 4), word(callee, 5));
        R5900Context &afterCallee = *::ga2::g_env.ctx;
        setWord(afterCallee, 2, ::ga2::load<uint32_t>(word(afterCallee, 4) + 4u));
        afterCallee.branch_pc = kAddr___user_type_info___user_type_info;
        afterCallee.pc = info.entry + 0x2cu;
        afterCallee.in_delay_slot = false;
        resumeCaller(scheduler, epoch);
    }

    R5900Context &returned = *::ga2::g_env.ctx;
    setScalar(returned, 2, scalar(returned, 16));
    setScalar(returned, 16, ::ga2::load<uint64_t>(frameSp));
    const uint64_t ra = ::ga2::load<uint64_t>(frameSp + 8u);
    setScalar(returned, 31, ra);
    enterDelay(returned, info.entry + 0x38u);
    setWord(returned, 29, frameSp + 0x10u);
    returned.in_delay_slot = false;
    returned.pc = static_cast<uint32_t>(ra);
    return ::ga2::gptr<void>{info.object};
}

template <auto Parent>::ga2::gptr<void> initializeDerived(const TypeInfoInit &info, uint32_t parentEntry)
{
    R5900Context &entryCtx = *::ga2::g_env.ctx;
    const uint32_t frameSp = word(entryCtx, 29) - 0x10u;
    setWord(entryCtx, 29, frameSp);
    setWord(entryCtx, 2, info.objectLui);
    ::ga2::store<uint64_t>(frameSp, scalar(entryCtx, 16));
    setWord(entryCtx, 16, info.object);
    setWord(entryCtx, 3, ::ga2::load<uint32_t>(info.object));
    enterDelay(entryCtx, info.entry + 0x14u);
    ::ga2::store<uint64_t>(frameSp + 8u, scalar(entryCtx, 31));
    entryCtx.in_delay_slot = false;

    if (word(entryCtx, 3) == 0u)
    {
        auto *runtime = ::ga2::g_env.runtime;
        auto *scheduler = runtime ? &runtime->eeScheduler() : nullptr;
        uint64_t epoch = scheduler ? scheduler->fiberEpoch() : 0u;
        setScalar(entryCtx, 31, info.entry + 0x24u);
        entryCtx.branch_pc = info.entry + 0x1cu;
        entryCtx.pc = parentEntry;
        ::ga2::abi::spin(8u);

        const auto parent = Parent();
        R5900Context &afterParent = *::ga2::g_env.ctx;
        setWord(afterParent, 2, parent.addr);
        afterParent.pc = info.entry + 0x24u;
        afterParent.in_delay_slot = false;
        resumeCaller(scheduler, epoch);

        R5900Context &beforeConstructor = *::ga2::g_env.ctx;
        setWord(beforeConstructor, 5, info.name);
        setWord(beforeConstructor, 6, info.parent);
        setScalar(beforeConstructor, 31, info.entry + 0x3cu);
        enterDelay(beforeConstructor, info.entry + 0x34u);
        setScalar(beforeConstructor, 4, scalar(beforeConstructor, 16));
        beforeConstructor.in_delay_slot = false;
        beforeConstructor.pc = kAddr_Abi_SiTypeInfoInitialize;
        epoch = scheduler ? scheduler->fiberEpoch() : 0u;
        ::ga2::abi::spin(8u);

        R5900Context &constructor = *::ga2::g_env.ctx;
        const int32_t result =
            Abi_SiTypeInfoInitialize(scalar(constructor, 4), word(constructor, 5), word(constructor, 6));
        R5900Context &afterConstructor = *::ga2::g_env.ctx;
        setWord(afterConstructor, 2, static_cast<uint32_t>(result));
        afterConstructor.branch_pc = kAddr_Abi_SiTypeInfoInitialize;
        afterConstructor.pc = info.entry + 0x3cu;
        afterConstructor.in_delay_slot = false;
        resumeCaller(scheduler, epoch);
    }

    R5900Context &returned = *::ga2::g_env.ctx;
    setScalar(returned, 2, scalar(returned, 16));
    setScalar(returned, 16, ::ga2::load<uint64_t>(frameSp));
    const uint64_t ra = ::ga2::load<uint64_t>(frameSp + 8u);
    setScalar(returned, 31, ra);
    enterDelay(returned, info.entry + 0x48u);
    setWord(returned, 29, frameSp + 0x10u);
    returned.in_delay_slot = false;
    returned.pc = static_cast<uint32_t>(ra);
    return ::ga2::gptr<void>{info.object};
}
}

// orig zettai 0x00286d70, mugen-1 0x002a2d00, mugen-2 0x00288830;
// eigou-1 0x002afc50, eigou-2 0x002a3d80; cluster C06302
// Initializes __tf20CScene_SlgNowLoading through the native CScene and SiTypeInfo constructors.
::ga2::gptr<void> Common_DerivedTypeInfo_C06302()
{
    return initializeDerived<Common_CSceneTypeInfo>(kSlgNowLoading, kAddr_Common_CSceneTypeInfo);
}

// orig zettai 0x00283a78, mugen-1 0x0029f5d8, mugen-2 0x00285538;
// eigou-1 0x002ac358, eigou-2 0x002a0658; cluster C06182
// Initializes __tf10CAtomicObj through the native DrawObj and SiTypeInfo constructors.
::ga2::gptr<void> Common_DerivedTypeInfo_C06182()
{
    return initializeDerived<Common_DrawObjTypeInfo>(kAtomicObj, kAddr_Common_DrawObjTypeInfo);
}

// orig zettai 0x00283ad8, mugen-1 0x0029f870, mugen-2 0x00285598;
// eigou-1 0x002ac5f0, eigou-2 0x002a08f0; cluster C06187
// Initializes __tf6CLight through the native user-type-info constructor.
::ga2::gptr<void> Common_TypeInfo_C06187()
{
    return initializeSimple(kLight);
}

// orig zettai 0x00290810, mugen-1 0x002a30a8, mugen-2 0x00292320;
// eigou-1 0x002b0018, eigou-2 0x002a4128; cluster C06315
// Initializes __tf11CHGObjAnime through the native user-type-info constructor.
::ga2::gptr<void> Common_TypeInfo_C06315()
{
    return initializeSimple(kHgObjAnime);
}

// orig zettai 0x002901d0, mugen-1 0x002ac708, mugen-2 0x00291ce0;
// eigou-1 0x002ba750, eigou-2 0x002ad788; cluster C06495
// Initializes __tf14CMapViewCamera through C06427 and SiTypeInfo.
::ga2::gptr<void> Common_DerivedTypeInfo_C06495()
{
    return initializeDerived<Common_DerivedTypeInfo_C06427>(kMapViewCamera, kAddr_Common_DerivedTypeInfo_C06427);
}

// orig zettai 0x00290618, mugen-1 0x002acb40, mugen-2 0x00292128;
// eigou-1 0x002bab88, eigou-2 0x002adbc0; cluster C06510
// Initializes __tf18CHyperWeaponCamera through C06427 and SiTypeInfo.
::ga2::gptr<void> Common_DerivedTypeInfo_C06510()
{
    return initializeDerived<Common_DerivedTypeInfo_C06427>(kHyperWeaponCamera, kAddr_Common_DerivedTypeInfo_C06427);
}
GA2_END_DISC_NS

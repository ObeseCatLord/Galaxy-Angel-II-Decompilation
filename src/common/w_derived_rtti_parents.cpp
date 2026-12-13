// RTTI type-info singleton initializers with the shared C05574 constructor shape.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    struct TypeInfoSingleton
    {
        uint32_t object;
        uint32_t name;
        uint32_t objectLui;
    };

#if GA2_DISC_IS(ZETTAI)
    constexpr TypeInfoSingleton kScene{0x004e6488u, 0x002d7490u, 0x004e0000u};
    constexpr TypeInfoSingleton kTypeInfo{0x004e65f0u, 0x004e5010u, 0x004e0000u};
    constexpr TypeInfoSingleton kException{0x004e65f8u, 0x004e5088u, 0x004e0000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x004e6570u, 0x002dda58u, 0x004e0000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x004e65a8u, 0x002e30f8u, 0x004e0000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x004e6568u, 0x002dd6b8u, 0x004e0000u};
    constexpr TypeInfoSingleton kDrawObj{0x004e64c8u, 0x002d9e70u, 0x004e0000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x004e65c8u, 0x002e4e60u, 0x004e0000u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr TypeInfoSingleton kScene{0x00504008u, 0x002f3ca0u, 0x00500000u};
    constexpr TypeInfoSingleton kTypeInfo{0x00504170u, 0x00502be0u, 0x00500000u};
    constexpr TypeInfoSingleton kException{0x00504178u, 0x00502c58u, 0x00500000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x005040f0u, 0x002fa508u, 0x00500000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x00504130u, 0x00300648u, 0x00500000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x005040e8u, 0x002fa128u, 0x00500000u};
    constexpr TypeInfoSingleton kDrawObj{0x00504048u, 0x002f6680u, 0x00500000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x00504148u, 0x00302530u, 0x00500000u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr TypeInfoSingleton kScene{0x004e8108u, 0x002d9018u, 0x004f0000u};
    constexpr TypeInfoSingleton kTypeInfo{0x004e8270u, 0x004e6cb0u, 0x004f0000u};
    constexpr TypeInfoSingleton kException{0x004e8278u, 0x004e6d28u, 0x004f0000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x004e81f0u, 0x002df608u, 0x004f0000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x004e8228u, 0x002e4d98u, 0x004f0000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x004e81e8u, 0x002df2b8u, 0x004f0000u};
    constexpr TypeInfoSingleton kDrawObj{0x004e8148u, 0x002db9f0u, 0x004f0000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x004e8248u, 0x002e6b00u, 0x004f0000u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr TypeInfoSingleton kScene{0x00512888u, 0x00301f20u, 0x00510000u};
    constexpr TypeInfoSingleton kTypeInfo{0x005129f0u, 0x00511450u, 0x00510000u};
    constexpr TypeInfoSingleton kException{0x005129f8u, 0x005114c8u, 0x00510000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x00512970u, 0x003088b8u, 0x00510000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x005129b0u, 0x0030ebe8u, 0x00510000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x00512968u, 0x00308398u, 0x00510000u};
    constexpr TypeInfoSingleton kDrawObj{0x005128c8u, 0x00304900u, 0x00510000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x005129c8u, 0x00310ca8u, 0x00510000u};
#else
    constexpr TypeInfoSingleton kScene{0x00505488u, 0x002f4da0u, 0x00500000u};
    constexpr TypeInfoSingleton kTypeInfo{0x005055f0u, 0x00504070u, 0x00500000u};
    constexpr TypeInfoSingleton kException{0x005055f8u, 0x005040e8u, 0x00500000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x00505570u, 0x002fb800u, 0x00500000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x005055b0u, 0x00301a78u, 0x00500000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x00505568u, 0x002fb458u, 0x00500000u};
    constexpr TypeInfoSingleton kDrawObj{0x005054c8u, 0x002f7780u, 0x00500000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x005055c8u, 0x00303960u, 0x00500000u};
#endif

#if GA2_DISC_IS(ZETTAI)
    constexpr TypeInfoSingleton kRepeatC06124{0x004e64a8u, 0x002d9680u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x004e64b0u, 0x002d9c28u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x004e64d8u, 0x002d9f88u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x004e64e0u, 0x002d9fb0u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x004e6500u, 0x002da0f0u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x004e6508u, 0x002da128u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x004e6528u, 0x002dbe68u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x004e6560u, 0x002dd2c0u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x004e6580u, 0x002e0070u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x004e6588u, 0x002e00a0u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x004e6590u, 0x002e0190u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x004e65a0u, 0x002e1e58u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x004e65b8u, 0x002e4488u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x004e65d0u, 0x002e5420u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x004e65d8u, 0x002e5508u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x004e65e0u, 0x002e5e58u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x004e65e8u, 0x002e6068u, 0x004e0000u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr TypeInfoSingleton kRepeatC06124{0x00504028u, 0x002f5e90u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x00504030u, 0x002f6438u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x00504058u, 0x002f6798u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x00504060u, 0x002f67c0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x00504080u, 0x002f6900u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x00504088u, 0x002f6938u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x005040a8u, 0x002f8678u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x005040e0u, 0x002f9af8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x00504108u, 0x002fd2d0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x00504110u, 0x002fd300u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x00504118u, 0x002fd480u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x00504128u, 0x002ff488u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x00504138u, 0x00301b58u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x00504150u, 0x00302af8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x00504158u, 0x00302be0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x00504160u, 0x003035e8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x00504168u, 0x003037f8u, 0x00500000u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr TypeInfoSingleton kRepeatC06124{0x004e8128u, 0x002db200u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x004e8130u, 0x002db7a8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x004e8158u, 0x002dbb08u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x004e8160u, 0x002dbb30u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x004e8180u, 0x002dbc70u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x004e8188u, 0x002dbca8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x004e81a8u, 0x002dd9e8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x004e81e0u, 0x002dee60u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x004e8200u, 0x002e1d10u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x004e8208u, 0x002e1d40u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x004e8210u, 0x002e1e30u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x004e8220u, 0x002e3af8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x004e8238u, 0x002e6128u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x004e8250u, 0x002e70c0u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x004e8258u, 0x002e71a8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x004e8260u, 0x002e7af8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x004e8268u, 0x002e7d08u, 0x004f0000u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr TypeInfoSingleton kRepeatC06124{0x005128a8u, 0x00304110u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x005128b0u, 0x003046b8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x005128d8u, 0x00304a18u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x005128e0u, 0x00304a40u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x00512900u, 0x00304b80u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x00512908u, 0x00304bb8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x00512928u, 0x003068f8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x00512960u, 0x00307d78u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x00512988u, 0x0030b900u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x00512990u, 0x0030b930u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x00512998u, 0x0030bab0u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x005129a8u, 0x0030d9d8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x005129b8u, 0x003101c8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x005129d0u, 0x00311278u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x005129d8u, 0x00311360u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x005129e0u, 0x00311e28u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x005129e8u, 0x00312038u, 0x00510000u};
#elif GA2_DISC_IS(EIGOU_2)
    constexpr TypeInfoSingleton kRepeatC06124{0x005054a8u, 0x002f6f90u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x005054b0u, 0x002f7538u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x005054d8u, 0x002f7898u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x005054e0u, 0x002f78c0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x00505500u, 0x002f7a00u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x00505508u, 0x002f7a38u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x00505528u, 0x002f9778u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x00505560u, 0x002fae28u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x00505588u, 0x002fe700u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x00505590u, 0x002fe730u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x00505598u, 0x002fe8b0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x005055a8u, 0x003008b8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x005055b8u, 0x00302f88u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x005055d0u, 0x00303f28u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x005055d8u, 0x00304010u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x005055e0u, 0x00304a68u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x005055e8u, 0x00304c78u, 0x00500000u};
#endif

    uint64_t scalar(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint64_t signExtendWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void putScalar(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    uint32_t addiuWord(uint32_t base, int32_t displacement)
    {
        return base + static_cast<uint32_t>(displacement);
    }

    gptr<void> initializeTypeInfo(const TypeInfoSingleton &info, uint32_t entryPc)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t entrySp = static_cast<uint32_t>(scalar(*ctx, 29));
        const uint32_t frameSp = addiuWord(entrySp, -0x10);
        putScalar(*ctx, 29, signExtendWord(frameSp));
        // LUI/ADDIU builds s0, then lw sign-extends the object's guard into v1.
        putScalar(*ctx, 2, signExtendWord(info.objectLui));
        ::ga2::store<uint64_t>(frameSp, scalar(*ctx, 16));
        putScalar(*ctx, 16, signExtendWord(info.object));
        const int32_t guard = ::ga2::field<int32_t>(gptr<void>(info.object), 0);
        putScalar(*ctx, 3, signExtendWord(static_cast<uint32_t>(guard)));
        putScalar(*ctx, 4, signExtendWord(info.object)); // daddu a0,s0,zero
        ::ga2::store<uint64_t>(frameSp + 8u, scalar(*ctx, 31)); // Guard branch delay slot.

        if (guard == 0)
        {
            const uint32_t jalPc = entryPc + 0x24u;
            const uint32_t continuation = jalPc + 8u;
            putScalar(*ctx, 5, signExtendWord(info.name)); // LUI/ADDIU delay slot is complete at dispatch.
            putScalar(*ctx, 31, signExtendWord(continuation));
            ctx->branch_pc = jalPc;
            ctx->pc = kAddr___user_type_info___user_type_info;
            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            const uint64_t epoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
            __user_type_info___user_type_info(info.object, info.name);
            // Stock C05574 returns with its vtable pointer in v0.
            putScalar(*ctx, 2, signExtendWord(::ga2::field<uint32_t>(gptr<void>(info.object), 4)));
            ctx->branch_pc = kAddr___user_type_info___user_type_info;
            ctx->pc = continuation;
            // Stock re-enters this initializer through a separate dispatcher pass after the JAL parks.
            if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            ctx = ::ga2::g_env.ctx;
        }

        // The caller's epilogue overwrites v0 with s0, restores s0/ra, and returns with sp restored.
        putScalar(*ctx, 2, signExtendWord(info.object));
        putScalar(*ctx, 16, ::ga2::load<uint64_t>(frameSp));
        putScalar(*ctx, 31, ::ga2::load<uint64_t>(frameSp + 8u));
        putScalar(*ctx, 29, signExtendWord(entrySp));
        ctx->branch_pc = entryPc + 0x38u;
        ctx->pc = static_cast<uint32_t>(scalar(*ctx, 31));
        return gptr<void>(info.object);
    }
}
// orig zettai 0x0027d9a8, mugen-1 0x00299508, mugen-2 0x0027f468, eigou-1 0x002a6288, eigou-2 0x0029a588; cluster C06065
// Initializes __tf6CScene; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_CSceneTypeInfo()
{
    return initializeTypeInfo(kScene, kAddr_Common_CSceneTypeInfo);
}

// orig zettai 0x00298360, mugen-1 0x002b4818, mugen-2 0x00299e70, eigou-1 0x002c2888, eigou-2 0x002b5898; cluster C06654
// Initializes __tf9type_info; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_TypeInfoTypeInfo()
{
    return initializeTypeInfo(kTypeInfo, kAddr_Common_TypeInfoTypeInfo);
}

// orig zettai 0x00286300, mugen-1 0x002a2160, mugen-2 0x00287dc0, eigou-1 0x002af0b0, eigou-2 0x002a31e0; cluster C06269
// Initializes __tf14COmakePageBase; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_OmakePageBaseTypeInfo()
{
    return initializeTypeInfo(kOmakePageBase, kAddr_Common_OmakePageBaseTypeInfo);
}

// orig zettai 0x002900f0, mugen-1 0x002ac628, mugen-2 0x00291c00, eigou-1 0x002ba670, eigou-2 0x002ad6a8; cluster C06492
// Initializes __tfQ211CSLGManager11IModeUpdate; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_SlgModeUpdateTypeInfo()
{
    return initializeTypeInfo(kSlgModeUpdate, kAddr_Common_SlgModeUpdateTypeInfo);
}

// orig zettai 0x00285d00, mugen-1 0x002a1b60, mugen-2 0x002877c0, eigou-1 0x002ae8e0, eigou-2 0x002a2be0; cluster C06247
// Initializes __tf14CConfigWinBase; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_ConfigWinBaseTypeInfo()
{
    return initializeTypeInfo(kConfigWinBase, kAddr_Common_ConfigWinBaseTypeInfo);
}

// orig zettai 0x00281040, mugen-1 0x0029cba0, mugen-2 0x00282b00, eigou-1 0x002a9920, eigou-2 0x0029dc20; cluster C06139
// Initializes __tf8CDrawObj; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_DrawObjTypeInfo()
{
    return initializeTypeInfo(kDrawObj, kAddr_Common_DrawObjTypeInfo);
}

// orig zettai 0x002941f8, mugen-1 0x002b06a8, mugen-2 0x00295d08, eigou-1 0x002be6f0, eigou-2 0x002b1728; cluster C06572
// Initializes __tfQ27AdvMode14CAdvEffectBase; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_AdvEffectBaseTypeInfo()
{
    return initializeTypeInfo(kAdvEffectBase, kAddr_Common_AdvEffectBaseTypeInfo);
}

// orig zettai 0x002804c0, mugen-1 0x0029c020, mugen-2 0x00281f80, eigou-1 0x002a8da0, eigou-2 0x0029d0a0; cluster C06124
// Initializes __tf8CIdxRead from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06124()
{
    return initializeTypeInfo(kRepeatC06124, kAddr_Common_TypeInfo_C06124);
}

// orig zettai 0x002805e0, mugen-1 0x0029c140, mugen-2 0x002820a0, eigou-1 0x002a8ec0, eigou-2 0x0029d1c0; cluster C06129
// Initializes __tft10CSingleton1Z10CFramework from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06129()
{
    return initializeTypeInfo(kRepeatC06129, kAddr_Common_TypeInfo_C06129);
}

// orig zettai 0x00283918, mugen-1 0x0029f478, mugen-2 0x002853d8, eigou-1 0x002ac1f8, eigou-2 0x002a04f8; cluster C06176
// Initializes __tft10CSingleton1Zt13CReferManager1Z4CAxo from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06176()
{
    return initializeTypeInfo(kRepeatC06176, kAddr_Common_TypeInfo_C06176);
}

// orig zettai 0x00283958, mugen-1 0x0029f4b8, mugen-2 0x00285418, eigou-1 0x002ac238, eigou-2 0x002a0538; cluster C06177
// Initializes __tft10CSingleton1Zt13CReferManager1Z4CAmt from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06177()
{
    return initializeTypeInfo(kRepeatC06177, kAddr_Common_TypeInfo_C06177);
}

// orig zettai 0x00283c08, mugen-1 0x0029f9a0, mugen-2 0x002856c8, eigou-1 0x002ac720, eigou-2 0x002a0a20; cluster C06190
// Initializes __tft10CSingleton1Z13CMovieManager from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06190()
{
    return initializeTypeInfo(kRepeatC06190, kAddr_Common_TypeInfo_C06190);
}

// orig zettai 0x00283c98, mugen-1 0x0029fa30, mugen-2 0x00285758, eigou-1 0x002ac7b0, eigou-2 0x002a0ab0; cluster C06192
// Initializes __tft10CSingleton1Z18CPadVibrateManager from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06192()
{
    return initializeTypeInfo(kRepeatC06192, kAddr_Common_TypeInfo_C06192);
}

// orig zettai 0x002846d0, mugen-1 0x002a0468, mugen-2 0x00286190, eigou-1 0x002ad1e8, eigou-2 0x002a14e8; cluster C06201
// Initializes __tf22CScreamSoundServiceMng from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06201()
{
    return initializeTypeInfo(kRepeatC06201, kAddr_Common_TypeInfo_C06201);
}

// orig zettai 0x002859f0, mugen-1 0x002a1800, mugen-2 0x002874b0, eigou-1 0x002ae580, eigou-2 0x002a2880; cluster C06237
// Initializes __tf13CSceneFactory from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06237()
{
    return initializeTypeInfo(kRepeatC06237, kAddr_Common_TypeInfo_C06237);
}

// orig zettai 0x0028b208, mugen-1 0x002a7498, mugen-2 0x0028cd18, eigou-1 0x002b5348, eigou-2 0x002a8518; cluster C06378
// Initializes __tft10CSingleton1Zt13CReferManager1Z11CIdxReadObj from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06378()
{
    return initializeTypeInfo(kRepeatC06378, kAddr_Common_TypeInfo_C06378);
}

// orig zettai 0x0028b248, mugen-1 0x002a74d8, mugen-2 0x0028cd58, eigou-1 0x002b5388, eigou-2 0x002a8558; cluster C06379
// Initializes __tft10CSingleton1Zt13CReferManager1ZQ218CSLGModelCollision16CSLGModelColData from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06379()
{
    return initializeTypeInfo(kRepeatC06379, kAddr_Common_TypeInfo_C06379);
}

// orig zettai 0x0028b5c8, mugen-1 0x002a7858, mugen-2 0x0028d0d8, eigou-1 0x002b5708, eigou-2 0x002a88d8; cluster C06402
// Initializes __tf9ISLGModel from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06402()
{
    return initializeTypeInfo(kRepeatC06402, kAddr_Common_TypeInfo_C06402);
}

// orig zettai 0x0028f3c8, mugen-1 0x002ab928, mugen-2 0x00290ed8, eigou-1 0x002b9970, eigou-2 0x002ac9a8; cluster C06464
// Initializes __tft10CSingleton1Z9CUnitData from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06464()
{
    return initializeTypeInfo(kRepeatC06464, kAddr_Common_TypeInfo_C06464);
}

// orig zettai 0x00291ef0, mugen-1 0x002ae3a0, mugen-2 0x00293a00, eigou-1 0x002bc3e8, eigou-2 0x002af420; cluster C06543
// Initializes __tft10CSingleton1ZQ27AdvMode11CResourceDB from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06543()
{
    return initializeTypeInfo(kRepeatC06543, kAddr_Common_TypeInfo_C06543);
}

// orig zettai 0x00294718, mugen-1 0x002b0bc8, mugen-2 0x00296228, eigou-1 0x002bec10, eigou-2 0x002b1c48; cluster C06587
// Initializes __tft10CSingleton1ZQ27AdvMode12CIntefaceMgr from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06587()
{
    return initializeTypeInfo(kRepeatC06587, kAddr_Common_TypeInfo_C06587);
}

// orig zettai 0x00294800, mugen-1 0x002b0cb0, mugen-2 0x00296310, eigou-1 0x002becf8, eigou-2 0x002b1d30; cluster C06590
// Initializes __tft10CSingleton1ZQ27AdvMode10CEventMode from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06590()
{
    return initializeTypeInfo(kRepeatC06590, kAddr_Common_TypeInfo_C06590);
}

// orig zettai 0x00295800, mugen-1 0x002b1cb8, mugen-2 0x00297310, eigou-1 0x002bfd00, eigou-2 0x002b2d38; cluster C06609
// Initializes __tft10CSingleton1ZQ27AdvMode13CRamblingMode from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06609()
{
    return initializeTypeInfo(kRepeatC06609, kAddr_Common_TypeInfo_C06609);
}

// orig zettai 0x00295958, mugen-1 0x002b1e10, mugen-2 0x00297468, eigou-1 0x002bfe58, eigou-2 0x002b2e90; cluster C06613
// Initializes __tft10CSingleton1ZQ27AdvMode14CAdvHistoryMgr from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06613()
{
    return initializeTypeInfo(kRepeatC06613, kAddr_Common_TypeInfo_C06613);
}

// orig zettai 0x00298840, mugen-1 0x002b4cf8, mugen-2 0x0029a350, eigou-1 0x002c2d68, eigou-2 0x002b5d78; cluster C06669
// Guarded RTTI initializer for the recovered __tf9exception symbol.
gptr<void> Common_ExceptionTypeInfo()
{
    return initializeTypeInfo(kException, kAddr_Common_ExceptionTypeInfo);
}

GA2_END_DISC_NS

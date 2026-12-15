#include "ga2gen.h"
#include "runtime/ee_scheduler.h"

GA2_BEGIN_DISC_NS
namespace
{
    struct TaskType
    {
        uint32_t object, name, bases;
    };

    uint64_t reg(unsigned n)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n]));
    }

    void put(unsigned n, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], value);
    }

    void jump(uint32_t pc, uint32_t target, bool delay)
    {
        auto &ctx = *::ga2::g_env.ctx;
        put(31, pc + 8u);
        ctx.pc = target;
        if (delay)
            ctx.branch_pc = pc;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8u);
    }

    void finishCall(uint32_t pc, uint64_t epoch)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = pc;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    template<auto Parent>
    ::ga2::gptr<void> initializeTaskType(TaskType type, uint32_t entry, uint32_t parent)
    {
        const uint32_t frame = static_cast<uint32_t>(reg(29)) - 16u;
        put(29, frame);
        put(2, (type.object + 0x8000u) & 0xffff0000u);
        ::ga2::store<uint64_t>(frame, reg(16));
        put(16, type.object);
        const int32_t guard = ::ga2::load<int32_t>(type.object);
        put(3, static_cast<uint64_t>(static_cast<int64_t>(guard)));
        ::ga2::g_env.ctx->branch_pc = entry + 0x14u;
        ::ga2::store<uint64_t>(frame + 8u, reg(31));
        if (!guard)
        {
            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            uint64_t epoch = scheduler.fiberEpoch();
            jump(entry + 0x1cu, parent, false);
            put(2, Parent().addr);
            finishCall(entry + 0x24u, epoch);

            put(5, type.name);
            put(6, type.bases);
            put(4, reg(16));
            put(7, 1u);
            epoch = scheduler.fiberEpoch();
            jump(entry + 0x38u, kAddr___class_type_info___class_type_info, true);
            __class_type_info___class_type_info(reg(4), static_cast<uint32_t>(reg(5)),
                                                static_cast<uint32_t>(reg(6)), static_cast<uint32_t>(reg(7)));
            put(2, ::ga2::load<uint32_t>(type.object + 4u));
            finishCall(entry + 0x40u, epoch);
        }
        const uint32_t liveFrame = static_cast<uint32_t>(reg(29));
        put(2, reg(16));
        put(16, ::ga2::load<uint64_t>(liveFrame));
        put(31, ::ga2::load<uint64_t>(liveFrame + 8u));
        put(29, liveFrame + 16u);
        auto &ctx = *::ga2::g_env.ctx;
        ctx.pc = static_cast<uint32_t>(reg(31));
        ctx.branch_pc = entry + 0x4cu;
        ctx.in_delay_slot = false;
        return ::ga2::gptr<void>(static_cast<uint32_t>(reg(2)));
    }
}


// orig zettai 0x0027e200, mugen-1 0x00299d60, mugen-2 0x0027fcc0, eigou-1 0x002a6ae0, eigou-2 0x0029ade0; cluster C06086
// __tf14CHierarchyBase type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06086()
{
    static constexpr TaskType types[]{
        {0x00837980u, 0x002d8530u, 0x002d8548u},
        {0x005554c0u, 0x002f4d40u, 0x002f4d58u},
        {0x00839600u, 0x002da0b8u, 0x002da0d0u},
        {0x00563d40u, 0x00302fc0u, 0x00302fd8u},
        {0x00556940u, 0x002f5e40u, 0x002f5e58u},
    };
    return initializeTaskType<&__tft13CListItemBase1Z12tagHIERARCHY_C06104>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06086, kAddr___tft13CListItemBase1Z12tagHIERARCHY_C06104);
}

// orig zettai 0x00285ca8, mugen-1 0x002a1b08, mugen-2 0x00287768, eigou-1 0x002ae888, eigou-2 0x002a2b88; cluster C06246
// __tft13CDelegateTask1Z13CScene_Config type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06246()
{
    static constexpr TaskType types[]{
        {0x00838b38u, 0x002dd688u, 0x002dd6b0u},
        {0x00556688u, 0x002fa0f8u, 0x002fa120u},
        {0x0083a7b8u, 0x002df288u, 0x002df2b0u},
        {0x00564f08u, 0x00308368u, 0x00308390u},
        {0x00557b08u, 0x002fb428u, 0x002fb450u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06246, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00285ff0, mugen-1 0x002a1e50, mugen-2 0x00287ab0, eigou-1 0x002aec70, eigou-2 0x002a2ed0; cluster C06261
// __tft13CDelegateTask1Z12CScene_Omake type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06261()
{
    static constexpr TaskType types[]{
        {0x00838b98u, 0x002dda28u, 0x002dda50u},
        {0x005566e8u, 0x002fa4d8u, 0x002fa500u},
        {0x0083a818u, 0x002df5d8u, 0x002df600u},
        {0x00564f88u, 0x00308888u, 0x003088b0u},
        {0x00557b68u, 0x002fb7d0u, 0x002fb7f8u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06261, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00286500, mugen-1 0x002a2360, mugen-2 0x00287fc0, eigou-1 0x002af2b0, eigou-2 0x002a33e0; cluster C06279
// __tft13CDelegateTask1Z10CScene_Adv type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06279()
{
    static constexpr TaskType types[]{
        {0x00838bd8u, 0x002ddbc8u, 0x002ddbe8u},
        {0x00556728u, 0x002fa6b0u, 0x002fa6d0u},
        {0x0083a858u, 0x002df778u, 0x002df798u},
        {0x00564fc8u, 0x00308a98u, 0x00308ab8u},
        {0x00557ba8u, 0x002fb9c8u, 0x002fb9e8u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06279, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00286670, mugen-1 0x002a24d0, mugen-2 0x00288130, eigou-1 0x002af420, eigou-2 0x002a3550; cluster C06283
// __tf14CAngelSelector type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06283()
{
    static constexpr TaskType types[]{
        {0x00838c08u, 0x002dde58u, 0x002dde70u},
        {0x00556758u, 0x002fa948u, 0x002fa960u},
        {0x0083a888u, 0x002dfa08u, 0x002dfa20u},
        {0x00564ff8u, 0x00308d50u, 0x00308d68u},
        {0x00557bd8u, 0x002fbc58u, 0x002fbc70u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06283, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00286700, mugen-1 0x002a2560, mugen-2 0x002881c0, eigou-1 0x002af4b0, eigou-2 0x002a35e0; cluster C06285
// __tft13CDelegateTask1Z18CScene_AngelSelect type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06285()
{
    static constexpr TaskType types[]{
        {0x00838c18u, 0x002dde78u, 0x002ddea0u},
        {0x00556768u, 0x002fa968u, 0x002fa990u},
        {0x0083a898u, 0x002dfa28u, 0x002dfa50u},
        {0x00565008u, 0x00308d70u, 0x00308d98u},
        {0x00557be8u, 0x002fbc78u, 0x002fbca0u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06285, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00286e08, mugen-1 0x002a2e38, mugen-2 0x00288918, eigou-1 0x002afd88, eigou-2 0x002a3eb8; cluster C06307
// __tf8CObjBase type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06307()
{
    static constexpr TaskType types[]{
        {0x00838c98u, 0x002deba8u, 0x002debb8u},
        {0x00556808u, 0x002fb8d0u, 0x002fb8e0u},
        {0x0083a928u, 0x002e0850u, 0x002e0860u},
        {0x005650a8u, 0x00309c80u, 0x00309c90u},
        {0x00557c88u, 0x002fcce8u, 0x002fccf8u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06307, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00286ef8, mugen-1 0x002a2f28, mugen-2 0x00288a08, eigou-1 0x002afe78, eigou-2 0x002a3fa8; cluster C06309
// __tf9CSnapMenu type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06309()
{
    static constexpr TaskType types[]{
        {0x00838cb8u, 0x002dec30u, 0x002dec40u},
        {0x00556828u, 0x002fb940u, 0x002fb950u},
        {0x0083a948u, 0x002e08d8u, 0x002e08e8u},
        {0x005650c8u, 0x00309cf0u, 0x00309d00u},
        {0x00557ca8u, 0x002fcd58u, 0x002fcd68u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06309, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00286f50, mugen-1 0x002a2f80, mugen-2 0x00288a60, eigou-1 0x002afed0, eigou-2 0x002a4000; cluster C06310
// __tf8CSysMenu type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06310()
{
    static constexpr TaskType types[]{
        {0x00838cc8u, 0x002dec78u, 0x002dec88u},
        {0x00556838u, 0x002fb990u, 0x002fb9a0u},
        {0x0083a958u, 0x002e0920u, 0x002e0930u},
        {0x005650d8u, 0x00309d40u, 0x00309d50u},
        {0x00557cb8u, 0x002fcda8u, 0x002fcdb8u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06310, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00286fa8, mugen-1 0x002a2fd8, mugen-2 0x00288ab8, eigou-1 0x002aff28, eigou-2 0x002a4058; cluster C06311
// __tf10CSysDialog type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06311()
{
    static constexpr TaskType types[]{
        {0x00838cd8u, 0x002decd0u, 0x002dece0u},
        {0x00556848u, 0x002fb9e8u, 0x002fb9f8u},
        {0x0083a968u, 0x002e0978u, 0x002e0988u},
        {0x005650e8u, 0x00309d98u, 0x00309da8u},
        {0x00557cc8u, 0x002fce00u, 0x002fce10u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06311, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x0028e968, mugen-1 0x002aaea0, mugen-2 0x00290478, eigou-1 0x002b8ec8, eigou-2 0x002abf20; cluster C06447
// __tf13COCTrickFlyer type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06447()
{
    static constexpr TaskType types[]{
        {0x00838dd8u, 0x002e0e50u, 0x002e0e60u},
        {0x00556948u, 0x002fe150u, 0x002fe160u},
        {0x0083aa68u, 0x002e2af0u, 0x002e2b00u},
        {0x005651e8u, 0x0030c7a0u, 0x0030c7b0u},
        {0x00557dc8u, 0x002ff580u, 0x002ff590u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06447, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x002907b0, mugen-1 0x002accd8, mugen-2 0x002922c0, eigou-1 0x002bad20, eigou-2 0x002add58; cluster C06516
// __tf13COCKungFuClaw type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06516()
{
    static constexpr TaskType types[]{
        {0x00838f58u, 0x002e4248u, 0x002e4258u},
        {0x00556aa8u, 0x00301318u, 0x00301328u},
        {0x0083abe8u, 0x002e5ee8u, 0x002e5ef8u},
        {0x00565348u, 0x0030f920u, 0x0030f930u},
        {0x00557f28u, 0x00302748u, 0x00302758u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06516, kAddr___tf9CTaskBase_C06090);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002acd38, eigou-1 0x002bad80, eigou-2 0x002addb8; cluster C06517
// __tf12CSlgAdvanced type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06517()
{
    static constexpr TaskType types[]{
        {},
        {0x00556ab8u, 0x003019b8u, 0x003019c8u},
        {},
        {0x00565358u, 0x00310028u, 0x00310038u},
        {0x00557f38u, 0x00302de8u, 0x00302df8u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06517, kAddr___tf9CTaskBase_C06090);
}
#endif

// orig zettai 0x002936c8, mugen-1 0x002afb78, mugen-2 0x002951d8, eigou-1 0x002bdbc0, eigou-2 0x002b0bf8; cluster C06554
// __tfQ27AdvMode11CBalloonWin type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06554()
{
    static constexpr TaskType types[]{
        {0x00838f78u, 0x002e4688u, 0x002e46a0u},
        {0x00556ad8u, 0x00301d58u, 0x00301d70u},
        {0x0083ac08u, 0x002e6328u, 0x002e6340u},
        {0x00565378u, 0x003103c8u, 0x003103e0u},
        {0x00557f58u, 0x00303188u, 0x003031a0u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06554, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00293720, mugen-1 0x002afbd0, mugen-2 0x00295230, eigou-1 0x002bdc18, eigou-2 0x002b0c50; cluster C06555
// __tfQ27AdvMode9CGuideWin type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06555()
{
    static constexpr TaskType types[]{
        {0x00838f88u, 0x002e4ad8u, 0x002e4af0u},
        {0x00556ae8u, 0x003021a8u, 0x003021c0u},
        {0x0083ac18u, 0x002e6778u, 0x002e6790u},
        {0x00565388u, 0x00310920u, 0x00310938u},
        {0x00557f68u, 0x003035d8u, 0x003035f0u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06555, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00293778, mugen-1 0x002afc28, mugen-2 0x00295288, eigou-1 0x002bdc70, eigou-2 0x002b0ca8; cluster C06556
// __tfQ27AdvMode11CPlaceBoard type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06556()
{
    static constexpr TaskType types[]{
        {0x00838f98u, 0x002e4b18u, 0x002e4b30u},
        {0x00556af8u, 0x003021e8u, 0x00302200u},
        {0x0083ac28u, 0x002e67b8u, 0x002e67d0u},
        {0x00565398u, 0x00310960u, 0x00310978u},
        {0x00557f78u, 0x00303618u, 0x00303630u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06556, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00293848, mugen-1 0x002afcf8, mugen-2 0x00295358, eigou-1 0x002bdd40, eigou-2 0x002b0d78; cluster C06558
// __tfQ27AdvMode6CBgMgr type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06558()
{
    static constexpr TaskType types[]{
        {0x00838fa8u, 0x002e4d28u, 0x002e4d40u},
        {0x00556b08u, 0x003023f8u, 0x00302410u},
        {0x0083ac38u, 0x002e69c8u, 0x002e69e0u},
        {0x005653a8u, 0x00310b70u, 0x00310b88u},
        {0x00557f88u, 0x00303828u, 0x00303840u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06558, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00293990, mugen-1 0x002afe40, mugen-2 0x002954a0, eigou-1 0x002bde88, eigou-2 0x002b0ec0; cluster C06561
// __tfQ27AdvMode14CEventCharaMgr type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06561()
{
    static constexpr TaskType types[]{
        {0x00838fb8u, 0x002e4d50u, 0x002e4d70u},
        {0x00556b18u, 0x00302420u, 0x00302440u},
        {0x0083ac48u, 0x002e69f0u, 0x002e6a10u},
        {0x005653b8u, 0x00310b98u, 0x00310bb8u},
        {0x00557f98u, 0x00303850u, 0x00303870u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06561, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00293f58, mugen-1 0x002b0408, mugen-2 0x00295a68, eigou-1 0x002be450, eigou-2 0x002b1488; cluster C06564
// __tfQ27AdvMode13CAdvEffectMgr type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06564()
{
    static constexpr TaskType types[]{
        {0x00838fc8u, 0x002e4de0u, 0x002e4e00u},
        {0x00556b28u, 0x003024b0u, 0x003024d0u},
        {0x0083ac58u, 0x002e6a80u, 0x002e6aa0u},
        {0x005653c8u, 0x00310c28u, 0x00310c48u},
        {0x00557fa8u, 0x003038e0u, 0x00303900u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06564, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x002943b8, mugen-1 0x002b0868, mugen-2 0x00295ec8, eigou-1 0x002be8b0, eigou-2 0x002b18e8; cluster C06578
// __tfQ27AdvMode9CAdvSeMgr type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06578()
{
    static constexpr TaskType types[]{
        {0x00839008u, 0x002e5040u, 0x002e5058u},
        {0x00556b68u, 0x00302710u, 0x00302728u},
        {0x0083ac98u, 0x002e6ce0u, 0x002e6cf8u},
        {0x00565408u, 0x00310e88u, 0x00310ea0u},
        {0x00557fe8u, 0x00303b40u, 0x00303b58u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06578, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00294410, mugen-1 0x002b08c0, mugen-2 0x00295f20, eigou-1 0x002be908, eigou-2 0x002b1940; cluster C06579
// __tfQ27AdvMode15CAdvTextDispMgr type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06579()
{
    static constexpr TaskType types[]{
        {0x00839018u, 0x002e5060u, 0x002e5080u},
        {0x00556b78u, 0x00302730u, 0x00302750u},
        {0x0083aca8u, 0x002e6d00u, 0x002e6d20u},
        {0x00565418u, 0x00310ea8u, 0x00310ec8u},
        {0x00557ff8u, 0x00303b60u, 0x00303b80u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06579, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x002944e0, mugen-1 0x002b0990, mugen-2 0x00295ff0, eigou-1 0x002be9d8, eigou-2 0x002b1a10; cluster C06581
// __tfQ27AdvMode8CFaceWin type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06581()
{
    static constexpr TaskType types[]{
        {0x00839028u, 0x002e50b0u, 0x002e50c8u},
        {0x00556b88u, 0x00302778u, 0x00302790u},
        {0x0083acb8u, 0x002e6d50u, 0x002e6d68u},
        {0x00565428u, 0x00310ef0u, 0x00310f08u},
        {0x00558008u, 0x00303ba8u, 0x00303bc0u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06581, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00294538, mugen-1 0x002b09e8, mugen-2 0x00296048, eigou-1 0x002bea30, eigou-2 0x002b1a68; cluster C06582
// __tfQ27AdvMode7CMsgWin type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06582()
{
    static constexpr TaskType types[]{
        {0x00839038u, 0x002e5178u, 0x002e5190u},
        {0x00556b98u, 0x00302848u, 0x00302860u},
        {0x0083acc8u, 0x002e6e18u, 0x002e6e30u},
        {0x00565438u, 0x00310fc8u, 0x00310fe0u},
        {0x00558018u, 0x00303c78u, 0x00303c90u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06582, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00294590, mugen-1 0x002b0a40, mugen-2 0x002960a0, eigou-1 0x002bea88, eigou-2 0x002b1ac0; cluster C06583
// __tfQ27AdvMode7CLogWin type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06583()
{
    static constexpr TaskType types[]{
        {0x00839048u, 0x002e5208u, 0x002e5220u},
        {0x00556ba8u, 0x003028d8u, 0x003028f0u},
        {0x0083acd8u, 0x002e6ea8u, 0x002e6ec0u},
        {0x00565448u, 0x00311058u, 0x00311070u},
        {0x00558028u, 0x00303d08u, 0x00303d20u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06583, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x002945e8, mugen-1 0x002b0a98, mugen-2 0x002960f8, eigou-1 0x002beae0, eigou-2 0x002b1b18; cluster C06584
// __tfQ27AdvMode11CRmbInfoWin type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06584()
{
    static constexpr TaskType types[]{
        {0x00839058u, 0x002e5248u, 0x002e5260u},
        {0x00556bb8u, 0x00302918u, 0x00302930u},
        {0x0083ace8u, 0x002e6ee8u, 0x002e6f00u},
        {0x00565458u, 0x00311098u, 0x003110b0u},
        {0x00558038u, 0x00303d48u, 0x00303d60u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06584, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00294660, mugen-1 0x002b0b10, mugen-2 0x00296170, eigou-1 0x002beb58, eigou-2 0x002b1b90; cluster C06585
// __tfQ27AdvMode9CEyeCatch type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06585()
{
    static constexpr TaskType types[]{
        {0x00839068u, 0x002e52e0u, 0x002e52f8u},
        {0x00556bc8u, 0x003029b8u, 0x003029d0u},
        {0x0083acf8u, 0x002e6f80u, 0x002e6f98u},
        {0x00565468u, 0x00311138u, 0x00311150u},
        {0x00558048u, 0x00303de8u, 0x00303e00u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06585, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x002947a8, mugen-1 0x002b0c58, mugen-2 0x002962b8, eigou-1 0x002beca0, eigou-2 0x002b1cd8; cluster C06589
// __tft13CDelegateTask1ZQ27AdvMode10CEventMode type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06589()
{
    static constexpr TaskType types[]{
        {0x00839098u, 0x002e54d0u, 0x002e5500u},
        {0x00556bf8u, 0x00302ba8u, 0x00302bd8u},
        {0x0083ad28u, 0x002e7170u, 0x002e71a0u},
        {0x00565498u, 0x00311328u, 0x00311358u},
        {0x00558078u, 0x00303fd8u, 0x00304008u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06589, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00294908, mugen-1 0x002b0db8, mugen-2 0x00296418, eigou-1 0x002bee00, eigou-2 0x002b1e38; cluster C06593
// __tfQ27AdvMode12CRamblingObj type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06593()
{
    static constexpr TaskType types[]{
        {0x008390b8u, 0x002e5888u, 0x002e58a8u},
        {0x00556c18u, 0x00302f88u, 0x00302fa8u},
        {0x0083ad48u, 0x002e7528u, 0x002e7548u},
        {0x005654b8u, 0x003117c8u, 0x003117e8u},
        {0x00558098u, 0x00304408u, 0x00304428u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06593, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x002957a8, mugen-1 0x002b1c60, mugen-2 0x002972b8, eigou-1 0x002bfca8, eigou-2 0x002b2ce0; cluster C06608
// __tft13CDelegateTask1ZQ27AdvMode13CRamblingMode type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06608()
{
    static constexpr TaskType types[]{
        {0x00839390u, 0x002e5e20u, 0x002e5e50u},
        {0x00556f50u, 0x003035b0u, 0x003035e0u},
        {0x0083b020u, 0x002e7ac0u, 0x002e7af0u},
        {0x005657f0u, 0x00311df0u, 0x00311e20u},
        {0x005583d0u, 0x00304a30u, 0x00304a60u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06608, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00295998, mugen-1 0x002b1e50, mugen-2 0x002974a8, eigou-1 0x002bfe98, eigou-2 0x002b2ed0; cluster C06614
// __tfQ27AdvMode8CAdvCtrl type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06614()
{
    static constexpr TaskType types[]{
        {0x008393c0u, 0x002e60c8u, 0x002e60e0u},
        {0x00556f80u, 0x00303858u, 0x00303870u},
        {0x0083b050u, 0x002e7d68u, 0x002e7d80u},
        {0x00565820u, 0x003120a0u, 0x003120b8u},
        {0x00558400u, 0x00304ce0u, 0x00304cf8u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06614, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00295a88, mugen-1 0x002b1f40, mugen-2 0x00297598, eigou-1 0x002bff88, eigou-2 0x002b2fc0; cluster C06616
// __tfQ27AdvMode10CSimViewer type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06616()
{
    static constexpr TaskType types[]{
        {0x008393d0u, 0x002e6100u, 0x002e6118u},
        {0x00556f90u, 0x00303890u, 0x003038a8u},
        {0x0083b060u, 0x002e7da0u, 0x002e7db8u},
        {0x00565830u, 0x003120d8u, 0x003120f0u},
        {0x00558410u, 0x00304d18u, 0x00304d30u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06616, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00296140, mugen-1 0x002b25f8, mugen-2 0x00297c50, eigou-1 0x002c0640, eigou-2 0x002b3678; cluster C06620
// __tfQ27AdvMode14CDebugMenuBase type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06620()
{
    static constexpr TaskType types[]{
        {0x008393f0u, 0x002e6208u, 0x002e6228u},
        {0x00556fb0u, 0x00303998u, 0x003039b8u},
        {0x0083b080u, 0x002e7ea8u, 0x002e7ec8u},
        {0x00565850u, 0x003121e0u, 0x00312200u},
        {0x00558430u, 0x00304e20u, 0x00304e40u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06620, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00296f70, mugen-1 0x002b3428, mugen-2 0x00298a80, eigou-1 0x002c1498, eigou-2 0x002b44a8; cluster C06635
// __tfQ27AdvMode11CMatPlayMgr type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06635()
{
    static constexpr TaskType types[]{
        {0x00839410u, 0x002e6478u, 0x002e6490u},
        {0x00556fd0u, 0x00303c08u, 0x00303c20u},
        {0x0083b0a0u, 0x002e8118u, 0x002e8130u},
        {0x00565870u, 0x00312468u, 0x00312480u},
        {0x00558450u, 0x00305098u, 0x003050b0u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06635, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00296fc8, mugen-1 0x002b3480, mugen-2 0x00298ad8, eigou-1 0x002c14f0, eigou-2 0x002b4500; cluster C06636
// __tfQ27AdvMode9CRmbPhase type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06636()
{
    static constexpr TaskType types[]{
        {0x00839420u, 0x002e64c8u, 0x002e64e0u},
        {0x00556fe0u, 0x00303c58u, 0x00303c70u},
        {0x0083b0b0u, 0x002e8168u, 0x002e8180u},
        {0x00565880u, 0x003124b8u, 0x003124d0u},
        {0x00558460u, 0x003050e8u, 0x00305100u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06636, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00297020, mugen-1 0x002b34d8, mugen-2 0x00298b30, eigou-1 0x002c1548, eigou-2 0x002b4558; cluster C06637
// __tfQ27AdvMode15CThumbnailMaker type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06637()
{
    static constexpr TaskType types[]{
        {0x00839430u, 0x002e6538u, 0x002e6558u},
        {0x00556ff0u, 0x00303cc8u, 0x00303ce8u},
        {0x0083b0c0u, 0x002e81d8u, 0x002e81f8u},
        {0x00565890u, 0x00312528u, 0x00312548u},
        {0x00558470u, 0x00305158u, 0x00305178u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06637, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00298280, mugen-1 0x002b4738, mugen-2 0x00299d90, eigou-1 0x002c27a8, eigou-2 0x002b57b8; cluster C06651
// __tfQ27AdvMode10CEndingMgr type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06651()
{
    static constexpr TaskType types[]{
        {0x00839440u, 0x002e6940u, 0x002e6958u},
        {0x00557000u, 0x003040d0u, 0x003040e8u},
        {0x0083b0d0u, 0x002e85e0u, 0x002e85f8u},
        {0x005658a0u, 0x00312938u, 0x00312950u},
        {0x00558480u, 0x00305560u, 0x00305578u},
    };
    return initializeTaskType<&__tf9CTaskBase_C06090>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06651, kAddr___tf9CTaskBase_C06090);
}

// orig zettai 0x00286e80, mugen-1 0x002a2eb0, mugen-2 0x00288990, eigou-1 0x002afe00, eigou-2 0x002a3f30; cluster C06308
// __tf10CObj3dBase type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06308()
{
    static constexpr TaskType types[]{
        {0x00838ca8u, 0x002debc0u, 0x002debd0u},
        {0x00556818u, 0x002fb8e8u, 0x002fb8f8u},
        {0x0083a938u, 0x002e0868u, 0x002e0878u},
        {0x005650b8u, 0x00309c98u, 0x00309ca8u},
        {0x00557c98u, 0x002fcd00u, 0x002fcd10u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06308, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x00289c18, mugen-1 0x002a5d00, mugen-2 0x0028b728, eigou-1 0x002b39b8, eigou-2 0x002a6d80; cluster C06349
// __tf11CSLGManager type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06349()
{
    static constexpr TaskType types[]{
        {0x00838cf8u, 0x002dffe8u, 0x002dfff8u},
        {0x00556868u, 0x002fd250u, 0x002fd260u},
        {0x0083a988u, 0x002e1c88u, 0x002e1c98u},
        {0x00565108u, 0x0030b878u, 0x0030b888u},
        {0x00557ce8u, 0x002fe680u, 0x002fe690u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06349, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x0028a108, mugen-1 0x002a63b0, mugen-2 0x0028bc18, eigou-1 0x002b4150, eigou-2 0x002a7430; cluster C06359
// __tf13CSLGCGManTask type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06359()
{
    static constexpr TaskType types[]{
        {0x00838ce8u, 0x002e0018u, 0x002e0028u},
        {0x00556858u, 0x002fd280u, 0x002fd290u},
        {0x0083a978u, 0x002e1cb8u, 0x002e1cc8u},
        {0x005650f8u, 0x0030b8a8u, 0x0030b8b8u},
        {0x00557cd8u, 0x002fe6b0u, 0x002fe6c0u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06359, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x0028b288, mugen-1 0x002a7518, mugen-2 0x0028cd98, eigou-1 0x002b53c8, eigou-2 0x002a8598; cluster C06380
// __tf7CSlgObj type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06380()
{
    static constexpr TaskType types[]{
        {0x00838d38u, 0x002e00f0u, 0x002e0100u},
        {0x005568a8u, 0x002fd3e0u, 0x002fd3f0u},
        {0x0083a9c8u, 0x002e1d90u, 0x002e1da0u},
        {0x00565148u, 0x0030ba10u, 0x0030ba20u},
        {0x00557d28u, 0x002fe810u, 0x002fe820u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06380, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x0028d620, mugen-1 0x002a98b0, mugen-2 0x0028f130, eigou-1 0x002b7870, eigou-2 0x002aa930; cluster C06424
// __tf14CSLGEffectFlip type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06424()
{
    static constexpr TaskType types[]{
        {0x00838d58u, 0x002e02f8u, 0x002e0310u},
        {0x005568c8u, 0x002fd5e8u, 0x002fd600u},
        {0x0083a9e8u, 0x002e1f98u, 0x002e1fb0u},
        {0x00565168u, 0x0030bc18u, 0x0030bc30u},
        {0x00557d48u, 0x002fea18u, 0x002fea30u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06424, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x0028df68, mugen-1 0x002aa1f8, mugen-2 0x0028fa78, eigou-1 0x002b81b8, eigou-2 0x002ab278; cluster C06430
// __tf15CSLGTBoxManager type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06430()
{
    static constexpr TaskType types[]{
        {0x00838d78u, 0x002e05c0u, 0x002e05d8u},
        {0x005568e8u, 0x002fd8c8u, 0x002fd8e0u},
        {0x0083aa08u, 0x002e2260u, 0x002e2278u},
        {0x00565188u, 0x0030bef8u, 0x0030bf10u},
        {0x00557d68u, 0x002fecf8u, 0x002fed10u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06430, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x0028e018, mugen-1 0x002aa2a8, mugen-2 0x0028fb28, eigou-1 0x002b8268, eigou-2 0x002ab328; cluster C06431
// __tf9CThruster type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06431()
{
    static constexpr TaskType types[]{
        {0x00838d88u, 0x002e0620u, 0x002e0630u},
        {0x005568f8u, 0x002fd930u, 0x002fd940u},
        {0x0083aa18u, 0x002e22c0u, 0x002e22d0u},
        {0x00565198u, 0x0030bf60u, 0x0030bf70u},
        {0x00557d78u, 0x002fed60u, 0x002fed70u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06431, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x0028e078, mugen-1 0x002aa308, mugen-2 0x0028fb88, eigou-1 0x002b82c8, eigou-2 0x002ab388; cluster C06432
// __tf5CUnit type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06432()
{
    static constexpr TaskType types[]{
        {0x00838d98u, 0x002e06e8u, 0x002e06f0u},
        {0x00556908u, 0x002fda20u, 0x002fda28u},
        {0x0083aa28u, 0x002e2388u, 0x002e2390u},
        {0x005651a8u, 0x0030c050u, 0x0030c058u},
        {0x00557d88u, 0x002fee50u, 0x002fee58u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06432, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x0028fed8, mugen-1 0x002ac408, mugen-2 0x002919e8, eigou-1 0x002ba450, eigou-2 0x002ad488; cluster C06486
// __tf22CSLGVoiceReportManager type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06486()
{
    static constexpr TaskType types[]{
        {0x00838e98u, 0x002e2e28u, 0x002e2e48u},
        {0x005569e8u, 0x00300398u, 0x003003b8u},
        {0x0083ab28u, 0x002e4ac8u, 0x002e4ae8u},
        {0x00565288u, 0x0030e938u, 0x0030e958u},
        {0x00557e68u, 0x003017c8u, 0x003017e8u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06307>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06486, kAddr_Common_TaskTypeInfo_C06307);
}

// orig zettai 0x00296f00, mugen-1 0x002b33b8, mugen-2 0x00298a10, eigou-1 0x002c1428, eigou-2 0x002b4438; cluster C06634
// __tfQ27AdvMode9CRmbChara type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06634()
{
    static constexpr TaskType types[]{
        {0x00839400u, 0x002e63c0u, 0x002e63d8u},
        {0x00556fc0u, 0x00303b50u, 0x00303b68u},
        {0x0083b090u, 0x002e8060u, 0x002e8078u},
        {0x00565860u, 0x003123b0u, 0x003123c8u},
        {0x00558440u, 0x00304fe0u, 0x00304ff8u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06593>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06634, kAddr_Common_TaskTypeInfo_C06593);
}

// orig zettai 0x0028e718, mugen-1 0x002aabd8, mugen-2 0x00290228, eigou-1 0x002b8c00, eigou-2 0x002abc58; cluster C06442
// __tf10CUnitCrest type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06442()
{
    static constexpr TaskType types[]{
        {0x00838da8u, 0x002e0840u, 0x002e0850u},
        {0x00556918u, 0x002fdb78u, 0x002fdb88u},
        {0x0083aa38u, 0x002e24e0u, 0x002e24f0u},
        {0x005651b8u, 0x0030c1c0u, 0x0030c1d0u},
        {0x00557d98u, 0x002fefa8u, 0x002fefb8u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06432>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06442, kAddr_Common_TaskTypeInfo_C06432);
}

// orig zettai 0x0028f108, mugen-1 0x002ab668, mugen-2 0x00290c18, eigou-1 0x002b9690, eigou-2 0x002ac6e8; cluster C06458
// __tf11CUnitFriend type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06458()
{
    static constexpr TaskType types[]{
        {0x00838e38u, 0x002e1230u, 0x002e1240u},
        {0x005569a8u, 0x002fe4f8u, 0x002fe508u},
        {0x0083aac8u, 0x002e2ed0u, 0x002e2ee0u},
        {0x00565248u, 0x0030cb50u, 0x0030cb60u},
        {0x00557e28u, 0x002ff928u, 0x002ff938u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06432>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06458, kAddr_Common_TaskTypeInfo_C06432);
}

// orig zettai 0x0028f160, mugen-1 0x002ab6c0, mugen-2 0x00290c70, eigou-1 0x002b96e8, eigou-2 0x002ac740; cluster C06459
// __tf10CUnitEnemy type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06459()
{
    static constexpr TaskType types[]{
        {0x00838e48u, 0x002e1280u, 0x002e1290u},
        {0x005569b8u, 0x002fe510u, 0x002fe520u},
        {0x0083aad8u, 0x002e2f20u, 0x002e2f30u},
        {0x00565258u, 0x0030cb70u, 0x0030cb80u},
        {0x00557e38u, 0x002ff940u, 0x002ff950u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06432>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06459, kAddr_Common_TaskTypeInfo_C06432);
}

// orig zettai 0x0028e800, mugen-1 0x002aacf0, mugen-2 0x00290310, eigou-1 0x002b8d18, eigou-2 0x002abd70; cluster C06444
// __tf12CUnitCrestPC type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06444()
{
    static constexpr TaskType types[]{
        {0x00838db8u, 0x002e0948u, 0x002e0958u},
        {0x00556928u, 0x002fdc58u, 0x002fdc68u},
        {0x0083aa48u, 0x002e25e8u, 0x002e25f8u},
        {0x005651c8u, 0x0030c2a8u, 0x0030c2b8u},
        {0x00557da8u, 0x002ff088u, 0x002ff098u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06442>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06444, kAddr_Common_TaskTypeInfo_C06442);
}

// orig zettai 0x0028e910, mugen-1 0x002aae48, mugen-2 0x00290420, eigou-1 0x002b8e70, eigou-2 0x002abec8; cluster C06446
// __tf13CUnitOldCrest type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06446()
{
    static constexpr TaskType types[]{
        {0x00838dc8u, 0x002e09a8u, 0x002e09b8u},
        {0x00556938u, 0x002fdc88u, 0x002fdc98u},
        {0x0083aa58u, 0x002e2648u, 0x002e2658u},
        {0x005651d8u, 0x0030c2d8u, 0x0030c2e8u},
        {0x00557db8u, 0x002ff0b8u, 0x002ff0c8u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06442>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06446, kAddr_Common_TaskTypeInfo_C06442);
}

// orig zettai 0x0028ec38, mugen-1 0x002ab170, mugen-2 0x00290748, eigou-1 0x002b9198, eigou-2 0x002ac1f0; cluster C06449
// __tf12CUnitOCTrick type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06449()
{
    static constexpr TaskType types[]{
        {0x00838de8u, 0x002e0e90u, 0x002e0ea0u},
        {0x00556958u, 0x002fe190u, 0x002fe1a0u},
        {0x0083aa78u, 0x002e2b30u, 0x002e2b40u},
        {0x005651f8u, 0x0030c7e0u, 0x0030c7f0u},
        {0x00557dd8u, 0x002ff5c0u, 0x002ff5d0u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06446>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06449, kAddr_Common_TaskTypeInfo_C06446);
}

// orig zettai 0x0028ecf8, mugen-1 0x002ab230, mugen-2 0x00290808, eigou-1 0x002b9258, eigou-2 0x002ac2b0; cluster C06452
// __tf13CUnitOCKungFu type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06452()
{
    static constexpr TaskType types[]{
        {0x00838df8u, 0x002e0ea8u, 0x002e0eb8u},
        {0x00556968u, 0x002fe1a8u, 0x002fe1b8u},
        {0x0083aa88u, 0x002e2b48u, 0x002e2b58u},
        {0x00565208u, 0x0030c7f8u, 0x0030c808u},
        {0x00557de8u, 0x002ff5d8u, 0x002ff5e8u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06446>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06452, kAddr_Common_TaskTypeInfo_C06446);
}

// orig zettai 0x0028ed50, mugen-1 0x002ab288, mugen-2 0x00290860, eigou-1 0x002b92b0, eigou-2 0x002ac308; cluster C06453
// __tf12CUnitOCHappy type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06453()
{
    static constexpr TaskType types[]{
        {0x00838e08u, 0x002e1010u, 0x002e1020u},
        {0x00556978u, 0x002fe310u, 0x002fe320u},
        {0x0083aa98u, 0x002e2cb0u, 0x002e2cc0u},
        {0x00565218u, 0x0030c960u, 0x0030c970u},
        {0x00557df8u, 0x002ff740u, 0x002ff750u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06446>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06453, kAddr_Common_TaskTypeInfo_C06446);
}

// orig zettai 0x0028f038, mugen-1 0x002ab598, mugen-2 0x00290b48, eigou-1 0x002b95c0, eigou-2 0x002ac618; cluster C06455
// __tf12CUnitOCSharp type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06455()
{
    static constexpr TaskType types[]{
        {0x00838e18u, 0x002e1100u, 0x002e1110u},
        {0x00556988u, 0x002fe400u, 0x002fe410u},
        {0x0083aaa8u, 0x002e2da0u, 0x002e2db0u},
        {0x00565228u, 0x0030ca50u, 0x0030ca60u},
        {0x00557e08u, 0x002ff830u, 0x002ff840u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06446>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06455, kAddr_Common_TaskTypeInfo_C06446);
}

// orig zettai 0x0028f0a8, mugen-1 0x002ab608, mugen-2 0x00290bb8, eigou-1 0x002b9630, eigou-2 0x002ac688; cluster C06457
// __tf12CUnitOCLucky type information.
::ga2::gptr<void> Common_TaskTypeInfo_C06457()
{
    static constexpr TaskType types[]{
        {0x00838e28u, 0x002e11e0u, 0x002e11f0u},
        {0x00556998u, 0x002fe4e0u, 0x002fe4f0u},
        {0x0083aab8u, 0x002e2e80u, 0x002e2e90u},
        {0x00565238u, 0x0030cb30u, 0x0030cb40u},
        {0x00557e18u, 0x002ff910u, 0x002ff920u},
    };
    return initializeTaskType<&Common_TaskTypeInfo_C06446>(types[GA2_DISC], kAddr_Common_TaskTypeInfo_C06457, kAddr_Common_TaskTypeInfo_C06446);
}

GA2_END_DISC_NS

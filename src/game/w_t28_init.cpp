// Initializers whose listings share straightforward loops but use per-disc layout values.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t28.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace { using ::ga2::field; using ::ga2::gptr; }

// orig zettai 0x15a670, mugen-1 0x161028, mugen-2 0x15c110, eigou-1 0x163070, eigou-2 0x161aa0; cluster C01604
// Calls the zero-fill helper twice in order on +0 and +0x100.
gptr<void> Game_ClearBlock100And20_C01604(gptr<void> self)
{
    return Game_ClearBlock100And20(self);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
static uint32_t initializeLiveEffect()
{
    constexpr bool eigou = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t entry = kAddr_Game_InitializePostEffectState_C01560;
    constexpr uint32_t bias = eigou ? 4u : 0xcu;
    auto *ctx = ::ga2::g_env.ctx;
    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    };
    const auto putWord = [&](unsigned reg, uint32_t value) {
        put(reg, static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(low(reg)); };

    // Prologue: save s0/ra, then establish s0 from the entry object.
    const uint32_t frame = static_cast<uint32_t>(low(29u)) - 0x10u;
    putWord(29u, frame);
    put(5u, 0u);
    ::ga2::store<uint64_t>(frame, low(16u));
    put(16u, low(4u));
    ::ga2::store<uint64_t>(frame + 8u, low(31u));

    // Each call checkpoint resumes from live a0/a1/a2. The delayed operation
    // is applied before the checkpoint, just as in the JAL delay slot.
    const auto fill = [&](uint32_t callOffset, uint32_t objectOffset, uint32_t bytes, auto delaySlot) {
        const uint32_t site = entry + callOffset;
        putWord(4u, addr(16u) + objectOffset);
        put(5u, 0u);
        putWord(6u, bytes);
        put(31u, site + 8u);
        ctx->branch_pc = site;
        ctx->pc = site + 4u;
        ctx->in_delay_slot = true;
        delaySlot();
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_Libc_memset;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        Libc_memset(gptr<void>(static_cast<uint32_t>(low(4u))),
                    static_cast<int32_t>(low(5u)), static_cast<uint32_t>(low(6u)));
        ctx = ::ga2::g_env.ctx;
    };

    field<uint32_t>(gptr<void>(static_cast<uint32_t>(low(16u))), 0u) = 0u;
    fill(0x20u, 8u, eigou ? 0x80u : 0x40u, [&] {
        ::ga2::store<uint32_t>(static_cast<uint32_t>(low(16u)) + 4u, 0u);
    });
    fill(0x30u, eigou ? 0x88u : 0x48u, eigou ? 0x10u : 0xcu, [] {});
    fill(0x40u, eigou ? 0xb0u : 0x68u, eigou ? 0x1484u : 0x1194u, [] {});
    fill(0x54u, eigou ? 0x98u : 0x54u, eigou ? 0x18u : 0x14u, [&] {
        putWord(16u, addr(16u) + bias);
    });

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t tableOffset = 0x1830u;
    constexpr uint32_t vecOffset = 0x1a70u;
#else
    constexpr uint32_t tableOffset = 0x14f0u;
    constexpr uint32_t vecOffset = 0x1730u;
#endif
    put(8u, 0u);       // t0: outer iteration count
    putWord(9u, 0xffffffffu); // t1: word data
    putWord(7u, 1u);   // a3: halfword data
    put(6u, low(16u)); // a2: table-group base

    for (;;)
    {
        // This is the inner-loop entry label. Rebuild only the registers the
        // stock instructions rebuild; retain live t0/t1/a3/a2/s0 mutations.
        put(5u, 0u);
        putWord(3u, addr(16u) + vecOffset);
        putWord(4u, addr(6u) + tableOffset);
        for (;;)
        {
            putWord(5u, addr(5u) + 1u);
            ::ga2::store<uint32_t>(addr(4u) - 0x300u, 0u);
            put(2u, low(5u) < 0x20u ? 1u : 0u);
            ::ga2::store<uint32_t>(static_cast<uint32_t>(low(4u)), static_cast<uint32_t>(low(9u)));
            ::ga2::store<uint16_t>(addr(3u) - 0x3c0u,
                                   static_cast<uint16_t>(low(7u)));
            putWord(4u, addr(4u) + 4u);
            ::ga2::store<uint16_t>(addr(3u) - 0xc0u,
                                   static_cast<uint16_t>(low(7u)));
            ::ga2::store<uint16_t>(addr(3u) - 0x300u, 0u);
            ::ga2::store<uint16_t>(static_cast<uint32_t>(low(3u)), 0u);

            const bool innerTaken = low(2u) != 0u;
            putWord(3u, addr(3u) + 2u); // branch delay slot
            ctx->branch_pc = entry + 0xa4u;
            ctx->in_delay_slot = false;
            if (!innerTaken)
                break;
            ctx->pc = entry + 0x80u;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
            // Continue at the loop target; all loop-carried values are read
            // afresh from ctx on the next pass.
        }

        putWord(8u, addr(8u) + 1u);
        putWord(6u, addr(6u) + 0x80u);
        put(2u, low(8u) < 3u ? 1u : 0u);
        putWord(16u, addr(16u) + 0x40u); // outer branch delay slot
        ctx->branch_pc = entry + 0xb8u;
        ctx->in_delay_slot = false;
        if (low(2u) == 0u)
            break;
        ctx->pc = entry + 0x70u;
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
    }

    // Epilogue loads through the live sp, so a resumed stack-pointer change is
    // observed as well. JR's delay slot restores the stack pointer.
    const uint32_t liveFrame = static_cast<uint32_t>(low(29u));
    const uint64_t savedS0 = ::ga2::load<uint64_t>(liveFrame);
    const uint64_t ret = ::ga2::load<uint64_t>(liveFrame + 8u);
    put(16u, savedS0);
    put(31u, ret);
    putWord(29u, liveFrame + 0x10u);
    ctx->branch_pc = entry + 0xc8u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ret);
    return 0u;
}
#endif

// orig mugen-1 0x15fdd8, eigou-1 0x161e98, eigou-2 0x160810; cluster C01560
// Calls memset four times in listing order, then initializes three groups of 32 records.
uint32_t Game_InitializePostEffectState_C01560(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    if (::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == kAddr_Game_InitializePostEffectState_C01560)
        return initializeLiveEffect();
#endif
    field<uint32_t>(self, 0) = 0;
    field<uint32_t>(self, 4) = 0;
#if GA2_DISC_IS(EIGOU_1)
    Libc_memset(gptr<void>(self.addr + 8), 0, 0x80);
    Libc_memset(gptr<void>(self.addr + 0x88), 0, 0x10);
    Libc_memset(gptr<void>(self.addr + 0xB0), 0, 0x1484);
    Libc_memset(gptr<void>(self.addr + 0x98), 0, 0x18);
    constexpr uint32_t groupOffset = 4, tableOffset = 0x1830, vecOffset = 0x1A70;
#else
    Libc_memset(gptr<void>(self.addr + 8), 0, 0x40);
    Libc_memset(gptr<void>(self.addr + 0x48), 0, 0xC);
    Libc_memset(gptr<void>(self.addr + 0x68), 0, 0x1194);
    Libc_memset(gptr<void>(self.addr + 0x54), 0, 0x14);
    constexpr uint32_t groupOffset = 0xC, tableOffset = 0x14F0, vecOffset = 0x1730;
#endif
    for (uint32_t group = 0; group < 3; ++group)
    {
        const uint32_t tableGroup = groupOffset + group * 0x80;
        const uint32_t vecGroup = groupOffset + group * 0x40;
        for (uint32_t i = 0; i < 32; ++i)
        {
            const uint32_t table = tableGroup + tableOffset + i * 4;
            const uint32_t vec = vecGroup + vecOffset + i * 2;
            field<uint32_t>(self, table - 0x300) = 0;
            field<uint32_t>(self, table) = 0xFFFFFFFFu;
            field<uint16_t>(self, vec - 0x3C0) = 1;
            field<uint16_t>(self, vec - 0xC0) = 1;
            field<uint16_t>(self, vec - 0x300) = 0;
            field<uint16_t>(self, vec) = 0;
        }
    }
    return 0;
}

// orig zettai 0x149458, mugen-1 0x14c6c0, mugen-2 0x149cc0, eigou-2 0x14d2d8; cluster C06761
// Initializes the observed members and stores the CScene_Adv vtable object address at +4.
uint32_t Game_InitializeAdvObject_C06761(gptr<void> self)
{
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 8) = 0;
    field<uint32_t>(self, 4) = kData_SceneAdvVtable_C06761;
    field<uint32_t>(self, 0x14) = 0;
    return kData_SceneAdvVtable_C06761;
}

// orig mugen-1 0x13d5b0, mugen-2 0x13d060, eigou-2 0x13e438; cluster C07284
// Stores the CScene_Title vtable object address and clears two pairs of words.
// v0 holds the last store address on the first side of the pair.
gptr<void> Game_InitializeSceneTitle_C07284(gptr<void> self)
{
    field<uint32_t>(self, 4) = kData_SceneTitleVtable_C07284;
    field<uint32_t>(self, 8) = 1;
    field<uint32_t>(self, 0xC) = 0;
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t first = 0x18;
    constexpr uint32_t second = 0x10;
#else
    constexpr uint32_t first = 0x10;
    constexpr uint32_t second = 0x18;
#endif
    for (uint32_t i = 0; i < 2; ++i)
    {
        field<uint32_t>(self, first + i * 4) = 0;
        field<uint32_t>(self, second + i * 4) = 0;
    }
    return gptr<void>(self.addr + first + 4u);
}

// orig zettai 0x1a20d0, mugen-1 0x1afb50, mugen-2 0x1a3b70, eigou-1 0x1b5618, eigou-2 0x1b06e8; cluster C02565
// Stores the disc's map-view static object address and the defaults in the listing's exact order.
uint32_t Game_InitializeMapViewManager_C02565(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t vtable = kData_MapViewVtable_C02565_Other;
#else
    const uint32_t vtable = kData_MapViewVtable_C02565_Zettai;
#endif
    field<uint32_t>(self, 0) = vtable;
    field<uint32_t>(self, 0x30) = 1;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    field<uint32_t>(self, 0x38) = 0xB;
    field<float>(self, 0x3C) = 1.0f;
#else
    field<float>(self, 0x38) = 1.0f;
#endif
    field<uint32_t>(self, 4) = 0;
    field<uint32_t>(self, 0x28) = 0;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    field<uint32_t>(self, 0x34) = 0xB;
#else
    field<uint32_t>(self, 0x34) = 0;
#endif
    return vtable;
}

GA2_END_DISC_NS

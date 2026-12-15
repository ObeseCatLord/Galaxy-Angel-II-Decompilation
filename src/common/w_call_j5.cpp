#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS

void Common_InitFade(::ga2::gptr<void> self);
float Common_GetTableFloat(::ga2::gptr<uint32_t> self, int32_t idx);
void Game_SetFloat90Start_C02281(::ga2::gptr<void> self, float t);
void Game_SetFloat90And94_C02282(::ga2::gptr<void> self, float t);
int32_t Common_GetIndexedByte2(::ga2::gptr<void> self, uint32_t index);
#if GA2_DISC_IS(EIGOU_1)
int32_t Common_GetIndexedByte2B(::ga2::gptr<void> self, uint32_t index);
#endif
void Game_SetWordMember_C01697(::ga2::gptr<void> self, uint32_t value);
uint32_t Game_TestWord700Mask(::ga2::gptr<void> self, uint32_t mask);
void Common_SetStreamWord10(::ga2::gptr<uint32_t> self, uint32_t value);
uint32_t Game_GetWord90(::ga2::gptr<void> self);
uint32_t Game_AnyListNodeKeyInTable(::ga2::gptr<void> self);

namespace
{
    uint64_t raw(unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n])); }
    uint32_t low(unsigned n) { return static_cast<uint32_t>(raw(n)); }
    uint64_t sx(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void put(unsigned n, uint64_t x) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], x); }
    void put32(unsigned n, uint32_t x) { put(n, sx(x)); }
    bool direct(uint32_t entry) { return ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == entry; }

    struct Frame { uint32_t entry; bool saveS0; };
    Frame begin(uint32_t entry, bool saveS0)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = entry;
        const uint32_t oldSp = low(29), frameSp = oldSp - 0x10u;
        put32(29, frameSp);
        if (saveS0) ::ga2::store<uint64_t>(frameSp, raw(16));
        ::ga2::store<uint64_t>(frameSp + (saveS0 ? 8u : 0u), raw(31));
        return {entry, saveS0};
    }
    void end(const Frame &f, uint32_t jrOffset)
    {
        const uint32_t liveSp = low(29);
        const uint32_t raOffset = f.saveS0 ? 8u : 0u;
        put(31, ::ga2::load<uint64_t>(liveSp + raOffset));
        if (f.saveS0) put(16, ::ga2::load<uint64_t>(liveSp));
        const uint32_t ra = low(31);
        put32(29, liveSp + 0x10u); // JR delay-slot ADDIU sp,sp,0x10.
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = f.entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = ra;
    }

    template<class Fn>
    void dispatchAt(uint32_t callerEntry, uint32_t callOffset, uint32_t target, Fn &&invoke)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t link = callerEntry + callOffset + 8u;
        put32(31, link);
        ctx->branch_pc = callerEntry + callOffset;
        ctx->in_delay_slot = false;
        ctx->pc = target;
        PS2Runtime *runtime = ::ga2::g_env.runtime;
        uint64_t epoch = 0;
        if (runtime)
        {
            epoch = runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
        invoke();
        ctx = ::ga2::g_env.ctx;
        ctx->pc = link;
        if (runtime && runtime->eeScheduler().fiberEpoch() != epoch &&
            !runtime->eeScheduler().fiberVirtualPass(ctx))
        {
            runtime->eeScheduler().fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    template<class Fn>
    void dispatch(const Frame &f, uint32_t callOffset, uint32_t target, Fn &&invoke)
    {
        dispatchAt(f.entry, callOffset, target, static_cast<Fn &&>(invoke));
    }

    float getTableFloatGuest(uint32_t target, uint32_t returnPc)
    {
        const uint32_t object = ::ga2::load<uint32_t>(low(4));
        const uint32_t table = ::ga2::load<uint32_t>(object + 8u);
        const float value = ::ga2::load<float>(table + 4u * low(5) + 4u);
        put32(2, object);
        put32(3, table);
        put32(5, table + 4u * low(5));
        ::ga2::g_env.ctx->f[0] = value;
        ::ga2::g_env.ctx->branch_pc = target + 0x10u;
        ::ga2::g_env.ctx->in_delay_slot = false;
        ::ga2::g_env.ctx->pc = returnPc;
        return value;
    }

    int32_t getIndexedByte(::ga2::gptr<void> self)
    {
#if GA2_DISC_IS(EIGOU_1)
        return Common_GetIndexedByte2B(self, 0u);
#else
        return Common_GetIndexedByte2(self, 0u);
#endif
    }

    void getIndexedByteGuest(uint32_t target, uint32_t returnPc)
    {
        const uint32_t object = ::ga2::load<uint32_t>(low(4));
        const uint32_t block = ::ga2::load<uint32_t>(object + 8u);
        const int32_t value = static_cast<int8_t>(::ga2::load<uint8_t>(block + low(5) + 2u));
        put32(2, object);
        put32(3, block + low(5));
        put(2, static_cast<uint64_t>(static_cast<int64_t>(value)));
        ::ga2::g_env.ctx->branch_pc = target + 0xcu;
        ::ga2::g_env.ctx->in_delay_slot = false;
        ::ga2::g_env.ctx->pc = returnPc;
    }

    uint32_t runAnyListGuest()
    {
        const uint32_t entry = kAddr_Game_AnyListNodeKeyInTable;
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t oldSp = low(29), frameSp = oldSp - 0x20u;
        put32(29, frameSp);
        ::ga2::store<uint64_t>(frameSp + 0x00u, raw(16));
        ::ga2::store<uint64_t>(frameSp + 0x08u, raw(17));
        ::ga2::store<uint64_t>(frameSp + 0x10u, raw(18));
        ::ga2::store<uint64_t>(frameSp + 0x18u, raw(31));
        put32(17, ::ga2::load<uint32_t>(low(4) + 0x10u)); // lw s1,0x10(a0)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t globalLui = 0x002d0000u;
#else
        constexpr uint32_t globalLui = 0x002f0000u;
#endif
        put32(18, globalLui); // branch delay slot: LUI s2,global high half

        if (low(17) == 0u)
        {
            ctx->branch_pc = entry + 0x18u;
            put(2, 0u);
        }
        else
        {
            put32(16, ::ga2::at<uint32_t>(kData_FindTablePtr));
            for (;;)
            {
                const uint32_t getter = kAddr_Game_GetWord90;
                put(4, raw(17)); // JAL delay slot: daddu a0,s1,zero.
                dispatchAt(entry, 0x28u, getter, [&] {
                    const uint32_t result = Game_GetWord90(::ga2::gptr<void>(low(4)));
                    put32(2, result); // JR delay-slot LW v0,0x90(a0).
                    ::ga2::g_env.ctx->branch_pc = getter;
                });

                put(5, raw(2)); // daddu a1,v0,zero.
                put(4, raw(16)); // JAL delay slot: daddu a0,s0,zero.
                const uint32_t finder = kAddr_Game_FindEntryWord4ByKey;
                dispatchAt(entry, 0x34u, finder, [&] {
                    auto *live = ::ga2::g_env.ctx;
                    const uint64_t key = raw(5);
                    const uint32_t index = low(5) & 0xffu;
                    put(7, key);                         // daddu a3,a1,zero
                    put(6, raw(4));                      // daddu a2,a0,zero
                    put(3, index);                       // andi v1,a3,0xff
                    put(2, 0u);                          // daddu v0,zero,zero
                    put32(4, index << 3u);               // sll a0,v1,3
                    put(5, index < 3u ? 1u : 0u);        // sltiu a1,v1,3
                    put32(3, low(4) - low(3));           // delay-slot subu v1,a0,v1
                    live->branch_pc = finder + 0x18u;
                    if (index < 3u)
                    {
                        put32(3, low(3) << 3u);           // sll v1,v1,3
                        put32(3, low(3) + 0x10u);         // addiu v1,v1,0x10
                        put32(5, low(6) + low(3));        // addu a1,a2,v1
                        put32(4, ::ga2::load<uint32_t>(low(5) + 0xcu)); // lw a0,0xc(a1)
                        live->branch_pc = finder + 0x30u; // bne a0,a3; JR has no delay instruction
                        put(3, raw(5));                   // bne delay slot: daddu v1,a1,zero
                        if (raw(4) == raw(7))
                            put32(2, ::ga2::load<uint32_t>(low(3) + 4u)); // lw v0,4(v1)
                    }
                });

                if (low(2) != 0u)
                {
                    // BEQL v0,zero is not taken: its load delay slot is annulled;
                    // the following unconditional branch sets v0=1 in its delay slot.
                    put32(2, 1u);
                    ::ga2::g_env.ctx->branch_pc = entry + 0x44u;
                    break;
                }

                // BEQL taken executes lw s1,0(s1) and jumps to the loop test.
                ctx = ::ga2::g_env.ctx;
                ctx->branch_pc = entry + 0x3cu;
                put32(17, ::ga2::load<uint32_t>(low(17)));
                put32(16, ::ga2::at<uint32_t>(kData_FindTablePtr)); // BNEZ delay-slot reload of s0.
                ctx->branch_pc = entry + 0x50u;
                if (low(17) == 0u)
                {
                    put(2, 0u); // label +0x58: daddu v0,zero,zero
                    break;
                }
                ctx->pc = entry + 0x28u;
                if (::ga2::g_env.runtime)
                    ::ga2::abi::spin(32u); // C02539's taken loop edge calls eeCheckpointDue() at 32 cycles.
                ctx = ::ga2::g_env.ctx;
            }
        }

        ctx = ::ga2::g_env.ctx;
        const uint32_t liveSp = low(29);
        put(16, ::ga2::load<uint64_t>(liveSp + 0x00u));
        put(17, ::ga2::load<uint64_t>(liveSp + 0x08u));
        put(18, ::ga2::load<uint64_t>(liveSp + 0x10u));
        put(31, ::ga2::load<uint64_t>(liveSp + 0x18u));
        put32(29, liveSp + 0x20u);
        ctx->branch_pc = entry + 0x6cu; // JR $ra; its delay slot restores sp.
        ctx->in_delay_slot = false;
        ctx->pc = low(31);
        return low(2);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kRootLui = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x002d0000u : 0x002f0000u;
    constexpr uint32_t kGameRoot = GA2_DISC_IS(ZETTAI) ? 0x002cca6cu :
        GA2_DISC_IS(MUGEN_1) ? 0x002e8fbcu : GA2_DISC_IS(MUGEN_2) ? 0x002ce58cu :
        GA2_DISC_IS(EIGOU_1) ? 0x002f7070u : 0x002ea06cu;
#endif
}

// orig zettai 0x001be0b0, mugen-1 0x001c1260, mugen-2 0x001bfb50, eigou-1 0x001c84d8, eigou-2 0x001c1df8; cluster C02887
// Initialises the disc's global fade object through Common_InitFade and returns zero after the call.
uint64_t Game_InitGlobalFade_C02887()
{
    const uint32_t entry = kAddr_Game_InitGlobalFade_C02887;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t lui = 0x002b0000u, address = 0x002b68f4u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t lui = 0x002d0000u, address = 0x002d2df4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t lui = 0x002c0000u, address = 0x002b83f4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t lui = 0x002e0000u, address = 0x002e0e74u;
#else
    constexpr uint32_t lui = 0x002d0000u, address = 0x002d3e74u;
#endif
    if (!direct(entry))
    {
        Common_InitFade(::ga2::gptr<void>(::ga2::load<uint32_t>(address)));
        return 0u;
    }
    const Frame f = begin(entry, false);
    put32(2, lui);
    const uint32_t object = ::ga2::load<uint32_t>(address);
    put32(4, object);
    dispatch(f, 0x10u, kAddr_Common_InitFade, [&] {
        Common_InitFade(::ga2::gptr<void>(low(4)));
        put32(1, 0x3f000000u); // child LUI at,0x3f00
        ::ga2::g_env.ctx->f[0] = 0.5f; // child MTC1 at,f0
        put32(2, 0x80000000u); // child LUI v0,0x8000
        ::ga2::g_env.ctx->branch_pc = kAddr_Common_InitFade + 0x1cu;
    });
    put32(2, 0u); // daddu v0,zero,zero after the JAL
    end(f, 0x20u);
    return 0u;
}

// orig zettai 0x001bd878, mugen-1 0x001c0b98, mugen-2 0x001bf318, eigou-1 0x001c7e10, eigou-2 0x001c1730; cluster C02870
// Reads table float zero and applies it to the disc-specific child with C02281.
uint64_t Game_SetChildFloat90StartFromTable_C02870(::ga2::gptr<uint32_t> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90StartFromTable_C02870, rootLui = 0x002d0000u, rootAddr = 0x002cca6cu, childOffset = 0x80cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90StartFromTable_C02870, rootLui = 0x002f0000u, rootAddr = 0x002e8fbcu, childOffset = 0xcc4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90StartFromTable_C02870, rootLui = 0x002d0000u, rootAddr = 0x002ce58cu, childOffset = 0x80cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90StartFromTable_C02870, rootLui = 0x002f0000u, rootAddr = 0x002f7070u, childOffset = 0xeb0u;
#else
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90StartFromTable_C02870, rootLui = 0x002f0000u, rootAddr = 0x002ea06cu, childOffset = 0xcc4u;
#endif
    if (!direct(entry))
    {
        const float value = Common_GetTableFloat(self, 0);
        const uint32_t game = ::ga2::load<uint32_t>(rootAddr);
        Game_SetFloat90Start_C02281(::ga2::gptr<void>(::ga2::load<uint32_t>(game + childOffset)), value);
        return 0u;
    }
    const Frame f = begin(entry, true);
    put32(2, rootLui);
    put32(16, ::ga2::load<uint32_t>(rootAddr));
    put32(5, 0u); // Getter JAL delay slot.
    const uint32_t getter = kAddr_Common_GetTableFloat;
    dispatch(f, 0x14u, getter, [&] {
        const uint32_t returnPc = low(31);
        getTableFloatGuest(getter, returnPc);
    });
    const uint32_t child = ::ga2::load<uint32_t>(low(16) + childOffset);
    put32(4, child);
    ::ga2::g_env.ctx->f[12] = ::ga2::g_env.ctx->f[0]; // Setter JAL delay slot: MOV.S f12,f0.
    const uint32_t setter = kAddr_Game_SetFloat90Start_C02281;
    dispatch(f, 0x20u, setter, [&] {
        const float value = ::ga2::g_env.ctx->f[0];
        Game_SetFloat90Start_C02281(::ga2::gptr<void>(low(4)), value);
    });
    put32(2, 0u);
    end(f, 0x34u);
    return 0u;
}

// orig zettai 0x001bd8b8, mugen-1 0x001c0bd8, mugen-2 0x001bf358, eigou-1 0x001c7e50, eigou-2 0x001c1770; cluster C02871
// Reads table float zero and applies it to the disc-specific child with C02282.
uint64_t Game_SetChildFloat90And94FromTable_C02871(::ga2::gptr<uint32_t> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90And94FromTable_C02871, rootLui = 0x002d0000u, rootAddr = 0x002cca6cu, childOffset = 0x80cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90And94FromTable_C02871, rootLui = 0x002f0000u, rootAddr = 0x002e8fbcu, childOffset = 0xcc4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90And94FromTable_C02871, rootLui = 0x002d0000u, rootAddr = 0x002ce58cu, childOffset = 0x80cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90And94FromTable_C02871, rootLui = 0x002f0000u, rootAddr = 0x002f7070u, childOffset = 0xeb0u;
#else
    constexpr uint32_t entry = kAddr_Game_SetChildFloat90And94FromTable_C02871, rootLui = 0x002f0000u, rootAddr = 0x002ea06cu, childOffset = 0xcc4u;
#endif
    if (!direct(entry))
    {
        const float value = Common_GetTableFloat(self, 0);
        const uint32_t game = ::ga2::load<uint32_t>(rootAddr);
        Game_SetFloat90And94_C02282(::ga2::gptr<void>(::ga2::load<uint32_t>(game + childOffset)), value);
        return 0u;
    }
    const Frame f = begin(entry, true);
    put32(2, rootLui);
    put32(16, ::ga2::load<uint32_t>(rootAddr));
    put32(5, 0u);
    const uint32_t getter = kAddr_Common_GetTableFloat;
    dispatch(f, 0x14u, getter, [&] { getTableFloatGuest(getter, low(31)); });
    const uint32_t child = ::ga2::load<uint32_t>(low(16) + childOffset);
    put32(4, child);
    ::ga2::g_env.ctx->f[12] = ::ga2::g_env.ctx->f[0];
    const uint32_t setter = kAddr_Game_SetFloat90And94_C02282;
    dispatch(f, 0x20u, setter, [&] {
        const float value = ::ga2::g_env.ctx->f[0];
        Game_SetFloat90And94_C02282(::ga2::gptr<void>(low(4)), value);
    });
    put32(2, 0u);
    end(f, 0x34u);
    return 0u;
}

// orig zettai 0x001bd0c8, mugen-1 0x001c0398, mugen-2 0x001beb68, eigou-1 0x001c75f0, eigou-2 0x001c0f30; cluster C02845
// Stores the indexed signed byte result through C01697 and returns zero.
uint64_t Game_StoreIndexedByteInGame_C02845(::ga2::gptr<void> self)
{
    const uint32_t entry = kAddr_Game_StoreIndexedByteInGame_C02845;
    if (!direct(entry))
    {
        const uint32_t value = static_cast<uint32_t>(getIndexedByte(self));
        Game_SetWordMember_C01697(::ga2::gptr<void>(::ga2::load<uint32_t>(kGameRoot)), value);
        return 0u;
    }
    const Frame f = begin(entry, true);
    put32(2, kRootLui);
    put32(16, ::ga2::load<uint32_t>(kGameRoot));
    put32(5, 0u); // Getter JAL delay slot.
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t actualGetter = kAddr_Common_GetIndexedByte2B;
#else
    const uint32_t actualGetter = kAddr_Common_GetIndexedByte2;
#endif
    dispatch(f, 0x14u, actualGetter, [&] {
        const uint32_t returnPc = low(31);
        getIndexedByteGuest(actualGetter, returnPc);
    });
    put(5, raw(2)); // daddu a1,v0,zero
    put(4, raw(16)); // JAL delay slot: daddu a0,s0,zero
    const uint32_t setter = kAddr_Game_SetWordMember_C01697;
    dispatch(f, 0x20u, setter, [&] {
        Game_SetWordMember_C01697(::ga2::gptr<void>(low(4)), low(5));
    });
    put(2, 0u);
    end(f, 0x34u);
    return 0u;
}

// orig mugen-1 0x001c1be0, eigou-1 0x001c8e58, eigou-2 0x001c2778; cluster C02926
// Tests the game's word-700 mask; on a match clears stream word +0x10 and returns one.
uint64_t Game_ClearStreamWhenAnyGameMask_C02926(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t entry = kAddr_Game_ClearStreamWhenAnyGameMask_C02926;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t rootLui = 0x002f0000u, rootAddr = 0x002e8fbcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t rootLui = 0x002f0000u, rootAddr = 0x002f7070u;
#else
    constexpr uint32_t rootLui = 0x002f0000u, rootAddr = 0x002ea06cu;
#endif
    if (!direct(entry))
    {
        const uint32_t game = ::ga2::load<uint32_t>(rootAddr);
        if (!Game_TestWord700Mask(::ga2::gptr<void>(game), 0xffffffffu))
            return 0u;
        Common_SetStreamWord10(::ga2::gptr<uint32_t>(self.addr), 0u);
        return 1u;
    }
    const Frame f = begin(entry, true);
    put(16, raw(4));
    put32(2, rootLui);
    const uint32_t game = ::ga2::load<uint32_t>(rootAddr);
    put32(4, game);
    put32(5, 0xffffffffu); // JAL delay slot: addiu a1,zero,-1.
    const uint32_t tester = kAddr_Game_TestWord700Mask;
    dispatch(f, 0x18u, tester, [&] {
        const uint32_t mask = low(5);
        const uint32_t value = Game_TestWord700Mask(::ga2::gptr<void>(low(4)), mask);
        put32(2, value);
        ::ga2::g_env.ctx->branch_pc = tester + 8u; // JR delay-slot SLTU.
    });
    put(4, raw(16)); // daddu a0,s0,zero
    put32(5, 0u); // BEQZ delay slot / later JAL delay slot's a1=zero.
    if (low(2) == 0u)
    {
        end(f, 0x40u);
        return 0u;
    }
    const uint32_t setter = kAddr_Common_SetStreamWord10;
    dispatch(f, 0x2cu, setter, [&] {
        const uint32_t stream = ::ga2::load<uint32_t>(low(4));
        Common_SetStreamWord10(::ga2::gptr<uint32_t>(low(4)), 0u);
        put32(2, stream);
        ::ga2::g_env.ctx->branch_pc = setter + 4u;
    });
    put32(2, 1u); // addiu v0,zero,1 after the call
    end(f, 0x40u);
    return 1u;
#else
    (void)self;
    return 0u;
#endif
}

// orig zettai 0x001bcf60, mugen-1 0x001c0230, mugen-2 0x001bea00, eigou-1 0x001c7488, eigou-2 0x001c0dc8; cluster C02840
// Runs the list/table lookup with C02539's nested call and backedge checkpoints, then conditionally clears stream +0x10.
uint64_t Game_ClearStreamWhenKeyFound_C02840(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = kAddr_Game_ClearStreamWhenKeyFound_C02840;
    constexpr uint32_t rootLui = 0x002d0000u, rootAddr = 0x002cca6cu, listOffset = 0x660u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = kAddr_Game_ClearStreamWhenKeyFound_C02840;
    constexpr uint32_t rootLui = 0x002f0000u, rootAddr = 0x002e8fbcu, listOffset = 0xb00u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = kAddr_Game_ClearStreamWhenKeyFound_C02840;
    constexpr uint32_t rootLui = 0x002d0000u, rootAddr = 0x002ce58cu, listOffset = 0x660u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = kAddr_Game_ClearStreamWhenKeyFound_C02840;
    constexpr uint32_t rootLui = 0x002f0000u, rootAddr = 0x002f7070u, listOffset = 0xc6cu;
#else
    constexpr uint32_t entry = kAddr_Game_ClearStreamWhenKeyFound_C02840;
    constexpr uint32_t rootLui = 0x002f0000u, rootAddr = 0x002ea06cu, listOffset = 0xb00u;
#endif
    if (!direct(entry))
    {
        const auto game = ::ga2::load<uint32_t>(rootAddr);
        const auto list = ::ga2::load<uint32_t>(game + listOffset);
        if (Game_AnyListNodeKeyInTable(::ga2::gptr<void>(list)) == 0u)
            return 0u;
        Common_SetStreamWord10(::ga2::gptr<uint32_t>(self.addr), 0u);
        return 1u;
    }

    const Frame f = begin(entry, true);
    put32(2, rootLui);
    put(16, raw(4));
    put32(3, ::ga2::load<uint32_t>(rootAddr));
    put32(4, ::ga2::load<uint32_t>(low(3) + listOffset)); // JAL delay-slot LW a0,listOffset(v1).
    dispatch(f, 0x18u, kAddr_Game_AnyListNodeKeyInTable, [&] { runAnyListGuest(); });

    put(4, raw(16)); // daddu a0,s0,zero
    put32(5, 0u);    // BEQZ delay slot: daddu a1,zero,zero
    ::ga2::g_env.ctx->branch_pc = entry + 0x24u;
    uint64_t result = 0u;
    if (low(2) != 0u)
    {
        const uint32_t setter = kAddr_Common_SetStreamWord10;
        dispatch(f, 0x2cu, setter, [&] {
            const uint32_t stream = ::ga2::load<uint32_t>(low(4));
            Common_SetStreamWord10(::ga2::gptr<uint32_t>(low(4)), 0u);
            put32(2, stream);
            ::ga2::g_env.ctx->branch_pc = setter + 4u;
        });
        put32(2, 1u);
        result = 1u;
    }
    end(f, 0x40u);
    return result;
}

GA2_END_DISC_NS

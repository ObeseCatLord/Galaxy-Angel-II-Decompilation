#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_copy-four-tables.h"
#include "ga2/data_addr_wave_t19.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS

::ga2::gptr<void> C00059(uint64_t size);
::ga2::gptr<void> C00061(uint64_t size);
void Game_InitObject2D6308(::ga2::gptr<void> self);
int32_t Game_SetWordBit2_C03952(::ga2::gptr<void> self);
int32_t Game_SetWordBit8_C03953(::ga2::gptr<void> self);
::ga2::gptr<void> Common_InitLinkedRecord_C04526(::ga2::gptr<void>, uint32_t, uint32_t);
void Unknown_StoreTwoWords_C04527(::ga2::gptr<void>, uint32_t, uint32_t);
uint32_t Game_CopyFourTables_C04259(::ga2::gptr<void> self);
int32_t Game_RangeBaseOfWord168(::ga2::gptr<void> self);

namespace
{
uint64_t reg(unsigned n)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n]));
}
uint32_t low(unsigned n)
{
    return static_cast<uint32_t>(reg(n));
}
uint64_t sx(uint32_t v)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
}
void put(unsigned n, uint64_t v)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], v);
}
void put32(unsigned n, uint32_t v)
{
    put(n, sx(v));
}
bool direct(uint32_t entry)
{
    return ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == entry;
}

template <class F> bool jal(uint32_t entry, uint32_t off, uint32_t target, F &&invoke)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t link = entry + off + 8u;
    put32(31u, link);
    ctx->branch_pc = entry + off;
    ctx->in_delay_slot = false;
    ctx->pc = target;
    auto *runtime = ::ga2::g_env.runtime;
    uint64_t epoch = 0u;
    if (runtime)
    {
        epoch = runtime->eeScheduler().fiberEpoch();
        ::ga2::abi::spin(8u);
    }
    invoke();
    ctx = ::ga2::g_env.ctx;
    ctx->pc = link;
    const bool crossed = runtime && runtime->eeScheduler().fiberEpoch() != epoch;
    if (crossed && !runtime->eeScheduler().fiberVirtualPass(ctx))
    {
        runtime->eeScheduler().fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
    return crossed;
}

void splitEntry(uint32_t pc)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
        return;
    ctx->pc = pc;
    ctx->in_delay_slot = false;
    auto *runtime = ::ga2::g_env.runtime;
    if (!runtime)
        return;
    auto &scheduler = runtime->eeScheduler();
    const uint64_t epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    if (ctx && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
    {
        scheduler.fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
}

void finish(uint32_t entry, uint32_t frame, uint32_t size, uint32_t jrOff, uint32_t s0off = 0xffffffffu,
            uint32_t s1off = 0xffffffffu, uint32_t s2off = 0xffffffffu, uint32_t raoff = 0xffffffffu)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (s0off != 0xffffffffu)
        put(16u, ::ga2::load<uint64_t>(frame + s0off));
    if (s1off != 0xffffffffu)
        put(17u, ::ga2::load<uint64_t>(frame + s1off));
    if (s2off != 0xffffffffu)
        put(18u, ::ga2::load<uint64_t>(frame + s2off));
    if (raoff == 0xffffffffu)
        raoff = size == 0x20u ? 0x10u : 8u;
    put(31u, ::ga2::load<uint64_t>(frame + raoff));
    put32(29u, frame + size);
    ctx->branch_pc = entry + jrOff;
    ctx->in_delay_slot = false;
    ctx->pc = low(31u);
}

constexpr uint32_t kSingleton =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(MUGEN_2)
    0x002d6310u;
#else
    0x002d4810u;
#endif
#elif GA2_DISC_IS(MUGEN_1)
    0x002f0e64u;
#elif GA2_DISC_IS(EIGOU_1)
    0x002feff4u;
#else
    0x002f1f24u;
#endif

void initialize2dDirect(uint32_t object)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t loopPc =
#if GA2_DISC_IS(ZETTAI)
        0x001f8398u;
#elif GA2_DISC_IS(MUGEN_1)
        0x00211948u;
#elif GA2_DISC_IS(MUGEN_2)
        0x001f9e40u;
#elif GA2_DISC_IS(EIGOU_1)
        0x0021dfe0u;
#else
        0x002126a8u;
#endif
    constexpr uint32_t loopBranch =
#if GA2_DISC_IS(ZETTAI)
        0x001f83acu;
#elif GA2_DISC_IS(MUGEN_1)
        0x0021195cu;
#elif GA2_DISC_IS(MUGEN_2)
        0x001f9e54u;
#elif GA2_DISC_IS(EIGOU_1)
        0x0021dff4u;
#else
        0x002126bcu;
#endif
    constexpr uint32_t jrPc =
#if GA2_DISC_IS(ZETTAI)
        0x001f83c8u;
#elif GA2_DISC_IS(MUGEN_1)
        0x0021197cu;
#elif GA2_DISC_IS(MUGEN_2)
        0x001f9e70u;
#elif GA2_DISC_IS(EIGOU_1)
        0x0021e014u;
#else
        0x002126dcu;
#endif
    constexpr uint32_t vtable = kData_Vtbl_2d6308;
    const uint32_t header = ::ga2::at<uint32_t>(kData_Word_7eb988);

    // C03949 prologue and fixed stores, in original instruction order.
    put32(2u,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
          0x002d0000u
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
          0x002f0000u
#else
          0x00300000u
#endif
    );
    ::ga2::store<uint32_t>(object + 0x04u, 0u);
    put32(2u, vtable);
    ::ga2::store<uint32_t>(object + 0x10u, 0u);
    ::ga2::store<uint32_t>(object + 0x00u, vtable);
    put32(3u,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
          0x007f0000u
#elif GA2_DISC_IS(MUGEN_1)
          0x00510000u
#elif GA2_DISC_IS(EIGOU_1)
          0x00510000u
#else
          0x00510000u
#endif
    );
    ::ga2::store<uint32_t>(object + 0x14u, 0u);
    put32(5u, object + 0x28u);
    ::ga2::store<uint32_t>(object + 0x18u, 0u);
    put32(6u, 15u);
    ::ga2::store<uint32_t>(object + 0x1cu, 0u);
    put32(7u, 0xffffffffu);
    ::ga2::store<uint32_t>(object + 0x20u, 0u);
    put32(2u, header);
    ::ga2::store<uint32_t>(object + 0x24u, header);

    // 16-word clear loop. Each taken BNE backedge checkpoints at the loop head
    // after its +4 delay-slot cursor advance (15 backedges, 32 EE cycles each).
    for (;;)
    {
        put32(6u, low(6u) - 1u);
        ::ga2::store<uint32_t>(low(5u), 0u);
        ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = loopBranch;
        ctx->in_delay_slot = false;
        put32(5u, low(5u) + 4u); // branch delay-slot ADDIU executes either way.
        if (low(6u) == low(7u))
        {
            ctx->pc = loopBranch + 8u;
            break;
        }

        ctx->pc = loopPc;
        auto *runtime = ::ga2::g_env.runtime;
        if (runtime)
        {
            auto &scheduler = runtime->eeScheduler();
            const uint64_t epoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
            if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }
    }

    // C03949 tail stores, JR and disc-specific JR delay-slot store.
    put32(2u, 0xffffffffu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::store<uint32_t>(object + 0x80u, 0u);
#else
    ::ga2::store<uint32_t>(object + 0x84u, 0u);
#endif
    ::ga2::store<uint32_t>(object + 0x74u, 0xffffffffu);
    ::ga2::store<uint32_t>(object + 0x68u, 0u);
    ::ga2::store<uint32_t>(object + 0x78u, 0u);
    ::ga2::store<uint32_t>(object + 0x7cu, 0u);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    ::ga2::store<uint32_t>(object + 0x80u, 0u);
#endif
    ctx = ::ga2::g_env.ctx;
    ctx->branch_pc = jrPc;
    ctx->in_delay_slot = false;
    ctx->pc = low(31u);
}

int32_t setBitDirect(bool high)
{
    const ::ga2::gptr<void> self(low(4u));
    const int32_t result = high ? Game_SetWordBit8_C03953(self) : Game_SetWordBit2_C03952(self);
    put(2u, static_cast<uint64_t>(static_cast<int64_t>(result)));
    return result;
}
}

// orig zettai 0x001edfd0, mugen-1 0x00206f98, mugen-2 0x001efa88, eigou-1 0x002131d8, eigou-2 0x00207c00; cluster C03802
// Lazily allocates and initializes the shared 2D object, then sets bit 2 in its word at +4.
int32_t Game_C03802()
{
    if (!direct(kAddr_Game_C03802))
    {
        uint32_t object = ::ga2::at<uint32_t>(kSingleton);
        if (!object)
        {
            object = C00059(
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                         0x84u
#else
                         0x88u
#endif
                         )
                         .addr;
            Game_InitObject2D6308(::ga2::gptr<void>(object));
            ::ga2::at<uint32_t>(kSingleton) = object;
        }
        return Game_SetWordBit2_C03952(::ga2::gptr<void>(object));
    }
    const uint32_t entry = kAddr_Game_C03802;
    const uint32_t sp = low(29u), frame = sp - 0x20u;
    put32(29u, frame);
    put32(2u,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
          0x002d0000u
#elif GA2_DISC_IS(EIGOU_1)
          0x00300000u
#else
          0x002f0000u
#endif
    );
    ::ga2::store<uint64_t>(frame + 8u, reg(17u));
    put32(17u, kSingleton);
    put32(4u, ::ga2::load<uint32_t>(kSingleton));
    ::ga2::store<uint64_t>(frame, reg(16u));
    const uint32_t existing = low(4u);
    ::ga2::store<uint64_t>(frame + 0x10u, reg(31u)); // bnez delay slot always saves ra.
    const bool existed = existing != 0u;
    if (!existed)
    {
        put32(4u,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
              0x84u
#else
              0x88u
#endif
        );
        const uint32_t allocationSite = 0x20u;
        jal(entry, allocationSite, kAddr_C00059, [&] {
            const uint32_t p = C00059(low(4u)).addr;
            put32(2u, p);
        });
        put(16u, reg(2u));
        put32(4u, low(16u));
        jal(entry, 0x2cu, kAddr_Game_InitObject2D6308, [&] { initialize2dDirect(low(4u)); });
        ::ga2::store<uint32_t>(low(17u), low(16u));
    }
    put32(4u, existed ? existing : low(16u));
    put32(2u, 3u); // delay slot on the final JAL
    const uint32_t setter = kAddr_Game_SetWordBit2_C03952;
    jal(entry, 0x3cu, setter, [&] { (void)setBitDirect(false); });
    // The final JAL delay slot writes v0=3; the setter leaves v0 untouched.
    put32(2u, 3u);
    const int32_t result = static_cast<int32_t>(low(2u));
    finish(entry, frame, 0x20u, 0x54u, 0u, 8u);
    return result;
}

// orig zettai 0x001ee030, mugen-1 0x00206ff8, mugen-2 0x001efae8, eigou-1 0x00213238, eigou-2 0x00207c60; cluster C03803
// Lazily allocates and initializes the shared 2D object, then sets bit 8 in its word at +4.
int32_t Game_C03803()
{
    if (!direct(kAddr_Game_C03803))
    {
        uint32_t object = ::ga2::at<uint32_t>(kSingleton);
        if (!object)
        {
            object = C00059(
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                         0x84u
#else
                         0x88u
#endif
                         )
                         .addr;
            Game_InitObject2D6308(::ga2::gptr<void>(object));
            ::ga2::at<uint32_t>(kSingleton) = object;
        }
        return Game_SetWordBit8_C03953(::ga2::gptr<void>(object));
    }
    const uint32_t entry = kAddr_Game_C03803;
    const uint32_t sp = low(29u), frame = sp - 0x20u;
    put32(29u, frame);
    put32(2u,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
          0x002d0000u
#elif GA2_DISC_IS(EIGOU_1)
          0x00300000u
#else
          0x002f0000u
#endif
    );
    ::ga2::store<uint64_t>(frame + 8u, reg(17u));
    put32(17u, kSingleton);
    put32(4u, ::ga2::load<uint32_t>(kSingleton));
    ::ga2::store<uint64_t>(frame, reg(16u));
    const uint32_t existing = low(4u);
    ::ga2::store<uint64_t>(frame + 0x10u, reg(31u));
    const bool existed = existing != 0u;
    if (!existed)
    {
        put32(4u,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
              0x84u
#else
              0x88u
#endif
        );
        jal(entry, 0x20u, kAddr_C00059, [&] {
            const uint32_t p = C00059(low(4u)).addr;
            put32(2u, p);
        });
        put(16u, reg(2u));
        put32(4u, low(16u));
        jal(entry, 0x2cu, kAddr_Game_InitObject2D6308, [&] { initialize2dDirect(low(4u)); });
        ::ga2::store<uint32_t>(low(17u), low(16u));
    }
    put32(4u, existed ? existing : low(16u));
    put32(2u, 3u);
    jal(entry, 0x3cu, kAddr_Game_SetWordBit8_C03953, [&] { (void)setBitDirect(true); });
    // The final JAL delay slot writes v0=3; the setter leaves v0 untouched.
    put32(2u, 3u);
    const int32_t result = static_cast<int32_t>(low(2u));
    finish(entry, frame, 0x20u, 0x54u, 0u, 8u);
    return result;
}

// orig mugen-1 0x00207218, eigou-1 0x00213458, eigou-2 0x00207e80; cluster C03807
// Lazily creates the 2D singleton and writes the word pointed to by t0 at its +0x7c field.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntryC03807 = 0x00207218u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntryC03807 = 0x00213458u;
#else
constexpr uint32_t kEntryC03807 = 0x00207e80u;
#endif
uint32_t Game_C03807(uint32_t, uint32_t, uint32_t, uint32_t, ::ga2::gptr<uint32_t> input)
{
    if (!direct(kEntryC03807))
    {
        uint32_t object = ::ga2::at<uint32_t>(kSingleton);
        if (!object)
        {
            object = C00059(0x88u).addr;
            Game_InitObject2D6308(::ga2::gptr<void>(object));
            ::ga2::at<uint32_t>(kSingleton) = object;
        }
        ::ga2::store<uint32_t>(object + 0x7cu, ::ga2::load<uint32_t>(input.addr));
        return 3u;
    }
    const uint32_t entry = kEntryC03807;
    const uint32_t sp = low(29u), frame = sp - 0x20u;
    put32(29u, frame);
#if GA2_DISC_IS(MUGEN_1)
    put32(2u, 0x002f0000u);
#else
    put32(2u, 0x00300000u);
#endif
    ::ga2::store<uint64_t>(frame + 0x10u, reg(18u));
    put32(18u, kSingleton);
    ::ga2::store<uint64_t>(frame, reg(16u));
    put32(16u, ::ga2::load<uint32_t>(kSingleton));
    ::ga2::store<uint64_t>(frame + 8u, reg(17u));
    put(17u, reg(8u));
    ::ga2::store<uint64_t>(frame + 0x18u, reg(31u)); // bnez delay slot
    const bool existed = low(16u) != 0u;
    if (!existed)
    {
        put32(4u, 0x88u);
        jal(entry, 0x28u, kAddr_C00059, [&] { put32(2u, C00059(low(4u)).addr); });
        put(16u, reg(2u));
        put32(4u, low(16u));
        jal(entry, 0x34u, kAddr_Game_InitObject2D6308, [&] { initialize2dDirect(low(4u)); });
        ::ga2::store<uint32_t>(low(18u), low(16u));
    }
    put32(3u, ::ga2::load<uint32_t>(static_cast<uint32_t>(reg(17u))));
    put32(2u, 3u);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t jrOff = 0x5cu;
#else
    constexpr uint32_t jrOff = 0x5cu;
#endif
    ::ga2::store<uint32_t>(low(16u) + 0x7cu, low(3u));
    finish(entry, frame, 0x20u, jrOff, 0u, 8u, 0x10u, 0x18u);
    return 3u;
}
#endif

// orig zettai 0x001fc388, mugen-1 0x00215938, mugen-2 0x001fde30, eigou-1 0x002222b0, eigou-2 0x00216698; cluster C04018
// Creates and initializes the two linked allocations stored in the supplied object.
void Game_C04018(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t vectorBytes = 0x00080000u;
#else
    constexpr uint32_t vectorBytes = 0x00100000u;
#endif
    if (!direct(kAddr_Game_C04018))
    {
        ::ga2::field<uint32_t>(self, 0x10u) = 0u;
        const uint32_t vector = C00061(vectorBytes).addr;
        ::ga2::field<uint32_t>(self, 8u) = vector;
        const uint32_t node = C00059(0x44u).addr;
        ::ga2::field<uint32_t>(self, 4u) = node;
        Common_InitLinkedRecord_C04526(::ga2::gptr<void>(node), vector, vectorBytes);
        Unknown_StoreTwoWords_C04527(::ga2::gptr<void>(node),
#if GA2_DISC_IS(ZETTAI)
                                     0x001fc450u,
#elif GA2_DISC_IS(MUGEN_1)
                                     0x00215a00u,
#elif GA2_DISC_IS(MUGEN_2)
                                     0x001fdef8u,
#elif GA2_DISC_IS(EIGOU_1)
                                     0x00222378u,
#else
                                     0x00216760u,
#endif
                                     self.addr);
        return;
    }
    const uint32_t entry = kAddr_Game_C04018;
    const uint32_t frame = low(29u) - 0x10u;
    put32(29u, frame);
    ::ga2::store<uint64_t>(frame, reg(16u));
    put(16u, reg(4u));
    ::ga2::store<uint64_t>(frame + 8u, reg(31u));
    put32(4u, vectorBytes);
    ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16u)), 0x10u) = 0u; // instruction before the first JAL
    jal(entry, 0x14u, kAddr_C00061, [&] { put32(2u, C00061(low(4u)).addr); });
    put32(4u, 0x44u);
    ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16u)), 8u) =
        low(2u); // delay slot before the second allocator transfer
    jal(entry, 0x20u, kAddr_C00059, [&] { put32(2u, C00059(low(4u)).addr); });
    put32(5u, ::ga2::load<uint32_t>(low(16u) + 8u));
    ::ga2::field<uint32_t>(::ga2::gptr<void>(low(16u)), 4u) = low(2u);
    put32(4u, low(2u));
    put32(6u, vectorBytes); // C04526 JAL delay LUI
    const uint32_t record = low(4u), vector = low(5u);
    jal(entry, 0x34u, kAddr_Common_InitLinkedRecord_C04526, [&] {
        const uint32_t result = Common_InitLinkedRecord_C04526(::ga2::gptr<void>(record), vector, low(6u)).addr;
        put32(2u, result);
    });
#if GA2_DISC_IS(ZETTAI)
    put32(5u, 0x00200000u);
    const uint32_t storeArg = 0x001fc450u;
#elif GA2_DISC_IS(MUGEN_1)
    put32(5u, 0x00210000u);
    const uint32_t storeArg = 0x00215a00u;
#elif GA2_DISC_IS(MUGEN_2)
    // LUI a1,0x20; ADDIU a1,a1,-0x2108 in the stock delay slot.
    put32(5u, 0x00200000u);
    const uint32_t storeArg = 0x001fdef8u;
#elif GA2_DISC_IS(EIGOU_1)
    put32(5u, 0x00230000u);
    const uint32_t storeArg = 0x00222378u;
#else
    put32(5u, 0x00210000u);
    const uint32_t storeArg = 0x00216760u;
#endif
    put32(4u, ::ga2::load<uint32_t>(low(16u) + 4u));
    put32(6u, low(16u));
    put32(5u, storeArg); // JAL delay-slot ADDIU after its LUI
    const uint32_t recordOut = low(4u), owner = low(6u), first = low(5u);
    jal(entry, 0x48u, kAddr_Unknown_StoreTwoWords_C04527,
        [&] { Unknown_StoreTwoWords_C04527(::ga2::gptr<void>(recordOut), first, owner); });
    finish(entry, frame, 0x10u, 0x58u, 0u);
}

// orig zettai 0x002159d8, mugen-1 0x0022f208, mugen-2 0x00217488, eigou-1 0x0023bf08, eigou-2 0x00230278; cluster C04371
// Runs the four-table copy, then compares two pairs of globals and conditionally writes the match into self.
int32_t Game_C04371(::ga2::gptr<void> self)
{
    if (!direct(kAddr_Game_C04371))
    {
        Game_CopyFourTables_C04259(self);
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t firstAAddr = 0x002cdc5cu, firstBAddr = 0x007edd00u, secondAAddr = 0x002ce084u,
                           secondBAddr = 0x002ce11cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t firstAAddr = 0x002ea25cu, firstBAddr = 0x0050b840u, secondAAddr = 0x002ea684u,
                           secondBAddr = 0x002ea71cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t firstAAddr = 0x002cf75cu, firstBAddr = 0x007ef980u, secondAAddr = 0x002cfb84u,
                           secondBAddr = 0x002cfc1cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t firstAAddr = 0x002f835cu, firstBAddr = 0x0051a0c0u, secondAAddr = 0x002f8784u,
                           secondBAddr = 0x002f881cu;
#else
        constexpr uint32_t firstAAddr = 0x002eb31cu, firstBAddr = 0x0050ccc0u, secondAAddr = 0x002eb744u,
                           secondBAddr = 0x002eb7dcu;
#endif
        const uint32_t firstA = ::ga2::load<uint32_t>(firstAAddr), firstB = ::ga2::load<uint32_t>(firstBAddr);
        const uint32_t secondA = ::ga2::load<uint32_t>(secondAAddr), secondB = ::ga2::load<uint32_t>(secondBAddr);
        if (firstA == firstB && secondA == secondB)
        {
            ::ga2::store<uint32_t>(self.addr + 0xacu, secondA);
            ::ga2::store<uint32_t>(self.addr + 0xa8u, firstA);
            return 0;
        }
        return -1;
    }
    const uint32_t entry = kAddr_Game_C04371;
    const uint32_t frame = low(29u) - 0x10u;
    put32(29u, frame);
    ::ga2::store<uint64_t>(frame, reg(16u));
    ::ga2::store<uint64_t>(frame + 8u, reg(31u));
    put(16u, reg(4u));
    // The JAL's daddu s0,a0 delay slot makes self live across the callee.
    jal(entry, 0x0cu, kAddr_Game_CopyFourTables_C04259,
        [&] { put32(2u, Game_CopyFourTables_C04259(::ga2::gptr<void>(low(4u)))); });
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t firstA = 0x002cdc5cu, firstB = 0x007edd00u, secondA = 0x002ce084u, secondB = 0x002ce11cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t firstA = 0x002ea25cu, firstB = 0x0050b840u, secondA = 0x002ea684u, secondB = 0x002ea71cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t firstA = 0x002cf75cu, firstB = 0x007ef980u, secondA = 0x002cfb84u, secondB = 0x002cfc1cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t firstA = 0x002f835cu, firstB = 0x0051a0c0u, secondA = 0x002f8784u, secondB = 0x002f881cu;
#else
    constexpr uint32_t firstA = 0x002eb31cu, firstB = 0x0050ccc0u, secondA = 0x002eb744u, secondB = 0x002eb7dcu;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t firstAHigh = 0x002d0000u, firstBHigh = 0x007f0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t firstAHigh = 0x002f0000u, firstBHigh = 0x00510000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t firstAHigh = 0x00300000u, firstBHigh = 0x00520000u;
#else
    constexpr uint32_t firstAHigh = 0x002f0000u, firstBHigh = 0x00510000u;
#endif
    put32(2u, firstAHigh); // LUI v0 immediate, not the effective address high word.
    put32(4u, firstBHigh); // LUI a0 immediate, not the effective address high word.
    put32(6u, ::ga2::load<uint32_t>(firstA));
    put32(3u, ::ga2::load<uint32_t>(firstB));
    put32(2u, 0xffffffffu); // first BNE delay-slot addiu executes on both outcomes
    if (low(6u) != low(3u))
    {
        finish(entry, frame, 0x10u, 0x58u, 0u);
        return -1;
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t secondAHigh = 0x002d0000u, secondBHigh = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t secondAHigh = 0x002f0000u, secondBHigh = 0x002f0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t secondAHigh = 0x00300000u, secondBHigh = 0x00300000u;
#else
    constexpr uint32_t secondAHigh = 0x002f0000u, secondBHigh = 0x002f0000u;
#endif
    put32(3u, secondAHigh);
    put32(4u, secondBHigh);
    put32(5u, ::ga2::load<uint32_t>(secondA));
    put32(3u, ::ga2::load<uint32_t>(secondB));
    if (low(5u) != low(3u))
    {
        put(16u, ::ga2::load<uint64_t>(frame)); // taken BNEL executes its LD s0 delay slot
        finish(entry, frame, 0x10u, 0x58u, 0u);
        return -1;
    }
    ::ga2::store<uint32_t>(low(16u) + 0xacu, low(5u));
    put32(2u, 0u);
    ::ga2::store<uint32_t>(low(16u) + 0xa8u, low(6u));
    finish(entry, frame, 0x10u, 0x58u, 0u);
    return static_cast<int32_t>(low(2u));
}

// orig zettai 0x00185a28, mugen-2 0x001874c8; cluster C06920
// Copies the two range floats only when the range-base helper returns 10.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void Game_C06920(::ga2::gptr<void> self, ::ga2::gptr<float> out0, ::ga2::gptr<float> out1)
{
    if (!direct(kAddr_Game_C06920))
    {
        if (Game_RangeBaseOfWord168(self) == 10)
        {
            ::ga2::store<uint32_t>(out0.addr, ::ga2::load<uint32_t>(self.addr + 0x6a0u));
            ::ga2::store<uint32_t>(out1.addr, ::ga2::load<uint32_t>(self.addr + 0x6a4u));
        }
        return;
    }
    const uint32_t entry = kAddr_Game_C06920;
    const uint32_t frame = low(29u) - 0x20u;
    put32(29u, frame);
    ::ga2::store<uint64_t>(frame, reg(16u));
    put(16u, reg(4u));
    ::ga2::store<uint64_t>(frame + 8u, reg(17u));
    put(17u, reg(5u));
    ::ga2::store<uint64_t>(frame + 0x10u, reg(18u));
    ::ga2::store<uint64_t>(frame + 0x18u, reg(31u));
    put(18u, reg(6u)); // JAL delay slot
    jal(entry, 0x1cu, kAddr_Game_RangeBaseOfWord168, [&] {
        const int32_t state = Game_RangeBaseOfWord168(::ga2::gptr<void>(low(16u)));
        // Callee: LW a0,+168; exact branch result and terminal v1 for every interval.
        const uint32_t raw = ::ga2::load<uint32_t>(low(16u) + 0x168u);
        put32(4u, raw);
        uint32_t v1 = 0u;
        int32_t result = state;
        if (raw == 0u)
            v1 = 0xffffffffu;
        else if (raw - 1u < 5u)
            v1 = 1u;
        else if (raw - 0xau < 0x28u)
            v1 = 1u;
        else if (raw == 0x32u)
            v1 = 0x32u;
        else if (raw - 0x33u < 6u)
            v1 = 1u;
        else if (raw - 0x3cu < 0xau)
            v1 = 1u;
        else if (raw - 0x46u < 0xau)
        {
            v1 = 1u;
            put32(4u, 0xffffffffu);
        }
        else
        {
            v1 = 0u;
            put32(4u, 0xffffffffu);
        }
        put32(3u, v1);
        put(2u, static_cast<uint64_t>(static_cast<int64_t>(result)));
        ::ga2::g_env.ctx->branch_pc = kAddr_Game_RangeBaseOfWord168 + 0x6cu;
        // MIPS64 XORI zero-extends its immediate and preserves r2's upper lane.
        put(2u, reg(2u) ^ 0xau);
    });
    const bool match = low(2u) == 0u;
    put32(16u, low(16u) + 0x650u); // bnez delay-slot addiu always executes.
    if (match)
    {
        const uint32_t object = low(16u);
        const uint32_t x = ::ga2::load<uint32_t>(object + 0x50u);
        const uint32_t y = ::ga2::load<uint32_t>(object + 0x54u);
        ::ga2::store<uint32_t>(low(17u), x);
        ::ga2::store<uint32_t>(low(18u), y);
        ::ga2::g_env.ctx->f[0] = std::bit_cast<float>(x);
        ::ga2::g_env.ctx->f[1] = std::bit_cast<float>(y);
    }
    finish(entry, frame, 0x20u, 0x50u, 0u, 8u, 0x10u, 0x18u);
}
#endif

GA2_END_DISC_NS

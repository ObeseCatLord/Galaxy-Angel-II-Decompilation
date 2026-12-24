// t237 test support: a thread runner, the SCREAM command buffer, the sound command records and a recording stub.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t157_support.h"
#include "w_t194_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t237test
{
    using ::ga2::gptr;
    using namespace t194test;

    constexpr uint32_t perDisc237(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
    {
        const uint32_t values[5]{a, b, c, d, e}; // zettai, mugen-1, mugen-2, eigou-1, eigou-2
        return values[GA2_DISC];
    }
    constexpr bool kNear237 = !GA2_FAMILY_IS(A);
    constexpr uint32_t kDefaultHeap = perDisc237(0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u);
    constexpr uint32_t kSelf = 0x00a00000u, kObject = 0x00a10000u, kEntry = 0x00a21000u, kSend = 0x00a22000u,
                       kSendB = 0x00a24000u, kRecords = 0x00a26000u, kRecordsB = 0x00a27000u, kVtable = 0x00a28000u,
                       kMgr = 0x00a29000u, kNodes = 0x00a2a000u, kStubA = 0x002bfb00u, kStubB = 0x002bfb40u,
                       kBlock = 0x00b00000u;

    // Runs `body` on a thread of the world's scheduler, on a sane stack.
    template <class Body>
    void go(World &world, Body body)
    {
        onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
            c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            set(c, 29u, kSp);
            ::ga2::g_env.ctx = &c;
            body(c, rt);
        });
    }

    // The calls a stub received: a0..a3 each.
    inline std::vector<std::array<uint64_t, 4>> &calls()
    {
        static std::vector<std::array<uint64_t, 4>> seen;
        return seen;
    }
    inline uint32_t &stubResult()
    {
        static uint32_t value = 0u;
        return value;
    }
    inline void stub237(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        calls().push_back({get(*ctx, 4u), get(*ctx, 5u), get(*ctx, 6u), get(*ctx, 7u)});
        set(*ctx, 2u, stubResult());
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }

    // The SCREAM driver's send buffer empty, its commits held.
    inline void seedScream(World &world)
    {
        seedPrinter(world.runtime);
        put32(kData_Word_ScreamIndex_t200, 0u);
        put32(kData_Ptr_ScreamSend_t200, kSend);
        put32(kData_Ptr_ScreamSend_t200 + 4u, kSendB);
        std::memset(mem(kSend), 0xcc, 0x1800u);
        std::memset(mem(kRecords), 0xcc, 0x200u);
        put32(kSend, 0u);
        put32(kData_Word_ScreamFree_t200, 0xff0u); // of 0x1000: the first command goes to +0x10
        put32(kData_Word_ScreamFree_t200 + 4u, 0xff0u);
        put32(kData_Ptr_ScreamRecords_t200, kRecords);
        put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecordsB);
        put32(kData_Word_ScreamHold_t200, 1u);
        put32(kData_Word_ScreamPending_t200, 0u);
        put32(kData_Word_ScreamQuiet_t200, 1u);
        put32(kData_Word_ScreamLoadPending_t190, 0u);
    }
    struct Scream
    {
        uint32_t number;
        std::vector<uint32_t> words;
    };
    inline std::vector<Scream> scream()
    {
        std::vector<Scream> out;
        uint32_t at = kSend + 0x10u;
        while (out.size() < 64u && half(at) != 0xccccu)
        {
            Scream command{half(at), {}};
            const uint32_t size = half(at + 2u);
            for (uint32_t i = 0; i < size / 4u && i < 8u; ++i)
                command.words.push_back(get32(at + 4u + 4u * i));
            out.push_back(command);
            at += 4u + size;
        }
        return out;
    }
    inline bool commandIs(const Scream &c, uint32_t number, std::vector<uint32_t> words)
    {
        return c.number == number && c.words == words;
    }

    // The sound command area empty (the lock is free).
    inline void seedSound(World &world)
    {
        seedPrinter(world.runtime);
        put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
        put32(kData_Byte_SoundLockCount_t165, 0u);
        put32(kData_Word_SndCmd_t185, 0xffffffffu);
        put32(kData_Word_SndCmdOffset_t185, 4u);
        put32(kData_Word_SndCmdCount_t185, 0u);
        put32(kData_Word_SndCmdSerial_t185, 9u);
        putHalf(kData_Half_SndCmdFull_t185, 0u);
        std::memset(mem(kData_Buf_SndCmd_t185), 0xee, 0x200u);
    }

    // A voice entry at `entry` with a handle: flags, +4 handle, +8 state.
    inline void seedEntry(uint32_t entry, uint32_t flags, uint32_t handle, uint32_t state)
    {
        std::memset(mem(entry), 0, 0x40u);
        put32(entry, flags);
        put32(entry + 4u, handle);
        put32(entry + 8u, state);
    }

    // The entry pool with `count` free entries: node i at kNodes + 0x20 * i holds entry kEntry + 0x40 * i.
    inline void seedEntryPool(uint32_t count)
    {
        const uint32_t lists = kData_PoolLists_2ba178;
        constexpr uint32_t kEnd = kNodes + 0x400u, kUsed = kNodes + 0x440u;
        std::memset(mem(kNodes), 0, 0x500u);
        for (uint32_t i = 0; i < count; ++i)
        {
            put32(kNodes + 0x20u * i, i + 1u < count ? kNodes + 0x20u * (i + 1u) : kEnd);
            put32(kNodes + 0x20u * i + 4u, i == 0u ? lists : kNodes + 0x20u * (i - 1u));
            put32(kNodes + 0x20u * i + 8u, kEntry + 0x40u * i);
        }
        put32(lists, kNodes);
        put32(lists + 0xcu, kUsed);
        put32(lists + 0x18u, count);
    }
}
GA2_END_DISC_NS

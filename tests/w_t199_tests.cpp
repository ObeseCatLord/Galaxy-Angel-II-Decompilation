// t199 tests: the SDK routines (C05064, C05221, C05273) and the two sound settings (C00672, C00709), on real EE threads
// (w_t169_support.h). Expected values are worked out here from the listings' effects.
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t199.h"
#include "w_t169_support.h"

#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kEntries199 = 0x00610000u, kCmd199 = 0x00030000u, kServer199 = 0x00020000u;
        constexpr uint32_t kData199 = 0x00620000u;

        void half199t(uint32_t at, uint16_t v) { std::memcpy(mem(at), &v, 2); }
        uint16_t getHalf199t(uint32_t at)
        {
            uint16_t v;
            std::memcpy(&v, mem(at), 2);
            return v;
        }

        // `slots` free packets for sceSifCallRpc and a client bound to a server
        void rpc199(uint32_t client, uint32_t slots)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kEntries199), 0, 0x400u);
            put32(table, 7u);
            put32(table + 4u, kEntries199);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, kCmd199);
            std::memset(mem(client), 0, 0x40u);
            put32(client + 0x14u, kServer199);
            put32(client + 0x24u, 0x11223344u);
        }

        // Plays the IOP once: when the caller sleeps on the client's semaphore, `reply` runs and the semaphore is
        // signalled. The thread can start again from its entry after a switch: the position is in *served.
        Body server199(World &world, uint32_t client, std::function<void()> reply, size_t *served)
        {
            return [&world, client, reply = std::move(reply), served](R5900Context &c, PS2Runtime &) {
                ::ga2::g_env.ctx = &c;
                while (*served < 1u)
                {
                    int id = 0;
                    bool waiting = false;
                    for (unsigned tries = 0; tries < 2000000u && !waiting; ++tries)
                    {
                        id = static_cast<int32_t>(get32(client + 8u));
                        const auto *semaphore = id > 0 ? world.runtime.eeScheduler().semaphore(id) : nullptr;
                        waiting = semaphore && semaphore->waiters.size() == 1u;
                        if (!waiting)
                            ::ga2::abi::spin(64u);
                    }
                    if (!waiting)
                        break;
                    reply();
                    ++*served;
                    ::ga2::g_env.ctx = &c;
                    (void)SignalSema(static_cast<uint64_t>(id));
                }
            };
        }

        // Calls Fn on the waiter thread as a guest entry or as a C++ call.
        template <auto Fn, class Direct>
        int32_t call199(bool guest, uint32_t entry, R5900Context &c, PS2Runtime &rt, std::initializer_list<uint64_t> args,
                        Direct &&direct)
        {
            ::ga2::g_env.ctx = &c;
            if (guest)
                return static_cast<int32_t>(enter<Fn>(entry, c, rt, args));
            set(c, 29u, kSp);
            c.pc = 0x00400100u;
            return static_cast<int32_t>(direct());
        }

        // ------------------------------------------------------------------------------------------ C05064
        void transferTailCases()
        {
            const uint32_t client = kData_Obj_SdRemoteClient_t185, buf = kData_Buf_SdRemote_t185, self = kData199;
            for (const bool guest : {false, true})
            {
                World world;
                rpc199(client, 2u);
                std::memset(mem(buf), 0, 0x40u);
                std::memset(mem(self), 0x66, 0x60u);
                half199t(self + 4u, 0x8003u);
                put32(self + 0x48u, 0x80200000u);
                put32(self + 0x4cu, 0x2000u);
                put32(self + 0x54u, 0x90000020u);
                int32_t result = 1234;
                size_t served = 0u;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        set(c, 11u, 0x55667788ull);
                        result = call199<&Sound_StartBlockTransferTail_C05064>(
                            guest, kAddr_Sound_StartBlockTransferTail_C05064, c, rt, {self},
                            [&] { return Sound_StartBlockTransferTail_C05064(gptr<void>(self)); });
                    },
                    server199(world, client, [&] { put32(buf, 0x6160u); }, &served), 2);
                GA2T_CHECK(served == 1u && result == 0x6160);
                GA2T_CHECK(get32(buf + 4u) == 0x8003u && get32(buf + 0xcu) == 0x80200000u && get32(buf + 0x10u) == 0x2000u);
                GA2T_CHECK(get32(self) == 2u);
            }
        }

        // ------------------------------------------------------------------------------------------ C05221
        void readClockCases()
        {
            const uint32_t client = kData_Sif_ClientCdScmd_t190, reply = kData_CdReply_t199, clock = kData199;
            struct Case
            {
                int32_t free; // the S command semaphore's count
                uint32_t slots, result;
            };
            const Case cases[] = {{1, 4u, 1u}, {1, 4u, 0xfffffff5u}, {0, 4u, 1u}, {1, 0u, 1u}};
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    put32(kData_Word_CdNcmdSema_t107, 1u);
                    put32(kData_Word_CdRcmdSema_t107, 3u);
                    put32(kData_Word_SifRpcInitialized_t187, 1u);
                    std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x40u);
                    put32(kData_Word_CdBusy_t173, 0u);
                    put32(kData_Word_CdDebug_t190, 0u);
                    rpc199(client, k.slots);
                    const int sema = world.semaphore(k.free);
                    put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(sema));
                    put32(kData_Word_CdScmdSema_t107, static_cast<uint32_t>(sema));
                    put32(kData_Word_CdScmdBound_t190, 0u);
                    put32(kData_Word_CdScmdNumber_t190, 0x44u);
                    std::memset(mem(reply), 0, 0x20u);
                    std::memset(mem(clock), 0xcc, 0x10u);
                    int32_t result = 1234;
                    size_t served = 0u;
                    world.run(
                        [&](R5900Context &c, PS2Runtime &rt) {
                            result = call199<&Sce_CdReadClock_C05221>(
                                guest, kAddr_Sce_CdReadClock_C05221, c, rt, {clock},
                                [&] { return Sce_CdReadClock_C05221(gptr<void>(clock)); });
                        },
                        server199(
                            world, client,
                            [&] {
                                put32(reply, k.result);
                                put32(reply + 4u, 0x20304000u);
                                put32(reply + 8u, 0x26122209u);
                            },
                            &served),
                        2);
                    const bool sent = k.free != 0 && k.slots != 0u;
                    GA2T_CHECK(result == (sent ? static_cast<int32_t>(k.result) : 0));
                    GA2T_CHECK(served == (sent ? 1u : 0u));
                    GA2T_CHECK(world.count(sema) == k.free);
                    GA2T_CHECK(get32(kData_Word_CdScmdNumber_t190) == (k.free != 0 ? 0xfu : 0x44u));
                    GA2T_CHECK(get32(clock) == (sent ? 0x20304000u : 0xccccccccu));
                    GA2T_CHECK(get32(clock + 4u) == (sent ? 0x26122209u : 0xccccccccu));
                    GA2T_CHECK(get32(clock + 8u) == 0xccccccccu);
                    if (sent)
                    {
                        GA2T_CHECK(get32(kEntries199 + 0x20u) == 1u && get32(kEntries199 + 0x24u) == 0u);
                        GA2T_CHECK(get32(kEntries199 + 0x28u) == reply && get32(kEntries199 + 0x2cu) == 0x10u);
                    }
                }
        }

        // ------------------------------------------------------------------------------------------ C05273
        void outputFrameCases()
        {
            constexpr uint32_t dec = kData199, own = kData199 + 0x1000u;
            constexpr uint32_t request = kData199 + 0x2000u; // five requests, 0x100 apart: A, B, then the field pairs
            struct Case
            {
                uint32_t flag, structure, picture, state;
                int32_t used;  // the request whose +0x5c reaches dec+0xe0 (-1: nothing put out)
                int32_t later; // field pictures: the other one (-1: a frame picture)
                uint32_t result, stateAfter;
            };
            const Case cases[] = {
                {1u, 3u, 3u, 1u, 0, -1, 2u, 2u},   {1u, 2u, 3u, 1u, 1, -1, 2u, 2u},
                {1u, 3u, 1u, 1u, 3, 2, 2u, 2u},    {1u, 1u, 1u, 1u, 5, 4, 2u, 2u},
                {1u, 3u, 2u, 0u, 2, 3, 1u, 0u},    {1u, 1u, 2u, 3u, 4, 5, 1u, 3u},
                {0u, 3u, 3u, 1u, -1, -1, 2u, 2u},  {0u, 3u, 3u, 7u, -1, -1, 1u, 7u},
            };
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    std::memset(mem(dec), 0, 0x1000u);
                    std::memset(mem(own), 0, 0x100u);
                    std::memset(mem(request), 0, 0x600u);
                    put32(dec + 0x868u, own);
                    put32(dec + 0x160u, k.structure);
                    put32(dec + 0x184u, k.picture);
                    put32(dec + 0x108u, k.state);
                    put32(dec + 0xe0u, 0xeeeeu);
                    put32(dec + 0xc8u, 0xeeeeu);
                    put32(dec + 0xccu, 0xeeeeu);
                    put32(dec + 0x1d4u, request);
                    put32(dec + 0x1c8u, request + 0x100u);
                    put32(dec + 0x1e4u, request + 0x200u);
                    put32(dec + 0x1f4u, request + 0x300u);
                    put32(dec + 0x1d8u, request + 0x400u);
                    put32(dec + 0x1e8u, request + 0x500u);
                    for (uint32_t i = 0; i < 6u; ++i)
                    {
                        put32(request + 0x100u * i + 0x5cu, 0x500u + i);
                        put32(request + 0x100u * i + 0x44u, 0x440u + i);
                        put32(request + 0x100u * i + 0x48u, 0x480u + i);
                    }
                    int32_t result = 1234;
                    world.run(
                        [&](R5900Context &c, PS2Runtime &rt) {
                            result = call199<&Sce_MpegOutputFrame_C05273>(
                                guest, kAddr_Sce_MpegOutputFrame_C05273, c, rt, {dec, 7u, k.flag},
                                [&] { return Sce_MpegOutputFrame_C05273(gptr<void>(dec), 7, k.flag); });
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    GA2T_CHECK(static_cast<uint32_t>(result) == k.result);
                    GA2T_CHECK(get32(dec + 0x108u) == k.stateAfter);
                    GA2T_CHECK(get32(dec + 0xe0u) == (k.used < 0 ? 0xeeeeu : 0x500u + static_cast<uint32_t>(k.used)));
                    GA2T_CHECK(get32(dec + 0xc8u) == (k.used < 0 ? 0xeeeeu : 0x440u + static_cast<uint32_t>(k.used)));
                    const int32_t middle = k.later < 0 ? k.used : k.later;
                    GA2T_CHECK(get32(dec + 0xccu) == (k.used < 0 ? 0xeeeeu : 0x480u + static_cast<uint32_t>(middle)));
                }
        }

        // ------------------------------------------------------------------------------------------ sound
        void seedSound199()
        {
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            half199t(kData_Half_SndCmdFull_t185, 0u);
            for (uint32_t i = 0; i < 0x30u; ++i) // the tables hold 0x30 voices
            {
                put32(kData_PairTab250 + 4u * i, 0u);
                half199t(kData_PairTab190 + 2u * i, 0x7a7au);
                half199t(kData_PairTab1F0 + 2u * i, 0x7b7bu);
            }
            rpc199(kData_Obj_SndRpcClient_t185, 16u);
        }
        bool voice199t(uint32_t id, int32_t first, int32_t second)
        {
            return getHalf199t(kData_PairTab190 + 2u * id) == static_cast<uint16_t>(first) &&
                   getHalf199t(kData_PairTab1F0 + 2u * id) == static_cast<uint16_t>(second);
        }
        bool untouched199t(uint32_t id) { return voice199t(id, 0x7a7a, 0x7b7b); }

        void soundSwitchCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kChannel = 0xfcu, kSource = 0xd0u;
#else
            constexpr uint32_t kChannel = 0xd4u, kSource = 0xa8u;
#endif
            constexpr uint32_t self = kData199;
            struct Case
            {
                uint32_t current;
                int64_t value;
                uint32_t lastFlags, lastVoice;
                int32_t result;
            };
            const Case cases[] = {
                {0u, 1, 1u, 0x11u, 0},         {1u, 0, 3u, 0x11u, 0},          {0u, 1, 2u, 0x11u, 0},
                {0u, 1, 1u, 0x30u, -1},        {5u, 5, 1u, 0x11u, 5},          {0x80000001u, -0x7fffffffll, 1u, 0x11u,
                                                                                static_cast<int32_t>(0x80000001u)},
                {5u, 0x100000005ll, 1u, 0x11u, 0},
            };
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    seedSound199();
                    std::memset(mem(self), 0, 0x400u);
                    put32(self, k.current);
                    const uint32_t flags[4] = {1u, 2u, 3u, k.lastFlags}, voices[4] = {4u, 6u, 9u, k.lastVoice};
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        const uint32_t source = self + kSource + 0x48u * i;
                        put32(source, flags[i]);
                        put32(source + 0xcu, 0x3e800000u);      // 0.25, so the scaled factor is 2
                        put32(source + 0x10u, 100u + i);        // used with value 0
                        put32(source + 0x18u, 200u + i);        // used with a value
                        put32(source + 0x1cu, 300u + i);
                        put32(self + kChannel + 0x48u * i, voices[i]);
                    }
                    int32_t result = 1234;
                    world.run(
                        [&](R5900Context &c, PS2Runtime &rt) {
                            result = call199<&Common_SetSoundSwitch_C00672>(
                                guest, kAddr_Common_SetSoundSwitch_C00672, c, rt, {self, static_cast<uint64_t>(k.value)},
                                [&] { return Common_SetSoundSwitch_C00672(gptr<void>(self), k.value); });
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    GA2T_CHECK(result == k.result);
                    const bool changed = static_cast<int64_t>(static_cast<int32_t>(k.current)) != k.value;
                    const uint32_t stored = static_cast<uint32_t>(k.value);
                    GA2T_CHECK(get32(self) == stored);
                    GA2T_CHECK(untouched199t(5u));
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        if (voices[i] >= 0x30u)
                            continue;
                        if (!changed || (flags[i] & 1u) == 0u)
                        {
                            GA2T_CHECK(untouched199t(voices[i]));
                            continue;
                        }
                        const int32_t scale = (flags[i] & 2u) != 0u ? 2 : 1;
                        if (stored != 0u)
                            GA2T_CHECK(voice199t(voices[i], scale * static_cast<int32_t>(200u + i),
                                                 scale * static_cast<int32_t>(300u + i)));
                        else
                            GA2T_CHECK(voice199t(voices[i], scale * static_cast<int32_t>(100u + i), 0));
                    }
                }
        }

        void stereoSwitchCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kBlock = 0x7800u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBlock = 0x8340u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBlock = 0xd840u;
#else
            constexpr uint32_t kBlock = 0xab40u;
#endif
            constexpr uint32_t self = 0x00900000u, block = self + kBlock;
            struct Case
            {
                uint32_t current;
                int64_t value;
                int32_t off, volume, other;
                uint32_t second;
                int32_t result;
            };
            const Case cases[] = {
                {0u, 1, 0, 100, 200, 9u, 0},     {1u, 0, 0, 100, 200, 9u, 0},     {1u, 0, 5, -7, 9, 9u, 0},
                {1u, 0, 0, -8, -1, 9u, 0},       {0u, 1, 0, 100, 200, 0x31u, -1}, {0u, 1, -3, 100, 200, 9u, -3},
                {6u, 6, 0, 100, 200, 9u, 6},     {0u, 0x100000000ll, 0, 100, 200, 9u, 0},
            };
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    seedSound199();
                    std::memset(mem(self), 0, 0x10u);
                    std::memset(mem(block), 0, 0x60u);
                    put32(self, k.current);
                    put32(block + 0x18u, 5u);
                    put32(block + 0x30u, k.second);
                    put32(block + 0x40u, static_cast<uint32_t>(k.off));
                    put32(block + 0x48u, static_cast<uint32_t>(k.volume));
                    put32(block + 0x4cu, static_cast<uint32_t>(k.other));
                    int32_t result = 1234;
                    world.run(
                        [&](R5900Context &c, PS2Runtime &rt) {
                            result = call199<&Common_SetStereoSwitch_C00709>(
                                guest, kAddr_Common_SetStereoSwitch_C00709, c, rt, {self, static_cast<uint64_t>(k.value)},
                                [&] { return Common_SetStereoSwitch_C00709(gptr<void>(self), k.value); });
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    GA2T_CHECK(result == k.result);
                    GA2T_CHECK(get32(self) == static_cast<uint32_t>(k.value));
                    const bool changed = static_cast<int64_t>(k.current) != k.value;
                    if (!changed || k.off < 0)
                    {
                        GA2T_CHECK(untouched199t(5u) && untouched199t(9u));
                        continue;
                    }
                    if (k.value != 0)
                    {
                        GA2T_CHECK(voice199t(5u, k.volume, 0));
                        if (k.second < 0x30u)
                            GA2T_CHECK(voice199t(9u, 0, k.other));
                    }
                    else
                    {
                        GA2T_CHECK(voice199t(5u, k.volume / 2, 0)); // toward zero
                        GA2T_CHECK(voice199t(9u, k.other / 2, 0));
                    }
                }
        }
    }

    int runW199TransferTail()
    {
        const int before = counters().failures;
        transferTailCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199TransferTail);

    int runW199ReadClock()
    {
        const int before = counters().failures;
        readClockCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199ReadClock);

    int runW199OutputFrame()
    {
        const int before = counters().failures;
        outputFrameCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199OutputFrame);

    int runW199SoundSwitch()
    {
        const int before = counters().failures;
        soundSwitchCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199SoundSwitch);

    int runW199StereoSwitch()
    {
        const int before = counters().failures;
        stereoSwitchCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199StereoSwitch);
}
GA2_END_DISC_NS

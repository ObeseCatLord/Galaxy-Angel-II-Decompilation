// t193: the natives that go through sceSdRemote (C05069, C05075, C07269). Device model: sceSdRemote with block 1 is a
// blocking SIF RPC in the runtime; the waiter thread sleeps on the client's semaphore and a lower-priority writer thread
// plays the IOP: it records the words the call sent (buffer +4..+0x18), puts its answer in buffer word 0 and signals.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t193.h"
#include "w_t179_support.h"

#include <array>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t179test;

    namespace
    {
        constexpr uint32_t kRpcEntries193 = 0x00610000u, kRpcCmd193 = 0x00030000u, kRpcServer193 = 0x00020000u;

        using Sent193 = std::array<uint32_t, 6>;
        void putHalf193(uint32_t at, uint16_t value) { std::memcpy(mem(at), &value, 2); }

        void seedRpc193()
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175, client = kData_Obj_SdRemoteClient_t185;
            std::memset(mem(kRpcEntries193), 0, 0x400u);
            put32(table, 7u);
            put32(table + 4u, kRpcEntries193);
            put32(table + 8u, 16u);
            put32(kData_Word_SifCmdData_t157, kRpcCmd193);
            std::memset(mem(client), 0, 0x30u);
            put32(client + 0x14u, kRpcServer193);
            put32(client + 0x24u, 0x11223344u);
            std::memset(mem(kData_Buf_SdRemote_t185), 0, 0x40u);
        }

        // Runs body on the waiter thread and answers its calls one by one; `after` runs before each signal.
        std::vector<Sent193> serve193(World &world, const Body &body, const std::vector<uint32_t> &replies,
                                      const std::function<void(size_t)> &after = {})
        {
            std::vector<Sent193> sent;
            world.run(
                body,
                [&](R5900Context &, PS2Runtime &rt) {
                    // A transfer to the waiter may restart this thread at its entry: how far it got is in `sent`.
                    while (sent.size() < replies.size())
                    {
                        const size_t n = sent.size();
                        const int id = static_cast<int32_t>(get32(kData_Obj_SdRemoteClient_t185 + 8u));
                        if (world.waiters(id) != 1u)
                            break;
                        Sent193 words{};
                        for (uint32_t i = 0; i < 6u; ++i)
                            words[i] = get32(kData_Buf_SdRemote_t185 + 4u + 4u * i);
                        sent.push_back(words);
                        put32(kData_Buf_SdRemote_t185, replies[n]);
                        if (after)
                            after(n);
                        rt.eeScheduler().signalSemaphore(id, false);
                        rt.eeScheduler().transferIfRequested(false); // the waiter runs up to its next wait
                    }
                },
                2);
            return sent;
        }
        uint32_t function193(size_t call) { return get32(kRpcEntries193 + 0x40u * static_cast<uint32_t>(call) + 0x20u); }
    }

    int runW193RingSend()
    {
        const int before = counters().failures;
        constexpr uint32_t kRing = 0x00620000u, kObj193 = 0x00630000u, kIop = 0x00040000u;
        constexpr uint32_t kSize = 0x1000u, kCapacity = 0x2000u;
        struct Case
        {
            int32_t state, pos, space, fill;
            int32_t want, rest, posAfter, fillAfter;
            uint32_t dest; // offset in the IOP ring
        };
        const Case cases[]{
            {0, 0x1400, 0x900, 0x1f00, 0, 0x900, 0x1400, 0x1f00, 0},
            {3, 0x1400, 0x900, 0x1f00, 0, 0x900, 0x1400, 0x1f00, 0},
            {1, 0x1400, 0x900, 0x1f00, 0x800, 0x100, 0x1c00, 0x700, 0x1400},
            {1, 0x1400, 0x3ff, 0x1f00, 0, 0x3ff, 0x1400, 0x1f00, 0},   // less than a block pending
            {1, 0x1e00, 0x900, 0x1f00, 0, 0x900, 0x1e00, 0x1f00, 0},   // less than a block free
            {1, 0x1400, -0x500, 0x1f00, 0, -0x500, 0x1400, 0x1f00, 0}, // negative: rounded toward zero
            {2, 0x1400, 0x900, 0x400, 0x800, 0x100, 0x1c00, 0xc00, 0x400},
            {5, 0x1400, 0x900, 0x400, 0x800, 0x100, 0x1c00, 0xc00, 0x800}, // the words as the frame has them
            {-1, 0x1400, 0x900, 0x400, 0x800, 0x100, 0x1c00, 0xc00, 0x800},
        };
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            seedRpc193();
            for (uint32_t i = 0; i < kSize; ++i)
                mem(kRing)[i] = static_cast<uint8_t>(i * 7u + (i >> 8u) + 1u);
            std::vector<uint8_t> blank(kCapacity, 0u);
            GA2T_CHECK(world.runtime.writeIopMemory(kIop, blank.data(), kCapacity));
            std::memset(mem(kObj193), 0, 0x60u);
            put32(kObj193, static_cast<uint32_t>(c.state));
            putHalf193(kObj193 + 4u, 7u);
            putHalf193(kObj193 + 6u, 0x5555u);
            put32(kObj193 + 0x34u, kRing);
            put32(kObj193 + 0x38u, 0x200u);
            put32(kObj193 + 0x3cu, static_cast<uint32_t>(c.space));
            put32(kObj193 + 0x40u, kSize);
            put32(kObj193 + 0x48u, kIop);
            put32(kObj193 + 0x4cu, kCapacity);
            put32(kObj193 + 0x50u, static_cast<uint32_t>(c.fill));
            put32(kObj193 + 0x58u, static_cast<uint32_t>(c.pos));
            put32(kSp - 0x30u, kIop + 0x800u);
            put32(kSp - 0x2cu, 0x800u);
            put32(kSp - 0x28u, 0u);
            put32(kSp - 0x24u, 0u);
            int32_t result = 0x7777;
            const Body body = [&](R5900Context &ctx, PS2Runtime &rt) {
                result = static_cast<int32_t>(enter<&C05069>(kAddr_C05069, ctx, rt,
                                                             {kObj193, 0xa1u, 0xa2u, 0xa3u, 0xa4u, 0xa5u, 0xa6u, 0xa7u}));
            };
            const std::vector<Sent193> sent =
                serve193(world, body, c.state == 2 ? std::vector<uint32_t>{0x5f041000u} : std::vector<uint32_t>{});
            if (c.state == 2)
            {
                GA2T_CHECK(sent.size() == 1u && function193(0) == 0x8100u);
                GA2T_CHECK(!sent.empty() && sent[0] == (Sent193{7u, 0xa3u, 0xa4u, 0xa5u, 0xa6u, 0xa7u}));
            }
            GA2T_CHECK(result == c.want);
            GA2T_CHECK(static_cast<int32_t>(get32(kObj193 + 0x3cu)) == c.rest);
            GA2T_CHECK(static_cast<int32_t>(get32(kObj193 + 0x58u)) == c.posAfter);
            GA2T_CHECK(static_cast<int32_t>(get32(kObj193 + 0x50u)) == c.fillAfter);
            // the sent bytes: from offset (end - space + size) % size of the EE ring, wrapping at its end
            std::vector<uint8_t> want(kCapacity, 0u), got(kCapacity, 0u);
            for (int32_t i = 0; i < c.want; ++i)
                want[c.dest + i] = mem(kRing)[(0x900u + static_cast<uint32_t>(i)) % kSize];
            GA2T_CHECK(world.runtime.readIopMemory(kIop, got.data(), kCapacity));
            GA2T_CHECK(got == want);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193RingSend);

    int runW193VoiceAddress()
    {
        const int before = counters().failures;
        constexpr uint32_t kObj193 = 0x00630000u;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        seedRpc193();
        putHalf193(kObj193 + 4u, 0x8007u);
        int32_t result = 0;
        const Body body = [&](R5900Context &ctx, PS2Runtime &rt) {
            result = static_cast<int32_t>(enter<&C05075>(kAddr_C05075, ctx, rt,
                                                         {kObj193, 0x123456u, 0xa2u, 0xa3u, 0xa4u, 0xa5u, 0xa6u, 0xa7u}));
        };
        const std::vector<Sent193> sent = serve193(world, body, {11u, 22u}, [&](size_t n) {
            if (n == 0u)
                putHalf193(kObj193 + 4u, 3u); // read again for the second call
        });
        GA2T_CHECK(result == 22);
        GA2T_CHECK(sent.size() == 2u && function193(0) == 0x8010u && function193(1) == 0x8010u);
        if (sent.size() == 2u)
        {
            GA2T_CHECK(sent[0] == (Sent193{0x8f87u, 0x123456u, 0xa4u, 0xa5u, 0xa6u, 0xa7u}));
            GA2T_CHECK(sent[1] == (Sent193{0x1083u, 0x123456u, 0xa4u, 0xa5u, 0xa6u, 0xa7u}));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193VoiceAddress);

#if !GA2_DISC_IS(EIGOU_1)
    int runW193VoiceSteer()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLui = 0x00820000u;
#else
        constexpr uint32_t kLui = 0x00540000u;
#endif
        constexpr uint32_t kBuf = kData_Buf_SdRemote_t185;
        constexpr uint32_t kDown = 0x802du, kUp = 0xa02du, kKeep = 0x55555555u;
        struct Call
        {
            uint32_t function, entry, value, t0;
        };
        struct Case
        {
            std::vector<uint32_t> replies;
            std::vector<Call> calls;
            uint32_t a[2], b[2], movedA[2], movedB[2];
        };
        const Case cases[]{
            // below the first, above the second; then equal to the first, below the second
            {{0x1e00u, 0x4400u, 1u, 2u, 0x2000u, 0x3000u, 3u},
             {{0x8020u, 0x1180u, kLui, kLui}, {0x8020u, 0x1280u, kBuf, 0x40u}, {0x8010u, 0x980u, kDown, 0u},
              {0x8010u, 0xa80u, kUp, 0x40u}, {0x8020u, 0x1181u, kBuf, 0x40u}, {0x8020u, 0x1281u, kBuf, 0x40u},
              {0x8010u, 0xa81u, kDown, 0u}},
             {0xf00u, 0x1000u}, {0x2200u, 0x1800u}, {1u, kKeep}, {1u, 1u}},
            // above the first, equal to the second; then equal to both
            {{0x3000u, 0x4000u, 1u, 0x2000u, 0x4000u},
             {{0x8020u, 0x1180u, kLui, kLui}, {0x8020u, 0x1280u, kBuf, 0x40u}, {0x8010u, 0x980u, kUp, 1u},
              {0x8020u, 0x1181u, kBuf, 0x40u}, {0x8020u, 0x1281u, kBuf, 0x40u}},
             {0x1800u, 0x1000u}, {0x2000u, 0x2000u}, {1u, kKeep}, {kKeep, kKeep}},
            // equal to both; then negative answers, compared as unsigned
            {{0x2000u, 0x4000u, 0xfffffffeu, 0xfffffffcu, 1u, 2u},
             {{0x8020u, 0x1180u, kLui, kLui}, {0x8020u, 0x1280u, kBuf, 0x40u}, {0x8020u, 0x1181u, kDown, 0u},
              {0x8020u, 0x1281u, kBuf, 0x40u}, {0x8010u, 0x981u, kUp, 1u}, {0x8010u, 0xa81u, kUp, 0x40u}},
             {0x1000u, 0xffffffffu}, {0x2000u, 0xfffffffeu}, {kKeep, 1u}, {kKeep, 1u}},
        };
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            seedRpc193();
            for (uint32_t i = 0; i < 2u; ++i)
            {
                put32(kData_Arr_VoiceMovedA_t193 + 4u * i, kKeep);
                put32(kData_Arr_VoiceMovedB_t193 + 4u * i, kKeep);
            }
            int32_t result = 0x7777;
            const Body body = [&](R5900Context &ctx, PS2Runtime &rt) {
                result = static_cast<int32_t>(enter<&C07269>(kAddr_C07269, ctx, rt,
                                                             {0xa0u, 0x1000u, 0x2000u, 0xa3u, 0xa4u, 0xa5u, 0xa6u, 0xa7u}));
            };
            const std::vector<Sent193> sent = serve193(world, body, c.replies);
            GA2T_CHECK(result == 0);
            GA2T_CHECK(sent.size() == c.calls.size());
            for (size_t i = 0; i < sent.size() && i < c.calls.size(); ++i)
            {
                const Call &call = c.calls[i];
                GA2T_CHECK(function193(i) == call.function);
                const Sent193 expected = i == 0 ? Sent193{call.entry, call.value, call.t0, 0xa5u, 0xa6u, 0xa7u}
                                                : Sent193{call.entry, call.value, call.t0, kBuf, 0x10u, 0u};
                GA2T_CHECK(sent[i] == expected);
            }
            GA2T_CHECK(get32(kData_Arr_VoiceTarget_t193) == 0x1000u && get32(kData_Arr_VoiceTarget_t193 + 4u) == 0x2000u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                GA2T_CHECK(get32(kData_Arr_VoiceAddrA_t193 + 4u * i) == c.a[i]);
                GA2T_CHECK(get32(kData_Arr_VoiceAddrB_t193 + 4u * i) == c.b[i]);
                GA2T_CHECK(get32(kData_Arr_VoiceMovedA_t193 + 4u * i) == c.movedA[i]);
                GA2T_CHECK(get32(kData_Arr_VoiceMovedB_t193 + 4u * i) == c.movedB[i]);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193VoiceSteer);
#endif
}
GA2_END_DISC_NS

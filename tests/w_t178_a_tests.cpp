// t178: art-free tests of the packet helpers, the fog colour, the keyed group update, the two feeds and the SIF DMA. The
// callees run for real; expected values are derived from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t178.h"
#include "w_fp_support.h"
#include "w_t178_support.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using namespace ::t115test;
        using t178::kBlk80;
        using t178::kBuf;
        using t178::packetBase;
        using t178::packetState;

        struct CtxKeep178
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~CtxKeep178() { ::ga2::g_env.ctx = old; }
        };
    }

    int runW178PacketHelpers()
    {
        const int before = counters().failures;
        CtxKeep178 keep;
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            // C04977: the stored word becomes the base
            packetState();
            put32(kData_Ptr_PacketBase_C04977, 0x00c01230u);
            env.prepare();
            (void)invoke<&Axl_SetStoredPacketBase_C04977>(env, guest, kAddr_Axl_SetStoredPacketBase_C04977);
            GA2T_CHECK(packetBase() == 0x00c01230u);
            GA2T_CHECK(!guest || env.preserved());

            // C04548: submitted once, then skipped
            packetState();
            const uint32_t cache = kData_Obj_Cache_C04548 + 0xcu;
            put32(cache, kData_Data_Packet_C04548 + 0x10u);
            env.prepare();
            GA2T_CHECK(invoke<&Axl_SubmitFixedPacketOnce_C04548>(env, guest, kAddr_Axl_SubmitFixedPacketOnce_C04548) == 1u);
            GA2T_CHECK(get32(cache) == kData_Data_Packet_C04548 && packetBase() == kBuf + 0x10u);
            GA2T_CHECK(::ga2::load<uint64_t>(kBuf) ==
                       ((static_cast<uint64_t>(kData_Data_Packet_C04548) << 32) | 0x50000000u));
            GA2T_CHECK(::ga2::load<uint64_t>(kBuf + 8u) == 0x1100000011000000ull);
            GA2T_CHECK(!guest || env.preserved());
            packetState();
            env.prepare();
            GA2T_CHECK(invoke<&Axl_SubmitFixedPacketOnce_C04548>(env, guest, kAddr_Axl_SubmitFixedPacketOnce_C04548) == 1u);
            GA2T_CHECK(packetBase() == kBuf && ::ga2::load<uint64_t>(kBuf) == 0u);

            // C04550: the mode gate, then the comparison of two words
            const uint32_t sp = kStack - 0x30u;
            for (const uint32_t mode : {0u, 2u, 1u})
                for (const int differ : {0, 1, 2})
                {
                    packetState();
                    put32(kData_Word_Mode_C04550, mode);
                    put32(sp + 4u, 0x11223344u);
                    put32(sp + 8u, 0x55667788u);
                    put32(sp + 0xcu, 0x99aabbccu);
                    put32(kData_QueueHeader_7fbac0, 1u);
                    std::memset(mem(kData_QueueHeader_7fbac0 + 0x10u), 0, 0x10u);
                    // the queue's pair is the first two words of its payload
                    put32(kData_AxlBss - 0x20u, differ == 1 ? 11u : 10u);
                    put32(kData_AxlBss - 0x1cu, differ == 2 ? 0x11223345u : 0x11223344u);
                    put32(kData_QueueFlag_7fb7c8, 5u);
                    env.prepare();
                    const uint64_t got = invoke<&Axl_QueueTenOnce_C04550>(env, guest, kAddr_Axl_QueueTenOnce_C04550);
                    GA2T_CHECK(static_cast<int32_t>(got) == (mode == 1u ? 1 : -1));
                    const bool queued = mode == 1u && differ != 0;
                    GA2T_CHECK((packetBase() != kBuf) == queued);
                    GA2T_CHECK(get32(kData_QueueFlag_7fb7c8) == (queued ? 0u : 5u));
                    if (queued)
                    {
                        const uint32_t payload = kData_QueueHeader_7fbac0 + 0x10u;
                        GA2T_CHECK(get32(payload) == 10u && get32(payload + 4u) == 0x11223344u &&
                                   get32(payload + 8u) == 0x55667788u && get32(payload + 0xcu) == 0x99aabbccu);
                        GA2T_CHECK(std::memcmp(mem(kBuf), mem(kData_QueueHeader_7fbac0), 0x20u) == 0);
                    }
                    GA2T_CHECK(!guest || env.preserved());
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                }

            // C04637: the low bytes of the three colours
            packetState();
            env.prepare();
            GA2T_CHECK(invoke<&Gs_SetFogColour_C04637>(env, guest, kAddr_Gs_SetFogColour_C04637, 0xaabbcc12u, 0x11223384u,
                                                       0xffffff56u) == 1u);
            GA2T_CHECK(::ga2::load<uint64_t>(kBuf + 0x20u) == 0x568412ull && ::ga2::load<uint64_t>(kBuf + 0x28u) == 0x3dull);
            GA2T_CHECK(!guest || env.preserved());

            // C04935: the row picks a word of the copied table, or of the stale frame behind it
            const uint32_t sp935 = kStack - 0x60u;
            for (uint32_t i = 0; i < 7u; ++i)
                put64(kData_Tbl_Packets_C04935 + i * 8u,
                      (static_cast<uint64_t>(0x00300000u + i * 0x200u + 0x100u) << 32) | (0x00300000u + i * 0x200u));
            put32(kData_Tbl_Packets_C04935 + 4u * 5u, 0u); // row 5: no packet
            struct Row
            {
                uint32_t row, current, packet; // packet 0: nothing happens
            };
            const Row rows[]{{0u, 1u, 0x00300000u},  {1u, 1u, 0x00300100u}, {13u, 1u, 0x00300d00u},
                             {5u, 1u, 0u},           {2u, 0x00300200u, 0u}, {14u, 1u, 0x00345670u},
                             {16u, 1u, guest ? 0x10u : 0u}};
            for (const Row &r : rows)
            {
                if (r.row == 16u && !guest)
                    continue; // the saved s0 of a C++ call is whatever the context holds
                packetState();
                put32(sp935 + 0x38u, 0x00345670u);
                put32(kData_Obj_Sel_C04935 + 8u, r.row);
                put32(kData_Obj_Sel_C04935 + 0xcu, r.current);
                put32(kData_Word_7fb7c8, 7u);
                put32(kData_AxlBss - 0x20u, 8u);
                put32(kData_AxlBss - 0x1cu, 9u);
                put32(kData_Word_Flags_C04935, 0xfffffffdu);
                env.prepare();
                GA2T_CHECK(invoke<&Axl_SelectRowPacket_C04935>(env, guest, kAddr_Axl_SelectRowPacket_C04935) == 1u);
                const bool sent = r.packet != 0u;
                GA2T_CHECK(get32(kData_Obj_Sel_C04935 + 0xcu) == (sent ? r.packet : r.current));
                GA2T_CHECK(packetBase() == (sent ? kBuf + 0x10u : kBuf));
                GA2T_CHECK(!sent || ::ga2::load<uint32_t>(kBuf + 4u) == r.packet);
                GA2T_CHECK(get32(kData_Word_7fb7c8) == (sent ? 0u : 7u));
                GA2T_CHECK(get32(kData_AxlBss - 0x20u) == (sent ? 0u : 8u));
                GA2T_CHECK(get32(kData_AxlBss - 0x1cu) == (sent ? 0xffffffffu : 9u));
#if GA2_FAMILY_IS(A)
                constexpr uint32_t kCleared = 0xfffffff9u;
#else
                constexpr uint32_t kCleared = 0xffffffe9u;
#endif
                GA2T_CHECK(get32(kData_Word_Flags_C04935) == (sent ? kCleared : 0xfffffffdu));
                for (uint32_t i = 0; i < 7u; ++i)
                    GA2T_CHECK(get64(sp935 + i * 8u) == get64(kData_Tbl_Packets_C04935 + i * 8u));
                GA2T_CHECK(!guest || env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        }
        // C04977 without a buffer: the assertion of Axl_SetPacketBase, then the store
        installArena();
        set(installContext(), 29u, kStack);
        {
            fp::Machine machine;
            packetState();
            put32(kBlk80 + 4u, 0u);
            put32(kData_Ptr_PacketBase_C04977, 0x00c04560u);
            Axl_SetStoredPacketBase_C04977();
            machine.finish();
            GA2T_CHECK(packetBase() == 0x00c04560u);
            GA2T_CHECK(machine.out == fp::packetAssertText());
            GA2T_CHECK(machine.breaks == std::vector<uint32_t>{kAddr_Axl_SetPacketBase + 0x50u});
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW178PacketHelpers);

    int runW178KeyedGroups()
    {
        const int before = counters().failures;
        CtxKeep178 keep;
        constexpr uint32_t kSelf = 0x00900000u, kSource = 0x00900100u, kTable = 0x00910000u, kSlots = 0x00920000u;
        constexpr uint32_t kGen = 0x00921000u, kObject = 0x00922000u, kTrees = 0x00923000u, kHeaders = 0x00924000u;
        constexpr uint32_t kBlock = 0x00a00000u;
        for (const bool guest : {true, false})
        {
            // the lazily created table: allocated, initialised, stored; it has no key yet
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                seedHeap(kData_Heap_C00077, kBlock, 0x40000u);
                put32(kData_Ptr_Handles_C00094, 0u);
                put32(kSelf + 0x30u, 0x00050001u);
                put32(kSource, 1u);
                env.prepare();
                (void)invoke<&Common_UpdateKeyedObjectGroups_C00094>(env, guest, kAddr_Common_UpdateKeyedObjectGroups_C00094,
                                                                     gptr<void>(kSelf), gptr<const uint32_t>(kSource));
                const uint32_t table = get32(kData_Ptr_Handles_C00094);
                GA2T_CHECK(table >= kBlock && table < kBlock + 0x40000u);
                GA2T_CHECK(get32(table + 0x1030u) == 0x3f800000u && get32(table + 0x142cu) == 0x3f800000u);
                GA2T_CHECK(!guest || env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
            // an existing table: miss (wrong generation, past the end, key 0, empty slot) and hit
            for (const uint32_t key : {0x00070001u, 0x00060001u, 0x00070004u, 0u, 0x00080002u, 0x00070003u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                seedHeap(kData_Heap_C00077, kBlock, 0x40000u);
                std::memset(mem(kTable), 0, 0x1500u);
                std::memset(mem(kHeaders), 0, 0x100u);
                put32(kData_Ptr_Handles_C00094, kTable);
                put32(kTable + 4u, kSlots);
                put32(kTable + 8u, kSlots + 16u); // four slots
                put32(kTable + 0x14u, kGen);
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    put32(kSlots + 4u * i, i == 2u ? 0u : kObject);
                    put32(kGen + 4u * i, i == 2u ? 8u : 7u);
                }
                // two sets of the list at table +0x143c: bit 0 stays (both set), bit 1 is inserted
                put32(kTable + 0x143cu + 4u, kTrees);
                put32(kTable + 0x143cu + 8u, kTrees + 32u);
                for (uint32_t t = 0; t < 2u; ++t)
                {
                    const uint32_t header = kHeaders + 0x40u * t;
                    put32(kTrees + 16u * t + 4u, header);
                    put32(header + 8u, header);
                    put32(header + 0xcu, header);
                }
                std::memset(mem(kObject), 0, 0x80u);
                put32(kObject + 0x40u, 1u);
                put32(kObject + 0x44u, 0x44u);
                put32(kSource, 3u);
                put32(kSource + 4u, 0x88u);
                put32(kSelf + 0x30u, key);
                env.prepare();
                (void)invoke<&Common_UpdateKeyedObjectGroups_C00094>(env, guest, kAddr_Common_UpdateKeyedObjectGroups_C00094,
                                                                     gptr<void>(kSelf), gptr<const uint32_t>(kSource));
                const bool hit = key == 0x00070001u || key == 0x00070003u;
                GA2T_CHECK(get32(kObject + 0x40u) == (hit ? 3u : 1u));
                GA2T_CHECK(get32(kObject + 0x44u) == (hit ? 0x88u : 0x44u));
                const uint32_t node0 = get32(kHeaders + 4u), node1 = get32(kHeaders + 0x44u);
                GA2T_CHECK(node0 == 0u); // the bit was already set: nothing inserted
                GA2T_CHECK((node1 != 0u) == hit);
                GA2T_CHECK(!hit || get32(node1 + 0x10u) == key);
                GA2T_CHECK(!guest || env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW178KeyedGroups);

    int runW178Feeds()
    {
        const int before = counters().failures;
        CtxKeep178 keep;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOff = 4u;
#else
        constexpr uint32_t kOff = 0u;
#endif
        for (const bool guest : {true, false})
        {
            // C05035: the signed limit on the whole register
            const int64_t sizes[]{0x20fe740, 0x20fe741, -1, 0x100000001ll, -0x100000000ll + 0x1234, 0x40};
            for (const int64_t size : sizes)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                for (uint32_t o = 0x60u; o < 0x80u; o += 4u)
                    put32(kData_Obj_Feed_C05035 + o, 0x5a5a5a5au);
                put32(kData_Word_IpuFeedSema_t161, 0u);
                env.prepare();
                const uint64_t got =
                    invoke<&Common_StartIpuFeed_C05035>(env, guest, kAddr_Common_StartIpuFeed_C05035, 0x00812340u, size);
                const bool taken = size <= 0x20fe740;
                GA2T_CHECK(got == (taken ? 1u : 0u));
                GA2T_CHECK(get32(kData_Obj_Feed_C05035 + 0x68u + kOff) == (taken ? 0x00812340u : 0x5a5a5a5au));
                GA2T_CHECK(get32(kData_Obj_Feed_C05035 + 0x6cu + kOff) ==
                           (taken ? static_cast<uint32_t>(size) : 0x5a5a5a5au));
                GA2T_CHECK(get32(kData_Obj_Feed_C05035 + 0x70u + kOff) ==
                           (taken ? static_cast<uint32_t>(size) : 0x5a5a5a5au));
                GA2T_CHECK(get32(kData_Obj_Feed_C05035 + 0x74u + kOff) == (taken ? 0u : 0x5a5a5a5au));
                GA2T_CHECK(!guest || env.preserved());
            }
            // C05050: a wrapping source into a ring of two parts
            constexpr uint32_t kSelf = 0x00900000u, kSegment = 0x00900100u, kBase = 0x00910000u, kSize = 0x100u;
            constexpr uint32_t kData = 0x00920000u, kRing = 0x200u;
            struct Case
            {
                uint32_t read, limit, writeAt, used; // self +8, self +0xc, ring +0x38, ring +0x3c
            };
            const Case cases[]{
                {0x20u, 0x84u, 0x10u, 0u},    // inside the source: one part
                {0xdcu, 0x84u, 0x10u, 0u},    // 0x20 to the end, the rest from the base
                {0xfcu, 0x44u, 0x10u, 0u},    // from == end: wraps to the base
                {0x10cu, 0x44u, 0x10u, 0u},   // past the end
                {0x20u, 0x84u, 0x1e0u, 0u},   // the ring's first part is short: split
                {0xdcu, 0x84u, 0x1f0u, 0u},   // both splits
                {0x20u, 0x84u, 0x10u, 0x1c0u}, // no room: nothing
                {0x20u, 4u, 0x10u, 0u},       // nothing to copy
            };
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                const uint32_t ring = kData_Obj_Ring_C05050;
                std::memset(mem(ring), 0, 0x50u);
                put32(ring, 1u);
                put32(ring + 0x34u, kData);
                put32(ring + 0x38u, c.writeAt);
                put32(ring + 0x3cu, c.used);
                put32(ring + 0x40u, kRing);
                put32(ring + 0x44u, 0x1000u);
                put32(kSelf + 8u, c.read);
                put32(kSelf + 0xcu, c.limit);
                put32(kSegment, kBase);
                put32(kSegment + 0xcu, kSize);
                for (uint32_t i = 0; i < 0x200u; ++i)
                    mem(kBase)[i] = static_cast<uint8_t>(i * 7u + 3u);
                std::memset(mem(kData), 0, kRing + 0x40u);
                // the source is addressed relative to guest address 0 as the listing does: from = self +8, + 4
                uint32_t from = kBase + c.read + 4u;
                put32(kSelf + 8u, kBase + c.read);
                if (from >= kBase + kSize)
                    from -= kSize;
                const uint32_t limit = c.limit - 4u;
                const uint32_t first = std::min(kBase + kSize - from, limit);
                std::vector<uint8_t> bytes(mem(from), mem(from) + first);
                bytes.insert(bytes.end(), mem(kBase), mem(kBase) + (limit - first));
                const uint32_t free1 = std::min(kRing - c.writeAt, kRing - c.used);
                const uint32_t free2 = (kRing - c.used) - free1;
                const bool fits = bytes.size() <= free1 + free2;
                const uint32_t count = fits ? static_cast<uint32_t>(bytes.size()) : 0u;
                std::vector<uint8_t> expected(kRing + 0x40u, 0u);
                for (uint32_t i = 0; i < count; ++i)
                    expected[i < free1 ? c.writeAt + i : i - free1] = bytes[i];
                env.prepare();
                const uint64_t got = invoke<&Common_FeedRingFromSegment_C05050>(
                    env, guest, kAddr_Common_FeedRingFromSegment_C05050, uint64_t{0x123u}, gptr<void>(kSelf),
                    gptr<const void>(kSegment));
                GA2T_CHECK(got == (count > 0u ? 1u : 0u));
                GA2T_CHECK(std::vector<uint8_t>(mem(kData), mem(kData) + expected.size()) == expected);
                GA2T_CHECK(get32(ring + 0x38u) == (c.writeAt + count) % kRing);
                GA2T_CHECK(get32(ring + 0x3cu) == c.used + count && get32(ring + 0x44u) == 0x1000u + count);
                GA2T_CHECK(!guest || env.preserved());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW178Feeds);

    int runW178SoundDma()
    {
        const int before = counters().failures;
        CtxKeep178 keep;
        constexpr uint32_t kSrc = 0x00900000u, kDest = 0x00040000u; // dest: an IOP address
        struct Case
        {
            uint64_t size, wait;
            uint32_t busy;
            bool fail;
            int32_t result;
            const char *printed;
        };
        const Case cases[]{
            {0x40u, 0u, 0u, false, 0, ""},
            {0x40u, 1u, 0u, false, 0, ""},
            {0x30u, 1u, 1u, false, 0, ""},
            {0x40u, 2u, 0u, false, -1, "P|M1|M2|"},
            {0x40u, 0x100000000ull, 0u, false, -1, "P|M1|M2|"},
            {0x100000u, 0u, 0u, false, -1, "P|S=1048576|"},
            {0x100000010ull, 1u, 0u, false, -1, "P|S=16|"},
            {0xfffffu, 0u, 0u, false, 0, ""},
            {0x40u, 1u, 0u, true, -1, "P|F|"},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                t178::Diagnostics diagnostics(env.scope.runtime);
                t178::putText(kData_Str_Prefix_C04256, "P|");
                t178::putText(kData_Str_Mode1_C04256, "M1|");
                t178::putText(kData_Str_Mode2_C04256, "M2|");
                t178::putText(kData_Str_Size_C04256, "S=%d|");
                t178::putText(kData_Str_Fail_C04256, "F|");
                for (uint32_t i = 0; i < 0x80u; ++i)
                    mem(kSrc)[i] = static_cast<uint8_t>(i + 1u);
                std::vector<uint8_t> sent(0x80u, 0u);
                GA2T_CHECK(env.scope.runtime.writeIopMemory(kDest, sent.data(), sent.size()));
                put32(kData_Word_DmaBusy_C04256, c.busy);
                put32(kData_Word_DmaId_C04256, 0x77u);
                put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
                put32(kData_Byte_SoundLockCount_t165, 0u);
                env.prepare();
                const uint64_t got = invoke<&Common_SoundTransferDataToIOP_C04256>(
                    env, guest, kAddr_Common_SoundTransferDataToIOP_C04256, kSrc,
                    c.fail ? 0x7fff0000u : kDest, c.size, c.wait); // not an IOP address: no transfer id
                GA2T_CHECK(static_cast<int32_t>(got) == c.result);
                GA2T_CHECK(t178::printed() == c.printed);
                GA2T_CHECK(env.scope.runtime.readIopMemory(kDest, sent.data(), sent.size()));
                const uint32_t frame = kStack - 0x60u;
                if (c.result == 0)
                {
                    const size_t copied = c.size < 0x80u ? static_cast<size_t>(c.size) : 0x80u;
                    GA2T_CHECK(std::memcmp(sent.data(), mem(kSrc), copied) == 0);
                    GA2T_CHECK(copied == 0x80u || sent[copied] == 0u);
                    GA2T_CHECK(get32(frame) == kSrc && get32(frame + 4u) == kDest &&
                               get32(frame + 8u) == static_cast<uint32_t>(c.size) && get32(frame + 0xcu) == 0u);
                    GA2T_CHECK(get32(kData_Word_DmaBusy_C04256) == 1u);
                    GA2T_CHECK(get32(kData_Word_DmaId_C04256) != 0u && get32(kData_Word_DmaId_C04256) != 0x77u);
                }
                else
                {
                    GA2T_CHECK(sent[0] == 0u);
                    GA2T_CHECK(get32(kData_Word_DmaBusy_C04256) == 0u);
                    GA2T_CHECK(get32(kData_Word_DmaId_C04256) == (c.fail ? 0u : 0x77u));
                }
                if (guest)
                {
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(get64(frame + 0x50u) == kReturn);
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW178SoundDma);
}
GA2_END_DISC_NS

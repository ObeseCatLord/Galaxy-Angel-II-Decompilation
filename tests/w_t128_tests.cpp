// t128: art-free tests of the vtable slot 1 destructors of three CReferManager instances (C06144, C06146, C06318) and of the command
// list replay C03495. The callees of both are natives (tree walks, heap releases, slot effects): each case is compared with the
// straight-line call sequence the listing gives, run on an identical machine state (memory images are compared), and the result, the
// frame the native builds and the words it writes are checked directly.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t128.h"
#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t128_support.h"

#include <array>
#include <cstring>
#include <map>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x10000u;
        std::vector<uint8_t> bytes(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }
        std::vector<uint8_t> heapImage()
        {
            std::vector<uint8_t> image = bytes(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = bytes(kPool, kPoolSize + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        }
        uint32_t alloc(uint32_t size)
        {
            return C00022(gptr<void>(kData_Heap_Default), size, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
        }

        // the addresses of the data objects against the lui / addiu pairs of each disc's listing (heap, file 2d9ed0, file 2dee68)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kListedHeap = 0x2B0000u + 0x6420u, kListedFileA = 0x2E0000u - 0x6130u, kListedFileB = 0x2E0000u - 0x1198u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kListedHeap = 0x2D0000u + 0x2920u, kListedFileA = 0x2F0000u + 0x66E0u, kListedFileB = 0x300000u - 0x4428u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kListedHeap = 0x2B0000u + 0x7F20u, kListedFileA = 0x2E0000u - 0x45B0u, kListedFileB = 0x2E0000u + 0xB08u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kListedHeap = 0x2E0000u + 0x9A0u, kListedFileA = 0x300000u + 0x4960u, kListedFileB = 0x310000u - 0x6020u;
#else
        constexpr uint32_t kListedHeap = 0x2D0000u + 0x39A0u, kListedFileA = 0x2F0000u + 0x77E0u, kListedFileB = 0x300000u - 0x3018u;
#endif

        struct Shape
        {
            std::vector<int> keys;
            bool countZero;
        };

        // An ordered tree of 0x60 byte nodes (parent +4, left +8, right +0xc, payload +0x58 = 0) under a header node; the manager's
        // words: +8 the header, +0xc the count; returns {self, header}.
        std::pair<uint32_t, uint32_t> buildManager(const Shape &shape)
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            const uint32_t self = alloc(0x40u);
            std::memset(mem(self), 0x33, 0x40);
            const uint32_t header = alloc(0x10u);
            std::map<int, uint32_t> node;
            std::map<uint32_t, int> keyOf;
            for (const int key : shape.keys)
            {
                const uint32_t address = alloc(0x60u);
                std::memset(mem(address), 0x44, 0x60);
                put32(address + 4u, 0u);
                put32(address + 8u, 0u);
                put32(address + 0xCu, 0u);
                put32(address + 0x58u, 0u);
                node[key] = address;
                keyOf[address] = key;
            }
            uint32_t root = 0;
            for (const int key : shape.keys)
            {
                if (root == 0u)
                {
                    root = node[key];
                    continue;
                }
                uint32_t at = root;
                for (;;)
                {
                    const uint32_t link = at + (key < keyOf[at] ? 8u : 0xCu);
                    if (get32(link) == 0u)
                    {
                        put32(link, node[key]);
                        put32(node[key] + 4u, at);
                        break;
                    }
                    at = get32(link);
                }
            }
            put32(header + 4u, root);
            put32(header + 8u, node.empty() ? header : node.begin()->second);
            put32(header + 0xCu, node.empty() ? header : node.rbegin()->second);
            if (root != 0u)
                put32(root + 4u, header);
            put32(self + 8u, header);
            put32(self + 0xCu, shape.countZero ? 0u : static_cast<uint32_t>(shape.keys.size()));
            return {self, header};
        }

        template <auto Fn, void (*Clear)(gptr<void>), void (*Release)(uint64_t, uint64_t)>
        int referCase(uint32_t entry, uint32_t file)
        {
            const int before = counters().failures;
            const Shape shapes[] = {{{}, false}, {{}, true}, {{5}, false}, {{5, 3, 8}, false}, {{5, 3, 8, 1, 4, 7, 9}, false},
                                    {{1, 2, 3, 4, 5, 6}, false}, {{50, 30, 70, 20, 40, 60, 80, 10, 25}, false}, {{5, 3, 8, 1, 4}, true}};
            const uint64_t flagValues[] = {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0x100000000ull, 0x100000001ull, 0xFFFFFFFFFFFFFFFFull};
            for (const bool guest : {true, false})
                for (const Shape &shape : shapes)
                    for (const uint64_t flags : flagValues)
                    {
                        std::vector<uint8_t> nativeHeap, nativeSelf, nativeHeader;
                        uint64_t result = 0;
                        uint32_t self = 0, header = 0;
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            const auto built = buildManager(shape);
                            self = built.first;
                            header = built.second;
                            result = invoke<Fn>(env, guest, entry, gptr<void>(self), flags);
                            nativeHeap = heapImage();
                            nativeSelf = bytes(self, 0x40u);
                            nativeHeader = bytes(header, 0x10u);
                            GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u) && get64(kStack - 0x18u) == pattern(17u) &&
                                       get64(kStack - 0x10u) == pattern(18u) && get64(kStack - 8u) == kReturn);
                            GA2T_CHECK(env.preserved() && entered(env, guest));
                        }
                        std::vector<uint8_t> oracleHeap, oracleSelf, oracleHeader;
                        uint64_t expected = 0;
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            const auto built = buildManager(shape);
                            GA2T_CHECK(built.first == self && built.second == header);
                            Clear(gptr<void>(self));
                            if (get32(self + 0xCu) != 0u)
                            {
                                Release(self + 4u, get32(get32(self + 8u) + 4u));
                                put32(self + 0xCu, 0u);
                                put32(get32(self + 8u) + 8u, get32(self + 8u));
                                put32(get32(self + 8u) + 4u, 0u);
                                put32(get32(self + 8u) + 0xCu, get32(self + 8u));
                            }
                            (void)C00024(gptr<void>(kListedHeap), gptr<void>(get32(self + 8u)), file, 0x86u);
                            expected = (flags & 1u) != 0u ? C00060(gptr<void>(self)) : 0u;
                            oracleHeap = heapImage();
                            oracleSelf = bytes(self, 0x40u);
                            oracleHeader = bytes(header, 0x10u);
                        }
                        GA2T_CHECK(result == expected);
                        GA2T_CHECK(nativeHeap == oracleHeap && nativeSelf == oracleSelf && nativeHeader == oracleHeader);
                    }
            return counters().failures - before;
        }
    }

    int runW128ReferManagerDelete()
    {
        EnvGuard guard;
        const int before = counters().failures;
        GA2T_CHECK(kData_Heap_2b6420_t128 == kListedHeap && kData_File_2d9ed0_t128 == kListedFileA && kData_File_2dee68_t128 == kListedFileB);
        GA2T_CHECK(kData_Heap_2b6420_t128 == kData_Heap_Default);
        (void)referCase<&CReferManager_CAxo_vfn_1_C06144, &Common_DestroyTreePayloads_C06147, &Common_ReleaseTreeNodes_C06157>(
            kAddr_CReferManager_CAxo_vfn_1_C06144, kListedFileA);
        (void)referCase<&CReferManager_CAmt_vfn_1_C06146, &Common_ClearTreeOfObjects_C06148, &Common_ReleaseTreeNodes_C06159>(
            kAddr_CReferManager_CAmt_vfn_1_C06146, kListedFileA);
        (void)referCase<&CReferManager_CIdxReadObj_vfn_1_C06318, &Common_ClearTreeOfObjects_C06322, &Common_ReleaseTreeNodes_C06333>(
            kAddr_CReferManager_CIdxReadObj_vfn_1_C06318, kListedFileB);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW128ReferManagerDelete);

    namespace
    {
        // ------------------------------------------------------------------------------------------------ C03495
        constexpr uint32_t kSelf = 0x00900000u, kWords = 0x00910000u, kRecords = 0x00920000u, kOld = 0x00930000u, kVt = 0x00931000u,
                           kSlotRecord = 0x00940000u, kEntryObjects = 0x00960000u, kList = 0x00970000u;
        constexpr uint32_t kKey = 0x00000077u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEventSize = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kEventSize = 0x100u;
#else
        constexpr uint32_t kEventSize = 0xf8u;
#endif
        constexpr uint32_t entryObject(unsigned i) { return kEntryObjects + 0x40u * i; }

        struct Command
        {
            int8_t index;
            int8_t selector;
            int16_t kind;
            uint32_t word4, word8, wordC;
        };

        // The machine of the t116 tests of C03487 / C03488 (vectors of entries and particle records, a known key, the heap) plus an
        // old object in slot 9 that C03489 releases (its query stub returns 0, so its destructor stub runs).
        void seed()
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            put32(kSelf + 0x190u, kWords);
            put32(kSelf + 0x194u, kWords + 12u);
            for (unsigned i = 0; i < 3u; ++i)
            {
                put32(kWords + 4u * i, entryObject(i));
                put32(entryObject(i) + 4u, 0x80000001u + 3u * i);
            }
            put32(kSelf + 0x1a0u, kRecords);
            put32(kSelf + 0x1a4u, kRecords + 0x200u);
            for (uint32_t o = 0; o < 0x200u; o += 4u)
                put32(kRecords + o, 0x01010101u * (o / 0x100u + 1u) + o);
            for (uint32_t r = 0; r < 2u; ++r)
            {
                put32(kRecords + 0x100u * r + 0xc0u, 2u + r);
                put32(kRecords + 0x100u * r + 0xd4u, 0x3f800000u);
            }
            put32(0x50u, kSlotRecord);
            put32(kSlotRecord + 8u, kKey);
            put32(kSelf + 0x4cu + 4u * 9u, kOld);
            put32(kOld + 0x18u, kVt);
            put16(kVt + 0x18u, 0x10u);
            put32(kVt + 0x1cu, stubAddress(0));
            put16(kVt + 8u, 0x20u);
            put32(kVt + 0xcu, stubAddress(1));
            stubs().results[0] = {0u};
        }
        void putList(const std::vector<Command> &commands, int32_t count)
        {
            put32(kList, static_cast<uint32_t>(count));
            for (size_t i = 0; i < commands.size(); ++i)
            {
                const uint32_t at = kList + 4u + 0x10u * static_cast<uint32_t>(i);
                *mem(at) = static_cast<uint8_t>(commands[i].index);
                *mem(at + 1u) = static_cast<uint8_t>(commands[i].selector);
                put16(at + 2u, static_cast<uint16_t>(commands[i].kind));
                put32(at + 4u, commands[i].word4);
                put32(at + 8u, commands[i].word8);
                put32(at + 0xCu, commands[i].wordC);
            }
        }
        std::vector<uint8_t> machineImage()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x1000u);
            for (auto range : {std::pair<uint32_t, uint32_t>{0u, 0x100u}, {kWords, 0x20u}, {kRecords, 0x200u}, {kSlotRecord, 0x20u}, {kPool, 0x2000u},
                               {kData_Heap_Default - 0x100u, 0x300u}, {kData_Ptr_C03487_Handles, 4u}, {kData_Ptr_C03487_Event, 4u}, {0x00950000u, 8u},
                               {kOld, 0x40u}})
                all.insert(all.end(), mem(range.first), mem(range.first) + range.second);
            return all;
        }
        float fl(uint32_t bits) { return floatOf(bits); }
        uint32_t record(unsigned i) { return kList + 4u + 0x10u * i; }
    }

    int runW128RunSlotEffectCommands()
    {
        EnvGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kX = 0x3fc00000u, kY = 0xc0100000u; // 1.5, -2.25
        constexpr uint32_t kKeyC = 0x80001234u;
        const std::vector<Command> lists[] = {
            {{3, 1, 200, kX, kY, kKeyC}},
            {{3, 1, 200, kX, kY, kKeyC}, {-1, 1, 200, kX, kY, kKeyC}, {5, 1, 0, kX, kY, kKeyC}, {7, 1, 100, kX, kY, kKeyC}, {8, 1, -1, kX, kY, kKeyC}},
            {{2, 0, 0, kKey, 0x11111111u, 0x22222222u}, {4, 0, 100, kKey, 0u, 0u}, {6, 0, 200, kKey, 1u, 2u}, {-2, 0, 0, kKey, 0u, 0u}},
            {{1, 0, 1, kKey, 9u, 9u}, {10, 1, 200, 0x40000000u, 0x3f800000u, 0x00000009u}, {0, 2, 101, kX, kY, 0x7fffffffu}, {15, 1, 2, kY, kX, 0xfffffff0u}},
            {{0, 1, 99, kX, kY, 5u}},
        };
        const int32_t counts[] = {1, 5, 4, 4, 1};
        for (const bool guest : {true, false})
            for (unsigned which = 0; which < 5u; ++which)
                for (const int variant : {0, 1, 2})
                {
                    // variant 1: count 0 (only the sweep of the finished slots), variant 2: a negative count
                    const int32_t count = variant == 0 ? counts[which] : variant == 1 ? 0 : -3;
                    if (variant != 0 && which > 0u)
                        continue;
                    const std::vector<Command> &commands = lists[which];
                    std::vector<uint8_t> nativeImage, oracleImage;
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        seed();
                        putList(commands, count);
                        (void)invoke<&Game_RunSlotEffectCommands_C03495>(env, guest, kAddr_Game_RunSlotEffectCommands_C03495, gptr<void>(kSelf),
                                                                       gptr<void>(kList));
                        nativeImage = machineImage();
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u) && get64(kStack - 0x28u) == pattern(17u) &&
                                   get64(kStack - 0x20u) == pattern(18u) && get64(kStack - 0x18u) == pattern(19u) && get64(kStack - 0x10u) == kReturn);
                        // C03489 ran first: the old object of slot 9 was queried (stub 0, a0 = object + 0x10, f12 = 0) and destroyed (stub 1, a1 = 3)
                        GA2T_CHECK(stubs().seen.size() >= 2u);
                        if (stubs().seen.size() >= 2u)
                        {
                            GA2T_CHECK(stubs().seen[0].stub == 0u && stubs().seen[0].a0 == kOld + 0x10u && stubs().seen[0].f12 == 0u);
                            GA2T_CHECK(stubs().seen[1].stub == 1u && stubs().seen[1].a0 == kOld + 0x20u && stubs().seen[1].a1 == 3u);
                        }
                        GA2T_CHECK(get32(kSelf + 0x4cu + 4u * 9u) == 0u);
                        if (variant == 0 && which == 0u)
                        {
                            // one TV effect in slot 3: the slot word is the new object, the record carries index, flag, kind, x, y, key
                            const uint32_t rec = kSelf + 0x80u + 0x10u * 3u;
                            GA2T_CHECK(get32(kSelf + 0x4cu + 12u) != 0u);
                            GA2T_CHECK(*mem(rec + 0xcu) == 3u && *mem(rec + 0xdu) == 1u && get16(rec + 0xeu) == 200u);
                            GA2T_CHECK(get32(rec + 0x10u) == kX && get32(rec + 0x14u) == kY && get32(rec + 0x18u) == kKeyC);
                        }
                        if (variant == 0 && which == 1u)
                        {
                            GA2T_CHECK(get32(kSelf + 0x4cu + 4u * 15u) == 0u); // index -1 (0xff..ff) is out of range: no slot changes
                            GA2T_CHECK(get32(kSelf + 0x4cu + 4u * 5u) != 0u && get32(kSelf + 0x4cu + 4u * 7u) != 0u);
                            GA2T_CHECK(get32(kSelf + 0x4cu + 4u * 8u) == 0u); // kind -1 creates nothing
                            const uint32_t rec5 = kSelf + 0x80u + 0x10u * 5u;
                            GA2T_CHECK(get16(rec5 + 0xeu) == 0u && get32(rec5 + 0x10u) == kX && get32(rec5 + 0x14u) == kY && get32(rec5 + 0x18u) == kKeyC);
                        }
                    }
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        seed();
                        putList(commands, count);
                        // the listing as straight calls
                        const gptr<void> self(kSelf);
                        Game_ReleaseFinishedSlots16_C03489(self);
                        if (static_cast<int32_t>(get32(kList)) > 0)
                        {
                            int32_t done = 0;
                            do
                            {
                                const uint32_t at = record(static_cast<unsigned>(done));
                                const uint64_t index = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int8_t>(*mem(at))));
                                const int64_t kind = static_cast<int64_t>(static_cast<int16_t>(get16(at + 2u)));
                                if (static_cast<int8_t>(*mem(at + 1u)) == 0)
                                    Game_CreateEventSlotEffect_C03487(self, index, kind, sx(get32(at + 4u)));
                                else
                                    Game_CreateSlotEffect_C03488(self, index, kind, get32(at + 0xCu), fl(get32(at + 4u)), fl(get32(at + 8u)));
                                ++done;
                            } while (done < static_cast<int32_t>(get32(kList)));
                        }
                        oracleImage = machineImage();
                    }
                    GA2T_CHECK(nativeImage == oracleImage);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW128RunSlotEffectCommands);
}
GA2_END_DISC_NS

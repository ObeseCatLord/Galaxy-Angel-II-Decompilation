// Art-free tests of the wave t86 natives (compiled once per disc): the slot object reset (C03925), the kind 9d node search
// (C01879), the word range walk (C02214, three discs), the gauge target step (C01215), the keyed slot lookup (C00922), the clump
// entry search (C04854), the page count per format (C04699), the tree vector singleton release (C01733), the string reader
// delete wrapper (C00272) and SOUND_GetMIHInfo (C04253, whose diagnostic output runs through the real formatter on the t80 test
// function table). Expected values are written out from the listings; the heap routines are compared with the listing's callee
// calls in the listing's order on the restored heap. The per-disc numbers are the listings' own.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_t74.h"
#include "ga2/data_addr_wave_t86.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> grab86(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        void put86(uint32_t a, const std::vector<uint8_t> &v) { std::memcpy(mem(a), v.data(), v.size()); }
        void restoreHeap86(const std::vector<uint8_t> &image)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), image.data(), 0x300);
            std::memcpy(mem(kBlock57), image.data() + 0x300, kBlockSize57 + 0x40u);
        }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        // ---------------------------------------------------------------------------------------------- C03925
        void testResetSlots()
        {
            installArena();
            const uint32_t self = 0x100000u, objects = 0x200000u, past = 0x210000u;
            std::memset(mem(objects), 0xA5, 0x10000);
            std::memset(mem(past), 0xA5, 0x1000);
            uint32_t slot[16];
            for (uint32_t i = 0; i < 16; ++i)
            {
                slot[i] = (i % 3 == 1) ? 0u : objects + i * 0x400u;
                W32(self + 0x18u + 4u * i, slot[i]);
            }
            W32(self + 0x58u, past); // the seventeenth word is not part of the table
            auto expected = grab86(objects, 0x10000);
            for (uint32_t i = 0; i < 16; ++i)
                if (slot[i] != 0u)
                {
                    const uint32_t o = slot[i] - objects;
                    std::memset(&expected[o + 0x128u], 0, 4);
                    const uint32_t one = 1u;
                    std::memcpy(&expected[o + 0x124u], &one, 4);
                }
            const auto tableBefore = grab86(self, 0x80);
            const auto pastBefore = grab86(past, 0x1000);
            Game_ResetSlotObjects_C03925(gptr<void>(self));
            GA2T_CHECK(grab86(objects, 0x10000) == expected);
            GA2T_CHECK(grab86(self, 0x80) == tableBefore);
            GA2T_CHECK(grab86(past, 0x1000) == pastBefore);
            // all slots empty: nothing is written
            for (uint32_t i = 0; i < 16; ++i)
                W32(self + 0x18u + 4u * i, 0u);
            const auto objectsBefore = grab86(objects, 0x10000);
            Game_ResetSlotObjects_C03925(gptr<void>(self));
            GA2T_CHECK(grab86(objects, 0x10000) == objectsBefore);
            // the next pointer is read after the stores: slot 0 is an object whose +0x124 is the cell of slot 1 and whose
            // +0x128 is the cell of slot 2 (+0x128 is stored first, then +0x124); slot 1 then reads 1 (an object at 1: its
            // +0x128 / +0x124 words are low memory) and slot 2 reads 0 (skipped although it held an object)
            std::memset(mem(0x100), 0xEE, 0x100);
            W32(self + 0x18u, self + 0x1Cu - 0x124u);
            W32(self + 0x1Cu, objects);
            W32(self + 0x20u, objects + 0x400u);
            for (uint32_t i = 3; i < 16; ++i)
                W32(self + 0x18u + 4u * i, 0u);
            const auto objectsAliasBefore = grab86(objects, 0x10000);
            Game_ResetSlotObjects_C03925(gptr<void>(self));
            GA2T_CHECK(R32(self + 0x1Cu) == 1u && R32(self + 0x20u) == 0u);
            GA2T_CHECK(R32(1u + 0x124u) == 1u && R32(1u + 0x128u) == 0u);
            GA2T_CHECK(grab86(objects, 0x10000) == objectsAliasBefore);
        }

        // ---------------------------------------------------------------------------------------------- C01879
        void testFindKind9D()
        {
            installArena();
            const uint32_t self = 0x100000u, n0 = 0x110000u, n1 = 0x110100u, n2 = 0x110200u, n3 = 0x110300u;
            auto reset = [&](uint32_t k0, uint32_t k1, uint32_t k2, uint32_t k3) {
                std::memset(mem(self), 0, 0x100);
                std::memset(mem(n0), 0, 0x400);
                W32(self + 0x10u, n0);
                W32(n0, n1); W32(n0 + 0x34u, k0);
                W32(n1, n2); W32(n1 + 0x34u, k1);
                W32(n2, n3); W32(n2 + 0x34u, k2);
                W32(n3, 0u); W32(n3 + 0x34u, k3);
            };
            reset(0x9D, 0, 0, 0x9D);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(self).addr == n0);
            reset(0x9C, 0x9D, 0, 0x9D);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(self).addr == n1);
            reset(0x9E, 0x8000009Du, 0x9D, 0);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(self).addr == n2);
            reset(1, 2, 3, 0x9D);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(self).addr == n3);
            reset(1, 0xFFFFFF9Du, 0x1009D, 0x9C);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(self).addr == 0u);
            // the node argument is a whole register: nonzero upper bits do not make it 0, the low word is the address
            reset(1, 2, 0x9D, 4);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(UINT64_C(0x100000000) | self).addr == n2);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(UINT64_C(0xFFFFFFFF00000000) | self).addr == n2);
            // low word 0 with upper bits set reads the pointer at address 0x10
            W32(0x10u, n0);
            W32(n0 + 0x34u, 0x9D);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(UINT64_C(0x100000000)).addr == n0);
            W32(0x10u, 0u);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(UINT64_C(0x100000000)).addr == 0u);
            // 0, and a node without a chain
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(0u).addr == 0u);
            W32(self + 0x10u, 0u);
            GA2T_CHECK(Game_FindLinkedNodeOfKind9D_C01879(self).addr == 0u);
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // ---------------------------------------------------------------------------------------------- C02214
        void testWalkRange()
        {
            installArena();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMember = 0x3C0u;
#else
            constexpr uint32_t kMember = 0x390u;
#endif
            const uint32_t self = 0x100000u;
            struct Case
            {
                uint32_t first, last;
            };
            const Case cases[]{{0x1000u, 0x1000u}, {0x1000u, 0x1010u}, {0x1000u, 0x2000u}, {0u, 0u}, {0xFFFFFFF0u, 0u},
                               {0x7FFFFFF0u, 0x80000010u}, {0xFFFFFFFCu, 0xFFFFFFFCu}, {0x80000000u, 0x80000040u},
                               {0xFFFFFFE0u, 0x10u}};
            for (const Case &c : cases)
            {
                std::memset(mem(self), 0x5A, 0x500);
                W32(self + kMember + 4u, c.first);
                W32(self + kMember + 8u, c.last);
                const auto before = grab86(self, 0x500);
                const int32_t result = Game_WalkWordRange_C02214(gptr<void>(self));
                GA2T_CHECK(result == static_cast<int32_t>(c.last));
                GA2T_CHECK(grab86(self, 0x500) == before);
            }
        }
#endif

        // ---------------------------------------------------------------------------------------------- C01215
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTarget = 0x3Cu, kCurrent = 0x44u, kMargin = 7u, kCount = 0x40u, kArray = 0x58u;
        constexpr bool kPlusV = true; // the shift chain adds current in its third step (x50) rather than subtracting it (x46)
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTarget = 0xDCu, kCurrent = 0xE4u, kMargin = 4u, kCount = 0xE0u, kArray = 0xF8u;
        constexpr bool kPlusV = false;
#else
        constexpr uint32_t kTarget = 0xBCu, kCurrent = 0xC4u, kMargin = 4u, kCount = 0xC0u, kArray = 0xD8u;
        constexpr bool kPlusV = false;
#endif
        constexpr uint32_t kF0 = kCurrent + 4u, kF1 = kCurrent + 8u, kF2 = kCurrent + 0xCu, kF3 = kCurrent + 0x10u;

        void testStepGauge()
        {
            installArena();
            const uint32_t self = 0x100000u, records = 0x120000u;
            const int32_t curs[]{0, 100, -100, 0x7FFFFFFE, 0x7FFFFFFF, INT32_MIN, 0x40000000, -1};
            const uint32_t deltas[]{static_cast<uint32_t>(-1000), static_cast<uint32_t>(-1), 0u, 1u, kMargin - 1u, kMargin, kMargin + 1u,
                                    1000u, 0x7FFFFFFFu, 0x80000000u};
            const uint64_t forces[]{0u, 1u, UINT64_C(0x100000000), UINT64_C(0xFFFFFFFF00000000), UINT64_C(0x80000000)};
            int runs = 0, wrote = 0;
            for (const int32_t cur : curs)
                for (const uint32_t delta : deltas)
                    for (const uint64_t force : forces)
                    {
                        const int32_t target = static_cast<int32_t>(static_cast<uint32_t>(cur) + delta);
                        std::memset(mem(self), 0x5A, 0x300);
                        std::memset(mem(records), 0x77, 0x800);
                        W32(self + kTarget, static_cast<uint32_t>(target));
                        W32(self + kCurrent, static_cast<uint32_t>(cur));
                        W32(self + kF0, 0x11111111u);
                        W32(self + kF1, 0x22222222u);
                        W32(self + kF2, 0x33333333u);
                        W32(self + kF3, 0x44444444u);
                        W32(self + kCount, 2u);
                        W32(self + kArray, records);
                        const auto before = grab86(self, 0x300);
                        const auto recordsBefore = grab86(records, 0x800);
                        Game_StepGaugeTarget_C01215(gptr<void>(self), force);
                        const auto mine = grab86(self, 0x300);
                        const auto mineRecords = grab86(records, 0x800);
                        // the listing, step by step, on the restored state
                        put86(self, before);
                        put86(records, recordsBefore);
                        const int32_t limit = static_cast<int32_t>(static_cast<uint32_t>(cur) + kMargin);
                        bool changed = true;
                        if (target < cur)
                            W32(self + kCurrent, static_cast<uint32_t>(target));
                        else if (target < limit)
                            changed = false;
                        else
                            W32(self + kCurrent, static_cast<uint32_t>(target) - (kMargin - 1u));
                        if (changed)
                        {
                            ++wrote;
                            const uint32_t v = R32(self + kCurrent);
                            uint32_t t = v << 1;
                            t += v;
                            t <<= 3;
                            t = kPlusV ? t + v : t - v;
                            t <<= 1;
                            const uint32_t floatBits = bitsOf(static_cast<float>(static_cast<int32_t>(t)));
                            if (force != 0u)
                            {
                                W32(self + kF3, 0x3E800000u);
                                W32(self + kF0, floatBits);
                                W32(self + kF1, floatBits);
                                W32(self + kF2, floatBits);
                                Game_LayoutRowSlots_C01220(gptr<void>(self));
                            }
                            else
                            {
                                const uint32_t held = R32(self + kF0);
                                W32(self + kF3, 0u);
                                W32(self + kF2, held);
                                W32(self + kF1, floatBits);
                            }
                        }
                        else
                        {
                            GA2T_CHECK(mine == before && mineRecords == recordsBefore);
                        }
                        GA2T_CHECK(grab86(self, 0x300) == mine);
                        GA2T_CHECK(grab86(records, 0x800) == mineRecords);
                        if (changed && force != 0u)
                            GA2T_CHECK(mineRecords != recordsBefore); // the row layout ran
                        ++runs;
                    }
            GA2T_CHECK(runs == 8 * 10 * 5 && wrote > 100 && wrote < runs);
        }

        // ---------------------------------------------------------------------------------------------- C00922
        void testKeyedSlot()
        {
            installArena();
            const uint32_t table = 0x100000u, objects = 0x200000u;
            std::memset(mem(table), 0, 0x1000);
            std::memset(mem(objects), 0, 0x10000);
            W32(kData_KeyedTablePtr_2badf0, table);
            auto setSlot = [&](uint32_t slot, uint32_t key, uint32_t object) {
                W32(table + 0x82Cu + 4u * slot, key);
                W32(table + 0x2Cu + 4u * slot, object);
            };
            auto make = [&](uint32_t i, uint32_t word20) {
                W32(objects + 0x100u * i + 0x20u, word20);
                return objects + 0x100u * i;
            };
            setSlot(0x34, 0x1234u, make(1, 0xCAFE0001u));
            setSlot(0x35, 0x80000235u, make(2, 0xFFFFFFFFu));
            setSlot(0x36, 0x1236u, 0u);
            setSlot(0x37, 0x1237u, make(3, 0u));
            setSlot(0x1FF, 0x3FFu, make(4, 0x12345678u));
            setSlot(0, 0u, make(5, 0x55u));
            const uint64_t junk = UINT64_C(0xDEADBEEF12345678);
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(junk, 0x1234u) == static_cast<int32_t>(0xCAFE0001u));
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0x1234u) == static_cast<int32_t>(0xCAFE0001u));
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0x1235u) == 0); // slot 0x35 holds another key
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0x80000235u) == 0); // zero extended against the sign extended word
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, UINT64_C(0xFFFFFFFF80000235)) == -1);
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, UINT64_C(0x100000000) | 0x1234u) == 0); // whole register
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0x1236u) == 0); // null pointer
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0x1237u) == 0); // the object's word is 0
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0x3FFu) == 0x12345678); // index 0x1ff (mask 0x1ff)
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0x1FFu) == 0); // same slot, other key
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0u) == 0x55);
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0x200u) == 0); // slot 0 again: its key word 0 differs
            // an empty table of keys: key 5 matches nothing, key 0 matches the zero key words with a null pointer
            std::memset(mem(table), 0, 0x1000);
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 5u) == 0);
            GA2T_CHECK(Common_LookupKeyedSlotWord20_C00922(0u, 0u) == 0);
        }

        // ---------------------------------------------------------------------------------------------- C04854
        void testClumpEntry()
        {
            installArena();
            const uint32_t self = 0x100000u, entries = 0x200000u;
            std::memset(mem(self), 0, 0x40);
            std::memset(mem(entries), 0, 0x2000);
            for (uint32_t i = 0; i < 8; ++i)
                W32(entries + 0xC0u * i, 0x1000u + i);
            W32(entries + 0xC0u * 5, 0x80000001u);
            W32(self + 4u, entries);
            W32(self + 8u, 8u);
            for (uint32_t i = 0; i < 8; ++i)
            {
                if (i == 5)
                    continue;
                GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), 0x1000u + i).addr == entries + 0xC0u * i);
            }
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), 0x1008u).addr == 0u); // the ninth word is not an entry of the table
            W32(entries + 0xC0u * 8, 0x1008u);
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), 0x1008u).addr == 0u);
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), 0x80000001u).addr == 0u); // against the sign extended word
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), UINT64_C(0xFFFFFFFF80000001)).addr == entries + 0xC0u * 5);
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), UINT64_C(0x100000000) | 0x1002u).addr == 0u);
            // the first key equal wins
            W32(entries + 0xC0u * 6, 0x1001u);
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), 0x1001u).addr == entries + 0xC0u);
            // count 0: nothing is read (key 0 would match the zero first word)
            W32(entries, 0u);
            W32(self + 8u, 0u);
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), 0u).addr == 0u);
            W32(self + 8u, 1u);
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), 0u).addr == entries);
            // a count with the high bit set is a huge unsigned bound against the sign extended counter
            W32(self + 8u, 0x80000000u);
            GA2T_CHECK(Axl_FindClumpEntry_C04854(gptr<void>(self), 0x1007u).addr == entries + 0xC0u * 7);
        }

        // ---------------------------------------------------------------------------------------------- C04699
        void testPageCount()
        {
            // the listing's jump table, written by index: A 64x32 at 0, 1, 0x1a... (see the shape string of the source)
            const char *shape = "AAB0000000B00000000CD000000A00000000A0000000A000AAB0000000B";
            GA2T_CHECK(std::strlen(shape) == 0x3B);
            const uint32_t sizes[]{0u, 1u, 0x1Fu, 0x20u, 0x21u, 0x3Fu, 0x40u, 0x41u, 0x7Fu, 0x80u, 0x81u, 0x100u, 0x1E0u, 0x200u,
                                   0xFFFFFFC0u, 0xFFFFFFFFu, 0x80000000u};
            for (uint64_t format = 0; format < 0x3Bu; ++format)
                for (const uint32_t w : sizes)
                    for (const uint32_t h : sizes)
                    {
                        uint32_t a = 0, b = 0;
                        switch (shape[format])
                        {
                        case 'A': a = (w + 0x3F) >> 6; b = (h + 0x1F) >> 5; break;
                        case 'B': a = (w + 0x3F) >> 6; b = (h + 0x3F) >> 6; break;
                        case 'C': a = (w + 0x7F) >> 7; b = (h + 0x3F) >> 6; break;
                        case 'D': a = (w + 0x7F) >> 7; b = (h + 0x7F) >> 7; break;
                        default: break;
                        }
                        const int32_t want = shape[format] == '0' ? 0 : static_cast<int32_t>(a * b);
                        GA2T_CHECK(Axl_PageCountForFormat_C04699(format, w, h) == want);
                    }
            // spot values worked out by hand: format 0 (64x32 pages): 640 x 480 -> 10 x 15; format 0x13 (128x64): 100 x 100 -> 1 x 2;
            // format 0x14 (128x128): 256 x 129 -> 2 x 2; format 2 (64x64): 65 x 65 -> 2 x 2
            GA2T_CHECK(Axl_PageCountForFormat_C04699(0u, 640u, 480u) == 150);
            GA2T_CHECK(Axl_PageCountForFormat_C04699(0x13u, 100u, 100u) == 2);
            GA2T_CHECK(Axl_PageCountForFormat_C04699(0x14u, 256u, 129u) == 4);
            GA2T_CHECK(Axl_PageCountForFormat_C04699(2u, 65u, 65u) == 4);
            // out of the table (the whole register is compared) and empty entries
            GA2T_CHECK(Axl_PageCountForFormat_C04699(0x3Bu, 640u, 480u) == 0);
            GA2T_CHECK(Axl_PageCountForFormat_C04699(UINT64_C(0x100000000), 640u, 480u) == 0);
            GA2T_CHECK(Axl_PageCountForFormat_C04699(UINT64_C(0x100000000) | 2u, 65u, 65u) == 0);
            GA2T_CHECK(Axl_PageCountForFormat_C04699(UINT64_C(0xFFFFFFFFFFFFFFFF), 64u, 64u) == 0);
            GA2T_CHECK(Axl_PageCountForFormat_C04699(3u, 640u, 480u) == 0);
            // a product above 31 bits keeps the signed 32 bit low word (mult)
            GA2T_CHECK(Axl_PageCountForFormat_C04699(0u, 0xFFFFFFC0u - 0x3Fu, 0x7FFFFFE0u) == static_cast<int32_t>(((0xFFFFFF81u + 0x3Fu) >> 6) * ((0x7FFFFFE0u + 0x1Fu) >> 5)));
        }

        // ---------------------------------------------------------------------------------------------- C01733, C00272
        void testHeapRoutines()
        {
            // C01733 with an empty pointer word: nothing happens
            {
                Env57 env;
                W32(kData_TreeVectorObjectPtr_2cca70, 0u);
                const auto heapBefore = heapImage57();
                Game_ReleaseTreeVectorSingleton_C01733();
                GA2T_CHECK(R32(kData_TreeVectorObjectPtr_2cca70) == 0u);
                GA2T_CHECK(heapImage57() == heapBefore);
            }
            // C01733 with an object (an empty tree, an empty vector): the listing's C01807(object, 3) then the word cleared
            {
                Env57 env;
                const uint32_t self = allocate57(0x200).addr;
                const uint32_t head = allocate57(0x20).addr;
                std::memset(mem(self), 0, 0x200);
                std::memset(mem(head), 0, 0x20);
                W32(head + 8u, head);
                W32(head + 0xCu, head);
                W32(self + 0x14Cu + 4u, head);
                W32(kData_TreeVectorObjectPtr_2cca70, self);
                const auto start = heapImage57();
                Game_ReleaseTreeVectorSingleton_C01733();
                const auto mine = heapImage57();
                GA2T_CHECK(R32(kData_TreeVectorObjectPtr_2cca70) == 0u);
                restoreHeap86(start);
                Game_DestroyTreeVectorObject_C01807(gptr<void>(self), 3u);
                GA2T_CHECK(mine == heapImage57());
                GA2T_CHECK(mine != start);
            }
            // C00272: the string reader blocks are released, and the object itself when bit 0 of flags is set
            for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu})
            {
                Env57 env;
                const uint32_t self = allocate57(0x40u).addr;
                const uint32_t first = allocate57(0x30u).addr;
                const uint32_t second = allocate57(0x50u).addr;
                std::memset(mem(self), 0x5A, 0x40);
                W32(self, first);
                W32(self + 4u, second);
                W32(self + 8u, 0x99999999u);
                const auto start = heapImage57();
                Common_StrReadDelete_C00272(gptr<void>(self), flags);
                const auto mine = heapImage57();
                restoreHeap86(start);
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(second), kData_File_C00273, 0x54u);
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(first), kData_File_C00273, 0x55u);
                W32(self, 0u);
                W32(self + 4u, 0u);
                W32(self + 8u, 0u);
                if ((flags & 1u) != 0u)
                    (void)C00060(gptr<void>(self));
                GA2T_CHECK(mine == heapImage57());
                GA2T_CHECK(mine != start);
            }
        }

        // ---------------------------------------------------------------------------------------------- C04253
        struct Captured86
        {
            std::vector<uint32_t> chars;
        };
        Captured86 g_cap86;
        // The callback of the formatter: records the character (a2) and returns 1.
        void captureEmit86(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_cap86.chars.push_back(static_cast<uint32_t>(get(*ctx, 6u)) & 0xffu);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        constexpr uint32_t kFormatTables86[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        void seedFormatTable86()
        {
            const uint32_t base = kFormatTables86[GA2_DISC];
            constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
            for (unsigned index = 0u; index < 89u; ++index)
                W32(base + index * 4u, kFormatter + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    W32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }
        std::string fmt86(const char *format, uint32_t a, uint32_t b = 0u)
        {
            char buffer[256];
            std::snprintf(buffer, sizeof buffer, format, a, b);
            return buffer;
        }

        struct MihCase
        {
            uint32_t word0, word4, count, wordC, trackSize, word14;
            uint64_t index;
        };

        void testMihInfo()
        {
            constexpr uint32_t kEie = 0x10000u;
            constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
            constexpr uint32_t kEmit = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
            Env57 env;
            auto &runtime = env.scope.runtime;
            GA2T_CHECK(env.scope.ready);
            if (!env.scope.ready)
                return;
            const auto previous = [&](uint32_t address) {
                return runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{};
            };
            const auto oldFormatter = previous(kFormatter), oldEmit = previous(kEmit), oldProbe = previous(kFormatter + 0x59cu);
            GA2T_CHECK(runtime.registerFunction(kFormatter + 0x59cu, &captureEmit86));
            GA2T_CHECK(runtime.registerFunction(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
            GA2T_CHECK(runtime.registerFunction(kEmit, &captureEmit86));
            seedFormatTable86();
            const std::string rule = std::string(69, '-') + "\n";
            const struct
            {
                uint32_t address;
                std::string text;
            } strings[]{{kData_MihMsgError_2e72d8, ">>>> Error: SOUND_GetMIHInfo\n"},
                        {kData_MihMsgFileCount_2e72f8, "Header file contains %d files\n"},
                        {kData_MihMsgRequested_2e7318, "You requested ID info for file %d\n"},
                        {kData_MihMsgRule_2e7340, rule},
                        {kData_MihMsgWarning_2e7388, ">>>> WARNING: SOUND_GetMIHInfo\n"},
                        {kData_MihMsgEndOffset_2e73a8, "End offset (0x%x)is not >= to half the track size (0x%x)!!\n"},
                        {kData_MihMsgTrackSize_2e73e8, "(TrackSize = 0x%x)\n"},
                        {kData_MihMsgForcing_2e7400, "Forcing end offset to be 0x%x\n"},
                        {kData_MihMsgRecreate_2e7420, "You may want to recreate data with FPacker..\n"}};
            for (const auto &s : strings)
                std::memcpy(mem(s.address), s.text.c_str(), s.text.size() + 1u);
            const uint32_t header = 0x00b10000u, info = 0x00b11000u;
            const MihCase cases[]{
                {0xA0A1A2A3u, 0x12345678u, 5u, 0xC0C0C0C0u, 0x2000u, 0x14141414u, 2u},            // in range, end offset large
                {0x01020304u, 0x00040000u, 5u, 0xC1C1C1C1u, 0x400u, 0x15151515u, 4u},               // end offset 0x400 not below half
                {0x01020304u, 0x00020000u, 5u, 0xC1C1C1C1u, 0x400u, 0x15151515u, 0u},               // end offset 0x200 == half: no warning
                {0x01020304u, 0x00020100u, 5u, 0xC1C1C1C1u, 0x400u, 0x15151515u, 1u},              // end offset 0x201
                {0x01020304u, 0x0001FF77u, 5u, 0xC2C2C2C2u, 0x400u, 0x16161616u, 3u},               // end offset 0x1ff: warning, forced to 0x200
                {0x01020304u, 0x00000001u, 8u, 0xC3C3C3C3u, 0x1001u, 0x17171717u, 7u},              // end offset 0, odd track size
                {0x01020304u, 0x00000001u, 8u, 0xC3C3C3C3u, 0u, 0x17171717u, 0u},                   // track size 0: half is 0
                {0x01020304u, 0x00010000u, 5u, 0xC4C4C4C4u, 0x400u, 0x18181818u, 5u},               // index == count: out of range
                {0x01020304u, 0x00010000u, 5u, 0xC4C4C4C4u, 0x400u, 0x18181818u, 9u},               // index above count
                {0x01020304u, 0x00000001u, 5u, 0xC4C4C4C4u, 0x400u, 0x18181818u, 6u},               // out of range with a short end offset
                {0x01020304u, 0x00010000u, 0u, 0xC5C5C5C5u, 0x400u, 0x19191919u, 0u},               // empty file
                {0x01020304u, 0x00010000u, 5u, 0xC6C6C6C6u, 0x400u, 0x1A1A1A1Au, UINT64_C(0x100000002)}, // a whole register above the count
                {0x01020304u, 0x00010000u, 0x80000001u, 0xC7C7C7C7u, 0x400u, 0x1B1B1B1Bu, 3u},     // the count is sign extended (huge): in range
                {0x01020304u, 0x00010000u, 5u, 0xC8C8C8C8u, 0x400u, 0x1C1C1C1Cu, UINT64_C(0xFFFFFFFFFFFFFFFF)}, // index -1: out of range
            };
            for (const MihCase &c : cases)
            {
                std::memset(mem(header), 0x6B, 0x200);
                std::memset(mem(info), 0xCC, 0x40);
                W32(header, c.word0);
                W32(header + 4u, c.word4);
                W32(header + 8u, c.count);
                W32(header + 0xCu, c.wordC);
                W32(header + 0x10u, c.trackSize);
                W32(header + 0x14u, c.word14);
                for (uint32_t i = 0; i < 16; ++i)
                    W32(header + 0x18u + 4u * i, 0xE0000000u + i);
                env.ctx.cop0_status |= kEie;
                g_cap86 = Captured86{};
                const int32_t result = Sound_GetMIHInfo_C04253(gptr<void>(header), gptr<void>(info), c.index);
                // the listing's copies
                const uint32_t endOffset = c.word4 >> 8;
                const bool inRange = c.index < static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(c.count)));
                const bool tooShort = endOffset < (c.trackSize >> 1);
                GA2T_CHECK(R32(info) == c.word0 && R32(info + 4u) == (c.word4 & 0xFFu) && R32(info + 8u) == c.count);
                GA2T_CHECK(R32(info + 0x10u) == c.trackSize && R32(info + 0x14u) == c.word14 && R32(info + 0x18u) == c.wordC);
                std::vector<std::string> said;
                if (!inRange)
                {
                    GA2T_CHECK(result == -1);
                    GA2T_CHECK(R32(info + 0xCu) == 0xCCCCCCCCu && R32(info + 0x1Cu) == endOffset);
                    said.push_back(strings[0].text);
                    said.push_back(fmt86("Header file contains %d files\n", c.count));
                    said.push_back(fmt86("You requested ID info for file %d\n", static_cast<uint32_t>(c.index)));
                }
                else
                {
                    GA2T_CHECK(result == 0);
                    GA2T_CHECK(R32(info + 0xCu) == 0xE0000000u + static_cast<uint32_t>(c.index));
                    if (tooShort)
                    {
                        said.push_back(rule);
                        said.push_back(strings[4].text);
                        said.push_back(fmt86("End offset (0x%x)is not >= to half the track size (0x%x)!!\n", endOffset, c.trackSize >> 1));
                        said.push_back(fmt86("(TrackSize = 0x%x)\n", c.trackSize));
                        said.push_back(fmt86("Forcing end offset to be 0x%x\n", c.trackSize >> 1));
                        said.push_back(strings[8].text);
                        said.push_back(rule);
                        GA2T_CHECK(R32(info + 0x1Cu) == (c.trackSize >> 1));
                    }
                    else
                    {
                        GA2T_CHECK(R32(info + 0x1Cu) == endOffset);
                    }
                }
                std::vector<uint32_t> want;
                for (const std::string &piece : said)
                {
                    for (const char ch : piece)
                        want.push_back(static_cast<uint8_t>(ch));
                    want.push_back(0u); // the terminator of each print
                }
                GA2T_CHECK(g_cap86.chars == want);
                for (uint32_t o = 0x20; o < 0x40; o += 4)
                    GA2T_CHECK(R32(info + o) == 0xCCCCCCCCu);
                GA2T_CHECK(((env.ctx.cop0_status & kEie) != 0u)); // interrupts are back on
            }
            GA2T_CHECK(runtime.registerFunction(kFormatter, oldFormatter));
            GA2T_CHECK(runtime.registerFunction(kEmit, oldEmit));
            GA2T_CHECK(runtime.registerFunction(kFormatter + 0x59cu, oldProbe));
        }
    } // namespace

    int runW86Game()
    {
        const int before = counters().failures;
        testResetSlots();
        testFindKind9D();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testWalkRange();
#endif
        testStepGauge();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW86Game);

    int runW86Common()
    {
        const int before = counters().failures;
        testKeyedSlot();
        testClumpEntry();
        testPageCount();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW86Common);

    int runW86Heap()
    {
        const int before = counters().failures;
        testHeapRoutines();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW86Heap);

    int runW86Mih()
    {
        const int before = counters().failures;
        testMihInfo();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW86Mih);
} // namespace tests
GA2_END_DISC_NS

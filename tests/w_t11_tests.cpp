// Art-free tests of the wave t11 natives (compiled once per disc): the flag, bit-array and accessor leaves, the block
// clear, the record initialiser, the listed-key resets, the slot tables and manager calls, the stream seek, the record
// fillers and the parameter store. Per-disc offsets, counts and limits are written out below from each disc's
// instruction listing; expected values are computed here by hand or by small models, not by calling a function twice.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t11.h"
#include "test_support.h"

#include <climits>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kRecA = 0x00810000u;
        constexpr uint32_t kRecB = 0x00811000u;
        constexpr uint32_t kRecC = 0x00812000u;
        constexpr uint32_t kMgr = 0x00820000u;
        constexpr uint32_t kGame = 0x00830000u;
        constexpr uint32_t kStream = 0x00840000u;
        constexpr uint32_t kTable = 0x00841000u;
        constexpr uint32_t kPtrCell = 0x00842000u;

        uint8_t R8(uint32_t a) { return *mem(a); }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void WF(uint32_t a, float f) { std::memcpy(mem(a), &f, 4); }
        void fill(uint32_t a, uint32_t n, uint8_t v) { std::memset(mem(a), v, n); }
        bool allEqual(uint32_t a, uint32_t n, uint8_t v)
        {
            for (uint32_t i = 0; i < n; ++i)
                if (R8(a + i) != v)
                    return false;
            return true;
        }

        bool continueNativeCheckpoint(PS2Runtime &, R5900Context *) { return true; }

        // addresses of the data words, from the lui/lw of each disc's listing (C03566, C03617, C02872, C07214)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kListedMgr = 0x2b68e0u, kListedGamePtr = 0x2cca6cu, kListedWord = 0x2cda28u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kListedMgr = 0x2d2de0u, kListedGamePtr = 0x2e8fbcu, kListedWord = 0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kListedMgr = 0x2b83e0u, kListedGamePtr = 0x2ce58cu, kListedWord = 0x2cf548u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kListedMgr = 0x2e0e60u, kListedGamePtr = 0x2f7070u, kListedWord = 0u;
#else
        constexpr uint32_t kListedMgr = 0x2d3e60u, kListedGamePtr = 0x2ea06cu, kListedWord = 0u;
#endif

        // slot structure of the manager (the same on every disc but eigou-1; see the layout of Common_ActivateSlot)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlotBase = 0xD0u, kSlotFlags = 0x0u, kSlotId = 0x8u, kSlotFloat = 0xCu;
#else
        constexpr uint32_t kSlotBase = 0xA0u, kSlotFlags = 0x8u, kSlotId = 0x10u, kSlotFloat = 0x14u;
#endif
        constexpr uint32_t kSlotStride = 0x48u;
        constexpr uint32_t kEighth = 0x3e000000u;

        // ------------------------------------------------------------------------------------------------ flags and bits
        void testFlagsAndBits()
        {
            installArena();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            // C01569: byte +4 and (flag or byte +3)
            for (uint32_t b4 = 0; b4 < 3; b4 += 2)
                for (uint32_t b3 = 0; b3 < 2; ++b3)
                    for (int32_t flag = 0; flag < 2; ++flag)
                    {
                        fill(kObj, 16, 0);
                        W8(kObj + 4, static_cast<uint8_t>(b4 ? 0x80 : 0));
                        W8(kObj + 3, static_cast<uint8_t>(b3 ? 0x01 : 0));
                        const uint32_t want = (b4 != 0 && (flag != 0 || b3 != 0)) ? 1u : 0u;
                        GA2T_CHECK(Game_TestBytes4And3(gptr<void>(kObj), flag) == want);
                    }
            fill(kObj, 16, 0);
            GA2T_CHECK(Game_TestBytes4And3(gptr<void>(kObj), -7) == 0u);
            W8(kObj + 4, 1);
            GA2T_CHECK(Game_TestBytes4And3(gptr<void>(kObj), -7) == 1u);
            W8(kObj + 4, 0);
            W8(kObj + 3, 9);
            GA2T_CHECK(Game_TestBytes4And3(gptr<void>(kObj), 0) == 0u);

            // the flag is a 64-bit register: upper bits set with the lower 32 zero count as set
            fill(kObj, 16, 0);
            W8(kObj + 4, 1);
            GA2T_CHECK(Game_TestBytes4And3(gptr<void>(kObj), INT64_C(0x100000000)) == 1u);
            GA2T_CHECK(Game_TestBytes4And3(gptr<void>(kObj), INT64_MIN) == 1u);
            GA2T_CHECK(Game_TestBytes4And3(gptr<void>(kObj), 0) == 0u);

            // C01575 / C01576: the bit array of words at +0x68 (+0xb0 on eigou-1), indices up to the limit
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kArr = 0xB0u, kLast = 0xA40Fu;
#else
            constexpr uint32_t kArr = 0x68u, kLast = 0x8C9Fu;
#endif
            fill(kObj, 0x20000, 0);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 0, 1) == 1u);
            GA2T_CHECK(R32(kObj + kArr) == 1u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 31, 1) == 1u);
            GA2T_CHECK(R32(kObj + kArr) == 0x80000001u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 32, 5) == 1u);
            GA2T_CHECK(R32(kObj + kArr + 4) == 1u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 100, 1) == 1u); // word 3, bit 4
            GA2T_CHECK(R32(kObj + kArr + 12) == 0x10u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), kLast, 1) == 1u);
            GA2T_CHECK(R32(kObj + kArr + (kLast >> 5) * 4) == (1u << (kLast & 31)));
            // the neighbours of the touched words stay clear
            GA2T_CHECK(R32(kObj + kArr + 8) == 0u && R32(kObj + kArr + 16) == 0u);
            GA2T_CHECK(R32(kObj + kArr - 4) == 0u && R32(kObj + kArr + ((kLast >> 5) + 1) * 4) == 0u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 40, INT64_C(0x100000000)) == 1u);
            GA2T_CHECK(R32(kObj + kArr + 4) == 0x101u); // bit 8 set (bit 0 from idx 32), not cleared
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 40, 0) == 1u);
            GA2T_CHECK(R32(kObj + kArr + 4) == 1u);
            // out of range: nothing is written
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), kLast + 1, 1) == 0u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 0xFFFFFFFFu, 0) == 0u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 0x80000000u, 1) == 0u);
            GA2T_CHECK(R32(kObj + kArr + ((kLast >> 5) + 1) * 4) == 0u);
            GA2T_CHECK(R32(kObj + kArr) == 0x80000001u);
            // clearing leaves the other bits
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 31, 0) == 1u);
            GA2T_CHECK(R32(kObj + kArr) == 1u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 33, 0) == 1u); // already clear
            GA2T_CHECK(R32(kObj + kArr + 4) == 1u);
            GA2T_CHECK(Game_SetBitInWordArray(gptr<void>(kObj), 32, 0) == 1u);
            GA2T_CHECK(R32(kObj + kArr + 4) == 0u);
            // the test
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), 0) == 1u);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), 1) == 0u);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), 31) == 0u);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), 100) == 1u);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), 101) == 0u);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), kLast) == 1u);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), kLast - 1) == 0u);
            // out of range gives 0 although the word beyond the limit holds bits
            W32(kObj + kArr + ((kLast >> 5) + 1) * 4, 0xFFFFFFFFu);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), kLast + 1) == 0u);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), 0xFFFFFFFFu) == 0u);
            GA2T_CHECK(Game_TestBitInWordArray(gptr<void>(kObj), 0x80000000u) == 0u);
#endif
        }

        // ------------------------------------------------------------------------------------------------ accessors
        void testAccessors()
        {
            installArena();
            // C03392 / C03395 / C03725: words at +0xa0, +0xa8, +8
            fill(kObj, 0x400, 0);
            W32(kObj + 0xA0, 0x80000001u);
            W32(kObj + 0xA8, 0xCAFE0002u);
            W32(kObj + 0x08, 0x12345678u);
            W32(kObj + 0xA4, 0xDEADBEEFu);
            GA2T_CHECK(Game_GetWordA0(gptr<void>(kObj)) == 0x80000001u);
            GA2T_CHECK(Game_GetWordA8(gptr<void>(kObj)) == 0xCAFE0002u);
            GA2T_CHECK(Game_GetWord8_C03725(gptr<void>(kObj)) == 0x12345678u);

            // C03581: bit 0 of the word at +0x60 (zettai, mugen-2) or +0x5c
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBitA = 0x60u, kBitB = 0x5Cu;
#else
            constexpr uint32_t kBitA = 0x5Cu, kBitB = 0x60u;
#endif
            fill(kObj, 0x400, 0);
            W32(kObj + kBitB, 0xFFFFFFFFu);
            GA2T_CHECK(Game_GetBit0OfWord60(gptr<void>(kObj)) == 0u);
            W32(kObj + kBitA, 2u);
            GA2T_CHECK(Game_GetBit0OfWord60(gptr<void>(kObj)) == 0u);
            W32(kObj + kBitA, 0xFFFFFFFFu);
            GA2T_CHECK(Game_GetBit0OfWord60(gptr<void>(kObj)) == 1u);
            W32(kObj + kBitA, 0xFFFFFFFEu);
            GA2T_CHECK(Game_GetBit0OfWord60(gptr<void>(kObj)) == 0u);
            W32(kObj + kBitA, 0x80000001u);
            GA2T_CHECK(Game_GetBit0OfWord60(gptr<void>(kObj)) == 1u);

            // C03636 / C03634: the address self + 0xd3 (0xd7 mugen-1 and eigou-2, 0xff eigou-1) and strlen there
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kStr = 0xD3u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kStr = 0xFFu;
#else
            constexpr uint32_t kStr = 0xD7u;
#endif
            GA2T_CHECK(Game_AddressOfD3(gptr<void>(kObj)).addr == kObj + kStr);
            GA2T_CHECK(Game_AddressOfD3(gptr<void>(0x1000u)).addr == 0x1000u + kStr);
            fill(kObj, 0x400, 'Z');
            W8(kObj + 0x3FF, 0);
            std::memcpy(mem(kObj + kStr), "hello\0Zq", 8);
            GA2T_CHECK(Game_StrlenAtD3(gptr<void>(kObj)) == 5u);
            W8(kObj + kStr, 0);
            GA2T_CHECK(Game_StrlenAtD3(gptr<void>(kObj)) == 0u);
            std::memcpy(mem(kObj + kStr), "ab", 3);
            GA2T_CHECK(Game_StrlenAtD3(gptr<void>(kObj)) == 2u);

            // C03732: 0xc when the float at +0x44 (+0x48 eigou-1) is negative, else 0
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kF = 0x48u, kFOther = 0x44u;
#else
            constexpr uint32_t kF = 0x44u, kFOther = 0x48u;
#endif
            fill(kObj, 0x400, 0);
            WF(kObj + kFOther, -5.0f);
            GA2T_CHECK(Game_CodeIfFloat44Negative(gptr<void>(kObj)) == 0u);
            WF(kObj + kF, 3.5f);
            GA2T_CHECK(Game_CodeIfFloat44Negative(gptr<void>(kObj)) == 0u);
            WF(kObj + kF, -1.0f);
            GA2T_CHECK(Game_CodeIfFloat44Negative(gptr<void>(kObj)) == 0xCu);
            WF(kObj + kF, -1.0e-30f);
            GA2T_CHECK(Game_CodeIfFloat44Negative(gptr<void>(kObj)) == 0xCu);
            WF(kObj + kF, 1.0e-30f);
            GA2T_CHECK(Game_CodeIfFloat44Negative(gptr<void>(kObj)) == 0u);
            W32(kObj + kF, 0u);
            GA2T_CHECK(Game_CodeIfFloat44Negative(gptr<void>(kObj)) == 0u);
            WF(kObj + kF, -3.0e38f);
            GA2T_CHECK(Game_CodeIfFloat44Negative(gptr<void>(kObj)) == 0xCu);

            // C01603: Libc_memset of 0x100 bytes at +0 and 0x20 at +0x100
            fill(kObj - 8, 0x150, 0xEE);
            GA2T_CHECK(Game_ClearBlock100And20(gptr<void>(kObj)).addr == kObj + 0x100u);
            GA2T_CHECK(allEqual(kObj - 8, 8, 0xEE));
            GA2T_CHECK(allEqual(kObj, 0x120, 0));
            GA2T_CHECK(allEqual(kObj + 0x120, 0x28, 0xEE));

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            // C01727: the float at +0xb88 (+0xd74 eigou-1)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kG = 0xD74u, kGOther = 0xB88u;
#else
            constexpr uint32_t kG = 0xB88u, kGOther = 0xD74u;
#endif
            fill(kObj, 0x1000, 0);
            WF(kObj + kGOther, 7.0f);
            WF(kObj + kG, -12.25f);
            GA2T_CHECK(Game_GetFloatB88(gptr<void>(kObj)) == -12.25f);
            WF(kObj + kG, 0.5f);
            GA2T_CHECK(Game_GetFloatB88(gptr<void>(kObj)) == 0.5f);

            // C01949: the initialiser; words 0..0x5c, and 0xb0, in the listing's order of values
            fill(kObj - 16, 0x120, 0xAB);
            Game_InitRecord_C01949(gptr<void>(kObj));
            GA2T_CHECK(allEqual(kObj - 16, 16, 0xAB));
            for (uint32_t off = 0; off <= 0x5C; off += 4)
            {
                uint32_t want = 0;
                if (off == 0x38)
                    want = 0x40000000u;
                else if (off == 0x3C || off == 0x40 || off == 0x44 || off == 0x48)
                    want = 0x43000000u;
                else if (off == 0x58 || off == 0x5C)
                    want = 0xFFFFFFFFu;
                else if (off == 0x10 || off == 0x34) // the listing never writes +0x10 and +0x34
                    want = 0xABABABABu;
                GA2T_CHECK(R32(kObj + off) == want);
            }
            GA2T_CHECK(R32(kObj + 0xB0) == 0u);
            GA2T_CHECK(allEqual(kObj + 0x60, 0x50, 0xAB));
            GA2T_CHECK(allEqual(kObj + 0xB4, 0x20, 0xAB));
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // C07214: the global word
            GA2T_CHECK(kData_Word_2cda28 == kListedWord);
            W32(kData_Word_2cda28, 0x8badf00du);
            W32(kData_Word_2cda28 + 4, 0x11111111u);
            GA2T_CHECK(Game_GetGlobalWord_2cda28() == 0x8badf00du);
#endif
        }

        // ------------------------------------------------------------------------------------------------ listed keys
        // an object with a listed node: the head word at +0x78 holds node + 0x88, the node's link (+0x88) points back at the head
        void makeListed(uint32_t obj, uint32_t node, uint32_t key, uint32_t mask)
        {
            W32(obj + 0x78, node + 0x88);
            W32(node + 0x88, obj + 0x78);
            W32(node + 0x94, key);
            W32(node + 0x90, mask);
        }

        void testListedKeys()
        {
            installArena();
            const uint32_t nodeA = kRecA, nodeB = kRecB, nodeC = kRecC;
            const uint32_t objA = kObj, objB = kObj + 0x400, objC = kObj + 0x800;
            // C03245: Common_SetListedKey(obj, -1, 0) for the objects at +0 and +4 of the array, not for a third
            makeListed(objA, nodeA, 5, 0xFF);
            makeListed(objB, nodeB, 6, 0xFF);
            makeListed(objC, nodeC, 7, 0xFF);
            W32(kPtrCell + 0, objA);
            W32(kPtrCell + 4, objB);
            W32(kPtrCell + 8, objC);
            Game_ClearListedKeyOfTwo(gptr<void>(kPtrCell));
            GA2T_CHECK(R32(nodeA + 0x94) == 0u);
            GA2T_CHECK(R32(nodeB + 0x94) == 0u);
            GA2T_CHECK(R32(nodeC + 0x94) == 7u);
            GA2T_CHECK(R32(nodeA + 0x90) == 0xFFu && R32(nodeB + 0x90) == 0xFFu);
            // C03246: Common_SetListedMask2ByKey(obj, -1, 0): bit 1 of the node's word +0x90 cleared for the first two
            makeListed(objA, nodeA, 5, 0xFF);
            makeListed(objB, nodeB, 6, 0xFF);
            makeListed(objC, nodeC, 7, 0xFF);
            Game_ClearListedMask2OfTwo(gptr<void>(kPtrCell));
            GA2T_CHECK(R32(nodeA + 0x90) == 0xFDu);
            GA2T_CHECK(R32(nodeB + 0x90) == 0xFDu);
            GA2T_CHECK(R32(nodeC + 0x90) == 0xFFu);
            GA2T_CHECK(R32(nodeA + 0x94) == 5u && R32(nodeB + 0x94) == 6u);
            // the same object twice: the second call finds the work done
            W32(kPtrCell + 0, objA);
            W32(kPtrCell + 4, objA);
            makeListed(objA, nodeA, 5, 0x3);
            Game_ClearListedMask2OfTwo(gptr<void>(kPtrCell));
            GA2T_CHECK(R32(nodeA + 0x90) == 0x1u);
        }

        // ------------------------------------------------------------------------------------------------ bit 0 and slots
        void testWordA0()
        {
            installArena();
            PS2Runtime runtime;
            R5900Context &ctx = installContext();
            const auto oldCheckpointService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &continueNativeCheckpoint;
            struct RestoreCheckpointService
            {
                ::ga2::abi::CheckpointService previous;
                ~RestoreCheckpointService() { ::ga2::abi::g_checkpointService = previous; }
            } restore{oldCheckpointService};
            auto callWordA0 = [&](int64_t set)
            {
                ctx.pc = kAddr_Game_SetBit0ClearWordA0;
                ctx.branch_pc = 0u;
                ctx.in_delay_slot = false;
                ctx.r[4] = _mm_cvtsi64_si128(kObj);
                ctx.r[5] = _mm_cvtsi64_si128(set);
                ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(0xfeedfacecafebeefull),
                                           static_cast<int64_t>(0xdeadbeef00f00000ull));
                ctx.r[31] = _mm_cvtsi64_si128(0x00100200u);
                runtime.postEeEvent(EeEvent{EeEventType::ExternalWake, 0u, 0u});
                ::ga2::abi::callin<&Game_SetBit0ClearWordA0, 0u>(::ga2::g_arena, &ctx, &runtime);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[29])) == 0xdeadbeef00f00000ull);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[29], 8))) ==
                           0xfeedfacecafebeefull);
            };
            // C03313: +0xa0 (zettai, mugen-2) or +0xac is the word that is cleared
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kClr = 0xA0u, kOther = 0xACu;
#else
            constexpr uint32_t kClr = 0xACu, kOther = 0xA0u;
#endif
            struct Case
            {
                uint32_t w0;
                int32_t set;
                uint32_t wantW0;
                bool cleared;
            };
            const Case cases[] = {
                {0x00000000u, 1, 0x00000001u, true},   // bit differs, set
                {0xFFFFFFFEu, 7, 0xFFFFFFFFu, true},   // any non-zero set counts as 1
                {0x00000001u, 0, 0x00000000u, true},   // bit differs, clear
                {0xFFFFFFFFu, 0, 0xFFFFFFFEu, true},
                {0x00000000u, 0, 0x00000000u, false},  // bit already as wanted
                {0x80000002u, 0, 0x80000002u, false},
                {0x00000001u, 1, 0x00000001u, false},
                {0xFFFFFFFFu, -1, 0xFFFFFFFFu, false},
            };
            {
                // upper 32 bits set, lower 32 zero: counts as set
                fill(kObj, 0x200, 0);
                W32(kObj + kClr, 0x55555555u);
                callWordA0(INT64_C(0x100000000));
                GA2T_CHECK(R32(kObj + 0) == 1u && R32(kObj + kClr) == 0u);
                W32(kObj + kClr, 0x55555555u);
                callWordA0(INT64_C(0x100000000)); // already set: unchanged
                GA2T_CHECK(R32(kObj + 0) == 1u && R32(kObj + kClr) == 0x55555555u);
            }
            for (const Case &c : cases)
            {
                fill(kObj, 0x200, 0);
                W32(kObj + 0, c.w0);
                W32(kObj + kClr, 0x55555555u);
                W32(kObj + kOther, 0x66666666u);
                callWordA0(c.set);
                GA2T_CHECK(R32(kObj + 0) == c.wantW0);
                GA2T_CHECK(R32(kObj + kClr) == (c.cleared ? 0u : 0x55555555u));
                GA2T_CHECK(R32(kObj + kOther) == 0x66666666u);
            }
        }

        // slot pointer tables at +0x50 + 8 * i
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr int32_t kSlots = 3;
        constexpr uint32_t kPairBase = 0x80u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr int32_t kSlots = 6;
        constexpr uint32_t kPairBase = 0xB0u;
#else
        constexpr int32_t kSlots = 4;
        constexpr uint32_t kPairBase = 0x90u;
#endif

        void testSlotTables()
        {
            installArena();
            // C03453: pairs at kPairBase + 8 * i from the records the pointers at +0x50 + 8 * i name
            fill(kObj, 0x100, 0xEE);
            for (int32_t i = 0; i < kSlots; ++i)
                W32(kObj + 0x50 + 8 * i, 0);
            fill(kRecA, 0x20, 0);
            fill(kRecB, 0x20, 0);
            W32(kRecA + 8, 0x11111111u);
            W32(kRecA + 0xC, 0x22222222u);
            W32(kRecB + 8, 0x33333333u);
            W32(kRecB + 0xC, 0x44444444u);
            W32(kObj + 0x50 + 0, kRecA);
            // slot 1 stays null
            W32(kObj + 0x50 + 16, kRecB);
            W32(kObj + 0x50 + 8 * kSlots, kRecA); // beyond the last slot: not read
            Game_LoadSlotPairs50(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kPairBase + 0) == 0x11111111u);
            GA2T_CHECK(R32(kObj + kPairBase + 4) == 0x22222222u);
            GA2T_CHECK(R32(kObj + kPairBase + 8) == 0xFFFFFFFFu);
            GA2T_CHECK(R32(kObj + kPairBase + 12) == 0u);
            GA2T_CHECK(R32(kObj + kPairBase + 16) == 0x33333333u);
            GA2T_CHECK(R32(kObj + kPairBase + 20) == 0x44444444u);
            for (int32_t i = 3; i < kSlots; ++i)
            {
                GA2T_CHECK(R32(kObj + kPairBase + 8 * i) == 0xFFFFFFFFu);
                GA2T_CHECK(R32(kObj + kPairBase + 8 * i + 4) == 0u);
            }
            // nothing before the first pair and nothing after the last pair is written
            GA2T_CHECK(allEqual(kObj + kPairBase - 8, 8, 0xEE));
            GA2T_CHECK(allEqual(kObj + kPairBase + 8 * kSlots, 0x20, 0xEE));
            GA2T_CHECK(R32(kObj + 0x50) == kRecA && R32(kObj + 0x58) == 0u && R32(kObj + 0x60) == kRecB);

            // C03462: the first index whose record's word +8 equals the id; null pointers are skipped
            fill(kObj, 0x100, 0);
            W32(kRecA + 8, 100);
            W32(kRecB + 8, 200);
            W32(kRecC + 8, 100);
            W32(kObj + 0x50 + 8 * 1, kRecB);
            W32(kObj + 0x50 + 8 * 2, kRecC);
            GA2T_CHECK(Game_FindSlotIndexByWord8(gptr<void>(kObj), 200) == 1);
            GA2T_CHECK(Game_FindSlotIndexByWord8(gptr<void>(kObj), 100) == 2);
            GA2T_CHECK(Game_FindSlotIndexByWord8(gptr<void>(kObj), 300) == -1);
            W32(kObj + 0x50, kRecA);
            GA2T_CHECK(Game_FindSlotIndexByWord8(gptr<void>(kObj), 100) == 0);
            // a null record would read the id 0 at address 8 if it were not skipped
            W32(8, 0);
            W32(kObj + 0x50, 0);
            GA2T_CHECK(Game_FindSlotIndexByWord8(gptr<void>(kObj), 0) == -1);
            // the last slot is found, the one after it is not looked at
            fill(kObj, 0x100, 0);
            W32(kRecA + 8, -5);
            W32(kObj + 0x50 + 8 * (kSlots - 1), kRecA);
            GA2T_CHECK(Game_FindSlotIndexByWord8(gptr<void>(kObj), -5) == kSlots - 1);
            fill(kObj, 0x100, 0);
            W32(kObj + 0x50 + 8 * kSlots, kRecA);
            GA2T_CHECK(Game_FindSlotIndexByWord8(gptr<void>(kObj), -5) == -1);
        }

        // ------------------------------------------------------------------------------------------------ slot manager
        void setSlot(uint32_t n, uint32_t id, uint32_t flags)
        {
            const uint32_t s = kMgr + kSlotBase + n * kSlotStride;
            W32(s + kSlotId, id);
            W32(s + kSlotFlags, flags);
        }

        void testSlotManager()
        {
            installArena();
            GA2T_CHECK(kData_SlotMgr_2b68e0 == kListedMgr);
            W32(kData_SlotMgr_2b68e0, kMgr);

            // C03566: any of the four words at +0x5c + 0xa0 * i that names a flagged slot
            fill(kObj, 0x400, 0);
            fill(kMgr, 0x400, 0);
            GA2T_CHECK(Game_AnySlot5CFlagSet(gptr<void>(kObj)) == 0u);
            setSlot(2, 0x302, 1);
            setSlot(1, 0x201, 0); // not flagged
            setSlot(3, 0x403, 3); // flagged (bit 0 with bit 1)
            W32(kObj + 0x5C + 0xA0 * 0, 0x201);
            GA2T_CHECK(Game_AnySlot5CFlagSet(gptr<void>(kObj)) == 0u);
            W32(kObj + 0x5C + 0xA0 * 1, 0x999); // slot 0x99 is out of range
            W32(kObj + 0x5C + 0xA0 * 2, 0x102); // slot 2 holds another id
            GA2T_CHECK(Game_AnySlot5CFlagSet(gptr<void>(kObj)) == 0u);
            W32(kObj + 0x5C + 0xA0 * 3, 0x403);
            GA2T_CHECK(Game_AnySlot5CFlagSet(gptr<void>(kObj)) == 1u);
            W32(kObj + 0x5C + 0xA0 * 3, 0);
            W32(kObj + 0x5C + 0xA0 * 2, 0x302);
            GA2T_CHECK(Game_AnySlot5CFlagSet(gptr<void>(kObj)) == 1u);
            W32(kObj + 0x5C + 0xA0 * 2, 0);
            W32(kObj + 0x5C + 0xA0 * 0, 0x403);
            GA2T_CHECK(Game_AnySlot5CFlagSet(gptr<void>(kObj)) == 1u);
            // a fifth word at +0x5c + 0x280 is not looked at
            W32(kObj + 0x5C + 0xA0 * 0, 0);
            W32(kObj + 0x5C + 0xA0 * 4, 0x403);
            GA2T_CHECK(Game_AnySlot5CFlagSet(gptr<void>(kObj)) == 0u);

            // C03617: the word at +0x84 (0x88 mugen-1 and eigou-2, 0xb0 eigou-1) names a slot to activate, then is cleared
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kRel = 0x84u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kRel = 0xB0u;
#else
            constexpr uint32_t kRel = 0x88u;
#endif
            fill(kObj, 0x400, 0);
            fill(kMgr, 0x400, 0);
            setSlot(1, 0x201, 1);
            W32(kObj + kRel, 0x201);
            Game_ReleaseSlot84(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kRel) == 0u);
            GA2T_CHECK(R32(kMgr + kSlotBase + kSlotStride + kSlotFlags) == 3u);
            GA2T_CHECK(R32(kMgr + kSlotBase + kSlotStride + kSlotFloat) == kEighth);
            // a word that names no slot is cleared too; the slot is left alone
            setSlot(1, 0x201, 1);
            W32(kObj + kRel, 0x777);
            Game_ReleaseSlot84(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kRel) == 0u);
            GA2T_CHECK(R32(kMgr + kSlotBase + kSlotStride + kSlotFlags) == 1u);
            // a zero word does nothing (no write at all)
            W32(kObj + kRel + 4, 0x1234u);
            Game_ReleaseSlot84(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kRel) == 0u && R32(kObj + kRel + 4) == 0x1234u);
            GA2T_CHECK(R32(kMgr + kSlotBase + kSlotStride + kSlotFlags) == 1u);
            // the other disc family's offset is not read
            W32(kObj + kRel, 0u);
            W32(kObj + (kRel == 0x84u ? 0x88u : 0x84u), 0x201);
            Game_ReleaseSlot84(gptr<void>(kObj));
            GA2T_CHECK(R32(kMgr + kSlotBase + kSlotStride + kSlotFlags) == 1u);
        }

        // ------------------------------------------------------------------------------------------------ stream seek
        void testStreamSeek()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            installArena();
            GA2T_CHECK(kData_GamePtr_2cca6c == kListedGamePtr);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kLim = 0xB9Cu;
#else
            constexpr uint32_t kLim = 0xA90u;
#endif
            // self (kPtrCell) holds the stream struct pointer; the struct's +4 is the data start, +8 the position (the
            // table of words), +0x10 a counter; table word i + 1 is read by the table accessors
            struct Case
            {
                float f0;
                float limit;
                bool seeks;
            };
            const Case cases[] = {
                {1.0f, 2.0f, true}, {2.0f, 2.0f, true}, {2.5f, 2.0f, false}, {-3.0f, -3.0f, true}, {-1.0f, -3.0f, false},
                {0.0f, 100.0f, true}, {1.0e30f, 1.0e29f, false},
            };
            for (const Case &c : cases)
            {
                fill(kStream, 0x40, 0);
                fill(kTable, 0x40, 0);
                fill(kGame, 0x2000, 0);
                W32(kPtrCell, kStream);
                W32(kStream + 4, 0x00850000u);
                W32(kStream + 8, kTable);
                W32(kStream + 0x10, 0x77u);
                WF(kTable + 4, c.f0);
                W32(kTable + 8, 0x120u);
                W32(kData_GamePtr_2cca6c, kGame);
                WF(kGame + kLim, c.limit);
                GA2T_CHECK(Game_SeekStreamToTableWord1IfFloat0Le(gptr<uint32_t>(kPtrCell)) == 0u);
                if (c.seeks)
                {
                    GA2T_CHECK(R32(kStream + 0x10) == 0u);
                    GA2T_CHECK(R32(kStream + 8) == 0x00850000u + 0x120u);
                }
                else
                {
                    GA2T_CHECK(R32(kStream + 0x10) == 0x77u);
                    GA2T_CHECK(R32(kStream + 8) == kTable);
                }
                GA2T_CHECK(R32(kStream + 4) == 0x00850000u);
            }
            // a negative table word moves the position backward
            fill(kStream, 0x40, 0);
            W32(kPtrCell, kStream);
            W32(kStream + 4, 0x00850000u);
            W32(kStream + 8, kTable);
            WF(kTable + 4, 0.0f);
            W32(kTable + 8, 0xFFFFFFF0u);
            WF(kGame + kLim, 5.0f);
            GA2T_CHECK(Game_SeekStreamToTableWord1IfFloat0Le(gptr<uint32_t>(kPtrCell)) == 0u);
            GA2T_CHECK(R32(kStream + 8) == 0x00850000u - 0x10u);
#endif
        }

        // ------------------------------------------------------------------------------------------------ record fillers
        void testFillers()
        {
            installArena();
            // C03746: out +0xb (byte) and +0xc (word) from the words at +0x90/+0x94/+0x98 (+4 on eigou-1)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kW = 0x94u;
#else
            constexpr uint32_t kW = 0x90u;
#endif
            constexpr uint32_t kOut = 0x00811800u;
            // kind (the word at kW + 4) other than 2: both cleared
            fill(kObj, 0x200, 0);
            fill(kOut, 0x20, 0xEE);
            W32(kObj + kW, 0xABCD1234u);
            W32(kObj + kW + 4, 3u);
            W32(kObj + kW + 8, 0x76Cu);
            Game_FillFromWords90(gptr<void>(kObj), gptr<void>(kOut));
            GA2T_CHECK(R8(kOut + 0xB) == 0u && R32(kOut + 0xC) == 0u);
            GA2T_CHECK(allEqual(kOut, 0xB, 0xEE) && allEqual(kOut + 0x10, 0x10, 0xEE));
            // kind 2, third word 0x76c
            fill(kOut, 0x20, 0xEE);
            W32(kObj + kW + 4, 2u);
            Game_FillFromWords90(gptr<void>(kObj), gptr<void>(kOut));
            GA2T_CHECK(R8(kOut + 0xB) == 1u && R32(kOut + 0xC) == 0xABCD1234u);
            GA2T_CHECK(allEqual(kOut, 0xB, 0xEE) && allEqual(kOut + 0x10, 0x10, 0xEE));
            // kind 2, any other third word: the byte is 2
            fill(kOut, 0x20, 0xEE);
            W32(kObj + kW + 8, 0x76Du);
            Game_FillFromWords90(gptr<void>(kObj), gptr<void>(kOut));
            GA2T_CHECK(R8(kOut + 0xB) == 2u && R32(kOut + 0xC) == 0xABCD1234u);
            W32(kObj + kW + 8, 0x1076Cu); // only the whole word matters
            Game_FillFromWords90(gptr<void>(kObj), gptr<void>(kOut));
            GA2T_CHECK(R8(kOut + 0xB) == 2u);
            // kind 0 / negative also clear
            W32(kObj + kW + 4, 0u);
            Game_FillFromWords90(gptr<void>(kObj), gptr<void>(kOut));
            GA2T_CHECK(R8(kOut + 0xB) == 0u && R32(kOut + 0xC) == 0u);
            W32(kObj + kW, 0x55u);
            W32(kObj + kW + 4, 0xFFFFFFFEu);
            Game_FillFromWords90(gptr<void>(kObj), gptr<void>(kOut));
            GA2T_CHECK(R8(kOut + 0xB) == 0u && R32(kOut + 0xC) == 0u);

            // C04020: subtract an amount from the word at +0x10; the amount from the halfword at rec + 0xa
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kHalf = 0x5Eu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kHalf = 0x9Eu;
#else
            constexpr uint32_t kHalf = 0x6Au;
#endif
            struct SubCase
            {
                int32_t flag;
                uint32_t kind;
                int32_t half;
                int32_t start;
                int32_t want;
            };
            const SubCase subs[] = {
                {0, 1, 7, 100, 93},          // kind 1: the halfword
                {0, 1, -7, 100, 107},        // signed halfword
                {0, 1, -32768, 100, 100 + 32768},
                {0, 1, 32767, -5, -5 - 32767},
                {0, 0, 7, 100, 100},         // kind 0: nothing
                {0, 2, 7, 100, 99},          // kinds 2 and 3: one
                {0, 3, 7, 100, 99},
                {0, 4, 7, 100, 100},         // 4 and up: nothing
                {0, 0xFFFF, 7, 100, 100},
                {0, 3, 7, INT32_MIN, INT32_MAX}, // wraps in 32 bits
                {1, 1, 7, 100, 100},         // flag set: nothing
                {-1, 2, 7, 100, 100},
                {5, 1, 7, 100, 100},
            };
            for (const SubCase &c : subs)
            {
                fill(kObj, 0x40, 0);
                fill(kRecA, 0x100, 0);
                W32(kObj + 0x10, static_cast<uint32_t>(c.start));
                W16(kRecA + 0xA, static_cast<uint16_t>(c.kind));
                W16(kRecA + kHalf, static_cast<uint16_t>(c.half));
                // the halfwords of the other discs' offsets must not be used
                for (uint32_t other : {0x5Eu, 0x6Au, 0x9Eu})
                    if (other != kHalf)
                        W16(kRecA + other, 0x1111);
                Game_SubtractFromWord10(gptr<void>(kObj), c.flag, gptr<void>(kRecA));
                GA2T_CHECK(R32(kObj + 0x10) == static_cast<uint32_t>(c.want));
                GA2T_CHECK(R32(kObj + 0xC) == 0u && R32(kObj + 0x14) == 0u);
            }
            // the halfword of the wrong offset on this disc is not used: only +kHalf matters for kind 1
            fill(kObj, 0x40, 0);
            fill(kRecA, 0x100, 0);
            W32(kObj + 0x10, 50);
            W16(kRecA + 0xA, 1);
            W16(kRecA + 0x5E, 3);
            W16(kRecA + 0x6A, 4);
            W16(kRecA + 0x9E, 5);
            Game_SubtractFromWord10(gptr<void>(kObj), 0, gptr<void>(kRecA));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(R32(kObj + 0x10) == 47u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R32(kObj + 0x10) == 45u);
#else
            GA2T_CHECK(R32(kObj + 0x10) == 46u);
#endif
        }

        // ------------------------------------------------------------------------------------------------ parameter store
        // the decompiler's structure of cluster C03790, written independently (values, not the listing's registers)
        struct Model
        {
            uint32_t b0, b4, b8, bc, c0, c4;
            int ret;
        };
        Model model(uint32_t oldBc, int32_t kind, int32_t count, const int32_t *p)
        {
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t mask = 7u;
            const int32_t lim = 200;
#else
            const uint32_t mask = 3u;
            const int32_t lim = 100;
#endif
            Model m{};
            m.bc = oldBc;
            if (count < 1)
            {
                m.ret = 4;
                return m;
            }
            const int s = kind == 0x56 ? 1 : 0;
            int32_t first = p[s];
            int32_t second = (s + 1 < count) ? p[s + 1] : -1;
            int32_t lastv = lim;
            if (s + 3 < count)
            {
                lastv = p[s + 3];
                if (lastv < 0)
                    lastv = 0;
                else if (lastv > lim)
                    lastv = lim;
            }
            m.b0 = first < 0 ? static_cast<uint32_t>(first) : (static_cast<uint32_t>(first) & 0xFFFFu);
            m.b8 = first < 0 ? 0u : ((static_cast<uint32_t>(first) >> 16) & 0xFFu);
            m.b4 = static_cast<uint32_t>(second);
            m.c4 = static_cast<uint32_t>(lastv);
            uint32_t mode = kind == 0x56 ? static_cast<uint32_t>(p[0]) : (kind == 0x14 ? 2u : 0u);
            if ((oldBc & mask) == 3u)
            {
                if ((mode & mask) != 0u)
                    m.bc = mode;
            }
            else
                m.bc = mode;
            m.c0 = (s + 2 < count) ? static_cast<uint32_t>(p[s + 2]) : 0xFFFFFFFFu;
            m.ret = 0;
            return m;
        }

        void testParams()
        {
            installArena();
            Rng rng(0x7011);
            const int32_t kinds[] = {0x56, 0x14, 0, 1, 0x55, -1};
            int cases = 0;
            for (int iter = 0; iter < 4000; ++iter)
            {
                const int32_t kind = kinds[rng.below(6)];
                const int32_t count = static_cast<int32_t>(rng.below(8)) - 1; // -1 .. 6
                int32_t p[8];
                for (int i = 0; i < 8; ++i)
                {
                    switch (rng.below(5))
                    {
                    case 0: p[i] = static_cast<int32_t>(rng.below(300)); break;
                    case 1: p[i] = -static_cast<int32_t>(rng.below(300)) - 1; break;
                    case 2: p[i] = static_cast<int32_t>(rng.below(4)); break;
                    case 3: p[i] = static_cast<int32_t>(rng.next() << 8 | rng.below(256)); break;
                    default: p[i] = static_cast<int32_t>(rng.next()); break;
                    }
                }
                const uint32_t oldBc = (rng.below(3) == 0) ? rng.below(16) : rng.next();
                fill(kObj, 0x100, 0x5A);
                for (int i = 0; i < 8; ++i)
                    W32(kStream + 4 * i, static_cast<uint32_t>(p[i]));
                W32(kObj + 0xBC, oldBc);
                const Model m = model(oldBc, kind, count, p);
                const int32_t r = Game_StoreEventParams(gptr<void>(kObj), 0xDEADu, 0xBEEFu, kind, count, gptr<uint32_t>(kStream));
                GA2T_CHECK(r == m.ret);
                if (m.ret == 4)
                {
                    GA2T_CHECK(allEqual(kObj, 0xBC, 0x5A) && R32(kObj + 0xBC) == oldBc && allEqual(kObj + 0xC0, 0x40, 0x5A));
                }
                else
                {
                    GA2T_CHECK(R32(kObj + 0xB0) == m.b0);
                    GA2T_CHECK(R32(kObj + 0xB4) == m.b4);
                    GA2T_CHECK(R32(kObj + 0xB8) == m.b8);
                    GA2T_CHECK(R32(kObj + 0xBC) == m.bc);
                    GA2T_CHECK(R32(kObj + 0xC0) == m.c0);
                    GA2T_CHECK(R32(kObj + 0xC4) == m.c4);
                    GA2T_CHECK(allEqual(kObj, 0xB0, 0x5A) && allEqual(kObj + 0xC8, 0x38, 0x5A));
                }
                ++cases;
            }
            GA2T_CHECK(cases == 4000);

            // hand-checked cases (kind 0x56 reads the array from element 1 on, element 0 is the mode)
            const int32_t a[8] = {2, 0x00A5BEEF, 7, 150, 250, 0, 0, 0};
            fill(kObj, 0x100, 0);
            for (int i = 0; i < 8; ++i)
                W32(kStream + 4 * i, static_cast<uint32_t>(a[i]));
            GA2T_CHECK(Game_StoreEventParams(gptr<void>(kObj), 0, 0, 0x56, 5, gptr<uint32_t>(kStream)) == 0);
            GA2T_CHECK(R32(kObj + 0xB0) == 0xBEEFu);        // low 16 bits of 0xa5beef
            GA2T_CHECK(R32(kObj + 0xB8) == 0xA5u);          // bits 16..23
            GA2T_CHECK(R32(kObj + 0xB4) == 7u);             // second value
            GA2T_CHECK(R32(kObj + 0xC0) == 150u);           // third value
            GA2T_CHECK(R32(kObj + 0xBC) == 2u);             // the mode: arr[0]
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R32(kObj + 0xC4) == 200u);           // 250 clamped to 200
#else
            GA2T_CHECK(R32(kObj + 0xC4) == 100u);           // 250 clamped to 100
#endif
            // kind 0x14: mode 2 from the kind; short array: defaults
            fill(kObj, 0x100, 0);
            GA2T_CHECK(Game_StoreEventParams(gptr<void>(kObj), 0, 0, 0x14, 1, gptr<uint32_t>(kStream)) == 0);
            GA2T_CHECK(R32(kObj + 0xB0) == 2u && R32(kObj + 0xB8) == 0u);
            GA2T_CHECK(R32(kObj + 0xB4) == 0xFFFFFFFFu && R32(kObj + 0xC0) == 0xFFFFFFFFu);
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R32(kObj + 0xC4) == 200u);
#else
            GA2T_CHECK(R32(kObj + 0xC4) == 100u);
#endif
            GA2T_CHECK(R32(kObj + 0xBC) == 2u);
            // a mode with the low bits 3 is only replaced by a mode that has some of them set
            W32(kObj + 0xBC, 3u);
            GA2T_CHECK(Game_StoreEventParams(gptr<void>(kObj), 0, 0, 0x55, 1, gptr<uint32_t>(kStream)) == 0); // mode 0
            GA2T_CHECK(R32(kObj + 0xBC) == 3u);
            GA2T_CHECK(Game_StoreEventParams(gptr<void>(kObj), 0, 0, 0x14, 1, gptr<uint32_t>(kStream)) == 0); // mode 2
            GA2T_CHECK(R32(kObj + 0xBC) == 2u);
            // the width of the mask: low bits 3 with bit 2 set are 7 on eigou-1 (not "3") and the old mode is kept or replaced
            W32(kObj + 0xBC, 7u);
            GA2T_CHECK(Game_StoreEventParams(gptr<void>(kObj), 0, 0, 0x55, 1, gptr<uint32_t>(kStream)) == 0); // mode 0
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(R32(kObj + 0xBC) == 0u);             // 7 & 7 is not 3: replaced
#else
            GA2T_CHECK(R32(kObj + 0xBC) == 7u);             // 7 & 3 is 3: kept
#endif
            // count <= 0 returns 4 and writes nothing
            fill(kObj, 0x100, 0x5A);
            GA2T_CHECK(Game_StoreEventParams(gptr<void>(kObj), 1, 2, 0x56, 0, gptr<uint32_t>(kStream)) == 4);
            GA2T_CHECK(allEqual(kObj, 0x100, 0x5A));
            GA2T_CHECK(Game_StoreEventParams(gptr<void>(kObj), 1, 2, 0x56, -3, gptr<uint32_t>(kStream)) == 4);
            GA2T_CHECK(allEqual(kObj, 0x100, 0x5A));
        }

        int runW11All()
        {
            const int before = counters().failures;
            testFlagsAndBits();
            testAccessors();
            testListedKeys();
            testWordA0();
            testSlotTables();
            testSlotManager();
            testStreamSeek();
            testFillers();
            testParams();
            return counters().failures - before;
        }
    } // namespace

    int runW11()
    {
        return runW11All();
    }
    GA2T_REGISTER(runW11);
} // namespace tests
GA2_END_DISC_NS

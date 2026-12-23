// Art-free tests of the wave t64 natives (compiled once per disc): the slot / stream routines C02821, C02852 and C02789 and the
// small routines C04169, C04172, C01191, C01801, C01658 and C06946. Expected values are worked out from the instruction listings
// (dossiers), not from the sources under test; the per-disc numbers below are the listings' offsets.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t29.h"
#include "ga2/data_addr_wave_t64.h"
#include "test_support.h"
#include "w_strtod_env.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        struct CtxGuard
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        [[maybe_unused]] void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kBlock = 0x00802000u, kHolder = 0x00900000u;

        // self -> inner -> block: the bytes 0 and 1 (Common_GetIndexedByte2 / 2B) are at block + 2 and + 3, the table floats 0, 1, 2
        // at block + 4, + 8, + 0xc
        void seedStream(int8_t b0, int8_t b1)
        {
            W32(kSelf, kInner);
            W32(kInner + 8, kBlock);
            W8(kBlock + 2, static_cast<uint8_t>(b0));
            W8(kBlock + 3, static_cast<uint8_t>(b1));
            W32(kData_Holder_t64, kHolder);
        }
    }

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02821
    int runW64SlotWord204()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u, kSlotC = 0x00912000u;
        constexpr uint32_t kTable = 0x178; // the table of the holder (Game_GetTableWord174 on eigou-1)
        // slots 2 (A), 3 (B), 4 (C) of the table; the holder word +0x5f4 is 4; the neighbouring word +0x5fc (the C02822 offset) is 3
        auto base = [&](int8_t b0, int8_t b1, uint32_t alive, uint32_t cap, uint32_t word200) {
            installArena();
            beginCtx();
            seedStream(b0, b1);
            W32(kHolder + 0x5F4, 4u);
            W32(kHolder + 0x5FC, 3u);
            W32(kHolder + kTable + 4 * 2, kSlotA);
            W32(kHolder + kTable + 4 * 3, kSlotB);
            W32(kHolder + kTable + 4 * 4, kSlotC);
            for (uint32_t s : {kSlotA, kSlotB, kSlotC})
            {
                W32(s + 0x3EC, alive);
                W32(s + 0x208, cap);
                W32(s + 0x200, word200);
                W32(s + 0x204, 0x7777u);
            }
        };
        auto run = [&]() { return Game_SetSlotWord204FromPercentOfWord200_C02821(gptr<void>(kSelf)); };
        // the stored value: low 32 bits of byte1 * word, signed division by 100 (rounds toward zero)
        auto expect = [](int32_t b1, int32_t word) {
            const int64_t wide = static_cast<int64_t>(b1) * word;
            const int32_t low = static_cast<int32_t>(static_cast<uint32_t>(wide & 0xFFFFFFFFll));
            return static_cast<uint32_t>(low / 100);
        };
        const int8_t pcts[] = {0, 1, 50, 100, 127, -1, -50, -128};
        const int32_t words[] = {1000, 1, 0, -50, 99, 0x7FFFFFFF, static_cast<int32_t>(0x80000000u), 123456789, -1};
        for (int8_t pct : pcts)
            for (int32_t word : words)
            {
                base(2, pct, 1u, 7u, static_cast<uint32_t>(word));
                GA2T_CHECK(run() == 0u);
                GA2T_CHECK(R32(kSlotA + 0x204) == expect(pct, word));
                GA2T_CHECK(R32(kSlotB + 0x204) == 0x7777u && R32(kSlotC + 0x204) == 0x7777u);
            }
        // byte 0 selects the slot (3 = slot B)
        base(3, 50, 1u, 7u, 1000u);
        GA2T_CHECK(run() == 0u && R32(kSlotB + 0x204) == 500u && R32(kSlotA + 0x204) == 0x7777u);
        // a negative byte 0 takes the holder word +0x5f4 (4 = slot C), not +0x5fc (3)
        base(-1, 50, 1u, 7u, 1000u);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x204) == 500u && R32(kSlotB + 0x204) == 0x7777u && R32(kSlotA + 0x204) == 0x7777u);
        base(-128, 50, 1u, 7u, 1000u);
        W32(kHolder + 0x5F4, 2u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x204) == 500u);
        // ... only when that word is positive
        base(-1, 50, 1u, 7u, 1000u); W32(kHolder + 0x5F4, 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x204) == 0x7777u && R32(kSlotB + 0x204) == 0x7777u);
        base(-1, 50, 1u, 7u, 1000u); W32(kHolder + 0x5F4, 0xFFFFFFFDu);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x204) == 0x7777u && R32(kSlotB + 0x204) == 0x7777u && R32(kSlotA + 0x204) == 0x7777u);
        // slot missing / not alive / cap word not positive
        base(2, 50, 1u, 7u, 1000u); W32(kHolder + kTable + 4 * 2, 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x204) == 0x7777u && R32(kSlotB + 0x204) == 0x7777u);
        base(2, 50, 0u, 7u, 1000u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x204) == 0x7777u);
        base(2, 50, 0x80000000u, 7u, 1000u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x204) == 500u);
        base(2, 50, 1u, 0u, 1000u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x204) == 0x7777u);
        base(2, 50, 1u, 0xFFFFFFF9u, 1000u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x204) == 0x7777u);
        base(2, 50, 1u, 0x80000000u, 1000u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x204) == 0x7777u);
        base(2, 50, 1u, 0x7FFFFFFFu, 1000u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x204) == 500u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64SlotWord204);
#endif

    // ------------------------------------------------------------------------------------------------ C02852
    int runW64StoreTableFloats()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kOutPtr = 0x00920000u, kOutBlock = 0x00921000u, kRecord = 0x00922000u;
        // the listing's holder byte offset (zettai / mugen-2 0x544, mugen-1 / eigou-2 0x554, eigou-1 0x5fc)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kByteOff = 0x5FC;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kByteOff = 0x554;
#else
        constexpr uint32_t kByteOff = 0x544;
#endif
        constexpr uint32_t kF0 = 0x3F800000u, kF1 = 0xC0490FDBu, kF2 = 0x80000000u; // 1.0, -pi, -0.0
        auto base = [&](int8_t b0, uint8_t holderByte) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kBlock + 4, kF0);
            W32(kBlock + 8, kF1);
            W32(kBlock + 12, kF2);
            // decoy bytes at the other discs' offsets and the neighbouring words
            for (uint32_t off : {0x544u, 0x554u, 0x5FCu, 0x540u, 0x558u, 0x5F8u, 0x600u})
                W8(kHolder + off, 0x33u);
            W8(kHolder + kByteOff, holderByte);
            W32(kData_Ptr_Output_t64, kOutPtr);
            W32(kOutPtr + 0xC, kOutBlock);
            W32(kOutBlock + 0x10, kRecord);
            W32(kOutBlock + 0x14, kRecord + 0x1000u);
            for (uint32_t off : {0x15Cu, 0x160u, 0x164u, 0x16Cu, 0x170u, 0x174u, 0x178u, 0x17Cu})
                W32(kRecord + off, 0xA5A5A5A5u);
        };
        auto check = [&](uint32_t word) {
            return R32(kRecord + 0x160) == word && R32(kRecord + 0x170) == kF0 && R32(kRecord + 0x174) == kF1 &&
                   R32(kRecord + 0x178) == kF2 && R32(kRecord + 0x15C) == 0xA5A5A5A5u && R32(kRecord + 0x164) == 0xA5A5A5A5u &&
                   R32(kRecord + 0x16C) == 0xA5A5A5A5u && R32(kRecord + 0x17C) == 0xA5A5A5A5u;
        };
        auto run = [&]() { return Game_StoreTableFloatsToOutputRecord_C02852(gptr<void>(kSelf)); };
        for (int8_t b : {0, 1, 5, 127})
        {
            base(b, 0x80u);
            GA2T_CHECK(run() == 0u && check(static_cast<uint32_t>(b)));
        }
        // a negative byte 0 is replaced by the signed holder byte
        base(-1, 0x05u);
        GA2T_CHECK(run() == 0u && check(5u));
        base(-128, 0xFFu);
        GA2T_CHECK(run() == 0u && check(0xFFFFFFFFu));
        base(-5, 0x80u);
        GA2T_CHECK(run() == 0u && check(0xFFFFFF80u));
        base(-1, 0x7Fu);
        GA2T_CHECK(run() == 0u && check(0x7Fu));
        base(-1, 0x00u);
        GA2T_CHECK(run() == 0u && check(0u));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64StoreTableFloats);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02789
    int runW64FillAndStartCg()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kOther = 0x00930000u, kMgr = 0x00940000u, kObjA = 0x00950000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kMgrOff = 0x500; // the listing's holder word (+0x460 on mugen-1 / eigou-2)
        constexpr uint32_t kDecoyOff = 0x460;
#else
        constexpr uint32_t kMgrOff = 0x460;
        constexpr uint32_t kDecoyOff = 0x500;
#endif
        auto entryAddr = [](int32_t b) { return kOther + 0x10u + 4u * static_cast<uint32_t>(b); };
        auto base = [&](int8_t b0) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + kMgrOff, kMgr);
            W32(kHolder + kDecoyOff, 0x00BAD000u);
            W32(kHolder + 0x458, 0x00BAD000u);
            // the object: kind 0, flags with bit 1 set, words +0x70 / +0x74 set (Cg_Start mode 1: bit 1 cleared, bits 0 and 29 set,
            // t = 0.0 stored at +0x74 and 0 at +0x70)
            W32(kObjA + 8, 0u);
            W32(kObjA + 0x10, 2u);
            W32(kObjA + 0x70, 0x77u);
            W32(kObjA + 0x74, 0x78u);
            W32(entryAddr(b0), kObjA);
            W32(kOther + 0x6C, 0xA5A5A5A5u);
            W32(kOther + 0xB0, 0xA5A5A5A5u);
            W32(entryAddr(b0), kObjA);
        };
        auto started = [&]() { return R32(kObjA + 0x10) == 0x20000001u && R32(kObjA + 0x74) == 0u && R32(kObjA + 0x70) == 0u; };
        auto untouchedObj = [&]() { return R32(kObjA + 0x10) == 2u && R32(kObjA + 0x74) == 0x78u && R32(kObjA + 0x70) == 0x77u; };
        auto run = [&]() { return Game_FillOnesAndStartCgOfTableEntry_C02789(gptr<void>(kSelf), gptr<void>(kOther)); };
        base(3);
        GA2T_CHECK(run() == 0u && started());
        for (uint32_t off = 0x70; off <= 0xAC; off += 4)
            GA2T_CHECK(R32(kOther + off) == 1u);
        GA2T_CHECK(R32(kOther + 0x6C) == 0xA5A5A5A5u && R32(kOther + 0xB0) == 0xA5A5A5A5u);
        // no entry: nothing started, the words are filled anyway
        base(3); W32(entryAddr(3), 0u);
        GA2T_CHECK(run() == 0u && untouchedObj());
        for (uint32_t off = 0x70; off <= 0xAC; off += 4)
            GA2T_CHECK(R32(kOther + off) == 1u);
        // byte 24: its table word is other + 0x70, which the fill has set to 1: Cg_Start runs on the object at address 1
        base(24);
        W32(1u + 8u, 0u); W32(1u + 0x10, 0u);
        GA2T_CHECK(run() == 0u && R32(kOther + 0x70) == 1u && untouchedObj() && R32(1u + 0x10) == 0x20000001u);
        // byte 39: the last table word inside the filled range (other + 0xac)
        base(39);
        W32(1u + 8u, 0u); W32(1u + 0x10, 0u);
        GA2T_CHECK(run() == 0u && R32(kOther + 0xAC) == 1u && R32(1u + 0x10) == 0x20000001u && untouchedObj());
        // byte 40: other + 0xb0 is outside the filled range and keeps its entry
        base(40);
        GA2T_CHECK(run() == 0u && started());
        base(-1);
        GA2T_CHECK(run() == 0u && started());
        base(-128);
        GA2T_CHECK(run() == 0u && started());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64FillAndStartCg);
#endif

    // ------------------------------------------------------------------------------------------------ C04169
    int runW64ThumbnailBlockBytes()
    {
        CtxGuard guard;
        const int before = counters().failures;
        installArena();
        beginCtx();
        // independent model: the image size of the format's low three bits, the header and the second image of the listing
        auto image = [](uint32_t fmt, int32_t w, int32_t h) -> int32_t {
            switch (fmt & 7u)
            {
            case 0: return w * h * 4;
            case 1: return w * h * 3;
            case 2: return w * h * 2;
            case 3: return w * h;
            case 4: return ((w + 1) / 2) * h;
            default: return 0;
            }
        };
        auto model = [&](int64_t fmt, int32_t w, int32_t h) {
            int header = 0x1C, second = 0;
            if (fmt == 0x13 || fmt == 0x1B)
                second = 0x400;
            if (fmt == 0x14 || fmt == 0x2C || fmt == 0x24)
                second = 0x40;
            if (second != 0)
                header = 0x30;
            return static_cast<int32_t>(((header + 0xF) & 0x70) + image(static_cast<uint32_t>(fmt), w, h) + second);
        };
        const int64_t formats[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0x13, 0x14, 0x1B, 0x24, 0x2C, 0x12, 0x15, 0x1A, 0x1C, 0x23, 0x25, 0x2B, 0x2D, 0x10, -1, 0x40};
        const int32_t sizes[][2] = {{0, 0}, {1, 1}, {16, 16}, {64, 32}, {17, 9}, {256, 256}, {5, 0}, {3, 7}};
        for (int64_t fmt : formats)
            for (const auto &s : sizes)
                GA2T_CHECK(Game_ThumbnailBlockBytes_C04169(fmt, s[0], s[1]) == model(fmt, s[0], s[1]));
        // spot values worked out by hand from the listing: header 0x1c -> 0x2b & 0x70 = 0x20, 0x30 -> 0x3f & 0x70 = 0x30
        GA2T_CHECK(Game_ThumbnailBlockBytes_C04169(0x13, 8, 8) == 0x30 + 8 * 8 + 0x400);
        GA2T_CHECK(Game_ThumbnailBlockBytes_C04169(0x14, 8, 8) == 0x30 + 32 + 0x40); // format 4: ((8 + 1) >> 1) * 8 = 32
        GA2T_CHECK(Game_ThumbnailBlockBytes_C04169(0, 8, 8) == 0x20 + 8 * 8 * 4);
        // the format is compared as a whole register: bit 32 set makes it a different format, but Axl_ImageBytes sees the low word
        GA2T_CHECK(Game_ThumbnailBlockBytes_C04169(0x100000013ll, 8, 8) == 0x20 + 8 * 8);
        GA2T_CHECK(Game_ThumbnailBlockBytes_C04169(0x10000001Bll, 4, 4) == 0x20 + 16);
        GA2T_CHECK(Game_ThumbnailBlockBytes_C04169(static_cast<int64_t>(0xFFFFFFFF00000024ull), 4, 4) == 0x20 + 8); // low word 0x24: format 4, ((4 + 1) >> 1) * 4
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64ThumbnailBlockBytes);

    // ------------------------------------------------------------------------------------------------ C04172
    int runW64ArmListEntry()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kEntry = 0x00800000u, kHead = 0x00810000u, kNode = 0x00811000u;
        auto base = [&](uint32_t node) {
            installArena();
            beginCtx();
            for (uint32_t off = 0; off < 0x80; off += 4)
                W32(kEntry + off, 0xA5A5A5A5u);
            W32(kEntry + 0x48, 0u);
            W32(kEntry + 0x4C, kHead);
            W32(kEntry + 0x50, node);
            // the list: head and one node with key 5 (no flags, kind 0)
            W32(kHead, kNode);
            W32(kHead + 4, kNode);
            W32(kNode, kHead);
            W32(kNode + 4, kHead);
            W32(kNode + 0xC, 5u);
            W32(kNode + 8, 0u);
            W32(kNode + 0x10, 2u);
        };
        auto armed = [&](uint32_t w58, uint32_t lim, uint32_t w60, uint32_t w64) {
            return R32(kEntry + 0x58) == w58 && R32(kEntry + 0x5C) == lim && R32(kEntry + 0x60) == w60 && R32(kEntry + 0x64) == w64 &&
                   R32(kEntry + 0x48) == 1u;
        };
        auto untouched = [&]() {
            for (uint32_t off : {0x44u, 0x54u, 0x58u, 0x5Cu, 0x60u, 0x64u, 0x68u})
                if (R32(kEntry + off) != 0xA5A5A5A5u)
                    return false;
            return true;
        };
        auto run = [&](uint32_t key, uint32_t w58, uint64_t limit, uint32_t w60, uint32_t w64) {
            return Game_ArmListEntry_C04172(gptr<void>(kEntry), key, w58, limit, w60, w64);
        };
        // no node: only the stores
        base(0u);
        GA2T_CHECK(run(9u, 0x11u, 0x4F30u, 0x22u, 0x33u) == 1u && armed(0x11u, 0x4F30u, 0x22u, 0x33u));
        GA2T_CHECK(R32(kNode + 0xC) == 5u && R32(kNode + 0x10) == 2u && R32(kEntry + 0x44) == 0xA5A5A5A5u);
        base(0u);
        GA2T_CHECK(run(9u, 0x11u, 0u, 0x22u, 0x33u) == 1u && armed(0x11u, 0u, 0x22u, 0x33u));
        // the limit is a whole register: above 0x4f30 nothing happens (also with only upper bits set)
        for (uint64_t limit : {0x4F31ull, 0x7FFFFFFFull, 0x80000000ull, 0xFFFFFFFFull, 0x100000000ull, 0x100000010ull, 0xFFFFFFFFFFFFFFF0ull,
                               0x8000000000000000ull})
        {
            base(kNode);
            GA2T_CHECK(run(9u, 0x11u, limit, 0x22u, 0x33u) == 0u && untouched());
            GA2T_CHECK(R32(kNode + 0xC) == 5u && R32(kNode + 0x10) == 2u && R32(kEntry + 0x48) == 0u);
        }
        // already armed
        base(kNode); W32(kEntry + 0x48, 1u);
        GA2T_CHECK(run(9u, 0x11u, 5u, 0x22u, 0x33u) == 0u && untouched() && R32(kNode + 0xC) == 5u);
        base(kNode); W32(kEntry + 0x48, 0x80000000u);
        GA2T_CHECK(run(9u, 0x11u, 5u, 0x22u, 0x33u) == 0u && untouched());
        // a node: re-sorted with the new key and made visible (bit 29 of its flags)
        base(kNode);
        GA2T_CHECK(run(9u, 0x44u, 0x1234u, 0x55u, 0x66u) == 1u && armed(0x44u, 0x1234u, 0x55u, 0x66u));
        GA2T_CHECK(R32(kNode + 0xC) == 9u && R32(kNode + 0x10) == 0x20000002u);
        base(kNode);
        GA2T_CHECK(run(2u, 0x44u, 0x1234u, 0x55u, 0x66u) == 1u && armed(0x44u, 0x1234u, 0x55u, 0x66u));
        GA2T_CHECK(R32(kNode + 0xC) == 2u && R32(kNode + 0x10) == 0x20000002u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64ArmListEntry);

    // ------------------------------------------------------------------------------------------------ C01191
    int runW64CommitPendingNode()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kObj = 0x00800000u;
        // the node pool of Common_PoolPushNode_C00038 and the tag of C00195 (its entry - 0x20), as in the C03530 release test
        constexpr uint32_t pool = ((GA2_DISC) == 0 ? 0x2b6490u : (GA2_DISC) == 1 ? 0x2d2990u : (GA2_DISC) == 2 ? 0x2b7f90u : (GA2_DISC) == 3 ? 0x2e0a10u : 0x2d3a10u);
        constexpr uint32_t tag = ((GA2_DISC) == 0 ? 0x10b888u : (GA2_DISC) == 2 ? 0x10b908u : 0x10b8f0u);
        constexpr uint32_t n0 = 0xc02000u, n1 = 0xc02100u, kHeld = 0xc03000u, kPending = 0xc04000u;
        constexpr uint32_t kF54 = 0x7FC00001u, kF58 = 0x80000000u; // raw bit patterns (a NaN and -0.0)
        auto base = [&](uint32_t state, uint32_t pending, uint32_t held) {
            installArena();
            beginCtx();
            for (uint32_t off = 0; off < 0x80; off += 4)
                W32(kObj + off, 0xA5A5A5A5u);
            W32(kObj + 0, state);
            W32(kObj + 0x44, pending);
            W32(kObj + 0x48, held);
            W32(kObj + 0x50, 0x1234u);
            W32(kObj + 0x54, kF54);
            W32(kObj + 0x58, kF58);
            W32(pool + 8, n0);
            W32(n0 + 0x10, n1);
            W32(pool + 0xC, 0x5555u);
            W32(pool + 0x10, 1u);
            W32(pool + 0x14, 1u);
        };
        auto committed = [&](uint32_t pending) {
            return R32(kObj + 0) == 3u && R32(kObj + 0x48) == pending && R32(kObj + 0x44) == 0u && R32(kObj + 0x50) == 0u &&
                   R32(kObj + 0x5C) == kF54 && R32(kObj + 0x60) == kF58 && R32(kObj + 0x54) == kF54 && R32(kObj + 0x58) == kF58 &&
                   R32(kObj + 0x4C) == 0xA5A5A5A5u && R32(kObj + 0x64) == 0xA5A5A5A5u;
        };
        auto released = [&]() {
            return R32(n0 + 4) == tag && R32(n0 + 8) == kHeld && R32(n0 + 0xC) == 2u && R32(pool + 8) == n1 && R32(pool + 0xC) == n0 &&
                   R32(pool + 0x10) == 2u;
        };
        auto poolUntouched = [&]() { return R32(pool + 8) == n0 && R32(pool + 0xC) == 0x5555u && R32(pool + 0x10) == 1u; };
        // state 1, nothing held: no release
        base(1u, kPending, 0u);
        Game_CommitPendingNode_C01191(gptr<void>(kObj));
        GA2T_CHECK(committed(kPending) && poolUntouched());
        // state 1, a held node is released through the pool and replaced
        base(1u, kPending, kHeld);
        Game_CommitPendingNode_C01191(gptr<void>(kObj));
        GA2T_CHECK(committed(kPending) && released());
        // state 1 with no pending node: nothing changes
        base(1u, 0u, kHeld);
        Game_CommitPendingNode_C01191(gptr<void>(kObj));
        GA2T_CHECK(R32(kObj + 0) == 1u && R32(kObj + 0x44) == 0u && R32(kObj + 0x48) == kHeld && R32(kObj + 0x50) == 0x1234u &&
                   R32(kObj + 0x5C) == 0xA5A5A5A5u && R32(kObj + 0x60) == 0xA5A5A5A5u && poolUntouched());
        // state 2: committed even without a pending node (the held node is replaced by zero)
        base(2u, kPending, kHeld);
        Game_CommitPendingNode_C01191(gptr<void>(kObj));
        GA2T_CHECK(committed(kPending) && released());
        base(2u, 0u, kHeld);
        Game_CommitPendingNode_C01191(gptr<void>(kObj));
        GA2T_CHECK(committed(0u) && released());
        base(2u, kPending, 0u);
        Game_CommitPendingNode_C01191(gptr<void>(kObj));
        GA2T_CHECK(committed(kPending) && poolUntouched());
        // every other state does nothing
        for (uint32_t state : {0u, 3u, 4u, 0xFFFFFFFFu, 0x80000001u, 0x100u})
        {
            base(state, kPending, kHeld);
            Game_CommitPendingNode_C01191(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + 0) == state && R32(kObj + 0x44) == kPending && R32(kObj + 0x48) == kHeld && R32(kObj + 0x50) == 0x1234u &&
                       R32(kObj + 0x5C) == 0xA5A5A5A5u && poolUntouched());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64CommitPendingNode);

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C01801
    int runW64CountUnskippedPostEffectEntries()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kObject = 0x00840000u, kEntries = 0x00850000u, kRing = 0u;
        constexpr uint32_t kStride = 0x24u;
        // the entries kFirst .. kFirst + 15 get the flag bytes 0 .. 15, the weights 5; the scores pick kFirst as the start of the
        // range (the highest score not above threshold 4 of the selection 1)
        constexpr uint32_t kFirst = 2u, kCount = 18u;
        auto base = [&](uint16_t weight) {
            installArena();
            beginCtx();
            W32(kData_Thresholds_C01799 + 4u, 4u);
            W32(kObject + 0xC, kEntries);
            W32(kObject + 0x10, kEntries + kCount * kStride);
            for (uint32_t i = 0; i < kCount; ++i)
            {
                const uint32_t entry = kEntries + i * kStride;
                const uint8_t score = i == kFirst ? 3u : (i < kFirst ? 1u : 2u);
                W8(entry + 0x1F, score);
                *reinterpret_cast<uint16_t *>(mem(entry + 0x1C)) = weight;
                W8(entry + 0x20, i < kFirst ? 0xFFu : static_cast<uint8_t>(i - kFirst));
            }
        };
        // Game_SelectPostEffectEntryRange_C01799 clears bit 3 of the flags of the range (ring 0); the listing then counts the
        // records with not (bit 0 and bit 2) and not bit 3
        auto expected = [&]() {
            int32_t n = 0;
            for (uint32_t i = kFirst; i < kCount; ++i)
            {
                const uint32_t f = (i - kFirst) & ~8u;
                if (!((f & 1u) && (f & 4u)) && !(f & 8u))
                    ++n;
            }
            return n;
        };
        GA2T_CHECK(expected() == 12);
        base(5u);
        GA2T_CHECK(Game_CountUnskippedPostEffectEntries_C01801(gptr<void>(kObject), 1u, kRing) == 12);
        // the entries before the range keep their flags
        GA2T_CHECK(*mem(kEntries + 0x20) == 0xFFu && *mem(kEntries + kStride + 0x20) == 0xFFu);
        // a zero kept weight and no kept record with bit 1 make C01799 return 0 (its sum): nothing is counted although the range
        // holds records that would count (flags 0)
        base(0u);
        for (uint32_t i = kFirst; i < kCount; ++i)
            W8(kEntries + i * kStride + 0x20, 0u);
        GA2T_CHECK(Game_CountUnskippedPostEffectEntries_C01801(gptr<void>(kObject), 1u, kRing) == 0);
        // a selection that is not below 6 (a whole register: bit 32 set) selects nothing
        base(5u);
        GA2T_CHECK(Game_CountUnskippedPostEffectEntries_C01801(gptr<void>(kObject), 0x100000001ull, kRing) == 0);
        GA2T_CHECK(Game_CountUnskippedPostEffectEntries_C01801(gptr<void>(kObject), 6u, kRing) == 0);
        // no entries
        base(5u);
        W32(kObject + 0x10, kEntries);
        GA2T_CHECK(Game_CountUnskippedPostEffectEntries_C01801(gptr<void>(kObject), 1u, kRing) == 0);
        // the ring path (a ring whose low pointer bits are zero, as in the C01799 test) sets bit 3 of a found record: three records,
        // the records 1 and 2 in the range; record 1 (flags 1) is found in the ring and so is skipped, record 2 (flags 2) is counted
        {
            constexpr uint32_t kEnt = 0x00860000u;
            installArena();
            beginCtx();
            W32(kData_Thresholds_C01799 + 4u, 4u);
            W32(kObject + 0xC, kEnt);
            W32(kObject + 0x10, kEnt + 3u * kStride);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t entry = kEnt + i * kStride;
                W32(entry, 0x100u + i);
                W32(entry + 4u, 0x200u + i);
                W32(entry + 0x1Cu, 7u + i * 2u);
                W8(entry + 0x1Fu, static_cast<uint8_t>(i == 0u ? 1u : 4u)); // no score above the threshold
                W8(entry + 0x20u, 0);
            }
            W8(kEnt + kStride + 0x20u, 1u);
            W8(kEnt + 2u * kStride + 0x20u, 2u);
            W32(0x84u, 0xFFFFFFFFu);
            W32(0x78u, 0x201u);
            W32(0x7Cu, 0x101u);
            GA2T_CHECK(Game_CountUnskippedPostEffectEntries_C01801(gptr<void>(kObject), 1u, 0x100000000ull) == 1);
            GA2T_CHECK(*mem(kEnt + kStride + 0x20u) == 9u && *mem(kEnt + 2u * kStride + 0x20u) == 2u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64CountUnskippedPostEffectEntries);
#endif

    // ------------------------------------------------------------------------------------------------ C01658
    int runW64IntMapGetValueOrInsert()
    {
        CtxGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTreeOff = 0x4C8;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kTreeOff = 0x428;
#else
        constexpr uint32_t kTreeOff = 0x420;
#endif
        constexpr uint32_t kMapSelf = 0x00800000u, kHeader = 0x00810000u, kBlock = 0x00a00000u;
        const uint32_t tree = kMapSelf + kTreeOff;
        // the tree: header word at tree + 4 (root +4, leftmost +8, rightmost +0xc), element count at tree + 8; node: colour +0,
        // parent +4, left +8, right +0xc, key +0x10, value +0x14 (the layout of the C01657 test)
        auto seed = [&]() {
            installArena();
            beginCtx();
            ::t36test::seedHeap(kData_Heap_Default, kBlock, 0x20000u);
            ::t36test::put32(tree + 4u, kHeader);
            ::t36test::put32(tree + 8u, 0u);
            ::t36test::put32(kHeader, 0u);
            ::t36test::put32(kHeader + 4u, 0u);
            ::t36test::put32(kHeader + 8u, kHeader);
            ::t36test::put32(kHeader + 0xCu, kHeader);
        };
        std::map<int32_t, uint32_t> model;
        // the tree holds exactly the model's entries in key order
        auto sameAsModel = [&]() {
            std::vector<std::pair<int32_t, uint32_t>> seen;
            std::function<void(uint32_t)> walk = [&](uint32_t n) {
                if (n == 0u)
                    return;
                walk(R32(n + 8));
                seen.push_back({static_cast<int32_t>(R32(n + 0x10)), R32(n + 0x14)});
                walk(R32(n + 0xC));
            };
            walk(R32(kHeader + 4));
            const std::vector<std::pair<int32_t, uint32_t>> want(model.begin(), model.end());
            return seen == want && R32(tree + 8) == model.size();
        };
        // read: an existing key gives its value; a missing key gives 0 and leaves a zero entry
        auto get = [&](int32_t key) {
            const uint32_t want = model.count(key) ? model[key] : 0u;
            model.emplace(key, 0u);
            GA2T_CHECK(Game_IntMapGetValueOrInsert_C01658(gptr<void>(kMapSelf), key) == want);
            GA2T_CHECK(sameAsModel());
        };
        auto put = [&](int32_t key, uint32_t value) {
            Game_IntMapSetValue_C01657(gptr<void>(kMapSelf), key, value);
            model[key] = value;
        };
        seed();
        get(5); // an empty map: inserted as 0
        get(5);
        put(20, 200u);
        put(10, 100u);
        put(30, 300u);
        put(25, 250u);
        get(20);
        get(10);
        get(30);
        get(25);
        get(26);
        get(26);
        get(1);
        get(100);
        put(-1, 0xFFFFFFFFu);
        put(static_cast<int32_t>(0x80000000u), 0x80000000u); // the smallest key: signed order puts it first
        put(0x7FFFFFFF, 0x7FFFFFFFu);
        get(-1);
        get(static_cast<int32_t>(0x80000000u));
        get(0x7FFFFFFF);
        get(0);
        get(-2);
        Rng rng(11);
        for (int i = 0; i < 120; ++i)
        {
            const int32_t key = static_cast<int32_t>(rng.below(61)) - 30;
            if ((rng.next() & 3u) == 0u)
                put(key, rng.next());
            else
                get(key);
        }
        GA2T_CHECK(sameAsModel());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64IntMapGetValueOrInsert);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06946
    int runW64ConstructModelObject()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kObj = 0x00800000u; // 16 byte aligned
        installArena();
        beginCtx();
        for (uint32_t off = 0; off < 0x140; off += 4)
            W32(kObj + off, 0xA5A5A5A5u);
        Game_ConstructModelObject_C06946(gptr<void>(kObj));
        // the listing's word stores
        for (uint32_t off : {0x24u, 0x28u, 0x2Cu, 0x30u, 0x88u, 0x8Cu, 0x90u, 0x94u, 0xB4u, 0xB8u, 0xBCu, 0xC4u, 0xE4u, 0xE8u, 0xECu, 0xF0u, 0x114u, 0x118u})
            GA2T_CHECK(R32(kObj + off) == 0u);
        GA2T_CHECK(R32(kObj + 0x84) == 0xFFFFFFFFu);
        GA2T_CHECK(R32(kObj + 0x98) == 1u && R32(kObj + 0xB0) == 1u);
        // the identity matrix at +0x40: rows (1,0,0,0) .. (0,0,0,1), 1.0 = 0x3f800000
        for (uint32_t r = 0; r < 4; ++r)
            for (uint32_t c = 0; c < 4; ++c)
                GA2T_CHECK(R32(kObj + 0x40 + 0x10 * r + 4 * c) == (r == c ? 0x3F800000u : 0u));
        // the constructors: CLODModel at +4 (vtable word, four floats -1.0 at +0xc .. +0x18, words +8, +0x1c, +0x20 cleared) and the two
        // words at +0xa4 cleared
        GA2T_CHECK(R32(kObj + 4) == kData_CLODModelVtable);
        for (uint32_t off : {0xCu, 0x10u, 0x14u, 0x18u})
            GA2T_CHECK(R32(kObj + off) == 0xBF800000u);
        GA2T_CHECK(R32(kObj + 8) == 0u && R32(kObj + 0x1C) == 0u && R32(kObj + 0x20) == 0u);
        GA2T_CHECK(R32(kObj + 0xA4) == 0u && R32(kObj + 0xA8) == 0u);
        // untouched words
        for (uint32_t off : {0u, 0x34u, 0x38u, 0x3Cu, 0x9Cu, 0xA0u, 0xACu, 0xC0u, 0xC8u, 0xF4u, 0x11Cu, 0x120u})
            GA2T_CHECK(R32(kObj + off) == 0xA5A5A5A5u);
        // the registers the original leaves: vf4 .. vf7 = the matrix rows (0,0,0,1) (0,0,1,0) (0,1,0,0) (1,0,0,0)
        const R5900Context &ctx = *::ga2::g_env.ctx;
        float v[4][4];
        for (int i = 0; i < 4; ++i)
            _mm_storeu_ps(v[i], ctx.vu0_vf[4 + i]);
        for (int i = 0; i < 4; ++i)
            for (int c = 0; c < 4; ++c)
                GA2T_CHECK(v[i][c] == ((c == 3 - i) ? 1.0f : 0.0f));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW64ConstructModelObject);
#endif
}
GA2_END_DISC_NS

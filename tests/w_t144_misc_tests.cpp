// t144: art-free tests of C03228, C05580 (__si_type_info::vfn_2), C05867 (_request_end), C00417 (CModelManager::vfn_1), C01104
// (COmakeTopPage::vfn_7) and C01155. Each case runs as a guest entry (call-in thunk) and as a C++ call; stubs of
// tests/w_t115_support.h stand for the jalr targets, native callees run for real on synthetic guest memory. Expected values are
// written out from the instruction listings (callee-driven effects: the listing's calls replayed on the same image).
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t144.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t127_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // ---------------------------------------------------------------- C03228
        void initCase(bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            constexpr uint32_t kSelf = 0x00900000u;
            std::memset(mem(kSelf), 0xAA, 0x80);
            invoke<&Game_InitFixStringAndVector_C03228>(env, guest, kAddr_Game_InitFixStringAndVector_C03228, gptr<void>(kSelf));
            // Common_FixString30_Init: byte 0, halfword +0x20 cleared, vtable at +0x24; then +0x2c, +0x30, +0x34 cleared
            GA2T_CHECK(*mem(kSelf) == 0u && get16(kSelf + 0x20u) == 0u && get32(kSelf + 0x24u) == kData_VtblFixString30);
            GA2T_CHECK(get32(kSelf + 0x2cu) == 0u && get32(kSelf + 0x30u) == 0u && get32(kSelf + 0x34u) == 0u);
            GA2T_CHECK(get32(kSelf + 0x28u) == 0xAAAAAAAAu && get32(kSelf + 0x38u) == 0xAAAAAAAAu && *mem(kSelf + 1u) == 0xAAu);
            GA2T_CHECK(get64(kStack - 0x10u) == pattern(16) && get64(kStack - 0x8u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }

        // ---------------------------------------------------------------- C05580
        void siCase(bool same, uint64_t flags, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            constexpr uint32_t kSelf = 0x00900000u, kType = 0x00900100u, kStrA = 0x00900200u, kStrB = 0x00900210u, kBase = 0x00900300u,
                               kVt = 0x00900400u, kResult = 0x00900500u;
            std::memset(mem(kResult), 0xEE, 0x10);
            std::memcpy(mem(kStrA), "alpha", 6);
            std::memcpy(mem(kStrB), "beta", 5);
            put32(kSelf, kStrA);
            put32(kType, same ? kStrA : kStrB);
            put32(kSelf + 8u, kBase);
            put32(kBase + 4u, kVt);
            put16(kVt + 0x10u, static_cast<uint16_t>(-0x20));
            put32(kVt + 0x14u, stubAddress(0));
            const uint64_t object = 0x1234567800000040ull;
            stubs().results[0] = {0x8000000000000007ull};
            const uint64_t got = invoke<&__si_type_info_vfn_2>(env, guest, kAddr___si_type_info_vfn_2, kSelf, flags, uint64_t{kType}, object, uint64_t{kResult});
            if (same)
            {
                GA2T_CHECK(got == ((flags & 6u) == 4u ? 1u : 0u));
                GA2T_CHECK(get32(kResult) == 0x40u && get32(kResult + 4u) == static_cast<uint32_t>(flags) && get32(kResult + 8u) == 8u);
                GA2T_CHECK(stubs().seen.empty());
            }
            else
            {
                GA2T_CHECK(got == 0x8000000000000007ull);
                GA2T_CHECK(get32(kResult) == 0xEEEEEEEEu);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(kBase - 0x20u) && seen[0].a1 == flags && seen[0].a2 == kType && seen[0].a3 == object);
                    GA2T_CHECK(seen[0].sp == kStack - 0x30u - kCalloutGap);
                    GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == pattern(17) && seen[0].frame[2] == pattern(18) &&
                               seen[0].frame[3] == pattern(19) && seen[0].frame[4] == pattern(20) && seen[0].frame[5] == kReturn);
                }
            }
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }

        // ---------------------------------------------------------------- C05867
        constexpr uint32_t kRec = 0x00900000u, kBlk = 0x00901000u, kBlk2 = 0x00902000u, kOwner = 0x00903000u;
        void blockSetup(uint32_t block, uint32_t status, int32_t sema, uint32_t callback)
        {
            std::memset(mem(block), 0, 0x40);
            put32(kRec + 0x1Cu, block);
            put32(kRec + 0x20u, status);
            put32(kRec + 0x24u, 0x24242424u);
            put32(kRec + 0x28u, 0x28282828u);
            put32(block + 0u, kOwner);
            put32(block + 8u, static_cast<uint32_t>(sema));
            put32(block + 0x14u, 0x14141414u);
            put32(block + 0x18u, 0x00123450u); // the callback's gp
            put32(block + 0x1Cu, callback);
            put32(block + 0x20u, 0xFFFF1234u); // its argument (sign-extended word)
            put32(block + 0x24u, 0x99999999u);
            std::memset(mem(kOwner), 0x55, 0x40);
        }
        void switchBlock(unsigned, R5900Context *)
        {
            put32(kRec + 0x1Cu, kBlk2); // the callback changes the block pointer: it is read again afterwards
        }
        void requestCase(uint32_t status, int32_t sema, bool callback, bool switchIt, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            blockSetup(kBlk2, 0, sema, 0u);
            blockSetup(kBlk, status, sema, callback ? stubAddress(0) : 0u);
            if (switchIt)
                stubs().effect = &switchBlock;
            const uint32_t finalBlock = switchIt ? kBlk2 : kBlk;
            invoke<&_request_end>(env, guest, kAddr__request_end, gptr<void>(kRec));
            const auto &seen = stubs().seen;
            const bool calls = status == 0x8000000Au && callback;
            GA2T_CHECK(seen.size() == (calls ? 1u : 0u));
            if (calls && seen.size() == 1u)
            {
                GA2T_CHECK(seen[0].a0 == sx(0xFFFF1234u) && seen[0].gp == sx(0x00123450u));
                GA2T_CHECK(seen[0].sp == kStack - 0x40u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[2] == pattern(17) && seen[0].frame[4] == pattern(18) &&
                           seen[0].frame[6] == kReturn);
            }
            GA2T_CHECK(get(env.ctx, 28u) == pattern(28)); // gp is the caller's again
            if (status == 0x80000009u)
                GA2T_CHECK(get32(kBlk + 0x24u) == 0x24242424u && get32(kBlk + 0x14u) == 0x28282828u);
            else
                GA2T_CHECK(get32(kBlk + 0x24u) == 0x99999999u && get32(kBlk + 0x14u) == 0x14141414u);
            // C05864 released the owner (its words +0x18 / bit 0 of +0x10 cleared), and the block's word +0 is cleared
            GA2T_CHECK(get32(finalBlock) == 0u);
            if (switchIt)
                GA2T_CHECK(get32(kBlk) == kOwner);
            GA2T_CHECK(get32(kOwner + 0x18u) == 0u && (get32(kOwner + 0x10u) & 1u) == 0u);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW144MiscInit()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {true, false})
            initCase(guest);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144MiscInit);

    int runW144SiTypeInfoVfn2()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {true, false})
            for (const bool same : {true, false})
                for (const uint64_t flags : {0ull, 4ull, 6ull, 5ull, 0x100000004ull, 0xffffffffffffffffull})
                    siCase(same, flags, guest);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144SiTypeInfoVfn2);

    int runW144RequestEnd()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {true, false})
            for (const uint32_t status : {0x80000009u, 0x8000000Au, 0x8000000Bu, 0x80000008u, 0u, 5u, 0xFFFFFFFFu})
                for (const int32_t sema : {-1, 0x7})
                    for (const bool callback : {true, false})
                        requestCase(status, sema, callback, false, guest);
        for (const bool guest : {true, false})
            requestCase(0x8000000Au, 3, true, true, guest);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144RequestEnd);

    namespace
    {
        // ---------------------------------------------------------------- C00417
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x10000u;
        std::vector<uint8_t> bytesAt(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }
        std::vector<uint8_t> heapImage()
        {
            std::vector<uint8_t> image = bytesAt(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = bytesAt(kPool, kPoolSize + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        }
        uint32_t heapAlloc(uint32_t size)
        {
            return C00022(gptr<void>(kData_Heap_Default), size, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
        }
        // the data addresses against the lui / addiu pairs of each disc's listing
        constexpr uint32_t L144(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Heap_Default == L144(0x2B, 0x6420) && kData_Str_repalloc_h_t144 == L144(0x2E, -0x6130) && kData_Vtbl_CModelManager_t144 == L144(0x2D, 0x3EE0));
        static_assert(kData_Ptr_2b68f0_t144 == L144(0x2B, 0x68F0) && kData_Ptr_2b6640_t144 == L144(0x2B, 0x6640) && kData_Word_836500_t144 == L144(0x83, 0x6500));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Heap_Default == L144(0x2D, 0x2920) && kData_Str_repalloc_h_t144 == L144(0x2F, 0x66E0) && kData_Vtbl_CModelManager_t144 == L144(0x2F, 0x4E0));
        static_assert(kData_Ptr_2b68f0_t144 == L144(0x2D, 0x2DF0) && kData_Ptr_2b6640_t144 == L144(0x2D, 0x2B40) && kData_Word_836500_t144 == L144(0x55, 0x4040));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Heap_Default == L144(0x2B, 0x7F20) && kData_Str_repalloc_h_t144 == L144(0x2E, -0x45B0) && kData_Vtbl_CModelManager_t144 == L144(0x2D, 0x59E0));
        static_assert(kData_Ptr_2b68f0_t144 == L144(0x2C, -0x7C10) && kData_Ptr_2b6640_t144 == L144(0x2C, -0x7EC0) && kData_Word_836500_t144 == L144(0x84, -0x7E80));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Heap_Default == L144(0x2E, 0x9A0) && kData_Str_repalloc_h_t144 == L144(0x30, 0x4960) && kData_Vtbl_CModelManager_t144 == L144(0x30, -0x1A20));
        static_assert(kData_Ptr_2b68f0_t144 == L144(0x2E, 0xE70) && kData_Ptr_2b6640_t144 == L144(0x2E, 0xBC0) && kData_Word_836500_t144 == L144(0x56, 0x28C0));
#else
        static_assert(kData_Heap_Default == L144(0x2D, 0x39A0) && kData_Str_repalloc_h_t144 == L144(0x2F, 0x77E0) && kData_Vtbl_CModelManager_t144 == L144(0x2F, 0x15A0));
        static_assert(kData_Word_836500_t144 == L144(0x55, 0x54C0));
#endif

        // self (0x60 bytes): the ring sentinel at +0x2c (a ring of `nodes` nodes), empty CReferManager headers for the sub-object
        // at +0x14 (header +0x1c, count +0x20) and for the object itself (header +8, count +0xc)
        uint32_t buildModelManager(unsigned nodes)
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            const uint32_t self = heapAlloc(0x60u);
            std::memset(mem(self), 0x33, 0x60);
            const uint32_t sentinel = heapAlloc(0x10u);
            uint32_t previous = sentinel;
            for (unsigned i = 0; i < nodes; ++i)
            {
                const uint32_t node = heapAlloc(0x10u);
                put32(previous, node);
                previous = node;
            }
            put32(previous, sentinel);
            put32(sentinel + 4u, sentinel);
            put32(self + 0x2cu, sentinel);
            for (const uint32_t base : {self, self + 0x14u})
            {
                const uint32_t header = heapAlloc(0x10u);
                put32(header + 4u, 0u);
                put32(header + 8u, header);
                put32(header + 0xCu, header);
                put32(base + 8u, header);
                put32(base + 0xCu, 0u);
            }
            return self;
        }
        void modelManagerCase(unsigned nodes, uint32_t flags, bool guest)
        {
            std::vector<uint8_t> nativeHeap, nativeSelf;
            uint64_t result = 0;
            uint32_t self = 0;
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                env.prepare();
                self = buildModelManager(nodes);
                result = invoke<&CModelManager_vfn_1>(env, guest, kAddr_CModelManager_vfn_1, gptr<void>(self), flags);
                nativeHeap = heapImage();
                nativeSelf = bytesAt(self, 0x60u);
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u) && get64(kStack - 0x18u) == pattern(17u) &&
                           get64(kStack - 0x10u) == pattern(18u) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(get32(self + 0x44u) == kData_Vtbl_CModelManager_t144);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
            std::vector<uint8_t> oracleHeap, oracleSelf;
            uint64_t expected = 0;
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                env.prepare();
                GA2T_CHECK(buildModelManager(nodes) == self);
                // the listing's order on the same image
                put32(self + 0x44u, kData_Vtbl_CModelManager_t144);
                Common_ReleaseRingNodes_C06155(gptr<void>(self + 0x28u));
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(get32(self + 0x2cu)), kData_Str_repalloc_h_t144, 0x86u);
                (void)CReferManager_CAmt_vfn_1_C06146(gptr<void>(self + 0x14u), 2u);
                expected = CReferManager_CAxo_vfn_1_C06144(gptr<void>(self), 2u);
                if ((flags & 1u) != 0u)
                    expected = C00060(gptr<void>(self));
                oracleHeap = heapImage();
                oracleSelf = bytesAt(self, 0x60u);
            }
            GA2T_CHECK(result == expected);
            GA2T_CHECK(nativeHeap == oracleHeap && nativeSelf == oracleSelf);
        }

        // ---------------------------------------------------------------- C01104
        constexpr uint32_t kSelfG = 0x00900000u, kPoolG = 0x00a00000u, kX = 0x00b00000u, kY = 0x00b01000u, kTbl = 0x00b02000u;
        constexpr uint64_t kStubResult = 0x7766554433221100ull;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kSel = 0x8Cu, kZeroFrom = 0x38u, kZeroTo = 0x70u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSel = 0x30u, kZeroFrom = 0x20u, kZeroTo = 0x30u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSel = 0x74u, kZeroFrom = 0x34u, kZeroTo = 0x48u;
#else
        constexpr uint32_t kSel = 0x3Cu, kZeroFrom = 0x24u, kZeroTo = 0x3Cu;
#endif
        void buildTopPage(uint32_t flag)
        {
            for (unsigned k = 0; k < 8u; ++k)
                std::memset(mem(kPoolG + 0x200u * k), 0, 0x200);
            for (uint32_t o = 0; o < 0xC0u; o += 4u)
                put32(kSelfG + o, kPoolG + 0x200u * ((o / 4u) % 8u));
            for (uint32_t o = kZeroFrom; o < kZeroTo; o += 4u)
                put32(kSelfG + o, 0u); // the values replaced into the references stay zero (no reference counting or node pool)
            put32(kSelfG + kSel, 1u);
            put32(kSelfG + 0xCu, flag);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
            put32(kSelfG + 0x74u, kPoolG + 0x1C0u); // a selected non-zero value word of C01113
            put32(kSelfG, kX);
            put32(kX + 0x38u, kY);
            put32(kY + 0x10u, kTbl);
            put16(kTbl + 0x20u, 0x18u);
            put32(kTbl + 0x24u, stubAddress(0));
#endif
        }
        std::vector<Range> topRanges() { return {{kSelfG, 0x100u}, {kPoolG, 0x1000u}}; }
        void topPageCase(uint32_t flag, bool guest)
        {
            std::vector<uint8_t> nativeImage, oracleImage;
            uint64_t result = 0, expected = 0;
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                env.prepare();
                buildTopPage(flag);
                stubs().results[0] = {kStubResult};
                result = invoke<&COmakeTopPage_vfn_7>(env, guest, kAddr_COmakeTopPage_vfn_7, gptr<void>(kSelfG));
                nativeImage = grab(topRanges());
                GA2T_CHECK(env.preserved() && entered(env, guest));
#if GA2_DISC_IS(EIGOU_1)
                GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u) && get64(kStack - 0x18u) == kReturn && get32(kStack - 0x10u) == floatBitsOf(floatOf(0x3f000000u + 20u)));
#else
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16u) && get64(kStack - 0x8u) == kReturn);
#endif
                const auto &seen = stubs().seen;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
                GA2T_CHECK(seen.size() == (flag != 0u ? 1u : 0u));
                if (flag != 0u && seen.size() == 1u)
                    GA2T_CHECK(seen[0].a0 == sx(kY + 0x18u) && seen[0].a1 == 6u && seen[0].a2 == 1u);
#else
                GA2T_CHECK(seen.empty());
#endif
            }
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                env.prepare();
                buildTopPage(flag);
                const int32_t mode = flag != 0u ? 1 : 2;
                const gptr<void> self(kSelfG);
                (void)Cg_Start(0.0f, gptr<void>(get32(kSelfG + 4u)), gptr<void>(get32(kSelfG + 0x14u)), mode);
#if GA2_DISC_IS(EIGOU_1)
                (void)Cg_Start(0.0f, gptr<void>(get32(kSelfG + 4u)), gptr<void>(get32(kSelfG + 0x18u)), mode);
                expected = Game_ReplaceReferencesBySelector_C01167(self);
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
                (void)Game_RefreshObjectReferences_C01113(self);
                expected = flag != 0u ? kStubResult : 0u;
#else
                expected = Game_ReplaceReferencesBySelector_C01167(self);
#endif
                oracleImage = grab(topRanges());
            }
            GA2T_CHECK(result == expected);
            GA2T_CHECK(nativeImage == oracleImage);
        }

#if !GA2_DISC_IS(EIGOU_2)
        // ---------------------------------------------------------------- C01155
        constexpr uint32_t kRoot = 0x00900000u, kFlagWord = 0x00900100u, kArgObj = 0x00910000u, kHolder = 0x00900200u, kObj = 0x00920000u,
                           kObj2 = 0x00921000u, kVt = 0x00922000u, kVt2 = 0x00923000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kLui = 0x2B0000u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLui = 0x2D0000u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLui = 0x2C0000u;
#else
        constexpr uint32_t kLui = 0x2E0000u;
#endif
        uint32_t g_holderSwitch = 0u;
        void switchObject(unsigned stub, R5900Context *)
        {
            if (stub == 0u && g_holderSwitch != 0u)
                put32(kHolder, g_holderSwitch);
        }
        void dispatchCase(uint32_t bit, bool argSet, uint64_t first, bool switchObjects, bool guest)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            put32(kRoot + 0x10u, kFlagWord);
            put32(kFlagWord, bit);
            std::memset(mem(kArgObj), argSet ? 0xFF : 0x00, 0xE000); // the tested sign bit word of whichever object offset the disc has
            put32(kData_Ptr_2b68f0_t144, kArgObj);
            put32(kData_Ptr_2b6640_t144, kHolder);
            put32(kHolder, kObj);
            put32(kObj, 0u);
            put32(kObj2, 0u);
            for (const uint32_t pair : {kObj, kObj2})
                put32(pair + 0x34u, pair == kObj ? kVt : kVt2);
            put16(kVt + 0x40u, 0x8u);
            put32(kVt + 0x44u, stubAddress(0));
            put16(kVt + 0x10u, 0x10u);
            put32(kVt + 0x14u, stubAddress(1));
            put16(kVt + 0x28u, 0x28u);
            put32(kVt + 0x2Cu, stubAddress(2));
            put16(kVt2 + 0x40u, 0x8u);
            put32(kVt2 + 0x44u, stubAddress(0));
            put16(kVt2 + 0x10u, static_cast<uint16_t>(-0x10));
            put32(kVt2 + 0x14u, stubAddress(1));
            put16(kVt2 + 0x28u, static_cast<uint16_t>(-0x28));
            put32(kVt2 + 0x2Cu, stubAddress(2));
            stubs().results[0] = {first};
            stubs().results[1] = {0x1111111111111111ull};
            stubs().results[2] = {0x2222222222222222ull};
            g_holderSwitch = switchObjects ? kObj2 : 0u;
            stubs().effect = &switchObject;
            const uint64_t got = invoke<&Game_DispatchByGlobalObject_C01155>(env, guest, kAddr_Game_DispatchByGlobalObject_C01155, gptr<void>(kRoot));
            const auto &seen = stubs().seen;
            if ((bit & 1u) == 0u)
            {
                GA2T_CHECK(got == sx(kLui) && seen.empty());
            }
            else if (!argSet)
            {
                GA2T_CHECK(got == 1u && seen.empty()); // the test callee answers 1: returned as it is
            }
            else
            {
                const uint32_t second = switchObjects ? kObj2 : kObj;
                const bool negative = static_cast<int64_t>(first) < 0;
                GA2T_CHECK(seen.size() == 2u);
                if (seen.size() == 2u)
                {
                    GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == sx(kObj + 8u) && seen[0].a1 == 1u && seen[0].a2 == kObj);
                    GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap && seen[0].frame[0] == pattern(16) && seen[0].frame[1] == kReturn);
                    if (negative)
                    {
                        GA2T_CHECK(seen[1].stub == 1u && seen[1].a0 == sx(second + (switchObjects ? -0x10u : 0x10u)) && seen[1].a1 == 1u &&
                                   seen[1].a2 == 1u && seen[1].a3 == second);
                        GA2T_CHECK(got == 0x1111111111111111ull);
                    }
                    else
                    {
                        GA2T_CHECK(seen[1].stub == 2u && seen[1].a0 == sx(second + (switchObjects ? -0x28u : 0x28u)) && seen[1].a1 == 0u &&
                                   seen[1].a2 == second);
                        GA2T_CHECK(got == 0x2222222222222222ull);
                    }
                }
            }
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
#endif
    }

    int runW144ModelManagerVfn1()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {true, false})
            for (const unsigned nodes : {0u, 1u, 3u})
                for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xFFFFFFFEu, 0xFFFFFFFFu})
                    modelManagerCase(nodes, flags, guest);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144ModelManagerVfn1);

    int runW144OmakeTopPageVfn7()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {true, false})
            for (const uint32_t flag : {0u, 1u, 0x80000000u})
                topPageCase(flag, guest);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144OmakeTopPageVfn7);

#if !GA2_DISC_IS(EIGOU_2)
    int runW144DispatchByGlobalObject()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {true, false})
        {
            dispatchCase(0u, true, 0u, false, guest);
            dispatchCase(2u, true, 0u, false, guest); // only bit 0 counts
            dispatchCase(3u, false, 0u, false, guest);
            for (const uint64_t first : {0ull, 5ull, 0x7fffffffffffffffull, 0x180000000ull, 0x8000000000000001ull, 0xffffffffffffffffull})
            {
                dispatchCase(1u, true, first, false, guest);
                dispatchCase(0xffffffffu, true, first, true, guest);
            }
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144DispatchByGlobalObject);
#endif
}
GA2_END_DISC_NS

// t148: art-free tests of the small natives C00004 (heap and pool init), C00223 (file set relocation), C00741 (name lookup),
// C04996 (pointer rebase), C01465 (CObj3dBase vtable slot 2) and C02342 (LOD model holder destructor, mugen-1 / eigou) in
// src/common/w_t148_small.cpp and src/game/w_t148_game.cpp. Each case runs as a guest entry (call-in thunk, ctx->pc == entry) and
// as a C++ call; the stubs of tests/w_t115_support.h stand for jalr targets, native callees run for real on synthetic guest memory.
// Expected values are worked out from the instruction listings (dossiers); where a callee's own effects are part of the result
// (the allocator, the heap and pool initialisers) the image the listing's calls produce on the same memory is the reference.
#include "ga2gen.h"

#include "ga2/data_addr_heap_lock.h"
#include "ga2/data_addr_wave_t121.h"
#include "ga2/data_addr_wave_t148.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_d1_support.h"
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

        // a byte image of one guest range, patched word by word (the expected state of a case)
        struct Image
        {
            uint32_t base;
            std::vector<uint8_t> bytes;
            Image(uint32_t b, uint32_t size) : base(b), bytes(mem(b), mem(b) + size) {}
            void w32(uint32_t address, uint32_t value) { std::memcpy(&bytes[address - base], &value, 4); }
            bool matches() const { return std::memcmp(bytes.data(), mem(base), bytes.size()) == 0; }
        };
    }

    // ------------------------------------------------------------------------------------------------ C04996
    int runW148RebasePointerWord()
    {
        const int before = counters().failures;
        constexpr uint32_t kDst = 0x00900000u, kSrc = 0x00901000u, kNew = 0x00902000u, kOld = 0x00903000u;
        constexpr uint32_t kWordOffset = 0x120u, kBaseOffset = 0x30u; // the two words of the global record
        struct Case
        {
            uint32_t word, oldWord, newWord;
        };
        const Case cases[] = {{0x00812345u, 0x00800000u, 0x00a00000u}, {0u, 0x11u, 0x22u},      {5u, 0x10u, 0x20u},
                              {0xffffffffu, 1u, 2u},                   {0x80000000u, 0u, 0x80000000u}, {7u, 7u, 0u}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kData_Obj_2cf8c0_t148 + 0x50u, kWordOffset);
                put32(kData_Obj_2cf8c0_t148 + 0x4cu, kBaseOffset);
                put32(kSrc + kWordOffset, c.word);
                put32(kOld + kBaseOffset, c.oldWord);
                put32(kNew + kBaseOffset, c.newWord);
                put32(kDst + kWordOffset, 0xaaaaaaaau);
                // decoys at the other offsets and in the other objects
                put32(kDst + kBaseOffset, 0xbbbbbbbbu);
                put32(kSrc + kBaseOffset, 0xccccccccu);
                put32(kDst + kBaseOffset + kWordOffset, 0xddddddddu);
                const uint64_t got = invoke<&Game_RebasePointerWord_C04996>(env, guest, kAddr_Game_RebasePointerWord_C04996, kDst, kSrc, kNew, kOld);
                GA2T_CHECK(got == 1u);
                // the word moves from the old base to the new one; a zero word is not touched
                const uint32_t expected = c.word == 0u ? 0xaaaaaaaau : c.newWord + (c.word - c.oldWord);
                GA2T_CHECK(get32(kDst + kWordOffset) == expected);
                GA2T_CHECK(get32(kDst + kBaseOffset) == 0xbbbbbbbbu && get32(kSrc + kBaseOffset) == 0xccccccccu);
                GA2T_CHECK(get32(kDst + kBaseOffset + kWordOffset) == 0xddddddddu);
                GA2T_CHECK(get32(kSrc + kWordOffset) == c.word && get32(kOld + kBaseOffset) == c.oldWord && get32(kNew + kBaseOffset) == c.newWord);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW148RebasePointerWord);

    // ------------------------------------------------------------------------------------------------ C00223
    int runW148RelocateStsf()
    {
        const int before = counters().failures;
        constexpr uint32_t kSet = 0x00900000u, kHeader = 0x00910000u, kTable = kHeader + 0x40u;
        constexpr uint32_t kMagic = 0x53545346u, kData = 0xcafef00du, kDelta = 0x1000u;
        struct Case
        {
            uint64_t mode;
            uint32_t magic, count;
            bool mode0;       // the +0x1c / +0x24 stores
            bool mode1;       // only the +0x1c store
            bool relocate;    // the header is read
        };
        const Case cases[] = {
            {0ull, kMagic, 3u, true, false, true},         {0ull, kMagic, 1u, true, false, true},
            {0ull, kMagic, 0u, true, false, true},         {0ull, 0x53545347u, 3u, true, false, false},
            {0ull, 0u, 3u, true, false, false},            {1ull, kMagic, 3u, false, true, false},
            {2ull, kMagic, 3u, false, false, false},       {0x100000000ull, kMagic, 3u, false, false, false},
            {0x100000001ull, kMagic, 3u, false, false, false}, {0xffffffffffffffffull, kMagic, 3u, false, false, false},
            {0x8000000000000000ull, kMagic, 3u, false, false, false},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSet + 0x1cu, 0x5a5a5a01u);
                put32(kSet + 0x24u, 0x5a5a5a02u);
                put32(kSet + 4u, 0x5a5a5a03u);
                put32(kSet + 8u, 0x5a5a5a04u);
                put32(kSet + 0xcu, kHeader);
                put32(kHeader, c.magic);
                put32(kHeader + 4u, c.count);
                put32(kHeader + 8u, kTable - kHeader);
                put32(kHeader + 0xcu, kDelta);
                for (uint32_t i = 0; i < 5u; ++i)
                {
                    put32(kTable + 0x10u * i, 0x11110000u + 0x100u * i);
                    put32(kTable + 0x10u * i + 4u, 0xe0e00000u + i);
                    put32(kTable + 0x10u * i + 8u, 0xe1e10000u + i);
                    put32(kTable + 0x10u * i + 0xcu, 0xe2e20000u + i);
                }
                Image setImage(kSet, 0x40u), headerImage(kHeader, 0x100u);
                if (c.mode0 || c.mode1)
                    setImage.w32(kSet + 0x1cu, kData);
                if (c.mode0)
                    setImage.w32(kSet + 0x24u, 1u);
                if (c.mode0 && c.relocate)
                {
                    // every entry below the count gets the header address and the delta added to its first word
                    for (uint32_t i = 0; i < c.count; ++i)
                        headerImage.w32(kTable + 0x10u * i, 0x11110000u + 0x100u * i + kHeader + kDelta);
                    setImage.w32(kSet + 8u, kTable);
                    setImage.w32(kSet + 4u, kHeader);
                }
                invoke<&Common_RelocateStsfFileSet_C00223>(env, guest, kAddr_Common_RelocateStsfFileSet_C00223, c.mode, kData, gptr<void>(kSet));
                GA2T_CHECK(setImage.matches());
                GA2T_CHECK(headerImage.matches());
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW148RelocateStsf);

    // ------------------------------------------------------------------------------------------------ C00741
    int runW148FindWord80ByName()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kName = 0x00920000u, kHead = kSelf + 0x78u;
        constexpr uint32_t kEntry[4] = {0x00910000u, 0x00911000u, 0x00912000u, 0x00913000u};
        const char *const texts[4] = {"alpha", "beta", "gamma", "alpha"};
        const uint32_t words[4] = {0x11111111u, 0x80000002u, 0x33333333u, 0x44444444u};
        struct Case
        {
            const char *name;
            unsigned linked; // entries on the list, in order
            uint32_t expected;
        };
        const Case cases[] = {{"alpha", 3u, 0x11111111u}, {"beta", 3u, 0x80000002u}, {"gamma", 3u, 0x33333333u}, {"alph", 3u, 0u},
                              {"alphas", 3u, 0u},        {"delta", 3u, 0u},          {"alpha", 0u, 0u},          {"gamma", 2u, 0u},
                              {"beta", 1u, 0u},          {"", 3u, 0u},               {"alpha", 4u, 0x11111111u}, // the first of two equal texts
                              {"gamma", 4u, 0x33333333u}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                for (unsigned i = 0; i < 4u; ++i)
                {
                    std::memcpy(mem(kEntry[i]), texts[i], std::strlen(texts[i]) + 1u);
                    put32(kEntry[i] + 0x80u, words[i]);
                }
                // circular list: the head word at self + 0x78, each node (entry + 0x88) has its link at +0
                uint32_t previous = kHead;
                for (unsigned i = 0; i < c.linked; ++i)
                {
                    put32(previous, kEntry[i] + 0x88u);
                    previous = kEntry[i] + 0x88u;
                }
                put32(previous, kHead);
                std::memcpy(mem(kName), c.name, std::strlen(c.name) + 1u);
                const uint64_t got = invoke<&Common_FindWord80ByName_C00741>(env, guest, kAddr_Common_FindWord80ByName_C00741, gptr<void>(kSelf),
                                                                              gptr<const char>(kName));
                GA2T_CHECK(static_cast<uint32_t>(got) == c.expected);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW148FindWord80ByName);

    // ------------------------------------------------------------------------------------------------ C00004
    // The heap object is initialised over Libc_Memalign(0x10, size) (the tag word is an address); a non-zero second argument (the
    // whole register) initialises the pool object over the heap with its low word. The reference image is made by the listing's
    // calls on the same allocator state; the words of the heap descriptor that the listing fixes are also checked by hand.
    int runW148InitHeapAndPool()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kTop = 0x00800400u, kTopSize = 0x40000u;
        const std::vector<Range> ranges = {{kTop - 0x100u, kTopSize + 0x200u},
                                           {d1::allocatorState(), 0x500u},
                                           {kData_HeapLockOwner, 0x100u},
                                           {kData_Heap_2b6420_t148 - 0x10u, 0xa0u},
                                           {kData_Pool_2b6490_t148 - 0x10u, 0x60u},
                                           {kData_Tag_2d7180_t148, 0x10u}};
        struct Case
        {
            uint32_t size;
            uint64_t poolArg;
        };
        const Case cases[] = {{0x10000u, 0u},          {0x10000u, 0x80u},       {0x10000u, 0x100000000ull}, {0x20000u, 0xffffffff00000001ull},
                              {0x10000u, 0x66u},       {0x8000u, 0x1234u}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                strtodenv::seedDivisionTables();
                d1::seedNewlibHeap(kTop, kTopSize);
                const int sema = env.scope.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                GA2T_CHECK(sema > 0);
                ::ga2::store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);
                ::ga2::store<uint32_t>(kData_HeapLockDepth, 0u);
                ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(sema));
                std::memset(mem(kData_Heap_2b6420_t148), 0x77, 0x70u);
                std::memset(mem(kData_Pool_2b6490_t148), 0x77, 0x40u);
                const auto start = grab(ranges);
                // the listing's order on the same image
                const gptr<void> memory = Libc_Memalign(0x10u, c.size);
                Common_HeapInit_C00012(gptr<void>(kData_Heap_2b6420_t148), memory.addr, c.size, kData_Tag_2d7180_t148);
                if (c.poolArg != 0u)
                    Common_PoolInit_C00036(gptr<void>(kData_Pool_2b6490_t148), kData_Heap_2b6420_t148, static_cast<uint32_t>(c.poolArg));
                const auto image = grab(ranges);
                restore(ranges, start);
                GA2T_CHECK(memory.addr == kTop + 8u);
                invoke<&Common_InitHeapAndPool_C00004>(env, guest, kAddr_Common_InitHeapAndPool_C00004, c.size, c.poolArg);
                GA2T_CHECK(grab(ranges) == image);
                // by hand: the descriptor holds the tag, the 16-byte aligned arena and its size; the pool object is touched only for a
                // non-zero argument (it then starts with the heap address)
                const uint32_t aligned = (kTop + 8u + 0xfu) & ~0xfu;
                GA2T_CHECK(get32(kData_Heap_2b6420_t148 + 0x1cu) == kData_Tag_2d7180_t148);
                GA2T_CHECK(get32(kData_Heap_2b6420_t148 + 0x20u) == aligned);
                GA2T_CHECK(get32(kData_Heap_2b6420_t148 + 0x24u) == ((c.size - (aligned - (kTop + 8u))) & ~0xfu));
                if (c.poolArg != 0u)
                    GA2T_CHECK(get32(kData_Pool_2b6490_t148) == kData_Heap_2b6420_t148);
                else
                    GA2T_CHECK(get32(kData_Pool_2b6490_t148) == 0x77777777u);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW148InitHeapAndPool);

    // ------------------------------------------------------------------------------------------------ C01465
    // CObjBase::vfn_2 calls the handler at +0x4c with the object (a stub here); then, with a block at +0x160, ten words of the object
    // are copied into it in the listing's order. Floats are copied bit for bit (lwc1 / swc1): NaN and denormal patterns are used.
    int runW148Obj3dVfn2()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00900000u, kBlock = 0x00910000u;
        constexpr uint32_t kWords[10] = {0x3f800000u, 0x7fc00001u, 0x00000001u, 0x80000000u, 0xff800000u,
                                         0x12345678u, 0xc0490fdbu, 0x7f7fffffu, 0x00800000u, 0xdeadbeefu};
        for (const bool guest : {true, false})
            for (const bool haveBlock : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                put32(kSelf + 0x4cu, stubAddress(0));
                put32(kSelf + 0x160u, haveBlock ? kBlock : 0u);
                // +0x164 / +0x168 (words copied to block + 0x64 / 0x68) and +0x170 .. +0x18c (to block + 0x70 .. 0x8c)
                put32(kSelf + 0x164u, kWords[0]);
                put32(kSelf + 0x168u, kWords[1]);
                const uint32_t sources[8] = {0x170u, 0x174u, 0x178u, 0x17cu, 0x180u, 0x184u, 0x188u, 0x18cu};
                for (unsigned i = 0; i < 8u; ++i)
                    put32(kSelf + sources[i], kWords[2 + i]);
                std::memset(mem(kBlock), 0xee, 0x100u);
                Image block(kBlock, 0x100u);
                if (haveBlock)
                {
                    block.w32(kBlock + 0x64u, kWords[0]);
                    block.w32(kBlock + 0x68u, kWords[1]);
                    for (unsigned i = 0; i < 8u; ++i)
                        block.w32(kBlock + 0x70u + 4u * i, kWords[2 + i]);
                }
                Image low(0u, 0x200u);
                invoke<&CObj3dBase_vfn_2>(env, guest, kAddr_CObj3dBase_vfn_2, gptr<void>(kSelf));
                GA2T_CHECK(block.matches());
                GA2T_CHECK(low.matches()); // nothing is written through a null block
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u && seen[0].stub == 0u);
                if (seen.size() == 1u)
                    GA2T_CHECK(seen[0].a0 == kSelf);
                // the frame of the listing (0x10 bytes: s0 +0, ra +8) lies above the base slot's own frame
                GA2T_CHECK(get64(kStack - 0x10u) == pattern(16u) && get64(kStack - 8u) == kReturn);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW148Obj3dVfn2);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C02342
    // CLODModel::vfn_3(self + 4), C01795(self + 0xA0, 2), CLODModel::vfn_1(self + 4, 2), then C00060(self) as a tail call when bit 0
    // of the flags is set. The expected image is made by the listing's calls on the same heap image.
    int runW148LodModelHolder()
    {
        const int before = counters().failures;
        const int checks0 = counters().checks;
        constexpr uint32_t kPool = 0x00b00000u;
        const std::vector<Range> ranges = {{0x00900000u, 0x2000u}, {kPool, 0x2000u}, {kData_Heap_Default - 0x100u, 0x300u}};
        for (const uint32_t flags : {0u, 1u, 2u, 3u, 0xfffffffeu, 0xffffffffu})
            for (const bool guest : {true, false})
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                seedHeap(kData_Heap_Default, kPool, 0x10000u);
                const uint32_t self = C00022(gptr<void>(kData_Heap_Default), 0x100u, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr;
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(self + o, 0x5a5a0000u + o);
                put32(self + 8u, 0u); // the model's word +4: CLODModel::vfn_3 has nothing to release
                put32(self + 0xA0u, 0u);
                const auto start = grab(ranges);
                // the listing's order on the same image
                const gptr<void> model(self + 4u);
                CLODModel_vfn_3(model);
                C01795(gptr<void>(self + 0xA0u), 2u);
                uint64_t expected = CLODModel_vfn_1(model, 2u);
                const bool release = (flags & 1u) != 0u;
                if (release)
                    expected = C00060(gptr<void>(self));
                const auto image = grab(ranges);
                restore(ranges, start);
                const uint64_t got = invoke<&Game_DestroyLodModelHolder_C02342>(env, guest, kAddr_Game_DestroyLodModelHolder_C02342, gptr<void>(self), flags);
                GA2T_CHECK(grab(ranges) == image);
                if (!release)
                    GA2T_CHECK(got == expected && got == sx(kData_Vtbl_ISLGModel_t121));
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW148LodModelHolder);
#endif
}
GA2_END_DISC_NS

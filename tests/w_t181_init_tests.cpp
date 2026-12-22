// t181: the start-up functions (C00304, C00318, C00483, C00645, C00851, C00942), the clump placement (C03691) and the entry
// texture load (C01350).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t173_support.h"
#include "w_t181_support.h"

#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t181test;

    namespace
    {
        constexpr uint32_t kA181 = 0x00940000u, kB181 = 0x00950000u;

        // ---------------------------------------------------------------- C00304
        void texManagerCases181()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kCleared0 = 0xacu, kCleared1 = 0xa8u, kWork = 0xb0u, kTextures = 0x280u;
#else
            constexpr uint32_t kCleared0 = 0xb0u, kCleared1 = 0xacu, kWork = 0xb4u, kTextures = 0x2dfu;
#endif
            const uint32_t state = kData_AxlBss - 0x2460u;
            for (const bool guest : {true, false})
                for (const uint32_t begin : {5u, 0x200u})
                {
                    Fixture f;
                    put32(state + 0x2cu, begin);
                    for (uint32_t offset = 0xa0u; offset < 0xc0u; offset += 4u)
                        put32(kSelf + offset, 0xeeee0000u + offset);
                    const uint32_t before = heapUsed();
                    const uint64_t result = invoke<&Common_CreateTexManager_C00304>(
                        f.env, guest, kAddr_Common_CreateTexManager_C00304, gptr<void>(kSelf));
                    const uint32_t work = get32(kSelf + kWork), bytes = kTextures * 0xb8u + 0x100u;
                    GA2T_CHECK(work >= kHeapBlock && work < kHeapBlock + kHeapSize);
                    const uint32_t rounded = (bytes + 0xfu) & ~0xfu; // the block is rounded up to 16; the header keeps the requested size
                    GA2T_CHECK(get32(work - 0xcu) == bytes && heapUsed() - before == rounded + 0x10u);
                    for (uint32_t offset = 0xa0u; offset < 0xc0u; offset += 4u)
                        if (offset != kWork)
                            GA2T_CHECK(get32(kSelf + offset) ==
                                       (offset == kCleared0 || offset == kCleared1 ? 0u : 0xeeee0000u + offset));
                    if (begin == 5u)
                    {
                        GA2T_CHECK(result == 1u);
                        GA2T_CHECK(get16(kData_SlotTable_t171 + 0x2004u) == 5u && get16(kData_SlotTable_t171 + 0x2006u) == 0x200u &&
                                   get32(kData_SlotTable_t171 + 0x2014u) == work);
                        GA2T_CHECK(get32(kData_TexPool_t171) == work && get32(kData_TexPool_t171 + 8u) == kTextures &&
                                   get32(kData_RasterPool_t171 + 8u) == 2u * kTextures);
                    }
                    else
                        GA2T_CHECK(result == 0u); // begin not below the end: the manager refuses
                    GA2T_CHECK(!guest || f.env.preserved());
                }
        }

        // ---------------------------------------------------------------- C00318
        void frameCases181()
        {
            constexpr uint32_t kPacket = 0x00b80000u, kEnd = 0x00941000u, kMask = 0x00ab00cdu;
            for (const bool guest : {true, false})
            {
                Fixture f;
                put32(kData_StateBlock_7f8d20 + 0x60u, kPacket);
                put32(kData_StateBlock_7f8d20 + 0x68u, kPacket);
                put32(kData_StateBlock_7f8d20 + 0x6cu, kPacket);
                put32(kData_StateBlock_7f8d20 + 0x30u, 0u);
                put32(kData_StateBlock_7f8d20 + 0x14u, 0x1a020u);
                put32(kA181 + 0x2cu, kEnd);
                put32(kA181 + 0x40u, kMask);
                put32(kEnd, kEnd);
                put32(kSelf + 4u, kA181);
                const uint64_t result =
                    invoke<&CGameFrame_vfn_3>(f.env, guest, kAddr_CGameFrame_vfn_3, gptr<void>(kSelf));
                GA2T_CHECK(result == 1u);
                // the frame mask written to the packet is the one of the object at self +4
                GA2T_CHECK((get64(kPacket + 0x10u) >> 32) == kMask);
                GA2T_CHECK(stubs().seen.empty() && (!guest || f.env.preserved()));
            }
        }

        // ---------------------------------------------------------------- C00645
        void poolPairCases181()
        {
            for (const bool guest : {true, false})
            {
                Fixture f;
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    const uint32_t pool = kSelf + 0x18u * i, record = kA181 + 0x100u * i;
                    put32(pool, kB181 + 0x100u * i);
                    put32(pool + 8u, 7u);
                    put32(pool + 0x14u, record);
                    put32(record, 0x00121000u + i);
                    put32(record + 8u, stubAddress(i));
                }
                invoke<&Common_DestroyPoolPair_C00645>(f.env, guest, kAddr_Common_DestroyPoolPair_C00645, gptr<void>(kSelf));
                GA2T_CHECK(stubs().seen.size() == 2u);
                if (stubs().seen.size() == 2u)
                {
                    const Seen &first = stubs().seen[0], &second = stubs().seen[1];
                    GA2T_CHECK(first.stub == 1u && first.a0 == 0x00121001u && first.a1 == kB181 + 0x100u);
                    GA2T_CHECK(second.stub == 0u && second.a0 == 0x00121000u && second.a1 == kB181);
                    // the second destroy is a tail call: it runs 0x10 higher than the first
                    GA2T_CHECK(second.sp == first.sp + 0x10u);
                }
                for (uint32_t offset : {0x0u, 0x8u, 0x14u, 0x18u, 0x20u, 0x2cu})
                    GA2T_CHECK(get32(kSelf + offset) == 0u);
                GA2T_CHECK(!guest || f.env.preserved());
            }
        }

        // ---------------------------------------------------------------- C00851
        void screamCases181()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kCell = 0xc0u;
#else
            constexpr uint32_t kCell = 0xe0u;
#endif
            for (const bool guest : {true, false})
            {
                Fixture f;
                std::memset(mem(kSelf), 0xaa, 0x1900u);
                std::memset(mem(kData_Mat_Identity_C00851), 0x55, 0x40u);
                std::memset(mem(kData_Vec_Zero_C00851), 0x55, 0x10u);
                invoke<&Common_InitScreamBank_C00851>(f.env, guest, kAddr_Common_InitScreamBank_C00851, gptr<void>(kSelf));
                GA2T_CHECK(get32(kSelf) == 0xaaaaaaaau && get32(kSelf + 0x1830u) == 0xaaaaaaaau);
                GA2T_CHECK(get32(kSelf + 8u) == 0u && get32(kSelf + 0xcu) == 0x43a50000u && get32(kSelf + 0x10u) == 0u);
                for (uint32_t offset : {0x14u, 0x18u, 0x1cu})
                    GA2T_CHECK(get32(kSelf + offset) == 0xffffffffu);
                GA2T_CHECK(get32(kSelf + 0x20u) == kSelf + 0x20u && get32(kSelf + 0x24u) == kSelf + 0x20u);
                GA2T_CHECK(get32(kSelf + 0x28u) == 0u && get32(kSelf + 0x182cu) == 0x200u);
                bool tables = true;
                for (uint32_t i = 0; i < 0x200u; ++i)
                    tables = tables && get32(kSelf + 0x2cu + 4u * i) == 0u && get32(kSelf + 0x82cu + 4u * i) == (i | 0x200u) &&
                             get32(kSelf + 0x102cu + 4u * i) == 0x1ffu - i;
                GA2T_CHECK(tables);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(kData_Mat_Identity_C00851 + 4u * i) == (i % 5u == 0u ? 0x3f800000u : 0u));
                for (uint32_t i = 0; i < 3u; ++i)
                    GA2T_CHECK(get32(kData_Vec_Zero_C00851 + 4u * i) == 0u);
                GA2T_CHECK(get32(kData_Vec_Zero_C00851 + 0xcu) == 0x55555555u);
                const uint32_t source = get32(kSelf + 4u), memory = get32(kData_Word_PoolMemory_t173);
                GA2T_CHECK(source >= kHeapBlock && source < kHeapBlock + kHeapSize && source != memory);
                GA2T_CHECK(get32(source + 0x20u) == kData_Mat_Identity_C00851 && get32(source + 0x24u) == kData_Vec_Zero_C00851);
                GA2T_CHECK(get32(kData_Pool_Scream_t173) == memory && get32(kData_Pool_Scream_t173 + 4u) == kCell);
                GA2T_CHECK(!guest || f.env.preserved());
            }
        }

        // ---------------------------------------------------------------- C03691
        uint32_t g_row181[16];
        void readMatrix181(unsigned, R5900Context *ctx)
        {
            const uint32_t at = static_cast<uint32_t>(get(*ctx, 5u));
            for (uint32_t i = 0; i < 16u; ++i)
                g_row181[i] = get32(at + 4u * i);
        }
        void clumpCases181()
        {
            constexpr uint32_t kObject = kA181, kClump = kA181 + 0x100u, kFrameNode = kA181 + 0x200u, kPlugin = kA181 + 0x400u;
            for (const bool guest : {true, false})
            {
                Fixture f;
                std::memset(mem(kA181), 0, 0x500u);
                put32(kSelf, floatBitsOf(2.0f));
                put32(kSelf + 4u, floatBitsOf(-3.0f));
                put32(kSelf + 8u, floatBitsOf(5.0f));
                put32(kSelf + 0x10u, kObject);
                put32(kObject + 4u, kClump);
                put32(kClump + 0xcu, kFrameNode);
                for (uint32_t i = 0; i < 16u; ++i)
                    put32(kFrameNode + 0x30u + 4u * i, floatBitsOf(i % 5u == 0u ? 2.0f : 0.0f));
                put32(kFrameNode + 0x30u + 4u * 15u, floatBitsOf(1.0f));
                put32(kData_PlugInTable_7fb788 - 4u, 1u);
                put32(kData_PlugInTable_7fb788, kPlugin);
                put32(kPlugin + 0x60u, stubAddress(0));
                stubs().effect = &readMatrix181;
                const uint64_t result = invoke<&Game_UpdateClumpAt_C03691>(f.env, guest, kAddr_Game_UpdateClumpAt_C03691,
                                                                           gptr<void>(kSelf));
                GA2T_CHECK(result == 1u && stubs().seen.size() == 1u);
                if (stubs().seen.size() == 1u)
                {
                    const Seen &s = stubs().seen[0];
                    GA2T_CHECK(s.a0 == kClump && static_cast<uint32_t>(s.a1) == kStack - 0x50u);
                    const float expect[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 2, -3, 5, 1};
                    for (uint32_t i = 0; i < 16u; ++i)
                        GA2T_CHECK(g_row181[i] == floatBitsOf(expect[i]));
                }
                // world = matrix * local: the local scales by 2, so the translation stays and the diagonal doubles
                GA2T_CHECK(get32(kFrameNode + 0x70u) == floatBitsOf(2.0f) && get32(kFrameNode + 0x70u + 0x30u) == floatBitsOf(2.0f) &&
                           get32(kFrameNode + 0x70u + 0x34u) == floatBitsOf(-3.0f) &&
                           get32(kFrameNode + 0x70u + 0x38u) == floatBitsOf(5.0f));
                GA2T_CHECK(!guest || f.env.preserved());
            }
        }

        // ---------------------------------------------------------------- C01350
        void entryCases181()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kState = 0xcf4u, kSlots = 0x130u, kKind = 0xa98u, kData = 0xa8cu, kEntryState = 0xcfcu;
            constexpr uint32_t kCursor = 0xd00u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kState = 0xe30u, kSlots = 0x1b8u, kKind = 0xbd4u, kData = 0xbc8u, kEntryState = 0xe38u;
            constexpr uint32_t kCursor = 0xe3cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kState = 0x109cu, kSlots = 0x180u, kKind = 0xe40u, kData = 0xe34u, kEntryState = 0x10a4u;
            constexpr uint32_t kCursor = 0x10a8u;
#else
            constexpr uint32_t kState = 0xe34u, kSlots = 0x1b8u, kKind = 0xbd8u, kData = 0xbccu, kEntryState = 0xe3cu;
            constexpr uint32_t kCursor = 0xe40u;
#endif
            constexpr uint32_t kEntry = kA181, kImage = kEntry + 0x10u, kObject = kA181 + 0x1000u, kTexPool = kB181,
                               kRasterPool = kB181 + 0x1000u, kTexels = kB181 + 0x2000u, kOwner = 0x00120000u;
            constexpr uint32_t kIndex = 2u, kOld = 0x80003000u, kSlot = kSelf + kSlots + 4u * kIndex;
            const auto setup = [&](uint32_t state, uint32_t kind, uint8_t magic, uint32_t old) {
                std::memset(mem(kSelf), 0, 0x1200u);
                std::memset(mem(kEntry), 0, 0x200u);
                std::memset(mem(kObject), 0, 0x200u);
                put32(kSelf + 4u, kObject); // C01346 runs: it leaves -1 in its cursor for an entry that is not active
                put32(kSelf + kEntryState, 7u);
                put32(kSelf + kCursor, 0x1234u);
                put32(kSelf + kState, state);
                put32(kSelf + kKind + 0x30u * kIndex, kind);
                put32(kSelf + kData + 0x30u * kIndex, kEntry);
                put32(kSlot, old);
                mem(kImage)[0] = magic;
                put16(kImage + 4u, 1u);
                put16(kImage + 6u, 0u);
                put32(kImage + 8u, 0x100u);          // pixels at image +0x100
                mem(kImage + 8u + 6u)[0] = 0x13u;    // 8 bit
                put16(kImage + 8u + 0x10u, 16u);
                put16(kImage + 8u + 0x12u, 16u);
                AxlFixedMemPool_Init(gptr<void>(kData_TexPool_t171), kTexPool, 0x60, 0x60);
                AxlFixedMemPool_Init(gptr<void>(kData_RasterPool_t171), kRasterPool, 0x40, 0x20);
                put32(kData_TexList_t171, kData_TexList_t171);
                put32(kData_TexList_t171 + 4u, kData_TexList_t171);
                put32(kData_RasterOwner_t171, 0x77u);
                put32(kData_RasterOwner_t171 + 4u, stubAddress(0));
                put32(kData_RasterOwner_t171 + 0xcu, 0u);
                std::strcpy(reinterpret_cast<char *>(mem(kData_Str_TexName_C01350)), "tex");
                std::strcpy(reinterpret_cast<char *>(mem(kData_Str_ImagePrefix_t171)), "I:");
                stubs().results[0] = {kTexels, kTexels};
            };
            const auto call = [&](Fixture &f, bool guest, int64_t mode) {
                return invoke<&Game_LoadEntryTexture_C01350>(f.env, guest, kAddr_Game_LoadEntryTexture_C01350, gptr<void>(kSelf),
                                                             mode, static_cast<int32_t>(kIndex));
            };
            for (const bool guest : {true, false})
            {
                for (const uint32_t state : {0u, 1u, 2u, 0xffffffffu})
                    for (const uint32_t kind : {0u, 1u, 2u, 3u, 4u, 5u, 0xffffffffu})
                    {
                        Fixture f;
                        setup(state, kind, 0x20u, kOld);
                        const uint64_t result = call(f, guest, 0);
                        const bool runs = state < 2u;
                        GA2T_CHECK(result == 0u);
                        GA2T_CHECK(released() == (runs ? std::vector<uint32_t>{kOld} : std::vector<uint32_t>{}));
                        GA2T_CHECK(get32(kSelf + kCursor) == (runs ? 0xffffffffu : 0x1234u));
                        const uint32_t slot = get32(kSlot);
                        if (!runs)
                            GA2T_CHECK(slot == kOld && stubs().seen.empty());
                        else if (kind == 3u)
                        {
                            GA2T_CHECK(slot == kTexPool && stubs().seen.size() == 1u);
                            if (stubs().seen.size() == 1u)
                            {
                                const Seen &s = stubs().seen[0];
                                GA2T_CHECK(s.a0 == 0x77u && s.a1 == 256u);
                                GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(static_cast<uint32_t>(s.a3)))) ==
                                           "I:tex");
                            }
                        }
                        else
                            GA2T_CHECK(slot == 0u && stubs().seen.empty());
                        GA2T_CHECK(!guest || f.env.preserved());
                    }
                { // an image that does not start with a space; an empty slot releases nothing
                    Fixture f;
                    setup(1u, 3u, 0x21u, 0u);
                    put32(kSlot, 0u);
                    GA2T_CHECK(call(f, guest, 0) == 0u && get32(kSlot) == 0u && released().empty() && stubs().seen.empty() &&
                               get32(kSelf + kCursor) == 0xffffffffu);
                }
                { // the texture cannot be made: the slot takes the zero
                    Fixture f;
                    setup(0u, 3u, 0x20u, kOld);
                    put32(kData_RasterOwner_t171 + 4u, 0u);
                    GA2T_CHECK(call(f, guest, 0) == 0u && get32(kSlot) == 0u);
                }
                for (const uint32_t word : {0x3u, 0xfffffffeu})
                {
                    Fixture f;
                    setup(2u, 3u, 0x20u, kOld);
                    put32(kEntry, word);
                    GA2T_CHECK(call(f, guest, 1) == (word & 1u) && get32(kSlot) == kOld && get32(kSelf + kCursor) == 0x1234u);
                }
                for (const int64_t mode : {int64_t{2}, int64_t{-1}, static_cast<int64_t>(0x100000000ll),
                                           static_cast<int64_t>(0x100000001ll)})
                {
                    Fixture f;
                    setup(0u, 3u, 0x20u, kOld);
                    put32(kEntry, 1u);
                    GA2T_CHECK(call(f, guest, mode) == 0u && get32(kSlot) == kOld && released().empty() &&
                               get32(kSelf + kCursor) == 0x1234u && stubs().seen.empty());
                }
            }
        }
    }

    // ---------------------------------------------------------------- C00483, C00942
    int runW181Threads()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEntry0 = 0x0011a4e0u, kEntry1 = 0x00134098u, kGp = 0x004ee3f0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEntry0 = 0x0011a638u, kEntry1 = 0x00134af0u, kGp = 0x0050bf70u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntry0 = 0x0011a560u, kEntry1 = 0x00134758u, kGp = 0x004f0070u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntry0 = 0x0011a638u, kEntry1 = 0x00134c50u, kGp = 0x0051a7f0u;
#else
        constexpr uint32_t kEntry0 = 0x0011a638u, kEntry1 = 0x00134af0u, kGp = 0x0050d3f0u;
#endif
        using namespace w173;
        for (const int priority : {0, 5, 200}) // 0: C00483; 200: a priority the kernel refuses
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            const uint32_t entry = priority == 0 ? kEntry0 : kEntry1;
            world.runtime.registerFunction(entry, [](uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; });
            bool done = false;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    ctx.cop0_status |= 0x10001u;
                    const uint32_t stack = priority == 0 ? kData_Stack_C00483 : kData_Stack_C00942;
                    const uint32_t idWord = priority == 0 ? kData_Word_ThreadId_C00483 : kData_Word_ThreadId_C00942;
                    put32(idWord, 0x5555u);
                    put32(kData_Word_Request_C00942, 0x66u);
                    put32(kData_Word_Status_C00942, 0x77u);
                    const uint64_t result =
                        priority == 0 ? enter<&Common_StartThread_C00483>(kAddr_Common_StartThread_C00483, ctx, rt, {})
                                      : enter<&Common_StartThread_C00942>(kAddr_Common_StartThread_C00942, ctx, rt,
                                                                          {static_cast<uint64_t>(priority)});
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                    const int id = static_cast<int32_t>(get32(idWord));
                    if (priority != 0)
                        GA2T_CHECK(get32(kData_Word_Request_C00942) == 0u && get32(kData_Word_Status_C00942) == 0u);
                    else
                        GA2T_CHECK(get32(kData_Word_Request_C00942) == 0x66u);
                    if (priority == 200)
                    {
                        GA2T_CHECK(id < 0 && static_cast<int32_t>(result) < 0);
                        return;
                    }
                    GA2T_CHECK(id > 0 && result == 0u);
                    const auto *thread = rt.eeScheduler().thread(id);
                    GA2T_CHECK(thread != nullptr);
                    if (!thread)
                        return;
                    GA2T_CHECK(thread->entry == entry && thread->stack == stack && thread->stackSize == 0x1000u &&
                               thread->gp == kGp && thread->initialPriority == (priority == 0 ? 9 : priority));
                    GA2T_CHECK(thread->status != EeThreadStatus::Dormant);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(done);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW181Threads);

    int runW181Init()
    {
        const int before = counters().failures;
        texManagerCases181();
        frameCases181();
        poolPairCases181();
        screamCases181();
        clumpCases181();
        entryCases181();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW181Init);
}
GA2_END_DISC_NS

// t197: the two model object constructors and the display list entry creation.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t162_support.h"
#include "w_t197_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        // ------------------------------------------------------------------------------------- C02432, C06975
        constexpr uint32_t kSystem = 0x00610000u, kList = 0x00611000u, kSentinel = 0x00611100u, kOwner = 0x00620000u,
                           kTable = 0x00630000u, kDesc = 0x00800000u, kClump = 0x00801000u, kFrames = 0x00802000u,
                           kMaterials = 0x00803000u, kElements = 0x00804000u, kAtomics = 0x00805000u, kKeys = 0x00806000u,
                           kMotion = 0x00808000u, kState = 0x00807000u, kObjects = 0x00810000u, kAtoms = 0x00820000u,
                           kHeap = 0x00900000u, kMatrix = 0x00640000u;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kDescSlot = 0x5b4u, kPools = 0x5c0u, kDescAt = 0x1cu;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kDescSlot = 0x664u, kPools = 0x670u, kDescAt = 0x18u;
#else
        constexpr uint32_t kDescSlot = 0x728u, kPools = 0x734u, kDescAt = 0x18u;
#endif

        void seedObjects197()
        {
            seedHeap(kData_Heap_Default, kHeap, 0x10000u);
            // the handle tables of the object base
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            const uint32_t words[][2] = {{kPool + 4u, kSlots},      {kPool + 8u, kSlots + 0x10u}, {kPool + 0x14u, kTags},
                                         {kPool + 0x18u, kTags + 0x10u}, {kPool + 0x20u, kFree},  {kPool + 0x24u, kFree},
                                         {kPool + 0x28u, kFree + 0x10u}, {kPool + 0x2cu, kFree + 0x20u}};
            for (const auto &w : words)
                put32(w[0], w[1]);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            // the model system's list, the owner and its descriptor
            put32(kData_Ptr_ModelSystem_t197, kSystem);
            put32(kSystem + 4u, kList);
            put32(kList + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_Word_ModelSerial_t197, 41u);
            put32(kData_Ptr_ModelOwner_t197, kOwner);
            put32(kOwner + kDescSlot, kTable);
            put32(kTable + kDescAt, kDesc);
            put32(kOwner + 0x448u, 0xfeed1234u);
            // the clone's pools and the descriptor: two atomics, frames and materials
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            AxlFixedMemPool_Init(gptr<void>(kOwner + kPools), kObjects, 0x800u, 0x400u);
            AxlFixedMemPool_Init(gptr<void>(kOwner + kPools + 0x18u), kAtoms, 0x2000u, 0x800u);
            put32(kDesc + 0xcu, kClump);
            put32(kDesc + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 2u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x14u, 2u);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x1cu, 2u);
            put32(kClump + 0x20u, kState);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t frame = kFrames + 0xc0u * i, material = kMaterials + 0x80u * i, element = kElements + 0x100u * i;
                put32(frame, i + 1u);
                put32(frame + 0xcu, i == 0u ? 0u : 1u);
                put32(frame + 0x1cu, i == 0u ? 2u : 0u);
                put32(material, 0xaa01u + i);
                put32(material + 0x50u, element + 0x10u);
                put32(material + 0x54u, element + 0x10u);
                put32(material + 0x58u, 1u);
                put32(element + 0x10u, material + 0x50u);
                put32(kAtomics + 0x40u * i + 0x10u, kKeys);
                put32(kAtomics + 0x40u * i + 0x14u, kKeys + 4u);
            }
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kMatrix + 4u * i, 0x40000000u + i * 0x111u);
        }

        uint32_t objectModel197(uint32_t handler, uint32_t update)
        {
            const uint32_t object = C00059(0x160u).addr;
            (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, handler, 0u);
            put32(object + 0x8u, kData_Vtbl_ModelObj_t197);
            put32(object + 0x2cu, kData_Vtbl_ModelObj2C_t197);
            put32(object + 0x24u, kData_Vtbl_ModelObj24_t197);
            put32(kData_Word_ModelSerial_t197, 42u);
            put32(object + 0x50u, update);
            const uint32_t record = C00059(0x28u).addr;
            const uint32_t words[10] = {3u, 0u, 0u, 0u, 0u, 0u, 0u, kData_Vtbl_ModelRecord_t197, 0u, 0u};
            for (uint32_t i = 0; i < 10u; ++i)
                put32(record + 4u * i, words[i]);
            put32(object + 0x60u, record);
            C00422(gptr<void>(kList), record);
            return object;
        }
        void cloneModel197(uint32_t object, uint32_t desc)
        {
            const uint32_t clone = Common_CloneModel_C00641(gptr<void>(kOwner + kPools), gptr<void>(desc)).addr;
            put32(object + 0x64u, clone);
            Axl_SetFloat_4(gptr<void>(get32(clone + 4u)), 0.0f);
            Axl_SetWord_0(gptr<void>(get32(get32(object + 0x64u) + 4u)), 1u);
        }

        void createObject197(Env &env)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kHandler = 0x1996b8u, kUpdate = 0x1994b8u, kCallback = 0x1993b8u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kHandler = 0x1a7720u, kUpdate = 0x1a7520u, kCallback = 0x1a7420u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kHandler = 0x19b158u, kUpdate = 0x19af58u, kCallback = 0x19ae58u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kHandler = 0x1accc0u, kUpdate = 0x1acac0u, kCallback = 0x1ac9c0u;
#else
            constexpr uint32_t kHandler = 0x1a82a8u, kUpdate = 0x1a80a8u, kCallback = 0x1a7fa8u;
#endif
            for (const uint32_t value : {0u, 0x89abcdefu})
            {
                uint32_t got = 0u, want = 1u;
                same(env, seedObjects197,
                     [&] {
                         got = static_cast<uint32_t>(invoke<&Common_CreateModelObject_C02432>(
                             env, value != 0u, kAddr_Common_CreateModelObject_C02432, value));
                     },
                     [&] {
                         const uint32_t object = objectModel197(kHandler, kUpdate);
                         const uint32_t record = get32(object + 0x60u);
                         put32(record + 0x24u, object);
                         put32(record + 0x20u, kCallback);
                         put32(record + 0x18u, 1u);
                         put32(record + 0x10u, 1u);
                         cloneModel197(object, kDesc);
                         put32(object + 0x68u, value);
                         want = object;
                     },
                     __LINE__);
                GA2T_CHECK(got == want && want >= kHeap && want < kHeap + 0x10000u);
                GA2T_CHECK(get32(want + 0x64u) == kObjects || get32(want + 0x64u) == kObjects + 0x400u);
            }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void createObjectAt197(Env &env)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kHandler = 0x196798u, kUpdate = 0x196d38u, kCallback = 0x1969d0u;
#else
            constexpr uint32_t kHandler = 0x198238u, kUpdate = 0x1987d8u, kCallback = 0x198470u;
#endif
            for (const uint32_t value : {0u, 0x89abcdefu})
            {
                uint32_t got = 0u, want = 1u;
                same(env, seedObjects197,
                     [&] {
                         got = static_cast<uint32_t>(invoke<&Common_CreateModelObjectAt_C06975>(
                             env, value != 0u, kAddr_Common_CreateModelObjectAt_C06975, gptr<void>(kDesc), gptr<void>(kMatrix),
                             value, -12.5f));
                     },
                     [&] {
                         const uint32_t object = objectModel197(kHandler, kUpdate);
                         const uint32_t record = get32(object + 0x60u);
                         put32(record + 0x10u, 1u);
                         put32(record + 0x18u, 1u);
                         put32(record + 0x20u, kCallback);
                         put32(record + 0x24u, object);
                         cloneModel197(object, kDesc);
                         std::memcpy(mem(get32(object + 0x64u) + 0x10u), mem(kMatrix), 0x40u);
                         std::memcpy(mem(object + 0x70u), mem(kMatrix), 0x40u);
                         put32(object + 0x6cu, value);
                         put32(object + 0x68u, 0u);
                         putF(object + 0xb0u, -12.5f);
                         put32(object + 0xb4u, 0xfeed1234u);
                         want = object;
                     },
                     __LINE__);
                GA2T_CHECK(got == want && want >= kHeap && want < kHeap + 0x10000u);
            }
        }
#endif

        // ------------------------------------------------------------------------------------------ C00532
        constexpr uint32_t kEntries = 0x00a00000u, kBlock = 0x00a10000u, kAllocator = 0x00a20000u, kPoints = 0x00a30000u,
                           kRenderer = 0x00a40000u, kChunk = 0x00dc0000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kModes = 0x2da3c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModes = 0x2f6bd8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kModes = 0x2dbf48u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModes = 0x304e58u;
#else
        constexpr uint32_t kModes = 0x2f7cd8u;
#endif
        uint32_t nameSeen[2];
        void captureAlloc197(unsigned stub, R5900Context *ctx)
        {
            if (stub != 0u)
                return;
            for (uint32_t i = 0; i < 2u; ++i)
                nameSeen[i] = static_cast<uint32_t>(get(*ctx, 8u + i));
        }

        void seedList197(uint32_t free)
        {
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
            put32(kRenderer + 0x3cu, stubAddress(2));
            put32(kRenderer + 0x40u, stubAddress(3));
            put32(kData_Word_7fd7f8_t118, 3u);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
                put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
                put32(kModes + 4u * i, i == 2u ? 0x12u : 2u + i);
            }
            AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197), kEntries, 0x100u, 0x80u);
            while (get32(kData_Obj_DisplayListPool_t197 + 0xcu) > free)
                (void)AxlFixedMemPool_Alloc(gptr<void>(kData_Obj_DisplayListPool_t197));
            std::memset(mem(kEntries), 0xa5, 0x100u);
            std::memset(mem(kBlock), 0x5a, 0x1000u);
            if (free == 2u)
            {
                put32(kEntries, kEntries + 0x80u); // the free list, again after the fill
                put32(kEntries + 0x80u, 0u);
            }
            put32(kData_Ptr_DisplayListAlloc_t197, kAllocator);
            put32(kAllocator, 0x1234abcdu);
            put32(kAllocator + 4u, stubAddress(0));
            put32(kData_Word_DisplayListTag_t197, 0x44332211u);
            *mem(kData_Word_DisplayListTag_t197 + 4u) = 0x85u;
            for (uint32_t i = 0; i < 64u; ++i)
                put32(kPoints + 4u * i, 0x3f800000u + 0x1234u * i);
            stubs().results[0] = {kBlock};
            stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
            stubs().results[3] = {0x11u};
            stubs().effect = captureAlloc197;
        }

        // The listing's writes and calls for an entry that could be taken.
        uint32_t listModel197(int64_t kind, int64_t count, uint32_t points, uint32_t value)
        {
            const uint32_t entry = AxlFixedMemPool_Alloc(gptr<void>(kData_Obj_DisplayListPool_t197)).addr;
            const uint32_t n = static_cast<uint32_t>(count), kindWord = static_cast<uint32_t>(kind);
            const uint32_t pointBytes = ((n * 12u + 0x2bu) >> 4u) << 4u;
            const uint32_t mode = get32(kModes + kindWord * 4u);
            const uint32_t size = static_cast<uint32_t>(Axl_SubmitChunks_C04763(mode, static_cast<uint64_t>(count)));
            const uint32_t quads = (size + 15u) >> 4u;
            (void)::ga2::call<uint32_t(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
                stubAddress(0), 0x1234abcdu, pointBytes + quads * 32u, 16u, kData_Str_DisplayListAllocFile_t197,
                kData_Str_DisplayListAllocName_t197, 0x31fu);
            const uint32_t fields[][2] = {{0x8u, 2u},       {0xcu, value},    {0x10u, 0x40000000u}, {0x14u, 0u},
                                          {0x18u, 0x44332211u}, {0x28u, kBlock}, {0x34u, ~0u},       {0x38u, ~0u},
                                          {0x3cu, 0u},      {0x40u, 0u},      {0x44u, 0u},          {0x48u, 0u},
                                          {0x4cu, 0u},      {0x50u, 0u},      {0x54u, 0u},          {0x58u, 0u},
                                          {0x5cu, 0u},      {0x60u, 0x3f800000u}, {0x64u, 0x3f800000u}, {0x68u, 0u},
                                          {0x6cu, 0u},      {0x78u, 0u},      {0x7cu, 0u}};
            for (const auto &f : fields)
                put32(entry + f[0], f[1]);
            *mem(entry + 0x1cu) = 0x85u;
            put32(kBlock, 1u);
            put32(kBlock + 4u, kindWord);
            put32(kBlock + 8u, n);
            put32(kBlock + 0xcu, n);
            put32(kBlock + 0x10u, kBlock + pointBytes);
            put32(kBlock + 0x14u, kBlock + pointBytes + quads * 16u);
            *mem(kBlock + 0x18u) = 0u; // (1 + 1) & 1
            *mem(kBlock + 0x19u) = 1u;
            if (points != 0u)
                std::memcpy(mem(kBlock + 0x1cu), mem(points), n * 12u);
            else
                for (int64_t i = 0; i < count; ++i)
                {
                    put32(kBlock + 0x1cu + 12u * static_cast<uint32_t>(i), 0u);
                    put32(kBlock + 0x20u + 12u * static_cast<uint32_t>(i), 0u);
                    put32(kBlock + 0x24u + 12u * static_cast<uint32_t>(i), 0x80ffffffu);
                }
            (void)Common_DrawColorPoints_C00523(gptr<void>(kBlock + pointBytes), static_cast<int32_t>(kindWord),
                                                gptr<void>(kBlock + 0x1cu), static_cast<int32_t>(n));
            return entry;
        }

        void displayList197(Env &env)
        {
            struct Case
            {
                int64_t kind, count;
                uint32_t points, free;
            };
            const Case cases[] = {{1, 4, kPoints, 2u}, {2, 7, 0u, 2u}, {6, 1, 0u, 1u}, {3, 0, 0u, 2u},
                                  {4, 0, kPoints, 2u}, {5, 3, kPoints, 0u}};
            int index = 0;
            for (const Case &c : cases)
            {
                uint32_t got = 1u, want = 2u;
                uint32_t mine[2]{}, theirs[2]{};
                std::array<uint64_t, 4> first{}, second{};
                const auto allocation = [](std::array<uint64_t, 4> &x) {
                    x = {};
                    for (const Seen &s : stubs().seen)
                        if (s.stub == 0u)
                            x = {s.a0, s.a1, s.a2, s.a3};
                };
                const bool guest = (index++ & 1) == 0;
                same(env, [&] { seedList197(c.free); std::memset(nameSeen, 0, sizeof nameSeen); },
                     [&] {
                         got = static_cast<uint32_t>(invoke<&CalcDisplayListBufferSize>(
                             env, guest, kAddr_CalcDisplayListBufferSize, c.kind, c.count, gptr<const void>(c.points), 0x77u));
                         std::memcpy(mine, nameSeen, sizeof mine);
                         allocation(first);
                     },
                     [&] {
                         want = c.free == 0u ? 0u : listModel197(c.kind, c.count, c.points, 0x77u);
                         std::memcpy(theirs, nameSeen, sizeof theirs);
                         allocation(second);
                     },
                     __LINE__);
                GA2T_CHECK(got == want && (c.free == 0u ? want == 0u : want >= kEntries));
                GA2T_CHECK(first == second && std::memcmp(mine, theirs, sizeof mine) == 0);
                if (c.free != 0u)
                    GA2T_CHECK(first[3] == kData_Str_DisplayListAllocFile_t197 &&
                               mine[0] == kData_Str_DisplayListAllocName_t197 && mine[1] == 0x31fu);
            }
        }

        // A kind outside 1..6 prints the assertion, breaks and goes on.
        void displayListAssert197()
        {
            for (const int64_t kind : {int64_t{0}, int64_t{7}, int64_t{-1}, int64_t{0x100000001ll}})
            {
                clearArena();
                t162test::World again;
                GA2T_CHECK(again.env.scope.runtime.registerFunction(kRoom, &roomHandler));
                stubs().reset();
                fresh(again.env);
                seedList197(2u);
                put32(kModes - 4u, 2u);
                // the test's own format, so that the output shows the other four arguments
                t162test::text(kData_Str_DisplayListFmt_t197, "A %x %u %x %x\n");
                again.env.ctx.cop0_epc = 0u;
                invoke<&CalcDisplayListBufferSize>(again.env, false, kAddr_CalcDisplayListBufferSize, kind, int64_t{1},
                                                   gptr<const void>(0u), 0u);
                GA2T_CHECK(again.lastBreak() == kAddr_CalcDisplayListBufferSize + 0xb0u);
                const std::string want = t162test::format("A %x %u %x %x\n", kData_Str_DisplayListFile_t197, 0x2aau,
                                                          kData_Str_DisplayListFunc_t197, kData_Str_DisplayListExpr_t197);
                // the draw that goes on after the break may print warnings of its own behind it
                GA2T_CHECK(again.out().compare(0u, want.size(), want) == 0);
                GA2T_CHECK(get32(kBlock + 4u) == static_cast<uint32_t>(kind));
            }
        }
    }

    int runW197Objects()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        createObject197(env);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        createObjectAt197(env);
#endif
        GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
        displayList197(env);
        displayListAssert197();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW197Objects);
}
GA2_END_DISC_NS

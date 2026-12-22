// t196: the slot panel release (C03416), the waiting panel promotion (C03422), the sliding panel step (C03410), the two
// model task constructors (C02509, C06976) and the cursor sprite (C07191). Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t181test;
    using t185test::putF;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kN = 3u, kOuter = 3u, kUpper = 0x18u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kN = 4u, kOuter = 4u, kUpper = 0x20u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kN = 3u, kOuter = 3u, kUpper = 0x18u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kN = 6u, kOuter = 5u, kUpper = 0x30u;
#else
        constexpr uint32_t kN = 4u, kOuter = 4u, kUpper = 0x20u;
#endif
        constexpr uint32_t kObj = 0x00900000u, kPanelMemory = 0x00a40000u, kNodeMemory = 0x00a50000u, kLists = 0x00a60000u;

        void seedPools196()
        {
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_SlotPanel_t196), kPanelMemory, 0x2000, 0x40);
            put32(kData_Pool_SlotPanel_t196 + 0xcu, 0u);
            put32(kData_Pool_SlotPanel_t196 + 0x10u, 0u);
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_CgNodes_t173), kNodeMemory, 0x2000, 0x40);
            put32(kData_Pool_CgNodes_t173 + 0xcu, 0u);
            put32(kData_Pool_CgNodes_t173 + 0x10u, 0u);
        }
        std::vector<uint32_t> freeList(uint32_t pool)
        {
            std::vector<uint32_t> blocks;
            for (uint32_t block = get32(pool + 0x10u); block != 0u && blocks.size() < 128u; block = get32(block))
                blocks.insert(blocks.begin(), block);
            return blocks;
        }
        // a CG node of type 3 alone in its own list: head {next, prev} at kLists + 0x10 * i
        uint32_t listOf(uint32_t i) { return kLists + 0x10u * i; }
        uint32_t node196(uint32_t i, uint32_t key)
        {
            const uint32_t node = kNodeMemory + 0x40u * i, head = listOf(i);
            put32(head, node);
            put32(head + 4u, node);
            put32(node, head);
            put32(node + 4u, head);
            put32(node + 8u, 3u);
            put32(node + 0xcu, key);
            return node;
        }
        // a panel object with nothing to release but itself
        uint32_t object196()
        {
            const uint32_t object = heapTake(0x200u);
            std::memset(mem(object), 0, 0x200u);
            return object;
        }
        uint32_t panel196(uint32_t i, uint32_t node, uint32_t first, uint32_t second)
        {
            const uint32_t panel = kPanelMemory + 0x40u * i;
            std::memset(mem(panel), 0, 0x40u);
            put32(panel + 4u, listOf(i));
            put32(panel + 0x10u, first);
            put32(panel + 0x14u, second);
            put32(panel + 0x18u, node);
            return panel;
        }

        // ---------------------------------------------------------------- C03416
        void releaseCases()
        {
            Fixture f;
            seedPools196();
            const uint32_t before = heapUsed();
            std::memset(mem(kObj), 0, 0x200u);
            std::vector<uint32_t> panels, nodes, slots;
            uint32_t i = 0u;
            for (uint32_t row = 0u; row < 2u; ++row)
                for (uint32_t column = 0u; column < kN; ++column)
                    for (uint32_t k = 0u; k < 2u; ++k, ++i)
                    {
                        const uint32_t slot = kObj + 0x50u + 8u * (kN * row + column) + 4u * k;
                        slots.push_back(slot);
                        if (i % 5u == 2u)
                            continue; // an empty slot
                        const bool hasNode = i % 3u != 1u;
                        const uint32_t node = hasNode ? node196(i, 0x100u + i) : 0u;
                        const uint32_t panel = panel196(i, node, i % 2u == 0u ? object196() : 0u,
                                                        i % 4u < 2u ? object196() : 0u);
                        put32(slot, panel);
                        panels.push_back(panel);
                        if (hasNode)
                            nodes.push_back(node);
                    }
            const uint32_t past = kObj + 0x50u + 16u * kN;
            put32(past, 0x12345678u);
            put32(kObj + 0x4cu, 0x12345678u);
            f.env.prepare();
            Game_ReleaseSlotPanels_C03416(gptr<void>(kObj));
            for (const uint32_t slot : slots)
                GA2T_CHECK(get32(slot) == 0u);
            GA2T_CHECK(get32(past) == 0x12345678u && get32(kObj + 0x4cu) == 0x12345678u);
            GA2T_CHECK(freeList(kData_Pool_SlotPanel_t196) == panels);
            GA2T_CHECK(freeList(kData_Pool_CgNodes_t173) == nodes);
            for (const uint32_t panel : panels)
                GA2T_CHECK(get32(panel + 0x10u) == 0u && get32(panel + 0x14u) == 0u && get32(panel + 0x18u) == 0u);
            GA2T_CHECK(heapUsed() == before);
        }

        // ---------------------------------------------------------------- C03422
        void promoteCases()
        {
            for (uint32_t shift = 0u; shift < 6u; ++shift)
            {
                Fixture f;
                seedPools196();
                const uint32_t before = heapUsed();
                std::memset(mem(kObj), 0, 0x200u);
                struct Slot
                {
                    uint32_t at, upper, lower, node, key;
                };
                std::vector<Slot> all;
                std::vector<uint32_t> released, releasedNodes;
                uint32_t i = 0u;
                const uint32_t keys[] = {0x44bu, 0x44cu, 0x1000u, 0xffffffffu, 0u};
                for (uint32_t outer = 0u; outer < kOuter; ++outer)
                    for (uint32_t k = 0u; k < 2u; ++k, ++i)
                    {
                        Slot slot{kObj + 0x50u + 8u * outer + 4u * k, 0u, 0u, 0u, 0u};
                        const uint32_t pick = (i + shift) % 6u; // 5 keys and a panel without a node
                        if ((i + shift) % 4u != 3u)
                        {
                            const uint32_t node = i % 2u == 0u ? node196(32u + i, 0x7777u) : 0u;
                            slot.upper = panel196(32u + i, node, object196(), i % 3u == 0u ? object196() : 0u);
                            put32(slot.at + kUpper, slot.upper);
                            released.push_back(slot.upper);
                            if (node != 0u)
                                releasedNodes.push_back(node);
                        }
                        if ((i + shift) % 7u != 5u)
                        {
                            if (pick != 5u)
                            {
                                slot.key = keys[pick];
                                slot.node = node196(i, slot.key);
                            }
                            slot.lower = panel196(i, slot.node, object196(), 0u);
                            put32(slot.at, slot.lower);
                        }
                        all.push_back(slot);
                    }
                const uint32_t objects = heapUsed();
                GA2T_CHECK(objects > before);
                f.env.prepare();
                Game_PromoteWaitingPanels_C03422(gptr<void>(kObj));
                for (const Slot &slot : all)
                {
                    GA2T_CHECK(get32(slot.at) == 0u);
                    GA2T_CHECK(get32(slot.at + kUpper) == slot.lower);
                    if (slot.node != 0u)
                    {
                        const uint32_t want = slot.key >= 0x44cu ? slot.key - 0x258u : slot.key;
                        GA2T_CHECK(get32(slot.node + 0xcu) == want);
                    }
                    if (slot.lower != 0u)
                        GA2T_CHECK(get32(slot.lower + 0x10u) != 0u && get32(slot.lower + 0x18u) == slot.node);
                }
                GA2T_CHECK(freeList(kData_Pool_SlotPanel_t196) == released);
                GA2T_CHECK(freeList(kData_Pool_CgNodes_t173) == releasedNodes);
                for (const uint32_t panel : released)
                    GA2T_CHECK(get32(panel + 0x10u) == 0u && get32(panel + 0x14u) == 0u && get32(panel + 0x18u) == 0u);
            }
        }

        // ---------------------------------------------------------------- C03410
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kS = 4u, kGap = 0x68u, kId = 0x64u, kState = 0x60u;
#else
        constexpr uint32_t kS = 0u, kGap = 0x64u, kId = 0x60u, kState = 0x5cu;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTimer = 0x98u;
#else
        constexpr uint32_t kTimer = 0xa4u;
#endif
        struct Slide
        {
            const char *name;
            uint32_t flags, word0;
            float alpha, elapsed, closeTime; // closeTime < 0: no old object
            bool limitBit;
            // expected
            float wantAlpha, wantElapsed, wantX, wantY;
            uint32_t wantFlags, wantWord0;
            bool closed;
        };

        void slideCase(const Slide &c)
        {
            Fixture f;
            seedPools196();
            std::memset(mem(kObj), 0, 0x200u);
            // curve 1: sample i is 40 * i / 4096
            for (uint32_t i = 0u; i < 100u; ++i)
                put16(kData_CurveTable + (100u + i) * 2u, static_cast<uint16_t>(40u * i));
            const uint32_t first = object196(), before = heapUsed();
            const uint32_t old = c.closeTime < 0.0f ? 0u : object196();
            put32(first, 2u);
            if (old != 0u)
                put32(old, 2u);
            put32(kObj, c.word0);
            put32(kObj + 0xcu, c.limitBit ? 0x02000000u : 0xfdffffffu);
            put32(kObj + 0x10u, first);
            put32(kObj + 0x14u, old);
            putF(kObj + 0x1cu, -1.0f);
            putF(kObj + 0x20u, -2.0f);
            putF(kObj + 0x2cu, 110.0f);
            putF(kObj + 0x30u, 220.0f);
            putF(kObj + 0x34u, c.alpha);
            putF(kObj + 0x38u + kS, c.closeTime < 0.0f ? 0.5f : c.closeTime);
            put32(kObj + 0x3cu + kS, c.flags);
            put32(kObj + 0x40u + kS, 1u);
            putF(kObj + 0x44u + kS, 3.0f);  // duration
            putF(kObj + 0x48u + kS, 2.0f);  // fade time
            putF(kObj + 0x4cu + kS, 4.0f);  // close time
            putF(kObj + 0x50u + kS, 10.0f); // from
            putF(kObj + 0x54u + kS, 20.0f);
            putF(kObj + 0x58u + kS, c.elapsed);
            // the gap step: a gap, a slot id outside the four slots (so its flag is not set)
            put32(kObj + kGap, 0x12345u);
            put32(kObj + kId, 7u);
            f.env.prepare();
            Game_StepSlidingPanel_C03410(gptr<void>(kObj), 0.5f);
            const auto same = [&](uint32_t at, float want) {
                const bool ok = get32(at) == floatBitsOf(want);
                if (!ok)
                    std::fprintf(stderr, "t196 slide %s +%x: got %g want %g\n", c.name, at - kObj,
                                 static_cast<double>(floatOf(get32(at))), static_cast<double>(want));
                GA2T_CHECK(ok);
            };
            same(kObj + 0x34u, c.wantAlpha);
            same(kObj + 0x58u + kS, c.wantElapsed);
            same(kObj + 0x1cu, c.wantX);
            same(kObj + 0x20u, c.wantY);
            GA2T_CHECK(get32(kObj + 0x3cu + kS) == c.wantFlags);
            GA2T_CHECK(get32(kObj) == c.wantWord0);
            // the gap step cleared its words
            GA2T_CHECK(get32(kObj + kGap) == 0u && get32(kObj + kId) == 0u && get32(kObj + kState) == 0xffffffffu);
            // the timers of the two objects: capped at 0.1 (0x3dcccccc)
            GA2T_CHECK(get32(first + kTimer) == 0x3dccccccu);
            if (c.closeTime < 0.0f)
                GA2T_CHECK(get32(kObj + 0x14u) == 0u);
            else if (c.closed)
            {
                GA2T_CHECK(get32(kObj + 0x14u) == 0u && get32(kObj + 0x38u + kS) == 0x3f800000u);
                GA2T_CHECK(heapUsed() == before);
            }
            else
            {
                GA2T_CHECK(get32(kObj + 0x14u) == old && get32(old + kTimer) == 0x3dccccccu);
                same(kObj + 0x38u + kS, c.closeTime + 0.125f);
            }
        }

        void slideCases()
        {
            const float q = 1000.0f / 4096.0f; // curve 1 at 0.25
            const float x = 10.0f + 100.0f * q, y = 20.0f + 200.0f * q;
#if GA2_DISC_IS(EIGOU_1)
            const bool eigou = true;
#else
            const bool eigou = false;
#endif
            const Slide cases[] = {
                {"idle", 0u, 1u, 0.5f, 1.0f, -1.0f, false, 0.5f, 1.0f, -1.0f, -2.0f, 0u, 1u, false},
                {"other bits", 4u, 3u, 0.5f, 1.0f, -1.0f, false, 0.5f, 1.0f, -1.0f, -2.0f, 4u, 3u, false},
                {"close", 0u, 3u, 0.5f, 1.0f, 0.25f, false, 0.5f, 1.0f, -1.0f, -2.0f, 0u, 3u, false},
                {"closed", 0u, 3u, 0.5f, 1.0f, 0.875f, false, 0.5f, 1.0f, -1.0f, -2.0f, 0u, 3u, true},
                {"fade in", 1u, 3u, 0.5f, 1.0f, -1.0f, false, 0.75f, 1.0f, -1.0f, -2.0f, 1u, 3u, false},
                {"faded in", 1u, 3u, 0.75f, 1.0f, -1.0f, false, 1.0f, 1.0f, -1.0f, -2.0f, 0u, 3u, false},
                {"fade out", 1u, 0x11u, 0.5f, 1.0f, -1.0f, false, 0.25f, 1.0f, -1.0f, -2.0f, 1u, 0x11u, false},
                {"faded out", 1u, 0x11u, 0.25f, 1.0f, -1.0f, false, 0.0f, 1.0f, -1.0f, -2.0f, 0u, 0x10u, false},
                {"slide", 2u, 0x11u, 0.5f, 0.25f, -1.0f, false, 0.5f, 0.75f, x, y, 2u, 0x11u, false},
                {"arrives", 2u, 0x11u, 0.5f, 2.5f, -1.0f, false, 0.5f, 3.0f, 110.0f, 220.0f, 0u, 0x10u, false},
                {"arrives, kept", 2u, 0x13u, 0.5f, 2.5f, -1.0f, false, 0.5f, 3.0f, 110.0f, 220.0f, 0u, 0x13u, false},
                {"both, sliding", 3u, 3u, 0.75f, 0.25f, -1.0f, false, 1.0f, 0.75f, x, y, 3u, 3u, false},
                {"both, fading", 3u, 3u, 0.25f, 2.5f, -1.0f, false, 0.5f, 3.0f, 110.0f, 220.0f, 3u, 3u, false},
                {"both done", 3u, 3u, 0.75f, 2.5f, -1.0f, false, 1.0f, 3.0f, 110.0f, 220.0f, 0u, 3u, false},
                // an old object still closing: the panel may not finish while bit 1 of the flag word is clear
                {"old holds", 2u, 0x11u, 0.5f, 2.5f, 0.25f, false, 0.5f, 3.0f, 110.0f, 220.0f, 2u, 0x11u, false},
                {"old does not hold", 2u, 0x13u, 0.5f, 2.5f, 0.25f, false, 0.5f, 3.0f, 110.0f, 220.0f, 0u, 0x13u, false},
                {"old just closed", 2u, 0x11u, 0.5f, 2.5f, 0.875f, false, 0.5f, 3.0f, 110.0f, 220.0f, 0u, 0x10u, true},
                // eigou-1: bit 25 of +0x0c stops the fade in at 0.7
                {"limit", 1u, 3u, 0.5f, 1.0f, -1.0f, true, eigou ? 0.7f : 0.75f, 1.0f, -1.0f, -2.0f,
                 eigou ? 0u : 1u, 3u, false},
                {"below limit", 1u, 3u, 0.25f, 1.0f, -1.0f, true, 0.5f, 1.0f, -1.0f, -2.0f, 1u, 3u, false},
                {"past limit", 1u, 3u, 0.875f, 1.0f, -1.0f, true, eigou ? 0.7f : 1.0f, 1.0f, -1.0f, -2.0f, 0u, 3u, false},
            };
            for (const Slide &c : cases)
                slideCase(c);
        }

        // ---------------------------------------------------------------- C02509, C06976
        constexpr uint32_t kSystem = 0x00700000u, kDesc = 0x00800000u, kClump = 0x00801000u, kFrames = 0x00802000u,
                           kMaterials = 0x00803000u, kElements = 0x00804000u, kAtomics = 0x00805000u, kKeys = 0x00806000u,
                           kState196 = 0x00807000u, kMotion = 0x00808000u, kObjects = 0x00810000u, kAtoms = 0x00820000u,
                           kTable = 0x00809000u, kRoot = 0x00920000u, kSentinel = 0x00920100u, kMatrix = 0x00930000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kDescAt = 0x5b4u, kPoolsAt = 0x5c0u, kNameAt = 0xfcu;
        constexpr uint32_t kTaskA = 0x0019e628u, kHandlerA = 0x0019e3d0u, kDrawA = 0x0019e2a0u;
        constexpr uint32_t kTaskB = 0x00196798u, kHandlerB = 0x00196d38u, kDrawB = 0x001969d0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kDescAt = 0x664u, kPoolsAt = 0x670u, kNameAt = 0xdcu;
        constexpr uint32_t kTaskA = 0x001ac390u, kHandlerA = 0x001ac138u, kDrawA = 0x001ac008u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDescAt = 0x5b4u, kPoolsAt = 0x5c0u, kNameAt = 0xfcu;
        constexpr uint32_t kTaskA = 0x001a00c8u, kHandlerA = 0x0019fe70u, kDrawA = 0x0019fd40u;
        constexpr uint32_t kTaskB = 0x00198238u, kHandlerB = 0x001987d8u, kDrawB = 0x00198470u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDescAt = 0x728u, kPoolsAt = 0x734u, kNameAt = 0xdcu;
        constexpr uint32_t kTaskA = 0x001b1930u, kHandlerA = 0x001b16d8u, kDrawA = 0x001b15a8u;
#else
        constexpr uint32_t kDescAt = 0x664u, kPoolsAt = 0x670u, kNameAt = 0xdcu;
        constexpr uint32_t kTaskA = 0x001acf18u, kHandlerA = 0x001accc0u, kDrawA = 0x001acb90u;
#endif

        void seedWorld196()
        {
            seedDefaultHeap();
            // handle tables of the task base
            constexpr uint32_t kHandles = 0x00940000u, kSlots = 0x00942000u, kTags = 0x00942100u, kFree = 0x00942200u;
            std::memset(mem(kHandles), 0, 0x3000u);
            put32(kHandles + 4u, kSlots);
            put32(kHandles + 8u, kSlots + 0x10u);
            put32(kHandles + 0x14u, kTags);
            put32(kHandles + 0x18u, kTags + 0x10u);
            put32(kHandles + 0x20u, kFree);
            put32(kHandles + 0x24u, kFree);
            put32(kHandles + 0x28u, kFree + 0x10u);
            put32(kHandles + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kHandles);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            // the draw list
            put32(kData_Ptr_DrawRoot_t196, kRoot);
            put32(kRoot + 4u, kRoot + 0x40u);
            put32(kRoot + 0x40u + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_Word_SlgObjCount_t196, 5u);
            // the game system and its model pools
            std::memset(mem(kSystem), 0, 0x800u);
            put32(kData_Ptr_GameSystem_t196, kSystem);
            put32(kSystem + 0x448u, 0xfeed0448u);
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            AxlFixedMemPool_Init(gptr<void>(kSystem + kPoolsAt), kObjects, 2 * 0x400, 0x400);
            AxlFixedMemPool_Init(gptr<void>(kSystem + kPoolsAt + 0x18u), kAtoms, 4 * 0x800, 0x800);
            // one model
            put32(kDesc + 0xcu, kClump);
            put32(kDesc + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 1u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x14u, 1u);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x1cu, 1u);
            put32(kClump + 0x20u, kState196);
            put32(kFrames, 1u);
            put32(kFrames + 0x1cu, 2u);
            put32(kMaterials, 0xaa01u);
            put32(kMaterials + 0x50u, kElements + 0x10u);
            put32(kMaterials + 0x54u, kElements + 0x10u);
            put32(kMaterials + 0x58u, 1u);
            put32(kElements + 0x10u, kMaterials + 0x50u);
            put32(kKeys, 1u);
            put32(kKeys + 4u, 0xaa01u);
            put32(kAtomics + 0x10u, kKeys);
            put32(kAtomics + 0x14u, kKeys + 4u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kMatrix + 4u * i, 0x40000000u + i);
        }

        void checkTask(uint32_t object, uint32_t task, uint32_t handler, uint32_t draw, uint32_t model)
        {
            GA2T_CHECK(get32(object + 8u) == kData_Vtbl_SlgObjA_t196);
            GA2T_CHECK(get32(object + 0x2cu) == kData_Vtbl_SlgObjB_t196);
            GA2T_CHECK(get32(object + 0x24u) == kData_Vtbl_SlgObjC_t196);
            GA2T_CHECK(get32(object + 0x34u) == 0x82u && get32(object + 0x4cu) == task);
            GA2T_CHECK(get32(object + 0x50u) == handler);
            GA2T_CHECK(get32(kData_Word_SlgObjCount_t196) == 6u);
            const uint32_t record = get32(object + 0x60u);
            GA2T_CHECK(record != 0u && record != object);
            GA2T_CHECK(get32(record) == 3u && get32(record + 4u) == 0u && get32(record + 8u) == 0u);
            GA2T_CHECK(get32(record + 0xcu) == 0u && get32(record + 0x1cu) == kData_Vtbl_CallbackDrawObj_t196);
            GA2T_CHECK(get32(record + 0x10u) == 1u && get32(record + 0x14u) == 0u && get32(record + 0x18u) == 1u);
            GA2T_CHECK(get32(record + 0x20u) == draw && get32(record + 0x24u) == object);
            // the record is in the draw list
            const uint32_t node = get32(kSentinel);
            GA2T_CHECK(node != kSentinel && get32(node + 8u) == record);
            GA2T_CHECK(get32(object + 0x64u) == model && (model == kObjects || model == kObjects + 0x400u));
            for (uint32_t i = 0; i < 16u; ++i)
                GA2T_CHECK(get32(model + 0x10u + 4u * i) == 0x40000000u + i);
            const uint32_t frame = get32(model + 4u);
            GA2T_CHECK(frame != 0u && get32(frame) == 1u && get32(frame + 4u) == 0u);
        }

        void constructCases()
        {
            { // C02509
                Fixture f;
                seedWorld196();
                put32(kSystem + kDescAt, kTable);
                put32(kTable + kNameAt, kDesc);
                f.env.prepare();
                f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                for (unsigned r = 4u; r < 8u; ++r)
                    f.env.ctx.vu0_vf[r] = _mm_set_ps(9.0f, 9.0f, 9.0f, 9.0f);
                const uint32_t next = get32(kSystem + kPoolsAt + 0x10u);
                const uint32_t object = Game_CreateModelTask_C02509(gptr<void>(kMatrix)).addr;
                checkTask(object, kTaskA, kHandlerA, kDrawA, next);
                GA2T_CHECK(get32(object + 0x68u) == kMatrix);
                for (unsigned r = 0u; r < 4u; ++r)
                {
                    float lanes[4];
                    _mm_storeu_ps(lanes, f.env.ctx.vu0_vf[4u + r]);
                    for (unsigned k = 0u; k < 4u; ++k)
                        GA2T_CHECK(floatBitsOf(lanes[k]) == (k == 3u - r ? 0x3f800000u : 0u));
                }
            }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            { // C06976: the model is given, the float and the system's word are kept
                Fixture f;
                seedWorld196();
                f.env.prepare();
                f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                const uint32_t next = get32(kSystem + kPoolsAt + 0x10u);
                const uint32_t object = Game_CreateModelTask_C06976(gptr<void>(kDesc), gptr<void>(kMatrix), 2.5f).addr;
                checkTask(object, kTaskB, kHandlerB, kDrawB, next);
                GA2T_CHECK(get32(object + 0x68u) == kMatrix && get32(object + 0x6cu) == 0u);
                GA2T_CHECK(get32(object + 0xb0u) == floatBitsOf(2.5f) && get32(object + 0xb4u) == 0xfeed0448u);
            }
#endif
        }

        // ---------------------------------------------------------------- C07191
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSprite = 0x00600000u, kTexMain = 0x00601000u, kTexOver = 0x00602000u, kTexSub = 0x00603000u,
                           kTarget = 0x00604000u, kPacket = 0x00c00000u;

        void seedCursor()
        {
            t185test::seedStdout();
            std::memcpy(mem(kData_Str_LoadFail1_t180), "W ", 3u);
            std::memcpy(mem(kData_Str_ClutUploadImage_t185), "I\n", 3u);
            std::memset(mem(kData_StateBlock_7f8d20), 0, 0x70u);
            put32(kData_StateBlock_7f8d20 + 0x10u, kPacket);
            put32(kData_StateBlock_7f8d20 + 0x64u, kPacket);
            std::memset(mem(kPacket), 0, 0x2000u);
            std::memset(mem(kSprite), 0, 0x200u);
            const struct
            {
                uint32_t at, width, height;
            } textures[] = {{kTexMain, 64u, 32u}, {kTexOver, 16u, 8u}, {kTexSub, 24u, 12u}};
            for (const auto &t : textures)
            {
                std::memset(mem(t.at), 0, 0x60u);
                put32(t.at, 0x76543210u);
                put32(t.at + 8u, 0x21u);
                *mem(t.at + 0x5au) = 0x10u; // a render target of neither buffer: always usable
                put16(t.at + 0x54u, static_cast<uint16_t>(t.width));
                put16(t.at + 0x56u, static_cast<uint16_t>(t.height));
            }
        }
        std::vector<uint8_t> drawn()
        {
            std::vector<uint8_t> out(mem(kPacket), mem(kPacket) + 0x2000u);
            out.insert(out.end(), mem(kData_StateBlock_7f8d20), mem(kData_StateBlock_7f8d20) + 0x70u);
            return out;
        }

        struct Box
        {
            uint32_t texture;
            int32_t width, height;
            float x, y, right, bottom;
        };

        struct Cursor
        {
            uint32_t flags;
            float alpha;
            uint32_t level;
            int mode;
            float blink;
            int tableIndex; // -1: the table is not read
            int8_t entry;
            bool entryEmpty;
            uint32_t sub;
        };

        void cursorCase(const Cursor &c)
        {
            const bool mirrored = (c.flags & 4u) != 0u;
            const bool full = c.alpha == 1.0f;
            const bool overlay = full && c.tableIndex >= 0 && c.entry != 0;
            const bool sub = full && c.sub != 0u;
            const uint32_t over = 0x2cu + static_cast<uint32_t>(c.entry * 12);
            const auto seed = [&] {
                seedCursor();
                put32(kSprite, c.flags);
                put32(kSprite + 8u, kTexMain);
                put32(kSprite + 0xcu, 7u);
                put32(kSprite + 0x10u, 3u);
                put16(kSprite + 0x34u, static_cast<uint16_t>(c.mode));
                putF(kSprite + 0x98u, c.blink);
                for (uint32_t i = 0; i < 11u; ++i)
                    *mem(kData_Tab_BlinkIndex_t196 + i) = static_cast<int>(i) == c.tableIndex ? static_cast<uint8_t>(c.entry) : 0u;
                if (overlay)
                {
                    put32(kSprite + over, c.entryEmpty ? 0u : kTexOver);
                    put32(kSprite + over + 4u, 5u);
                    put32(kSprite + over + 8u, 6u);
                }
                put32(kSprite + 0xa0u, c.sub);
                if (c.sub != 0u)
                {
                    put32(kSprite + 0x44u + 12u * c.sub, kTexSub);
                    put32(kSprite + 0x48u + 12u * c.sub, 9u);
                    put32(kSprite + 0x4cu + 12u * c.sub, 11u);
                }
                put16(0x54u, 0u);
                put16(0x56u, 0u);
            };
            Fixture f;
            seed();
            f.env.prepare();
            Game_DrawCursorSprite_C07191(gptr<void>(kSprite), kTarget, 100.0f, 200.0f, c.alpha);
            const std::vector<uint8_t> got = drawn();

            std::vector<Box> boxes;
            boxes.push_back({kTexMain, 64, 32, mirrored ? 107.0f : 93.0f, 197.0f, mirrored ? 43.0f : 157.0f, 229.0f});
            if (overlay)
            {
                const uint32_t texture = c.entryEmpty ? 0u : kTexOver;
                const int32_t w = c.entryEmpty ? 0 : 16, h = c.entryEmpty ? 0 : 8;
                const float x = mirrored ? 102.0f : 98.0f;
                boxes.push_back({texture, w, h, x, 203.0f, mirrored ? x - w : x + w, 203.0f + h});
            }
            if (sub)
                boxes.push_back({kTexSub, 24, 12, mirrored ? 98.0f : 102.0f, 208.0f, mirrored ? 74.0f : 126.0f, 220.0f});

            seed();
            f.env.prepare();
            Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, c.level);
            bool preset = false;
            for (const Box &b : boxes)
            {
                if (!preset)
                    (void)Gs_SetAlphaPreset(0u, 0u);
                preset = true;
                (void)Axl_SetRasterTextureState_C04711(b.texture, 0);
                Axl_SetRect(0, 0, b.width, b.height);
                Axl_SetRecordCorners4_2cf4a0(kTarget, b.x, b.y, b.right, b.bottom);
                (void)Axl_CopyRecordTail_C04798();
            }
            const std::vector<uint8_t> want = drawn();
            GA2T_CHECK(got == want);
        }

        void cursorCases()
        {
            const Cursor cases[] = {
                {0u, 1.0f, 128u, 0, 0.5f, -1, 0, false, 0u},
                {4u, 1.0f, 128u, 0, 0.5f, -1, 0, false, 1u},
                {0xfffffffbu, 0.5f, 64u, 2, 0.05f, 3, 1, false, 1u}, // not full: nothing more
                {0u, 0.999f, 127u, 2, 0.05f, 3, 1, false, 1u},
                {0u, 1.0f, 128u, 2, 0.05f, 3, 1, false, 2u},
                {4u, 1.0f, 128u, 2, 0.05f, 3, 2, false, 0u},
                {0u, 1.0f, 128u, 2, 1.0f, 10, 1, false, 0u}, // 60 frames: clamped to 10
                {0u, 1.0f, 128u, 2, 0.001f, 0, 1, false, 0u},
                {0u, 1.0f, 128u, 2, 0.05f, 3, 0, false, 1u}, // no frame at this time
                {0u, 1.0f, 128u, 2, -0.05f, -1, 0, false, 1u},
                {0u, 1.0f, 128u, 2, 0.0f, -1, 0, false, 0u},
                {0u, 1.0f, 128u, 3, 0.05f, -1, 0, false, 1u},
                {4u, 1.0f, 128u, 2, 0.05f, 3, -1, false, 0u}, // the byte is signed
                {0u, 1.0f, 128u, 2, 0.05f, 3, 1, true, 0u},
            };
            for (const Cursor &c : cases)
                cursorCase(c);
        }
#endif
    }

    int runW196Panel()
    {
        releaseCases();
        promoteCases();
        slideCases();
        constructCases();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        cursorCases();
#endif
        return 0;
    }
    GA2T_REGISTER(runW196Panel);
}
GA2_END_DISC_NS

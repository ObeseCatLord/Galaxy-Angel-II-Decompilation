// t193: the release of a scene object's nodes (C01317), the snapshot menu task's constructor (C01479) and the background
// model's material and motion setup (C03352). Expected values follow the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t174.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t193.h"
#include "w_t181_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t181test;

    int runW193Release()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount = 5u, kFirst = 0x3cu, kSecond = 0x64u, kThird = 0u, kSingles = 10u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCount = 8u, kFirst = 0x48u, kSecond = 0xc8u, kThird = 0x88u, kSingles = 13u;
#else
        constexpr uint32_t kCount = 6u, kFirst = 0x44u, kSecond = 0xa4u, kThird = 0x74u, kSingles = 12u;
#endif
        for (const bool guest : {false, true})
            for (const int variant : {0, 1, 2}) // no owner / everything / gaps
            {
                Fixture f;
                GA2T_CHECK(f.env.ok);
                if (!f.env.ok)
                    break;
                const uint32_t used = heapUsed();
                const uint32_t list = heapTake(0x20u);
                const uint32_t listNode = cgNode(9u);
                put32(list, listNode);
                put32(list + 4u, listNode);
                put32(listNode, list);
                put32(listNode + 4u, list);
                put32(listNode + 0x10u, 0u);
                const uint32_t n10 = cgNode(1u), n8 = cgNode(2u), nc = cgNode(3u);
                put32(kSelf + 4u, variant == 0 ? 0u : list);
                put32(kSelf + 0x10u, variant == 2 ? 0u : n10);
                put32(kSelf + 8u, variant == 2 ? 0u : n8);
                put32(kSelf + 0xcu, nc);
                std::vector<uint32_t> pool, slots;
                uint32_t value = 0x00700000u;
                const auto slot = [&](uint32_t offset) {
                    value += 0x10u;
                    const bool empty = variant == 2 && (value & 0x20u) != 0u;
                    put32(kSelf + offset, empty ? 0u : value);
                    slots.push_back(offset);
                    if (!empty)
                        pool.push_back(value);
                };
                for (uint32_t i = 0; i < kCount; ++i)
                    for (uint32_t j = 0; j < 2u; ++j)
                    {
                        slot(8u * i + 4u * j + kFirst);
                        slot(8u * i + 4u * j + kSecond);
                        if (kThird != 0u)
                            slot(8u * i + 4u * j + kThird);
                    }
                for (uint32_t i = 0; i < kSingles; ++i)
                    slot(0x14u + 4u * i);
                const std::vector<uint8_t> image(mem(kSelf), mem(kSelf) + 0x120u);
                (void)invoke<&C01317>(f.env, guest, kAddr_C01317, gptr<void>(kSelf));
                if (guest)
                    GA2T_CHECK(f.env.preserved());
                if (variant == 0)
                {
                    GA2T_CHECK(std::memcmp(mem(kSelf), image.data(), image.size()) == 0);
                    GA2T_CHECK(released().empty() && freedCg().empty());
                    continue;
                }
                GA2T_CHECK(released() == pool);
                const std::vector<uint32_t> cg = variant == 2 ? std::vector<uint32_t>{nc, listNode}
                                                              : std::vector<uint32_t>{n10, n8, nc, listNode};
                GA2T_CHECK(freedCg() == cg);
                GA2T_CHECK(heapUsed() == used); // the list object is freed (flags 3)
                for (const uint32_t offset : slots)
                    GA2T_CHECK(get32(kSelf + offset) == 0u);
                GA2T_CHECK(get32(kSelf + 8u) == 0u && get32(kSelf + 0xcu) == 0u && get32(kSelf + 0x10u) == 0u);
                GA2T_CHECK(get32(kSelf + 4u) == list);
                // nothing behind the last array is touched
                const uint32_t end = kSecond + 8u * kCount;
                GA2T_CHECK(std::memcmp(mem(kSelf) + end, image.data() + end, image.size() - end) == 0);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193Release);

    int runW193SnapMenu()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kWords = 0xa8u, kBlock = 0x10cu, kBlockBytes = 0x28u, kTail = 0x134u, kTail2 = 0x13cu;
#else
        constexpr uint32_t kWords = 0x198u, kBlock = 0x364u, kBlockBytes = 0x50u, kTail = 0x3b4u, kTail2 = 0x3bcu;
#endif
        constexpr uint32_t kTables = 0x00940000u, kSlots = 0x00941000u, kTags = 0x00942000u, kFree = 0x00943000u,
                           kOther = 0x00950000u;
        for (const bool guest : {false, true})
        {
            Fixture f;
            GA2T_CHECK(f.env.ok);
            if (!f.env.ok)
                break;
            std::memset(mem(kTables), 0, 0x4000u);
            put32(kTables + 4u, kSlots);
            put32(kTables + 8u, kSlots + 0x10u);
            put32(kTables + 0x14u, kTags);
            put32(kTables + 0x18u, kTags + 0x10u);
            put32(kTables + 0x20u, kFree);
            put32(kTables + 0x24u, kFree);
            put32(kTables + 0x28u, kFree + 0x10u);
            put32(kTables + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kTables);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            std::memset(mem(kSelf), 0xc3, 0x600u);
            std::memset(mem(kOther), 0xc3, 0x600u);
            (void)invoke<&C01479>(f.env, guest, kAddr_C01479, gptr<void>(kSelf), uint32_t{2});
            if (guest)
                GA2T_CHECK(f.env.preserved());
            GA2T_CHECK(get32(kSelf + 8u) == kData_Vtbl_SnapMenu_t193);
            GA2T_CHECK(get32(kSelf + 0x2cu) == kData_Vtbl_SnapMenuSecond_t193);
            GA2T_CHECK(get32(kSelf + 0x24u) == kData_Vtbl_SnapMenuThird_t193);
            GA2T_CHECK(get32(kSelf + 0x34u) == 2u && get32(kSelf + 0x30u) != 0xc3c3c3c3u);
            // the bytes the constructor itself owns, from +0x48 on, over the untouched pattern
            std::vector<uint8_t> want(0x600u, 0xc3u);
            const auto zero = [&](uint32_t offset, uint32_t bytes) { std::memset(want.data() + offset, 0, bytes); };
            zero(0x48u, 0xcu);
            zero(kWords, 4u);
            zero(kWords + 8u, 0xcu);
            zero(kBlock, kBlockBytes);
            zero(kTail, 8u);
            zero(kTail2, 0x14u);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            std::memset(mem(kOther), 0xc3, 0x600u);
            ShortC1_C01505(gptr<void>(kOther));
            for (uint32_t i = 0; i < 0x600u; ++i)
                if (mem(kOther)[i] != 0xc3u)
                    want[i] = mem(kOther)[i];
#endif
            GA2T_CHECK(std::memcmp(mem(kSelf) + 0x48u, want.data() + 0x48u, 0x600u - 0x48u) == 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193SnapMenu);

    int runW193BackgroundModel()
    {
        const int before = counters().failures;
        constexpr uint32_t kRecords = 0x00940000u, kHolder = 0x00941000u, kClump = 0x00942000u, kMats = 0x00943000u,
                           kNode = 0x00944000u, kTex = 0x00945000u, kAnim = 0x00946000u, kMotion = 0x00947000u;
        for (const bool guest : {false, true})
            for (const int variant : {0, 1, 2, 3}) // index negative / past the end / flag clear / flag set
                for (const bool motion : {false, true})
                {
                    Fixture f;
                    GA2T_CHECK(f.env.ok);
                    if (!f.env.ok)
                        break;
                    std::memset(mem(kRecords), 0, 0x8000u);
                    put32(0x98u, 0u); // what a bad index reads
                    put32(kData_Word_MaterialCount_t193, 3u);
                    put32(kData_Ptr_MaterialTable_t193, kRecords);
                    for (uint32_t r = 0; r < 4u; ++r)
                        put32(kRecords + 0xa0u * r + 0x98u, 1u);
                    put32(kRecords + 0xa0u * 2u + 0x98u, variant == 2 ? 0xfffffffeu : 3u);
                    put32(kSelf + 0x54u, variant == 0 ? 0xffffffffu : variant == 1 ? 3u : 2u);
                    put32(kSelf + 0x58u, kHolder);
                    put32(kSelf + 0x5cu, motion ? kMotion : 0u);
                    put32(kSelf + 0x60u, kAnim);
                    put32(kSelf + 0x6cu, 0x77777777u);
                    put32(kSelf + 0x70u, 0x77777777u);
                    put32(kHolder + 4u, kClump);
                    // one material with one texture of the wanted name
                    put32(kClump + 0x10u, kMats);
                    put32(kClump + 0x14u, 1u);
                    put32(kMats + 0x50u, kNode + 0x10u);
                    put32(kMats + 0x58u, 1u);
                    put32(kNode + 0x10u, kMats + 0x50u);
                    put32(kNode, kTex);
                    std::memcpy(mem(kTex + 0x34u), "TexHit", 7u);
                    std::memcpy(mem(kData_Str_MatTexName_t174), "TexHit", 7u);
                    put32(kMotion + 0x10u, 0x5f544d41u);
                    put32(kMotion + 0x14u, 1u);
                    put32(kAnim, 0x55u);
                    put32(kAnim + 4u, 0x40000000u);
                    put32(kAnim + 0x1cu, 0x66u);
                    (void)invoke<&C03352>(f.env, guest, kAddr_C03352, gptr<void>(kSelf));
                    if (guest)
                        GA2T_CHECK(f.env.preserved());
                    const bool found = variant == 3;
                    GA2T_CHECK(get32(kSelf + 0x6cu) == (found ? kMats : 0u));
                    GA2T_CHECK(get32(kSelf + 0x70u) == (found ? 0u : 0xffffffffu));
                    GA2T_CHECK(get32(kAnim) == (motion ? 3u : 0x55u));
                    GA2T_CHECK(get32(kAnim + 4u) == (motion ? 0u : 0x40000000u));
                    GA2T_CHECK(get32(kAnim + 0x1cu) == (motion ? kMotion : 0x66u));
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193BackgroundModel);
}
GA2_END_DISC_NS

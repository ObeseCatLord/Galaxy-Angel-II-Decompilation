// orig zettai 0x18d1e0, mugen-1 0x19a838, mugen-2 0x18ec80,
// eigou-1 0x19ff98, eigou-2 0x19b3c0; cluster C02332.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

void CEnemyUnitModel_vfn_2(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x170u);
    const uint32_t sp = frame.addr();
    // Every listing saves these integer registers at the same offsets, despite
    // differing register aliases for the two CIdxRead objects and model index.
    w114::save(frame, 0x110u, w114::kS0);
    w114::save(frame, 0x118u, w114::kS1);
    w114::save(frame, 0x120u, w114::kS2);
    w114::save(frame, 0x128u, w114::kS3);
    w114::save(frame, 0x130u, w114::kS4);
    w114::save(frame, 0x138u, w114::kS5);
    w114::save(frame, 0x140u, 22u);
    w114::save(frame, 0x148u, 23u);
    w114::save(frame, 0x150u, 30u);
    w114::save(frame, 0x158u, w114::kRa);
    ::ga2::store<float>(sp + 0x160u, ::ga2::g_env.ctx->f[20]);
    ::ga2::store<float>(sp + 0x168u, ::ga2::g_env.ctx->f[21]);

    const uint32_t selfAddr = self.addr;
    const uint32_t incomingPath = path.addr;
    const uint32_t firstReader = sp + 0x20u;
    const uint32_t secondReader = sp + 0x40u;
    ::ga2::store<uint32_t>(sp + 0x04u, 0u);
    ::ga2::store<uint32_t>(sp + 0x08u, 0u);
    ::ga2::store<uint32_t>(sp + 0x0cu, 0u);
    CIdxRead_CIdxRead(gptr<void>(firstReader));
    CIdxRead_CIdxRead(gptr<void>(secondReader));
    (void)C00234(gptr<void>(firstReader), gptr<const char>(incomingPath), uint64_t{0});

    constexpr bool compact = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
    constexpr uint32_t sections[] = {0x2e2280u, 0x2ff7f0u, 0x2e3f20u, 0x30dd50u, 0x300c20u};
    constexpr uint32_t heaps[] = {0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t base = sections[GA2_DISC];
    constexpr uint32_t kClearAddress = compact ? 0xa4u : 0xa0u;
    const gptr<CIdxRead> reader(firstReader);
    const auto section = [&](uint32_t offset) {
        return CIdxRead_OpenSection(reader, gptr<const char>(base + offset)) != 0;
    };
    const auto cleanup = [&]() {
        CIdxRead_Delete_C00251(gptr<void>(secondReader), 2u);
        CIdxRead_Delete_C00251(gptr<void>(firstReader), 2u);
        const auto array = load<uint32_t>(sp + 4u);
        store<uint32_t>(sp + 0x100u, array);
        if (array)
            (void)C00024(gptr<void>(heaps[GA2_DISC]), gptr<void>(array), base - 0x18u, 0x86u);
        ::ga2::g_env.ctx->f[20] = load<float>(sp + 0x160u);
        ::ga2::g_env.ctx->f[21] = load<float>(sp + 0x168u);
    };
    const auto fail = [&]() {
        const uint32_t slot = load<uint32_t>(selfAddr) + 0x18u;
        const auto adjusted = selfAddr + static_cast<uint32_t>(load<int16_t>(slot));
        ::ga2::call<void(gptr<void>)>(load<uint32_t>(slot + 4u), gptr<void>(adjusted));
        cleanup();
    };
    if (!section(0u))
        return cleanup();
    ::ga2::g_env.ctx->f[20] = 0.0f;
    int32_t record = 0;
    for (;;)
    {
        const gptr<const char> modelPath =
            CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(firstReader), record, gptr<const char>(0u));
        if (modelPath.addr == 0u)
            break;

        const uint32_t model = C00059(uint64_t{0x140u}).addr;
        CLODModel_CLODModel(gptr<void>(model + 4u));
        Game_ClearWords0And4(gptr<void>(model + kClearAddress));

        // Exact scalar and float initialization from each listing. The two
        // families differ at +0x9c/+0xa0/+0xac/+0xb0/+0xc0 and +0xc4.
        ::ga2::store<uint32_t>(model + 0x24u, 0u);
        ::ga2::store<uint32_t>(model + 0x28u, 0u);
        ::ga2::store<uint32_t>(model + 0x84u, 0xffffffffu);
        ::ga2::store<uint32_t>(model + 0x2cu, 0u);
        ::ga2::store<uint32_t>(model + 0x30u, 0u);
        ::ga2::store<uint32_t>(model + 0x88u, 0u);
        ::ga2::store<uint32_t>(model + 0x90u, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        ::ga2::store<uint32_t>(model + 0x8cu, 0u);
        ::ga2::store<uint32_t>(model + 0x94u, 0u);
        ::ga2::store<float>(model + 0xb4u, 0.0f);
        ::ga2::store<float>(model + 0xb8u, 0.0f);
        ::ga2::store<float>(model + 0xbcu, 0.0f);
        ::ga2::store<float>(model + 0xecu, 0.0f);
        ::ga2::store<float>(model + 0x114u, 0.0f);
        ::ga2::store<float>(model + 0xf0u, 0.0f);
        ::ga2::store<float>(model + 0x118u, 0.0f);
        ::ga2::store<float>(model + 0xc4u, 0.0f);
        ::ga2::store<uint32_t>(model + 0x98u, 1u);
        ::ga2::store<uint32_t>(model + 0xb0u, 1u);
        ::ga2::store<float>(model + 0xe4u, 0.0f);
        ::ga2::store<float>(model + 0xe8u, 0.0f);
#else
        ::ga2::store<float>(model + 0xb0u, 0.0f);
        ::ga2::store<float>(model + 0xb4u, 0.0f);
        ::ga2::store<float>(model + 0xb8u, 0.0f);
        ::ga2::store<float>(model + 0xecu, 0.0f);
        ::ga2::store<float>(model + 0x114u, 0.0f);
        ::ga2::store<float>(model + 0xf0u, 0.0f);
        ::ga2::store<float>(model + 0x118u, 0.0f);
        ::ga2::store<uint32_t>(model + 0xe8u, 0u);
        ::ga2::store<uint32_t>(model + 0x8cu, 0u);
        ::ga2::store<uint32_t>(model + 0x94u, 0u);
        ::ga2::store<float>(model + 0xc0u, 0.0f);
        ::ga2::store<float>(model + 0x9cu, 0.0f);
        ::ga2::store<uint32_t>(model + 0xacu, 1u);
        ::ga2::store<uint32_t>(model + 0xbcu, 0u);
        ::ga2::store<uint32_t>(model + 0x98u, 1u);
        ::ga2::store<float>(model + 0xe4u, 0.0f);
#endif
        // Four sqc2 stores form the identity matrix at model + 0x40.
        for (uint32_t lane = 0; lane < 16u; ++lane)
            ::ga2::store<uint32_t>(model + 0x40u + lane * 4u,
                                   (lane == 0u || lane == 5u || lane == 10u || lane == 15u) ? 0x3f800000u : 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        ::ga2::store<uint32_t>(model + 0xe8u, 0u);
#endif

#if GA2_DISC_IS(MUGEN_1)
        if (Game_GetCountOfList40(gptr<void>(model + 4u)) > 0)
            (void)CLODModel_vfn_5(gptr<void>(model + 4u), 0);
#elif GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        if (Game_GetCountOfList40(gptr<void>(model + 4u)) > 0)
            (void)CLODModel_vfn_5(gptr<void>(model + 4u), 0);
#endif

        const uint32_t end = ::ga2::load<uint32_t>(sp + 0x08u);
        const uint32_t capacity = ::ga2::load<uint32_t>(sp + 0x0cu);
        ::ga2::store<uint32_t>(sp + 0x60u, model);
        if (end == capacity)
        {
            C06465(gptr<void>(sp), gptr<void>(end), gptr<const uint32_t>(sp + 0x60u));
        }
        else
        {
            if (end != 0u)
                ::ga2::store<uint32_t>(end, model);
            ::ga2::store<uint32_t>(sp + 0x08u, end + 4u);
        }

        const auto item = load<uint32_t>(sp + 0x60u);
        store<uint32_t>(item, selfAddr);
        C01774(gptr<void>(item + 4u), modelPath);
        const uint32_t embedded = ::ga2::load<uint32_t>(load<uint32_t>(sp + 0x60u) + 8u);
        ::ga2::store<uint32_t>(embedded + 0xd0u, 0u);
        ::ga2::store<uint32_t>(embedded + 0xdcu, 1u);
        ::ga2::store<uint32_t>(embedded + 0xd8u, 0u);
        ::ga2::store<uint32_t>(embedded + 0xf8u, 0u);
        ::ga2::store<uint32_t>(embedded + 0xfcu, 1u);

        (void)C00234(gptr<void>(secondReader), modelPath, 0u);
        const gptr<CIdxRead> nested(secondReader);
        if (CIdxRead_OpenSection(nested, gptr<const char>(base + 0x10u)))
        {
            const auto colour = CIdxRead_GetStrPtrFromIdx(nested, 0, gptr<const char>(0u));
            if (colour.addr)
            {
                Game_FindCurrentModelCol_C01796(gptr<uint32_t>(load<uint32_t>(sp + 0x60u) + kClearAddress), colour);
                store<uint32_t>(load<uint32_t>(sp + 0x60u) + kClearAddress + 4u, selfAddr);
            }
        }
        ++record;
    }
    if (section(0x20u))
        store<uint32_t>(selfAddr + (compact ? 0x68u : 0x6cu),
                        CIdxRead_GetIntFromKey(reader, gptr<const char>(base + 0x30u), 0) == 0);
    if (!section(0x40u))
        return fail();
    const auto eachModel = [&](auto visit) {
        int32_t index = 0;
        for (uint32_t cursor = load<uint32_t>(sp + 4u); cursor != load<uint32_t>(sp + 8u); cursor += 4u)
            visit(load<uint32_t>(cursor), index++);
    };
    const auto integer = [&](int32_t index) { return CIdxRead_GetIntFromIdx(reader, index, 0); };
    eachModel([&](uint32_t child, int32_t i) {
        const int32_t id = integer(i);
        if (id < 0)
        {
            store<uint32_t>(selfAddr + 0x14u, child);
            return;
        }
        const auto parent = load<uint32_t>(load<uint32_t>(sp + 4u) + 4u * static_cast<uint32_t>(id));
        store<uint32_t>(child + 0x2cu, load<uint32_t>(parent + 0x28u));
        store<uint32_t>(parent + 0x28u, child);
        store<uint32_t>(child + 0x24u, parent);
    });
    eachModel([&](uint32_t model, int32_t) {
        uint32_t parent = load<uint32_t>(model + 0x24u);
        if (!parent)
            return;
        uint32_t depth = load<uint32_t>(parent + 0x30u);
        if (depth)
            ++depth;
        else
        {
            depth = load<uint32_t>(model + 0x30u);
            do
            {
                parent = load<uint32_t>(parent + 0x24u);
                ++depth;
            } while (parent);
        }
        store<uint32_t>(model + 0x30u, depth);
    });
    if (!section(0x48u))
        return fail();
    eachModel([&](uint32_t m, int32_t i) { store<int32_t>(m + 0x84u, integer(i)); });
    if (!section(0x50u))
        return fail();
    eachModel([&](uint32_t m, int32_t i) {
        const auto id = integer(i);
        if (id == -1)
            return;
        const auto clump = Common_CurrentRecordWord4(gptr<void>(load<uint32_t>(m + 8u)));
        if (!clump)
            return;
        const auto bone = AxlClumpGetFrameByUserId(clump, static_cast<uint64_t>(static_cast<int64_t>(id)));
        if (bone.addr)
            store<uint32_t>(m + 0xe0u, bone.addr + 0x70u);
    });
    if (!section(0x60u))
        return fail();
    eachModel([&](uint32_t m, int32_t i) { store<uint32_t>(m + 0x88u, integer(i) != 0); });
    if (!section(0x70u))
        return fail();
    eachModel([&](uint32_t m, int32_t i) {
        auto value = integer(i);
        if constexpr (!compact)
        {
            constexpr uint32_t settings = GA2_DISC_IS(MUGEN_1)   ? 0x2e8fbcu
                                          : GA2_DISC_IS(EIGOU_1) ? 0x2f7070u
                                                                 : 0x2ea06cu;
            const auto config = load<uint32_t>(settings);
            constexpr bool first = GA2_DISC_IS(EIGOU_1);
            const auto level = load<uint32_t>(config + (first ? 0x654u : 0x5a8u));
            const float scaled = static_cast<float>(value) *
                                 load<float>(config + (first ? 0x674u : 0x5c8u) + level * (first ? 44u : 36u));
            value = ::ga2::cvtWS(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.5f);
        }
        store<int32_t>(m + 0x90u, value < 0 ? 0 : value);
        store<int32_t>(m + 0x8cu, value < 0 ? 0 : value);
    });
    if (!section(0x78u))
        return fail();
    eachModel([&](uint32_t m, int32_t i) {
        const auto value = integer(i);
        store<int32_t>(m + 0xe8u, value < 0 ? -1 : value);
    });
    // The divisor counts children across all parents already visited at this depth.
    for (uint32_t depth = 0;; ++depth)
    {
        bool visited = false;
        uint32_t count = 0;
        eachModel([&](uint32_t parent, int32_t) {
            if (load<uint32_t>(parent + 0x30u) != depth)
                return;
            visited = true;
            const auto first = load<uint32_t>(parent + 0x28u);
            for (auto c = first; c; c = load<uint32_t>(c + 0x2cu))
                ++count;
            if (!count)
                return;
            const auto divisor = static_cast<int32_t>(count * 2u);
            for (auto c = first; c; c = load<uint32_t>(c + 0x2cu))
            {
                auto value = load<int32_t>(c + 0x8cu);
                if (value <= 0)
                {
                    value = load<uint32_t>(c + 0x88u) ? load<int32_t>(load<uint32_t>(selfAddr + 0x14u) + 0x8cu) / 2
                                                      : load<int32_t>(parent + 0x8cu) / divisor;
                    if (value < 1)
                        value = 1;
                    store<int32_t>(c + 0x8cu, value);
                }
                store<int32_t>(c + 0x90u, value);
                auto weight = load<int32_t>(c + 0xe8u);
                if (weight < 0)
                {
                    weight = load<int32_t>(parent + 0xe8u) / divisor;
                    store<int32_t>(c + 0xe8u, weight);
                }
                if (weight < 100)
                    store<int32_t>(c + 0xe8u, 100);
            }
        });
        if (!visited)
            break;
    }
    if (!section(0x80u))
        return fail();
    eachModel([&](uint32_t m, int32_t i) { store<int32_t>(m + (compact ? 0xacu : 0xa8u), integer(i)); });
    struct Property
    {
        uint32_t key, field;
        bool degrees;
    };
    constexpr Property properties[] = {{0x90u, compact ? 0xb4u : 0xb0u, true},
                                       {0x98u, compact ? 0xb8u : 0xb4u, true},
                                       {0xa0u, compact ? 0xbcu : 0xb8u, true},
                                       {0xa8u, 0xecu, true},
                                       {0xb8u, 0x114u, true},
                                       {0xc8u, 0xf0u, true},
                                       {0xd8u, 0x118u, true},
                                       {0xe8u, 0xf4u, true},
                                       {0x100u, 0x11cu, true},
                                       {0x118u, 0xf8u, true},
                                       {0x130u, 0x120u, true},
                                       {0x148u, 0x104u, false},
                                       {0x160u, 0x12cu, false},
                                       {0x178u, 0xfcu, true},
                                       {0x190u, 0x124u, true},
                                       {0x1a8u, 0x100u, true},
                                       {0x1c0u, 0x128u, true},
                                       {0x1d8u, 0x108u, false},
                                       {0x1f0u, 0x130u, false},
                                       {0x208u, 0x10cu, false},
                                       {0x220u, 0x134u, false},
                                       {0x238u, 0x110u, false},
                                       {0x258u, 0x138u, false}};
    for (const auto &prop : properties)
    {
        if (!section(prop.key))
            return fail();
        eachModel([&](uint32_t m, int32_t i) {
            float value = CIdxRead_GetFloatFromIdx_C00244(reader, i, 0.0f);
            if (prop.degrees)
                value = ::ga2::fdivS(value * ::ga2::floatFromBits(0x40490fdau), 180.0f);
            store<float>(m + prop.field, value);
        });
    }
    // Reverse traversal with insertion before equal depths keeps the original model order.
    const uint32_t list = selfAddr + 4u;
    for (uint32_t source = load<uint32_t>(sp + 8u) - 4u;; source -= 4u)
    {
        auto pos = load<uint32_t>(list + 4u);
        const auto limit = load<uint32_t>(list + 8u);
        while (pos != limit &&
               load<int32_t>(load<uint32_t>(pos) + 0x30u) < load<int32_t>(load<uint32_t>(source) + 0x30u))
            pos += 4u;
        if (pos != limit || limit == load<uint32_t>(list + 12u))
            C06465(gptr<void>(list), gptr<void>(pos), gptr<const uint32_t>(source));
        else
        {
            if (pos)
                store<uint32_t>(pos, load<uint32_t>(source));
            store<uint32_t>(list + 8u, pos + 4u);
        }
        if (source == load<uint32_t>(sp + 4u))
            break;
    }
    const uint32_t rootClump =
        Common_CurrentRecordWord4(gptr<void>(load<uint32_t>(load<uint32_t>(selfAddr + 0x14u) + 8u)));

    const auto visitSorted = [&](auto visit) {
        for (auto p = load<uint32_t>(list + 4u); p != load<uint32_t>(list + 8u); p += 4u)
            visit(load<uint32_t>(p));
    };
    visitSorted([&](uint32_t m) {
        const auto box = sp + 0x70u, offset = sp + 0x90u;
        for (uint32_t i = 0; i < 12u; i += 4u)
            store<float>(offset + i, 0.0f);
        Game_Copy6WordsViaLink0(gptr<void>(m + kClearAddress), gptr<void>(box));
        if (rootClump)
        {
            const auto bone = AxlClumpGetFrameByUserId(
                rootClump, static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(m + 0x84u))));
            if (bone.addr)
                for (uint32_t i = 0; i < 12u; i += 4u)
                    store<float>(offset + i, load<float>(bone.addr + 0xa0u + i));
        }
        for (uint32_t i = 0; i < 24u; i += 4u)
        {
            const float candidate = load<float>(box + i) + load<float>(offset + i % 12u);
            const auto address = selfAddr + 0x18u + i;
            const auto old = load<float>(address);
            if (i < 12u ? candidate < old : old < candidate)
                store<float>(address, candidate);
        }
    });
    const auto lo = selfAddr + 0x18u, hi = selfAddr + 0x24u;
    const float dx = load<float>(hi) - load<float>(lo), dy = load<float>(hi + 4u) - load<float>(lo + 4u),
                dz = load<float>(hi + 8u) - load<float>(lo + 8u);
    const float dy2 = dy * dy;
    const float radius = ::ga2::vu0::sqrt((dx * dx + dy2) + dz * dz) * 0.5f;
    store<float>(selfAddr + 0x4cu, 1.0f);
    store<float>(selfAddr + 0x30u, radius);
    for (uint32_t i = 0; i < 12u; i += 4u)
        store<float>(selfAddr + 0x40u + i, (load<float>(hi + i) + load<float>(lo + i)) * 0.5f);
    const float halfZ = dz * 0.5f, halfY = ::ga2::vu0::sqrt(dy2) * 0.5f;
    store<float>(selfAddr + 0x50u, halfZ + halfY);
    store<float>(selfAddr + 0x54u, ::ga2::vu0::sqrt((halfZ + halfZ) * halfY + halfY * halfY));
    visitSorted([&](uint32_t m) {
        const auto box = sp + 0xa0u;
        Game_Copy6WordsViaLink0(gptr<void>(m + kClearAddress), gptr<void>(box));
        for (uint32_t i = 0; i < 12u; i += 4u)
            store<float>(m + 0xd0u + i, (load<float>(box + 12u + i) + load<float>(box + i)) * 0.5f);
        store<float>(m + 0xdcu, 1.0f);
    });
    const auto currentClump = [&]() {
        return Common_CurrentRecordWord4(gptr<void>(load<uint32_t>(load<uint32_t>(selfAddr + 0x14u) + 8u)));
    };
    const auto clump = currentClump();
    visitSorted([&](uint32_t m) {
        const auto id = load<int32_t>(m + 0x84u);
        store<uint32_t>(
            m + 0x80u,
            id == -1 ? 0u : AxlClumpGetFrameByUserId(clump, static_cast<uint64_t>(static_cast<int64_t>(id))).addr);
    });
    const auto key = [&](uint32_t offset) { return gptr<const char>(base + offset); };
    const auto getFloat = [&](uint32_t offset) { return CIdxRead_GetFloatFromKey_C00267(reader, key(offset), 0.0f); };
    constexpr bool e1 = GA2_DISC_IS(EIGOU_1);
    if (section(0x278u))
    {
        constexpr uint32_t keys[] = {0x288u, 0x298u, 0x2b0u, 0x2c8u, 0x2e0u, 0x2f0u, 0x300u,
                                     0x310u, 0x320u, 0x330u, 0x340u, 0x350u, 0x360u, 0x378u};
        for (uint32_t i = 0; i < (compact ? 13u : 14u); ++i)
        {
            const auto dst = sp + 0xc0u + 4u * i;
            if (i == 0u || i == 8u || i == 11u || i == 12u)
                store<float>(dst, getFloat(keys[i]));
            else
                store<int32_t>(dst, CIdxRead_GetIntFromKey(reader, key(keys[i]), 0));
        }
        auto voice = CIdxRead_GetIntFromKey(reader, key(compact ? 0x378u : 0x380u), -1);
        if (voice == -1)
            voice = 14;
        if (!e1)
            store<int32_t>(sp + 0x104u, voice);
        if (section(compact ? 0x380u : 0x388u))
        {
            if (!compact && !e1)
                store<uint32_t>(sp + 0x10cu, list);
            const auto shotClump = currentClump();
            store<uint32_t>(sp + (e1 ? 0x104u : 0x108u), shotClump);
            const auto countAddr = selfAddr + (compact ? 0x6cu : 0x70u);
            const auto frames = selfAddr + (compact ? 0x88u : e1 ? 0x94u : 0x8cu);
            const auto objects = selfAddr + (compact ? 0x70u : 0x74u);
            const auto models = selfAddr + (compact ? 0xa0u : e1 ? 0xb4u : 0xa4u);
            for (int32_t id = 8000;; ++id)
            {
                const auto target = CIdxRead_GetIntFromIdx(reader, id, -2);
                if (target == -2)
                    break;
                for (auto it = load<uint32_t>(list + 4u); it != load<uint32_t>(list + 8u); it += 4u)
                {
                    if (load<int32_t>(load<uint32_t>(it) + 0x84u) != target)
                        continue;
                    const auto bone = AxlClumpGetFrameByUserId(shotClump, static_cast<uint64_t>(id));
                    const auto pos = load<uint32_t>(countAddr) * 4u;
                    store<uint32_t>(frames + pos, bone.addr);
                    if (bone.addr)
                    {
                        const auto obj = C00059(compact ? 0x240u : 0x270u);
                        Game_ConstructShotObject_C01900(obj, gptr<const void>(sp + 0xc0u),
                                                        load<uint32_t>(frames + load<uint32_t>(countAddr) * 4u) + 0x70u,
                                                        load<uint32_t>(selfAddr + 0x58u));
                        store<uint32_t>(objects + pos, obj.addr);
                        if (!compact)
                            store<uint32_t>(load<uint32_t>(objects + 4u * load<uint32_t>(countAddr)) + 0x260u, 0u);
                        const auto n = load<uint32_t>(countAddr);
                        store<uint32_t>(countAddr, n + 1u);
                        store<uint32_t>(models + n * 4u, load<uint32_t>(it));
                    }
                    break;
                }
            }
            if (load<int32_t>(countAddr) > 0)
                (void)Game_CreateVoiceObject_C01866(gptr<void>(static_cast<uint32_t>(voice)),
                                                    load<uint32_t>(selfAddr + 0x58u) + (compact ? 0x180u : 0x190u),
                                                    gptr<void>(load<uint32_t>(objects)));
        }
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr bool z = GA2_DISC_IS(ZETTAI);
    constexpr uint32_t resource = z ? 0x2cd370u : 0x2cee90u, manager = z ? 0x2b6640u : 0x2b8140u;
    constexpr uint32_t framework = z ? 0x2d3be4u : 0x2d56e4u, slots = z ? 0x838e68u : 0x83aaf8u;
    if (section(0x390u) && !load<uint32_t>(resource))
    {
        const auto stringKey = [&](uint32_t k) {
            return CIdxRead_GetStrPtrFromKey(reader, key(k), gptr<const char>(0u));
        };
        const auto resourcePath = stringKey(0x3a8u);
        if (resourcePath.addr)
        {
            store<uint32_t>(resource, C00191(resourcePath, 0u).addr);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const auto modelPath = stringKey(0x3b8u + 32u * i);
                const auto motionPath = stringKey(0x3c8u + 32u * i);
                const auto slot = slots + 16u * i;
                const auto loader = []() { return gptr<void>(load<uint32_t>(load<uint32_t>(manager) + 4u)); };
                const auto model = Common_LoadAxoByKeyTail_C00430(loader(), modelPath.addr);
                store<uint32_t>(slot, model.addr);
                auto fw = load<uint32_t>(framework);
                const auto modelClump = load<uint32_t>(model.addr + 4u);
                if (!fw)
                {
                    fw = C00059(0xc8u).addr;
                    CFramework_Init_C00296(gptr<void>(fw));
                    store<uint32_t>(framework, fw);
                }
                const auto anim = AxlAnimCreate(gptr<void>(modelClump), fw + 0x2cu);
                store<uint32_t>(slot + 8u, anim.addr);
                const auto motion = Common_LoadModelResource_C00432(loader(), motionPath.addr);
                store<uint32_t>(slot + 4u, motion.addr);
                AxlAnimSetMotionData(gptr<void>(load<uint32_t>(slot + 8u)), gptr<void>(load<uint32_t>(motion.addr)));
            }
            store<float>(selfAddr + 0xb8u, getFloat(0x3f8u));
        }
    }
#else
    if (section(0x398u))
        store<float>(selfAddr + (e1 ? 0xd4u : 0xbcu), getFloat(0x3b0u));
#endif
    if (load<uint32_t>(selfAddr + 0x58u))
    {
        const auto first = Game_GetWord8CViaLink14(self);
        store<uint32_t>(load<uint32_t>(selfAddr + 0x58u) + (compact ? 0x1d0u : e1 ? 0x208u : 0x204u), first);
        const auto second = Game_GetWord90ViaLink14(self);
        store<uint32_t>(load<uint32_t>(selfAddr + 0x58u) + (compact ? 0x1ccu : 0x200u), second);
    }
    cleanup();
}
GA2_END_DISC_NS

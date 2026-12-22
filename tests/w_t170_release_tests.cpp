// t170: art-free tests of C03910 (game/w_t170_release.cpp). The heap, the node pool and a one-node tree of the holder are
// seeded in guest memory and the callees run for real; the tree node's virtual release is a stub in the test function table.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t170.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t84.h"
#include "w_t113_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t113test;

    int runW170ReleaseArrays()
    {
        const int before = counters().failures;
        installArena();
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        constexpr uint32_t kStack = 0x01fc0000u, kHandler = 0x002bff00u;
        constexpr uint32_t kHolder = 0x00900000u, kOwner = 0x00900400u, kHeader = 0x00910000u;
        constexpr uint32_t kObject = 0x00920000u, kVtable = 0x00924000u, kPoolNodes = 0x00940000u;
        constexpr uint32_t kBlock = 0x00a00000u, kBlockSize = 0x10000u, kName = 0x00930300u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntries = 6u;
#else
        constexpr uint32_t kEntries = 7u;
#endif
        constexpr uint32_t kPairWords = kEntries * 2u * 12u;
        for (uint32_t variant = 0; variant < 4u; ++variant)
        {
            StubTable table(scope.runtime);
            GA2T_CHECK(table.add<0>(kHandler));
            installArena();
            const uint32_t heap = kData_Heap_C03910, pool = kData_Obj_NodePool_C00038;
            seedHeap(heap, kBlock, kBlockSize);
            put32(kName, 0u);
            const auto alloc = [&](uint32_t bytes) {
                const uint32_t p = C00022(gptr<void>(heap), bytes, 0x10u, gptr<const char>(kName), gptr<const char>(kData_Str_File_C03910), 0x7Bu).addr;
                for (uint32_t o = 0; o < bytes; o += 4u)
                    put32(p + o, 0u);
                return p;
            };
            // variant 0: everything empty; 1: everything present; 2: every other slot; 3: only the last slot of each array
            const auto present = [&](uint32_t i, uint32_t count) {
                return variant == 1u || (variant == 2u && i % 2u == 0u) || (variant == 3u && i + 1u == count);
            };
            put32(kData_Ptr_Holder_C03910, kHolder);
            put32(kHolder + 4u, kOwner);
            // the owner's tree (at +4): one node, its object the one of slot `wanted`
            const uint32_t wanted = variant == 3u ? 11u : 4u;
            const uint32_t node = alloc(0x60u);
            put32(node + 0u, 1u);
            put32(node + 4u, kHeader);
            put32(node + 0x58u, kObject);
            put32(kHeader + 4u, node);
            put32(kHeader + 8u, node);
            put32(kHeader + 0xCu, node);
            put32(kOwner + 4u + 4u, kHeader);
            put32(kOwner + 4u + 8u, 1u);
            put32(kObject + 8u, kVtable);
            ::ga2::store<uint16_t>(kVtable + 8u, static_cast<uint16_t>(0x30));
            put32(kVtable + 0xCu, kHandler);

            std::vector<uint32_t> buffers;
            for (uint32_t i = 0; i < 12u; ++i)
            {
                put32(kData_Arr_Object_C03910 + i * 4u, i == wanted ? kObject : (present(i, 12u) ? 0x00921000u + 16u * i : 0u));
                const uint32_t buffer = present(i, 12u) ? alloc(0x20u) : 0u;
                put32(kData_Arr_Buffer_C03910 + i * 4u, buffer);
            }
            std::vector<uint32_t> released; // pool node values, in the listing's order
            for (uint32_t i = 0; i < kPairWords; ++i)
            {
                const uint32_t value = present(i, kPairWords) ? 0x00501000u + i * 4u : 0u;
                put32(kData_Arr_Pair_C03910 + i * 4u, value);
                if (value != 0u)
                    released.push_back(value);
            }
            for (uint32_t i = 0; i < 6u; ++i)
            {
                const uint32_t value = present(i, 6u) ? 0x00502000u + i * 4u : 0u;
                put32(kData_Arr_Node_C03910 + i * 4u, value);
                if (value != 0u)
                    released.push_back(value);
            }
            constexpr uint32_t kNodes = 200u;
            for (uint32_t i = 0; i < kNodes; ++i)
                put32(kPoolNodes + 0x20u * i + 0x10u, i + 1u < kNodes ? kPoolNodes + 0x20u * (i + 1u) : 0u);
            put32(pool + 8u, kPoolNodes);
            put32(pool + 0xcu, 0u);
            put32(pool + 0x10u, kNodes);
            put32(pool + 0x14u, 1u);
            const uint32_t past = kData_Arr_Pair_C03910 + kPairWords * 4u;
            const uint32_t pastWord = past < kData_Arr_Buffer_C03910 ? get32(past) : 0u;

            set(ctx, 29u, kStack);
            set(ctx, 31u, 0x00401230u);
            ctx.pc = 0x00400100u;
            GA2T_CHECK(Game_ReleaseRenderArrays_C03910() == 0);

            GA2T_CHECK(stubs().seen.size() == 1u);
            if (stubs().seen.size() == 1u)
                GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a[0]) == kObject + 0x30u);
            GA2T_CHECK(get32(kOwner + 4u + 8u) == 0u);
            for (uint32_t i = 0; i < 12u; ++i)
                GA2T_CHECK(get32(kData_Arr_Object_C03910 + i * 4u) == 0u && get32(kData_Arr_Buffer_C03910 + i * 4u) == 0u);
            for (uint32_t i = 0; i < kPairWords; ++i)
                GA2T_CHECK(get32(kData_Arr_Pair_C03910 + i * 4u) == 0u);
            for (uint32_t i = 0; i < 6u; ++i)
                GA2T_CHECK(get32(kData_Arr_Node_C03910 + i * 4u) == 0u);
            if (past < kData_Arr_Buffer_C03910)
                GA2T_CHECK(get32(past) == pastWord);
            for (size_t i = 0; i < released.size(); ++i)
                GA2T_CHECK(get32(kPoolNodes + 0x20u * static_cast<uint32_t>(i) + 8u) == released[i]);
            GA2T_CHECK(get32(pool + 8u) == kPoolNodes + 0x20u * static_cast<uint32_t>(released.size()));
            GA2T_CHECK(static_cast<uint32_t>(get(ctx, 29u)) == kStack);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW170ReleaseArrays);
}
GA2_END_DISC_NS

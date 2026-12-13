// Art-free checks for the C00975 hash-chain table and its two initializers.
#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kBucketsGlobal=0x7eb374u, kNodesGlobal=0x7eb370u, kCountGlobal=0x7eb378u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kBucketsGlobal=0x508ebcu, kNodesGlobal=0x508eb8u, kCountGlobal=0x508ec0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBucketsGlobal=0x7ecff4u, kNodesGlobal=0x7ecff0u, kCountGlobal=0x7ecff8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBucketsGlobal=0x51773cu, kNodesGlobal=0x517738u, kCountGlobal=0x517740u;
#else
        constexpr uint32_t kBucketsGlobal=0x50a33cu, kNodesGlobal=0x50a338u, kCountGlobal=0x50a340u;
#endif
        constexpr uint32_t kBacking=0x00a00000u;
        constexpr uint32_t kKeys=0x00a10000u;
        constexpr uint32_t kBytes=0x00a20000u;
        constexpr uint32_t kStack=0x01ff0000u;

        void resetTable(uint32_t nodeCapacity)
        {
            ::ga2::store<uint32_t>(kNodesGlobal,kBacking);
            ::ga2::store<uint32_t>(kBucketsGlobal,kBacking+(nodeCapacity<<4));
            ::ga2::store<uint32_t>(kCountGlobal,0u);
            for (uint32_t i=0;i<0x1000u;++i)
                ::ga2::store<uint32_t>(kBacking+(nodeCapacity<<4)+(i<<2),0xffffffffu);
        }
    }

    int runW00975HashTables()
    {
        using namespace ::ga2test;
        installArena();
        R5900Context &ctx=installContext();
        PS2Runtime runtime;
        PS2Runtime *const oldRuntime=::ga2::g_env.runtime;
        ::ga2::g_env.runtime=&runtime;
        const int before=counters().failures;

        // Distinct words with the same low-three-bit hash exercise one collision-chain edge.
        resetTable(8u);
        ::ga2::store<uint32_t>(kBytes,0x00000001u);
        ::ga2::store<uint32_t>(kBytes+8u,0x00000009u);
        ctx.pc=kAddr_C00975;
        GA2T_CHECK(C00975(::ga2::gptr<const uint8_t>(kBytes))==0);
        ctx.pc=kAddr_C00975;
        GA2T_CHECK(C00975(::ga2::gptr<const uint8_t>(kBytes))==0);
        ctx.pc=kAddr_C00975;
        GA2T_CHECK(C00975(::ga2::gptr<const uint8_t>(kBytes+8u))==1);
        GA2T_CHECK(::ga2::load<uint32_t>(kCountGlobal)==2u);
        GA2T_CHECK(::ga2::load<int32_t>(kBacking+16u+4u)==0u);
        GA2T_CHECK(::ga2::load<int32_t>(kBacking+16u+8u)==0);

        // C00976's zero-count path still clears the 4096 heads and returns an empty table.
        resetTable(8u);
        ctx.pc=kAddr_C00976;
        GA2T_CHECK(C00976(::ga2::gptr<const uint32_t>(kKeys),0,::ga2::gptr<void>(kBacking))==0);
        GA2T_CHECK(::ga2::load<uint32_t>(kBucketsGlobal)==kBacking);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+0x3ffcu)==0xffffffffu);

        // C00976 initializes its node prefix and counts duplicate words in the key array.
        resetTable(8u);
        ::ga2::store<uint32_t>(kBacking+0xcu,0xabcdef01u); // +0xc is deliberately not initialized.
        ::ga2::store<uint32_t>(kKeys,0x12345678u);
        ::ga2::store<uint32_t>(kKeys+4u,0x12345678u);
        ::ga2::store<uint32_t>(kKeys+8u,0x87654321u);
        ctx.pc=kAddr_C00976;
        GA2T_CHECK(C00976(::ga2::gptr<const uint32_t>(kKeys),3,::ga2::gptr<void>(kBacking))==2);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking)==0x12345678u);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+16u)==0x87654321u);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+4u)==2u);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+16u+4u)==1u);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+0xcu)==0xabcdef01u);

        // C00977's zero-count path likewise clears buckets and inserts no nodes.
        resetTable(8u);
        ctx.pc=kAddr_C00977;
        GA2T_CHECK(C00977(::ga2::gptr<const uint8_t>(kBytes+0x40u),0,::ga2::gptr<void>(kBacking))==0);
        GA2T_CHECK(::ga2::load<uint32_t>(kBucketsGlobal)==kBacking);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+0x3ffcu)==0xffffffffu);

        // C00977 packs byte triplets as 0x80BBGGRR before inserting the local word.
        resetTable(8u);
        ::ga2::store<uint8_t>(kBytes+0x40u,0x12u);
        ::ga2::store<uint8_t>(kBytes+0x41u,0x34u);
        ::ga2::store<uint8_t>(kBytes+0x42u,0x56u);
        ::ga2::store<uint8_t>(kBytes+0x43u,0x12u);
        ::ga2::store<uint8_t>(kBytes+0x44u,0x34u);
        ::ga2::store<uint8_t>(kBytes+0x45u,0x56u);
        ::ga2::store<uint8_t>(kBytes+0x46u,0x9au);
        ::ga2::store<uint8_t>(kBytes+0x47u,0xbcu);
        ::ga2::store<uint8_t>(kBytes+0x48u,0xdeu);
        ctx.r[29]=_mm_cvtsi64_si128(kStack);
        ctx.pc=kAddr_C00977;
        GA2T_CHECK(C00977(::ga2::gptr<const uint8_t>(kBytes+0x40u),3,::ga2::gptr<void>(kBacking))==2);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking)==0x80563412u);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+4u)==2u);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+16u)==0x80debc9au);
        GA2T_CHECK(::ga2::load<uint32_t>(kBacking+16u+4u)==1u);

        ::ga2::g_env.runtime=oldRuntime;
        return counters().failures-before;
    }
    GA2T_REGISTER(runW00975HashTables);
}
GA2_END_DISC_NS

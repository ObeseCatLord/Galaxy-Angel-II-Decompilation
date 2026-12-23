// t215: the CG node factory (C00585) and the model node with children (C00542). Expected values come from the listings;
// the allocator object's two functions are stubs.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t183_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t183test;

    namespace
    {
        constexpr uint32_t kPool215 = 0x00a00000u, kHead215 = 0x00a10000u, kHolder215 = 0x00a10100u,
                           kHeap215 = 0x00a10200u, kBuffer215c = 0x00a10300u, kCounter215 = 0x00a10400u,
                           kTemplates215 = 0x00a11000u, kModel215 = 0x00a12000u, kParams215 = 0x00a13000u,
                           kList215 = 0x00a14000u, kBlocks215 = 8u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kAllocator215 = 0x002b6688u, kFile215 = 0x002da290u, kName215 = 0x002da2c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kAllocator215 = 0x002d2b88u, kFile215 = 0x002f6aa0u, kName215 = 0x002f6ad8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kAllocator215 = 0x002b8188u, kFile215 = 0x002dbe10u, kName215 = 0x002dbe48u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kAllocator215 = 0x002e0c08u, kFile215 = 0x00304d20u, kName215 = 0x00304d58u;
#else
        constexpr uint32_t kAllocator215 = 0x002d3c08u, kFile215 = 0x002f7ba0u, kName215 = 0x002f7bd8u;
#endif

        uint32_t template215(uint32_t i) { return kTemplates215 + 0x80u * i; }
        void seedTemplate215(uint32_t i, uint32_t type, uint32_t key)
        {
            const uint32_t at = template215(i);
            std::memset(mem(at), 0, 0x80u);
            put32(at + 8u, type);
            put32(at + 0xcu, key);
            put32(at + 0x10u, 0x123450a0u);
        }

        void seedCg215()
        {
            AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690), kPool215, 0x80 * kBlocks215, 0x80);
            put32(kHead215, kHead215);
            put32(kHead215 + 4u, kHead215);
            put32(kHolder215, kHeap215);
            put32(kHolder215 + 4u, ::t115test::stubAddress(0u));
            put32(kHolder215 + 8u, ::t115test::stubAddress(1u));
            put32(kAllocator215, kHolder215);
            put32(kData_Word_CgAllocator_t173, kHolder215);
            std::memset(mem(kModel215), 0, 0x200u);
            std::memset(mem(kList215), 0, 0x40u);
            std::memset(mem(kBuffer215c), 0x77, 0x40u);

            // the model node's template
            seedTemplate215(0u, 4u, 20u);
            put32(template215(0u) + 0x28u, kModel215);
            put32(template215(0u) + 0x2cu, kList215);
            put32(template215(0u) + 0x38u, 0x11223344u);
            put32(template215(0u) + 0x3cu, 0x55667788u);
            // record children (type 1) with their parameter blocks
            for (uint32_t i = 1u; i < 3u; ++i)
            {
                const uint32_t params = kParams215 + 0x80u * i, p = params + 8u;
                seedTemplate215(i, 1u, i == 1u ? 30u : 10u);
                put32(template215(i) + 0x28u, kCounter215 + 4u * i);
                put32(template215(i) + 0x68u, params);
                put32(kCounter215 + 4u * i, 5u);
                std::memset(mem(params), 0, 0x40u);
                put32(p + 4u, 0xa1b2c3d4u + i);
                put32(p + 8u, 90u * i);
                put32(p + 0xcu, 180u);
                put32(p + 0x10u, static_cast<uint32_t>(-45));
                put32(p + 0x14u, 100u * i);
                put32(p + 0x18u, 250u);
                put32(p + 0x20u, static_cast<uint32_t>(-7));
                put32(p + 0x24u, 12u + i);
            }
            seedTemplate215(3u, 3u, 1u); // no such type
        }

        void childCheck215(uint32_t child, uint32_t i, uint32_t parent)
        {
            const float hundredth = ::ga2::floatFromBits(0x3c23d70au), radians = ::ga2::floatFromBits(0x3c8efa34u);
            const auto bits = [](float f) { return ::ga2::bitsOfFloat(f); };
            GA2T_CHECK(get32(child + 0x6cu) == parent);
            GA2T_CHECK((get32(child + 0x10u) & 0x10000000u) != 0u);
            GA2T_CHECK(get32(child + 0x38u) == 0xa1b2c3d4u + i);
            GA2T_CHECK(get32(child + 0x60u) == bits(static_cast<float>(100u * i) * hundredth));
            GA2T_CHECK(get32(child + 0x64u) == bits(250.0f * hundredth));
            GA2T_CHECK(get32(child + 0x54u) == bits(180.0f * radians));
            GA2T_CHECK(get32(child + 0x58u) == bits(static_cast<float>(90u * i) * radians));
            GA2T_CHECK(get32(child + 0x5cu) == bits(-45.0f * radians));
            GA2T_CHECK(get32(child + 0x3cu) == bits(-7.0f));
            GA2T_CHECK(get32(child + 0x40u) == bits(static_cast<float>(12u + i)));
        }

        void modelCases215()
        {
            World w;
            seedCg215();
            w.env.prepare();
            put32(kModel215 + 0x14u, 3u);
            put32(kList215, template215(1u));
            put32(kList215 + 8u, template215(2u));
            put32(kModel215 + 0x38u, 3u);                                   // out of range
            put32(kModel215 + 0x38u + 0x40u, static_cast<uint32_t>(-1));    // none
            put32(kModel215 + 0x38u + 0x80u, 0u);                           // the third part hangs on the first
            ::t115test::stubs().results[0] = {kBuffer215c};
            const uint32_t node =
                Common_NewCgNode_C00585(gptr<void>(kHead215), template215(0u), 0u).addr;
            GA2T_CHECK(node != 0u);
            if (node == 0u)
                return;
            GA2T_CHECK(::t115test::stubs().seen.size() == 1u);
            if (!::t115test::stubs().seen.empty())
            {
                const auto &call = ::t115test::stubs().seen[0];
                GA2T_CHECK(call.a0 == kHeap215 && call.a1 == 12u && call.a2 == 0x10u && call.a3 == kName215);
            }
            GA2T_CHECK(get32(node + 0x10u) == 0x400000a0u);
            GA2T_CHECK(get32(node + 0x14u) == 0u);
            GA2T_CHECK(get32(node + 0x2cu) == kBuffer215c);
            GA2T_CHECK(get32(node + 0x30u) == 0u && get32(node + 0x34u) == 0u);
            GA2T_CHECK(get32(node + 0x38u) == 0x11223344u && get32(node + 0x3cu) == 0x55667788u);
            GA2T_CHECK(get32(kModel215) == 1u);
            const uint32_t first = get32(kBuffer215c), third = get32(kBuffer215c + 8u);
            GA2T_CHECK(get32(kBuffer215c + 4u) == 0u);
            GA2T_CHECK(first != 0u && third != 0u);
            childCheck215(first, 1u, node);
            childCheck215(third, 2u, node);
            GA2T_CHECK(get32(third + 0x14u) == first);
            // sorted by +0xc: 10, 20, 30
            GA2T_CHECK(get32(kHead215) == third);
            GA2T_CHECK(get32(third) == node);
            GA2T_CHECK(get32(node) == first);
            GA2T_CHECK(get32(first) == kHead215);
            GA2T_CHECK(get32(kHead215 + 4u) == first && get32(node + 4u) == third);
        }

        // a part that cannot be made: the made ones are released, the buffer is freed, the node goes back to the pool.
        // C00549 frees a record's +0x28 word through the allocator (line 0x8c7) and puts its node back at once.
        void failCases215()
        {
            World w;
            seedCg215();
            w.env.prepare();
            put32(kModel215 + 0x14u, 2u);
            put32(kList215, template215(1u));
            put32(kList215 + 4u, template215(3u));
            ::t115test::stubs().results[0] = {kBuffer215c};
            const uint32_t free = get32(kData_FixedPool_2b6690 + 0x10u);
            GA2T_CHECK(Common_NewCgModelNode_C00542(gptr<void>(kHead215), gptr<void>(template215(0u)), 0u).addr == 0u);
            GA2T_CHECK(get32(kData_FixedPool_2b6690 + 0x10u) == free); // the node's block is the free head again
            GA2T_CHECK(::t115test::stubs().seen.size() == 3u);
            if (::t115test::stubs().seen.size() == 3u)
            {
                const auto &record = ::t115test::stubs().seen[1];
                GA2T_CHECK(record.stub == 1u && record.a0 == kHeap215 && record.a1 == kCounter215 + 4u &&
                           record.a2 == kData_Str_CgManFile_t173 && record.a3 == 0x8c7u);
                GA2T_CHECK(get32(kHead215) == kHead215 && get32(kHead215 + 4u) == kHead215);
                GA2T_CHECK(get32(kData_FixedPool_2b6690 + 0xcu) == kBlocks215);
                const auto &last = ::t115test::stubs().seen.back();
                GA2T_CHECK(last.stub == 1u && last.a0 == kHeap215 && last.a1 == kBuffer215c && last.a2 == kFile215 &&
                           last.a3 == 0x756u);
            }
        }

        // no parts; a flag in the upper word only still starts the node
        void startCases215()
        {
            for (const uint64_t flag : {0ull, 0x100000000ull})
            {
                World w;
                seedCg215();
                w.env.prepare();
                put32(kModel215 + 0x14u, 0u);
                ::t115test::stubs().results[0] = {kBuffer215c};
                const uint32_t node = Common_NewCgNode_C00585(gptr<void>(kHead215), template215(0u), flag).addr;
                GA2T_CHECK(node != 0u && get32(kHead215) == node && get32(kHead215 + 4u) == node);
                if (node != 0u)
                {
                    GA2T_CHECK((get32(node + 0x10u) & 0x40000000u) != 0u);
                    GA2T_CHECK(((get32(node + 0x10u) & 0x20000000u) != 0u) == (flag != 0u));
                }
            }
            World w;
            seedCg215();
            w.env.prepare();
            GA2T_CHECK(Common_NewCgNode_C00585(gptr<void>(kHead215), 0u, 0u).addr == 0u);
            GA2T_CHECK(Common_NewCgNode_C00585(gptr<void>(kHead215), template215(3u), 0u).addr == 0u);
            GA2T_CHECK(get32(kHead215) == kHead215);
        }
    }

    int runW215Cg()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        modelCases215();
        failCases215();
        startCases215();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW215Cg);
}
GA2_END_DISC_NS

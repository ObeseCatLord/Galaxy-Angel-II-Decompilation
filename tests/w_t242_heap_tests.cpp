// t242: the functions that free heap objects (C00427, C00428, C00472, C06714).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t242.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        constexpr uint32_t kSelf242 = 0x00900000u;

        // --------------------------------------------------------------------------------------- C00427, C00428
        void removeListedCases242()
        {
            constexpr uint32_t kObject = 0x00a40000u, kVt = 0x00b00000u, kList = kSelf242 + 0x28u,
                               kSentinel = kSelf242 + 0x200u;
            struct Case
            {
                uint64_t object;
                uint32_t keyWord;
            };
            const Case cases[] = {{kObject, kObject}, {0x1234567800000000ull | kObject, kObject},
                                  {0x1234567800000000ull, 0u}, {0ull, 0u}};
            Env57 env;
            for (const bool other : {false, true})
                for (const Case &c : cases)
                {
                    env.reseed();
                    auto &ctx = env.ctx;
                    StubScope stubs(env.scope.runtime);
                    const uint32_t node1 = allocate57(0x10u).addr, node2 = allocate57(0x10u).addr;
                    put32(kList + 4u, kSentinel);
                    put32(kSentinel, node1);
                    put32(kSentinel + 4u, node2);
                    put32(node1, node2);
                    put32(node1 + 4u, kSentinel);
                    put32(node1 + 8u, c.keyWord);
                    put32(node2, kSentinel);
                    put32(node2 + 4u, node1);
                    put32(node2 + 8u, 0x8888u);
                    const uint32_t objectAddr = static_cast<uint32_t>(c.object);
                    put32(objectAddr + 0x1cu, kVt);
                    put16(kVt + 8u, static_cast<uint16_t>(-0x18));
                    put32(kVt + 0xcu, kStubAddr[2]);
                    if (other)
                        Common_RemoveAndDeleteListed_C00428(gptr<void>(kSelf242), c.object);
                    else
                        Common_RemoveAndDeleteListed_C00427(gptr<void>(kSelf242), c.object);
                    GA2T_CHECK(get32(kSentinel) == node2 && get32(node2 + 4u) == kSentinel);
                    GA2T_CHECK(get32(kStack57 - 0x20u) == static_cast<uint32_t>(c.object));
                    GA2T_CHECK(recs().size() == (c.object != 0u ? 1u : 0u));
                    if (c.object != 0u && !recs().empty())
                        GA2T_CHECK(recs()[0].id == 2u &&
                                   static_cast<uint32_t>(recs()[0].a0) == objectAddr - 0x18u && recs()[0].a1 == 3u);
                    GA2T_CHECK(static_cast<uint32_t>(get(ctx, 29u)) == kStack57);
                }
        }

        // --------------------------------------------------------------------------------------- C00472
        void movieDeleteCases242()
        {
            Env57 env;
            for (const uint64_t flags : {0ull, 1ull, 0x100000000ull, 0x100000001ull})
            {
                // the same releases made directly, on a heap seeded the same way
                env.reseed();
                gptr<void> self = allocate57(0x20u), member = allocate57(0x60u);
                put32(member.addr, 0u); // no movie request
                put32(self.addr + 4u, member.addr);
                put32(self.addr, kData_Vtbl_CMovieManager_t242);
                uint64_t expected = C00060(member);
                if ((flags & 1u) != 0u)
                    expected = C00060(self);
                const std::vector<uint8_t> image = heapImage57();

                env.reseed();
                self = allocate57(0x20u);
                member = allocate57(0x60u);
                put32(member.addr, 0u);
                put32(self.addr + 4u, member.addr);
                put32(self.addr, 0x55555555u);
                const uint64_t got = CMovieManager_vfn_1(self, flags);
                GA2T_CHECK(got == expected);
                GA2T_CHECK(heapImage57() == image);
                GA2T_CHECK(static_cast<uint32_t>(get(env.ctx, 29u)) == kStack57);
            }
        }

        // --------------------------------------------------------------------------------------- C06714
        void voiceHolderCases242()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kEntry = 0x00b00000u;
            Env57 env;
            for (const uint64_t flags : {0ull, 1ull, 0x100000000ull})
                for (const bool held : {false, true})
                {
                    env.reseed();
                    gptr<void> self = allocate57(0x40u);
                    put32(self.addr + 0x20u, 0u);
                    if ((flags & 1u) != 0u)
                        (void)C00060(self);
                    const std::vector<uint8_t> image = heapImage57();

                    env.reseed();
                    self = allocate57(0x40u);
                    put32(kEntry, 8u); // a busy entry: detaching only marks it
                    put32(self.addr + 0x20u, held ? kEntry : 0u);
                    Common_DestroyVoiceHolder_C06714(self, flags);
                    GA2T_CHECK(get32(kEntry) == (held ? 0x19u : 8u));
                    if ((flags & 1u) == 0u)
                        GA2T_CHECK(get32(self.addr + 0x20u) == 0u);
                    GA2T_CHECK(heapImage57() == image);
                    GA2T_CHECK(static_cast<uint32_t>(get(env.ctx, 29u)) == kStack57);
                }
#endif
        }
    }

    int runW242HeapTests()
    {
        const int before = counters().failures;
        removeListedCases242();
        movieDeleteCases242();
        voiceHolderCases242();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW242HeapTests);
}
GA2_END_DISC_NS

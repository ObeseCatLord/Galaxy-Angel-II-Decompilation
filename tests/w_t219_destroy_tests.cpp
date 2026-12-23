// t219: the destructor of the voice report manager (C02526). The object, the tree's head and its nodes come from the
// default heap, which is where the listing gives them back (zettai 19ed94: heap 0x2B6420), and the textures have five
// references, so that each release shows as one reference less.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t219.h"
#include "w_t181_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        using namespace ::t115test;

        constexpr uint32_t kTexturesD = 0x00600000u, kHandlePoolD = 0x00700000u;

        void seedHandlesD()
        {
            constexpr uint32_t slots = 0x00702000u, tags = 0x00702100u, freed = 0x00702200u;
            std::memset(mem(kHandlePoolD), 0, 0x3000u);
            put32(kHandlePoolD + 4u, slots);
            put32(kHandlePoolD + 8u, slots + 0x10u);
            put32(kHandlePoolD + 0x14u, tags);
            put32(kHandlePoolD + 0x18u, tags + 0x10u);
            put32(kHandlePoolD + 0x20u, freed);
            put32(kHandlePoolD + 0x24u, freed);
            put32(kHandlePoolD + 0x28u, freed + 0x10u);
            put32(kHandlePoolD + 0x2cu, freed + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(freed + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kHandlePoolD);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
        }

        uint32_t texture(uint32_t i) { return kTexturesD + 0x100u * i; }
        uint32_t references(uint32_t i) { return get32(texture(i) + 0x18u); }

        // a node: +4 parent, +8 left, +0xc right, +0x14 the texture
        void node(uint32_t at, uint32_t parent, uint32_t left, uint32_t right, uint32_t value)
        {
            std::memset(mem(at), 0, 0x18u);
            put32(at + 4u, parent);
            put32(at + 8u, left);
            put32(at + 0xcu, right);
            put32(at + 0x14u, value);
        }

        void destroyCases()
        {
            Env env;
            GA2T_CHECK(env.ok);
            for (const uint64_t flags : {0ull, 1ull, 0x100000000ull})
                for (const bool empty : {false, true})
                    for (const int32_t count : {3, 0})
                    {
                        clearArena();
#ifdef runNative
                        ::origcheck::readOnlyData();
#endif
                        stubs().reset();
                        env.prepare();
                        env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                        ::ga2::g_env.ctx = &env.ctx;
                        seedHandlesD();
                        t181test::seedDefaultHeap();
                        const uint32_t before = t181test::heapUsed();
                        const uint32_t object = t181test::heapTake(0x190u);
                        const uint32_t withObject = t181test::heapUsed();
                        std::memset(mem(object), 0, 0x190u);
                        (void)Common_ConstructTaskBase_C00086(gptr<void>(object), 2u, 0u);
                        for (uint32_t i = 0; i < 8u; ++i)
                        {
                            std::memset(mem(texture(i)), 0, 0x60u);
                            put32(texture(i) + 0x18u, 5u);
                        }
                        // the array: texture 0, a gap, texture 1; the single one at +0x170 is texture 2
                        put32(object + 0x170u, texture(2));
                        put32(object + 0x174u, texture(0));
                        put32(object + 0x17cu, texture(1));
                        put32(object + 0x180u, static_cast<uint32_t>(count));
                        const uint32_t head = t181test::heapTake(0x20u);
                        if (empty)
                        {
                            node(head, 0u, head, head, 0u);
                            put32(object + 0x168u, 0u);
                        }
                        else
                        {
                            // in order: A, R, C, B (C is B's left child)
                            const uint32_t r = t181test::heapTake(0x20u), a = t181test::heapTake(0x20u),
                                           b = t181test::heapTake(0x20u), c = t181test::heapTake(0x20u);
                            node(head, r, a, b, 0u);
                            node(r, head, a, b, texture(3));
                            node(a, r, 0u, 0u, texture(4));
                            node(b, r, c, 0u, texture(5));
                            node(c, b, 0u, 0u, 0u);
                            put32(object + 0x168u, 4u);
                        }
                        put32(object + 0x164u, head);
                        env.prepare();
                        const uint64_t got = invoke<&CSLGVoiceReportManager_vfn_1>(
                            env, true, kAddr_CSLGVoiceReportManager_vfn_1, gptr<void>(object), flags);
                        GA2T_CHECK(env.preserved());
                        GA2T_CHECK(references(0) == (count > 0 ? 4u : 5u) && references(1) == (count > 0 ? 4u : 5u));
                        GA2T_CHECK(references(2) == 4u);
                        for (const uint32_t i : {3u, 4u, 5u})
                            GA2T_CHECK(references(i) == (empty ? 5u : 4u));
                        GA2T_CHECK(references(6) == 5u && references(7) == 5u);
                        GA2T_CHECK(get32(object + 0x168u) == 0u);
                        const bool freed = (flags & 1u) != 0u;
                        // the head and every node went back; the object only with bit 0
                        GA2T_CHECK(t181test::heapUsed() == (freed ? before : withObject));
                        if (!freed)
                        {
                            GA2T_CHECK(got == 0u);
                            GA2T_CHECK(get32(object + 0x2cu) == kData_Vtbl_TaskBaseThird_t185); // the base destructor ran
                        }
                    }
        }
    }

    int runW219Destroy()
    {
        const int before = counters().failures;
        destroyCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW219Destroy);
} // namespace tests
GA2_END_DISC_NS

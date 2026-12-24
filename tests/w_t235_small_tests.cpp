// t235: the damped sine (C04211), the static destructor pass (C05510), the slice store (C05371) and the atomic draw
// (C06185). Expected values are written out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t114.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t235.h"
#include "ga2/fpu.h"
#include "w_d1_support.h"
#include "w_t193_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w235m
    {
        using namespace t193test;
        using ::ga2::gptr;

        constexpr uint64_t kSaved = 0x1122334400000000ull;

        inline uint32_t bits(float f)
        {
            uint32_t v;
            std::memcpy(&v, &f, 4);
            return v;
        }

        // -------------------------------------------------------------- C04211
        void sineCases()
        {
            struct Case
            {
                float amplitude, frequency, power, duration, time;
                bool inside;
            };
            const Case cases[] = {{3.0f, 2.0f, 1.0f, 4.0f, 1.0f, true}, {-5.0f, 0.25f, 0.0f, 2.0f, 1.5f, true},
                                  {3.0f, 2.0f, 1.0f, 4.0f, 0.0f, false}, {3.0f, 2.0f, 1.0f, 4.0f, -1.0f, false},
                                  {3.0f, 2.0f, 1.0f, 4.0f, 4.0f, false}, {3.0f, 2.0f, 1.0f, 4.0f, 5.0f, false}};
            for (const Case &k : cases)
            {
                d1::Rig rig;
                rig.f.enter(kAddr_Common_DampedSine_C04211);
                rig.f.ctx->in_delay_slot = false;
                float expected = 0.0f;
                if (k.inside)
                {
                    // power 1 and 0 are exact: the envelope is the ratio itself, or 1
                    const float ratio = (k.duration - k.time) / k.duration;
                    const float envelope = k.power == 1.0f ? ratio : 1.0f;
                    const float wave = Axl_Sin(k.frequency * k.time);
                    expected = wave * k.amplitude * envelope;
                    GA2T_CHECK(expected != 0.0f);
                }
                const float in[]{k.amplitude, k.frequency, k.power, k.duration, k.time};
                for (unsigned i = 0; i < 5u; ++i)
                    rig.f.ctx->f[12u + i] = in[i];
                for (unsigned i = 20u; i <= 23u; ++i)
                    rig.f.ctx->f[i] = 100.5f + static_cast<float>(i);
                ::ga2::abi::callin<&Common_DampedSine_C04211, 0u>(::ga2::g_arena, rig.f.ctx, &rig.f.runtime);
                GA2T_CHECK(rig.f.ctx->pc == t40::GEnv::kReturn && rig.f.reg(29u) == t40::GEnv::kStack);
                GA2T_CHECK(bits(rig.f.ctx->f[0]) == bits(expected));
                const uint32_t frame = t40::GEnv::kStack - 0x30u;
                GA2T_CHECK(get32(frame + 8u) == bits(120.5f) && get32(frame + 0x10u) == bits(121.5f));
                GA2T_CHECK(get32(frame + 0x18u) == bits(122.5f) && get32(frame + 0x20u) == bits(123.5f));
                GA2T_CHECK(get32(frame) == t40::GEnv::kReturn);
                for (unsigned i = 20u; i <= 23u; ++i)
                    GA2T_CHECK(rig.f.ctx->f[i] == 100.5f + static_cast<float>(i));
            }
        }

        // -------------------------------------------------------------- C05510
        constexpr uint32_t kStubA = 0x002bfb00u, kStubB = 0x002bfb40u, kList = 0x00700000u, kObject = 0x00701000u;
        struct Seen
        {
            uint32_t stub, a0, sp;
        };
        inline std::vector<Seen> g_seen;
        template <uint32_t Which>
        void stub(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_seen.push_back({Which, static_cast<uint32_t>(get(*ctx, 4u)), static_cast<uint32_t>(get(*ctx, 29u))});
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void destructorCases()
        {
            for (const uint32_t count : {0u, 2u})
                for (const uint32_t done : {0u, 1u})
                {
                    d1::Rig rig;
                    rig.f.enter(kAddr_Libc_RunStaticDestructors_C05510);
                    rig.f.ctx->in_delay_slot = false;
                    rig.f.runtime.registerFunction(kStubA, &stub<0>);
                    rig.f.runtime.registerFunction(kStubB, &stub<1>);
                    g_seen.clear();
                    put32(kList, count != 0u ? kStubB : 0u);
                    put32(kList + 4u, kStubA);
                    put32(kList + 8u, 0u);
                    put32(kData_Ptr_StaticDtorCursor_t235, kList);
                    put32(kData_Word_StaticDtorsDone_t235, done);
                    const int sema = rig.f.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                    put32(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
                    std::memset(mem(kObject), 0, 0x20u);
                    put32(kObject + 8u, kData_Data_2d6850_t114);
                    put32(kData_Ptr_FrameObjects_t215, kObject);
                    ::ga2::abi::callin<&Libc_RunStaticDestructors_C05510, 0u>(::ga2::g_arena, rig.f.ctx, &rig.f.runtime);
                    GA2T_CHECK(rig.f.ctx->pc == t40::GEnv::kReturn && rig.f.reg(29u) == t40::GEnv::kStack);
                    GA2T_CHECK(g_seen.size() == count);
                    if (count == 2u)
                    {
                        GA2T_CHECK(g_seen[0].stub == 1u && g_seen[0].a0 == kList);
                        GA2T_CHECK(g_seen[1].stub == 0u && g_seen[1].a0 == kList + 4u);
                        // a call-out adds a gap of 0x10, the original's own call does not
                        GA2T_CHECK(g_seen[0].sp == t40::GEnv::kStack - 0x20u || g_seen[0].sp == t40::GEnv::kStack - 0x10u);
                    }
                    GA2T_CHECK(get32(kData_Ptr_StaticDtorCursor_t235) == kList + 4u * count);
                    GA2T_CHECK(get32(kData_Word_StaticDtorsDone_t235) == 1u);
                    // deregistered only the first time
                    GA2T_CHECK(get32(kData_Ptr_FrameObjects_t215) == (done != 0u ? kObject : 0u));
                    GA2T_CHECK(rig.f.runtime.eeScheduler().semaphore(sema)->count == 1);
                }
        }

        // -------------------------------------------------------------- C05371
        constexpr uint32_t kSlice = 0x00702000u, kDest = 0x00710000u;
        uint32_t store(World &world, uint64_t kind)
        {
            uint64_t result = 0u;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 4u, kind);
                set(c, 5u, kSlice);
                set(c, 29u, kSp);
                set(c, 31u, kReturnTo);
                c.pc = kAddr_Common_StoreSliceData_C05371;
                ::ga2::abi::callin<&Common_StoreSliceData_C05371, 0u>(::ga2::g_arena, &c, &rt);
                result = get(c, 2u);
                GA2T_CHECK(c.pc == kReturnTo && static_cast<uint32_t>(get(c, 29u)) == kSp);
            });
            GA2T_CHECK(get64Frame(kSp - 0x10u) == kReturnTo);
            return static_cast<uint32_t>(result);
        }

        void seedSlice(uint32_t size, uint32_t blocks)
        {
            std::memset(mem(kSlice), 0, 0x20u);
            put32(kSlice + 4u, 0x5555u);
            put32(kSlice + 8u, 0x80u);
            put32(kSlice + 0xcu, size);
            put32(kSlice + 0x10u, blocks);
            put32(kSlice + 0x14u, 0x100u);
            put32(kData_Word_MceSliceDestination_t176, kDest);
            std::memset(mem(kDest - 0x10u), 0xcd, 0x200u);
            for (uint32_t i = 0; i < 0x200u; ++i)
                *mem(kData_Buf_SliceData_t235 + i) = static_cast<uint8_t>(i * 7u + 3u);
            for (uint32_t i = 0; i < 0x100u; ++i)
                *mem(kData_Obj_MceSliceSource_t176 + 0x100u + i) = static_cast<uint8_t>(i < 0x80u ? i * 5u + 1u : 0xffu);
        }

        void sliceCases()
        {
            { // kind 2: the staging buffer to the running destination
                World world;
                seedSlice(0x90u, 0u);
                GA2T_CHECK(store(world, 2u) == kSlice);
                GA2T_CHECK(std::memcmp(mem(kDest), mem(kData_Buf_SliceData_t235), 0x90u) == 0);
                GA2T_CHECK(*mem(kDest + 0x90u) == 0xcdu && *mem(kDest - 1u) == 0xcdu);
                GA2T_CHECK(get32(kData_Word_MceSliceDestination_t176) == kDest + 0x90u);
                GA2T_CHECK(get32(kSlice + 4u) == 0u);
            }
            for (const uint64_t kind : {uint64_t{0}, uint64_t{3}, uint64_t{0x100000001ull}, uint64_t{0x100000002ull}})
            { // any other kind (the whole register): only word +4
                World world;
                seedSlice(0x90u, 0u);
                GA2T_CHECK(store(world, kind) == kSlice);
                GA2T_CHECK(get32(kSlice + 4u) == 0u && get32(kData_Word_MceSliceDestination_t176) == kDest);
                GA2T_CHECK(*mem(kDest) == 0xcdu);
            }
            { // kind 1: what mceExtractSliceData answers (nothing to deliver: 0)
                World world;
                seedSlice(0u, 0u);
                GA2T_CHECK(store(world, 1u) == kSlice);
                GA2T_CHECK(get32(kSlice + 4u) == 0u);
            }
            { // kind 1 with a block whose correction code is wrong
                int32_t expected = 0;
                {
                    World world;
                    seedSlice(0x80u, 2u);
                    onThread(world, [&](R5900Context &c, PS2Runtime &) {
                        set(c, 29u, kSp);
                        ::ga2::g_env.ctx = &c;
                        expected = mceExtractSliceData(gptr<void>(kSlice));
                    });
                }
                GA2T_CHECK(expected != 0);
                World world;
                seedSlice(0x80u, 2u);
                GA2T_CHECK(store(world, 1u) == kSlice);
                GA2T_CHECK(get32(kSlice + 4u) == static_cast<uint32_t>(expected));
            }
        }
    }

    int runW235Small()
    {
        using namespace w235m;
        const int before = counters().failures;
        sineCases();
        destructorCases();
        sliceCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW235Small);
}
GA2_END_DISC_NS

// Synthetic fixtures for the t256 common entries.
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t184.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t171.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;
    namespace
    {
        constexpr uint32_t obj256 = 0x00dc0000u, entries256 = 0x00dc1000u, rows256 = 0x00dc2000u,
                           pos256 = 0x00dc3000u, mgr256 = 0x00dd0000u, vec256 = 0x00de0000u;
        constexpr uint32_t handler256 = 0x002bfc80u;
        struct Left256 {};
        uint32_t handlerCalls256;
        void terminate256(uint8_t *, R5900Context *, PS2Runtime *)
        {
            ++handlerCalls256;
            throw Left256{};
        }
        void seedSound256()
        {
            std::memset(mem(obj256), 0, 0x4000u);
            std::memset(mem(mgr256), 0, 0x2000u);
            std::memset(mem(vec256), 0, 0x400u);
            put32(obj256 + 0x94u, entries256);
            put32(obj256 + 0x98u, entries256 + 8u);
            put32(obj256 + 0x84u, rows256);
            put16(entries256, 1u);
            put16(entries256 + 2u, 0u);
            put16(entries256 + 4u, 3u);
            put16(entries256 + 6u, 0u);
            put32(vec256 + 4u, vec256 + 0x40u);
            put32(vec256 + 8u, vec256 + 0x40u + 284u);
            put32(vec256 + 0x40u + 0xcu, 32u);
            put32(vec256 + 0x40u + 0x14u, vec256 + 0x200u);
            put32(kData_ElemVecPtr_2b694c, vec256);
            put32(kData_Ptr_2badf0_t119, mgr256);
            put32(kData_Ptr_HandleList_t237, mgr256);
            put32(mgr256 + 8u, 1u); // source creation returns before allocating
            for (unsigned i = 0; i < 5u; ++i)
                put32(rows256 + 4u * i, 0x3f800000u + i);
            for (unsigned i = 0; i < 4u; ++i)
                put32(pos256 + 4u * i, 0x40000000u + i);
        }
    }

    int runW256Wrappers()
    {
        const int before = counters().failures;
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok) return counters().failures - before;
            env.prepare();
            std::memset(mem(obj256), 0, 0x400u);
            put32(obj256 + 0x3cu, 2u); // queue node is already handled
            invoke<&C00101>(env, true, kAddr_C00101, uint64_t{7}, gptr<void>(obj256));
            GA2T_CHECK(get32(obj256 + 0x3cu) == 2u && env.preserved());

            put32(obj256 + 0x104u, obj256 + 0x120u);
            put32(obj256 + 0x128u, obj256 + 0x120u);
            put32(obj256 + 0x12cu, obj256 + 0x120u);
            env.prepare();
            GA2T_CHECK(invoke<&C00136>(env, true, kAddr_C00136, gptr<void>(obj256 + 0x100u), uint32_t{17}) == 0u);
            GA2T_CHECK(get32(obj256 + 0x128u) == obj256 + 0x120u && env.preserved());

            put32(kData_Word_TextFd_t205, 0xffffffffu);
            env.prepare();
            GA2T_CHECK(invoke<&C00165>(env, true, kAddr_C00165, gptr<const char>(obj256)) == 0xffffffffffffffffull);
            GA2T_CHECK(env.preserved());

            for (uint32_t p : {0u, obj256 + 0x200u})
            {
                put32(obj256 + 0x20u, p);
                env.prepare();
                // The nonzero submission is covered with a packet fixture below.
                if (p == 0u)
                    GA2T_CHECK(invoke<&CDisplaylistObj_vfn_2>(env, true, kAddr_CDisplaylistObj_vfn_2, gptr<void>(obj256)) == 1u);
            }
            for (bool clear : {false, true})
            {
                const uint32_t pool = kData_Pool_CgNodes_t183;
                std::memset(mem(pool), 0, 0x18u);
                put32(pool + 0x10u, 0xabcdef01u);
                put32(kData_Word_CgNodeAllocator_t183, 0x1234u);
                env.prepare();
                if (clear)
                    invoke<&C00576>(env, true, kAddr_C00576);
                else
                    invoke<&C00559>(env, true, kAddr_C00559);
                GA2T_CHECK(get32(pool) == 0u && get32(pool + 0x10u) == 0xabcdef01u);
                GA2T_CHECK(get32(kData_Word_CgNodeAllocator_t183) == (clear ? 0u : 0x1234u));
                GA2T_CHECK(env.preserved());
            }
            std::memset(mem(obj256), 0, 0x400u);
            put32(obj256, 0x1122u);
            put32(obj256 + 0x100u, 0x3344u);
            env.prepare();
            invoke<&C00779>(env, true, kAddr_C00779, uint64_t{obj256}, uint64_t{obj256 + 0x100u});
            GA2T_CHECK(get32(obj256 + 0x10u) == obj256 + 0x100u);
            GA2T_CHECK(get32(obj256 + 0xcu) == 0x3344u && get32(obj256 + 0x120u) == obj256);
            GA2T_CHECK(get32(obj256 + 0x11cu) == 0x1122u && get32(obj256 + 0x14u) == 0xffffffffu &&
                       get32(obj256 + 0x18u) == 0u);
            GA2T_CHECK(env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW256Wrappers);

    int runW256Display()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return counters().failures - before;
        constexpr uint32_t packet = 0x00df0000u;
        put32(kData_PacketState_t171 + 4u, packet);
        put32(kData_PacketState_t171 - 0x30u, 0u); // disable double buffering
        put32(kData_PacketState_t171 + 8u, 0u);
        put32(kData_PacketState_t171 + 0xcu, 0u);
        put32(obj256 + 0x20u, 0x123450u);
        env.prepare();
        GA2T_CHECK(invoke<&CDisplaylistObj_vfn_2>(env, true, kAddr_CDisplaylistObj_vfn_2, gptr<void>(obj256)) == 1u);
        GA2T_CHECK(get32(packet) == 0x50000000u && get32(packet + 4u) == 0x123450u);
        GA2T_CHECK(get32(kData_PacketState_t171 + 4u) == packet + 0x10u && env.preserved());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW256Display);

    int runW256Sound()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return counters().failures - before;
        seedSound256();
        env.prepare();
        // Negative index and one-past-end must not read an entry.
        invoke<&C00932>(env, true, kAddr_C00932, gptr<void>(obj256), int32_t{-1});
        invoke<&C00932>(env, true, kAddr_C00932, gptr<void>(obj256), int32_t{1});
        put16(entries256 + 2u, 0xffffu);
        invoke<&C00932>(env, true, kAddr_C00932, gptr<void>(obj256), int32_t{0});
        put16(entries256 + 2u, 0u);
        put16(entries256 + 4u, 0xffffu);
        invoke<&C00932>(env, true, kAddr_C00932, gptr<void>(obj256), int32_t{0});
        put16(entries256 + 4u, 3u);
        put32(vec256 + 0x200u, 8u); // flag set: skip free voice
        invoke<&C00932>(env, true, kAddr_C00932, gptr<void>(obj256), int32_t{0});

        // Clear flag: every voice busy, so the free-voice search returns without starting hardware.
        put32(vec256 + 0x200u, 0u);
        put32(kData_Word_VoiceManager_t227, mgr256 + 0x1000u);
        put32(mgr256 + 0x1400u + 8u, 2u);
        for (unsigned i = 0; i < 24u; ++i)
            put32(mgr256 + 0x1000u + 8u + i * 4u, mgr256 + 0x1400u);
        invoke<&C00932>(env, true, kAddr_C00932, gptr<void>(obj256), int32_t{0});

        for (int32_t index : {-1, 1, 0})
        {
            env.prepare();
#if GA2_FAMILY_IS(B) || GA2_FAMILY_IS(C)
            GA2T_CHECK(invoke<&C00930>(env, true, kAddr_C00930, gptr<void>(obj256), index, gptr<const void>(pos256)) == 0u);
            GA2T_CHECK(invoke<&C00931>(env, true, kAddr_C00931, gptr<void>(obj256), index, uint64_t{pos256}, uint64_t{9}) == 0u);
#else
            GA2T_CHECK(invoke<&C06720>(env, true, kAddr_C06720, gptr<void>(obj256), index, gptr<const void>(pos256)) == 0u);
            GA2T_CHECK(invoke<&C06721>(env, true, kAddr_C06721, gptr<void>(obj256), index, uint64_t{pos256}, uint64_t{9}) == 0u);
#endif
            GA2T_CHECK(env.preserved());
        }
        // The busy source manager returns zero after the parameter block has been built.
        // Inspect the original frame offsets before the next invocation reuses the stack.
        env.prepare();
#if GA2_FAMILY_IS(B) || GA2_FAMILY_IS(C)
        GA2T_CHECK(invoke<&C00930>(env, true, kAddr_C00930, gptr<void>(obj256), int32_t{0}, gptr<const void>(pos256)) == 0u);
        constexpr uint32_t shotFrame = kStack - 0x70u, positionOffset = 0x30u, keptFrame = kStack - 0x60u;
        GA2T_CHECK(get32(shotFrame) == 3u && get32(shotFrame + 0x20u) == 0x3f800004u);
        for (unsigned i = 0; i < 4u; ++i)
            GA2T_CHECK(get32(shotFrame + positionOffset + i * 4u) == 0x40000000u + i);
        env.prepare();
        GA2T_CHECK(invoke<&C00931>(env, true, kAddr_C00931, gptr<void>(obj256), int32_t{0}, uint64_t{pos256}, uint64_t{9}) == 0u);
        GA2T_CHECK(get32(keptFrame) == 3u && get32(keptFrame + 0x1cu) == 0x3f800003u);
#else
        GA2T_CHECK(invoke<&C06720>(env, true, kAddr_C06720, gptr<void>(obj256), int32_t{0}, gptr<const void>(pos256)) == 0u);
        constexpr uint32_t shotFrame = kStack - 0x60u, positionOffset = 0x20u, keptFrame = kStack - 0x50u;
        GA2T_CHECK(get32(shotFrame) == 3u && get32(shotFrame + 0x1cu) == 0x3f800003u);
        for (unsigned i = 0; i < 4u; ++i)
            GA2T_CHECK(get32(shotFrame + positionOffset + i * 4u) == 0x40000000u + i);
        env.prepare();
        GA2T_CHECK(invoke<&C06721>(env, true, kAddr_C06721, gptr<void>(obj256), int32_t{0}, uint64_t{pos256}, uint64_t{9}) == 0u);
        GA2T_CHECK(get32(keptFrame) == 3u && get32(keptFrame + 0x1cu) == 0x3f800003u);
#endif
        // Set flag blocks the checked shot; the unchecked kept variant still reaches its factory.
        put32(vec256 + 0x200u, 8u);
#if GA2_FAMILY_IS(B) || GA2_FAMILY_IS(C)
        GA2T_CHECK(invoke<&C00930>(env, true, kAddr_C00930, gptr<void>(obj256), int32_t{0}, gptr<const void>(pos256)) == 0u);
        GA2T_CHECK(invoke<&C00931>(env, true, kAddr_C00931, gptr<void>(obj256), int32_t{0}, uint64_t{pos256}, uint64_t{9}) == 0u);
#else
        GA2T_CHECK(invoke<&C06720>(env, true, kAddr_C06720, gptr<void>(obj256), int32_t{0}, gptr<const void>(pos256)) == 0u);
        GA2T_CHECK(invoke<&C06721>(env, true, kAddr_C06721, gptr<void>(obj256), int32_t{0}, uint64_t{pos256}, uint64_t{9}) == 0u);
#endif
        GA2T_CHECK(env.preserved());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW256Sound);

    int runW256Terminate()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return counters().failures - before;
        GA2T_CHECK(env.scope.runtime.registerFunction(handler256, &terminate256));
        put32(kData_Ptr_TerminateHandler_t184, handler256);
        handlerCalls256 = 0u;
        bool left = false;
        env.prepare();
        try
        {
            invoke<&CConfigWinBase_vfn_3>(env, true, kAddr_CConfigWinBase_vfn_3, gptr<void>(obj256));
        }
        catch (const Left256 &) { left = true; }
        ::ga2::g_env.ctx = &env.ctx;
        GA2T_CHECK(left && handlerCalls256 == 1u && get32(kData_Ptr_TerminateHandler_t184) == handler256);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW256Terminate);
}
GA2_END_DISC_NS

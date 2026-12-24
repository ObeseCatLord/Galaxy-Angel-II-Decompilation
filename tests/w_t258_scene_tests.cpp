// Scene selection and configuration drawing: synthetic objects and independent expected stores.
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_n1.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace scene258
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t kObject = 0x00710000u;

        template <auto Fn>
        void selection(uint32_t entry)
        {
            for (const bool guest : {false, true})
                for (const uint64_t value : {0x0000000000000005ull, 0xffffffff80000001ull, 0x0000000080000001ull})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        continue;
                    std::memset(mem(kObject), 0, 0x200u); // the switch sees an inactive scene
                    put32(kObject + 0x14u, 0x12345678u);
                    put32(kObject + 0x1cu, 0x80000001u);
                    env.prepare();
                    (void)invoke<Fn>(env, guest, entry, gptr<void>(kObject), value);
                    const bool same = value == 0xffffffff80000001ull;
                    GA2T_CHECK(get32(kObject + 0x1cu) == static_cast<uint32_t>(value));
                    GA2T_CHECK(get32(kObject + 0x14u) == (same ? 0x12345678u : 0u));
                    GA2T_CHECK(env.preserved());
                }
        }

        int run()
        {
            const int before = counters().failures;
            selection<&CConfigWin0_vfn_3>(kAddr_CConfigWin0_vfn_3);
            selection<&CConfigWin2_vfn_3>(kAddr_CConfigWin2_vfn_3);
#if !GA2_FAMILY_IS(A)
            selection<&CConfigWin3_vfn_3>(kAddr_CConfigWin3_vfn_3);
#endif
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                put32(kData_Ptr_Array_2bceac, 0u);
                env.prepare();
                (void)invoke<&CScene_Config_vfn_3>(env, guest, kAddr_CScene_Config_vfn_3);
                GA2T_CHECK(get32(kData_Ptr_Array_2bceac) == 0u && env.preserved());
            }
            for (const bool guest : {false, true})
                for (const bool withNode : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        continue;
                    constexpr uint32_t head = kObject + 0x100u, node = kObject + 0x200u, packet = 0x00740000u;
                    put32(kData_Ptr_Array_2bceac, kObject);
                    put32(kObject, head);
                    put32(head, withNode ? node : head);
                    put32(node, head);
                    put32(node + 8u, 0xffffffffu); // an unhandled record kind
                    put32(node + 0x10u, 0x60000000u);
                    put32(kData_PacketState_t171 + 8u, packet);
                    put32(kData_PacketState_t171 + 0xcu, packet);
                    constexpr uint32_t z = kData_AxlBss - 0x2d00u;
                    put32(z, 0u);
                    put32(z + 4u, 1u);
                    put32(z + 8u, 2u);
                    env.prepare();
                    (void)invoke<&CScene_Config_vfn_3>(env, guest, kAddr_CScene_Config_vfn_3);
                    GA2T_CHECK(get32(kData_PacketState_t171 + 0xcu) == packet + 0x60u);
                    GA2T_CHECK(get32(z) == 0u && get32(z + 4u) == 1u && get32(z + 8u) == 2u);
                    GA2T_CHECK(env.preserved());
                }
            return counters().failures - before;
        }
    }
    int runW258Scene() { return scene258::run(); }
    GA2T_REGISTER(runW258Scene);
}
GA2_END_DISC_NS

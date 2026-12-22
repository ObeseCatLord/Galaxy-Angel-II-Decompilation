// The sound server's start-up (t203).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // Binds `client` to the server `sid` until the server is there. A refused bind prints and hangs for good (a loop of
    // seven instructions); between tries 10000 rounds of an empty loop of seven.
    void bindServer203(uint32_t client, uint32_t sid, uint32_t line)
    {
        for (;;)
        {
            if (sceSifBindRpc(gptr<void>(client), sid, 0u) < 0)
            {
                (void)Libc_printf(gptr<const char>(kData_Str_ScreamBindError_t203), kData_Str_ScreamSourceFile_t203, line,
                                  0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                for (;;)
                    ::ga2::abi::spin(7u);
            }
            for (uint32_t turns = 0; turns < 10000u; ++turns)
                ::ga2::abi::spin(7u);
            if (load<uint32_t>(client + 0x24u) != 0u)
                return;
            ::ga2::abi::spin();
        }
    }
}

// orig zettai 0x0025ab78, mugen-1 0x00274778, mugen-2 0x0025c628, eigou-1 0x002814f8, eigou-2 0x002757e8; cluster C05374
// Sets up the sound server's client side: the pointers to the two send, receive and record buffers, binds the two RPC
// clients (servers 0x123456 and 0x123457), clears the state words and sends command 0 with the address of the
// initialisation block and `flags` (bit 1: quiet). Frame 0xb0: the command's two words +0, ra +0x10, fp and s7..s0 as
// whole registers +0x20..+0xa0.
void Sce_ScreamInit_C05374(uint32_t flags)
{
    ::ga2::GuestFrame frame(0xb0u);
    const auto saveQuad = [&frame](uint32_t off, unsigned number) {
        ::ga2::store128(frame.addr() + off, ::ga2::g_env.ctx->r[number]);
    };
    saveQuad(0x20u, 30u);
    saveQuad(0x50u, 21u);
    for (unsigned i = 0; i < 5u; ++i)
        saveQuad(0xa0u - 0x10u * i, 16u + i);
    saveQuad(0x40u, 22u);
    saveQuad(0x30u, 23u);
    w114::save(frame, 0x10u, w114::kRa);

    store<uint32_t>(kData_Ptr_QueueSend_t186, kData_Buf_ScreamAreaA_t203);
    store<uint32_t>(kData_Ptr_QueueSend_t186 + 4u, kData_Buf_ScreamAreaB_t203);
    store<uint32_t>(kData_Ptr_QueueReceive_t186, kData_Buf_ScreamAreaC_t203);
    store<uint32_t>(kData_Ptr_QueueReceive_t186 + 4u, kData_Buf_ScreamAreaD_t203);
    store<uint32_t>(kData_Ptr_ScreamRecords_t190, kData_Buf_ScreamAreaE_t203);
    store<uint32_t>(kData_Ptr_ScreamRecords_t190 + 4u, kData_Buf_ScreamAreaF_t203);
    store<uint32_t>(kData_Word_QueueQuiet_t186, (flags & 2u) != 0u ? 1u : 0u);
    (void)sceSifInitRpc_C05861();

    bindServer203(kData_Sif_ClientScreamA_t203, 0x123456u, 0xd8u);
    store<uint32_t>(kData_Word_ScreamFlagsA_t203, 0u);
    store<uint64_t>(kData_Word_ScreamFlagsA_t203 + 8u, 0u);
    store<uint32_t>(kData_Word_ScreamLoadPending_t190, 0u);
    store<uint32_t>(kData_Word_ScreamFlagsB_t203, 0u);
    bindServer203(kData_Sif_ClientScreamB_t203, 0x123457u, 0xedu);

    const uint32_t block = kData_Buf_ScreamInit_t203;
    store<uint32_t>(kData_Buf_ScreamAreaA_t203, 0u);
    store<uint32_t>(frame.addr() + 4u, flags);
    store<uint32_t>(block, 0u);
    store<uint32_t>(kData_Buf_ScreamAreaB_t203, 0u);
    store<uint32_t>(kData_Word_QueueFree_t186 + 4u, 0xffcu);
    store<uint32_t>(frame.addr(), block);
    store<uint32_t>(block + 0x10u, 0u);
    store<uint32_t>(kData_Word_QueueFree_t186, 0xffcu);
    (void)Sce_ScreamSendAndWait_C05448(0u, 8, gptr<const void>(frame.addr()));
}
GA2_END_DISC_NS

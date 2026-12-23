// t187: initialisation of the SIF RPC service.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t187.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The RPC command handlers of the SDK (request end, bind, call, rdata).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kRpcHandlers187[]{0x272da8u, 0x273180u, 0x2733a0u, 0x272eb8u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kRpcHandlers187[]{0x28e9a8u, 0x28ed80u, 0x28efa0u, 0x28eab8u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kRpcHandlers187[]{0x274868u, 0x274c40u, 0x274e60u, 0x274978u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRpcHandlers187[]{0x29b728u, 0x29bb00u, 0x29bd20u, 0x29b838u};
#else
    constexpr uint32_t kRpcHandlers187[]{0x28fa28u, 0x28fe00u, 0x290020u, 0x28fb38u};
#endif
    constexpr uint64_t kSysReg187 = 0xffffffff80000002ull;
}

// orig zettai 0x00272aa8, mugen-1 0x0028e6a8, mugen-2 0x00274568, eigou-1 0x0029b428, eigou-2 0x0028f728; cluster C05861
// Once: initialises the command layer, fills the RPC data block and registers the four command handlers. Then waits for
// the IOP side: unless its register is already set, sends the init command and waits for the answer flag. Frame 0x40.
int32_t sceSifInitRpc_C05861()
{
    // the port serves this SDK entry itself: a direct call from another native must not go around that
    if (::ga2::native::replaced(kAddr_sceSifInitRpc_C05861))
        return ::ga2::abi::callout<int32_t>(kAddr_sceSifInitRpc_C05861);
    {
        ::ga2::GuestFrame frame(0x40u);
        (void)DIntr();
        if (at<uint32_t>(kData_Word_SifRpcInitialized_t187) == 0u)
        {
            at<uint32_t>(kData_Word_SifRpcInitialized_t187) = 1u;
            (void)EIntr();
            (void)sceSifInitCmd();
            (void)DIntr();
            const uint32_t state = kData_Obj_SifRpcData_t187;
            const uint32_t packets = kData_Obj_SifRpcPacketData_t187;
            at<uint32_t>(state + 0x20u) = 0x20u;
            at<uint32_t>(state) = 1u;
            at<uint32_t>(state + 0x14u) = kData_Obj_SifRpcClientData_t187 | 0x20000000u;
            at<uint32_t>(state + 0x4u) = packets | 0x20000000u;
            at<uint32_t>(state + 0x1cu) = kData_Obj_SifRpcReplyData_t187 | 0x20000000u;
            at<uint32_t>(state + 0x8u) = 0x20u;
            at<uint32_t>(state + 0xcu) = 0u;
            at<uint32_t>(state + 0x10u) = 0u;
            at<uint32_t>(state + 0x18u) = 0x20u;
            at<uint32_t>(state + 0x24u) = 0u;
            sceSifAddCmdHandler(static_cast<int32_t>(0x80000008u), kRpcHandlers187[0], state);
            sceSifAddCmdHandler(static_cast<int32_t>(0x80000009u), kRpcHandlers187[1], state);
            sceSifAddCmdHandler(static_cast<int32_t>(0x8000000au), kRpcHandlers187[2], state);
            sceSifAddCmdHandler(static_cast<int32_t>(0x8000000cu), kRpcHandlers187[3], state);
            (void)EIntr();
            const int32_t ready = sceSifGetReg(kSysReg187);
            if (ready != 0)
                return ready;
            at<uint32_t>(packets + 0x4cu) = 1u;
            (void)sceSifSendCmd(kSysReg187, gptr<void>(packets + 0x40u), 0x10u, gptr<void>(0u), gptr<void>(0u), 0);
            while (Game_LoadIndexedWord_C05851(0) == 0)
                ::ga2::abi::spin();
            return sceSifSetReg(kSysReg187, 1u);
        }
    }
    return EIntr();
}
GA2_END_DISC_NS

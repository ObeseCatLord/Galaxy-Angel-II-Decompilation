// sceSdRemote (t185). Name from the SDK symbol database.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t185.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <optional>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint64_t sxR185(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint32_t lwR185(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void swR185(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }
    uint64_t regR185(unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r])); }

    // While an end function is given the call runs with the end function's gp (the client remembers the caller's gp).
    struct EndGp185
    {
        std::optional<::ga2::GpScope> scope;
        explicit EndGp185(uint32_t endFunction)
        {
            if (endFunction != 0u)
                scope.emplace(lwR185(kData_Word_SdRemoteEndGp_t185));
        }
    };
}

// orig zettai 0x24d8e8, mugen-1 0x2674e8, mugen-2 0x24f398, eigou-1 0x274260, eigou-2 0x268558; cluster C05234
// sceSdRemote(block, command, ...): the sound driver call over SIF RPC. block 0 = no wait (mode 1) with the end function
// of 0x8160 registrations. Commands 0x8160 / 0x8170 first register a handler (argument and gp) and return the old one;
// 0x8130 / 0x81a0 / 0x81b0, 0x8140, 0x81c0 / 0x81d0, 0x9000..0x90f0 and the rest choose what is sent and received.
// Frame 0x100: the RPC's ninth argument at +0, the result word at +0x10, s0..s4 +0x20..+0x60, ra +0x70, a1..t3 +0xc8.
int32_t sceSdRemote(uint64_t block, uint64_t command, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5,
                    uint64_t arg6, uint64_t arg7)
{
    ::ga2::GuestFrame frame(0x100u);
    const uint32_t sp = frame.addr();
    const uint32_t buf = kData_Buf_SdRemote_t185;
    const uint32_t client = kData_Obj_SdRemoteClient_t185;
    const uint64_t spilled[7]{command, arg2, arg3, arg4, arg5, arg6, arg7};
    ::ga2::store<uint64_t>(sp + 0x20u, regR185(16u));
    ::ga2::store<uint64_t>(sp + 0x50u, regR185(19u));
    ::ga2::store<uint64_t>(sp + 0x40u, regR185(18u));
    ::ga2::store<uint64_t>(sp + 0x70u, regR185(31u));
    ::ga2::store<uint64_t>(sp + 0x60u, regR185(20u));
    for (uint32_t i = 0; i < 7u; ++i)
        ::ga2::store<uint64_t>(sp + 0xc8u + 8u * i, spilled[i]);
    swR185(buf, buf);
    ::ga2::store<uint64_t>(sp + 0x30u, regR185(17u));
    const uint32_t cmd = lwR185(sp + 0xc8u);
    for (uint32_t i = 0; i < 6u; ++i)
        swR185(buf + 4u + 4u * i, lwR185(sp + 0xd0u + 8u * i));

    uint32_t mode = 0u, endFunction = 0u;
    if (block == 0u)
    {
        mode = 1u;
        endFunction = lwR185(kData_Word_SdRemoteEndFunc_t185);
    }
    uint32_t previous = 0u;
    if (cmd == 0x8160u)
    {
        const bool second = lwR185(buf + 4u) != 0u;
        const uint32_t argument = lwR185(buf + 0xcu);
        const uint32_t handler = lwR185(buf + 8u);
        const uint32_t slot = second ? kData_Word_SdRemoteHandlerB_t185 : kData_Word_SdRemoteHandlerA_t185;
        previous = lwR185(slot);
        swR185(slot, handler);
        swR185(second ? kData_Word_SdRemoteArgB_t185 : kData_Word_SdRemoteArgA_t185, argument);
        swR185(second ? kData_Word_SdRemoteGpB_t185 : kData_Word_SdRemoteGpA_t185, static_cast<uint32_t>(regR185(28u)));
    }
    else if (cmd == 0x8170u)
    {
        const uint32_t argument = lwR185(buf + 8u);
        const uint32_t handler = lwR185(buf + 4u);
        previous = lwR185(kData_Word_SdRemoteHandlerC_t185);
        swR185(kData_Word_SdRemoteHandlerC_t185, handler);
        swR185(kData_Word_SdRemoteArgC_t185, argument);
        swR185(kData_Word_SdRemoteGpC_t185, static_cast<uint32_t>(regR185(28u)));
    }
    swR185(sp + 0x10u, 0u);

    const gptr<void> rpc(client);
    const uint64_t end = sxR185(endFunction);
    // Most paths end by reading the buffer's first word back into the result.
    const auto finish = [&] { swR185(sp + 0x10u, lwR185(buf)); };
    if (cmd == 0x8130u || cmd == 0x81a0u || cmd == 0x81b0u)
    {
        {
            const EndGp185 gp(endFunction);
            const uint32_t first = lwR185(buf);
            const uint32_t function = cmd | lwR185(buf + 4u);
            const uint64_t send = sxR185(lwR185(buf + 8u));
            swR185(sp, first);
            (void)sceSifCallRpc(rpc, function, mode, send, 0x40, sxR185(buf), 0x40, end, first);
        }
        finish();
    }
    else if (cmd == 0x8140u)
    {
        const EndGp185 gp(endFunction);
        const uint32_t receive = lwR185(buf + 8u);
        const uint32_t function = lwR185(buf + 4u) | 0x8140u;
        swR185(sp, receive);
        (void)sceSifCallRpc(rpc, function, mode, sxR185(buf), 0x40, sxR185(receive), 0x40, end, receive);
    }
    else if (cmd == 0x81c0u || cmd == 0x81d0u)
    {
        const uint32_t out = lwR185(buf + 4u);
        const uint16_t half = ::ga2::load<uint16_t>(buf + 8u);
        ::ga2::store<uint16_t>(out + 2u, half);
        if (cmd == 0x81d0u)
            swR185(out + 4u, lwR185(buf + 0x14u));
        uint32_t receive = lwR185(buf + 0xcu);
        uint32_t receiveSize = lwR185(buf + 0x10u);
        if (receive == 0u)
        {
            receive = sp + 0x10u;
            receiveSize = 4u;
        }
        {
            const EndGp185 gp(endFunction);
            const uint32_t count = lwR185(buf + 8u);
            const uint32_t send = lwR185(buf + 4u);
            swR185(sp, buf);
            (void)sceSifCallRpc(rpc, cmd, mode, sxR185(send), static_cast<int64_t>(static_cast<int32_t>((count + 1u) << 3u)),
                                sxR185(receive), static_cast<int64_t>(static_cast<int32_t>(receiveSize)), end, buf);
        }
        const uint32_t result = lwR185(buf + 0xcu);
        if (result != 0u)
            swR185(sp + 0x10u, lwR185(result));
    }
    else if (cmd + 0xffff7000u < 0xf1u)
    {
        {
            const EndGp185 gp(endFunction);
            const uint32_t send = lwR185(buf + 4u);
            const uint32_t size = lwR185(buf + 8u);
            swR185(sp, buf);
            (void)sceSifCallRpc(rpc, cmd, mode, sxR185(send), static_cast<int64_t>(static_cast<int32_t>(size)), sxR185(buf),
                                0x10, end, buf);
        }
        finish();
    }
    else
    {
        {
            const EndGp185 gp(endFunction);
            swR185(sp, buf);
            (void)sceSifCallRpc(rpc, cmd, mode, sxR185(buf), 0x40, sxR185(buf), 0x10, end, buf);
        }
        finish();
    }

    if (cmd == 0x8160u || cmd == 0x8170u)
        swR185(sp + 0x10u, previous);
    return static_cast<int32_t>(lwR185(sp + 0x10u));
}
GA2_END_DISC_NS

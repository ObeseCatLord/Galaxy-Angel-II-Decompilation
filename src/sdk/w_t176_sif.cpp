// Wave t176, sdk: libsif's command start and stop and the RPC request execution. Names are SDK symbol database matches.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t176.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t reg176(unsigned number) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])); }
    uint64_t sext176(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    void save176(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<uint64_t>(frame.addr() + offset, reg176(number));
    }

    // jal _sceRpcGetFPacket / _sceRpcGetFPacket2: these two natives read a0 and ra from the context, so both are set as
    // the original's call has them; pc and ra are put back.
    uint32_t getPacket176(uint32_t flags)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t pool = kData_Obj_SifRpcPacketPool_t176;
        const bool indexed = (flags & 4u) != 0u;
        const uint32_t savedPc = ctx->pc;
        const uint64_t savedRa = reg176(31u);
        ::ga2::abi::setScalarReg(ctx->r[4], sext176(pool));
        ::ga2::abi::setScalarReg(ctx->r[31], sext176(kAddr_sceSifExecRequest + (indexed ? 0x8cu : 0xa0u)));
        const uint32_t packet = static_cast<uint32_t>(
            indexed ? Sce_RpcGetFPacket2(sext176(pool), static_cast<int64_t>(flags >> 16)) : Sce_RpcGetFPacket(sext176(pool)));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = savedPc;
        ::ga2::abi::setScalarReg(ctx->r[31], savedRa);
        return packet;
    }
}

// orig zettai 0x2725c8, mugen-1 0x28e1c8, mugen-2 0x274088, eigou-1 0x29af48, eigou-2 0x28f248; cluster C05853
// sceSifExitCmd (SDK symbol match): disables DMA channel 5, removes its handler and clears the initialised flag.
int32_t sceSifExitCmd()
{
    ::ga2::GuestFrame frame(0x10u);
    (void)DisableDmac(5u);
    const int32_t result = RemoveDmacHandler(5u, sext176(load<uint32_t>(kData_Word_SifCmdDmacHandlerId_t176)));
    store<uint32_t>(kData_Word_SifCmdInitialised_t176, 0u);
    return result;
}

// orig zettai 0x272348, mugen-1 0x28df48, mugen-2 0x273e08, eigou-1 0x29acc8, eigou-2 0x28efc8; cluster C05852
// sceSifInitCmd (SDK symbol match): with the flag already set only EIntr (its result). Else builds the state block (+0 and +4
// the uncached packet buffers, +8 the IOP's buffer, +0xc/+0x10 the system handlers and their count, +0x14/+0x18 the user
// handlers, +0x1c the registers), installs the two system handlers and the SIF DMA handler, and exchanges buffer addresses
// with the IOP: directly when SIF register 0x80000000 holds them, else after waiting for bit 0x20000 of register 4. v0 is the
// last sceSifSendCmd's.
int32_t sceSifInitCmd()
{
    (void)DIntr();
    if (load<uint32_t>(kData_Word_SifCmdInitialised_t176) != 0u)
        return EIntr();

    ::ga2::GuestFrame frame(0x60u);
    const uint32_t state = kData_Obj_SifCmdState_t176;
    const uint32_t handlers = kData_Obj_SifCmdSystemHandlers_t176;
    const uint32_t registers = kData_Obj_SifCmdUserRegisters_t176;
    const uint32_t init = kData_Obj_SifCmdInitPacket_t176;
    const uint32_t receive = kData_Obj_SifCmdReceivePacket_t176;
    store<uint32_t>(kData_Word_SifCmdInitialised_t176, 1u);
    store<uint32_t>(state, receive | 0x20000000u);
    store<uint32_t>(state + 0x1cu, registers);
    store<uint32_t>(state + 0x4u, kData_Obj_SifCmdSendBuffer_t176 | 0x20000000u);
    store<uint32_t>(state + 0x10u, 0x20u);
    store<uint32_t>(state + 0x8u, 0u);
    store<uint32_t>(state + 0xcu, handlers);
    store<uint32_t>(state + 0x14u, 0u);
    store<uint32_t>(state + 0x18u, 0u);
    for (uint32_t entry = handlers; entry < handlers + 0x180u; entry += 0xcu)
    {
        store<uint32_t>(entry, 0u);
        store<uint32_t>(entry + 4u, 0u);
    }
    for (int32_t i = 31; i >= 0; --i)
        store<uint32_t>(registers + static_cast<uint32_t>(i) * 4u, 0u);
    // the two system handlers are the leaves of C05850
    store<uint32_t>(handlers, kAddr_Common_C05850 + 0x20u);
    store<uint32_t>(handlers + 0xcu, kAddr_Common_C05850);
    store<uint32_t>(handlers + 0x10u, state);
    store<uint32_t>(handlers + 0x4u, state);
    (void)EIntr();
    (void)FlushCache(0u);
    if ((load<uint32_t>(0x1000e010u) & 0x20u) != 0u)
        store<uint32_t>(0x1000e010u, 0x20u);
    if ((load<uint32_t>(0x1000c000u) & 0x100u) == 0u)
        (void)sceSifSetDChain();
    // the SIF DMA handler (_sceSifCmdIntrHdlr, C05859) lies 0x80 behind sceSifSendCmd on every disc
    const int32_t id = AddDmacHandler(5u, kAddr_sceSifSendCmd + 0x80u, 0u);
    store<uint32_t>(kData_Word_SifCmdDmacHandlerId_t176, static_cast<uint32_t>(id));
    (void)EnableDmac(5u);
    const int32_t iopBuffer = sceSifGetReg(0xffffffff80000000ull);
    store<uint32_t>(state + 0x8u, static_cast<uint32_t>(iopBuffer));
    if (iopBuffer != 0)
    {
        store<uint32_t>(init + 0x10u, receive);
        return sceSifSendCmd(0xffffffff80000000ull, gptr<void>(init), 0x14u, gptr<void>(0u), gptr<void>(0u), 0);
    }
    while ((sceSifGetReg(4u) & 0x20000) == 0)
        ::ga2::abi::spin(8u);
    const int32_t address = sceSifGetReg(2u);
    store<uint32_t>(state + 0x8u, static_cast<uint32_t>(address));
    (void)sceSifSetReg(0xffffffff80000000ull, static_cast<uint64_t>(static_cast<int64_t>(address)));
    (void)sceSifSetReg(0xffffffff80000001ull, sext176(state));
    store<uint32_t>(init + 0x10u, receive);
    store<uint32_t>(init + 0xcu, 0u);
    return sceSifSendCmd(0xffffffff80000002ull, gptr<void>(init), 0x14u, gptr<void>(0u), gptr<void>(0u), 0);
}

// orig zettai 0x273958, mugen-1 0x28f558, mugen-2 0x275418, eigou-1 0x29c2d8, eigou-2 0x2905d8; cluster C05882
// sceSifExecRequest(request) (SDK symbol match): calls the server function (+4) with (+0x24, +8, +0xc), writes back the
// caches of the received (+8, +0xc bytes) and returned (+0x2c bytes when the result is non-zero) data, takes a reply
// packet (the indexed pool when flag bit 2 of +0x34, index +0x34 >> 16) and sends the result back: by sceSifSendCmd
// (mode +0x30 non-zero) or by two DMA descriptors on the stack, retried until the kernel takes them. v0 is the accepted
// call's.
int32_t sceSifExecRequest(::ga2::gptr<void> request)
{
    ::ga2::GuestFrame frame(0x80u);
    save176(frame, 0x60u, 20u);
    save176(frame, 0x40u, 18u);
    save176(frame, 0x30u, 17u);
    save176(frame, 0x70u, 31u);
    save176(frame, 0x50u, 19u);
    save176(frame, 0x20u, 16u);
    const uint32_t sp = frame.addr();

    const uint32_t function = field<uint32_t>(request, 0x4u);
    const uint64_t result = ::ga2::call<uint64_t(int32_t, int32_t, int32_t)>(
        function, field<int32_t>(request, 0x24u), field<int32_t>(request, 0x8u), field<int32_t>(request, 0xcu));
    const uint32_t reply = static_cast<uint32_t>(result);
    int32_t replyBytes = 0;
    if (result != 0u)
        replyBytes = field<int32_t>(request, 0x2cu);
    const int32_t received = field<int32_t>(request, 0xcu);
    if (received > 0)
        Sce_SifWriteBackDCache(gptr<void>(field<uint32_t>(request, 0x8u)), received);
    if (replyBytes > 0)
        Sce_SifWriteBackDCache(gptr<void>(reply), replyBytes);

    (void)DIntr();
    const uint32_t packet = getPacket176(field<uint32_t>(request, 0x34u));
    (void)EIntr();
    const uint32_t clientPacket = field<uint32_t>(request, 0x1cu);
    store<uint32_t>(packet + 0x20u, 0x8000000au);
    store<uint32_t>(packet + 0x1cu, clientPacket);

    if (field<uint32_t>(request, 0x30u) != 0u)
    {
        // +0x18 is left as it is here: the listing clears it in a beql delay slot, taken only when +0x30 is 0
        for (;;)
        {
            const int32_t sent = sceSifSendCmd(0xffffffff80000008ull, gptr<void>(packet), 0x40u, gptr<void>(reply),
                                               gptr<void>(field<uint32_t>(request, 0x28u)), replyBytes);
            if (sent != 0)
                return sent;
            ::ga2::abi::spin(8u);
        }
    }

    store<uint32_t>(packet + 0x18u, 0u);
    uint32_t count = 0u;
    store<uint32_t>(packet + 0x10u, 0u);
    if (replyBytes > 0)
    {
        const uint32_t destination = field<uint32_t>(request, 0x28u);
        count = 1u;
        store<uint32_t>(sp, reply);
        store<uint32_t>(sp + 4u, destination);
        store<uint32_t>(sp + 8u, static_cast<uint32_t>(replyBytes));
        store<uint32_t>(sp + 0xcu, 0u);
    }
    const uint32_t entry = sp + count * 0x10u;
    const uint32_t clientBuffer = field<uint32_t>(request, 0x20u);
    store<uint32_t>(entry, packet);
    store<uint32_t>(entry + 4u, clientBuffer);
    store<uint32_t>(entry + 8u, 0x40u);
    store<uint32_t>(entry + 0xcu, 0u);
    ++count;
    for (;;)
    {
        const int32_t id = sceSifSetDma(sext176(sp), count);
        if (id != 0)
            return id;
        // the original's pause between two tries: 0xfffff turns down to -1
        for (int32_t wait = 0xfffff; wait != -1; --wait)
            ::ga2::abi::spin(8u);
    }
}
GA2_END_DISC_NS

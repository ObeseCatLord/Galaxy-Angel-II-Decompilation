// t231, sdk: library routines named by the SDK symbol database (_quantMatrixExtension, sceMcSeek, topThread,
// sceSifSetIopAddr, EndTimer) and snd_BankLoad_CB, named by the program's own message.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/data_addr_wave_t231.h"
#include "ga2/ee.h"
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

    uint64_t sx231s(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x257c38, mugen-1 0x271838, mugen-2 0x2596e8, eigou-1 0x27e5b8, eigou-2 0x2728a8; cluster C05323
// libmpeg _quantMatrixExtension: for each of the two matrices whose flag bit is set, loads the default-size matrix into the
// IPU (command 0x50000000, then 0x58000000 for the non-intra one; +0x82c is 0x50000000 both times). The two chroma flags are
// reported as errors. Returns the last bit read (0), or the result of the last report. Frame 0x20: s0 +0, ra +0x10.
uint64_t _quantMatrixExtension(gptr<void> dec)
{
    const uint64_t self = sx231s(dec.addr);
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        int32_t bit = _sceMpegNextBit(dec, 1u);
        field<int32_t>(dec, 0x850u) = bit;
        if (bit != 0)
        {
            (void)_waitIpuIdle(dec);
            store<uint32_t>(0x10002000u, 0x50000000u);
            field<uint32_t>(dec, 0x82cu) = 0x50000000u;
            field<uint32_t>(dec, 0x828u) = 1u;
            (void)_waitIpuIdle(dec);
        }
        bit = _sceMpegNextBit(dec, 1u);
        field<int32_t>(dec, 0x854u) = bit;
        if (bit != 0)
        {
            (void)_waitIpuIdle(dec);
            store<uint32_t>(0x10002000u, 0x58000000u);
            field<uint32_t>(dec, 0x82cu) = 0x50000000u;
            field<uint32_t>(dec, 0x828u) = 1u;
            (void)_waitIpuIdle(dec);
        }
        if (_sceMpegNextBit(dec, 1u) != 0)
            (void)_sceMpegError(self, kData_Str_QuantIntra_t231, 0u, 0u, 0u, 0u, 0u, 0u);
        const int32_t last = _sceMpegNextBit(dec, 1u);
        if (last == 0)
            return sx231s(static_cast<uint32_t>(last));
    }
    return _sceMpegError(self, kData_Str_QuantNonIntra_t231, 0u, 0u, 0u, 0u, 0u, 0u);
}

// orig zettai 0x259260, mugen-1 0x272e60, mugen-2 0x25ad10, eigou-1 0x27fbe0, eigou-2 0x273ed0; cluster C05348
// sceMcSeek: like the calls of w_t188_mc.cpp. -100 unbound, -200 semaphore taken, else parameters fd +0, offset +0x10, mode
// +0x14 and RPC function 4; 0 with the pending word set, or -91 after signalling the semaphore again. Frame 0x70: the ninth
// argument at +0, s0..s4 +0x10..+0x50, ra +0x60.
int32_t sceMcSeek(uint32_t fd, uint32_t offset, uint32_t mode)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x60u, w114::kRa);
    w114::save(frame, 0x50u, w114::kS4);
    const uint32_t client = kData_McClient_t188;
    if (load<uint32_t>(client + 0x24u) == 0u)
        return -100;
    const uint64_t sema = sx231s(load<uint32_t>(kData_Word_McSema_t188));
#if GA2_DISC_IS(EIGOU_2)
    const int32_t polled = PollSema_C07394(sema);
#else
    const int32_t polled = PollSema_C05772(sema);
#endif
    if (polled < 0)
        return -200;
    const uint32_t params = client + 0x80u;
    store<uint32_t>(params, fd);
    store<uint32_t>(params + 0x10u, offset);
    store<uint32_t>(params + 0x14u, mode);
    store<uint32_t>(frame.addr(), 0u);
    // the end function lies in the gap before the named one, at the same distance on every disc (as in w_t188_mc.cpp)
    const uint32_t end = kAddr_Sce_mceIntrReadFixAlign_C05349 - 0x490u;
    if (sceSifCallRpc(gptr<void>(client), 4u, 1u, sx231s(params), 0x30, sx231s(client + 0x15c0u), 4, sx231s(end), 0u) == 0)
    {
        store<uint32_t>(kData_Word_McPending_t188, 4u);
        return 0;
    }
    (void)SignalSema(sx231s(load<uint32_t>(kData_Word_McSema_t188)));
    return -91;
}

// orig zettai 0x25b218, mugen-1 0x274e18, mugen-2 0x25ccc8, eigou-1 0x281b98, eigou-2 0x275e88; cluster C05382
// snd_BankLoad_CB (SCREAM): the asynchronous sibling of snd_BankLoad. While a load is pending it returns 0, printing unless
// quiet. Else it keeps the callback and its 64-bit argument, sends value and name (RPC function 2, no wait) and returns 1.
// Frame 0x50: the ninth argument at +0, ra +0x10, s2 +0x20, s1 +0x30, s0 +0x40 (128-bit saves).
int32_t snd_BankLoad_CB(gptr<const char> name, uint32_t value, uint32_t callback, uint64_t data)
{
    ::ga2::GuestFrame frame(0x50u);
    ::ga2::store128(frame.addr() + 0x20u, ::ga2::g_env.ctx->r[18]);
    ::ga2::store128(frame.addr() + 0x40u, ::ga2::g_env.ctx->r[16]);
    ::ga2::store128(frame.addr() + 0x30u, ::ga2::g_env.ctx->r[17]);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t pending = load<uint32_t>(kData_Word_ScreamLoadPending_t225);
    store<uint32_t>(kData_Word_ScreamUnk7fe8_t225, 0u);
    if (pending != 0u)
    {
        if (load<uint32_t>(kData_Word_ScreamQuiet_t225) == 0u)
            (void)Libc_printf(gptr<const char>(kData_Str_BankLoadCbBusy_t231), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                              0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        return 0;
    }
    const uint32_t send = kData_Word_ScreamBankSend_t225, result = kData_Word_ScreamBankResult_t225;
    store<uint32_t>(kData_Word_ScreamBankCallback_t231, callback);
    store<uint32_t>(result, 0xffffffffu);
    store<uint64_t>(kData_Word_ScreamBankCallback_t231 + 8u, data);
    store<uint32_t>(send, value);
    (void)Libc_strcpy(gptr<char>(send + 4u), name);
    store<uint32_t>(kData_Word_ScreamLoadPending_t225, 1u);
    const uint32_t length = Libc_strlen(name);
    store<uint32_t>(frame.addr(), 0u);
    const int32_t size = static_cast<int32_t>(length + 5u);
    (void)sceSifCallRpc(gptr<void>(kData_Sif_ClientScreamBank_t225), 2u, 1u, sx231s(send), size, sx231s(result), 4, 0u, 0u);
    return 1;
}

// orig zettai 0x270420, mugen-1 0x28c020, mugen-2 0x271ee0, eigou-1 0x298da0, eigou-2 0x28d0a0; cluster C05821
// libkernel topThread, the dispatcher thread InitThread starts: waits on its semaphore for ever and serves one request per
// signal from a ring of 512 byte pairs (operation, argument) at queue +8, the read count at +0: 0 wakes the thread, 1 rotates
// the ready queue of the priority, 2 suspends the thread; anything else is reported. Frame 0x80: s0..s6 +0..+0x60, ra +0x70.
void topThread(gptr<void> queue)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x60u, 22u);
    w114::save(frame, 0x50u, w114::kS5);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x70u, w114::kRa);
    for (;;)
    {
        (void)WaitSema(sx231s(load<uint32_t>(kData_Word_TopThreadSema_t231)));
        const uint32_t index = load<uint32_t>(queue.addr) & 0x1ffu;
        store<uint32_t>(queue.addr, index + 1u);
        const uint32_t pair = queue.addr + 8u + (index << 1u);
        const uint32_t operation = load<uint8_t>(pair);
        if (operation == 0u)
            (void)WakeupThread(load<uint8_t>(pair + 1u));
        else if (operation == 1u)
            (void)RotateThreadReadyQueue(load<uint8_t>(pair + 1u));
        else if (operation == 2u)
            (void)SuspendThread(load<uint8_t>(pair + 1u));
        else
            (void)Libc_PrintDiagnostic_C05849(gptr<const char>(kData_Str_KernelInternal_t231), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x278968, mugen-1 0x294568, mugen-2 0x27a428, eigou-1 0x2a12e8, eigou-2 0x2955e8; cluster C05954
// sceSifSetIopAddr: writes one byte (type 0), halfword (1) or word (2) read from data to the IOP address (load file RPC
// function 2). Returns 0; 0xffff0000 without the server, 0xfffefffe for another type, 0xfffeffff when the call fails.
// type is compared as a whole register. Frame 0x50: the ninth argument at +0, s0 +0x10, s1 +0x20, s2 +0x30, ra +0x40.
int32_t sceSifSetIopAddr(uint32_t address, gptr<const void> data, uint64_t type)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x40u, w114::kRa);
    if (_lf_bind() < 0)
        return static_cast<int32_t>(0xffff0000u);
    const uint32_t request = kData_Obj_SifIopRequest_t231;
    store<uint32_t>(request, address);
    store<uint32_t>(request + 4u, static_cast<uint32_t>(type));
    if (type == 0u)
        store<uint8_t>(request + 8u, load<uint8_t>(data.addr));
    else if (type == 1u)
        store<uint16_t>(request + 8u, load<uint16_t>(data.addr));
    else if (type == 2u)
        store<uint32_t>(request + 8u, load<uint32_t>(data.addr));
    else
        return static_cast<int32_t>(0xfffefffeu);
    store<uint32_t>(frame.addr(), 0u);
    const int32_t sent = sceSifCallRpc(gptr<void>(kData_Sif_ClientLoadFile_t231), 2u, 0u, sx231s(request), 0x20,
                                       sx231s(request), 0x10, 0u, 0u);
    return sent >= 0 ? 0 : static_cast<int32_t>(0xfffeffffu);
}

// orig zettai 0x279790, mugen-1 0x295390, mugen-2 0x27b250, eigou-1 0x2a2110, eigou-2 0x296410; cluster C05994
// EndTimer: removes the timer 2 handler and, when it was the last one of the cause, stops the timer. Returns 0; 0x80008001
// before InitTimer; 0x80000010 while the word at +0x10 is set. Frame 0x40: s0 +0, s1 +0x10, s2 +0x20, ra +0x30. (The small
// routine after jr ra in the cluster's range has no caller or pointer and is not translated.)
int32_t EndTimer()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS1);
    const uint32_t state = kData_TimerState_t231;
    if (load<int32_t>(state + 8u) < 0)
        return static_cast<int32_t>(0x80008001u);
    if (load<uint32_t>(state + 0x10u) != 0u)
        return static_cast<int32_t>(0x80000010u);
    const int32_t enabled = DIntr();
    if (RemoveIntcHandler(0xbu, sx231s(load<uint32_t>(state + 8u))) == 0)
    {
        (void)DisableIntc(0xbu);
        Sce_SetTimer2Mode_C05991(0xc00u);
        Sce_SetTimer2Count_C05990(0u);
    }
    store<uint64_t>(state, 0u);
    store<uint32_t>(state + 8u, 0xffffffffu);
    if (enabled != 0)
        (void)EIntr();
    return 0;
}
GA2_END_DISC_NS

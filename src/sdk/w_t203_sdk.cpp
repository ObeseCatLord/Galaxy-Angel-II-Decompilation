// CD, IOP module and sound processor routines (t203).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx203sdk(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void printCd203(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, a3, a4, 0u, 0u, 0u);
    }
}

// orig zettai 0x002786e8, mugen-1 0x002942e8, mugen-2 0x0027a1a8, eigou-1 0x002a1068, eigou-2 0x00295368; cluster C05949
// sceSifLoadModule: loads an IOP module with arguments; the module's own result goes into a buffer of the frame and is
// dropped. Frame 0x20: buffer +0, ra +0x10.
int32_t Sce_SifLoadModule_C05949(gptr<const char> path, int64_t argLength, gptr<const void> args)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    return _sceSifLoadModule(path, argLength, args, gptr<int32_t>(frame.addr()), 0u);
}

// orig zettai 0x00247888, mugen-1 0x00261488, mugen-2 0x00249338, eigou-1 0x0026e200, eigou-2 0x002624f8; cluster C05115
// 0 while the drive check may still report: when the object's first word is 0, 0 if sceCdStatus is 1 or the error flag
// word is set. 1 otherwise. Frame 0x10: ra +0.
int32_t Game_IsCdCheckPassed_C05115(gptr<const int32_t> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if (load<int32_t>(self.addr) != 0)
        return 1;
    if (sceCdStatus() == 1)
        return 0;
    return load<uint32_t>(kData_Word_CdErrorFlag_t203) != 0u ? 0 : 1;
}

// orig zettai 0x00245e18, mugen-1 0x0025fa18, mugen-2 0x002478c8, eigou-1 0x0026c758, eigou-2 0x00260a88; cluster C05074
// Writes six SPU2 registers through sceSdRemote 0x8010 from the object's words +0x60..+0x74; the last two registers are
// the object's halfword +4 with 0xf80 and 0x1080. Returns the last call's result (it is a jump). The registers a4..t3 the
// call spills are passed as the thread holds them. Frame 0x10: s0 +0, ra +8. eigou-1's block holds a second,
// unreferenced function behind this one.
int32_t Game_ApplySpuVoiceWords_C05074(gptr<const void> self)
{
    const uint32_t object = self.addr;
    const auto set = [](uint64_t reg, uint32_t value) {
        return sceSdRemote(1u, 0x8010u, reg, sx203sdk(value), w114::reg(8u), w114::reg(9u), w114::reg(10u),
                           w114::reg(11u));
    };
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kRa);
        (void)set(0x980u, load<uint32_t>(object + 0x60u));
        (void)set(0xa80u, load<uint32_t>(object + 0x68u));
        (void)set(0x981u, load<uint32_t>(object + 0x64u));
        (void)set(0xa81u, load<uint32_t>(object + 0x6cu));
        (void)set(load<uint16_t>(object + 4u) | 0xf80u, load<uint32_t>(object + 0x70u));
    }
    return set(load<uint16_t>(object + 4u) | 0x1080u, load<uint32_t>(object + 0x74u));
}

// orig zettai 0x0024d0f8, mugen-1 0x00266cf8, mugen-2 0x0024eba8, eigou-1 0x00273a70, eigou-2 0x00267d68; cluster C05219
// sceCdMmode: asks the CD command server for the media mode `mode`. Returns the server's answer, 0 when the command
// cannot be sent. Frame 0x50: the ninth argument +0, s0 +0x10, s1 +0x20, s2 +0x30, ra +0x40.
int32_t sceCdMmode(int32_t mode)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t send = kData_Buf_CdMmodeSend_t203;
    if (_sceCd_scmd_prechk(0x22u) == 0)
        return 0;
    store<int32_t>(send, mode);
    Sce_SifWriteBackDCache(gptr<void>(send), 4);
    const uint32_t client = kData_Sif_ClientCdScmd_t203, receive = kData_Buf_CdMmodeReceive_t203;
    const uint32_t sendSize = load<uint32_t>(client + 0x2cu), receiveSize = load<uint32_t>(client + 0x30u);
    const uint32_t function = load<uint32_t>(client + 0x28u);
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(client), function, 0u, sx203sdk(send), static_cast<int32_t>(sendSize),
                      sx203sdk(receive), static_cast<int32_t>(receiveSize), 0u, 0u) < 0)
    {
        (void)SignalSema(sx203sdk(load<uint32_t>(kData_Word_CdScmdSema_t203)));
        return 0;
    }
    const uint32_t sema = load<uint32_t>(kData_Word_CdScmdSema_t203);
    const int32_t result = load<int32_t>(receive | 0x20000000u);
    (void)SignalSema(sx203sdk(sema));
    return result;
}

// orig zettai 0x0024d3b0, mugen-1 0x00266fb0, mugen-2 0x0024ee60, eigou-1 0x00273d28, eigou-2 0x00268020; cluster C05227
// sceCdStRead: reads `sectors` sectors of the stream into `buffer`. 0 (and *err untouched) when no stream is set up.
// Mode 0 reads once: the stream call's low half is the count, its high half goes to *err. Otherwise it reads until all
// sectors have come or an error comes with nothing read, waiting 600 us after an empty answer without error; *err is the
// last error seen. `sectors` is compared as the whole register. Frame 0xa0: s0..s7 +0..+0x70, fp +0x80, ra +0x90.
int32_t sceCdStRead(uint64_t sectors, uint32_t buffer, uint64_t mode, gptr<uint32_t> err)
{
    ::ga2::GuestFrame frame(0xa0u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u * i, w114::kS0 + i);
    w114::save(frame, 0x80u, 30u);
    w114::save(frame, 0x90u, w114::kRa);
    const uint32_t debug = kData_Word_CdStreamDebug_t203;
    const uint32_t count = static_cast<uint32_t>(sectors);
    if (load<int32_t>(debug) > 0)
        printCd203(kData_Str_CdStRead_t203, sectors);
    if (load<uint32_t>(kData_Word_CdStreamInit_t203) == 0u)
        return 0;
    Sce_SifWriteBackDCache(gptr<void>(buffer), static_cast<int32_t>(count << 11));
    const uint64_t streamMode = sx203sdk(kData_Word_CdStreamMode_t203);
    if (mode == 0u)
    {
        const uint32_t answer = static_cast<uint32_t>(sceCdStream(0u, count, buffer, 2u, streamMode));
        store<uint32_t>(err.addr, answer >> 16);
        return static_cast<int32_t>(answer & 0xffffu);
    }
    uint32_t done = 0u, last = 0u;
    for (;;)
    {
        const uint32_t answer =
            static_cast<uint32_t>(sceCdStream(0u, count - done, buffer + (done << 11), 2u, streamMode));
        const uint32_t got = answer & 0xffffu, error = answer >> 16;
        done += got;
        if (error != 0u)
        {
            last = error;
            if (load<int32_t>(debug) > 0)
                printCd203(kData_Str_CdStReadError_t203, sx203sdk(done), got, sectors, error);
        }
        else if (got == 0u)
            (void)DelayThread(600u);
        if (sx203sdk(done) == sectors || (error != 0u && got == 0u))
            break;
        ::ga2::abi::spin();
    }
    if (load<int32_t>(debug) > 0)
        printCd203(kData_Str_CdStReadEnd_t203);
    store<uint32_t>(err.addr, last);
    return static_cast<int32_t>(done);
}
GA2_END_DISC_NS

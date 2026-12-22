// t196: the disk type query, the motion vector decode, the MPEG set up and two SCREAM RPC helpers.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/ee.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx196(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    int32_t printBusy196(uint32_t format)
    {
        return Libc_printf(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                           0.0f);
    }

    void addCallback196(int32_t type, uint32_t function)
    {
        (void)sceMpegAddCallback(gptr<void>(kData_Obj_Mpeg_t196), type, function, 0u);
    }

    // the four callbacks: two unnamed functions (C05051, C05052) and the IPU save / restore pair
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kMpegCallback0_196 = 0x00244d10u, kMpegCallback1_196 = 0x00244d40u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kMpegCallback0_196 = 0x0025e910u, kMpegCallback1_196 = 0x0025e940u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kMpegCallback0_196 = 0x002467c0u, kMpegCallback1_196 = 0x002467f0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMpegCallback0_196 = 0x0026b628u, kMpegCallback1_196 = 0x0026b658u;
#else
    constexpr uint32_t kMpegCallback0_196 = 0x0025f980u, kMpegCallback1_196 = 0x0025f9b0u;
#endif
}

// orig zettai 0x0024cf80, mugen-1 0x00266b80, mugen-2 0x0024ea30, eigou-1 0x002738f8, eigou-2 0x00267bf0; cluster C05216
// sceCdGetDiskType2 (SDK symbol database match): S command RPC 3; the answer word, or -1 when the command may not be
// sent or the call fails. Frame 0x30, the ninth argument of the call at +0.
int32_t sceCdGetDiskType2()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS0);
    if (_sceCd_scmd_prechk(1u) == 0)
        return -1;
    const uint32_t answer = kData_Buf_CdDiskTypeReceive_t196;
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientCdDiskType_t196), 3u, 0u, 0u, 0, sx196(answer), 4, 0u, 0u) < 0)
    {
        (void)SignalSema(sx196(load<uint32_t>(kData_Word_CdScmdSema_t190)));
        return -1;
    }
    const uint32_t sema = load<uint32_t>(kData_Word_CdScmdSema_t190);
    const uint32_t value = load<uint32_t>(answer | 0x20000000u);
    (void)SignalSema(sx196(sema));
    return static_cast<int32_t>(value);
}

// orig zettai 0x0025cc68, mugen-1 0x00276868, mugen-2 0x0025e718, eigou-1 0x002835e8, eigou-2 0x002778d8; cluster C05450
// Counts one more command in the current send queue (word 0 of its buffer), then polls the SCREAM callbacks. Frame 0x10.
int32_t Sce_ScreamCommitCommand_C05450()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t buffer =
        load<uint32_t>(kData_Ptr_QueueSend_t186 + (load<uint32_t>(kData_Word_QueueIndex_t186) << 2u));
    store<uint32_t>(buffer, load<uint32_t>(buffer) + 1u);
    return Sce_ScreamPollCallbacks_C05375();
}

// orig zettai 0x0025b6c0, mugen-1 0x002752c0, mugen-2 0x0025d170, eigou-1 0x00282040, eigou-2 0x00276330; cluster C05386
// Starts a SCREAM load by RPC 0x3b (no wait): refused while one is pending (with a message unless quiet). Records the
// callback and its 64-bit data, marks the result -1, waits for the client to be idle (serving callbacks) and sends
// `value`. Frame 0x60.
int32_t Sce_ScreamStartLoad_C05386(uint32_t value, uint32_t callback, uint64_t data)
{
    ::ga2::GuestFrame frame(0x60u);
    ::ga2::store128(frame.addr() + 0x50u, ::ga2::g_env.ctx->r[16]);
    ::ga2::store128(frame.addr() + 0x40u, ::ga2::g_env.ctx->r[17]);
    ::ga2::store128(frame.addr() + 0x30u, ::ga2::g_env.ctx->r[18]);
    ::ga2::store128(frame.addr() + 0x20u, ::ga2::g_env.ctx->r[19]);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t pending = load<uint32_t>(kData_Word_ScreamLoadPending_t190);
    store<uint32_t>(kData_Word_ScreamUnk7fe8_t196, 0u);
    if (pending != 0u)
    {
        const uint32_t quiet = load<uint32_t>(kData_Word_QueueQuiet_t186);
        if (quiet != 0u)
            return static_cast<int32_t>(quiet);
        return printBusy196(kData_Str_ScreamLoadBusy_t196);
    }
    store<uint32_t>(kData_Ptr_ScreamLoadCallback_t190, callback);
    store<uint64_t>(kData_Ptr_ScreamLoadCallback_t190 + 8u, data);
    store<uint32_t>(kData_Word_ScreamLoadResult_t190, 0xffffffffu);
    store<uint32_t>(kData_Word_ScreamLoadSend_t196, value);
    const uint32_t client = kData_Sif_ClientScreamLoad_t196;
    while (sceSifCheckStatRpc(gptr<void>(client)) != 0)
    {
        const bool quiet = load<uint32_t>(kData_Word_QueueQuiet_t186) != 0u;
        if (!quiet)
            (void)printBusy196(kData_Str_QueueBusy_t186);
        (void)Sce_ScreamPollCallbacks_C05375();
        (void)FlushCache(0u);
        ::ga2::abi::spin(quiet ? 11u : 13u);
    }
    store<uint32_t>(kData_Word_ScreamLoadPending_t190, 1u);
    store<uint32_t>(frame.addr(), 0u);
    return sceSifCallRpc(gptr<void>(client), 0x3bu, 1u, sx196(kData_Word_ScreamLoadSend_t196), 4,
                         sx196(kData_Word_ScreamLoadResult_t190), 4, 0u, 0u);
}

// orig zettai 0x002441e8, mugen-1 0x0025dde8, mugen-2 0x00245c98, eigou-1 0x0026aaf0, eigou-2 0x0025ee58; cluster C05028
// Creates the movie decoder over its work area (size: width * height * 9 / 2 + 0x2800) and, by a jump into the second half
// of the function, adds its callbacks: all four in state 1, the first two in state 2 (the state is read again between).
// v0 is the last callback's result, else 2. Frames 0x10 and 0x20.
int32_t Sce_CreateMovieDecoder_C05028()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
        (void)sceMpegInit();
        const uint32_t height = load<uint32_t>(kData_Word_MpegHeight_t196);
        const uint32_t width = load<uint32_t>(kData_Word_MpegWidth_t196);
        const uint32_t work = load<uint32_t>(kData_Word_MpegWork_t196);
        const uint32_t pixels = width * height;
        (void)sceMpegCreate(gptr<void>(kData_Obj_Mpeg_t196), work, ((pixels * 9u) >> 1u) + 0x2800u);
    }
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        uint32_t state = load<uint32_t>(kData_Word_MpegState_t196);
        if (state == 1u)
        {
            addCallback196(0, kMpegCallback0_196);
            addCallback196(1, kMpegCallback1_196);
            addCallback196(2, kAddr_Game_SaveIpuStateIfActive_C05053);
            addCallback196(3, kAddr_Game_RestoreIpuStateIfActive_C05054);
            state = load<uint32_t>(kData_Word_MpegState_t196);
        }
        if (state != 2u)
            return 2;
        addCallback196(0, kMpegCallback0_196);
    }
    return sceMpegAddCallback(gptr<void>(kData_Obj_Mpeg_t196), 1, kMpegCallback1_196, 0u);
}

// orig zettai 0x00255280, mugen-1 0x0026ee80, mugen-2 0x00256d30, eigou-1 0x0027bc00, eigou-2 0x0026fef0; cluster C05298
// _motionVectors (SDK symbol database match): the motion vectors of direction `s`. `pmv` holds two vectors per
// direction (the second 0x10 bytes on), `fieldSelect` two words per direction (the second 8 bytes on). With one vector
// its predictor is copied to the second. Frame 0xb0, the field select pointer at +0.
void Sce_MpegMotionVectors_C05298(gptr<void> dec, gptr<int32_t> pmv, gptr<int32_t> dmvector, gptr<int32_t> fieldSelect,
                                  uint32_t s, uint64_t count, uint64_t format, uint64_t hRSize, uint32_t vRSize,
                                  uint32_t dmv, uint32_t mvscale)
{
    uint32_t tail = 0u;
    {
        ::ga2::GuestFrame frame(0xb0u);
        w114::save(frame, 0x90u, 30u);
        w114::save(frame, 0x80u, 23u);
        w114::save(frame, 0x70u, 22u);
        w114::save(frame, 0x60u, w114::kS5);
        w114::save(frame, 0x50u, w114::kS4);
        w114::save(frame, 0x40u, w114::kS3);
        w114::save(frame, 0x30u, w114::kS2);
        w114::save(frame, 0x10u, w114::kS0);
        w114::save(frame, 0xa0u, w114::kRa);
        w114::save(frame, 0x20u, w114::kS1);
        store<uint32_t>(frame.addr(), fieldSelect.addr);
        const uint32_t entry = pmv.addr + (s << 3u);
        if (count == 1u)
        {
            if (format == 0u && dmv == 0u)
            {
                const uint32_t bit = static_cast<uint32_t>(_sceMpegNextBit(dec, 1u));
                const uint32_t slot = (s << 2u) + load<uint32_t>(frame.addr());
                store<uint32_t>(slot + 8u, bit);
                store<uint32_t>(slot, bit);
            }
            Sce_MpegMotionVector_C05297(dec, gptr<int32_t>(entry), dmvector, hRSize, sx196(vRSize), sx196(dmv),
                                        sx196(mvscale), 0u);
            const uint32_t horizontal = load<uint32_t>(entry);
            const uint32_t vertical = load<uint32_t>(entry + 4u);
            store<uint32_t>(entry + 0x10u, horizontal);
            store<uint32_t>(entry + 0x14u, vertical);
            return;
        }
        const uint32_t first = static_cast<uint32_t>(_sceMpegNextBit(dec, 1u));
        const uint32_t slot = (s << 2u) + load<uint32_t>(frame.addr());
        store<uint32_t>(slot, first);
        Sce_MpegMotionVector_C05297(dec, gptr<int32_t>(entry), dmvector, hRSize, sx196(vRSize), sx196(dmv),
                                    sx196(mvscale), 0u);
        const uint32_t second = static_cast<uint32_t>(_sceMpegNextBit(dec, 1u));
        store<uint32_t>(slot + 8u, second);
        tail = entry + 0x10u;
    }
    // the tail call: the frame is gone
    Sce_MpegMotionVector_C05297(dec, gptr<int32_t>(tail), dmvector, hRSize, sx196(vRSize), sx196(dmv), sx196(mvscale),
                                0u);
}
GA2_END_DISC_NS

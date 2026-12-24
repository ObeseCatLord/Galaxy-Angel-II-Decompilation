// t230: three SDK remote calls to the IOP (names are SDK symbol database matches).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    inline uint64_t sxRpc230(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00274780, mugen-1 0x00290380, mugen-2 0x00276240, eigou-1 0x0029d100, eigou-2 0x00291400; cluster C05898
// sceFsSetIopPrio. Takes the fio semaphore, initialises the library if needed, refuses while another call runs
// (0xfffefffc) or files are open (-16), then asks the fileio server. Returns its reply word read uncached, -11 when the
// call cannot be sent. Frame 0x40: end parameter +0, no-wait +8, s0 +0x10, s1 +0x20, ra +0x30.
int32_t sceFsSetIopPrio(int32_t priority)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x20u, w114::kS1);
    (void)_sceFsWaitS();
    if (at<uint32_t>(kData_Word_FsInit_t230) == 0u)
        (void)sceFsInit();
    if (Sce_ThreeWordsAllDiff_C05895() != 0)
    {
        (void)Sce_SignalFioSema_C05892();
        return static_cast<int32_t>(0xfffefffcu);
    }
    if (use_iob_cnt() != 0)
    {
        (void)Sce_SignalFioSema_C05892();
        return -0x10;
    }
    at<uint32_t>(kData_Buf_FsPrioSend_t230) = static_cast<uint32_t>(priority);
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, 0u);
    const uint32_t reply = kData_Buf_FsPrioReply_t230;
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_Obj_FsClient_t230), 0xfdu, 0u, sxRpc230(kData_Buf_FsPrioSend_t230), 8,
                               sxRpc230(reply), 4, 0u, 0u, 0) < 0)
    {
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const int32_t answer = load<int32_t>(reply | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    return answer;
}

// orig zettai 0x002779a8, mugen-1 0x002935a8, mugen-2 0x00279468, eigou-1 0x002a0328, eigou-2 0x00294628; cluster C05932
// sceSifLoadIopHeap. Returns 0 while the gate word is negative. The send buffer is the address +0 and the path +4 (at most
// 251 bytes and a terminator at +0xff); its size is the string length plus 5 (0x100 when cut). v0: the server's reply, -1
// when the call fails. Frame 0x30: end parameter +0, s0 +0x10, ra +0x20.
int32_t sceSifLoadIopHeap(gptr<const uint8_t> path, uint32_t address)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS0);
    if (at<int32_t>(kData_Word_IopHeapReady_t230) < 0)
        return 0;
    const uint32_t buffer = kData_Buf_LoadHeapSend_t230;
    const uint32_t source = path.addr;
    const uint8_t first = load<uint8_t>(source);
    store<uint8_t>(buffer + 4u, first);
    uint32_t length = 0u;
    if (first != 0u)
    {
        for (;;)
        {
            ++length;
            if (!(length < 0xfcu))
                break;
            const uint8_t byte = load<uint8_t>(source + length);
            store<uint8_t>(buffer + length + 4u, byte);
            if (byte == 0u)
                break;
        }
    }
    if (length == 0xfcu)
    {
        store<uint8_t>(buffer + 0xffu, 0u);
        length = 0xfbu;
    }
    store<uint32_t>(buffer, address);
    store<uint8_t>(buffer + 0xffu, 0u);
    store<uint32_t>(sp, 0u);
    const uint32_t reply = kData_Buf_LoadHeapReply_t230;
    const int32_t sent = sceSifCallRpc(gptr<void>(kData_Obj_LoadHeapClient_t230), 3u, 0u, sxRpc230(buffer),
                                       static_cast<int64_t>(length + 5u), sxRpc230(reply), 4, 0u, 0u);
    const int32_t answer = load<int32_t>(reply);
    return sent < 0 ? -1 : answer;
}

// orig zettai 0x00278878, mugen-1 0x00294478, mugen-2 0x0027a338, eigou-1 0x002a11f8, eigou-2 0x002954f8; cluster C05953
// sceSifGetIopAddr. Binds the loadfile server, then asks for the `type` (0 byte, 1 halfword, 2 word) at the IOP address
// `address` and stores it at `dst`. v0: 0, 0xffff0000 when the bind fails, 0xfffefffe for a type above 2 (all 64 bits are
// compared), 0xfffeffff when the call fails. Frame 0x60: end parameter +0, s0 +0x10, s1 +0x20, s2 +0x30, s3 +0x40, ra +0x50.
int32_t sceSifGetIopAddr(uint32_t address, gptr<void> dst, uint64_t type)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x50u, w114::kRa);
    w114::save(frame, 0x20u, w114::kS1);
    if (_lf_bind() < 0)
        return static_cast<int32_t>(0xffff0000u);
    if (!(type < 3u))
        return static_cast<int32_t>(0xfffefffeu);
    const uint32_t buffer = kData_Buf_GetIopSend_t230;
    store<uint32_t>(buffer, address);
    store<uint32_t>(buffer + 4u, static_cast<uint32_t>(type));
    store<uint32_t>(sp, 0u);
    if (sceSifCallRpc(gptr<void>(kData_Obj_GetIopClient_t230), 3u, 0u, sxRpc230(buffer), 0x20, sxRpc230(buffer), 0x20, 0u,
                      0u) < 0)
        return static_cast<int32_t>(0xfffeffffu);
    if (type == 0u)
        store<uint8_t>(dst.addr, load<uint8_t>(buffer));
    else if (type == 1u)
        store<uint16_t>(dst.addr, load<uint16_t>(buffer));
    else
        store<uint32_t>(dst.addr, load<uint32_t>(buffer));
    return 0;
}
GA2_END_DISC_NS

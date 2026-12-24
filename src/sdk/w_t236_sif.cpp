// t236: libsif's two request handlers of the initialisation exchange, the RPC server threads of the SD remote callback
// and of the memory card library, and the IOP heap calls. Names are SDK symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/data_addr_wave_t236.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx236s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // jal _sceRpcGetFPacket / _sceRpcGetFPacket2: these natives read a0 and ra from the context, so both are set as the
    // original's call has them; pc and ra are put back.
    uint32_t getPacket236(uint64_t pool, bool indexed, int64_t index, uint32_t returnTo)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t savedPc = ctx->pc;
        const uint64_t savedRa = w114::reg(w114::kRa);
        ::ga2::abi::setScalarReg(ctx->r[4], pool);
        ::ga2::abi::setScalarReg(ctx->r[31], sx236s(returnTo));
        const uint32_t packet = static_cast<uint32_t>(indexed ? Sce_RpcGetFPacket2(pool, index) : Sce_RpcGetFPacket(pool));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = savedPc;
        ::ga2::abi::setScalarReg(ctx->r[31], savedRa);
        return packet;
    }

    // The word the IOP heap service answers with, or `failed` when the call does not go through; 0 while the library is
    // not bound. Frame 0x30 of the caller: ninth argument +0, s0 +0x10, ra +0x20.
    bool iopHeapBound236() { return load<int32_t>(kData_Word_IopHeapReady_t187) >= 0; }
    int32_t iopHeapCall236(const ::ga2::GuestFrame &frame, uint32_t function, uint32_t send, int64_t sendSize)
    {
        store<uint32_t>(frame.addr(), 0u);
        return sceSifCallRpc(gptr<void>(kData_Obj_IopHeapClient_t187), function, 0u, sx236s(send), sendSize,
                             sx236s(kData_Obj_IopHeapReceive_t187), 4, 0u, 0u);
    }
    // functions 5, 6 and 7 send nothing
    int32_t iopHeapQuery236(uint32_t function)
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x20u, w114::kRa);
        w114::save(frame, 0x10u, w114::kS0);
        if (!iopHeapBound236())
            return 0;
        if (iopHeapCall236(frame, function, 0u, 0) < 0)
            return -1;
        return load<int32_t>(kData_Obj_IopHeapReceive_t187);
    }
    // functions 8 and 9 send one word
    int32_t iopHeapAsk236(uint32_t function, uint32_t value)
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x20u, w114::kRa);
        w114::save(frame, 0x10u, w114::kS0);
        if (!iopHeapBound236())
            return 0;
        store<uint32_t>(kData_Obj_IopHeapSend_t187, value);
        if (iopHeapCall236(frame, function, kData_Obj_IopHeapSend_t187, 4) < 0)
            return -1;
        return load<int32_t>(kData_Obj_IopHeapReceive_t187);
    }
}

// orig zettai 0x00272eb8, mugen-1 0x0028eab8, mugen-2 0x00274978, eigou-1 0x0029b838, eigou-2 0x0028fb38; cluster C05869
// _request_rdata: the handler of a request for data. Takes a reply packet (the numbered one when flag bit 2 of the
// request is set), copies the request's words into it and sends it with the data it asks for; when that fails, tries again
// from a timer (the routine 0x40 before this one). `pool` is the handler's second argument. Frame 0x30: s0 +0, s1 +0x10,
// ra +0x20; the timer call is a tail call.
int32_t _request_rdata(gptr<void> request, uint64_t pool)
{
    uint32_t packet;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x10u, w114::kS1);
        w114::save(frame, 0x20u, w114::kRa);
        w114::save(frame, 0x00u, w114::kS0);
        const uint32_t r = request.addr;
        const uint32_t flags = load<uint32_t>(r + 0x10u);
        if ((flags & 4u) != 0u)
            packet = getPacket236(pool, true, static_cast<int64_t>(flags >> 16), kAddr__request_rdata + 0x30u);
        else
            packet = getPacket236(pool, false, 0, kAddr__request_rdata + 0x40u);
        const uint32_t v14 = load<uint32_t>(r + 0x14u);
        const uint32_t v1c = load<uint32_t>(r + 0x1cu);
        store<uint32_t>(packet + 0x14u, v14);
        store<uint32_t>(packet + 0x1cu, v1c);
        store<uint32_t>(packet + 0x20u, 0x8000000cu);
        store<uint32_t>(packet + 0x24u, load<uint32_t>(r + 0x20u));
        store<uint32_t>(packet + 0x28u, load<uint32_t>(r + 0x24u));
        store<uint32_t>(packet + 0x2cu, load<uint32_t>(r + 0x28u));
        const uint32_t length = load<uint32_t>(r + 0x28u);
        const uint32_t source = load<uint32_t>(r + 0x20u);
        const uint32_t target = load<uint32_t>(r + 0x24u);
        const int32_t sent = isceSifSendCmd(sx236s(0x80000008u), gptr<void>(packet), 0x40u, gptr<void>(source),
                                            gptr<void>(target), static_cast<int64_t>(static_cast<int32_t>(length)));
        if (sent != 0)
            return sent;
    }
    return iSetTimerAlarm(0x800u, sx236s(kAddr__request_rdata - 0x40u), packet);
}

// orig zettai 0x00273180, mugen-1 0x0028ed80, mugen-2 0x00274c40, eigou-1 0x0029bb00, eigou-2 0x0028fe00; cluster C05873
// _request_bind: the handler of a bind request. Takes a reply packet, looks the service up and returns the server's record
// and its buffer (both 0 when there is no such service); when the send fails, tries again from a timer (the routine 0x40
// before this one). `pool` is the handler's second argument. Frame 0x40: s0 +0, s1 +0x10, s2 +0x20, ra +0x30.
int32_t _request_bind(gptr<void> request, uint64_t pool)
{
    uint32_t packet;
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x10u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x20u, w114::kS2);
        w114::save(frame, 0x30u, w114::kRa);
        const uint32_t r = request.addr;
        packet = getPacket236(pool, false, 0, kAddr__request_bind + 0x24u);
        const uint32_t v1c = load<uint32_t>(r + 0x1cu);
        const uint32_t v14 = load<uint32_t>(r + 0x14u);
        store<uint32_t>(packet + 0x1cu, v1c);
        store<uint32_t>(packet + 0x14u, v14);
        store<uint32_t>(packet + 0x20u, 0x80000009u);
        const gptr<void> server = _search_svdata(static_cast<int64_t>(load<int32_t>(r + 0x20u)),
                                                 gptr<void>(static_cast<uint32_t>(pool)));
        if (server.addr != 0u)
        {
            store<uint32_t>(packet + 0x24u, server.addr);
            store<uint32_t>(packet + 0x28u, load<uint32_t>(server.addr + 8u));
        }
        else
        {
            store<uint32_t>(packet + 0x24u, 0u);
            store<uint32_t>(packet + 0x28u, 0u);
        }
        const int32_t sent = isceSifSendCmd(sx236s(0x80000008u), gptr<void>(packet), 0x40u, gptr<void>(0u),
                                            gptr<void>(0u), 0);
        if (sent != 0)
            return sent;
    }
    return iSetTimerAlarm(0x800u, sx236s(kAddr__request_bind - 0x40u), packet);
}

// orig zettai 0x0024dea8, mugen-1 0x00267aa8, mugen-2 0x0024f958, eigou-1 0x00274820, eigou-2 0x00268b18; cluster C05237
// _sdrCBThread: the thread that serves service 0x80000704 (the SD remote callback) with _sdrCB. Frame 0x20: s0 +0,
// ra +0x10; the server loop is a tail call.
void _sdrCBThread()
{
    const uint32_t queue = kData_Obj_SdCallbackQueue_t226;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        (void)sceSifInitRpc_C05861();
        const int32_t thread = GetThreadId();
        (void)sceSifSetRpcQueue(gptr<void>(queue), static_cast<uint32_t>(thread));
        (void)sceSifRegisterRpc(gptr<void>(kData_Obj_SdCallbackServer_t226), 0x80000704u, kAddr__sdrCB,
                                kData_Buf_SdCallbackRecv_t236, 0u, 0u, gptr<void>(queue));
    }
    sceSifRpcLoop(gptr<void>(queue));
}

// orig zettai 0x0025a468, mugen-1 0x00274068, mugen-2 0x0025bf18, eigou-1 0x00280de8, eigou-2 0x002750d8; cluster C05365
// regMain: the thread that serves service 0x80000400 (the memory card library's) with the routine 0x440 after this one.
// Frame 0x20: s0 +0, ra +0x10; the server loop is a tail call.
void regMain()
{
    const uint32_t queue = kData_Sif_McQueue_t225;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        const int32_t thread = GetThreadId();
        (void)sceSifSetRpcQueue(gptr<void>(queue), static_cast<uint32_t>(thread));
        (void)sceSifRegisterRpc(gptr<void>(kData_Sif_McServer_t225), 0x80000400u, kAddr_regMain + 0x440u,
                                kData_Buf_McServerRecv_t236, 0u, 0u, gptr<void>(queue));
    }
    sceSifRpcLoop(gptr<void>(queue));
}

// orig zettai 0x00277890, mugen-1 0x00293490, mugen-2 0x00279350, eigou-1 0x002a0210, eigou-2 0x00294510; cluster C05929
// sceSifAllocSysMemory: function 4 with the three words {size, type, address} (a1, a0, a2); the answer word, or 0 while
// the library is not bound or when the call fails. Frame 0x30: ninth argument +0, s0 +0x10, ra +0x20.
int32_t sceSifAllocSysMemory(uint32_t type, uint32_t size, uint32_t address)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS0);
    if (!iopHeapBound236())
        return 0;
    const uint32_t send = kData_Obj_IopHeapSend_t187;
    store<uint32_t>(send, size);
    store<uint32_t>(send + 4u, type);
    store<uint32_t>(send + 8u, address);
    const int32_t status = iopHeapCall236(frame, 4u, send, 0xc);
    const int32_t answer = load<int32_t>(kData_Obj_IopHeapReceive_t187);
    return status < 0 ? 0 : answer;
}

// orig zettai 0x00277a98, mugen-1 0x00293698, mugen-2 0x00279558, eigou-1 0x002a0418, eigou-2 0x00294718; cluster C05933
// sceSifQueryMemSize: function 5.
int32_t sceSifQueryMemSize() { return iopHeapQuery236(5u); }

// orig zettai 0x00277b08, mugen-1 0x00293708, mugen-2 0x002795c8, eigou-1 0x002a0488, eigou-2 0x00294788; cluster C05934
// sceSifQueryMaxFreeMemSize: function 6.
int32_t sceSifQueryMaxFreeMemSize() { return iopHeapQuery236(6u); }

// orig zettai 0x00277b78, mugen-1 0x00293778, mugen-2 0x00279638, eigou-1 0x002a04f8, eigou-2 0x002947f8; cluster C05935
// sceSifQueryTotalFreeMemSize: function 7.
int32_t sceSifQueryTotalFreeMemSize() { return iopHeapQuery236(7u); }

// orig zettai 0x00277be8, mugen-1 0x002937e8, mugen-2 0x002796a8, eigou-1 0x002a0568, eigou-2 0x00294868; cluster C05936
// sceSifQueryBlockTopAddress: function 8 with the address.
int32_t sceSifQueryBlockTopAddress(uint32_t address) { return iopHeapAsk236(8u, address); }

// orig zettai 0x00277c68, mugen-1 0x00293868, mugen-2 0x00279728, eigou-1 0x002a05e8, eigou-2 0x002948e8; cluster C05937
// sceSifQueryBlockSize: function 9 with the address.
int32_t sceSifQueryBlockSize(uint32_t address) { return iopHeapAsk236(9u, address); }
GA2_END_DISC_NS

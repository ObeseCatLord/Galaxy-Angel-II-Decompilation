// t195: the two module-load calls of the SDK's load-file library (names from the SDK symbol database).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx195lf(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The inline copy of 0xfc argument bytes: seven rounds of four doublewords (all loaded, then all stored), then three
    // doublewords and a word, all loaded first.
    void copyArgs195(uint32_t to, uint32_t from)
    {
        for (uint32_t round = 0; round < 7u; ++round, from += 0x20u, to += 0x20u)
        {
            uint64_t q[4];
            for (uint32_t i = 0; i < 4u; ++i)
                q[i] = load<uint64_t>(from + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                store<uint64_t>(to + 8u * i, q[i]);
        }
        uint64_t q[3];
        for (uint32_t i = 0; i < 3u; ++i)
            q[i] = load<uint64_t>(from + 8u * i);
        const uint32_t word = load<uint32_t>(from + 0x18u);
        for (uint32_t i = 0; i < 3u; ++i)
            store<uint64_t>(to + 8u * i, q[i]);
        store<uint32_t>(to + 0x18u, word);
    }

    // The request of both calls: RPC on the load-file client with the block as both buffers; v0 is the word at +0 of the
    // answer and the word at +4 goes to *result, -65537 when the call fails.
    int32_t request195(const ::ga2::GuestFrame &frame, uint32_t function, uint32_t block, gptr<int32_t> result)
    {
        store<uint32_t>(frame.addr(), 0u);
        if (sceSifCallRpc(gptr<void>(kData_Sif_ClientLf_t190), function, 0u, sx195lf(block), 0x200, sx195lf(block), 8, 0u,
                          0u) < 0)
            return -65537;
        const int32_t second = load<int32_t>(block + 4u);
        const int32_t first = load<int32_t>(block);
        store<int32_t>(result.addr, second);
        return first;
    }
}

// orig zettai 0x00277eb0, mugen-1 0x00293ab0, mugen-2 0x00279970, eigou-1 0x002a0830, eigou-2 0x00294b30; cluster C05941
// _sceSifLoadModuleBuffer (SDK symbol database match): loads the module image at IOP address `address` with `argLength`
// bytes of arguments (at most 0xfc are sent). -65536 when the client cannot be bound, -65540 when the SIF state check
// fails. Frame 0x90.
int32_t _sceSifLoadModuleBuffer(uint32_t address, int64_t argLength, gptr<const void> args, gptr<int32_t> result)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x70u, 22u);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x80u, w114::kRa);
    w114::save(frame, 0x60u, w114::kS5);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x30u, w114::kS2);
    if (_lf_bind() < 0)
        return -65536;
    if (Sce_ThreeWordsAllDiffer() != 0)
        return -65540;
    const uint32_t block = kData_Buf_LfReceive_t190;
    store<uint32_t>(block, address);
    if (args.addr == 0u)
        store<uint32_t>(block + 4u, 0u);
    else if (argLength >= 0xfd)
    {
        copyArgs195(block + 0x104u, args.addr);
        store<uint32_t>(block + 4u, 0xfcu);
    }
    else
    {
        (void)Libc_memcpy(gptr<void>(block + 0x104u), args, static_cast<uint32_t>(argLength));
        store<uint32_t>(block + 4u, static_cast<uint32_t>(argLength));
    }
    return request195(frame, 6u, block, result);
}

// orig zettai 0x002784c0, mugen-1 0x002940c0, mugen-2 0x00279f80, eigou-1 0x002a0e40, eigou-2 0x00295140; cluster C05948
// _sceSifLoadModule (SDK symbol database match): loads the module file `path` (at most 0xfc characters are sent) with the
// arguments, using the server function `function`. Same early returns and answer as the buffer form. Frame 0x80.
int32_t _sceSifLoadModule(gptr<const char> path, int64_t argLength, gptr<const void> args, gptr<int32_t> result,
                          uint32_t function)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x70u, w114::kRa);
    w114::save(frame, 0x60u, w114::kS5);
    if (_lf_bind() < 0)
        return -65536;
    if (Sce_ThreeWordsAllDiffer() != 0)
        return -65540;
    const uint32_t block = kData_Buf_LfReceive_t190;
    (void)Libc_strncpy(gptr<char>(block + 8u), path, 0xfcu);
    store<uint8_t>(block + 0x103u, 0u);
    if (args.addr == 0u)
    {
        store<uint8_t>(block + 0x104u, 0u);
        store<uint32_t>(block, 0u);
    }
    else if (argLength >= 0xfd)
    {
        copyArgs195(block + 0x104u, args.addr);
        store<uint32_t>(block, 0xfcu);
    }
    else
    {
        (void)Libc_memcpy(gptr<void>(block + 0x104u), args, static_cast<uint32_t>(argLength));
        store<uint32_t>(block, static_cast<uint32_t>(argLength));
    }
    return request195(frame, function, block, result);
}
GA2_END_DISC_NS

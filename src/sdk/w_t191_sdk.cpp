// Wave t191, small sdk and sound-driver routines.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
}

// orig zettai 0x00256020, mugen-1 0x0026fc20, mugen-2 0x00257ad0, eigou-1 0x0027c9a0, eigou-2 0x00270c90; cluster C05307
// A tail jump to _sceMpegFlushBuf(dec, command): arguments and result pass through.
int32_t Sce_MpegFlushBufThunk_C05307(gptr<void> dec, uint64_t command)
{
    return _sceMpegFlushBuf(dec, command);
}

// orig zettai 0x00277988, mugen-1 0x00293588, mugen-2 0x00279448, eigou-1 0x002a0308, eigou-2 0x00294608; cluster C05931
// Calls C05930 with its argument. Frame 0x10: ra +0.
int32_t Sce_RpcCallWordForward_C05931(uint32_t value)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    return Sce_RpcCallWord_C05930(value);
}

// orig zettai 0x00245588, mugen-1 0x0025f188, mugen-2 0x00247038, eigou-1 0x0026bec8, eigou-2 0x002601f8; cluster C05062
// Sets +0 to 3, reads the voice status (0x80e0, core +4), keeps the low 24 bits minus +0x48 at +0x54, starts the transfer
// (0x80d0: +0x5c, 0x4000, 0x800) and tail-calls 0x80f0 with 1. The registers the original does not set before a call
// (t2/t3 and, for the last one, t0..t3) are passed as they are.
int32_t Game_SoundStreamRestart_C05062(gptr<void> self)
{
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kRa);
        store<uint32_t>(object, 3u);
        const uint32_t position = static_cast<uint32_t>(sceSdRemote(
            1u, 0x80e0u, load<uint16_t>(object + 4u), 2u, 0u, 0u, w114::reg(10u), w114::reg(11u)));
        const uint32_t base = load<uint32_t>(object + 0x48u);
        const uint32_t core = load<uint16_t>(object + 4u);
        const uint32_t size = load<uint32_t>(object + 0x5cu);
        store<uint32_t>(object + 0x54u, (position & 0x00ffffffu) - base);
        (void)sceSdRemote(1u, 0x80d0u, core, 0u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(size))),
                          0x4000u, 0x800u, w114::reg(11u));
    }
    const uint32_t pc = ::ga2::g_env.ctx->pc;
    const int32_t result = sceSdRemote(1u, 0x80f0u, load<uint16_t>(object + 4u), 1u, w114::reg(8u), w114::reg(9u),
                                       w114::reg(10u), w114::reg(11u));
    ::ga2::g_env.ctx->pc = pc;
    return result;
}
GA2_END_DISC_NS

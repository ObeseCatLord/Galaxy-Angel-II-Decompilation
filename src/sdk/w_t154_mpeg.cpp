// Wave t154, sdk: the libmpeg work area allocator (C05266).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "ga2/ee.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0024f308, mugen-1 0x00268f08, mugen-2 0x00250db8, eigou-1 0x00275c80, eigou-2 0x00269f78; cluster C05266
// descriptive name: carves `size` bytes from the area record {base, length, cursor} at the next multiple of `align` (unsigned
// divide; `beql a3, zero` with `break 0, 7`). Past the end it reports through _sceMpegError (mpeg, message, size, align,
// mpeg, t1..t3 as they stand) and returns 0; else it stores the new cursor and returns the aligned address. (The leaf after
// the return, at entry + 0x70, is not reached from this function and is not part of it.)
uint64_t Sce_CarveMpegWork_C05266(uint64_t mpeg, ::ga2::gptr<uint32_t> area, uint64_t size, uint64_t align)
{
    ::ga2::GuestFrame frame(0x10u);
    const auto reg = [](unsigned index) {
        return ::ga2::g_env.ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index])) : 0u;
    };
    ::ga2::store<uint64_t>(frame.addr(), reg(31u));
    const uint32_t divisor = static_cast<uint32_t>(align);
    if (align == 0u)
    {
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t branch = kAddr_Sce_CarveMpegWork_C05266 + 0xCu;
            const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
            ctx->branch_pc = branch;
            ctx->pc = branch + 4u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->in_delay_slot = false;
            ctx->pc = savedPc;
        }
    }
    const uint32_t cursor = ::ga2::load<uint32_t>(area.addr + 8u);
    const uint32_t length = ::ga2::load<uint32_t>(area.addr + 4u);
    const uint32_t base = ::ga2::load<uint32_t>(area.addr);
    const uint32_t rounded = cursor + divisor - 1u;
    // R5900 divu by zero leaves LO = 0xffffffff
    const uint32_t quotient = divisor != 0u ? rounded / divisor : 0xFFFFFFFFu;
    const uint32_t start = quotient * divisor;
    const uint32_t end = start + static_cast<uint32_t>(size);
    if (base + length < end)
    {
        (void)_sceMpegError(mpeg, kData_Str_MpegWorkOverflow_C05266_t154, size, align, mpeg, reg(9u), reg(10u), reg(11u));
        return 0u;
    }
    ::ga2::store<uint32_t>(area.addr + 8u, end);
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(start)));
}

GA2_END_DISC_NS

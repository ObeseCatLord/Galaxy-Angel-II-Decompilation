// t279: initialize the system call table address by matching two kernel instruction references.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t243.h"

GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx279(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x278ed0, mugen-1 0x294ad0, mugen-2 0x27a990, eigou-1 0x2a1850, eigou-2 0x295b50; cluster C05967
// SDK symbol database match. Install two entries, then intersect the two FindAddress
// streams after subtracting their instruction offsets. The common value is the table address.
void InitSystemCallTableAddress()
{
    // The registered FindAddress syscall can resume in the middle of this
    // routine. Keep the guest frame and live loop registers until the epilogue.
    auto &ctx = *::ga2::g_env.ctx;
    const auto put = [&](unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(ctx.r[n], v); };
    const uint32_t sp = static_cast<uint32_t>(w114::reg(29)) - 0x80u;
    put(29, sp);
    for (uint32_t i = 0u; i < 7u; ++i)
        store<uint64_t>(sp + i * 0x10u, w114::reg(w114::kS0 + i));
    store<uint64_t>(sp + 0x70u, w114::reg(w114::kRa));
    const auto jal = [&](uint32_t site, uint32_t target) {
        ctx.branch_pc = kAddr_InitSystemCallTableAddress + site;
        put(31, ctx.branch_pc + 8u);
        ctx.pc = target;
        ctx.in_delay_slot = false;
    };
    const auto find = [&](uint32_t site, uint32_t start, uint32_t target) {
        put(4, sx279(start));
        put(5, sx279(0x80080000u));
        put(6, sx279(target));
        jal(site, kAddr_FindAddress);
        return FindAddress(sx279(start), sx279(0x80080000u), sx279(target));
    };

    const uint32_t tableWord = kData_Word_SyscallTable_t243;
    const uint32_t ordinalFirst = load<uint32_t>(tableWord + 8u);
    const uint32_t handlerFirst = load<uint32_t>(tableWord + 0xcu);
    put(16, tableWord + 8u);
    put(21, (kAddr_FindAddress - 0x40u + 0x8000u) & 0xffff0000u);
    put(20, (kAddr_FindAddress - 0x78u + 0x8000u) & 0xffff0000u);
    put(4, sx279(ordinalFirst));
    put(5, sx279(handlerFirst));
    jal(0x38u, kAddr_SetSyscall);
    (void)SetSyscall(sx279(ordinalFirst), sx279(handlerFirst));
    const uint32_t handlerSecond = load<uint32_t>(tableWord + 0x14u);
    const uint32_t ordinalSecond = load<uint32_t>(tableWord + 0x10u);
    put(4, sx279(ordinalSecond));
    put(5, sx279(handlerSecond));
    jal(0x44u, kAddr_SetSyscall);
    (void)SetSyscall(sx279(ordinalSecond), sx279(handlerSecond));

    // The targets are the two functions immediately preceding FindAddress in each ELF.
    const uint32_t targetFirst = kAddr_FindAddress - 0x40u;
    const uint32_t targetSecond = kAddr_FindAddress - 0x78u;
    uint32_t first = find(0x54u, 0x80000000u, targetFirst);
    put(19, sx279(first));
    uint32_t second = find(0x68u, 0x80000000u, targetSecond);
    uint32_t a = first - 0x20cu, b = second - 0x168u;
    put(22, (tableWord + 0x8000u) & 0xffff0000u);
    while (a != b)
    {
        put(16, sx279(b));
        put(17, sx279(a));
        put(18, sx279(second));
        put(19, sx279(first));
        if (a < b)
        {
            first = find(0x94u, first + 4u, targetFirst);
            a = first - 0x20cu;
        }
        else
        {
            second = find(0xb0u, second + 4u, targetSecond);
            b = second - 0x168u;
        }
    }
    store<uint32_t>(tableWord, a);
    put(31, load<uint64_t>(sp + 0x70u));
    for (unsigned i = 0; i < 7u; ++i)
        put(16u + i, load<uint64_t>(sp + 0x10u * i));
    put(29, sp + 0x80u);
    ctx.branch_pc = kAddr_InitSystemCallTableAddress + 0xf4u;
    ctx.pc = static_cast<uint32_t>(w114::reg(31));
}
GA2_END_DISC_NS

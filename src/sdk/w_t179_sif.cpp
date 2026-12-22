#include "ga2gen.h"

#include "ga2/data_addr_wave_t179.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

namespace
{
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint64_t saved(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    void reload(unsigned reg, uint64_t value)
    {
        const auto entry = ::ga2::gpr128(reg);
        ::ga2::setGpr128(reg, _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(value)), _mm_srli_si128(entry, 8)));
    }
}

// orig zettai 0x2728b0, mugen-1 0x28e4b0, mugen-2 0x274370, eigou-1 0x29b230, eigou-2 0x28f530; cluster C05859
// _sceSifCmdIntrHdlr (SDK symbol database): the SIF0 interrupt handler. A packet whose size byte is not 0 is copied by
// quadwords onto the stack (size byte cleared first), the DMA chain is restarted (isceSifSetDChain), and the handler
// registered for the command id at +8 (system table for a negative id, else the user table; 12-byte entries: function,
// data, gp) is called with the copy and its data word under its own gp. A dispatch ends with SYNC; EI.
// A packet longer than 0x70 bytes overruns the frame as in the original: the copy is made in full and s0 / s1 are then
// reloaded from the overwritten save slots. (The original would also return to the overwritten ra; the call-in thunk
// returns to the caller. The SIF protocol's packets are at most 0x70 bytes.)
int32_t _sceSifCmdIntrHdlr()
{
    ::ga2::GuestFrame frame(0xA0u);
    const uint32_t sp = frame.addr();
    const uint32_t context = kData_Obj_SifCmdContext_t179;
    ::ga2::store<uint64_t>(sp + 0x80u, saved(17));
    ::ga2::store<uint64_t>(sp + 0x90u, saved(31));
    ::ga2::store<uint64_t>(sp + 0x70u, saved(16));
    const uint32_t packet = at<uint32_t>(context);
    const uint32_t size = at<uint8_t>(packet);
    if (size == 0u)
        return 0;

    const uint32_t quads = (size + 0xFu) >> 4u;
    at<uint8_t>(packet) = 0u;
    for (uint32_t i = 0; i < quads; ++i)
        ::ga2::store128(sp + i * 16u, ::ga2::load128(packet + i * 16u));
    // the kernel call is entered with the listing's a0..a3 (the finished copy loop's registers)
    reload(4, 0u);
    reload(5, widen(quads));
    reload(6, widen(packet + quads * 16u));
    reload(7, widen(packet));
    (void)isceSifSetDChain();

    // the handler of entry `index`, if the table has one, under the entry's gp
    const auto dispatch = [&](uint32_t index, uint32_t countSlot, uint32_t tableSlot) {
        if (!(static_cast<int32_t>(index) < at<int32_t>(context + countSlot)))
            return;
        const uint32_t offset = index * 12u;
        const uint32_t record = offset + at<uint32_t>(context + tableSlot);
        const uint32_t function = at<uint32_t>(record);
        if (function == 0u)
            return;
        ::ga2::GpScope gp(at<uint32_t>(record + 8u));
        const uint32_t again = offset + at<uint32_t>(context + tableSlot); // the table pointer is loaded again
        ::ga2::call<void(uint64_t, uint64_t)>(function, widen(sp), widen(at<uint32_t>(again + 4u)));
    };
    const int32_t id = at<int32_t>(sp + 8u);
    if (id < 0)
        dispatch(static_cast<uint32_t>(id) & 0x7FFFFFFFu, 0x10u, 0xCu);
    else
        dispatch(static_cast<uint32_t>(id), 0x18u, 0x14u);
    ::ga2::cop0::sync();
    ::ga2::cop0::ei();

    reload(17, ::ga2::load<uint64_t>(sp + 0x80u));
    reload(16, ::ga2::load<uint64_t>(sp + 0x70u));
    return 0;
}

GA2_END_DISC_NS

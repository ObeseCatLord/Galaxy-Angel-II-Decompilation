// t241: pieces of libgcc's exception support (SDK symbol database names): __frame_state_for, eh_context_specific and
// eh_context_initialize.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t113.h"
#include "ga2/data_addr_wave_t54.h"
#include "ga2/data_addr_wave_t241.h"
#include "ga2/native_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00262cd8, mugen-1 0x0027e8e0, mugen-2 0x00264788, eigou-1 0x0028b660, eigou-2 0x0027f950; cluster C05569
// SDK symbol __frame_state_for. Finds the frame description of pc (0 when there is none), reads its CIE (0 when that
// fails) into the info block at sp+0 and runs the CIE's instructions and then the description's, while the location
// (sp+0x4A4) is not beyond pc (unsigned, whole register), on the zeroed 0x480 byte state at sp+0x20. 0x478 bytes of
// the state are copied to `out`, which is returned. Frame 0x4F0: s0..s5 +0x4B0..0x4D8, ra +0x4E0.
gptr<void> __frame_state_for(uint64_t pc, gptr<void> out)
{
    ::ga2::GuestFrame frame(0x4f0u);
    w114::save(frame, 0x4c0u, w114::kS2);
    w114::save(frame, 0x4c8u, w114::kS3);
    w114::save(frame, 0x4d8u, w114::kS5);
    w114::save(frame, 0x4b0u, w114::kS0);
    w114::save(frame, 0x4b8u, w114::kS1);
    w114::save(frame, 0x4d0u, w114::kS4);
    w114::save(frame, 0x4e0u, w114::kRa);
    const uint32_t sp = frame.addr();

    const uint32_t fde = Libgcc_FindFde_C05565(pc).addr;
    if (fde == 0u)
        return gptr<void>(0u);
    uint32_t insn = Libgcc_ExtractCieInfo_C05566(gptr<const void>(fde), gptr<void>(sp)).addr;
    if (insn == 0u)
        return gptr<void>(0u);
    const gptr<void> state(sp + 0x20u), info(sp);
    (void)Libc_memset(state, 0, 0x480u);

    const uint32_t cie = fde - load<uint32_t>(fde + 4u) + 4u;
    const uint16_t returnColumn = load<uint16_t>(sp + 0x10u);
    const uint32_t ehPointer = load<uint32_t>(sp + 4u);
    store<uint16_t>(sp + 0x41au, returnColumn);
    uint32_t end = cie + load<uint32_t>(cie) + 4u;
    store<uint32_t>(sp + 0x24u, ehPointer);
    while (insn < end)
        insn = execute_cfa_insn(gptr<const uint8_t>(insn), state, info, gptr<uint32_t>(0u)).addr;

    const uint32_t augmentation = load<uint32_t>(sp);
    insn = fde + 0x10u;
    if (load<int8_t>(augmentation) == 0x7a)
    {
        const uint32_t next = Common_DecodeUleb128(gptr<const uint8_t>(insn), gptr<uint32_t>(sp + 0x4a0u)).addr;
        insn = next + load<uint32_t>(sp + 0x4a0u);
    }
    const uint32_t length = load<uint32_t>(fde);
    const uint32_t begin = load<uint32_t>(fde + 8u);
    end = fde + length + 4u;
    store<uint32_t>(sp + 0x4a4u, begin);
    // the location is compared as the sign-extended word `lw` leaves
    const auto notBeyond = [pc](uint32_t location) {
        return !(pc < static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(location))));
    };
    if (insn < end && notBeyond(begin))
    {
        do
            insn = execute_cfa_insn(gptr<const uint8_t>(insn), state, info, gptr<uint32_t>(sp + 0x4a4u)).addr;
        while (insn < end && notBeyond(load<uint32_t>(sp + 0x4a4u)));
    }

    uint32_t offset = 0u;
    for (; offset < 0x460u; offset += 0x20u)
    {
        uint64_t words[4];
        for (uint32_t i = 0u; i < 4u; ++i)
            words[i] = load<uint64_t>(state.addr + offset + 8u * i);
        for (uint32_t i = 0u; i < 4u; ++i)
            store<uint64_t>(out.addr + offset + 8u * i, words[i]);
    }
    uint64_t tail[3];
    for (uint32_t i = 0u; i < 3u; ++i)
        tail[i] = load<uint64_t>(state.addr + offset + 8u * i);
    for (uint32_t i = 0u; i < 3u; ++i)
        store<uint64_t>(out.addr + offset + 8u * i, tail[i]);
    return out;
}

// orig zettai 0x00260078, mugen-1 0x0027bbe0, mugen-2 0x00261b28, eigou-1 0x00288960, eigou-2 0x0027cc50; cluster C05522
// SDK symbol eh_context_initialize. While the context function pointer still names this function it is replaced by the
// static one (C05523); the register size table is built once; then the function the pointer names is called and its
// result returned. Frame 0x10: s0 +0, ra +8.
uint64_t eh_context_initialize()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t slot = kData_Ptr_2d1cfc_t113;
    if (load<uint32_t>(slot) == kAddr_eh_context_initialize)
        store<uint32_t>(slot, kAddr_Libgcc_EhContextStatic);
    if (load<uint32_t>(kData_Val_RegSizeReady) == 0u)
        Libgcc_InitRegSizeTable();
    return ::ga2::call<uint64_t()>(load<uint32_t>(slot));
}

// orig zettai 0x00260148, mugen-1 0x0027bcb0, mugen-2 0x00261bf8, eigou-1 0x00288a30, eigou-2 0x0027cd20; cluster C05524
// SDK symbol eh_context_specific. The calling thread's exception context from the table by thread id; a missing one is
// allocated (C05517), an entry that appeared meanwhile is freed, and the new one stored. The thread id is asked for
// again before each use. Frame 0x20: s0 +0, s1 +8, ra +0x10.
gptr<void> eh_context_specific()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t table = kData_Tbl_EhContextByThread_t241;
    const auto entry = [table] { return table + (static_cast<uint32_t>(GetThreadId()) << 2u); };
    uint32_t context = load<uint32_t>(entry());
    if (context != 0u)
        return gptr<void>(context);
    context = Libc_NewEhContext_C05517().addr;
    const uint32_t old = load<uint32_t>(entry());
    if (old != 0u)
    {
        // Libc_Free reads its argument from a0 (and its frame from sp) in the context
        const ::ga2::native_entry::Saved saved;
        saved.arg(4u, old);
        Libc_Free(gptr<void>(old));
        saved.restore();
    }
    store<uint32_t>(entry(), context);
    return gptr<void>(context);
}
GA2_END_DISC_NS

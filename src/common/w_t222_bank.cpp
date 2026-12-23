// t222: the upload of one block for a registered sound bank (C04296).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx222b(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The upper half of the address of the count word, which the original still has in t0 at the last print.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCountHigh222 = 0x002f0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCountHigh222 = 0x00300000u;
#else
    constexpr uint32_t kCountHigh222 = 0x002d0000u;
#endif

    void diagnostic222(uint32_t format, uint64_t a1)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x00211f30, mugen-1 0x0022b760, mugen-2 0x002139e0, eigou-1 0x00238460, eigou-2 0x0022c7d0; cluster C04296
// Sends 0x400 bytes from `source` to the IOP address of the bank entry (12 bytes each: +0 address, +8 id) whose id is
// `id`, and marks the entry with bit 15. `id` must also be the current id. Returns 0, -1 when no entry has it, -2 when it
// is not the current id and -3 for a `wait` above 1. Frame 0x50: s0..fp +0..+0x40, ra +0x48.
int32_t Game_SoundSendBankBlock_C04296(int64_t id, uint32_t source, uint64_t wait)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    if (!(wait < 2u))
        return -3;
    const uint32_t owner = kData_Word_BankOwner_t222;
    if (static_cast<uint64_t>(id) != sx222b(load<uint32_t>(owner)))
        return -2;
    (void)C04410();
    const uint32_t countWord = kData_Word_BankCount_t222;
    int32_t count = load<int32_t>(countWord);
    const uint32_t table = kData_Table_Banks_t222;
    uint32_t index = 0;
    if (count > 0)
    {
        uint32_t offset = 0;
        do
        {
            const uint32_t at = offset + (table + 8u);
            const uint64_t entryId = sx222b(load<uint32_t>(at));
            count = load<int32_t>(countWord);
            if (static_cast<uint64_t>(id) == entryId)
            {
                store<uint32_t>(at, static_cast<uint32_t>(static_cast<uint64_t>(id) | 0x8000u));
                (void)Common_SoundTransferDataToIOP_C04256(source, load<uint32_t>(offset + table), 0x400u, wait);
                (void)C04410();
                const uint32_t sum = kData_Word_BankSum_t222;
                const uint32_t serialWord = kData_Word_BankSerial_t222;
                const uint32_t serial = load<uint32_t>(serialWord);
                store<uint32_t>(sum, load<uint32_t>(sum) + static_cast<uint32_t>(id));
                store<uint32_t>(kData_Word_BankDirty_t222, 1u);
                if (serial != 0xffffffffu)
                {
                    diagnostic222(kData_Str_BankLoadA_t222, 0u);
                    diagnostic222(kData_Str_BankLoadB_t222, sx222b(load<uint32_t>(serialWord)));
                    diagnostic222(kData_Str_BankLoadC_t222, 0u);
                }
                else
                {
                    store<uint32_t>(serialWord, 0x70u);
                    store<uint32_t>(kData_Word_BankCursor_t222, 0u);
                }
                const uint16_t half = static_cast<uint16_t>(id);
                if (load<int16_t>(kData_Half_BankMode_t222) == 1)
                {
                    diagnostic222(kData_Str_BankModeA_t222, 0u);
                    diagnostic222(kData_Str_BankModeB_t222, 0u);
                }
                else
                {
                    const uint32_t cursorWord = kData_Word_BankCursor_t222;
                    const uint32_t cursor = load<uint32_t>(cursorWord);
                    const uint32_t slot = (cursor << 1u) + kData_Buf_BankRing_t222;
                    store<uint32_t>(cursorWord, cursor + 1u);
                    store<uint16_t>(slot, half);
                }
                (void)Game_SoundEndCommand_C04224();
                (void)C04409();
                const uint32_t next = load<uint32_t>(owner) + 1u;
                const uint32_t divisor = load<uint32_t>(kData_Word_BankDivisor_t222);
                store<uint32_t>(owner, next);
                if (divisor == 0u)
                    trap::breakAt(kAddr_Game_SoundSendBankBlock_C04296 + 0x1ccu,
                                  kAddr_Game_SoundSendBankBlock_C04296 + 0x1c8u);
                store<uint32_t>(owner, divisor == 0u ? next : next % divisor);
                (void)C04409();
                return 0;
            }
            index += 1u;
            offset += 0xcu;
        } while (static_cast<int32_t>(index) < count);
    }
    // the print's registers as the search leaves them: a1 the offset past the last entry (without entries still the
    // argument `source`), a2 the index, a3 the table
    (void)Libc_printf(gptr<const char>(kData_Str_BankMissing_t222), index == 0u ? sx222b(source) : sx222b(index * 0xcu), index,
                      index == 0u ? 0u : sx222b(table), sx222b(kCountHigh222), 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                      0.0f, 0.0f, 0.0f);
    (void)C04409();
    return -1;
}
GA2_END_DISC_NS

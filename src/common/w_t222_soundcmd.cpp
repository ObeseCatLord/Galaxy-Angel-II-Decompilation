// t222: three sound commands. Each is queued as halfwords in the command ring between C04410 and the end-of-command and
// unlock calls; in trace mode (Half_BankMode == 1) every word is only printed.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void print222s(uint32_t format, uint64_t arg1 = 0u, uint64_t arg2 = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), arg1, arg2, 0u, 0u, 0u, 0u, 0u);
    }

    bool tracing222() { return load<int16_t>(kData_Half_BankMode_t222) == 1; }

    // Starts command `number` unless one is already pending, which is reported.
    void begin222(uint32_t number)
    {
        if (load<uint32_t>(kData_Word_BankSerial_t222) != 0xffffffffu)
        {
            print222s(kData_Str_BankLoadA_t222);
            print222s(kData_Str_BankLoadB_t222,
                      static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(kData_Word_BankSerial_t222))));
            print222s(kData_Str_BankLoadC_t222);
        }
        else
        {
            store<uint32_t>(kData_Word_BankSerial_t222, number);
            store<uint32_t>(kData_Word_BankCursor_t222, 0u);
        }
    }

    void trace222(uint32_t label)
    {
        print222s(label);
        print222s(kData_Str_BankModeB_t222);
    }

    // A word, high halfword first.
    void putWord222(uint32_t value)
    {
        if (tracing222())
        {
            trace222(kData_Str_BankModeC_t222);
            return;
        }
        const uint32_t cursor = load<uint32_t>(kData_Word_BankCursor_t222);
        const uint32_t high = kData_Buf_BankRing_t222 + cursor * 2u, low = kData_Buf_BankRing_t222 + (cursor + 1u) * 2u;
        store<uint16_t>(high, static_cast<uint16_t>(value >> 16));
        store<uint32_t>(kData_Word_BankCursor_t222, cursor + 2u);
        store<uint16_t>(low, static_cast<uint16_t>(value));
    }

    void finish222()
    {
        (void)Game_SoundEndCommand_C04224();
        (void)C04409();
    }
}

// orig zettai 0x00211660, mugen-1 0x0022ae90, mugen-2 0x00213110, eigou-1 0x00237b90, eigou-2 0x0022bf00; cluster C04292
// Descriptive name: command 0x6a: the word `first`, the halfword `kind` (1 or 2, anything else is reported and -1) and
// `address` rounded down to 16. Returns 0. Frame 0x30.
int32_t Game_SoundCommand6A_C04292(uint32_t first, uint64_t kind, uint32_t address)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t which = static_cast<uint32_t>(kind) & 0xffffu;
    if (((which + 0xffffu) & 0xffffu) >= 2u)
    {
        print222s(kData_Str_VoiceKindA_t222, kind, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address))));
        print222s(kData_Str_VoiceKindB_t222, which);
        return -1;
    }
    (void)C04410();
    const uint32_t rounded = address & 0xfffffff0u;
    begin222(0x6au);
    putWord222(first);
    if (tracing222())
        trace222(kData_Str_BankModeA_t222);
    else
    {
        const uint32_t cursor = load<uint32_t>(kData_Word_BankCursor_t222);
        store<uint16_t>(kData_Buf_BankRing_t222 + cursor * 2u, static_cast<uint16_t>(which));
        store<uint32_t>(kData_Word_BankCursor_t222, cursor + 1u);
    }
    putWord222(rounded);
    finish222();
    return 0;
}

// orig zettai 0x0020bf38, mugen-1 0x00225768, mugen-2 0x0020d9e8, eigou-1 0x00232468, eigou-2 0x002267d8; cluster C04248
// Descriptive name: command 0x1f: the word `id` (-1 takes a new one from C04387), the word `value` and the string `name`
// with its terminator, the cursor advancing by (length + 2) / 2 halfwords. Returns the id. Frame 0x30.
int32_t Game_SoundCommand1F_C04248(int32_t id, gptr<const char> name, uint32_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x28u, w114::kRa);
    (void)C04410();
    if (id == -1)
        id = Common_C04387();
    begin222(0x1fu);
    putWord222(static_cast<uint32_t>(id));
    putWord222(value);
    if (tracing222())
        trace222(kData_Str_BankModeD_t222);
    else
    {
        const uint32_t to = kData_Buf_BankRing_t222 + load<uint32_t>(kData_Word_BankCursor_t222) * 2u;
        (void)Libc_strcpy(gptr<char>(to), name);
        const uint32_t length = Libc_strlen(name);
        const uint32_t cursor = load<uint32_t>(kData_Word_BankCursor_t222);
        const int32_t bytes = static_cast<int32_t>(length + 2u);
        store<uint8_t>(to + length, 0u);
        store<uint32_t>(kData_Word_BankCursor_t222, cursor + static_cast<uint32_t>(bytes / 2));
    }
    finish222();
    return id;
}
// orig zettai 0x0020ef18, mugen-1 0x00228748, mugen-2 0x002109c8, eigou-1 0x00235448, eigou-2 0x002297b8; cluster C04272
// Descriptive name: resets stream 0 and waits for the IOP to answer. Waits while C04394 gives 1, sends command 0x49 with
// the address of the status block (when `skip` is 0), stops all voices, then flushes and reads stream 0 until its state
// byte is not 1, sending a flush each time the block's first word changed. Without `skip` it ends with command 0x49 of
// C04362. Returns the unlock's result. Frame 0x80: the stream info at +0.
int32_t Game_SoundResetStreams_C04272(int64_t skip)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x68u, w114::kS3);
    w114::save(frame, 0x70u, w114::kS4);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x58u, w114::kS1);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x78u, w114::kRa);
    const uint32_t info = frame.addr();
    (void)C04410();
    if (Axl_GetGlobalWord_2cdc18() == 1u)
        while (Axl_GetGlobalWord_2cdc18() == 1u)
        {
        }
    if (skip == 0)
    {
        (void)C04410();
        begin222(0x49u);
        putWord222(kData_Buf_StreamCommand_t222);
        finish222();
    }
    (void)Game_SoundCommand9_C04231(-1, 0u);
    (void)Game_SoundFlushIOPCommand_C04241(0u);
    const uint32_t block = kData_Buf_StreamCommand_t222 | 0x20000000u;
    store<uint32_t>(kData_Word_StreamSequence_t222, load<uint32_t>(block));
    do
    {
        const uint32_t sequence = load<uint32_t>(block);
        if (sequence != load<uint32_t>(kData_Word_StreamSequence_t222))
        {
            store<uint32_t>(kData_Word_StreamSequence_t222, load<uint32_t>(block));
            (void)Game_SoundFlushIOPCommand_C04241(0u);
        }
        (void)Game_SoundGetStreamInfo_C04258(0, gptr<void>(info));
    } while (load<uint8_t>(info + 8u) == 1u);
    if (skip == 0)
    {
        (void)Game_SoundCommand49_C04362();
        (void)Game_SoundFlushIOPCommand_C04241(0u);
    }
    return C04409();
}
GA2_END_DISC_NS

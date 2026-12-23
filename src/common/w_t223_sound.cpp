// t223: six sound commands for the IOP. Each starts a command under the sound lock, queues its arguments as halfwords,
// ends the command and unlocks. Descriptive names, from the diagnostics.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t223.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx223(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    // The value lui loads before a signed low half: what a register left by it still holds.
    uint64_t upper223(uint32_t address) { return sx223((address + 0x8000u) & 0xffff0000u); }

    void say223(uint32_t format, uint64_t value = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), value, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    bool full223() { return load<int16_t>(kData_Half_SndCmdFull_t223) == 1; }

    // Starts `command`; a command already pending stays and is added to, after the diagnostics.
    void start223(uint32_t command)
    {
        if (load<uint32_t>(kData_Word_SndCmd_t223) != 0xffffffffu)
        {
            say223(kData_Str_SndStartError_t223);
            say223(kData_Str_SndStartNumber_t223, sx223(load<uint32_t>(kData_Word_SndCmd_t223)));
            say223(kData_Str_SndStartEnd_t223);
        }
        else
        {
            store<uint32_t>(kData_Word_SndCmd_t223, command);
            store<uint32_t>(kData_Word_SndCmdCount_t223, 0u);
        }
    }

    // Queues one halfword, or says that the buffer is full.
    void pushHalf223(uint32_t value)
    {
        if (full223())
        {
            say223(kData_Str_SndAddDataError_t223);
            say223(kData_Str_SndAddOver_t223);
            return;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t223);
        store<uint16_t>(kData_Buf_SndCmdData_t223 + count * 2u, static_cast<uint16_t>(value));
        store<uint32_t>(kData_Word_SndCmdCount_t223, count + 1u);
    }

    // Queues one word as two halfwords, the high one first.
    void pushWord223(uint32_t value)
    {
        if (full223())
        {
            say223(kData_Str_SndAddLongError_t223);
            say223(kData_Str_SndAddOver_t223);
            return;
        }
        const uint32_t count = load<uint32_t>(kData_Word_SndCmdCount_t223);
        store<uint16_t>(kData_Buf_SndCmdData_t223 + count * 2u, static_cast<uint16_t>(value >> 16));
        store<uint32_t>(kData_Word_SndCmdCount_t223, count + 2u);
        store<uint16_t>(kData_Buf_SndCmdData_t223 + (count + 1u) * 2u, static_cast<uint16_t>(value));
    }

    void end223()
    {
        (void)Game_SoundEndCommand_C04224();
        (void)C04409();
    }
}

// orig zettai 0x0020d910, mugen-1 0x00227140, mugen-2 0x0020f3c0, eigou-1 0x00233e40, eigou-2 0x002281b0; cluster C04261
// descriptive name: sets the mode word to 2 and queues command 0x34 with three words; returns C04409's result (a tail
// call). Frame 0x30.
int32_t Game_SoundThreeWordCommand_C04261(uint32_t first, uint32_t second, uint32_t third)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    (void)C04410();
    const uint32_t pending = load<uint32_t>(kData_Word_SndCmd_t223);
    store<uint32_t>(kData_Word_SndMode_t223, 2u);
    if (pending != 0xffffffffu)
    {
        say223(kData_Str_SndStartError_t223, upper223(kData_Word_SndMode_t223));
        say223(kData_Str_SndStartNumber_t223, sx223(load<uint32_t>(kData_Word_SndCmd_t223)));
        say223(kData_Str_SndStartEnd_t223);
    }
    else
    {
        store<uint32_t>(kData_Word_SndCmd_t223, 0x34u);
        store<uint32_t>(kData_Word_SndCmdCount_t223, 0u);
    }
    pushWord223(first);
    pushWord223(second);
    pushWord223(third);
    (void)Game_SoundEndCommand_C04224();
    return C04409();
}

// orig zettai 0x0020e668, mugen-1 0x00227e98, mugen-2 0x00210118, eigou-1 0x00234b98, eigou-2 0x00228f08; cluster C04268
// descriptive name: queues command 0x4d with an address (at least 0x800 and 0x800 aligned) and a mode (0 or 2); -1 with
// diagnostics otherwise, else 0. Frame 0x20.
int32_t Game_SoundAddressCommand_C04268(uint64_t address, uint64_t mode)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    if (address < 0x800u)
    {
        say223(kData_Str_SndAddrError_t223, mode);
        say223(kData_Str_SndAddrLow_t223, address);
        return -1;
    }
    if ((address & 0x7ffu) != 0u)
    {
        say223(kData_Str_SndAddrError_t223, mode);
        say223(kData_Str_SndAddrAlign_t223, address);
        return -1;
    }
    if (mode != 0u && mode != 2u)
    {
        say223(kData_Str_SndAddrError_t223, mode);
        say223(kData_Str_SndAddrMode_t223, mode);
        return -1;
    }
    (void)C04410();
    start223(0x4du);
    pushWord223(static_cast<uint32_t>(address));
    pushHalf223(static_cast<uint32_t>(mode));
    end223();
    return 0;
}

// orig zettai 0x00210188, mugen-1 0x002299b8, mugen-2 0x00211c38, eigou-1 0x002366b8, eigou-2 0x0022aa28; cluster C04281
// descriptive name: for a stream channel below the stream count and a value up to 0x100: keeps value | 0x8000 for the
// channel and queues command 0x64 with both halfwords. -1 with diagnostics otherwise, else 0. Frame 0x20.
int32_t Game_SoundStreamValueCommand_C04281(int64_t channel, uint64_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    const int64_t count = load<int32_t>(kData_Word_SndStreamCount_t223);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    if (!(channel < count))
    {
        say223(kData_Str_SndArgError_t223, value);
        say223(kData_Str_SndStreamRange_t223, static_cast<uint64_t>(channel));
        say223(kData_Str_SndStreamLimit_t223);
        return -1;
    }
    if (!(value < 0x101u))
    {
        say223(kData_Str_SndArgError_t223, value);
        say223(kData_Str_SndPanRange_t223, value);
        say223(kData_Str_SndPanLimit_t223);
        return -1;
    }
    (void)C04410();
    const uint32_t index = static_cast<uint32_t>(channel);
    store<uint16_t>(kData_Table_SndStreamHalf_t223 + (index << 1), static_cast<uint16_t>(value | 0x8000u));
    start223(0x64u);
    pushHalf223(index);
    pushHalf223(static_cast<uint32_t>(value));
    end223();
    return 0;
}

// orig zettai 0x002124e8, mugen-1 0x0022bd18, mugen-2 0x00213f98, eigou-1 0x00238a18, eigou-2 0x0022cd88; cluster C04299
// descriptive name: queues command 0x6e with three halfwords after range checks: the second below 2 (else -1), the third
// below 10 (else -2), the first below 8 (else -3). The second argument is queued first. Frame 0x30.
int32_t Game_SoundThreeHalfCommand_C04299(uint64_t first, uint64_t second, uint64_t third)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    if (!(second < 2u))
        return -1;
    if (!(third < 10u))
        return -2;
    if (!(first < 8u))
        return -3;
    (void)C04410();
    start223(0x6eu);
    pushHalf223(static_cast<uint32_t>(second));
    pushHalf223(static_cast<uint32_t>(first));
    pushHalf223(static_cast<uint32_t>(third));
    end223();
    return 0;
}

// orig zettai 0x0020acf0, mugen-1 0x00224520, mugen-2 0x0020c7a0, eigou-1 0x00231220, eigou-2 0x00225590; cluster C04240
// descriptive name: queues command 0x11 with three halfwords; the first two must be below 0x30 (-1 and -2 otherwise),
// the third is not checked. Frame 0x30.
int32_t Game_SoundPairCommand_C04240(uint64_t first, uint64_t second, uint32_t third)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    if (!(first < 0x30u))
        return -1;
    if (!(second < 0x30u))
        return -2;
    (void)C04410();
    start223(0x11u);
    pushHalf223(static_cast<uint32_t>(first));
    pushHalf223(static_cast<uint32_t>(second));
    pushHalf223(third);
    end223();
    return 0;
}

// orig zettai 0x00216540, mugen-1 0x0022fd70, mugen-2 0x00217ff0, eigou-1 0x0023ca70, eigou-2 0x00230de0; cluster C04384
// descriptive name: queues command 0x5e with two halfwords; returns C04409's result (a tail call). Frame 0x20.
int32_t Game_SoundTwoHalfCommand_C04384(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    (void)C04410();
    start223(0x5eu);
    pushHalf223(first & 0xffffu);
    pushHalf223(second & 0xffffu);
    (void)Game_SoundEndCommand_C04224();
    return C04409();
}

// orig zettai 0x00210d78, mugen-1 0x0022a5a8, mugen-2 0x00212828, eigou-1 0x002372a8, eigou-2 0x0022b618; cluster C04288
// descriptive name: takes a block of `size` bytes (rounded up to 0x40) from the list of used sound memory blocks (0x14
// bytes each: address, size, next). The first gap between two blocks that fits exactly is taken, else the widest gap that
// is larger; the new block comes from the free list and is linked behind the block before the gap. Returns its address,
// -1 without a list or a free entry, -2 when no gap is found. Frame 0x20.
int32_t Common_AllocSoundBytes_C04288(uint32_t size)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    (void)C04410();
    const uint32_t blocks = kData_Ptr_SndBlocks_t223;
    const uint32_t list = load<uint32_t>(blocks);
    if (list == 0u)
    {
        say223(kData_Str_SndNoInitA_t223, sx223(list));
        say223(kData_Str_SndNoInitB_t223);
        (void)C04409();
        return -1;
    }
    const uint32_t used = load<uint16_t>(kData_Half_SndBlockCount_t223);
    if (used == load<uint32_t>(kData_Word_SndBlockLimit_t223))
    {
        say223(kData_Str_SndFullA_t223, sx223(list));
        say223(kData_Str_SndFullB_t223);
        (void)C04409();
        return -1;
    }
    size = (size + 0x3fu) & 0xffffffc0u;

    uint32_t address = 0u; // s1
    uint32_t before = 0u;  // t3
    uint32_t widest = 0u;  // t2
    int32_t seen = 0;
    uint32_t block = list; // a2
    uint32_t base = list;  // t0 on the first turn
    uint32_t last = list;  // a1: the end of the last block looked at
    int32_t limit = static_cast<int32_t>(used + 1u);
    if (limit != 0)
    {
        for (;;)
        {
            const uint32_t link = load<uint32_t>(block + 8u);
            const uint32_t end = load<uint32_t>(block) + load<uint32_t>(block + 4u);
            const uint32_t next = base + link * 20u;
            last = end;
            const uint32_t gap = load<uint32_t>(next) - end;
            if (gap == size)
            {
                before = block;
                address = end;
                break;
            }
            const uint32_t count = load<uint16_t>(kData_Half_SndBlockCount_t223);
            if (size < gap && widest < gap)
            {
                widest = gap;
                before = block;
                address = end;
            }
            ++seen;
            limit = static_cast<int32_t>(count + 1u);
            block = next;
            if (!(seen < limit))
                break;
            base = load<uint32_t>(blocks);
        }
    }
    if (address == 0u)
    {
        say223(kData_Str_SndFullA_t223, sx223(last));
        say223(kData_Str_SndNoRoom_t223);
        (void)C04409();
        return -2;
    }

    const uint32_t table = load<uint32_t>(blocks);
    const uint32_t freeWord = kData_Word_SndBlockFree_t223;
    const uint32_t index = load<uint32_t>(freeWord);
    const uint32_t count = static_cast<uint32_t>(load<uint16_t>(kData_Half_SndBlockCount_t223)) + 1u;
    const uint32_t entry = table + index * 20u;
    store<uint32_t>(freeWord, load<uint32_t>(entry + 8u));
    store<uint32_t>(entry + 4u, size);
    store<uint32_t>(entry, address);
    store<uint32_t>(entry + 8u, load<uint32_t>(before + 8u));
    store<uint32_t>(before + 8u, index);
    store<uint16_t>(kData_Half_SndBlockCount_t223, static_cast<uint16_t>(count));
    (void)C04409();
    return static_cast<int32_t>(address);
}
GA2_END_DISC_NS

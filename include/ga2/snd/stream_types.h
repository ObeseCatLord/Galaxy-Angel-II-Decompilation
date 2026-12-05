#pragma once
// MultiStream (STREAM.IRX, "MultiStream V7.2", RPC server 0x12345) data layouts, task A5a. Docs: docs/snd/STREAM.md.
//
// There is no debug build of this module: everything here was read from the release code (the Ghidra view of its one image, identical on all five discs)
// and checked against recorded traffic; names come from the module's own error strings (the original source's function names) where it has one, otherwise
// they are ours and the table in STREAM.md says so. A field nobody has seen used is `unk_<offset>` and the sizes and listed offsets are asserted.
//
// The module's memory is addressed here by its image offsets (the load address of the module is a parameter of the host driver): data starts at 0x1e9a0,
// bss ends at 0x2a950. The stream-channel array starts at 0x23150 (0x30 entries of 0x280 bytes).
#include <cstddef>
#include <cstdint>

namespace ga2::snd::stream
{
    // ---- the image -----------------------------------------------------------------------------------------------------------------------------------
    inline constexpr uint32_t kTextEnd = 0x1afc0;            // end of .text; .rodata (the strings) follows to 0x1e9a0
    inline constexpr uint32_t kDataBegin = 0x1e9a0;          // .data, then .bss
    inline constexpr uint32_t kImageEnd = 0x2a950;
    inline constexpr uint32_t kRequestBuffer = 0x1f2f0;      // the RPC server's receive buffer (sceSifRegisterRpc 4th argument), 2048 bytes
    inline constexpr uint32_t kRequestBytes = 0x800;
    inline constexpr uint32_t kReplyBuffer = 0x22260;        // what the RPC function returns: the 2048 bytes sent back to the EE
    inline constexpr uint32_t kReplyBytes = 0x800;
    inline constexpr uint32_t kChannelBase = 0x23150;
    inline constexpr uint32_t kChannelStride = 0x280;
    inline constexpr uint32_t kMaxChannels = 0x30;
    inline constexpr uint32_t kVersion = 72;                 // the EE passes 0x48 as the first halfword of every request ("IOP version = 7.2")

    // ---- request wire format -------------------------------------------------------------------------------------------------------------------------
    // A request is { s16 version(0x48), s16 count, message[count] }, message := { s16 id, s16 nwords, u16 words[nwords] }; 32-bit values are two words, high first.
    // The reply is the 2048 bytes at kReplyBuffer: only the poll (message 9) writes it, every other message leaves the previous content in place.
    struct MessageHeader
    {
        int16_t version;
        int16_t count;
    };
    static_assert(sizeof(MessageHeader) == 4);
    struct MessageEntry
    {
        int16_t id;
        int16_t nwords;
    };
    static_assert(sizeof(MessageEntry) == 4);

    // ---- tables kept in IOP heap memory --------------------------------------------------------------------------------------------------------------
    // The file table (message 35 allocates count * 0x28 bytes; the pointer is at image 0x1f26c, the count at 0x1ed38, the used count at 0x1ed40).
    struct FileEntry
    {
        uint32_t id;           // 0xffffffff: free slot
        uint32_t size;         // file size in bytes
        uint32_t default_offset;
        uint32_t play_offset;
        uint32_t play_size;
        uint32_t lsn;          // start sector on the disc, 0 for a host file
        uint32_t media;        // 0: host0:/atfile:, 1: cdrom0:
        uint32_t name;         // IOP pointer to the host file name (0 if none)
        uint8_t unk_20[2];
        uint8_t is_open;       // 1 after an ATWinMon / ioman open of a host file
        uint8_t unk_23;
        int32_t fd;            // ioman handle of a host file
    };
    static_assert(sizeof(FileEntry) == 0x28);
    static_assert(offsetof(FileEntry, size) == 4 && offsetof(FileEntry, lsn) == 0x14 && offsetof(FileEntry, name) == 0x1c);
    static_assert(offsetof(FileEntry, is_open) == 0x22 && offsetof(FileEntry, fd) == 0x24);
    // The spot-FX table (message 37 allocates count * 16 bytes; pointer at 0x1f2c0, count at 0x1ed3c).
    struct SpotFxEntry
    {
        uint32_t id;           // 0xffffffff: free
        uint32_t value;
        uint32_t play_offset;
        uint16_t flag;
        uint16_t unk_0e;
    };
    static_assert(sizeof(SpotFxEntry) == 0x10);

    // ---- the stream-to-EE reverse RPC ----------------------------------------------------------------------------------------------------------------
    // sceSifCallRpc(client 0x22b20 bound to server 0x12344321 on the EE, fno 0, send 0x221d0 (40 bytes), receive 0x22ae0 (64 bytes)). Sent once with word0 = 999 before
    // a chunk is DMA'd to the EE (kind 1) and once after it (word0 = channel, kind 0); kind 2 / 3 report a tray open / a read retry.
    struct EeDeliverySend
    {
        uint32_t channel_or_999;
        uint32_t total_bytes;      // bytes sent for this stream so far (before the chunk for 999, after it otherwise)
        uint32_t chunk_bytes;
        uint32_t kind;
        uint32_t ee_address;
        uint32_t sequence;
        uint32_t file_id;
        uint32_t unk_1c[3];
    };
    static_assert(sizeof(EeDeliverySend) == 0x28);

    // ---- the stream channel (STREAM.md section 3.3) --------------------------------------------------------------------------------------------------
#include "ga2/snd/stream_layout.inc"

    // ---- message ids (GA2_STREAM_MESSAGES: id, name, handler image offset (0 = inline in the dispatcher), tag V/I) ----------------------------------------
    enum Msg : int
    {
#define GA2_X(id, name, handler, tag) Msg_##name = id,
        GA2_STREAM_MESSAGES(GA2_X)
#undef GA2_X
    };
}

#pragma once
// SCREAM: the RPC wire format between the game's EE-side sound library and the sound driver, as the host-side driver
// (src/snd/scream) serves it. Hand-written, unlike scream_types.h: nothing in the module's type information describes
// these layouts, they are read off the driver's message parser and command handlers.
//
// Provenance marks used below:
//   [code]   read off the driver's code (the parser and the handler named in the comment)
//   [trace]  seen in an RPC trace of the reference (call sizes and previews)
//   [inferred] concluded from the two; not seen executing with that content
//
// Every word is a little-endian 32-bit integer; an argument block is a whole number of words.
#include "ga2/snd/scream_types.h"

namespace ga2::snd::scream
{
    // ---- servers -------------------------------------------------------------------------------------------------
    inline constexpr uint32_t kSidCommand = 0x00123456u;   // [code] snd_StartEEMessaging; fno = command id (SlCommand)
    inline constexpr uint32_t kSidLoader = 0x00123457u;    // [code] snd_StartEELoaderMessaging; fno = LoaderFn

    inline constexpr uint32_t kReceiveBufferBytes = 4096;  // [code] start(): IOP buffer the RPC data lands in
    inline constexpr uint32_t kReturnBufferBytes = 1056;   // [code] start(): 264 words
    inline constexpr uint32_t kMaxBatchReplies = 262;      // [inferred] kReturnBufferBytes / 4 - 2; the EE can queue more (see below), the driver does not check

    enum LoaderFn : uint32_t     // [code] snd_EELoaderMessageParser
    {
        kLoaderLoadBank = 2,         // data: {s32 file_offset; char name[]}                 -> bank pointer or 0
        kLoaderLoadBankByLoc = 3,    // data: {s32 sector; s32 file_offset}                  -> bank pointer or 0
        kLoaderBankLoadFromEE = 59,  // data: {u32 ee_address}                               -> bank pointer or 0
        kLoaderBankLoadFromIOP = 60, // data: {u32 iop_address}                              -> bank pointer or 0
    };
    // Loader completion [code, EE client]: the EE stores -1 in its 4-byte reply word before the call and treats the call as complete when the
    // word is no longer -1; a host loader must write the word (a bank pointer or 0), never -1.

    // ---- command RPC (kSidCommand) ----------------------------------------------------------------------------
    // A call with fno != SL_COMMAND_BATCH carries the argument block of that one command. A call with fno ==
    // SL_COMMAND_BATCH (50) carries SndCommandBuffer: num_commands, then num_commands entries, each
    // SndCommandEntry{command, size} followed by `size` bytes of arguments. [code] snd_CMD_SL_COMMAND_BATCH: the
    // parser rounds `size` up to a multiple of 4 before stepping to the next entry. The reference traffic is single-command
    // batches only [trace].
    //
    // Reply, both forms [code snd_EEMessageParser, snd_CMD_SL_COMMAND_BATCH]: the driver owns one return buffer of
    // kReturnBufferBytes. Word 0 is -1 (set once at start). A write cursor starts at word 1 and advances one word per
    // command (batch) or stays (direct call); a command that returns something stores one word at the cursor, a
    // command that returns nothing leaves the word as it was (the buffer is not cleared between calls). After the
    // last command the word behind the last reply slot is set to -1. The EE asks for as many bytes as it wants back
    // (12 in every traced call, i.e. {-1, reply of command 1, -1}).
    //
    // The EE side [code: the game's client library, read from the EE executable's decompilation] zeroes word 0 and word
    // n+1 of its receive buffer before a batch call (recv size = n*4 + 8) and treats the batch as complete when
    // sceSifCheckStatRpc says idle AND both words are -1; it then calls the callback stored with command i (if any)
    // with word i+1. So a host implementation must write both marks, and must answer a batch of any n (the EE buffer
    // holds up to ~500 small commands; the driver's 262-word return buffer would overflow past that).
    inline constexpr int32_t kReplyMark = -1;

    // ---- per-command argument blocks (word layouts) ------------------------------------------------------------
    // Direct calls and entries inside a batch use the same block. "reply" is the word stored at the reply slot.

    struct ArgsInit                // SL_INIT (0), direct. [code] msg[0] -> gEEStatusAddr, msg[1] -> snd_StartSoundSystemEx(flags). [trace] {EE address, 0}
    {
        uint32_t ee_status_addr;   // only snd_SetCDSifReg reads it (CD status to the EE, disc-file loads); EE-side banks never touch it [code]
        uint32_t flags;
    };
    static_assert(sizeof(ArgsInit) == 8);

    struct ArgsUnloadBank          // SL_UNLOADBANK_A (4); reply: 0 always [code]
    {
        IopPtr<SFXBlock> bank;
    };
    static_assert(sizeof(ArgsUnloadBank) == 4);

    struct ArgsSetMasterVol        // SL_SETMASTERVOL_A (6); no reply [code]. [trace] which = 0..14 (volume groups), vol = 0x319
    {
        int32_t which;
        int32_t vol;
    };
    static_assert(sizeof(ArgsSetMasterVol) == 8);

    struct ArgsSetPlaybackMode     // SL_SETPLAYBACKMODE_A (8) [code]; [trace] mode = 0
    {
        int32_t mode;
    };
    static_assert(sizeof(ArgsSetPlaybackMode) == 4);

    struct ArgsPlaySound           // SL_PLAYSOUND (13); reply: handle, 0 when nothing started [code]
    {
        IopPtr<SFXBlock> bank;     // -1: the most recently loaded bank; 0: nothing plays (reply 0) [code snd_PlaySoundVolPanPMPB]
        int32_t sound;             // index in the bank
        int32_t vol;
        int32_t pan;
        int32_t pitch_mod;         // only the low 16 bits are used (lh) [code]
        int32_t pitch_bend;        // same
    };
    static_assert(sizeof(ArgsPlaySound) == 24);       // [trace] 32-byte call = 4 count + 4 entry + 24

    struct ArgsHandle              // SL_PAUSESOUND (15), SL_CONTINUESOUND (16), SL_STOPSOUND (17): no reply;
    {                              // SL_SOUNDISSTILLPLAYING (21): reply = the handle itself while it is playing, 0 when not (-1 for -1) [code, trace]
        uint32_t handle;           // see SoundHandle below
    };
    static_assert(sizeof(ArgsHandle) == 4);

    struct ArgsStopAllSounds       // SL_STOPALLSOUNDS (20): no arguments, no reply [code]
    {
    };

    struct ArgsIsSoundALooper      // SL_ISSOUNDALOOPER (22); reply: int (nonzero when the sound loops) [code]
    {
        IopPtr<SFXBlock> bank;
        int32_t sound;
    };
    static_assert(sizeof(ArgsIsSoundALooper) == 8);

    struct ArgsSetSoundParams      // SL_SETSOUNDPARAMS (29); reply: the handle when it is playing (the parameters are applied), 0 when not [code, trace]
    {
        uint32_t handle;
        uint32_t mask;             // which of the four values below to apply [inferred from snd_SetSoundParams' parameter name]
        int32_t vol;
        int32_t pan;
        int32_t pitch_mod;
        int32_t pitch_bend;
    };
    static_assert(sizeof(ArgsSetSoundParams) == 24);

    struct ArgsGetVoiceAlloc       // SL_GETVOICEALLOC (39); reply: bit i set when voice (core * 24 + i) has a nonzero
    {                              // status (allocated, playing or hard-locked), i in 0..23 [code]
        int32_t core;              // 0 or 1 [trace: alternately]
    };
    static_assert(sizeof(ArgsGetVoiceAlloc) == 4);

    struct ArgsSramMarkUsed        // SL_SRAMMARKUSED (45), direct; reply: UInt32 location marked [code]. [trace] (0x5010, 0x20180), (0x1c0000, 0x40000)
    {
        uint32_t loc;              // byte address in sound RAM
        uint32_t size;
    };
    static_assert(sizeof(ArgsSramMarkUsed) == 8);

    struct ArgsSetPanMode          // SL_SETPANMODE (55) [code]; [trace] mode = 1
    {
        int32_t mode;
    };
    static_assert(sizeof(ArgsSetPanMode) == 4);

    struct ArgsStopAllSoundsInGroup   // SL_STOPALLSOUNDSINGROUP (66): no reply [code]
    {
        uint32_t groups;           // bit mask of volume groups: a sound stops when (1 << its VolGroup) & groups [code snd_StopAllSoundsInGroup]
    };
    static_assert(sizeof(ArgsStopAllSoundsInGroup) == 4);

    struct ArgsHardLockVoices      // SL_HARDLOCKVOICES (70): no reply [code]. [trace] (0x3f, 0): voices 0-5 of core 0
    {
        uint32_t core0;            // bit i: voice i of core 0 gets status 3 and is never allocated by the driver
        uint32_t core1;
    };
    static_assert(sizeof(ArgsHardLockVoices) == 8);

    // SL_RESOLVEBANKS (5), direct, no arguments, no reply [code]: snd_ResolveBankXREFS.

    // ---- sound handle ---------------------------------------------------------------------------------------------
    // [code snd_FindFreeHandler, snd_ActivateHandler, snd_CheckHandlerStillActive] The value returned by SL_PLAYSOUND:
    //   bits 0-15  generation of the handler slot (starts at 1 when the handlers are initialised and is incremented at every use, wraps at 16 bits:
    //              the first handle of a slot has generation 2 [trace: 0x85000002])
    //   bits 16-23 slot index in the 64-entry block-sound-handler table
    //   bits 24-30 handler type: 5 for block sounds
    //   bit 31     set when the handler is activated (the driver sets it when the sound has started)
    // A handle is valid when the slot's stored value equals it exactly.
    // [code, trace: the recordings of a fixed reference (zettai title, eigou-1 battle) hold 217 PLAYSOUNDs with handles of this form]
    inline constexpr uint32_t kSoundHandleActive = 0x80000000u;
    inline constexpr uint32_t kSoundHandleTypeBlock = 5;

    constexpr uint32_t makeSoundHandle(uint32_t generation, uint32_t slot)
    {
        return kSoundHandleActive | (kSoundHandleTypeBlock << 24) | ((slot & 0xffu) << 16) | (generation & 0xffffu);
    }

    // ---- bank file (what BANKLOADFROMEE brings) -------------------------------------------------------------------------
    // [code snd_ReadBank] A bank image starts with a FileAttributes header read as 32 bytes: type must be 3, then
    // num_chunks, then LocAndSize where[]: chunk 0 holds the SFXBlock and its tables (a block with the "SBlk" magic and a
    // version below 2 is rejected, error 113), chunk 1 (optional, present when where[1].size != 0) holds the sample data
    // that goes to sound RAM in pieces. With num_chunks == 3 the chunk-0 buffer is used from offset 4 [code; meaning of that unknown]. After chunk 0 is read the driver adds the chunk's own base
    // address to FirstSound and FirstGrain (the stored values are offsets), sets bit 0 of Flags, and (with sample data)
    // EndBankTransfer fixes the sample references. A failed memory allocation prints "SCREAM Error: cause 15" and
    // returns 0.
    inline constexpr uint32_t kBankFileType = 3;
    inline constexpr uint32_t kBankMagicSBlk = 0x6b6c4253u;    // 'S','B','l','k' read as a little-endian word
    static_assert(sizeof(FileAttributes) == 16);              // header + one where[]; the file header is 32 bytes (three entries)

}   // namespace ga2::snd::scream

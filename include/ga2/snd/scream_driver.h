#pragma once
// SCREAM (989snd v2.0.3) as host code: the state and entry points of the driver. Task A2 translated bank loading from EE memory, the
// sound-RAM allocator and block unloading; task A3a the command layer (the RPC batch dispatcher, the return buffer, the handlers of the 18
// commands of the observed traffic) and the state they own. Task A4b added the sound tick and the voice allocator (stick.c, valloc.c, the rest
// of init.c's tick installer, my_rand.c; src/snd/scream/{valloc,stick,my_rand}.cpp); handlers, grains, effects, LFOs and duckers (A3b: src/snd/scream/{sndhand,blocksnd,lfo,volume,reverb}.cpp) are the host's own engine by default (DriverOptions::hostEngine) and reach the
// allocator through the public voice API below; with hostEngine = false the engine is the EngineSeams (the A3a / A4b comparison tools and tests).
//
// Provenance. The code is translated from the module's debug build (SCREAM_D, -O0, names and types) and every translated function
// carries its debug name and the .text offset of its counterpart in the release module SCREAM.IRX, the module the game runs
// (release offsets are the ones of scream-design.md's appendix). The release code was read in full for snd_ReadBank, snd_BankTransfer,
// snd_EndBankTransfer and snd_SRAMInitMalloc, and its error causes and constants were checked for the rest; the translation as a whole is
// verified by running the same bank loads through the real module (tests/snd/replay.cpp, docs/snd/EVENTLOG.md sections 5 and 7).
// Marks used in the sources:
//   [code]        read off SCREAM_D's instructions (and checked against the release module where said)
//   // UNVERIFIED: the path is not exercised by any recorded bank load (the comparison tool's coverage report lists them)
//   // SEAM:       the original calls into code of a later task; the host call goes through a hook that throws when it would be reached
//
// Execution model: single-threaded and synchronous (scream-design.md sections 4, 7). The loader runs to completion inside the call;
// the SPU transfer finishes before libsd's VoiceTrans returns and calls the transfer callback inline, so "wait for the transfer"
// is a check. Interrupt suspend/resume (CpuSuspendIntr pairs) has no counterpart; semaphores are counters.
#include "ga2/snd/host.h"
#include "ga2/snd/iop_arena.h"
#include "ga2/snd/scream_types.h"

#include "ga2/snd/scream_rpc.h"

#include <array>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace ga2::snd::scream
{
    // Error causes the translated functions report through snd_ShowError (`SCREAM Error: cause N -> a1, a2, a3, a4`).
    struct ErrorRecord
    {
        int32_t cause;
        uint32_t a1, a2, a3, a4;
    };

    // Input to the command server that the original would read garbage for (an argument block shorter than the command's words, a command id outside
    // the table, a batch that runs past its data): the host refuses it instead.
    struct ProtocolError : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    struct DriverOptions
    {
        // Called for every error the driver reports (the original prints the line with printf). May be empty; errors() always records.
        std::function<void(const ErrorRecord &)> errorSink;
        // The reference port's loads all failed with cause 15 because sysmem refused every high allocation (scream-design.md
        // section 0). With this set, gAllocProc(use = 1) returns 0 for the chunk-0 buffer, reproducing that behaviour for a
        // comparison against the unfixed reference. Test/diagnostic use only.
        bool failHighAllocations = false;
        // Upper bound for one piece of a bank's sample data (the original's piece is the largest free IOP block, so its size
        // depends on IOP memory use; 0 = whatever the arena offers). The sound-RAM result does not depend on it; the number
        // of libsd transfers does.
        uint32_t maxTransferPiece = 0;
        // The IOP cycle counter (36,864,000 per second) read where the original starts its tick timer (snd_InstallSoundTick); the tick grid is
        // anchored there. Empty: the anchor is 0.
        std::function<uint64_t()> iopCycles;
        // Task A3b: true (the default) = the sound engine behind the commands (handlers, grains, effects, LFOs, duckers, the volume maker, the tick's
        // parts) is the host's own translation; false = it is the seams of `Driver::engine` (an absent seam throws Unsupported). The seams are what
        // the A3a / A4b comparison tools and their tests install.
        bool hostEngine = true;
    };

    class Driver
    {
    public:
        using Options = DriverOptions;

        Driver(IopArena &arena, EeMemory &ee, SdApi &sd, Options options = {});
        Driver(const Driver &) = delete;
        Driver &operator=(const Driver &) = delete;

        // ---- loader.c ---------------------------------------------------------------------------------------------------
        // snd_InitLoader [release 0x6d9c]: transfer semaphore, empty block list, default allocators.
        void initLoader();
        // snd_BankLoadFromEEEx [release 0x7e84]: load the bank image at `eeAddress`. spuLoc/spuSize: non-zero places the samples at a
        // fixed sound-RAM address instead of allocating (0, 0 in every observed call). Returns the block pointer, 0 on failure.
        IopPtr<SFXBlock> bankLoadFromEE(uint32_t eeAddress, uint32_t spuLoc = 0, uint32_t spuSize = 0);
        // snd_EELoaderMessageParser [release 0x1264] for the loader server (kSidLoader): the reply word for `fno`.
        // fno 59 is served; 2, 3 and 60 (disc file / IOP image loads, never sent by the game) throw Unsupported; any other fno
        // replies 0 like the original.
        uint32_t loaderMessage(uint32_t fno, const uint8_t *data, uint32_t size);
        // snd_UnloadBank [release 0x7f9c] / snd_UnloadBlock [0x7fbc]: error 22 when `block` is not in the list.
        void unloadBank(IopPtr<SFXBlock> block);
        // snd_BlockLoaded [release 0x804c]
        bool blockLoaded(IopPtr<SFXBlock> block) const;
        // snd_ResolveBankXREFS [release 0x87bc]: sets Flags bit 1 of every loaded block.
        void resolveBankXREFs();
        // snd_SetExternSPUMemTransFunc [release 0x847c]: STREAM installs its own sound-RAM transfer function and a semaphore it
        // signals when done (here: signalExternTransferDone). // UNVERIFIED: not set in the harness; set by the game when STREAM loads.
        using ExternTransFunc = std::function<int32_t(const void *data, uint32_t spuAddress, uint32_t size)>;
        void setExternSPUMemTransFunc(ExternTransFunc func, int32_t semaphore);
        void signalExternTransferDone() { ++m_externSemaCount; }

        // The bank-loaded / bank-unloaded monitor (g989Monitor->bnk_load(block, 1 or 0)); empty = no monitor module (the game has none).
        std::function<void(IopPtr<SFXBlock>, int32_t loaded)> bankMonitor;

        // ---- sram.c: sound-RAM allocator ----------------------------------------------------------------------------------
        // snd_SRAMInitMalloc [release 0xb5fc]: the whole of [0x5010, 0x200000) (as the module computes it) becomes one free node.
        void sramInitMalloc();
        // snd_SRAMMalloc [release 0xb64c]: best fit; 0 when nothing fits (error 32). Sizes are rounded up to 64 bytes.
        uint32_t sramMalloc(uint32_t size);
        // snd_SRAMFree [release 0xb844]
        void sramFree(uint32_t loc, uint32_t size);
        // snd_SRAMMarkUsed [release 0xb9b4]: removes [loc, loc + size) from the free space; returns loc, 0 when it is not free (error 35).
        uint32_t sramMarkUsed(uint32_t loc, uint32_t size);
        // The free nodes as (loc, size), ascending by loc (for tests and the comparison tool).
        std::vector<std::pair<uint32_t, uint32_t>> sramFreeRanges() const;
        // The allocator's raw state (gSRAMFreeNodeStorage address and its 129 nodes live in the arena, gSRAMFreeListHead, gSRAMFreeNodesInUse).
        uint32_t sramStorageAddress() const { return m_sramStorage; }
        IopPtr<sSRAMNode_tag> sramFreeListHead() const { return m_sramFreeListHead; }
        int32_t sramFreeNodesInUse() const { return m_sramFreeNodesInUse; }

        // ---- sndhand.c / stick.c seams (later tasks) ----------------------------------------------------------------------------
        // snd_StopAllHandlersForSound [release 0xb1b0, A3b]: stops every handler playing `sfx`. With the host engine (the default) the driver's own
        // stopAllHandlersForSoundImpl runs when this hook is empty; with `hostEngine = false` and no hook, unloading a bank while `activeHandlers` is
        // non-zero throws Unsupported (the seam tests set it).
        std::function<void(IopPtr<SFX>, int32_t silence)> stopAllHandlersForSound;
        int32_t activeHandlers = 0;
        // snd_LockMasterTick / snd_UnlockMasterTick [stick.c, release 0xbe78 / 0xbe90]: a counter. The tick handler looks at it (and at the voice
        // allocator's lock): while either is held a timer fire only counts itself in gTickAttentionNeeded and returns; the next fire catches up.
        // Unlock does not run the tick (DV-110: scream-design.md section 4 had it wrong).
        void lockMasterTick();
        void unlockMasterTick();
        int32_t masterTickLockCount() const { return m_lockMasterTick; }


        // ---- valloc.c, stick.c, my_rand.c: the voice allocator and the sound tick (task A4b) -----------------------------------------
        // The voice API handlers and grains call (A3b) and the tick the host schedules. Every function names its SCREAM_D name; addresses are in
        // valloc.cpp / stick.cpp. Voices are numbered 0..47 (core = voice / 24, voice in core = voice % 24).
        // snd_AllocateVoice [release 0xc9e8]: a free voice of the group's range (status 2, tick and priority set), else the voice of lowest priority
        // (oldest on a tie) when it is not above `priority`, below 126 and not hard-locked (its owner is told, message 1), else -1.
        int32_t allocateVoice(int32_t volGroup, int32_t priority);
        // snd_AllocateNoiseVoice [0xc840]: the same, but for the voice that makes noise on its core (one per core, lowest priority gives way).
        int32_t allocateNoiseVoice(int32_t volGroup, int32_t priority);
        // snd_StartVAGVoice [0xcc70]: programs a voice from its record (the caller has filled Tone, Owner, OwnerProc, StartNote, StartFine, Volume,
        // Current_PB, Current_PM) and queues the key-on for the next tick. `noise`: noise generator instead of the sample.
        void startVAGVoice(int32_t voice, bool noise);
        // snd_KeyOffVoicesEx [0xd744] / snd_SilenceVoicesEx [0xd8a4]: key off (release phase) or silence (volume 0, freed) the voices in the masks.
        // `doOwnerProc`: tell the owners (message 3).
        void keyOffVoicesEx(const VoiceFlags &voices, bool doOwnerProc);
        void silenceVoicesEx(const VoiceFlags &voices, bool doOwnerProc);
        // snd_PauseVoicesOwnedWithOwner [0xdb2c] / snd_UnPauseVoicesOwnedWithOwner [0xddc0]: zero the volumes and pitch of the voices an owner has /
        // set them again from the records.
        void pauseVoicesOwnedWithOwner(IopPtr<GenericSoundHandler> owner);
        void unPauseVoicesOwnedWithOwner(IopPtr<GenericSoundHandler> owner);
        // snd_HardLockVoices [0x179f4, release 0xc4cc] (the HARDLOCKVOICES command; A3a) and snd_SetGroupVoiceRange [0x17948, release 0xc..]: which
        // voices a volume group may use (min clamped to 0, max to 47). The command that calls the second (SETGROUPVOICERANGE) is not translated.
        void hardLockVoices(uint32_t core0, uint32_t core1);
        void setGroupVoiceRange(int32_t group, int32_t min, int32_t max);
        // snd_KeyOffVoice [0xd644] (called by the tick for a voice that has stopped sounding), snd_MarkVoiceFree [0xe16c], snd_GetVoiceAge [0xd598]
        void keyOffVoice(uint32_t voice);
        void freeVoice(uint32_t voice) { markVoiceFree(voice); }
        uint32_t voiceAge(uint32_t voice);
        // snd_LockVoiceAllocator [0xc528] / snd_UnlockVoiceAllocator [0xc5e8]: `block` true waits for the lock (the host cannot wait: it is an error
        // when the lock is held), false polls (returns false when it is held).
        bool lockVoiceAllocator(bool block);
        void unlockVoiceAllocator();
        // snd_PS1Note2Pitch [0xdf74] and snd_PitchBendTone [0xe014]: the SPU pitch register for a tone's note, and the note and fine value a pitch
        // bend and modifier make of it.
        uint16_t ps1Note2Pitch(int8_t centerNote, int8_t centerFine, uint16_t note, int16_t fine);
        static void pitchBendTone(const Tone &tone, int32_t pb, int32_t pm, int32_t note, int32_t fine, int32_t &newNote, int32_t &newFine);
        // The voice owners' callbacks (VoiceAttributes::OwnerProc is an index into this table, as IopFn in the structures is): proc(voice, owner,
        // message) with message 1 = the voice is taken away, 2 = it has finished, 3 = it is keyed off. A3b registers snd_SFXOwnerProc.
        using OwnerProc = std::function<void(int32_t voice, IopPtr<GenericSoundHandler> owner, int32_t message)>;
        IopFn registerOwnerProc(OwnerProc proc);
        // snd_GetTick / snd_SetTick [stick.c, release 0xc1a8]: the tick counter (sTick), 240 ticks per second of IOP time.
        uint32_t tick() const { return m_tick; }
        static constexpr uint32_t kTickRate = 240;   // snd_GetTickRate
        static constexpr uint64_t kTickCycles = 36864000ull / kTickRate;   // 153,600 IOP cycles = 200 SPU frames
        // snd_SoundTickHandler [stick.c, 0x16fbc, release 0xbed8]: one timer fire (what the tick thread runs). Returns 0. While the master tick or
        // the voice allocator is locked it only counts the fire; the next fire runs the work of the fires it missed (once per counted fire).
        int32_t soundTickHandler();
        // The two halves of it (the comparison tool puts a command that the real driver ran in between at the right place): tickEnter() counts the fire and looks at
        // the playing voices and says whether the body has to run (not when a lock defers the fire); tickBodies() runs the body once for every counted fire.
        bool tickEnter();
        void tickBodies();
        bool tickBodyStep();   // one of the four stages of the body: see stick.cpp
        // The installed tick's timeline (snd_InstallSoundTick): the IOP cycle of the call, from DriverOptions::iopCycles (0 without it). The host
        // fires the tick at anchor + n * kTickCycles; advanceTicks does that: for every boundary up to `iopCycleNow` it calls `before(boundary)`
        // (the owner steps the SPU there) and then the handler. Does nothing before the tick is installed.
        uint64_t tickAnchor() const { return m_tickAnchor; }
        uint64_t ticksFired() const { return m_tickFires; }
        void advanceTicks(uint64_t iopCycleNow, const std::function<void(uint64_t boundary)> &before = {});
        // snd_RandInit / snd_RandomUInt16 [my_rand.c, release 0x8ea8 / 0x8fbc]: the sound system's random numbers (R250 over a 15-bit LCG).
        void randInit(uint16_t seed);
        uint16_t randomUInt16();
        // The 48 voice records and what the allocator and the tick keep about them (valloc.c, stick.c globals), for tests and the comparison tool.
        VoiceAttributes voiceRecord(uint32_t voice);
        void setVoiceRecord(uint32_t voice, const VoiceAttributes &record);
        uint8_t autoFreeState(uint32_t voice) const { return m_valloc.autoFreeState.at(voice); }
        int32_t tickAttentionNeeded() const { return m_valloc.tickAttentionNeeded; }
        int32_t noiseOwnerVoice(uint32_t core) const { return m_valloc.noiseOwnerVoice.at(core); }
        int32_t noiseOwnerPriority(uint32_t core) const { return m_valloc.noiseOwnerPriority.at(core); }
        void setNoDirectSound(int32_t value) { m_valloc.noDirectSound = value; }

        // ---- 989snd.c: the command layer (task A3a) ---------------------------------------------------------------------------------
        // snd_EEMessageParser [SCREAM_D 0x2160, release 0x1178] for the command server (kSidCommand): runs command `fno` (50 = a batch) on
        // the argument block `data` and returns the driver's return buffer, which is persistent (scream_rpc.h): word 0 is -1, a command that
        // returns something stores one word at its slot, one that returns nothing leaves the slot as an earlier call left it, the word behind
        // the last slot is -1; the EE copies the first n * 4 + 8 bytes. The pointer is valid until the next call. Throws ProtocolError for
        // input the original would read garbage from (short argument block, command id outside the table), Unsupported for a command
        // that is not translated (scream_rpc.h lists the ones that are) or whose engine seam is not installed.
        const int32_t *commandMessage(uint32_t fno, const uint8_t *data, uint32_t size);
        // The return buffer's current words (for tests and tools).
        const std::vector<int32_t> &returnBuffer() const { return m_returnBuffer; }
        // 989snd.c's `gCommandFunc` table: the command's name ("" outside 0..70) and whether it is translated.
        static const char *commandName(int32_t command);
        static bool commandTranslated(int32_t command);

        // ---- the sound engine behind the commands: seams of tasks A3b (handlers, grains) and A4b (voices, tick) ---------------------------
        // What snd_PlaySFXWithStruct hands over once it has checked the sound, applied the defaults and worked out the volume: the rest of the
        // function (snd_StopAllHandlersForSound ... snd_ActivateHandler: the handler, the first grains, the voices) is the engine's.
        struct BlockSoundRequest
        {
            IopPtr<SFXBlock> bank;
            IopPtr<SFX> sfx;
            int32_t sound = 0;           // index in the bank
            int16_t origVol = 0;         // the volume asked for, or the sound's own (the original's local F16)
            int16_t origPan = 0;         // F18
            int32_t volScale = 0;        // F40: the request's volume multiplier (1024 = unity)
            int32_t scaledVol = 0;       // F20: (origVol * volScale) >> 10, at most 127
            int32_t pan = 0;             // F44: the request's pan, or the sound's own when none was given (-1, -2)
            int16_t pitchMod = 0;        // F48
            int16_t pitchBend = 0;       // F50
            uint32_t mask = 0;           // SndPlayParams.mask: which of the request's fields were given (bit 31: do not stop the sound's other instances)
            uint8_t reg[4] = {0, 0, 0, 0};   // SndPlayParams.reg (used when mask bit 6 is set)
        };
        // Every member empty = the engine part is not translated yet: reaching it throws Unsupported (never a success value).
        struct EngineSeams
        {
            // snd_PlaySFXWithStruct from `snd_StopAllHandlersForSound` on [release 0x3600, A3b]: returns the sound handle, 0 when nothing plays.
            std::function<uint32_t(const BlockSoundRequest &)> startBlockSound;
            // snd_StopHandlerPtr(handler, a, b) [0x14944], snd_PauseHandlerPtr(handler, a) [0x1447c], snd_ContinueHandlerPtr(handler, a) [0x14514]
            std::function<void(IopPtr<GenericSoundHandler>, int32_t, int32_t)> stopHandlerPtr;
            std::function<void(IopPtr<GenericSoundHandler>, int32_t)> pauseHandlerPtr, continueHandlerPtr;
            // snd_StopAllSounds [0x14818] and snd_StopAllSoundsInGroup [0x14684]: walk the active-sound list (A3b) and silence voices (A4b)
            std::function<void()> stopAllSounds;
            std::function<void(uint32_t groups)> stopAllSoundsInGroup;
            // snd_SetSoundParams [0x11adc] after the handler lookup: snd_SetSoundVolPan, snd_AutoPan, snd_SetSoundPitchModifier, snd_SetSoundPitchBend
            std::function<void(IopPtr<GenericSoundHandler>, uint32_t mask, int32_t vol, int32_t pan, int16_t pitchMod, int16_t pitchBend)> setSoundParams;
            // snd_InstallSoundTick [0xcc94]: timer and thread of the sound tick. Optional: without it the driver only records that the tick
            // would be running (tickInstalled()); the tick work is A4b's.
            std::function<int32_t()> installSoundTick;
            // The parts of one tick that are A3b's, called by snd_SoundTickHandler in the original's order, once per counted tick:
            // snd_UpdateHandlers [0x14d8c, release 0xb294] (grains and effects: the calls into the voice API below come from here),
            // snd_CheckVerb [0x13514, 0xa548], snd_HandleLFOs [0x3a20, 0x2108], snd_CheckDuckers [0x1d998, 0xf080] (every fourth tick).
            // Not installed: the tick throws Unsupported, it does not skip the step.
            std::function<void()> updateHandlers, checkVerb, handleLFOs, checkDuckers;
            // The user tick callbacks (gTickCallbacks, snd_AddUserTickCallback is not translated: the list stays empty); a callback is called with
            // the tick number.
            std::function<void(IopFn, uint32_t tick)> userTickCallback;
            // Instrumentation for the comparison tool only (empty in the game): called at the points of one tick body where another thread of the real
            // driver may have run: "body" (before sTick advances), "stop" (before the key-offs are written), "start" (before the key-ons are written).
            std::function<void(const char *)> tickPhase;
            // Instrumentation for the comparison tool only (task A3b): called before the host's own engine makes a call into the voice allocator that
            // the real driver's trace watches (the outermost one: "lockmt", "unlockmt", "lockva", "unlockva", "alloc", "allocn", "start", "keyoffex",
            // "silence", "pause", "unpause" with the call's first two arguments), and after it with its result.
            std::function<void(const char *name, uint32_t a0, uint32_t a1)> apiEnter;
            std::function<void(const char *name, uint32_t result)> apiExit;
            // snd_StopAllSounds waits for the tick thread (DelayThread 33 ms) while handlers are still active; the host is synchronous: when this
            // hook is empty and a handler is still active the call throws Unsupported, otherwise the hook is called (the owner of the clock may run ticks).
            std::function<void()> delayThread;
        };
        EngineSeams engine;
        // snd_StartSoundSystemEx reached snd_InstallSoundTick successfully (gTickMode == 1)
        bool tickInstalled() const { return m_tickMode == 1; }

        // ---- state of the engine that the commands read and write (valloc.c, sndhand.c, vol.c, pantable.c, init.c) --------------------
        // The 48 voices and 64 block-sound handlers live in the arena with the module's layout (VoiceAttributes, BlockSoundHandler), allocated
        // on first use (the original has them as .bss). Addresses are arena addresses.
        static constexpr uint32_t kNumVoices = 48, kVoicesPerCore = 24, kNumHandlers = 64, kNumVolumeGroups = 32;
        uint32_t voiceAddress(uint32_t voice);
        uint32_t handlerAddress(uint32_t slot);
        // snd_GetVoiceStatus [valloc.c, SCREAM_D 0x19d80, release 0xd5fc]
        uint32_t voiceStatus(uint32_t voice);
        int32_t masterVolume(uint32_t group) const { return m_masterVol.at(group); }          // gMasterVol[32]
        int32_t groupDuckMultiplier(uint32_t group) const { return m_groupDuckMult.at(group); }   // gGroupDuckMult[32]
        void setGroupDuckMultiplier(uint32_t group, int32_t value) { m_groupDuckMult.at(group) = value; }   // the ducker (A3b/A4b) writes it
        uint32_t playbackMode() const { return m_playbackMode; }                              // gStereoOrMono
        int32_t panTableId() const { return m_panTable; }                                     // gPanTable: 1 = gPanTable1, 2 = gPanTable2
        uint32_t noTouchVoices(uint32_t core) const { return m_valloc.noTouchVoices[core & 1u]; }   // gNoTouchVoices
        int32_t lastError() const { return m_errors.empty() ? 0 : m_errors.back().cause; }
        // The voice allocator's globals (valloc.c); A4b extends their use.
        struct VoiceAllocatorState
        {
            uint32_t externVoices[2]{}, reverbVoices[2]{}, awaitingKeyOn[2]{}, awaitingKeyOff[2]{}, noTouchVoices[2]{}, keyedOnVoices[2]{},
                keyedOffVoices[2]{};
            IopPtr<VoiceAttributes> playingListHead{0};
            std::array<int32_t, 2> noiseOwnerPriority{-1, -1}, noiseOwnerVoice{-1, -1};
            VoiceRange voiceRanges[16]{};
            std::array<uint8_t, kNumVoices> autoFreeState{};
            int32_t tickAttentionNeeded = 0, voiceAllocationBlocked = 0, voiceAllocatorInUse = 0;
            int32_t reverbMode = 0;
            int32_t noDirectSound = 0;   // gNoDirectSound (a command sets it; the module starts with 0)
        };
        const VoiceAllocatorState &voiceAllocator() const { return m_valloc; }
        // The sound engine's scalar and small-table globals (task A3b), as copies, for the comparison tool: the module's gActiveLFOs ... r250_buffer. The
        // tables that live in the arena (handlers, voices, effects) are read through the arena.
        struct EngineGlobals
        {
            uint32_t activeLFOs = 0;                 // an arena address of an LFOTracker (0: none)
            int32_t numLFOsInUse = 0;
            std::array<int8_t, 32> blockGlobalReg{};
            std::array<DuckerDef, 4> duckers{};
            std::array<int32_t, kNumVolumeGroups> masterVol{}, groupDuck{};
            uint32_t playbackMode = 0;
            int32_t panTable = 0;
            std::array<int16_t, 2> reverbDepthL{}, reverbDepthR{};
            std::array<int32_t, 2> awaitingReverbChange{}, awaitingReverbChangeTick{};
            std::array<std::array<int16_t, 28>, 2> verbFX{};
            int16_t r250Index = 0;
            std::array<uint16_t, 250> r250Buffer{};
            uint32_t tick = 0;
            int32_t lockMasterTick = 0;
            uint32_t activeHead = 0, activeTail = 0, blockListHead = 0;
            uint32_t effectTable = 0;                // arena address of gBasicEffect[0]
        };
        EngineGlobals engineGlobals();
        // snd_StartSoundSystemEx [init.c, SCREAM_D 0xc9b0, release 0x6780] (what the INIT command runs). -1: already running; else 0.
        int32_t startSoundSystemEx(uint32_t flags);
        uint32_t eeStatusAddress() const { return m_eeStatusAddr; }   // gEEStatusAddr (INIT's first word)
        // sndhand.c's list of active handlers (linked through GenericSoundHandler.next): A3b maintains it
        IopPtr<GenericSoundHandler> activeSoundListHead() const { return m_activeSoundListHead; }
        IopPtr<GenericSoundHandler> activeSoundListTail() const { return m_activeSoundListTail; }

        // ---- state for tests and tools -------------------------------------------------------------------------------------------
        IopPtr<SFXBlock> blockListHead() const { return m_blockListHead; }
        int32_t lastLoadError() const { return m_lastLoadError; }
        const std::vector<ErrorRecord> &errors() const { return m_errors; }
        IopArena &arena() { return m_arena; }
        const IopArena &arena() const { return m_arena; }
        Options &options() { return m_options; }
        uint32_t transferPieces() const { return m_transferPieces; }   // sound-RAM transfers started since construction

    private:
        // snd_ShowError [release 0x1844]
        void showError(int32_t cause, uint32_t a1 = 0, uint32_t a2 = 0, uint32_t a3 = 0, uint32_t a4 = 0);

        // loader.c internals
        bool openDataSourceFromEE(uint32_t eeLoc);                              // [0x6f54]
        void closeDataSource();                                                 // [0x6f80]
        uint32_t seekDataSource(uint32_t where, int32_t fromWhere);             // [0x7010]
        uint32_t readBytesFromEE(uint32_t eeLoc, void *destination, uint32_t n);   // [0x720c]
        uint32_t readBytes(void *destination, uint32_t count);                     // [0x7360]
        IopPtr<SFXBlock> readBank(uint32_t spuMemLoc, uint32_t spuMemSize);      // [0x771c]
        int32_t bankTransfer(IopPtr<SFXBlock> bank, uint32_t data, uint32_t dataSize, uint32_t offset, int32_t state,
                             uint32_t spuMemLoc, uint32_t spuMemSize, std::function<void()> callback);   // [0x809c]
        void clearTransSema();                                                  // [0x83bc]
        bool isCurrentTransferComplete(bool wait);                              // [0x83fc]
        int32_t endBankTransfer(IopPtr<SFXBlock> bank);                         // [0x84c8]
        void removeBlock(IopPtr<SFXBlock> block);                               // [0x8694]
        void stopAllSoundsInBank(IopPtr<SFXBlock> bank, int32_t silence);       // snd_StopAllSoundsInBank [0x9a40]
        uint32_t iopMemAlloc(uint32_t size, int32_t use, uint32_t *actualSize);  // [0x8ad4]
        void iopMemFree(uint32_t mem);                                          // [0x8ca8]
        int32_t spuReq(int32_t channel);                                        // snd_SPUReqFunc [0x8d1c] (-1: get a free channel)
        int32_t getFreeSPUDMA();                                                // [0x8d54]
        void freeSPUDMA(int32_t channel);                                       // [0x8e10]
        void transCallback(int channel);                                        // snd_TransCallback [0x6c90]

        // sram.c internals
        void sramRemoveNode(uint32_t node);                                     // [0xbba4]
        void sramAddNode(uint32_t node);                                        // [0xbc5c]
        uint32_t sramSearch(uint32_t root, uint32_t size);                      // [0xbcf0]
        uint32_t sramNodeAddress(uint32_t index) const { return m_sramStorage + index * uint32_t(sizeof(sSRAMNode_tag)); }
        sSRAMNode_tag node(uint32_t address) const { return m_arena.load<sSRAMNode_tag>(address); }


        // ---- 989snd.c ---------------------------------------------------------------------------------------------------------------
        struct CommandArgs;   // the argument block of one command (bounds-checked reads)
        using CommandFn = void (Driver::*)(const CommandArgs &);
        void runCommand(int32_t command, const CommandArgs &args);
        void cmdInit(const CommandArgs &);              // snd_CMD_SL_INIT [0x424, release 0x250]
        void cmdUnloadBank(const CommandArgs &);        // snd_CMD_SL_UNLOADBANK_A [0x658, 0x36c]
        void cmdResolveBanks(const CommandArgs &);      // snd_CMD_SL_RESOLVEBANKS [0x6a8, 0x398]
        void cmdSetMasterVol(const CommandArgs &);      // snd_CMD_SL_SETMASTERVOL_A [0x6dc, 0x3b8]
        void cmdSetPlaybackMode(const CommandArgs &);   // snd_CMD_SL_SETPLAYBACKMODE_A [0x784, 0x410]
        void cmdPlaySound(const CommandArgs &);         // snd_CMD_SL_PLAYSOUND [0x9e8, 0x540]
        void cmdPauseSound(const CommandArgs &);        // snd_CMD_SL_PAUSESOUND [0xb9c, 0x5f0]
        void cmdContinueSound(const CommandArgs &);     // snd_CMD_SL_CONTINUESOUND [0xbdc, 0x614]
        void cmdStopSound(const CommandArgs &);         // snd_CMD_SL_STOPSOUND [0xc1c, 0x638]
        void cmdStopAllSounds(const CommandArgs &);     // snd_CMD_SL_STOPALLSOUNDS [0xcdc, 0x6a4]
        void cmdStopAllSoundsInGroup(const CommandArgs &);   // snd_CMD_SL_STOPALLSOUNDSINGROUP [0xd10, 0x6c4]
        void cmdSoundIsStillPlaying(const CommandArgs &);    // snd_CMD_SL_SOUNDISSTILLPLAYING [0xd50, 0x6e8]
        void cmdIsSoundALooper(const CommandArgs &);    // snd_CMD_SL_ISSOUNDALOOPER [0xda0, 0x714]
        void cmdSetSoundParams(const CommandArgs &);    // snd_CMD_SL_SETSOUNDPARAMS [0x1030, 0x85c]
        void cmdGetVoiceAlloc(const CommandArgs &);     // snd_CMD_SL_GETVOICEALLOC [0x144c, 0xa50]
        void cmdHardLockVoices(const CommandArgs &);    // snd_CMD_SL_HARDLOCKVOICES [0x1664, 0xb78]
        void cmdSramMarkUsed(const CommandArgs &);      // snd_CMD_SL_SRAMMARKUSED [0x173c, 0xbfc]
        void cmdSetPanMode(const CommandArgs &);        // snd_CMD_SL_SETPANMODE [0x1b40, 0xe18]
        void cmdPauseAllSounds(const CommandArgs &);    // task A3b: snd_CMD_SL_PAUSEALLSOUNDS ... SETMASTERVOLUMEDUCKER (989snd.cpp, bottom)
        void cmdContinueAllSounds(const CommandArgs &);
        void cmdSetSoundVolPan(const CommandArgs &);
        void cmdSetSoundPitchBend(const CommandArgs &);
        void cmdSetSoundPitchMod(const CommandArgs &);
        void cmdAutoVol(const CommandArgs &);
        void cmdAutoPan(const CommandArgs &);
        void cmdGetSoundReg(const CommandArgs &);
        void cmdSetSoundReg(const CommandArgs &);
        void cmdSetMasterVolumeDucker(const CommandArgs &);
        void cmdBatch(const CommandArgs &);             // snd_CMD_SL_COMMAND_BATCH [0x1fcc, 0x107c]
        void storeReply(int32_t value) { m_returnBuffer.at(m_writeBack) = value; }   // *gWriteBackdataOffset = value

        // ---- init.c, valloc.c, sndhand.c, vol.c, pantable.c, playsnd.c, blocksnd.c (the parts the commands need) ----------------------
        int32_t installSoundTick();                                   // snd_InstallSoundTick [0xcc94, release 0x6950]
        void initVoiceAllocator();                                    // [0x17708, release 0xc2f0]
        void markVoiceFree(uint32_t voice);                           // snd_MarkVoiceFree [0x1b6f8, release 0xe16c]
        void initHandlers(uint32_t table, int32_t count, int32_t type, uint32_t stride);   // snd_InitHandlers [0x136f4, release 0xa678]
        void initSoundHandlers();                                     // [0x137f8, release 0xa6c4]
        IopPtr<GenericSoundHandler> checkHandlerStillActive(uint32_t handle);   // [0x14264, release 0xac28]
        void initDuckers();                                           // [0x1bb20, release 0xe308]
        void setMasterVolume(int32_t which, int32_t volume);          // [0x1bc04, release 0xe358]
        void adjustAllChannelsMasterVolume(int32_t which);            // [0x1d570, release 0xee98]
        int16_t adjustVolToGroup(int16_t volume, int32_t group) const;   // [0x1d3e8, release 0xedd0]
        void setPlaybackMode(uint32_t mode);                          // [0x1be2c, release 0xe48c]
        void setPanMode(int32_t mode);                                // [0x111ac, release 0x906c]
        uint32_t playSoundVolPanPMPB(int32_t bank, int32_t sound, int32_t vol, int32_t pan, int16_t pitchMod, int16_t pitchBend);   // [0x1185c, 0x94a8]
        uint32_t playSFXWithStruct(IopPtr<SFXBlock> bank, int32_t sound, int16_t vol, int16_t pan, const SndPlayParams &params);   // [0x61f4, 0x3600]
        uint32_t soundIsStillPlaying(uint32_t handle);                // [0x11990, release 0x9538]
        int32_t isSoundALooper(IopPtr<SFXBlock> bank, int32_t sound); // snd_IsSoundALooper [0x11a30, 0x9584] -> snd_DoesSFXLoop [0xbc18, 0x6070]
        uint32_t setSoundParams(uint32_t handle, uint32_t mask, int32_t vol, int32_t pan, int16_t pitchMod, int16_t pitchBend);   // [0x11adc, 0x95fc]
        void stopSound(uint32_t handle);                              // [0x11920, 0x94f0]
        void pauseSound(uint32_t handle);                             // [0x120ac, 0x99b8]
        void continueSound(uint32_t handle);                          // [0x12118, 0x99fc]

        // ---- task A3b: the sound engine (sndhand.c, blocksnd.c, LFO.c, vol.c, reverb.c, autopan.c; src/snd/scream/{sndhand,blocksnd,lfo,volume,reverb}.cpp) ----
        // The names are SCREAM_D's; every definition carries its debug address and its release counterpart.
        // sndhand.c
        uint32_t findFreeHandler(uint32_t table, int32_t count, int32_t type, uint32_t stride);   // snd_FindFreeHandler [0x138d4, release 0xa720]
        int32_t checkInstanceLimit(uint32_t sfx, int32_t volume, int32_t checkOriginal, uint32_t *victim);   // snd_CheckInstanceLimit [0x13a60]
        uint32_t getFreeBlockSoundHandler(uint32_t sfx, int32_t volume, int32_t checkInstances);   // [0x13d08]
        void activateHandler(uint32_t handler);                       // snd_ActivateHandler [0x13df8]
        void deactivateHandler(uint32_t handler, int32_t children);   // snd_DeactivateHandler [0x13ee0]
        void attachSoundToHandlersChildList(uint32_t parent, uint32_t childHandle);   // [0x140f0]
        void stopHandler(uint32_t handle, int32_t children, int32_t silence);   // snd_StopHandler [0x143f0]
        void stopHandlerPtrImpl(uint32_t handler, int32_t children, int32_t silence);   // snd_StopHandlerPtr [0x14944]
        void pauseHandlerPtrImpl(uint32_t handler, int32_t children);      // [0x1447c]
        void continueHandlerPtrImpl(uint32_t handler, int32_t children);   // [0x14514]
        void stopAllHandlersForSoundImpl(uint32_t sfx, int32_t silence);   // snd_StopAllHandlersForSound [0x14bbc]
        void stopAllSoundsImpl();                                          // snd_StopAllSounds [0x14818]
        void stopAllSoundsInGroupImpl(uint32_t groups);                    // snd_StopAllSoundsInGroup [0x14684]
        int32_t getNextHandlerVoice(uint32_t handler, int32_t from);       // [0x14c68]
        void updateHandlersImpl();                                         // snd_UpdateHandlers [0x14d8c]
        int32_t updateEffect(uint32_t effect, uint32_t handler);           // [0x14f30]
        void freeEffectChain(uint32_t effect);                             // [0x15058]
        void removeEffect(uint32_t handler, uint32_t mask);                // [0x150c8]
        uint32_t findEffect(uint32_t handler, uint32_t mask);              // [0x1512c]
        uint32_t getFreeBasicEffect();                                     // [0x151d8]
        void addEffectToHandler(uint32_t handler, uint32_t effect);        // [0x152fc]
        void removeEffectFromHandler(uint32_t handler, uint32_t effect);   // [0x153b4]
        // blocksnd.c
        uint32_t startBlockSoundImpl(const BlockSoundRequest &r);          // snd_PlaySFXWithStruct from snd_StopAllHandlersForSound on [0x61f4]
        int32_t processBlockSoundTick(uint32_t handler);                   // [0x7148]
        int32_t doBlockSoundStop(uint32_t handler, int32_t silence);       // [0x72ac]
        int32_t getOnStopGrainIndex(uint32_t handler);                     // [0x7430]
        int32_t doGrain(uint32_t handler);                                 // snd_DoGrain [0xaa94]: dispatch through gGrainHandler
        int32_t runGrain(uint32_t type, uint32_t handler, uint32_t sfx, uint32_t grain);   // the handler table's entry for a grain type
        void sfxOwnerProc(int32_t voice, uint32_t owner);                  // snd_SFXOwnerProc [0xbc84]
        int32_t scalePriorityForVolume(int32_t volume, uint32_t tone);     // [0xc0c8]
        static int32_t collapsePan(int32_t pan, int32_t volume);           // snd_CollapsePan [0xbf54]
        void setSFXVolPan(uint32_t handle, int32_t volume, int32_t pan, int32_t fromLfo);   // snd_SetSFXVolPan [0xad24]
        void setSFXPitchbend(uint32_t handle, int16_t bend);               // [0xb554]
        void setSFXPitchModifier(uint32_t handle, int16_t modifier);       // [0xb658]
        void updateSFXPitch(uint32_t handler);                             // [0xb75c]
        int32_t getSoundIndexInBlock(uint32_t bank, uint32_t sfx);         // snd_GetSoundIndexInBlock [0x8754]
        int32_t findSoundByName(uint32_t bank, uint32_t name, uint32_t *found);   // snd_FindSoundByName [0x123f0, release 0x9b70] (+ snd_CalcSoundNameHash)
        // LFO.c
        int32_t getLFO(uint32_t lfo, int32_t steps);                       // snd_GetLFO [0x3134]
        void initLFO(uint32_t lfo);                                        // [0x3244]
        int32_t insertLFO(uint32_t lfo);                                   // [0x3504]
        void removeLFO(uint32_t lfo);                                      // [0x33c0]
        void removeLFOsForHandler(uint32_t handler);                       // [0x3328]
        uint8_t doOneLFO(uint32_t lfo);                                    // [0x3650]
        void calcLFODepth(uint32_t lfo);                                   // [0x3b20]
        void handleLFOsImpl();                                             // snd_HandleLFOs [0x3a20]
        int32_t lfoShape(uint32_t type, uint32_t lfo, int32_t phase);      // gLFOFuncs: snd_LFO_TYPE_OFF / SINE / SQUARE / TRIANGLE / SAW / RAND
        // vol.c
        void makeVolumes(int32_t a, int32_t b, int32_t volume, int32_t pan, int32_t toneVolume, int32_t toneOffset, uint32_t out);   // snd_MakeVolumes [0x1be94]
        void checkDuckersImpl();                                           // snd_CheckDuckers [0x1d998]
        void setMasterVolumeDucker(int32_t slot, const DuckerDef *definition);   // snd_SetMasterVolumeDucker [0x1e120, release 0xf2d0]
        void pauseAllSoundsInGroup(uint32_t groups);                       // snd_PauseAllSoundsInGroup [0x145ac, release 0xadf0]
        void continueAllSoundsInGroup(uint32_t groups);                    // snd_ContinueAllSoundsInGroup [0x14740, release 0xaf00]
        void autoVol(uint32_t handle, int32_t volume, int32_t time, int32_t mode);   // snd_AutoVol [0x5ae0, release 0x31e0]
        int32_t autoVolHandler(uint32_t effect, uint32_t handler);         // snd_AutoVolHandler [0x5f30, release 0x3494]
        // reverb.c, autoverb.c, autopan.c
        void checkVerbImpl();                                              // snd_CheckVerb [0x13514]
        void autoVerbHandler();                                            // [0x5604]
        void setReverbDepthL(uint32_t core, int16_t left, int16_t right);  // [0x133c0]
        void autoPan(uint32_t handle, int32_t pan, int32_t rate, int32_t time, int32_t mode);   // snd_AutoPan [0x3ca4]
        int32_t autoPanHandler(uint32_t effect, uint32_t handler);         // [0x421c]
        void setSoundVolPan(uint32_t handle, int32_t volume, int32_t pan);   // snd_SetSoundVolPan [0x11a80]
        void setSoundPitchBend(uint32_t handle, int16_t bend);             // [0x11e64]
        void setSoundPitchModifier(uint32_t handle, int16_t modifier);     // [0x11ebc]
        void setSoundParamsImpl(uint32_t handle, uint32_t mask, int32_t vol, int32_t pan, int16_t pitchMod, int16_t pitchBend);   // snd_SetSoundParams after the lookup
        // the voice allocator's own bodies (the public functions of the same names wrap them for the comparison tool's hooks)
        struct ApiScope;
        bool lockVoiceAllocatorRaw(bool block);
        void unlockVoiceAllocatorRaw();
        int32_t allocateVoiceRaw(int32_t volGroup, int32_t priority);
        int32_t allocateNoiseVoiceRaw(int32_t volGroup, int32_t priority);
        void startVAGVoiceRaw(int32_t voice, bool noise);
        void keyOffVoicesExRaw(const VoiceFlags &voices, bool doOwnerProc);
        void silenceVoicesExRaw(const VoiceFlags &voices, bool doOwnerProc);
        void pauseVoicesOwnedWithOwnerRaw(IopPtr<GenericSoundHandler> owner);
        void unPauseVoicesOwnedWithOwnerRaw(IopPtr<GenericSoundHandler> owner);
        void unlockMasterTickRaw();
        int32_t m_apiDepth = 0;
        // helpers
        // A structure of the arena by address. The original reads IOP memory at address 0 and up when a handler that was freed while the tick was working on it is
        // reached once more (snd_UpdateHandlers walks the list through the freed handler's own `next`; its sound is 0): the host reads a page of zeros there (DV-116).
        template <class T> T *ap(uint32_t address)
        {
            if (address < kLowMemory && address + sizeof(T) <= kLowMemory) return reinterpret_cast<T *>(m_lowMemory.data() + address);
            return reinterpret_cast<T *>(m_arena.bytes(address, uint32_t(sizeof(T))));
        }
        static constexpr uint32_t kLowMemory = 0x1000;
        std::array<uint8_t, kLowMemory> m_lowMemory{};
        VoiceAttributes *vrec(int32_t voice) { return ap<VoiceAttributes>(voiceAddress(uint32_t(voice))); }
        void ensureEngineData();

        // valloc.c / stick.c internals (task A4b)
        void setVoiceNoiseOrWave(uint32_t voice, bool wave);                    // snd_SetVoiceNoiseOrWave [0x17f18, release 0xc734]
        void markVoicePlaying(uint32_t voice);                                  // snd_MarkVoicePlaying [0x1b560, 0xe0b0]
        void startPendingVoices();                                              // snd_StartPendingVoices [0x19590, 0xd170]
        void stopPendingVoices();                                               // snd_StopPendingVoices [0x198d0, 0xd354]
        void voiceIsDone(uint32_t voice);                                       // snd_VoiceIsDone [0x19b08, 0xd4b0]
        void keyOffVoiceRaw(uint32_t core, uint32_t voiceInCore);               // snd_KeyOffVoiceRaw [0x1ba44, 0xe2c4]
        void callOwnerProc(IopFn proc, int32_t voice, IopPtr<GenericSoundHandler> owner, int32_t message);
        int32_t installSoundTickTimer();
        void initModuleData();                                        // the module's initial .data (gMasterVol, gGroupDuckMult, gVoiceRanges, the return buffer's word 0)
        void ensureEngineTables();                                    // arena storage of gChannelStatus and gBlockSoundHandler

        // 989snd.c / init.c / vol.c / valloc.c / pantable.c globals (initial values are the module's .data)
        std::vector<int32_t> m_returnBuffer = std::vector<int32_t>(kReturnBufferBytes / 4, 0);   // snd_MESSAGE_RETURN_BUFFER (word 0 = -1 from snd_StartEEMessaging)
        uint32_t m_writeBack = 1;                    // gWriteBackdataOffset, in words from the start of the return buffer
        uint32_t m_eeStatusAddr = 0;
        int32_t m_tickMode = -1;                     // gTickMode (-1 = not started)
        int32_t m_prefsShowMissingSounds = 1, m_prefsSilent = 0;
        std::array<int32_t, kNumVolumeGroups> m_masterVol{};       // gMasterVol (the module's data starts at 1024)
        std::array<int32_t, kNumVolumeGroups> m_groupDuckMult{};   // gGroupDuckMult (starts at 0x10000)
        std::array<DuckerDef, 4> m_duckers{};
        uint32_t m_playbackMode = 2;                 // gStereoOrMono
        int32_t m_panTable = 1;                      // gPanTable (1: gPanTable1, 2: gPanTable2)
        VoiceAllocatorState m_valloc;
        IopPtr<GenericSoundHandler> m_activeSoundListHead{0}, m_activeSoundListTail{0};   // gActiveSoundListHead / Tail
        int32_t m_voiceSema = 1;                     // gLockBlockerSema: count
        uint32_t m_tick = 0;                         // sTick
        int32_t m_tickInHandler = 0;                 // in_handler (stick.c: the handler is not re-entered)
        int32_t m_tickStage = 0;                     // the stage of the tick body that runs next (tickBodyStep)
        uint64_t m_tickAnchor = 0, m_tickFires = 0;
        bool m_tickRunning = false;                  // the timer has been installed
        std::vector<OwnerProc> m_ownerProcs;
        std::array<uint16_t, 250> m_r250Buffer{};    // r250_buffer
        int16_t m_r250Index = 0;                     // r250_index
        uint32_t m_randSeed = 1;                     // seed (the module's .data starts it at 1)
        uint32_t m_voiceTable = 0, m_handlerTable = 0;   // arena addresses (0 until ensureEngineTables)
        // task A3b: the engine's own globals (sndhand.c, LFO.c, blocksnd.c, reverb.c)
        uint32_t m_basicEffectTable = 0;                 // gBasicEffect: 64 BasicEffect in the arena
        uint32_t m_activeLFOs = 0;                       // gActiveLFOs (an arena address of an LFOTracker, 0 none)
        int32_t m_numLFOsInUse = 0;                      // gNumLFOsInUse
        std::array<int8_t, 32> m_blockGlobalReg{};       // gBlockGlobalReg (the global registers of the register grains)
        IopFn m_sfxOwnerProc{0};                         // snd_SFXOwnerProc's slot in the owner-callback table
        std::array<int16_t, 2048> m_lfoSine{};           // gLFO_sine (generated: DV-115)
        std::array<int16_t, 360> m_panTables[2]{};       // gPanTable1 / gPanTable2 (generated: DV-115), 180 (left, right) pairs each
        std::array<int16_t, 2> m_reverbDepthL{}, m_reverbDepthR{};   // gReverbDepthL / R
        std::array<int32_t, 2> m_awaitingReverbChange{}, m_awaitingReverbChangeTick{};
        std::array<std::array<int16_t, 28>, 2> m_verbFX{};   // gVerbFX: two cores of 0x38 bytes (the auto-reverb ramps), as halfwords
        bool m_engineDataReady = false;

        IopArena &m_arena;
        EeMemory &m_ee;
        SdApi &m_sd;
        Options m_options;
        std::vector<ErrorRecord> m_errors;

        // loader.c globals (initial values are the module's .data)
        int32_t m_fileHandle = -1;           // gFileHandle: -1 closed, 2 = EE data source open
        uint32_t m_fileStartSector = 0;      // gFileStartSector (0 for EE sources)
        uint32_t m_eeDataLocStart = 0, m_eeDataLocNext = 0, m_eeDataMark = 0;
        int32_t m_lastLoadError = 0;         // gLastLoadError
        int32_t m_readBufferHasSector = 0;   // gReadBufferHasSector
        IopPtr<SFXBlock> m_blockListHead{0}; // gBlockListHead
        int32_t m_transfering = 0;           // gTransfering: DMA channel + 1 while a bank transfer runs
        std::function<void()> m_transferDoneCallback;   // gTransferDoneCallback
        int32_t m_dmaInUse[2] = {0, 0};      // gDMAInUse
        ExternTransFunc m_externTransFunc;   // gExternSPUTransFunc
        int32_t m_externTransSema = -1;      // gExternSPURAMTransSema
        int32_t m_externSemaCount = 0;
        int32_t m_transSema = -1;            // gSPURAMTransSema (-1 until initLoader); the value is its count (max 1)
        int32_t m_lockMasterTick = 0;        // gLockMasterTick
        uint32_t m_transferPieces = 0;

        // sram.c globals
        uint32_t m_sramStorage = 0;          // gSRAMFreeNodeStorage: 129 nodes in the arena
        IopPtr<sSRAMNode_tag> m_sramFreeListHead{0};   // gSRAMFreeListHead
        int32_t m_sramFreeNodesInUse = 0;
    };
}

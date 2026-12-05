// 989snd.c of SCREAM: the command server's message parser, the batch dispatcher and the command handlers (task A3a). Translated from SCREAM_D
// (-O0, names and types); each function names its debug address and the release offset of its counterpart (the release module is what the
// game runs and the oracle).
//
// Host changes common to all functions: the RPC runs inline in the EE's call (no thread, no receive buffer: the argument block is the caller's
// memory), the return buffer is a host vector rather than IOP memory, CpuSuspendIntr pairs have no counterpart. Reads of an argument block
// are bounds-checked: a block shorter than a command's words, a command id outside the table and a batch that runs past its data throw
// ProtocolError where the original reads whatever follows in IOP memory (docs/DIVERGENCES.md DV-105).
#include "ga2/snd/scream_driver.h"

#include <algorithm>
#include <cstring>

namespace ga2::snd::scream
{
    // The argument block of one command: a view of the caller's bytes from the command's first word to the end of the data (the original
    // hands the handler a pointer into the buffer, and a handler may read past its entry's declared size).
    struct Driver::CommandArgs
    {
        const uint8_t *data;
        uint32_t bytes;

        uint32_t u32(uint32_t index) const
        {
            if (uint64_t(index) * 4u + 4u > bytes) throw ProtocolError("SCREAM command argument block is too short");
            uint32_t v;
            std::memcpy(&v, data + size_t(index) * 4u, 4);
            return v;
        }
        int32_t i32(uint32_t index) const { return int32_t(u32(index)); }
        // `lh` of the word: its low halfword, sign-extended
        int16_t i16(uint32_t index) const { return int16_t(u32(index) & 0xffffu); }
    };

    namespace
    {
        constexpr int32_t kNumCommands = 71;   // gCommandFunc[71]: SlCommand 0..70

        // names of the module's SlCommand enumeration (scream_types.h)
        const char *const kCommandNames[kNumCommands] = {
            "INIT",
            "CLOSE",
            "LOADBANK",
            "LOADBANKBYLOC",
            "UNLOADBANK_A",
            "RESOLVEBANKS",
            "SETMASTERVOL_A",
            "GETMASTERVOL",
            "SETPLAYBACKMODE_A",
            "GETPLAYBACKMODE",
            "SETREVERBTYPE",
            "SETREVERBDEPTH",
            "AUTOVERB",
            "PLAYSOUND",
            "PLAYSOUND_A",
            "PAUSESOUND",
            "CONTINUESOUND",
            "STOPSOUND",
            "PAUSEALLSOUNDS",
            "CONTINUEALLSOUNDS",
            "STOPALLSOUNDS",
            "SOUNDISSTILLPLAYING",
            "ISSOUNDALOOPER",
            "SETSOUNDVOLPAN_A",
            "GETSOUNDORIGPITCH",
            "GETSOUNDCURRPITCH",
            "SETSOUNDPITCH_A",
            "SETSOUNDPITCHBEND_A",
            "SETSOUNDPITCHMOD_A",
            "SETSOUNDPARAMS",
            "AUTOVOL_A",
            "AUTOPAN_A",
            "AUTOPITCH_A",
            "AUTOPITCHBEND_A",
            "GETGLOBALEXCITE",
            "SETGLOBALEXCITE_A",
            "ALLOCIOPRAM",
            "FREEIOPRAM",
            "GETSTICK",
            "GETVOICEALLOC",
            "LOCKVALLOC",
            "EXTERNVALLOC",
            "EXTERNVFREE",
            "UNLOCKVALLOC",
            "SRAMMALLOC",
            "SRAMMARKUSED",
            "SRAMFREE",
            "SRAMGETFREE",
            "SRAMMAXFREE",
            "EXTERNCALL",
            "COMMAND_BATCH",
            "SETGROUPVOICERANGE",
            "SETREVERBEX",
            "PREALLOCREVERBWORKAREA",
            "GETLASTLOADERROR",
            "SETPANMODE",
            "PLAYSOUNDBYNAME",
            "PLAYSOUNDBYNAME_A",
            "GETSOUNDUD",
            "BANKLOADFROMEE",
            "BANKLOADFROMIOP",
            "PLAYSOUNDEX",
            "GETSOUNDREG",
            "SETSOUNDREG",
            "SETALLSOUNDREG",
            "SETMASTERVOLUMEDUCKER",
            "STOPALLSOUNDSINGROUP",
            "SETREVERBMODE",
            "GETSFXGLOBALREG",
            "SETSFXGLOBALREG",
            "HARDLOCKVOICES",
        };
    }

    const char *Driver::commandName(int32_t command)
    {
        return command >= 0 && command < kNumCommands ? kCommandNames[command] : "";
    }

    bool Driver::commandTranslated(int32_t command)
    {
        switch (command)
        {
        case SL_INIT: case SL_UNLOADBANK_A: case SL_RESOLVEBANKS: case SL_SETMASTERVOL_A: case SL_SETPLAYBACKMODE_A: case SL_PLAYSOUND:
        case SL_PAUSESOUND: case SL_CONTINUESOUND: case SL_STOPSOUND: case SL_STOPALLSOUNDS: case SL_SOUNDISSTILLPLAYING: case SL_ISSOUNDALOOPER:
        case SL_SETSOUNDPARAMS: case SL_GETVOICEALLOC: case SL_SRAMMARKUSED: case SL_COMMAND_BATCH: case SL_SETPANMODE: case SL_STOPALLSOUNDSINGROUP:
        case SL_HARDLOCKVOICES: case SL_PAUSEALLSOUNDS: case SL_CONTINUEALLSOUNDS: case SL_SETSOUNDVOLPAN_A: case SL_SETSOUNDPITCHBEND_A: case SL_SETSOUNDPITCHMOD_A:
        case SL_AUTOVOL_A: case SL_AUTOPAN_A: case SL_GETSOUNDREG: case SL_SETSOUNDREG: case SL_SETMASTERVOLUMEDUCKER:
            return true;
        default:
            return false;
        }
    }

    // snd_EEMessageParser [SCREAM_D 0x2160, release 0x1178]
    const int32_t *Driver::commandMessage(uint32_t fno, const uint8_t *data, uint32_t size)
    {
        m_writeBack = 1;   // gWriteBackdataOffset = snd_MESSAGE_RETURN_BUFFER + 4
        runCommand(int32_t(fno), CommandArgs{data, size});
        if (m_returnBuffer.size() < size_t(m_writeBack) + 2) m_returnBuffer.resize(size_t(m_writeBack) + 2, 0);
        m_returnBuffer[m_writeBack + 1] = -1;   // *(gWriteBackdataOffset + 4) = -1
        return m_returnBuffer.data();
    }

    // gCommandFunc[command](args): the table of the module's .data (SCREAM_D 0x1eda0, 71 entries). The translated ids are filled in; every other
    // entry is a command that is not translated yet.
    void Driver::runCommand(int32_t command, const CommandArgs &args)
    {
        if (command < 0 || command >= kNumCommands) throw ProtocolError("SCREAM command id outside the command table");
        CommandFn fn = nullptr;
        switch (command)
        {
        case SL_INIT: fn = &Driver::cmdInit; break;
        case SL_UNLOADBANK_A: fn = &Driver::cmdUnloadBank; break;
        case SL_RESOLVEBANKS: fn = &Driver::cmdResolveBanks; break;
        case SL_SETMASTERVOL_A: fn = &Driver::cmdSetMasterVol; break;
        case SL_SETPLAYBACKMODE_A: fn = &Driver::cmdSetPlaybackMode; break;
        case SL_PLAYSOUND: fn = &Driver::cmdPlaySound; break;
        case SL_PAUSESOUND: fn = &Driver::cmdPauseSound; break;
        case SL_CONTINUESOUND: fn = &Driver::cmdContinueSound; break;
        case SL_STOPSOUND: fn = &Driver::cmdStopSound; break;
        case SL_STOPALLSOUNDS: fn = &Driver::cmdStopAllSounds; break;
        case SL_SOUNDISSTILLPLAYING: fn = &Driver::cmdSoundIsStillPlaying; break;
        case SL_ISSOUNDALOOPER: fn = &Driver::cmdIsSoundALooper; break;
        case SL_SETSOUNDPARAMS: fn = &Driver::cmdSetSoundParams; break;
        case SL_GETVOICEALLOC: fn = &Driver::cmdGetVoiceAlloc; break;
        case SL_SRAMMARKUSED: fn = &Driver::cmdSramMarkUsed; break;
        case SL_COMMAND_BATCH: fn = &Driver::cmdBatch; break;
        case SL_SETPANMODE: fn = &Driver::cmdSetPanMode; break;
        case SL_STOPALLSOUNDSINGROUP: fn = &Driver::cmdStopAllSoundsInGroup; break;
        case SL_HARDLOCKVOICES: fn = &Driver::cmdHardLockVoices; break;
        case SL_PAUSEALLSOUNDS: fn = &Driver::cmdPauseAllSounds; break;
        case SL_CONTINUEALLSOUNDS: fn = &Driver::cmdContinueAllSounds; break;
        case SL_SETSOUNDVOLPAN_A: fn = &Driver::cmdSetSoundVolPan; break;
        case SL_SETSOUNDPITCHBEND_A: fn = &Driver::cmdSetSoundPitchBend; break;
        case SL_SETSOUNDPITCHMOD_A: fn = &Driver::cmdSetSoundPitchMod; break;
        case SL_AUTOVOL_A: fn = &Driver::cmdAutoVol; break;
        case SL_AUTOPAN_A: fn = &Driver::cmdAutoPan; break;
        case SL_GETSOUNDREG: fn = &Driver::cmdGetSoundReg; break;
        case SL_SETSOUNDREG: fn = &Driver::cmdSetSoundReg; break;
        case SL_SETMASTERVOLUMEDUCKER: fn = &Driver::cmdSetMasterVolumeDucker; break;
        default:
            throw Unsupported(std::string("SCREAM command ") + std::to_string(command) + " (SL_" + kCommandNames[command] + ") is not translated");
        }
        (this->*fn)(args);
    }

    // snd_CMD_SL_COMMAND_BATCH [0x1fcc, release 0x107c]: {s32 n; n x {s16 command; s16 size; size bytes (rounded up to 4)}}. Each command stores
    // its result (if any) at the write-back slot, which advances one word per command.
    void Driver::cmdBatch(const CommandArgs &args)
    {
        const int32_t n = args.i32(0);
        uint32_t at = 4;
        for (int32_t i = 0; i < n; ++i)
        {
            if (uint64_t(at) + 4u > args.bytes) throw ProtocolError("SCREAM command batch runs past its data");
            uint16_t command16, size16;
            std::memcpy(&command16, args.data + at, 2);
            std::memcpy(&size16, args.data + at + 2, 2);
            at += 4;
            int32_t size = int16_t(size16);
            if ((size16 & 3u) != 0) size = size + 4 - (size - (size / 4) * 4);   // up to a multiple of 4 (`size` is a signed halfword in the original)
            if (m_returnBuffer.size() < size_t(m_writeBack) + 2) m_returnBuffer.resize(size_t(m_writeBack) + 2, 0);   // DV-105: the original overruns at 262 commands
            runCommand(int16_t(command16), CommandArgs{args.data + at, args.bytes - at});
            at = uint32_t(int32_t(at) + int32_t(int16_t(size)));
            ++m_writeBack;   // gWriteBackdataOffset += 4
        }
        --m_writeBack;       // the original steps back over the slot it advanced past the last command
    }

    // snd_CMD_SL_INIT [0x424, release 0x250]: {ee_status_addr, flags}; no reply
    void Driver::cmdInit(const CommandArgs &args)
    {
        m_eeStatusAddr = args.u32(0);   // gEEStatusAddr
        startSoundSystemEx(args.u32(1));
    }

    // snd_CMD_SL_UNLOADBANK_A [0x658, release 0x36c]: {bank}; reply 0
    void Driver::cmdUnloadBank(const CommandArgs &args)
    {
        unloadBank({args.u32(0)});
        storeReply(0);
    }

    // snd_CMD_SL_RESOLVEBANKS [0x6a8, release 0x398]: no arguments, no reply
    void Driver::cmdResolveBanks(const CommandArgs &)
    {
        resolveBankXREFs();
    }

    // snd_CMD_SL_SETMASTERVOL_A [0x6dc, release 0x3b8]: {group, volume}; no reply
    void Driver::cmdSetMasterVol(const CommandArgs &args)
    {
        setMasterVolume(args.i32(0), args.i32(1));
    }

    // snd_CMD_SL_SETPLAYBACKMODE_A [0x784, release 0x410]: {mode}; no reply
    void Driver::cmdSetPlaybackMode(const CommandArgs &args)
    {
        setPlaybackMode(args.u32(0));
    }

    // snd_CMD_SL_PLAYSOUND [0x9e8, release 0x540]: {bank, sound, vol, pan, pitch_mod (low 16 bits), pitch_bend (low 16 bits)}; reply: the handle
    void Driver::cmdPlaySound(const CommandArgs &args)
    {
        const int32_t bank = args.i32(0), sound = args.i32(1), vol = args.i32(2), pan = args.i32(3);
        const int16_t pitchMod = args.i16(4), pitchBend = args.i16(5);
        storeReply(int32_t(playSoundVolPanPMPB(bank, sound, vol, pan, pitchMod, pitchBend)));
    }

    // snd_CMD_SL_PAUSESOUND [0xb9c, release 0x5f0], CONTINUESOUND [0xbdc, 0x614], STOPSOUND [0xc1c, 0x638]: {handle}; no reply
    void Driver::cmdPauseSound(const CommandArgs &args) { pauseSound(args.u32(0)); }
    void Driver::cmdContinueSound(const CommandArgs &args) { continueSound(args.u32(0)); }
    void Driver::cmdStopSound(const CommandArgs &args) { stopSound(args.u32(0)); }

    // snd_CMD_SL_STOPALLSOUNDS [0xcdc, release 0x6a4]: no arguments, no reply
    void Driver::cmdStopAllSounds(const CommandArgs &)
    {
        if (m_options.hostEngine) { stopAllSoundsImpl(); return; }
        if (!engine.stopAllSounds) throw Unsupported("SCREAM: snd_StopAllSounds needs the sound handlers and voices (tasks A3b, A4b)");
        engine.stopAllSounds();
    }

    // snd_CMD_SL_STOPALLSOUNDSINGROUP [0xd10, release 0x6c4]: {groups}; no reply
    void Driver::cmdStopAllSoundsInGroup(const CommandArgs &args)
    {
        const uint32_t groups = args.u32(0);
        if (m_options.hostEngine) { stopAllSoundsInGroupImpl(groups); return; }
        if (!engine.stopAllSoundsInGroup) throw Unsupported("SCREAM: snd_StopAllSoundsInGroup needs the sound handlers and voices (tasks A3b, A4b)");
        engine.stopAllSoundsInGroup(groups);
    }

    // snd_CMD_SL_SOUNDISSTILLPLAYING [0xd50, release 0x6e8]: {handle}; reply: the handle when it is still playing, 0 when not, -1 for -1
    void Driver::cmdSoundIsStillPlaying(const CommandArgs &args)
    {
        storeReply(int32_t(soundIsStillPlaying(args.u32(0))));
    }

    // snd_CMD_SL_ISSOUNDALOOPER [0xda0, release 0x714]: {bank, sound}; reply: bit 0 of the sound's flags
    void Driver::cmdIsSoundALooper(const CommandArgs &args)
    {
        const IopPtr<SFXBlock> bank{args.u32(0)};
        storeReply(isSoundALooper(bank, args.i32(1)));
    }

    // snd_CMD_SL_SETSOUNDPARAMS [0x1030, release 0x85c]: {handle, mask, vol, pan, pitch_mod, pitch_bend}; reply: the handle (0 when it is not playing)
    void Driver::cmdSetSoundParams(const CommandArgs &args)
    {
        const uint32_t handle = args.u32(0), mask = args.u32(1);
        const int32_t vol = args.i32(2), pan = args.i32(3);
        const int16_t pitchMod = args.i16(4), pitchBend = args.i16(5);
        storeReply(int32_t(setSoundParams(handle, mask, vol, pan, pitchMod, pitchBend)));
    }

    // snd_CMD_SL_GETVOICEALLOC [0x144c, release 0xa50]: {core}; reply: bit i set when voice core * 24 + i has a non-zero status
    void Driver::cmdGetVoiceAlloc(const CommandArgs &args)
    {
        const int32_t core = args.i32(0);
        // UNVERIFIED: only cores 0 and 1 reach the voice table; the original reads whatever follows it for another core (DV-105).
        if (core < 0 || core > 1) throw ProtocolError("SCREAM GETVOICEALLOC: core is not 0 or 1");
        uint32_t mask = 0;
        storeReply(0);
        for (int32_t i = 0; i < int32_t(kVoicesPerCore); ++i)
        {
            if (voiceStatus(uint32_t(core) * kVoicesPerCore + uint32_t(i)) != 0)
            {
                mask |= 1u << i;
                storeReply(int32_t(mask));
            }
        }
    }

    // snd_CMD_SL_HARDLOCKVOICES [0x1664, release 0xb78]: {core 0 mask, core 1 mask}; no reply
    void Driver::cmdHardLockVoices(const CommandArgs &args)
    {
        const uint32_t core0 = args.u32(0), core1 = args.u32(1);
        hardLockVoices(core0, core1);
    }

    // snd_CMD_SL_SRAMMARKUSED [0x173c, release 0xbfc]: {loc, size}; reply: the location marked (0 when it was not free)
    void Driver::cmdSramMarkUsed(const CommandArgs &args)
    {
        const uint32_t loc = args.u32(0), size = args.u32(1);
        storeReply(int32_t(sramMarkUsed(loc, size)));
    }

    // snd_CMD_SL_SETPANMODE [0x1b40, release 0xe18]: {mode}; no reply
    void Driver::cmdSetPanMode(const CommandArgs &args)
    {
        setPanMode(args.i32(0));
    }

    // ---- commands added in task A3b (they need the sound engine; the game's traffic never sends them, the synthetic streams do) ----
    // The engine behind them is the host's own (Driver::Options::hostEngine): without it they throw Unsupported like the others.

    // snd_CMD_SL_PAUSEALLSOUNDS [0xc5c, release 0x65c] / CONTINUEALLSOUNDS [0xc9c, 0x680]: {groups}; no reply
    void Driver::cmdPauseAllSounds(const CommandArgs &args) { if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_PAUSEALLSOUNDS needs the host engine"); pauseAllSoundsInGroup(args.u32(0)); }
    void Driver::cmdContinueAllSounds(const CommandArgs &args) { if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_CONTINUEALLSOUNDS needs the host engine"); continueAllSoundsInGroup(args.u32(0)); }
    // snd_CMD_SL_SETSOUNDVOLPAN_A [0xe08, release 0x748]: {handle, volume, pan}; no reply
    void Driver::cmdSetSoundVolPan(const CommandArgs &args) { if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_SETSOUNDVOLPAN needs the host engine"); setSoundVolPan(args.u32(0), args.i32(1), args.i32(2)); }
    // snd_CMD_SL_SETSOUNDPITCHBEND_A [0xf80, release 0x804] / SETSOUNDPITCHMOD_A [0xfd8, 0x830]: {handle, value (a halfword)}; no reply
    void Driver::cmdSetSoundPitchBend(const CommandArgs &args) { if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_SETSOUNDPITCHBEND needs the host engine"); setSoundPitchBend(args.u32(0), args.i16(1)); }
    void Driver::cmdSetSoundPitchMod(const CommandArgs &args) { if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_SETSOUNDPITCHMOD needs the host engine"); setSoundPitchModifier(args.u32(0), args.i16(1)); }
    // snd_CMD_SL_AUTOVOL_A [0x10e8, release 0x8a4]: {handle, volume, time, mode} (the last three halfwords); AUTOPAN_A [0x1164, 0x8d8]: {handle, pan, rate, time, mode}; no reply
    void Driver::cmdAutoVol(const CommandArgs &args) { if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_AUTOVOL needs the host engine"); autoVol(args.u32(0), args.i16(1), args.i16(2), args.i16(3)); }
    void Driver::cmdAutoPan(const CommandArgs &args) { if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_AUTOPAN needs the host engine"); autoPan(args.u32(0), args.i32(1), args.i32(2), args.i32(3), args.i32(4)); }
    // snd_CMD_SL_GETSOUNDREG [0x1d74, release 0xf60]: {handle, register}; reply: the register's value (0 outside 0..3 or for a handle that is not playing). SETSOUNDREG [0x1ddc, 0xf94]: {handle, register, value (a byte)}
    void Driver::cmdGetSoundReg(const CommandArgs &args)
    {
        if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_GETSOUNDREG needs the host engine");
        lockMasterTick();
        int32_t value = 0;
        const int32_t reg = args.i32(1);
        if (reg >= 0 && reg <= 3)
        {
            lockMasterTick();
            const IopPtr<GenericSoundHandler> h = checkHandlerStillActive(args.u32(0));
            if (h.addr != 0) value = int32_t(ap<BlockSoundHandler>(h.addr)->Registers[reg]);
            unlockMasterTick();
        }
        unlockMasterTick();
        storeReply(value);
    }
    void Driver::cmdSetSoundReg(const CommandArgs &args)
    {
        if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_SETSOUNDREG needs the host engine");
        lockMasterTick();
        const int32_t reg = args.i32(1);
        if (reg >= 0 && reg < 4)
        {
            lockMasterTick();
            const IopPtr<GenericSoundHandler> h = checkHandlerStillActive(args.u32(0));
            if (h.addr != 0) ap<BlockSoundHandler>(h.addr)->Registers[reg] = char(args.i32(2) & 0xff);
            unlockMasterTick();
        }
        unlockMasterTick();
    }
    // snd_CMD_SL_SETMASTERVOLUMEDUCKER [0x1f50, release 0x1044]: {slot, source_group, target_groups, full_duck_mult, attack_time, release_time, current_duck_mult}; a source group of -1 clears the slot
    void Driver::cmdSetMasterVolumeDucker(const CommandArgs &args)
    {
        if (!m_options.hostEngine) throw Unsupported("SCREAM: SL_SETMASTERVOLUMEDUCKER needs the host engine");
        DuckerDef d{};
        const bool clear = args.i32(1) == -1;
        if (!clear)
        {
            d.source_group = args.i32(1);
            d.target_groups = args.u32(2);
            d.full_duck_mult = args.i32(3);
            d.attack_time = args.i32(4);
            d.release_time = args.i32(5);
            d.current_duck_mult = args.i32(6);
        }
        setMasterVolumeDucker(args.i32(0), clear ? nullptr : &d);
    }
}

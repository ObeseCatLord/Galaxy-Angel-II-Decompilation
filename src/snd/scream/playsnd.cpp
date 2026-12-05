// playsnd.c and the entry of blocksnd.c of SCREAM (task A3a): the sound API behind the PLAY, STOP, PAUSE, CONTINUE, still-playing, looper and
// set-parameters commands, up to the point where the sound engine (task A3b: handlers, grains, effects; task A4b: voices and the tick) takes over.
// Translated from SCREAM_D (-O0); each function names its debug address and the release offset of its counterpart.
#include "ga2/snd/scream_driver.h"

namespace ga2::snd::scream
{
    namespace
    {
        constexpr uint16_t kSfxFlagPlayed = 0x4000;   // SFX.Flags: set by snd_PlaySFXWithStruct when the sound has been asked for (never cleared by the driver)
        constexpr uint16_t kSfxFlagLoops = 0x1;       // SFX.Flags bit 0: the sound loops (snd_DoesSFXLoop)
        constexpr uint16_t kSfxFlagOneInstance = 0x2; // SFX.Flags bit 1: a new play stops the sound's other instances first
        constexpr uint32_t kParamVol = 0x4, kParamPan = 0x8, kParamPitchMod = 0x10, kParamPitchBend = 0x20, kParamReg = 0x40;
    }

    // snd_PlaySoundVolPanPMPB [playsnd.c, SCREAM_D 0x1185c, release 0x94a8]: bank -1 is the most recently loaded bank, bank 0 plays nothing.
    uint32_t Driver::playSoundVolPanPMPB(int32_t bank, int32_t sound, int32_t vol, int32_t pan, int16_t pitchMod, int16_t pitchBend)
    {
        if (bank == -1) bank = int32_t(m_blockListHead.addr);   // gBlockListHead
        if (bank == 0) return 0;
        // snd_PlaySFX [blocksnd.c, 0x615c, release 0x35c8] -> snd_PlaySFX_EX [0x6a30, 0x39c8] with both register words -1: the request structure
        // (volume and pan given, pitch modifier and bend given, no register settings)
        SndPlayParams params{};
        params.vol = vol;
        params.pan = pan;
        params.pitch_mod = pitchMod;
        params.pitch_bend = pitchBend;
        params.mask = kParamVol | kParamPan | kParamPitchMod | kParamPitchBend;   // 60
        return playSFXWithStruct({uint32_t(bank)}, sound, -1, -1, params);
    }

    // snd_PlaySFXWithStruct [blocksnd.c, SCREAM_D 0x61f4, release 0x3600]: checks the sound, sets its played flag, applies the defaults and works out the
    // volume; from the handler allocation on (snd_StopAllHandlersForSound ... snd_ActivateHandler) it is the engine's (EngineSeams::startBlockSound).
    uint32_t Driver::playSFXWithStruct(IopPtr<SFXBlock> bank, int32_t sound, int16_t vol, int16_t pan, const SndPlayParams &params)
    {
        const SFXBlock block = m_arena.load<SFXBlock>(bank);
        if (sound < 0 || sound >= block.NumSounds) return 0;
        const IopPtr<SFX> sfxAddress{block.FirstSound.addr + uint32_t(sound) * uint32_t(sizeof(SFX))};
        SFX sfx = m_arena.load<SFX>(sfxAddress);
        sfx.Flags |= kSfxFlagPlayed;   // the module's own load code clears it; this is what the A2 comparison tool had to tolerate
        m_arena.store(sfxAddress, sfx);
        if (sfx.NumGrains == 0) return 0;
        if (vol == -1) vol = int16_t(sfx.Vol);          // `lb`: the sound's own volume
        if (pan == -1) pan = int16_t(sfx.Pan);
        BlockSoundRequest r;
        r.bank = bank;
        r.sfx = sfxAddress;
        r.sound = sound;
        r.volScale = (params.mask & kParamVol) != 0 ? params.vol : 1024;
        r.pan = (params.mask & kParamPan) != 0 ? params.pan : -1;
        r.pitchMod = (params.mask & kParamPitchMod) != 0 ? params.pitch_mod : int16_t(0);
        r.pitchBend = (params.mask & kParamPitchBend) != 0 ? params.pitch_bend : int16_t(0);
        if (r.volScale == 0x7fffffff) r.volScale = 1024;
        r.scaledVol = (int32_t(vol) * r.volScale) >> 10;
        if (r.scaledVol >= 128) r.scaledVol = 127;
        if (r.pan == -1 || r.pan == -2) r.pan = pan;
        r.origVol = vol;
        r.origPan = pan;
        r.mask = params.mask;
        if ((params.mask & kParamReg) != 0)
            for (int i = 0; i < 4; ++i) r.reg[i] = uint8_t(params.reg[i]);
        if (m_options.hostEngine) return startBlockSoundImpl(r);
        if (!engine.startBlockSound) throw Unsupported("SCREAM: starting a block sound needs the sound handlers, grains and voices (tasks A3b, A4b)");
        return engine.startBlockSound(r);
    }

    // snd_SoundIsStillPlaying [playsnd.c, SCREAM_D 0x11990, release 0x9538]: the handle itself when it names a sound that is still playing, 0 when not;
    // -1 stays -1.
    uint32_t Driver::soundIsStillPlaying(uint32_t handle)
    {
        if (handle == 0) return 0;
        if (handle == 0xffffffffu) return 0xffffffffu;
        return checkHandlerStillActive(handle).addr != 0 ? handle : 0u;
    }

    // snd_IsSoundALooper [playsnd.c, SCREAM_D 0x11a30, release 0x9584] -> snd_DoesSFXLoop [blocksnd.c, 0xbc18, release 0x6070]: bit 0 of the sound's flags
    // (no range check on `sound`, as the original: the EE sends indices of the bank it loaded).
    int32_t Driver::isSoundALooper(IopPtr<SFXBlock> bank, int32_t sound)
    {
        const SFXBlock block = m_arena.load<SFXBlock>(bank);
        const SFX sfx = m_arena.load<SFX>(block.FirstSound.addr + uint32_t(sound) * uint32_t(sizeof(SFX)));
        return int32_t(sfx.Flags & kSfxFlagLoops);
    }

    // snd_SetSoundParams [playsnd.c, SCREAM_D 0x11adc, release 0x95fc]: nothing happens for a handle that is not playing (reply 0); otherwise the
    // volume/pan/pitch changes (the engine's) and the reply is the handle. mask bits: 1 volume, 2 pan, 4 auto-pan, 8 pitch modifier, 0x10 pitch bend.
    uint32_t Driver::setSoundParams(uint32_t handle, uint32_t mask, int32_t vol, int32_t pan, int16_t pitchMod, int16_t pitchBend)
    {
        const IopPtr<GenericSoundHandler> h = checkHandlerStillActive(handle);
        if (h.addr == 0) return 0;
        if (m_options.hostEngine)
            setSoundParamsImpl(handle, mask, vol, pan, pitchMod, pitchBend);
        else
        {
            if (!engine.setSoundParams) throw Unsupported("SCREAM: snd_SetSoundParams needs the sound handlers and voices (tasks A3b, A4b)");
            engine.setSoundParams(h, mask, vol, pan, pitchMod, pitchBend);
        }
        return handle;
    }
}

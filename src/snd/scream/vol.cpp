// vol.c and pantable.c of SCREAM (task A3a): the master volumes of the volume groups, the playback mode, the pan-table choice and the volume
// adjustment of the playing voices. The ducker (snd_CheckDuckers) and the volume maker (snd_MakeVolumes) are task A3b's. Translated from
// SCREAM_D (-O0); each function names its debug address and the release offset of its counterpart.
//
// Host changes: CpuSuspendIntr pairs have no counterpart; g989Monitor (the monitor module's master-volume callback) is never set in the game and
// has no counterpart; a group index outside the 32-entry tables is refused (DV-105: the original writes outside gMasterVol).
#include "ga2/snd/scream_driver.h"

#include <cstring>

namespace ga2::snd::scream
{
    // snd_InitDuckers [vol.c, SCREAM_D 0x1bb20, release 0xe308]: four ducker slots without a source group; every group's duck multiplier at 1.0
    void Driver::initDuckers()
    {
        for (DuckerDef &d : m_duckers) d.source_group = -1;
        for (int i = 0; i < 15; ++i) m_groupDuckMult[size_t(i)] = 0x10000;
    }

    // snd_SetPlaybackMode [vol.c, SCREAM_D 0x1be2c, release 0xe48c]: 0 mono, 1 stereo, 2 surround [inferred from the start-up value]; stored as is
    void Driver::setPlaybackMode(uint32_t mode)
    {
        m_playbackMode = mode & 0xffffu;
    }

    // snd_SetMasterVolume [vol.c, SCREAM_D 0x1bc04, release 0xe358]: group 16 is the main volume (written to the SPU's two MVOL registers), groups 0..14
    // are the volume groups of the sounds (applied to the voices playing in them), 15 is refused.
    void Driver::setMasterVolume(int32_t which, int32_t volume)
    {
        if (volume > 1024) volume = 1024;
        if (volume < 0) volume = 0;
        if (which == 15)
        {
            showError(83);
            return;
        }
        if (which < 0 || which >= int32_t(kNumVolumeGroups)) throw ProtocolError("SCREAM SETMASTERVOL: group outside gMasterVol");
        m_masterVol[size_t(which)] = volume;
        // g989Monitor->master_vol_changed(which, volume) when a monitor is installed (never in the game)
        if (which != 16)
        {
            adjustAllChannelsMasterVolume(which);
            return;
        }
        const uint16_t v = uint16_t(((volume << 14) - volume) >> 10);   // 0..16383 (the value is not negative: volume is clamped)
        m_sd.setParam(0x981, v);
        m_sd.setParam(0xa81, v);
    }

    // snd_AdjustVolToGroup [vol.c, SCREAM_D 0x1d3e8, release 0xedd0]: a voice volume scaled by its group's master volume and duck multiplier, with a
    // squaring curve (u * u / 32766, sign kept). Groups of 15 and up pass the volume through.
    int16_t Driver::adjustVolToGroup(int16_t volume, int32_t group) const
    {
        if (group >= 15) return volume;
        if (volume >= 32767) volume = 32766;
        int32_t scale = int32_t(int64_t(m_masterVol.at(size_t(group))) * m_groupDuckMult.at(size_t(group)));   // mult, mflo
        if (scale < 0) scale += 0xffff;
        scale >>= 16;
        int32_t v = volume * scale;
        if (v < 0) v += 1023;
        v >>= 10;
        const int32_t sign = v < 0 ? -1 : 1;
        // v * v / 32766 (the largest volume) as the compiler's multiply-high sequence does it (0x80020009): hi(v*v * 0x80020009 as signed) + v*v, >> 14, minus the sign
        const int32_t square = v * v;
        const int32_t hi = int32_t((int64_t(square) * int64_t(int32_t(0x80020009u))) >> 32);
        const int32_t quotient = ((hi + square) >> 14) - (square >> 31);
        return int16_t(quotient * sign);
    }

    // snd_AdjustAllChannelsMasterVolume [vol.c, SCREAM_D 0x1d570, release 0xee98]: re-sets the left and right volume registers of every voice of
    // group `which` that is playing (status 1 or 4) and not paused (handler flag bit 1).
    void Driver::adjustAllChannelsMasterVolume(int32_t which)
    {
        if (which >= 15) return;
        lockVoiceAllocator(true);
        for (uint32_t i = 0; i < kNumVoices; ++i)
        {
            const VoiceAttributes v = m_arena.load<VoiceAttributes>(voiceAddress(i));
            // The original reads the owner's flags first, also for a free voice (owner 0: IOP address 22). A voice without an owner has status 0 or
            // 3 (free, hard-locked) and is skipped by the status test either way, so the read is left out.
            if (v.Owner.addr != 0 && (m_arena.load<GenericSoundHandler>(v.Owner).flags & 0x2) != 0) continue;
            if (v.Status != 1 && v.Status != 4) continue;
            if (v.VolGroup != which) continue;
            const uint32_t core = i / 24, voice = i - core * 24;
            const uint32_t entry = (core | (voice << 1)) & 0xffffu;
            m_sd.setParam(entry, uint16_t(uint16_t(adjustVolToGroup(v.Volume.left, v.VolGroup)) >> 1));
            m_sd.setParam(entry | 0x100u, uint16_t(uint16_t(adjustVolToGroup(v.Volume.right, v.VolGroup)) >> 1));
        }
        unlockVoiceAllocator();
    }

    // snd_SetPanMode [pantable.c, SCREAM_D 0x111ac, release 0x906c] with snd_SetPanTable [0x1117c, release 0x9060]: 0 and any unknown mode select
    // gPanTable1, 1 selects gPanTable2. The tables themselves (720 bytes each, used by snd_MakeVolumes, A3b) are not copied here: the choice is
    // recorded as the table's number.
    void Driver::setPanMode(int32_t mode)
    {
        m_panTable = mode == 1 ? 2 : 1;
    }
}

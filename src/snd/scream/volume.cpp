// vol.c of SCREAM, the A3b half (task A3b): the volume maker (a handler's volume and pan and a voice's tone volume and pan into the left and right
// voice volumes) and the duckers (a group's playing lowers the volume of other groups). Translated from SCREAM_D (-O0); each function names its debug
// address. snd_MakeVolumes and snd_CheckDuckers have no standalone counterpart in the release module (inlined; the release code was matched by the
// libsd calls and the voice volumes they produce, in the comparison).
#include "ga2/snd/scream_driver.h"

namespace ga2::snd::scream
{
    namespace
    {
        [[noreturn]] void divideByZero() { throw std::runtime_error("SCREAM: division by zero (the original traps with BREAK 7)"); } // UNVERIFIED: not executed by the recorded or synthetic runs
    }

    // snd_MakeVolumes [SCREAM_D 0x1be94]: the volume is a * 0x102 * toneVolume / 127 * volume / 127 (a = 127 in every call); 0 gives silence; mono
    // gives it to both sides; stereo takes the pan table's left / right gains at the angle pan + toneOffset + b (wrapped to 0..359, rotated by 90
    // degrees: angles < 270 + 90 index table 1 or 2 directly (front half), the rest the back half with the sign of the channels exchanged), keeps the
    // sign of the previous values in `out` (a voice that was phase-inverted stays so) and, when exactly one of them was negative, scales by the larger.
    void Driver::makeVolumes(int32_t a, int32_t b, int32_t volume, int32_t pan, int32_t toneVolume, int32_t toneOffset, uint32_t out)
    {
        ensureEngineData();
        int16_t *o = ap<int16_t>(out);   // left, right (a SpuVolume)
        int32_t total = (((a * 0x102 * toneVolume) / 0x7f) * volume) / 0x7f;
        if (total == 0)
        {
            o[0] = 0;
            o[1] = 0;
            return;
        }
        if (m_playbackMode == 1)
        {
            o[0] = int16_t(total);
            o[1] = int16_t(total);
            return;
        }
        const std::array<int16_t, 360> &table = m_panTables[m_panTable == 1 ? 0 : 1];
        int32_t angle = b + toneOffset + pan;
        while (angle > 0x167) angle -= 0x168;
        while (angle < 0) angle += 0x168;
        if (angle < 0x10e)
            angle += 0x5a;
        else
            angle -= 0x10e;
        int32_t left, right;
        if (angle < 0xb4)
        {
            left = (int32_t(table[size_t(angle) * 2]) * total) / 0x3fff;
            right = (int32_t(table[size_t(angle) * 2 + 1]) * total) / 0x3fff;
            if (o[0] < 0 && o[1] < 0)
            {
                left = -left; // UNVERIFIED: not executed by the recorded or synthetic runs
                right = -right;
            }
            if ((o[0] < 0 && -1 < o[1]) || (-1 < o[0] && o[1] < 0))
            {
                int32_t l0 = o[0], r0 = o[1];
                if (l0 < 0) l0 = -l0;
                if (r0 < 0) r0 = -r0;
                if (r0 < l0)
                {
                    int32_t m = o[0];
                    if (m < 0) m = -m;
                    if (m == 0) divideByZero();
                    left = left * (int32_t(o[0]) / m);
                    m = o[0];
                    if (m < 0) m = -m;
                    right = right * (int32_t(o[0]) / m);
                }
                else
                {
                    int32_t m = o[1];
                    if (m < 0) m = -m;
                    if (m == 0) divideByZero();
                    left = left * (int32_t(o[1]) / m);
                    m = o[1];
                    if (m < 0) m = -m;
                    right = right * (int32_t(o[1]) / m);
                }
            }
        }
        else
        {
            right = (int32_t(table[size_t(angle - 0xb4) * 2]) * total) / 0x3fff;
            left = (int32_t(table[size_t(angle - 0xb4) * 2 + 1]) * total) / 0x3fff;
            if (m_playbackMode != 2)
            {
                if (o[0] < 0 || o[1] < 0)
                {
                    if (o[0] < 0 && o[1] < 0)
                    {
                        if (left < right) // UNVERIFIED: not executed by the recorded or synthetic runs
                            right = -right;
                        else
                            left = -left; // UNVERIFIED: not executed by the recorded or synthetic runs
                    }
                    else if (o[0] < 0)
                        left = -left;
                    else
                        right = -right;
                }
                else if (right < left)
                    right = -right;
                else
                    left = -left;
            }
        }
        o[0] = int16_t(left);
        o[1] = int16_t(right);
    }

    // snd_CheckDuckers [SCREAM_D 0x1d998, release 0xf080]: every fourth tick. The groups that have a playing voice are collected; each ducker whose source
    // group plays pulls its current multiplier down by its attack step towards its full-duck value, one whose source is silent lets it up again by its release
    // step (to 1.0); the multiplier of every target group is the lowest of the duckers that name it, and a group whose multiplier changed has its voices'
    // volumes re-set (snd_AdjustAllChannelsMasterVolume).
    void Driver::checkDuckersImpl()
    {
        uint32_t playing = 0, targets = 0;
        lockVoiceAllocator(true);
        for (int32_t v = 0; v < 0x30; ++v)
        {
            const VoiceAttributes *r = vrec(v);
            if (r->Status == 1 || r->Status == 4) playing |= 1u << (uint32_t(int32_t(r->VolGroup)) & 0x1fu);
        }
        unlockVoiceAllocator();
        if (playing == 0) return;
        int32_t multiplier[15];
        for (int32_t &m : multiplier) m = 0x10000;
        for (DuckerDef &d : m_duckers)
        {
            uint32_t groups = 0;
            if (d.source_group != -1)
            {
                if (((1u << (uint32_t(d.source_group) & 0x1fu)) & playing) == 0)
                {
                    if (d.current_duck_mult != 0x10000)
                    {
                        d.current_duck_mult += d.release_time;
                        if (d.current_duck_mult > 0x10000 || d.current_duck_mult < 0) d.current_duck_mult = 0x10000;
                        groups = d.target_groups;
                    }
                }
                else
                {
                    if (d.current_duck_mult != d.full_duck_mult)
                    {
                        d.current_duck_mult -= d.attack_time;
                        if (d.current_duck_mult < d.full_duck_mult) d.current_duck_mult = d.full_duck_mult;
                    }
                    groups = d.target_groups;
                }
                if (groups != 0)
                    for (uint32_t g = 0; g < 15; ++g)
                        if (((1u << g) & groups) != 0 && d.current_duck_mult < multiplier[g]) multiplier[g] = d.current_duck_mult;
            }
            targets |= groups;
        }
        if (targets != 0)
            for (uint32_t g = 0; g < 15; ++g)
                if (m_groupDuckMult[g] != multiplier[g])
                {
                    m_groupDuckMult[g] = multiplier[g];
                    adjustAllChannelsMasterVolume(int32_t(g));
                }
    }

    // snd_SetMasterVolumeDucker [SCREAM_D 0x1e120, release 0xf2d0]: slot 0..3 takes the definition (a null one clears it); the attack and release times (16.16
    // seconds) become steps per check: the distance from the full-duck multiplier to 1.0 over the number of checks the time covers (time * 30 >> 16), each at
    // least 1.
    void Driver::setMasterVolumeDucker(int32_t slot, const DuckerDef *definition)
    {
        if (slot < 0 || slot >= 4) return;
        DuckerDef &d = m_duckers[size_t(slot)];
        if (definition == nullptr)
        {
            d.source_group = -1;
            return;
        }
        d = *definition;
        int32_t checks = (d.attack_time * 0x1e) >> 16;
        if (checks == 0) checks = 1;
        d.attack_time = (0x10000 - d.full_duck_mult) / checks;
        if (d.attack_time == 0) d.attack_time = 1;
        checks = (d.release_time * 0x1e) >> 16;
        if (checks == 0) checks = 1;
        d.release_time = (0x10000 - d.full_duck_mult) / checks;
        if (d.release_time == 0) d.release_time = 1;
        d.current_duck_mult = 0x10000;
    }
}

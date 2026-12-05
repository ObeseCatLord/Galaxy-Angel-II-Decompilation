// reverb.c, autoverb.c, autopan.c and the sound-parameter front of playsnd.c (task A3b): what the tick's snd_CheckVerb does, the auto-pan effect that
// SETSOUNDPARAMS can start, and the volume / pan / pitch setters. Translated from SCREAM_D (-O0); each function names its debug address and the
// release offset of its counterpart.
//
// Reverb. The commands that change the reverb (SETREVERBTYPE, SETREVERBDEPTH, AUTOVERB, SETREVERBEX, SETREVERBMODE, PREALLOCREVERBWORKAREA) are not in the
// game's traffic and are not translated, so the state snd_CheckVerb looks at (a pending change of the effect type, the depth ramps) stays idle: the
// function is translated whole, its idle path is verified, the rest carries the `// UNVERIFIED` mark.
#include "ga2/snd/scream_driver.h"

namespace ga2::snd::scream
{
    namespace
    {
        [[noreturn]] void divideByZero() { throw std::runtime_error("SCREAM: division by zero (the original traps with BREAK 7)"); } // UNVERIFIED: not executed by the recorded or synthetic runs
        constexpr uint32_t kEffectBeingEdited = 0x80000000u;
    }

    // snd_CheckVerb [reverb.c, SCREAM_D 0x13514, release 0xa548]: per tick: a pending effect-type change counts down (and then loads the reverb depths,
    // restarts the effect and releases the DMA channel), then the depth ramps of snd_AutoVerb advance.
    void Driver::checkVerbImpl()
    {
        // (the two countdowns are only ever non-zero after SETREVERBTYPE / SETREVERBMODE, which are not translated)
        for (uint32_t core = 0; core < 2; ++core)
        {
            if (m_awaitingReverbChangeTick[core] != 0 && (--m_awaitingReverbChangeTick[core]) == 0)
            {
                m_sd.setParam(0xb80u | core, uint16_t(m_reverbDepthL[core])); // UNVERIFIED: not executed by the recorded or synthetic runs
                m_sd.setParam(0xc80u | core, uint16_t(m_reverbDepthR[core]));
                m_sd.setCoreAttr(2u + core, 1);
                spuReq(m_awaitingReverbChange[core] - 1);
                m_awaitingReverbChange[core] = 0;
            }
        }
        autoVerbHandler();
    }

    // snd_SetReverbDepth_L [0x133c0, release 0xa49c]: sets a core's reverb depths (and writes them unless an effect change is pending)
    void Driver::setReverbDepthL(uint32_t core, int16_t left, int16_t right)
    {
        m_reverbDepthL[core] = left; // UNVERIFIED: not executed by the recorded or synthetic runs
        m_reverbDepthR[core] = right;
        if (m_awaitingReverbChange[core] == 0)
        {
            m_sd.setParam((core & 0xffffu) | 0xb80u, uint16_t(m_reverbDepthL[core])); // UNVERIFIED: not executed by the recorded or synthetic runs
            m_sd.setParam((core & 0xffffu) | 0xc80u, uint16_t(m_reverbDepthR[core]));
        }
    }

    // snd_AutoVerbHandler [autoverb.c, 0x5604, release 0x3088]: the depth ramps of the two cores' left and right reverb depths (a step per tick up to a
    // target), set by snd_AutoVerb
    void Driver::autoVerbHandler()
    {
        for (uint32_t core = 0; core < 2; ++core)
        {
            // gVerbFX: left step at halfword 10 (byte 0x14), left target at 12 (0x18), right step at 24 (0x30), right target at 26 (0x34), per core 0x38 bytes
            int16_t *fx = m_verbFX[core].data();
            if (fx[10] != 0)
            {
                int32_t v = int32_t(m_reverbDepthL[core]) + int32_t(fx[10]); // UNVERIFIED: not executed by the recorded or synthetic runs
                if ((fx[10] > 0 && fx[12] < v) || (fx[10] < 0 && v < fx[12])) v = fx[12];
                setReverbDepthL(core, int16_t(v), m_reverbDepthR[core]);
                if (v == fx[12]) fx[10] = 0;
            }
            if (fx[24] != 0)
            {
                int32_t v = int32_t(m_reverbDepthR[core]) + int32_t(fx[24]); // UNVERIFIED: not executed by the recorded or synthetic runs
                if ((fx[24] > 0 && fx[26] < v) || (fx[24] < 0 && v < fx[26])) v = fx[26];
                setReverbDepthL(core, m_reverbDepthL[core], int16_t(v));
                if (v == fx[26]) fx[24] = 0;
            }
        }
    }

    // snd_SetSoundVolPan [playsnd.c, 0x11a80, release 0x95a4], snd_SetSoundPitchBend [0x11e64, release 0x980c], snd_SetSoundPitchModifier [0x11ebc, release 0x9854]:
    // the API's wrappers: the master tick is locked around the handler's change
    void Driver::setSoundVolPan(uint32_t handle, int32_t volume, int32_t pan)
    {
        lockMasterTick();
        setSFXVolPan(handle, volume, pan, 0);
        unlockMasterTick();
    }
    void Driver::setSoundPitchBend(uint32_t handle, int16_t bend)
    {
        lockMasterTick();
        setSFXPitchbend(handle, bend);
        unlockMasterTick();
    }
    void Driver::setSoundPitchModifier(uint32_t handle, int16_t modifier)
    {
        lockMasterTick();
        setSFXPitchModifier(handle, modifier);
        unlockMasterTick();
    }

    // snd_SetSoundParams [playsnd.c, 0x11adc, release 0x95fc] after the handle check: mask bit 0 volume, 1 pan, 2 auto-pan (to `pan`, at once over
    // 30 ticks; it replaces a pan change), 3 pitch modifier, 4 pitch bend. The reply is the handle (the front's).
    void Driver::setSoundParamsImpl(uint32_t handle, uint32_t mask, int32_t vol, int32_t pan, int16_t pitchMod, int16_t pitchBend)
    {
        uint32_t m = mask;
        if ((m & 4) != 0 && (m & 2) != 0) m &= 0xfffffffdu;
        const int32_t volume = (m & 1) != 0 ? vol : 0x7fffffff;
        const int32_t pan2 = (m & 2) != 0 ? pan : -2;
        if ((m & 1) != 0 || (m & 2) != 0) setSoundVolPan(handle, volume, pan2);
        if ((m & 4) != 0) autoPan(handle, pan, 0, 0x1e, 4);
        if ((m & 8) != 0) setSoundPitchModifier(handle, pitchMod);
        if ((m & 0x10) != 0) setSoundPitchBend(handle, pitchBend);
    }

    // snd_AutoPan [autopan.c, SCREAM_D 0x3ca4, release 0x2318]: pan the sound to `pan` (degrees) over `time` ticks, the short way round unless `rate` asks
    // for a direction; mode 4 scales the time by the distance (the SETSOUNDPARAMS mode), mode 3 re-aims a running pan. The effect is a BasicEffect with
    // the handler (snd_AutoPanHandler steps it each tick); with no effect left over the pan is set at once.
    void Driver::autoPan(uint32_t handle, int32_t pan, int32_t rate, int32_t time, int32_t mode)
    {
        bool added = false;
        lockMasterTick();
        const IopPtr<GenericSoundHandler> found = checkHandlerStillActive(handle);
        if (found.addr == 0)
        {
            unlockMasterTick();
            return;
        }
        const uint32_t handler = found.addr;
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        int32_t distance = pan - h->SH.Current_Pan;
        int32_t direction = rate;
        if (rate == 0) direction = 1;
        if (direction > 0 && distance < 0) distance += 0x168;
        if (direction < 0 && 0 < distance) distance -= 0x168;
        if (rate == 0)
        {
            const int32_t magnitude = distance < 0 ? -distance : distance;
            if (magnitude > 0xb4)
            {
                direction = -direction;
                distance -= 0x168;
            }
        }
        int32_t duration = time;
        if (mode == 4)
        {
            const int32_t magnitude = distance < 0 ? -distance : distance;
            duration = (magnitude * time) / 0xb4;
        }
        if (duration == 0)
        {
            removeEffect(handler, 4);
            setSoundVolPan(handle, 0x7fffffff, pan);
            unlockMasterTick();
            return;
        }
        if (distance == 0)
        {
            removeEffect(handler, 4);
            unlockMasterTick();
            return;
        }
        uint32_t effect = findEffect(handler, 4);
        if (effect == 0)
        {
            effect = getFreeBasicEffect();
            if (effect == 0)
            {
                setSoundVolPan(handle, 0x7fffffff, pan);
                unlockMasterTick();
                return;
            }
            ap<EffectChain>(effect)->Flags |= 4;
            ap<EffectChain>(effect)->proc = IopFn{1};   // snd_AutoPanHandler (the host's effect procedure number 1)
            added = true;
        }
        else
        {
            ap<EffectChain>(effect)->Flags |= kEffectBeingEdited;
            if (mode == 3)
            {
                // (only snd_AutoPan's mode 3 re-aims a running pan)
                int32_t remaining = pan - int32_t(ap<BasicEffect>(effect)->destination);
                if (direction > 0 && remaining < 0) remaining += 0x168;
                if (direction < 0 && 0 < remaining) remaining -= 0x168;
                if (remaining == 0)
                {
                    removeEffect(handler, 4);
                    setSoundVolPan(handle, 0x7fffffff, pan);
                    unlockMasterTick();
                    return;
                }
                if (remaining == 0) divideByZero();
                duration = (distance * duration) / remaining;
                if (duration < 0) duration = -duration;
                if (duration < 1) duration = 1;
            }
        }
        BasicEffect *e = ap<BasicEffect>(effect);
        const int32_t magnitude = distance < 0 ? -distance : distance;
        if (magnitude < duration)
        {
            if (distance == 0) divideByZero();
            duration = duration / distance;
            if (duration < 0) duration = -duration;
            e->delta_time = int16_t(duration);
            e->ec.delta_type = 1;
            e->ec.delta_counter = e->delta_time;
            e->delta_value = distance < 0 ? int16_t(-1) : int16_t(1);
        }
        else
        {
            if (duration == 0) divideByZero();
            e->delta_value = int16_t((distance << 5) / duration);
            e->ec.delta_type = 0;
            e->ec.delta_counter = 0;
        }
        e->destination = int16_t(pan);
        if (added)
            addEffectToHandler(handler, effect);
        else
            e->ec.Flags &= ~kEffectBeingEdited;
        unlockMasterTick();
    }

    // snd_AutoPanHandler [autopan.c, 0x421c, release 0x2648]: one step of the pan effect: the pan moves by delta_value (a whole degree per step, or
    // 1/32 degree steps accumulated in the handler's pan when the step is small); the effect ends when the destination is reached or passed.
    int32_t Driver::autoPanHandler(uint32_t effect, uint32_t handler)
    {
        BasicEffect *e = ap<BasicEffect>(effect);
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        int32_t step = int32_t(e->delta_value);
        if (step < 0) step = -step;
        int16_t next;
        if (step < 2)
            next = int16_t(h->SH.Current_Pan + e->delta_value);
        else
            next = int16_t((int32_t(h->SH.Current_Pan) * 0x20 + int32_t(e->delta_value)) >> 5);
        int16_t wrapped;
        if (next < 0x168 || h->SH.Current_Pan <= e->destination)
        {
            if (next < 0 && h->SH.Current_Pan < e->destination)
                wrapped = int16_t(e->destination - 0x168);
            else
                wrapped = e->destination;
        }
        else
            wrapped = int16_t(e->destination + 0x168); // UNVERIFIED: not executed by the recorded or synthetic runs
        if (((e->delta_value < 1 || next <= wrapped) || wrapped <= h->SH.Current_Pan) && ((-1 < e->delta_value || wrapped <= next) || h->SH.Current_Pan <= wrapped))
        {
            if (next < 0)
                next = int16_t(next + 0x168);
            else if (next > 0x167)
                next = int16_t(next - 0x168); // UNVERIFIED: not executed by the recorded or synthetic runs
        }
        else
            next = e->destination;
        setSoundVolPan(h->SH.OwnerID, 0x7fffffff, int32_t(next));
        if (next == e->destination)
            removeEffectFromHandler(handler, effect);
        else if (e->ec.delta_type == 1)
            e->ec.delta_counter = e->delta_time;
        return 0;
    }

    // snd_AutoVol [autovol.c, SCREAM_D 0x5ae0, release 0x31e0]: fade the sound's volume to `volume` over `time` ticks (-4: to 0, then stop the sound); with
    // mode 3 a fade in progress is re-aimed. The same effect as snd_AutoPan with the volume for the pan and no wrap-around.
    void Driver::autoVol(uint32_t handle, int32_t volume, int32_t time, int32_t mode)
    {
        bool added = false;
        lockMasterTick();
        const IopPtr<GenericSoundHandler> found = checkHandlerStillActive(handle);
        if (found.addr == 0)
        {
            unlockMasterTick();
            return;
        }
        const uint32_t handler = found.addr;
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        const bool stopAtEnd = volume == -4;
        int32_t target = volume;
        if (stopAtEnd) target = 0;
        if (time == 0)
        {
            removeEffect(handler, 2);
            if (stopAtEnd)
                stopSound(handle);
            else
                setSoundVolPan(handle, target, -2);
            unlockMasterTick();
            return;
        }
        const int16_t current = h->App_Vol;
        const int32_t distance = target - current;
        if (distance == 0)
        {
            removeEffect(handler, 2);
            unlockMasterTick();
            return;
        }
        uint32_t effect = findEffect(handler, 2);
        int32_t duration = time;
        if (effect == 0)
        {
            effect = getFreeBasicEffect();
            if (effect == 0)
            {
                setSoundVolPan(handle, target, -2);
                unlockMasterTick();
                return;
            }
            ap<EffectChain>(effect)->Flags |= 2;
            ap<EffectChain>(effect)->proc = IopFn{2};   // snd_AutoVolHandler (the host's effect procedure number 2)
            added = true;
        }
        else
        {
            ap<EffectChain>(effect)->Flags |= kEffectBeingEdited;
            if (mode == 3)
            {
                // (only mode 3 re-aims a running fade)
                const int32_t remaining = target - int32_t(ap<BasicEffect>(effect)->destination);
                if (remaining == 0)
                {
                    removeEffect(handler, 2);
                    setSoundVolPan(handle, target, -2);
                    unlockMasterTick();
                    return;
                }
                duration = (distance * time) / remaining;
                if (duration < 0) duration = -duration;
                if (duration < 1) duration = 1;
            }
        }
        BasicEffect *e = ap<BasicEffect>(effect);
        const int32_t magnitude = distance < 0 ? -distance : distance;
        if (magnitude < duration)
        {
            duration = duration / distance;
            if (duration < 0) duration = -duration;
            e->delta_time = int16_t(duration);
            e->ec.delta_type = 1;
            e->ec.delta_counter = e->delta_time;
            e->delta_value = target < current ? int16_t(-1) : int16_t(1);
        }
        else
        {
            e->delta_value = int16_t((distance * 0x20) / duration);
            e->ec.delta_type = 0;
            e->ec.delta_counter = 0;
        }
        e->destination = stopAtEnd ? int16_t(-4) : int16_t(target);
        if (added)
            addEffectToHandler(handler, effect);
        else
            e->ec.Flags &= ~kEffectBeingEdited;
        unlockMasterTick();
    }

    // snd_AutoVolHandler [autovol.c, 0x5f30, release 0x3494]: one step of the fade (a whole unit, or 1/32 unit steps when the step is small); at the end the effect
    // goes, and a fade to "stop" (destination -4) stops the sound: the handler returns 1 for that.
    int32_t Driver::autoVolHandler(uint32_t effect, uint32_t handler)
    {
        BasicEffect *e = ap<BasicEffect>(effect);
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        bool stopAtEnd = e->destination == -4;
        if (stopAtEnd) e->destination = 0;
        int32_t step = int32_t(e->delta_value);
        if (step < 0) step = -step;
        int16_t next;
        if (step < 2)
            next = int16_t(h->App_Vol + e->delta_value);
        else
            next = int16_t((int32_t(h->App_Vol) * 0x20 + int32_t(e->delta_value)) >> 5);
        if ((e->delta_value > 0 && e->destination < next) || (e->delta_value < 0 && next < e->destination)) next = e->destination;
        setSoundVolPan(h->SH.OwnerID, -int32_t(next), -2);
        if (next == e->destination)
            removeEffectFromHandler(handler, effect);
        else
        {
            if (e->ec.delta_type == 1) e->ec.delta_counter = e->delta_time;
            if (stopAtEnd) e->destination = -4;
            stopAtEnd = false;
        }
        return stopAtEnd ? 1 : 0;
    }
}

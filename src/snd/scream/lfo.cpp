// LFO.c of SCREAM (task A3b): the four low-frequency oscillators every block sound handler can run (volume, pan, pitch modifier, pitch bend, the rate or
// depth of another LFO) and the tick that steps them. Translated from SCREAM_D (-O0); each function names its debug address and the release offset of its
// counterpart.
//
// An LFO is an LFOTracker inside its handler. A running one is on the list gActiveLFOs (up to ten); the tick (every second tick: snd_HandleLFOs)
// steps each by two (`next_step` is a 27-bit phase, 16 fractional bits of a 2048-entry table index), computes its shape and writes the result into the
// handler's LFO_Vol / LFO_Pan / LFO_PM / LFO_PB, then updates what changed.
//
// Host changes: gLFO_sine is generated (DV-115: int(cos(2 pi i / 2048) * 32767), identical to the module's table); the function-pointer table gLFOFuncs
// is a switch.
#include "ga2/snd/scream_driver.h"

#include <cmath>

namespace ga2::snd::scream
{
    // The module's tables are formulas of the host's: the LFO's sine table (a cosine, 2048 entries, truncated), and the two pan tables (180 left / right
    // pairs, one per half degree of a quarter circle: cos / sin of the angle for table 1, a triangle for table 2). Each was compared with the module's
    // data when written (tools in the private root), and the replay compares every LFO value, every voice volume and the random generator's state with the real driver's.
    void Driver::ensureEngineData()
    {
        if (m_engineDataReady) return;
        m_engineDataReady = true;
        for (int i = 0; i < 2048; ++i) m_lfoSine[size_t(i)] = int16_t(int(std::cos(2.0 * 3.14159265358979323846 * i / 2048.0) * 32767.0));
        for (int i = 0; i < 180; ++i)
        {
            m_panTables[0][size_t(2 * i)] = int16_t(int(std::cos(double(i) * 3.14159265358979323846 / 360.0) * 16383.0));
            m_panTables[0][size_t(2 * i + 1)] = int16_t(int(std::sin(double(i) * 3.14159265358979323846 / 360.0) * 16383.0));
            if (i < 90)
            {
                m_panTables[1][size_t(2 * i)] = 16383;
                m_panTables[1][size_t(2 * i + 1)] = int16_t(i * 182);
            }
            else if (i == 90)
            {
                m_panTables[1][size_t(2 * i)] = 16383;
                m_panTables[1][size_t(2 * i + 1)] = 16383;
            }
            else
            {
                m_panTables[1][size_t(2 * i)] = int16_t((180 - i) * 182);
                m_panTables[1][size_t(2 * i + 1)] = 16383;
            }
        }
    }

    // gLFOFuncs[type] [release: snd_LFO_TYPE_OFF 0x18fc, SINE 0x1904, SQUARE 0x1920, TRIANGLE 0x1940, SAW 0x19bc, RAND 0x1a14]: the shape at a phase (0..2047),
    // a value in -32767..32767. RAND keeps its state in state_hold1 / state_hold2 and last value in state_hold1.
    int32_t Driver::lfoShape(uint32_t type, uint32_t lfoAddress, int32_t phase)
    {
        LFOTracker *l = ap<LFOTracker>(lfoAddress);
        switch (type)
        {
        case 0: return 0;                                                        // snd_LFO_TYPE_OFF [0x2d3c]
        case 1: return int32_t(m_lfoSine.at(size_t(phase)));                     // snd_LFO_TYPE_SINE [0x2d70]
        case 2: return phase < l->state_hold1 ? 0x7fff : -0x7fff;                // snd_LFO_TYPE_SQUARE [0x2dc8]: the duty cycle is state_hold1
        case 3:                                                                  // snd_LFO_TYPE_TRIANGLE [0x2e24]
        {
            int32_t v;
            if (phase < 0x200)
            {
                v = phase * 0x7fff;
                if (v < 0) v += 0x1ff;
                v >>= 9;
            }
            else if (phase < 0x600)
            {
                int32_t t = (phase - 0x200) * 0xfffe;
                if (t < 0) t += 0x3ff;
                v = 0x7fff - (t >> 10);
            }
            else
            {
                int32_t t = (phase - 0x600) * 0x7fff;
                if (t < 0) t += 0x1ff;
                v = (t >> 9) - 0x7fff;
            }
            return v;
        }
        case 4:                                                                  // snd_LFO_TYPE_SAW [0x2f38]
        {
            if (phase < 0x400) return (phase * 0x7fff) / 0x3ff;
            int32_t t = (phase - 0x400) * 0x7fff;
            if (t < 0) t += 0x3ff;
            return (t >> 10) - 0x7fff;
        }
        case 5:                                                                  // snd_LFO_TYPE_RAND [0x3000]: a new random level each half period
        {
            // (no bank of the recordings holds a random LFO; the synthetic streams do)
            if (phase < 0x400 || l->state_hold2 != 1)
            {
                if (phase < 0x400 && l->state_hold2 == 0)
                {
                    l->state_hold2 = 1;
                    const uint32_t a = randomUInt16(), b = randomUInt16();
                    l->state_hold1 = int32_t(0u - (a & 0x7fffu) * (b & 1u));
                }
            }
            else
            {
                l->state_hold2 = 0;
                const uint32_t a = randomUInt16();
                l->state_hold1 = int32_t(((a & 0x7fffu) - 0x3fffu) * 2u);
            }
            return l->state_hold1;
        }
        default: // UNVERIFIED: not executed by the recorded or synthetic runs
            // gLFOFuncs has six entries; the original calls through whatever follows the table (the type is set by LFO_SETTINGS from a bank byte)
            throw Unsupported("SCREAM: an LFO shape outside gLFOFuncs"); // UNVERIFIED: not executed by the recorded or synthetic runs
        }
    }

    // snd_GetLFO [0x3134, release 0x2280]: steps the oscillator by `steps` times its step size and returns its shape at the phase it had; setup flag 0 inverts it
    int32_t Driver::getLFO(uint32_t lfoAddress, int32_t steps)
    {
        LFOTracker *l = ap<LFOTracker>(lfoAddress);
        const int32_t phase = l->next_step;
        l->next_step = int32_t(uint32_t(l->next_step) + uint32_t(steps) * l->step_size);
        if (l->next_step > 0x7ffffff) l->next_step -= 0x8000000;
        int32_t value = lfoShape(l->type, lfoAddress, phase >> 16);
        if ((l->setup_flags & 1) != 0) value = -value;
        return value;
    }

    // snd_InitLFO [0x3244, release 0x1aac]: a random LFO starts with a random level; the depth is worked out and the oscillator joins the active list and
    // runs once
    void Driver::initLFO(uint32_t lfoAddress)
    {
        LFOTracker *l = ap<LFOTracker>(lfoAddress);
        if (l->type == 5)
        {
            // (no bank of the recordings holds a random LFO; the synthetic streams do)
            const uint32_t a = randomUInt16(), b = randomUInt16();
            l->state_hold1 = int32_t(0u - (a & 0x7fffu) * (b & 1u));
            l->state_hold2 = 1;
        }
        calcLFODepth(lfoAddress);
        lockMasterTick();
        if (insertLFO(lfoAddress) != 0) doOneLFO(lfoAddress);
        unlockMasterTick();
    }

    // snd_InsertLFO [0x3504, release 0x1c0c]: onto the end of gActiveLFOs (ten at most: 0 when it is full; 1 when it was on the list already)
    int32_t Driver::insertLFO(uint32_t lfoAddress)
    {
        LFOTracker *l = ap<LFOTracker>(lfoAddress);
        if ((l->running_flags & 1) != 0) return 1;
        if (m_numLFOsInUse == 10) return 0;   // (only the synthetic streams run ten LFOs at once)
        ++m_numLFOsInUse;
        l->next = {0};
        l->running_flags |= 1;
        if (m_activeLFOs == 0)
            m_activeLFOs = lfoAddress;
        else
        {
            uint32_t at = m_activeLFOs;
            while (ap<LFOTracker>(at)->next.addr != 0) at = ap<LFOTracker>(at)->next.addr;
            ap<LFOTracker>(at)->next = {lfoAddress};
        }
        return 1;
    }

    // snd_RemoveLFO [0x33c0, release 0x1b84]
    void Driver::removeLFO(uint32_t lfoAddress)
    {
        LFOTracker *l = ap<LFOTracker>(lfoAddress);
        l->running_flags &= 0xfeu;
        if (m_activeLFOs == lfoAddress)
        {
            m_activeLFOs = l->next.addr;
            --m_numLFOsInUse;
            return;
        }
        uint32_t at = m_activeLFOs;
        while (at != 0 && ap<LFOTracker>(at)->next.addr != lfoAddress) at = ap<LFOTracker>(at)->next.addr;
        if (at != 0)
        {
            ap<LFOTracker>(at)->next = ap<LFOTracker>(ap<LFOTracker>(at)->next.addr)->next;
            --m_numLFOsInUse;
        }
    }

    // snd_RemoveLFOsForHandler [0x3328, release 0x1b44]: all four of a block sound handler's oscillators
    void Driver::removeLFOsForHandler(uint32_t handler)
    {
        for (uint32_t i = 0; i < 4; ++i) removeLFO(handler + 0x54u + i * 0x30u);
    }

    // snd_CalcLFODepth [0x3b20, release 0x21a4]: the size of the oscillator's swing from its depth setting and its target: volume (the sound's own volume,
    // scaled), pan (180 degrees), pitch modifier (a fixed 0x17d0 scale), pitch bend (the 16-bit range)
    void Driver::calcLFODepth(uint32_t lfoAddress)
    {
        LFOTracker *l = ap<LFOTracker>(lfoAddress);
        switch (l->target)
        {
        case 1: l->range = (int32_t(ap<SFX>(ap<BlockSoundHandler>(l->handler.addr)->SH.Sound.addr)->Vol) * int32_t(l->depth)) >> 10; break;
        case 2: l->range = int32_t(uint32_t(l->depth) * 0xb4u) >> 10; break;
        case 3: l->range = int32_t(uint32_t(l->depth) * 0x17d0u) >> 10; break;
        case 4: l->range = int32_t(uint32_t(l->depth) * 0x7fffu) >> 10; break;
        default: break;
        }
        l->last_lfo = 0;
    }

    // snd_DoOneLFO [0x3650, release 0x1ca8]: one step of one oscillator, and what it changed: bit 0 the handler's LFO volume (or pan), bit 1 its pitch.
    // Targets 5 and 6 move the step size / depth of the oscillator named by target_extra instead.
    uint8_t Driver::doOneLFO(uint32_t lfoAddress)
    {
        LFOTracker *l = ap<LFOTracker>(lfoAddress);
        uint8_t changed = 0;
        const uint32_t handlerAddress_ = l->handler.addr;
        BlockSoundHandler *h = ap<BlockSoundHandler>(handlerAddress_);
        switch (l->target)
        {
        case 1:
        {
            int32_t v = getLFO(lfoAddress, 2);
            v = l->range * (v - 0x7fff);
            changed = int32_t(h->LFO_Vol) != (v >> 16) ? 1 : 0;
            if (changed) h->LFO_Vol = int16_t(uint32_t(v) >> 16);
            break;
        }
        case 2:
        {
            int32_t v = getLFO(lfoAddress, 2);
            v = (l->range * v) >> 15;
            changed = h->LFO_Pan != v ? 1 : 0;
            if (changed) h->LFO_Pan = int16_t(v);
            break;
        }
        case 3:
        {
            int32_t v = getLFO(lfoAddress, 2);
            v = (v * l->range) >> 15;
            if (v != h->LFO_PM)
            {
                h->LFO_PM = int16_t(v);
                changed = 2;
            }
            break;
        }
        case 4:
        {
            int32_t v = getLFO(lfoAddress, 2);
            v = (v * l->range) >> 15;
            if (v != h->LFO_PB)
            {
                h->LFO_PB = int16_t(v);
                changed = 2;
            }
            break;
        }
        case 5:
        {
            // (no bank of the recordings holds an LFO that modulates another's rate; the synthetic streams do)
            LFOTracker *t = ap<LFOTracker>(handlerAddress_ + 0x54u + uint32_t(l->target_extra) * 0x30u);
            const int32_t v = getLFO(lfoAddress, 2);
            const uint32_t scaled = ((t->orig_step_size >> 8) * uint32_t(l->depth)) >> 10;
            t->step_size = t->orig_step_size + uint32_t((int32_t(scaled * uint32_t(v)) >> 15) * 0x100);
            break;
        }
        case 6:
        {
            // (no bank of the recordings holds an LFO that modulates another's depth; the synthetic streams do)
            const uint32_t targetAddress = handlerAddress_ + 0x54u + uint32_t(l->target_extra) * 0x30u;
            LFOTracker *t = ap<LFOTracker>(targetAddress);
            const int32_t v = getLFO(lfoAddress, 2);
            t->depth = uint16_t(int16_t(t->orig_depth) + int16_t(int32_t((uint32_t(l->depth) * t->orig_depth >> 10) * uint32_t(v)) >> 15));
            calcLFODepth(targetAddress);
            break;
        }
        default: break; // UNVERIFIED: not executed by the recorded or synthetic runs
        }
        return changed;
    }

    // snd_HandleLFOs [0x3a20, release 0x2108]: on every second tick each running oscillator steps; a changed volume or pan goes to the handler's voices
    // (snd_SetSFXVolPan, from the LFO), a changed pitch likewise
    void Driver::handleLFOsImpl()
    {
        if ((m_tick & 1u) != 0) return;
        for (uint32_t at = m_activeLFOs; at != 0; at = ap<LFOTracker>(at)->next.addr)
        {
            const uint8_t changed = doOneLFO(at);
            if ((changed & 1u) != 0) setSFXVolPan(ap<BlockSoundHandler>(ap<LFOTracker>(at)->handler.addr)->SH.OwnerID, 0x7fffffff, -2, 1);
            if ((changed & 2u) != 0) updateSFXPitch(ap<LFOTracker>(at)->handler.addr);
        }
    }

    Driver::EngineGlobals Driver::engineGlobals()
    {
        ensureEngineTables();
        EngineGlobals g;
        g.activeLFOs = m_activeLFOs;
        g.numLFOsInUse = m_numLFOsInUse;
        g.blockGlobalReg = m_blockGlobalReg;
        g.duckers = m_duckers;
        g.masterVol = m_masterVol;
        g.groupDuck = m_groupDuckMult;
        g.playbackMode = m_playbackMode;
        g.panTable = m_panTable;
        g.reverbDepthL = m_reverbDepthL;
        g.reverbDepthR = m_reverbDepthR;
        g.awaitingReverbChange = m_awaitingReverbChange;
        g.awaitingReverbChangeTick = m_awaitingReverbChangeTick;
        g.verbFX = m_verbFX;
        g.r250Index = m_r250Index;
        g.r250Buffer = m_r250Buffer;
        g.tick = m_tick;
        g.lockMasterTick = m_lockMasterTick;
        g.activeHead = m_activeSoundListHead.addr;
        g.activeTail = m_activeSoundListTail.addr;
        g.blockListHead = m_blockListHead.addr;
        g.effectTable = m_basicEffectTable;
        return g;
    }
}

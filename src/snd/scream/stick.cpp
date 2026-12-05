// stick.c of SCREAM (task A4b): the master-tick lock and the sound tick. Translated from SCREAM_D (-O0); each function names its debug address and
// the release offset of its counterpart (the release module is what the game runs and the oracle).
//
// The tick. The original runs it on a thread of priority 9 that a hardware timer wakes 240 times a second (153,600 IOP cycles each); the host has no
// thread and no timer: the owner of the clock calls soundTickHandler() at the same boundaries (advanceTicks), or at the instants the reference's
// timer fired (the comparison tool). The handler itself is the module's, including what the lock tests make of a fire that lands inside a command:
//   * snd_LockMasterTick / snd_UnlockMasterTick only count; snd_UnlockMasterTick does not run the tick work that a fire skipped while the lock was
//     held (scream-design.md section 4 said it did; the code does not: DV-110);
//   * a fire while the master tick or the voice allocator is locked adds one to gTickAttentionNeeded and does nothing else;
//   * every other fire adds one too, scans the playing voices once, and then runs the tick body once for each counted fire (sTick advances once per
//     body run), so after skipped fires one fire runs several bodies in a row.
#include "ga2/snd/scream_driver.h"

namespace ga2::snd::scream
{
    namespace
    {
        constexpr uint32_t kEntryEnvx = 0x500;   // sceSdGetParam entry of a voice's envelope register (ENVX)
    }

    // snd_UnlockMasterTick [SCREAM_D 0x16f30, release 0xbe90]: error 36 when the count would go below zero (it cannot: a zero count is left alone)
    void Driver::unlockMasterTickRaw()
    {
        if (m_lockMasterTick == 0) return;
        --m_lockMasterTick;
        if (m_lockMasterTick < 0) showError(36);
    }

    // snd_SoundTickHandler [SCREAM_D 0x16fbc, release 0xbed8]: the entry (the fire is counted, a lock defers it, the playing voices are looked at) and the body
    // (once per counted fire). The host's single thread runs them one after the other (soundTickHandler); the comparison tool, which has to put a command
    // that the real driver ran between them in its place, calls the two halves itself.
    int32_t Driver::soundTickHandler()
    {
        if (tickEnter()) tickBodies();
        return 0;
    }

    // The first half of snd_SoundTickHandler: false when the fire was deferred (the handler is already running: a fire inside a fire; a lock is held) or
    // there is nothing to do; true when tickBodies() has to run.
    bool Driver::tickEnter()
    {
        if (m_tickInHandler != 0) return false;
        m_tickInHandler = 1;
        struct Reset   // the original has no exceptions; a seam that throws must not leave the handler marked as running
        {
            int32_t &flag;
            bool armed = true;
            ~Reset() { if (armed) flag = 0; }
        } reset{m_tickInHandler};
        // UNVERIFIED against the real module: no recorded or synthetic fire landed while a lock was held (the unit tests cover the deferral and the catch-up)
        if (m_valloc.voiceAllocatorInUse != 0 || m_lockMasterTick != 0)
        {
            ++m_valloc.tickAttentionNeeded;
            return false;
        }
        ++m_valloc.tickAttentionNeeded;
        // the playing voices: one whose envelope has run down is finished (when it was keyed off) or counted down to a key-off (when it was keyed on:
        // a voice that never sounds, e.g. a sample with a zero envelope, is keyed off after four ticks)
        for (uint32_t walk = m_valloc.playingListHead.addr; walk != 0; walk = m_arena.load<VoiceAttributes>(walk).playlist.addr)
        {
            const int32_t voice = m_arena.load<VoiceAttributes>(walk).voice;
            const uint32_t core = uint32_t(voice) / kVoicesPerCore, voiceInCore = uint32_t(voice) % kVoicesPerCore, bit = 1u << voiceInCore;
            if ((m_valloc.awaitingKeyOn[core] & bit) != 0) continue;
            const int16_t envelope = int16_t(m_sd.getParam((kEntryEnvx | (voiceInCore << 1) | core) & 0xffffu));
            if (envelope == 0)
            {
                if ((m_valloc.keyedOffVoices[core] & bit) != 0)
                    voiceIsDone(uint32_t(voice));
                else if ((m_valloc.keyedOnVoices[core] & bit) != 0)
                {
                    uint8_t &state = m_valloc.autoFreeState[uint32_t(voice)];
                    state = uint8_t(state - 1);
                    if (int8_t(state) == 0)
                        keyOffVoice(uint32_t(voice));
                    else if (int8_t(state) < 0)
                        state = 4;
                }
            }
            else
                m_valloc.autoFreeState[uint32_t(voice)] = 4;
        }
        reset.armed = false;   // the handler stays marked as running until tickBodies() has run
        return true;
    }

    // The second half: the tick body, once per counted fire
    void Driver::tickBodies()
    {
        while (tickBodyStep()) {}
    }

    // One stage of the tick body (the comparison tool puts the commands that the real driver ran between two of them in their places): 0 sTick++ and
    // snd_UpdateHandlers, 1 snd_StopPendingVoices, 2 snd_StartPendingVoices, 3 snd_CheckVerb, snd_HandleLFOs and (every fourth tick) snd_CheckDuckers. True while
    // more stages (of this fire or of a fire that was counted while the tick was locked) follow.
    bool Driver::tickBodyStep()
    {
        if (m_tickInHandler == 0) return false;
        struct Reset   // a seam that throws must not leave the handler marked as running
        {
            Driver &d;
            bool armed = true;
            ~Reset() { if (armed) { d.m_tickInHandler = 0; d.m_tickStage = 0; } }
        } reset{*this};
        if (m_valloc.tickAttentionNeeded <= 0)   // UNVERIFIED: not executed by the recorded or synthetic runs (a body step with no fire counted)
        {
            m_valloc.tickAttentionNeeded = 0;
            m_tickInHandler = 0;
            m_tickStage = 0;
            reset.armed = false;
            return false;
        }
        switch (m_tickStage)
        {
        case 0:
            if (engine.tickPhase) engine.tickPhase("body");
            ++m_tick;
            if (m_options.hostEngine) updateHandlersImpl();
            else if (!engine.updateHandlers) throw Unsupported("SCREAM: snd_UpdateHandlers needs the sound handlers (task A3b)");
            else engine.updateHandlers();
            break;
        case 1:
            if (engine.tickPhase) engine.tickPhase("stop");
            stopPendingVoices();
            break;
        case 2:
            if (engine.tickPhase) engine.tickPhase("start");
            startPendingVoices();
            break;
        default:
            if (m_options.hostEngine) checkVerbImpl();
            else if (!engine.checkVerb) throw Unsupported("SCREAM: snd_CheckVerb needs the reverb state (task A3b)");
            else engine.checkVerb();
            if (m_options.hostEngine) handleLFOsImpl();
            else if (!engine.handleLFOs) throw Unsupported("SCREAM: snd_HandleLFOs needs the LFOs (task A3b)");
            else engine.handleLFOs();
            if ((m_tick & 3u) == 0)
            {
                if (m_options.hostEngine) checkDuckersImpl();
                else if (!engine.checkDuckers) throw Unsupported("SCREAM: snd_CheckDuckers needs the duckers (task A3b)");
                else engine.checkDuckers();
            }
            // gTickCallbacks: snd_AddUserTickCallback is not translated (no command that the game sends adds one), so the list is empty
            --m_valloc.tickAttentionNeeded;
            break;
        }
        if (m_tickStage < 3)
        {
            ++m_tickStage;
            reset.armed = false;
            return true;
        }
        m_tickStage = 0;
        reset.armed = false;
        if (m_valloc.tickAttentionNeeded > 0) return true;   // the next counted fire's body
        m_valloc.tickAttentionNeeded = 0;
        m_tickInHandler = 0;
        return false;
    }

    // snd_InstallSoundTick [init.c, SCREAM_D 0xcc94, release 0x6950] (called from init.cpp): the tick semaphore, thread and the hardware timer
    // (system clock source, 32 bit, compare = a 240th of a second of the system clock, repeating) become: the cycle the timer starts at.
    int32_t Driver::installSoundTickTimer()
    {
        m_tickAnchor = m_options.iopCycles ? m_options.iopCycles() : 0u;
        m_tickRunning = true;
        m_tickFires = 0;
        return 0;
    }

    // The host's tick scheduler: fires at anchor + n * kTickCycles, n = 1, 2, ... (the timer's first compare is one period after it starts).
    void Driver::advanceTicks(uint64_t iopCycleNow, const std::function<void(uint64_t)> &before)
    {
        if (!m_tickRunning) return;
        for (;;)
        {
            const uint64_t boundary = m_tickAnchor + (m_tickFires + 1) * kTickCycles;
            if (boundary > iopCycleNow) return;
            if (before) before(boundary);
            ++m_tickFires;
            soundTickHandler();
        }
    }
}

// valloc.c of SCREAM: the voice table, the voice allocator and the voice key-on/off path. Task A3a translated what the commands reach (start-up,
// hard locks, status, the allocator lock), task A4b the rest: allocation (with stealing), noise voices, programming a voice (snd_StartVAGVoice),
// the pending key-on / key-off lists, key off, silence, pause and un-pause by owner, pitch. Translated from SCREAM_D (-O0); each function names
// its debug address and the release offset of its counterpart (the release module is what the game runs and the oracle).
//
// Host changes: the voice table (gChannelStatus, 48 x VoiceAttributes) is allocated in the arena on first use, where the original has .bss;
// semaphores are counters and the host never blocks (single-threaded); CpuSuspendIntr / CpuResumeIntr pairs have no counterpart; the 40 us
// DelayThread the original makes after writing the key-on / key-off registers (while it holds the SPU semaphore) is not made; gSPUSema (STREAM's
// semaphore, set by snd_SetSPUSema) is not waited for: STREAM is host code too and shares the thread. The owner callbacks (OwnerProc) are called
// through Driver::registerOwnerProc's table.
#include "ga2/snd/scream_driver.h"

namespace ga2::snd::scream
{
    // Arena storage of the two tables the original keeps in .bss: gChannelStatus (48 voices) and gBlockSoundHandler (64 handlers). Allocated on
    // first use so that a driver that only loads banks (the A2 tests) has the arena as before.
    void Driver::ensureEngineTables()
    {
        if (m_voiceTable != 0) return;
        m_voiceTable = m_arena.allocate(kNumVoices * uint32_t(sizeof(VoiceAttributes)));
        m_handlerTable = m_arena.allocate(kNumHandlers * uint32_t(sizeof(BlockSoundHandler)));
        m_basicEffectTable = m_arena.allocate(kNumHandlers * uint32_t(sizeof(BasicEffect)));   // gBasicEffect (64 of them)
        if (m_voiceTable == 0 || m_handlerTable == 0 || m_basicEffectTable == 0) throw std::runtime_error("SCREAM: the arena cannot hold the voice, handler and effect tables");
    }

    uint32_t Driver::voiceAddress(uint32_t voice)
    {
        if (voice >= kNumVoices) throw std::out_of_range("SCREAM voice index");
        ensureEngineTables();
        return m_voiceTable + voice * uint32_t(sizeof(VoiceAttributes));
    }

    uint32_t Driver::handlerAddress(uint32_t slot)
    {
        if (slot >= kNumHandlers) throw std::out_of_range("SCREAM handler slot");
        ensureEngineTables();
        return m_handlerTable + slot * uint32_t(sizeof(BlockSoundHandler));
    }

    // snd_GetVoiceStatus [SCREAM_D 0x19d80, release 0xd5fc]: 0 free; 3 hard-locked; other non-zero values mark a playing or allocated voice (A4b)
    uint32_t Driver::voiceStatus(uint32_t voice)
    {
        return m_arena.load<VoiceAttributes>(voiceAddress(voice)).Status;
    }

    // snd_InitVoiceAllocator [SCREAM_D 0x17708, release 0xc2f0]
    void Driver::initVoiceAllocator()
    {
        ensureEngineTables();
        m_valloc.voiceAllocationBlocked = 0;
        m_valloc.tickAttentionNeeded = 0;
        for (uint32_t i = 0; i < kNumVoices; ++i)
        {
            markVoiceFree(i);
            VoiceAttributes v = m_arena.load<VoiceAttributes>(voiceAddress(i));
            v.voice = int32_t(i);
            m_arena.store(voiceAddress(i), v);
            m_valloc.autoFreeState[i] = 0;
        }
        for (int c = 0; c < 2; ++c)
        {
            m_valloc.awaitingKeyOn[c] = 0;
            m_valloc.awaitingKeyOff[c] = 0;
            m_valloc.keyedOnVoices[c] = 0;
            m_valloc.keyedOffVoices[c] = 0;
            m_valloc.reverbVoices[c] = 0;
            m_valloc.externVoices[c] = 0;
            m_valloc.noTouchVoices[c] = 0;
        }
        m_valloc.reverbMode = 0;
        m_valloc.playingListHead = {0};
        for (VoiceRange &r : m_valloc.voiceRanges) r = {0, 47};
        m_voiceSema = 1;   // gLockBlockerSema: CreateSema {initial 1, max 1}, then SignalSema (no-op at the maximum)
    }

    // snd_MarkVoiceFree [SCREAM_D 0x1b6f8, release 0xe16c]: the voice's status and owner are cleared, it leaves the playing list and the noise owner.
    void Driver::markVoiceFree(uint32_t voice)
    {
        const uint32_t core = voice / 24;
        const uint32_t self = voiceAddress(voice);
        VoiceAttributes v = m_arena.load<VoiceAttributes>(self);
        v.Status = 0;
        v.Owner = {0};
        m_arena.store(self, v);
        if (m_valloc.playingListHead.addr == self)
            m_valloc.playingListHead = v.playlist;
        else
        {
            uint32_t walker = m_valloc.playingListHead.addr;
            while (walker != 0 && m_arena.load<VoiceAttributes>(walker).playlist.addr != self) walker = m_arena.load<VoiceAttributes>(walker).playlist.addr;
            if (walker != 0)
            {
                VoiceAttributes w = m_arena.load<VoiceAttributes>(walker);
                w.playlist = v.playlist;
                m_arena.store(walker, w);
            }
        }
        if (core < 2 && m_valloc.noiseOwnerVoice[core] == int32_t(voice))
        {
            m_valloc.noiseOwnerVoice[core] = -1;
            m_valloc.noiseOwnerPriority[core] = -1;
        }
    }

    // snd_HardLockVoices [SCREAM_D 0x179f4, release 0xc4cc]: status 3 for the voices in the masks (nothing resets earlier locks); the masks replace
    // gNoTouchVoices.
    void Driver::hardLockVoices(uint32_t core0, uint32_t core1)
    {
        for (uint32_t i = 0; i < kVoicesPerCore; ++i)
        {
            for (uint32_t core = 0; core < 2; ++core)
            {
                if (((core == 0 ? core0 : core1) & (1u << i)) == 0) continue;
                const uint32_t at = voiceAddress(core * kVoicesPerCore + i);
                VoiceAttributes v = m_arena.load<VoiceAttributes>(at);
                v.Status = 3;
                m_arena.store(at, v);
            }
        }
        m_valloc.noTouchVoices[0] = core0;
        m_valloc.noTouchVoices[1] = core1;
    }

    // snd_SetGroupVoiceRange [SCREAM_D 0x17948]: no standalone release function (inlined into the command handler)
    void Driver::setGroupVoiceRange(int32_t group, int32_t min, int32_t max)
    {
        if (group < 0 || group >= 16) throw std::out_of_range("SCREAM snd_SetGroupVoiceRange: group outside gVoiceRanges");   // unchecked in the original
        if (min < 0) min = 0;
        if (max >= 48) max = 47;
        m_valloc.voiceRanges[group] = {int16_t(min), int16_t(max)};
    }

    // snd_LockVoiceAllocator [SCREAM_D 0x17b10, release 0xc528]: with `block` false the semaphore is polled (false when it is taken), with `block` true
    // the caller would block; the host is single-threaded, so a held lock that is waited for cannot be released and is an error.
    bool Driver::lockVoiceAllocatorRaw(bool block)
    {
        if (m_voiceSema == 0)
        {
            if (!block) return false;
            throw std::runtime_error("SCREAM: snd_LockVoiceAllocator would block (the voice allocator is already locked)");
        }
        m_voiceSema = 0;
        m_valloc.voiceAllocatorInUse = 1;
        return true;
    }

    // snd_UnlockVoiceAllocator [SCREAM_D 0x17c80, release 0xc5e8]
    void Driver::unlockVoiceAllocatorRaw()
    {
        m_valloc.voiceAllocatorInUse = 0;
        if (m_voiceSema < 1) ++m_voiceSema;
    }

    // ---- task A4b -------------------------------------------------------------------------------------------------------------------------

    namespace
    {
        constexpr uint32_t kVoiceStatusFree = 0, kVoiceStatusPlaying = 1, kVoiceStatusAllocated = 2, kVoiceStatusHardLocked = 3;
        constexpr int32_t kPriorityKeep = 127;    // a voice of priority 127 is not freed when it finishes or is silenced
        constexpr int32_t kPriorityNoSteal = 126; // a voice of priority 126 and up is never taken away
        constexpr uint16_t kToneNoDirect = 0x10, kToneReverb = 0x1;   // Tone::Flags bits
        constexpr uint32_t kEntryVolRight = 0x100, kEntryPitch = 0x200, kEntryAdsr1 = 0x300, kEntryAdsr2 = 0x400, kEntrySsa = 0x2040;
        // sceSd switch entries (core in bit 0): 0x14 noise on, 0x18 / 0x1a mix to the dry outputs, 0x19 / 0x1b the effect mix, 0x15 key on, 0x16 key off
        constexpr uint32_t kSwNoise = 0x1400, kSwMixDryL = 0x1800, kSwMixDryR = 0x1a00, kSwMixWetL = 0x1900, kSwMixWetR = 0x1b00,
                           kSwKeyOn = 0x1500, kSwKeyOff = 0x1600;
        constexpr uint32_t kEntryEnvx = 0x500;

        uint32_t voiceEntry(uint32_t core, uint32_t voiceInCore) { return (core | (voiceInCore << 1)) & 0xffffu; }

        // v / 32766 as the compiler's multiply-high sequence does it (0x80010003, shift 14), truncating towards zero (as vol.cpp's squaring curve)
        int32_t div32766(int32_t n)
        {
            const int32_t hi = int32_t((int64_t(n) * int64_t(int32_t(0x80010003u))) >> 32);
            return ((hi + n) >> 14) - (n >> 31);
        }
    }

    VoiceAttributes Driver::voiceRecord(uint32_t voice) { return m_arena.load<VoiceAttributes>(voiceAddress(voice)); }
    void Driver::setVoiceRecord(uint32_t voice, const VoiceAttributes &record) { m_arena.store(voiceAddress(voice), record); }

    IopFn Driver::registerOwnerProc(OwnerProc proc)
    {
        m_ownerProcs.push_back(std::move(proc));
        return IopFn{uint32_t(m_ownerProcs.size())};   // 0 is "no callback"
    }

    void Driver::callOwnerProc(IopFn proc, int32_t voice, IopPtr<GenericSoundHandler> owner, int32_t message)
    {
        if (proc.addr == 0 || proc.addr > m_ownerProcs.size())
            throw Unsupported("SCREAM: a voice owner callback that was not registered (snd_SFXOwnerProc is task A3b's)");
        m_ownerProcs[proc.addr - 1](voice, owner, message);
    }

    // snd_SetVoiceNoiseOrWave [SCREAM_D 0x17f18, release 0xc734]: zeroes the voice's volumes and sets its noise-generator bit (wave: cleared).
    void Driver::setVoiceNoiseOrWave(uint32_t voice, bool wave)
    {
        const uint32_t core = voice / kVoicesPerCore, voiceInCore = voice % kVoicesPerCore;
        m_sd.setParam(voiceEntry(core, voiceInCore), 0);
        m_sd.setParam(voiceEntry(core, voiceInCore) | kEntryVolRight, 0);
        const uint32_t current = m_sd.getSwitch(core | kSwNoise);
        m_sd.setSwitch(core | kSwNoise, wave ? current & ~(1u << voiceInCore) : current | (1u << voiceInCore));
    }

    // snd_AllocateVoice [SCREAM_D 0x18420, release 0xc9e8]
    int32_t Driver::allocateVoiceRaw(int32_t volGroup, int32_t priority)
    {
        if (volGroup >= 16) volGroup = 15;
        if (volGroup < 0) throw std::out_of_range("SCREAM snd_AllocateVoice: negative volume group");   // the original indexes gVoiceRanges with it
        const int32_t start = m_valloc.voiceRanges[volGroup].min;
        const int32_t end = int32_t(m_valloc.voiceRanges[volGroup].max) + 1;
        for (int32_t v = start; v < end; ++v)
        {
            VoiceAttributes a = voiceRecord(uint32_t(v));
            if (a.Status != kVoiceStatusFree) continue;
            a.Status = kVoiceStatusAllocated;
            a.StartTick = m_tick;
            a.Priority = uint8_t(priority);
            a.VolGroup = char(volGroup);
            setVoiceRecord(uint32_t(v), a);
            m_valloc.autoFreeState[uint32_t(v)] = 4;
            setVoiceNoiseOrWave(uint32_t(v), true);
            return v;
        }
        // nothing free: the voice to steal is the lowest priority, the oldest of those (the first voice of the range is the first candidate and is not
        // tested for a hard lock; the others are)
        int32_t lowest = start;
        for (int32_t v = start + 1; v < end; ++v)
        {
            const VoiceAttributes a = voiceRecord(uint32_t(v));
            if (a.Status == kVoiceStatusHardLocked) continue;
            const VoiceAttributes l = voiceRecord(uint32_t(lowest));
            if (a.Priority < l.Priority || (a.Priority == l.Priority && a.StartTick < l.StartTick)) lowest = v;
        }
        VoiceAttributes l = voiceRecord(uint32_t(lowest));
        if (priority < int32_t(l.Priority)) return -1;
        if (l.Priority >= kPriorityNoSteal) return -1;
        if (l.Status == kVoiceStatusHardLocked) return -1;
        // UNVERIFIED against the real module: no recorded or synthetic stream reached a successful steal (the unit tests cover it); failed requests were seen
        if (l.OwnerProc.addr != 0) callOwnerProc(l.OwnerProc, lowest, l.Owner, 1);
        markVoiceFree(uint32_t(lowest));
        l = voiceRecord(uint32_t(lowest));   // the owner callback and the free have changed it
        l.Status = kVoiceStatusAllocated;
        l.StartTick = m_tick;
        l.Priority = uint8_t(priority);
        l.VolGroup = char(volGroup);
        l.OwnerProc = {0};
        setVoiceRecord(uint32_t(lowest), l);
        m_valloc.autoFreeState[uint32_t(lowest)] = 4;
        setVoiceNoiseOrWave(uint32_t(lowest), true);
        return lowest;
    }

    // snd_AllocateNoiseVoice [SCREAM_D 0x180ec, release 0xc840]: noise voices are the voices of the group's range on core 0 (first try) or core 1; the
    // range is narrowed to one core while allocating. Each core has one noise voice: a new one needs a priority above the present one's.
    int32_t Driver::allocateNoiseVoiceRaw(int32_t volGroup, int32_t priority)
    {
        if (volGroup < 0 || volGroup >= 16) throw std::out_of_range("SCREAM snd_AllocateNoiseVoice: volume group outside gVoiceRanges");   // unchecked in the original
        VoiceRange &range = m_valloc.voiceRanges[volGroup];
        int32_t rangeTemp = -1, voice = -1;
        if (m_valloc.noiseOwnerPriority[0] < priority && range.min < 24)
        {
            if (range.max >= 24)
            {
                rangeTemp = range.max;
                range.max = 23;
            }
            voice = allocateVoice(volGroup, priority);
            if (rangeTemp >= 0) range.max = int16_t(rangeTemp);
            if (voice != -1)
            {
                setVoiceNoiseOrWave(uint32_t(voice), false);
                m_valloc.noiseOwnerPriority[0] = priority;
                m_valloc.noiseOwnerVoice[0] = voice;
            }
        }
        if (voice == -1 && m_valloc.noiseOwnerPriority[1] < priority && range.max >= 24)
        {
            if (range.min < 24)
            {
                rangeTemp = range.min;
                range.min = 24;
            }
            voice = allocateVoice(volGroup, priority);
            if (rangeTemp >= 0) range.min = int16_t(rangeTemp);
            if (voice != -1)
            {
                setVoiceNoiseOrWave(uint32_t(voice), false);
                m_valloc.noiseOwnerPriority[1] = priority;
                m_valloc.noiseOwnerVoice[1] = voice;
            }
        }
        return voice;
    }

    // snd_MarkVoicePlaying [SCREAM_D 0x1b560, release 0xe0b0]: status 1 and the voice joins the end of the list of playing voices.
    void Driver::markVoicePlaying(uint32_t voice)
    {
        const uint32_t self = voiceAddress(voice);
        VoiceAttributes va = m_arena.load<VoiceAttributes>(self);
        va.Status = kVoiceStatusPlaying;
        va.playlist = {0};
        m_arena.store(self, va);
        if (m_valloc.playingListHead.addr == 0)
        {
            m_valloc.playingListHead = {self};
            return;
        }
        if (m_valloc.playingListHead.addr == self)
        {
            showError(82);
            return;
        }
        uint32_t walk = m_valloc.playingListHead.addr;
        for (;;)
        {
            const uint32_t next = m_arena.load<VoiceAttributes>(walk).playlist.addr;
            if (next == 0 || next == self) break;
            walk = next;
        }
        if (m_arena.load<VoiceAttributes>(walk).playlist.addr == self)
        {
            showError(82);
            return;
        }
        VoiceAttributes w = m_arena.load<VoiceAttributes>(walk);
        w.playlist = {self};
        m_arena.store(walk, w);
    }

    // snd_StartVAGVoice [SCREAM_D 0x18a64, release 0xcc70]
    void Driver::startVAGVoiceRaw(int32_t voiceNumber, bool noise)
    {
        if (voiceNumber < 0 || voiceNumber >= int32_t(kNumVoices)) throw std::out_of_range("SCREAM snd_StartVAGVoice: voice");
        const uint32_t voice = uint32_t(voiceNumber);
        const uint32_t core = voice / kVoicesPerCore, voiceInCore = voice % kVoicesPerCore, bit = 1u << voiceInCore;
        const uint32_t entry = voiceEntry(core, voiceInCore);
        VoiceAttributes a = voiceRecord(voice);
        a.StartTick = m_tick;
        setVoiceRecord(voice, a);
        m_sd.setParam(entry, uint16_t(uint16_t(adjustVolToGroup(a.Volume.left, a.VolGroup)) >> 1));
        m_sd.setParam(entry | kEntryVolRight, uint16_t(uint16_t(adjustVolToGroup(a.Volume.right, a.VolGroup)) >> 1));
        const Tone tone = m_arena.load<Tone>(a.Tone);
        if ((uint16_t(tone.Flags) & kToneNoDirect) != 0 || m_valloc.noDirectSound != 0)
        {
            const uint32_t mask = ~bit;
            m_sd.setSwitch(core | kSwMixDryL, m_sd.getSwitch(core | kSwMixDryL) & mask);
            m_sd.setSwitch(core | kSwMixDryR, m_sd.getSwitch(core | kSwMixDryR) & mask);
        }
        else
        {
            m_sd.setSwitch(core | kSwMixDryL, m_sd.getSwitch(core | kSwMixDryL) | bit);
            m_sd.setSwitch(core | kSwMixDryR, m_sd.getSwitch(core | kSwMixDryR) | bit);
        }
        if (!noise)
        {
            m_sd.setSwitch(core | kSwNoise, m_sd.getSwitch(core | kSwNoise) & ~bit);
            int32_t note = 0, fine = 0;
            pitchBendTone(tone, a.Current_PB, a.Current_PM, a.StartNote, a.StartFine, note, fine);
            const uint16_t pitch = ps1Note2Pitch(int8_t(tone.CenterNote), int8_t(tone.CenterFine), uint16_t(note), int16_t(fine));
            m_sd.setParam(entry | kEntryPitch, pitch);
            m_sd.setAddr(entry | kEntrySsa, tone.VAGInSR.addr);
        }
        else
        {
            int32_t clock = int32_t(int8_t(tone.CenterNote)) + div32766(int32_t(a.Current_PB) * 32);
            if (clock < 0) clock = 0;
            if (clock >= 64) clock = 63;
            m_sd.setSwitch(core | kSwNoise, m_sd.getSwitch(core | kSwNoise) | bit);
            m_sd.setCoreAttr(core | 8u, uint16_t(clock));
        }
        m_sd.setParam(entry | kEntryAdsr1, tone.ADSR1);
        m_sd.setParam(entry | kEntryAdsr2, tone.ADSR2);
        if ((uint16_t(tone.Flags) & kToneReverb) != 0) m_valloc.reverbVoices[core] |= bit;
        else m_valloc.reverbVoices[core] &= ~bit;
        m_valloc.awaitingKeyOn[core] |= bit;
        markVoicePlaying(voice);
    }

    // snd_StartPendingVoices [SCREAM_D 0x19590, release 0xd170]: writes the key-on of the voices waiting for it (after setting which of the voices go
    // to the effect mix), moves them from "awaiting" to "keyed on".
    void Driver::startPendingVoices()
    {
        if (m_valloc.awaitingKeyOn[0] == 0 && m_valloc.awaitingKeyOn[1] == 0) return;
        for (uint32_t core = 0; core < 2; ++core)
            for (const uint32_t mixEntry : {kSwMixWetL, kSwMixWetR})
            {
                uint32_t work = m_sd.getSwitch(mixEntry | core);
                work &= m_valloc.noTouchVoices[core];
                work |= ~m_valloc.noTouchVoices[core] & m_valloc.reverbVoices[core];
                m_sd.setSwitch(mixEntry | core, work);
            }
        m_sd.setSwitch(kSwKeyOn | 0, m_valloc.awaitingKeyOn[0]);
        m_sd.setSwitch(kSwKeyOn | 1, m_valloc.awaitingKeyOn[1]);
        m_valloc.keyedOffVoices[0] &= ~m_valloc.awaitingKeyOn[0];
        m_valloc.keyedOffVoices[1] &= ~m_valloc.awaitingKeyOn[1];
        m_valloc.keyedOnVoices[0] |= m_valloc.awaitingKeyOn[0];
        m_valloc.keyedOnVoices[1] |= m_valloc.awaitingKeyOn[1];
        m_valloc.awaitingKeyOn[1] = 0;
        m_valloc.awaitingKeyOn[0] = 0;
    }

    // snd_StopPendingVoices [SCREAM_D 0x198d0, release 0xd354]
    void Driver::stopPendingVoices()
    {
        if (m_valloc.awaitingKeyOff[0] == 0 && m_valloc.awaitingKeyOff[1] == 0) return;
        m_sd.setSwitch(kSwKeyOff | 0, m_valloc.awaitingKeyOff[0]);
        m_sd.setSwitch(kSwKeyOff | 1, m_valloc.awaitingKeyOff[1]);
        m_valloc.keyedOnVoices[0] &= ~m_valloc.awaitingKeyOff[0];
        m_valloc.keyedOnVoices[1] &= ~m_valloc.awaitingKeyOff[1];
        m_valloc.keyedOffVoices[0] |= m_valloc.awaitingKeyOff[0];
        m_valloc.keyedOffVoices[1] |= m_valloc.awaitingKeyOff[1];
        m_valloc.awaitingKeyOff[1] = 0;
        m_valloc.awaitingKeyOff[0] = 0;
    }

    // snd_VoiceIsDone [SCREAM_D 0x19b08, release 0xd4b0]: the tick found the voice's envelope at zero after its key-off. The voice is freed (unless its
    // priority is 127), then the owner is told (message 2) with the owner the free has already cleared: the original passes the record's Owner
    // after snd_MarkVoiceFree [code], so a freed voice's callback gets 0.
    void Driver::voiceIsDone(uint32_t voice)
    {
        VoiceAttributes a = voiceRecord(voice);
        if (int32_t(a.Priority) != kPriorityKeep) markVoiceFree(voice);
        a = voiceRecord(voice);
        // UNVERIFIED against the real module: a voice that is done while it still has its callback (message 2) was never seen: the tick keys a voice off, which
        // drops the callback, before it is done
        if (a.OwnerProc.addr != 0) callOwnerProc(a.OwnerProc, int32_t(voice), voiceRecord(voice).Owner, 2);
        a = voiceRecord(voice);
        a.OwnerProc = {0};
        setVoiceRecord(voice, a);
        m_valloc.keyedOffVoices[voice / kVoicesPerCore] &= ~(1u << (voice % kVoicesPerCore));
    }

    // snd_GetVoiceAge [SCREAM_D 0x19cd0, release 0xd598]: ticks since a playing voice was started, 0 for any other
    uint32_t Driver::voiceAge(uint32_t voice)
    {
        const VoiceAttributes a = voiceRecord(voice);
        return a.Status == kVoiceStatusPlaying ? m_tick - a.StartTick : 0;
    }

    // snd_KeyOffVoice [SCREAM_D 0x19e38, release 0xd644]: a playing voice with an owner callback tells its owner (3); the callback is dropped, the
    // key-on that has not been written yet is withdrawn and the key-off is queued.
    void Driver::keyOffVoice(uint32_t voice)
    {
        VoiceAttributes a = voiceRecord(voice);
        if (a.Status == kVoiceStatusPlaying && a.OwnerProc.addr != 0) callOwnerProc(a.OwnerProc, int32_t(voice), a.Owner, 3);
        a = voiceRecord(voice);
        a.OwnerProc = {0};
        setVoiceRecord(voice, a);
        const uint32_t core = voice / kVoicesPerCore, bit = 1u << (voice % kVoicesPerCore);
        if ((m_valloc.awaitingKeyOn[core] & bit) != 0) m_valloc.awaitingKeyOn[core] &= ~bit;
        m_valloc.awaitingKeyOff[core] |= bit;
    }

    // snd_KeyOffVoiceRaw [SCREAM_D 0x1ba44, release 0xe2c4]
    void Driver::keyOffVoiceRaw(uint32_t core, uint32_t voiceInCore)
    {
        m_valloc.awaitingKeyOn[core] &= ~(1u << voiceInCore);
        m_valloc.awaitingKeyOff[core] |= 1u << voiceInCore;
    }

    // snd_KeyOffVoicesEx [SCREAM_D 0x1a0a4, release 0xd744]: the playing voices in the masks are queued for key-off, their owner told (3) when asked.
    void Driver::keyOffVoicesExRaw(const VoiceFlags &voices, bool doOwnerProc)
    {
        for (uint32_t v = 0; v < kNumVoices; ++v)
        {
            const uint32_t core = v / kVoicesPerCore, bit = 1u << (v % kVoicesPerCore);
            if ((voices.core[core] & bit) == 0) continue;
            VoiceAttributes a = voiceRecord(v);
            if (a.Status != kVoiceStatusPlaying) continue;
            m_valloc.awaitingKeyOff[core] |= bit;
            if (doOwnerProc && a.OwnerProc.addr != 0) callOwnerProc(a.OwnerProc, int32_t(v), a.Owner, 3);
            a = voiceRecord(v);
            a.OwnerProc = {0};
            setVoiceRecord(v, a);
            if ((m_valloc.awaitingKeyOn[core] & bit) != 0) m_valloc.awaitingKeyOn[core] &= ~bit;
        }
    }

    // snd_SilenceVoicesEx [SCREAM_D 0x1a398, release 0xd8a4]: the voices in the masks get volume 0 and are keyed off at once (and freed unless their
    // priority is 127).
    void Driver::silenceVoicesExRaw(const VoiceFlags &voices, bool doOwnerProc)
    {
        for (uint32_t v = 0; v < kNumVoices; ++v)
        {
            const uint32_t core = v / kVoicesPerCore, voiceInCore = v % kVoicesPerCore;
            if ((voices.core[core] & (1u << voiceInCore)) == 0) continue;
            VoiceAttributes a = voiceRecord(v);
            if (doOwnerProc && a.Status == kVoiceStatusPlaying && a.OwnerProc.addr != 0) callOwnerProc(a.OwnerProc, int32_t(v), a.Owner, 3);
            a = voiceRecord(v);
            a.OwnerProc = {0};
            setVoiceRecord(v, a);
            if (int32_t(a.Priority) != kPriorityKeep) markVoiceFree(v);
            m_sd.setParam(voiceEntry(core, voiceInCore), 0);
            m_sd.setParam(voiceEntry(core, voiceInCore) | kEntryVolRight, 0);
            keyOffVoiceRaw(core, voiceInCore);
        }
    }

    // snd_PauseVoicesOwnedWithOwner [SCREAM_D 0x1a838, release 0xdb2c]: volumes and pitch to 0 for every voice with a status that `owner` owns
    void Driver::pauseVoicesOwnedWithOwnerRaw(IopPtr<GenericSoundHandler> owner)
    {
        lockVoiceAllocator(true);
        for (uint32_t v = 0; v < kNumVoices; ++v)
        {
            const VoiceAttributes a = voiceRecord(v);
            if (a.Status == 0 || a.Owner.addr != owner.addr) continue;
            const uint32_t core = v / kVoicesPerCore, voiceInCore = v % kVoicesPerCore;
            m_sd.setParam(voiceEntry(core, voiceInCore), 0);
            m_sd.setParam(voiceEntry(core, voiceInCore) | kEntryVolRight, 0);
            m_sd.setParam(voiceEntry(core, voiceInCore) | kEntryPitch, 0);
        }
        unlockVoiceAllocator();
    }

    // snd_UnPauseVoicesOwnedWithOwner [SCREAM_D 0x1ae38, release 0xddc0]: volumes from the records (through the group's master volume) and the pitch
    // from the tone, bend and modifier
    void Driver::unPauseVoicesOwnedWithOwnerRaw(IopPtr<GenericSoundHandler> owner)
    {
        lockVoiceAllocator(true);
        for (uint32_t v = 0; v < kNumVoices; ++v)
        {
            const VoiceAttributes a = voiceRecord(v);
            if (a.Status == 0 || a.Owner.addr != owner.addr) continue;
            const uint32_t core = v / kVoicesPerCore, voiceInCore = v % kVoicesPerCore;
            const uint32_t entry = voiceEntry(core, voiceInCore);
            m_sd.setParam(entry, uint16_t(uint16_t(adjustVolToGroup(a.Volume.left, a.VolGroup)) >> 1));
            m_sd.setParam(entry | kEntryVolRight, uint16_t(uint16_t(adjustVolToGroup(a.Volume.right, a.VolGroup)) >> 1));
            const Tone tone = m_arena.load<Tone>(a.Tone);
            int32_t note = 0, fine = 0;
            pitchBendTone(tone, a.Current_PB, a.Current_PM, a.StartNote, a.StartFine, note, fine);
            const uint16_t pitch = ps1Note2Pitch(int8_t(tone.CenterNote), int8_t(tone.CenterFine), uint16_t(note), int16_t(fine));
            m_sd.setParam(entry | kEntryPitch, pitch);
        }
        unlockVoiceAllocator();
    }

    // PS1Note2Pitch [SCREAM_D 0x1b2cc, release 0xdf74]: libsd's Note2Pitch for the tone's centre note. A negative centre note is a note of a tone that
    // keeps libsd's pitch as it is (its sign is dropped); a non-negative one is a PS1 tone: the pitch is scaled by 44100 / 48000.
    uint16_t Driver::ps1Note2Pitch(int8_t centerNote, int8_t centerFine, uint16_t note, int16_t fine)
    {
        bool ps1;
        if (centerNote < 0)
        {
            ps1 = false;
            centerNote = int8_t(-centerNote);
        }
        else
            ps1 = true;
        uint32_t pitch = m_sd.note2Pitch(uint16_t(int32_t(centerNote) & 0xffff), uint16_t(int32_t(centerFine) & 0xffff), note, fine);
        if (ps1)
        {
            const uint32_t x = pitch * 44100u;   // the original builds it with shifts and subtractions: 3, 12, 11, 176, 175, 11200, 11025, * 4
            pitch = uint32_t((uint64_t(x) * 0x057619f1ull) >> 32) >> 10;   // / 48000
        }
        return uint16_t(pitch);
    }

    // snd_PitchBendTone [SCREAM_D 0x1b3ec, release 0xe014]: pitch = note * 128 + fine + modifier, plus the bend (negative: the tone's low range
    // over 32768, positive: the high range over 32766 [code]); returns note and fine, both truncated towards zero
    void Driver::pitchBendTone(const Tone &tone, int32_t pb, int32_t pm, int32_t note, int32_t fine, int32_t &newNote, int32_t &newFine)
    {
        int32_t pitch = (note << 7) + fine;
        pitch += pm;
        if (pb < 0)
        {
            int32_t q = int32_t(int8_t(tone.PBLow)) * (pb << 7);
            if (q < 0) q += 32767;
            pitch += q >> 15;
        }
        else
            pitch += div32766(int32_t(int8_t(tone.PBHigh)) * (pb << 7));
        int32_t n = pitch;
        if (n < 0) n += 127;
        n >>= 7;
        newNote = n;
        newFine = pitch - (n << 7);
    }
}

namespace ga2::snd::scream
{
    // The calls of the sound engine into the voice allocator, as wrappers (task A3b): the outermost one of a chain is reported to the comparison
    // tool's hooks (EngineSeams::apiEnter / apiExit), nested ones (the allocator calling itself) are not. Behaviour is the Raw functions'.
    struct Driver::ApiScope
    {
        ApiScope(Driver &d, const char *n, uint32_t a0 = 0, uint32_t a1 = 0) : driver(d), name(n), outer(d.m_apiDepth++ == 0)
        {
            if (outer && driver.engine.apiEnter) driver.engine.apiEnter(name, a0, a1);
        }
        ~ApiScope() { --driver.m_apiDepth; }
        void done(uint32_t result = 0)
        {
            if (outer && driver.engine.apiExit) driver.engine.apiExit(name, result);
        }
        Driver &driver;
        const char *name;
        bool outer;
    };

    bool Driver::lockVoiceAllocator(bool block)
    {
        ApiScope s(*this, "lockva", block ? 1u : 0u);
        const bool r = lockVoiceAllocatorRaw(block);
        s.done(r ? 1u : 0u);
        return r;
    }
    void Driver::unlockVoiceAllocator()
    {
        ApiScope s(*this, "unlockva");
        unlockVoiceAllocatorRaw();
        s.done();
    }
    int32_t Driver::allocateVoice(int32_t volGroup, int32_t priority)
    {
        ApiScope s(*this, "alloc", uint32_t(volGroup), uint32_t(priority));
        const int32_t r = allocateVoiceRaw(volGroup, priority);
        s.done(uint32_t(r));
        return r;
    }
    int32_t Driver::allocateNoiseVoice(int32_t volGroup, int32_t priority)
    {
        ApiScope s(*this, "allocn", uint32_t(volGroup), uint32_t(priority));
        const int32_t r = allocateNoiseVoiceRaw(volGroup, priority);
        s.done(uint32_t(r));
        return r;
    }
    void Driver::startVAGVoice(int32_t voice, bool noise)
    {
        ApiScope s(*this, "start", uint32_t(voice), noise ? 1u : 0u);
        startVAGVoiceRaw(voice, noise);
        s.done();
    }
    void Driver::keyOffVoicesEx(const VoiceFlags &voices, bool doOwnerProc)
    {
        ApiScope s(*this, "keyoffex", voices.core[0], voices.core[1]);
        keyOffVoicesExRaw(voices, doOwnerProc);
        s.done();
    }
    void Driver::silenceVoicesEx(const VoiceFlags &voices, bool doOwnerProc)
    {
        ApiScope s(*this, "silence", voices.core[0], voices.core[1]);
        silenceVoicesExRaw(voices, doOwnerProc);
        s.done();
    }
    void Driver::pauseVoicesOwnedWithOwner(IopPtr<GenericSoundHandler> owner)
    {
        ApiScope s(*this, "pause", owner.addr);
        pauseVoicesOwnedWithOwnerRaw(owner);
        s.done();
    }
    void Driver::unPauseVoicesOwnedWithOwner(IopPtr<GenericSoundHandler> owner)
    {
        ApiScope s(*this, "unpause", owner.addr);
        unPauseVoicesOwnedWithOwnerRaw(owner);
        s.done();
    }
    void Driver::lockMasterTick()
    {
        ApiScope s(*this, "lockmt");
        ++m_lockMasterTick;
        s.done();
    }
    void Driver::unlockMasterTick()
    {
        ApiScope s(*this, "unlockmt");
        unlockMasterTickRaw();
        s.done();
    }
}

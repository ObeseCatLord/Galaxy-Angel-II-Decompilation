// blocksnd.c of SCREAM (task A3b): the sound (a list of grains) a block sound handler plays, the grain interpreter and the volume, pan and pitch of a
// block sound. The first half of snd_PlaySFXWithStruct (the checks and the defaults) is playsnd.cpp's (task A3a); this file starts where the handler is
// allocated. Translated from SCREAM_D (-O0); each function names its debug address and the release offset of its counterpart.
//
// Grains. A sound is `NumGrains` grains of 8 bytes: a type (byte 3 of the opcode), 3 argument bytes (or a 24-bit offset into the bank's grain data) and a
// delay in ticks to the next grain. snd_DoGrain runs the grain `NextGrain` through the module's table `gGrainHandler` (type -> handler; types 10..19 and
// anything above 44 are the unknown-type handler, error 0x5f) and arranges the next one. A handler returns the delay to add to the next grain's, or a
// negative number to stop the sound. Types the game's banks hold (the six banks of the recordings): TONE (1, 9), LFO_SETTINGS (4), STARTCHILDSOUND (5),
// LOOP_START (21), LOOP_END (22), STOP (24), RAND_PLAY (25), RAND_DELAY (26), RAND_PB (27), PB (28), ADD_PB (29), SET_REGISTER (30), INC_REGISTER (32),
// TEST_REGISTER (34), KEY_OFF_VOICES (41), KILL_VOICES (42); the others are translated; the lines that no recorded or synthetic run reaches carry an `// UNVERIFIED` mark.
//
// Host changes: random numbers of a zero divisor (the original traps with BREAK 7) throw; the module's text output (printf) has no counterpart;
// PLUGIN_MESSAGE calls into the extern-procedure registry (snd_DoExternCall), which the game never fills: Unsupported.
#include "ga2/snd/scream_driver.h"

#include <cstring>

namespace ga2::snd::scream
{
    namespace
    {
        // grain types (gGrainHandler's index)
        enum GrainType : uint32_t
        {
            kGrainNull = 0, kGrainTone = 1, kGrainXrefId = 2, kGrainXrefNum = 3, kGrainLfoSettings = 4, kGrainStartChild = 5, kGrainStopChild = 6, kGrainPlugin = 7,
            kGrainBranch = 8, kGrainTone2 = 9, kGrainControlNull = 20, kGrainLoopStart = 21, kGrainLoopEnd = 22, kGrainLoopContinue = 23, kGrainStop = 24,
            kGrainRandPlay = 25, kGrainRandDelay = 26, kGrainRandPb = 27, kGrainPb = 28, kGrainAddPb = 29, kGrainSetRegister = 30, kGrainSetRegisterRand = 31,
            kGrainIncRegister = 32, kGrainDecRegister = 33, kGrainTestRegister = 34, kGrainMarker = 35, kGrainGotoMarker = 36, kGrainGotoRandomMarker = 37,
            kGrainWaitForAllVoices = 38, kGrainPlayCycle = 39, kGrainAddRegister = 40, kGrainKeyOffVoices = 41, kGrainKillVoices = 42, kGrainOnStopMarker = 43,
            kGrainCopyRegister = 44
        };
        constexpr uint8_t kFlagStopping = 4;
        constexpr uint16_t kSfxCollapsePan = 0x4;   // SFX.Flags bit 2: the sound's pan is collapsed with its volume (snd_CollapsePan)
        constexpr uint32_t kInstanceFlagNoStop = 0x80000000u;   // SndPlayParams.mask bit 31

        [[noreturn]] void divideByZero() { throw std::runtime_error("SCREAM: division by zero (the original traps with BREAK 7)"); } // UNVERIFIED: not executed by the recorded or synthetic runs
    }

    // snd_PlaySFXWithStruct [blocksnd.c, SCREAM_D 0x61f4, release 0x3600] from snd_StopAllHandlersForSound on: the sound's other instances are stopped when
    // it asks for that, a handler is found, initialised from the request, its first grains are run (until one has a delay), and it joins the active list.
    // Returns the handle (OwnerID), 0 when nothing plays.
    uint32_t Driver::startBlockSoundImpl(const BlockSoundRequest &r)
    {
        const uint32_t sfxAddress = r.sfx.addr;
        SFX *sfx = ap<SFX>(sfxAddress);
        const int32_t volScale = r.volScale;       // local_18
        const int32_t pan = r.pan;                  // local_14
        if ((sfx->Flags & 2) != 0 && (r.mask & kInstanceFlagNoStop) == 0) stopAllHandlersForSoundImpl(sfxAddress, 0);
        lockMasterTick();
        const uint32_t hAddress = getFreeBlockSoundHandler(sfxAddress, volScale, (r.mask >> 31) ^ 1u);
        if (hAddress == 0)
        {
            unlockMasterTick();
            return 0;
        }
        BlockSoundHandler *h = ap<BlockSoundHandler>(hAddress);
        h->SH.Sound = {sfxAddress};
        h->orig_sound = {sfxAddress};
        unlockMasterTick();
        h->SH.Effects = {0};
        h->SH.Original_Vol = r.origVol;
        h->SH.Original_Pan = r.origPan;
        h->SH.Current_Vol = int16_t(r.scaledVol);
        h->SH.Current_Pan = int16_t(pan);
        h->SH.Current_PM = r.pitchMod;
        h->SH.flags = 0;
        h->SH.VolGroup = sfx->VolGroup;
        h->SH.Voices.core[0] = 0;
        h->SH.Voices.core[1] = 0;
        h->Current_Note = 0x3c;
        h->Current_Fine = 0;
        h->Current_PB = r.pitchBend;
        h->LFO_Vol = 0;
        h->App_Vol = int16_t(volScale);
        h->LFO_Pan = 0;
        h->App_Pan = int16_t(pan);
        h->LFO_PB = 0;
        h->App_PB = r.pitchBend;
        h->LFO_PM = 0;
        h->App_PM = r.pitchMod;
        h->CountDown = int16_t(ap<SFXGrain>(sfx->FirstGrain.addr)->Delay);   // the halfword at +4 of the first grain
        h->NextGrain = 0;
        if ((r.mask & 0x40) == 0)
            for (int i = 0; i < 4; ++i) h->Registers[i] = 0;
        else
            for (int i = 0; i < 4; ++i) h->Registers[i] = char(r.reg[i]);
        h->sk_doing_skipping_play = 0;
        h->sk_grains_to_play = 0;
        h->sk_grains_to_skip = 0;
        h->block = r.bank;
        for (int i = 0; i < 4; ++i)
        {
            LFOTracker &l = h->lfo[i];
            l.type = 0;
            l.next_step = 0;
            l.target = 0;
            l.setup_flags = 0;
            l.running_flags = 0;
            l.handler = {hAddress};
        }
        int32_t finished = 0;
        while (finished == 0 && h->NextGrain != -1 && h->CountDown == 0) finished = doGrain(hAddress);
        uint32_t result = hAddress;
        if (finished != 0 || (h->CountDown == 0 && h->SH.Voices.core[0] == 0 && h->SH.Voices.core[1] == 0 && h->SH.child.addr == 0))
        {
            stopHandlerPtrImpl(hAddress, 0, 0);
            h->SH.Sound = {0};
            result = 0;
        }
        if (result == 0) return 0;
        activateHandler(hAddress);
        return h->SH.OwnerID;
    }

    // snd_ProcessBlockSoundTick [0x7148, release 0x3d28]: one tick of a block sound: a sound that has run past its last grain ends when it has no voices,
    // children or stop in progress (1); otherwise the delay counts down and grains run while it is zero.
    int32_t Driver::processBlockSoundTick(uint32_t handler)
    {
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        int32_t done = 0;
        if (h->NextGrain == -1)
        {
            if (h->SH.child.addr == 0 && h->SH.Voices.core[0] == 0 && h->SH.Voices.core[1] == 0 && (h->SH.flags & kFlagStopping) == 0)
                done = 1; // UNVERIFIED: not executed by the recorded or synthetic runs
            else
                done = 0;
        }
        else
        {
            h->CountDown = int16_t(h->CountDown - 1);
            while (done == 0 && h->NextGrain != -1 && h->CountDown < 1) done = doGrain(handler);
        }
        return done;
    }

    // snd_DoBlockSoundStop [0x72ac, release 0x3e00]: the sound is stopped: with an on-stop marker (a grain of type 43 that is not the last) and no
    // `silence` its voices are keyed off and the grains after the marker run; 1 when the sound goes on (voices or children left), 0 when it is over.
    int32_t Driver::doBlockSoundStop(uint32_t handler, int32_t silence)
    {
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        int32_t finished = 0;
        const int32_t marker = getOnStopGrainIndex(handler);
        if (marker == -1 || silence != 0)
        {
            removeLFOsForHandler(handler);
            return 0;
        }
        keyOffVoicesEx(h->SH.Voices, false);
        h->SH.Voices.core[1] = 0;
        h->SH.Voices.core[0] = 0;
        lockMasterTick();
        h->NextGrain = int16_t(marker + 1);
        while (finished == 0 && h->NextGrain != -1) finished = doGrain(handler);
        if (h->SH.Voices.core[0] == 0 && h->SH.Voices.core[1] == 0)
        {
            removeLFOsForHandler(handler); // UNVERIFIED: not executed by the recorded or synthetic runs
            unlockMasterTick();
            return 0;
        }
        unlockMasterTick();
        return 1;
    }

    // snd_GetOnStopGrainIndex [0x7430, release 0x3efc]: the index of the sound's on-stop marker grain; -1 when there is none or it is the last grain
    int32_t Driver::getOnStopGrainIndex(uint32_t handler)
    {
        const SFX *sfx = ap<SFX>(ap<BlockSoundHandler>(handler)->SH.Sound.addr);
        int32_t i = 0;
        for (;; ++i)
        {
            if (int32_t(sfx->NumGrains) <= i) return -1;
            if (ap<SFXGrain>(sfx->FirstGrain.addr + uint32_t(i) * 8u)->OpcodeData.MicroOp.Type == 0x2b) break;
        }
        if (i != int32_t(sfx->NumGrains) - 1) return i;
        return -1; // UNVERIFIED: not executed by the recorded or synthetic runs
    }

    // snd_DoGrain [0xaa94, release 0x5784]: runs the grain NextGrain and sets up the next: a skipping play (RAND_PLAY / PLAY_CYCLE) jumps over the grains
    // of the other choices when its counter runs out; the sound ends after its last grain when it has nothing sounding (1), otherwise it waits (NextGrain
    // -1). Returns 1 when the sound is over (the grain asked to stop, or it ran off the end).
    int32_t Driver::doGrain(uint32_t handler)
    {
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        int32_t result = 0;
        const uint32_t sfxAddress = h->SH.Sound.addr;
        const SFX *sfx = ap<SFX>(sfxAddress);
        const uint32_t grain = sfx->FirstGrain.addr + uint32_t(int32_t(h->NextGrain)) * 8u;
        const int32_t delay = runGrain(ap<SFXGrain>(grain)->OpcodeData.MicroOp.Type, handler, sfxAddress, grain);
        if (delay < 0)
            result = 1;
        else
        {
            if (h->sk_doing_skipping_play != 0)
            {
                h->sk_grains_to_play = int16_t(h->sk_grains_to_play - 1);
                if (h->sk_grains_to_play == 0)
                {
                    h->NextGrain = int16_t(h->NextGrain + h->sk_grains_to_skip);
                    h->sk_doing_skipping_play = 0;
                }
            }
            h->NextGrain = int16_t(h->NextGrain + 1);
            if (int32_t(sfx->NumGrains) - 1 < int32_t(h->NextGrain))
            {
                if (h->SH.Voices.core[0] == 0 && h->SH.Voices.core[1] == 0 && (h->SH.child.addr == 0 || h->SH.parent.addr != 0))
                    result = 1;
                else
                    h->NextGrain = -1;
            }
            else
                h->CountDown = int16_t(int16_t(ap<SFXGrain>(sfx->FirstGrain.addr + uint32_t(int32_t(h->NextGrain)) * 8u)->Delay) + int16_t(delay));
        }
        return result;
    }

    // The grain handlers (gGrainHandler's targets). `grain` is the arena address of the SFXGrain; the 3 argument bytes are its first three bytes.
    int32_t Driver::runGrain(uint32_t type, uint32_t handler, uint32_t sfxAddress, uint32_t grain)
    {
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        SFX *sfx = ap<SFX>(sfxAddress);
        int8_t *arg = reinterpret_cast<int8_t *>(ap<SFXGrain>(grain));   // Arg[0..2] as chars
        const uint32_t opcode = ap<SFXGrain>(grain)->OpcodeData.Opcode;
        const auto dataAt = [&]() { return ap<SFXBlock>(h->block.addr)->GrainData.addr + (opcode & 0xffffffu); };   // *(block + 0x34) + (opcode & 0xffffff)
        // a register named by a grain argument: >= 0 one of the sound's four, < 0 a global one (-1 is the first)
        const auto reg = [&](int32_t index) -> int8_t & {
            if (index < 0) return m_blockGlobalReg.at(size_t(-index - 1));
            return *ap<int8_t>(handler + 0x44u + uint32_t(index));   // handler + 0x44 + register: the original does not limit the index to 0..3
        };
        // the same, as the tone's volume / pan fields name them: -1..-4 the sound's registers, -5 random, -6 and below the global ones
        const auto toneReg = [&](int32_t index) -> int8_t & {
            if (index >= -4) return reinterpret_cast<int8_t &>(h->Registers[-index - 1]);
            return m_blockGlobalReg[size_t(-index - 6)];
        };
        const auto grainType = [&](int32_t index) { return ap<SFXGrain>(sfx->FirstGrain.addr + uint32_t(index) * 8u)->OpcodeData.MicroOp.Type; };
        const auto grainArg0 = [&](int32_t index) { return int8_t(*reinterpret_cast<int8_t *>(ap<SFXGrain>(sfx->FirstGrain.addr + uint32_t(index) * 8u))); };

        switch (type)
        {
        case kGrainNull: case kGrainXrefId: case kGrainXrefNum: case kGrainControlNull: case kGrainLoopStart: case kGrainMarker:
            // snd_SFX_GRAIN_TYPE_NULL [0x752c, release 0x3f6c], XREF_ID [0x8150], XREF_NUM [0x8188], CONTROL_NULL [0x844c], LOOP_START [0x8484], MARKER [0x93a0]: nothing
            return 0;

        case kGrainTone: case kGrainTone2:
        {
            // snd_SFX_GRAIN_TYPE_TONE [0x7564, release 0x3f74]: a voice plays the tone: volume and pan from the handler, the tone's own volume, pan and
            // priority (scaled by the sound's volume), pitch from the handler's note
            const uint32_t toneAddress = dataAt();
            Tone *tone = ap<Tone>(toneAddress);
            h->SH.Current_Vol = int16_t(int16_t((int32_t(h->App_Vol) * int32_t(h->SH.Original_Vol)) >> 10) + h->LFO_Vol);
            if (h->SH.Current_Vol > 0x7f) h->SH.Current_Vol = 0x7f;
            if (h->SH.Current_Vol < 0) h->SH.Current_Vol = 0;
            h->SH.Current_Pan = int16_t(h->App_Pan + h->LFO_Pan);
            while (h->SH.Current_Pan > 0x167) h->SH.Current_Pan = int16_t(h->SH.Current_Pan - 0x168);
            while (h->SH.Current_Pan < 0) h->SH.Current_Pan = int16_t(h->SH.Current_Pan + 0x168);
            const int32_t priority = scalePriorityForVolume(h->App_Vol, toneAddress);
            lockVoiceAllocator(true);
            const int32_t voice = (tone->Flags & 8) == 0 ? allocateVoice(int32_t(sfx->VolGroup), priority) : allocateNoiseVoice(int32_t(sfx->VolGroup), priority);
            if (voice != -1)
            {
                h->SH.Voices.core[voice / 0x18] |= 1u << (uint32_t(voice % 0x18) & 0x1fu);
                VoiceAttributes *v = vrec(voice);
                v->Owner = {handler};
                v->OwnerProc = m_sfxOwnerProc;
                v->Tone = {toneAddress};
                // the tone's volume (OwnerData.BlockData.g_vol): a register or random when negative
                int8_t gVol;
                if (tone->Vol < 0)
                {
                    if (tone->Vol < -4)
                    {
                        if (tone->Vol == -5)
                            gVol = int8_t(randomUInt16() & 0x7f);
                        else
                            gVol = toneReg(tone->Vol);
                    }
                    else
                        gVol = toneReg(tone->Vol);
                }
                else
                    gVol = tone->Vol;
                if (gVol < 0) gVol = 0;
                v->OwnerData.BlockData.g_vol = gVol;
                int16_t gPan;
                if (tone->Pan < 0)
                {
                    if (tone->Pan < -4)
                    {
                        if (tone->Pan == -5)
                        {
                            const uint32_t rand = randomUInt16();
                            gPan = int16_t(int16_t(rand) + int16_t(rand / 0x168) * -0x168);
                        }
                        else
                            gPan = int16_t((int32_t(toneReg(tone->Pan)) * 0x168) / 0x7f);
                    }
                    else
                        gPan = int16_t((int32_t(toneReg(tone->Pan)) * 0x168) / 0x7f);
                }
                else
                    gPan = tone->Pan;
                while (gPan < 0) gPan = int16_t(gPan + 0x168);
                while (gPan > 0x167) gPan = int16_t(gPan - 0x168);
                v->OwnerData.BlockData.g_pan = gPan;
                v->StartNote = h->Current_Note;
                v->StartFine = h->Current_Fine;
                v->Current_PB = h->Current_PB;
                v->Current_PM = h->SH.Current_PM;
                v->Priority = uint8_t(priority);
                v->VolGroup = sfx->VolGroup;
                const int32_t pan = (ap<SFX>(h->SH.Sound.addr)->Flags & kSfxCollapsePan) == 0 ? int32_t(gPan) : collapsePan(int32_t(gPan), int32_t(h->App_Vol));
                v->Volume.right = 0;
                v->Volume.left = 0;
                makeVolumes(0x7f, 0, h->SH.Current_Vol, h->SH.Current_Pan, int32_t(v->OwnerData.BlockData.g_vol), pan, voiceAddress(uint32_t(voice)) + 0x20u);
                startVAGVoice(voice, ((uint16_t(tone->Flags) >> 3) & 1u) != 0);
            }
            unlockVoiceAllocator();
            return 0;
        }

        case kGrainLfoSettings:
        {
            // snd_SFX_GRAIN_TYPE_LFO_SETTINGS [0x81c0, release 0x4464]: sets up (or, with no target, removes) one of the handler's four LFOs
            const LFOParams *p = ap<LFOParams>(dataAt());
            const uint32_t lfoAddress = handler + uint32_t(offsetof(BlockSoundHandler, lfo)) + uint32_t(p->which_lfo) * uint32_t(sizeof(LFOTracker));
            LFOTracker *l = ap<LFOTracker>(lfoAddress);
            l->target = p->target;
            if (l->target == 0)
            {
                removeLFO(lfoAddress);
                l->type = 0;
            }
            else
            {
                l->type = p->shape;
                l->target = p->target;
                l->target_extra = p->target_extra;
                l->setup_flags = uint8_t(p->flags);
                l->depth = p->depth;
                l->orig_depth = p->depth;
                l->step_size = p->step_size;
                l->orig_step_size = p->step_size;
                l->state_hold1 = 0;
                l->last_lfo = 0;
                if (l->type == 2) l->state_hold1 = int32_t(p->duty_cycle);
                l->state_hold2 = 0;
                if ((uint16_t(l->setup_flags) | uint16_t(uint16_t(l->running_flags) << 8)) & 2)
                    l->next_step = int32_t((uint32_t(randomUInt16()) & 0x7ffu) << 16);
                else
                    l->next_step = int32_t(uint32_t(p->start_offset) << 16);
                initLFO(lfoAddress);
            }
            return 0;
        }

        case kGrainStartChild:
        {
            // snd_SFX_GRAIN_TYPE_STARTCHILDSOUND [0xa184, release 0x5300]: plays another sound (this bank's, or one found by name) as this sound's child,
            // with this handler's volume, pan, pitch and registers; not while the handler's own original volume is 0
            const uint32_t data = dataAt();
            const uint32_t *words = ap<uint32_t>(data);
            if (h->SH.Original_Vol == 0) return 0;
            int32_t volume;
            const int32_t w0 = int32_t(words[0]);
            if (w0 < 0)
            {
                if (w0 < -4)
                {
                    if (words[0] == 0xfffffffbu)
                        volume = int32_t(randomUInt16() & 0x7fu);
                    else
                        volume = int32_t(toneReg(w0));
                }
                else
                    volume = int32_t(toneReg(w0));
            }
            else
                volume = w0;
            if (volume < 0) volume = -volume;
            if (volume > 0x7f) volume = 0x7f;
            const int32_t vol = volume;
            int16_t pan;
            const int32_t w1 = int32_t(words[1]);
            if (w1 < 0)
            {
                if (w1 < -4)
                {
                    if (words[1] == 0xfffffffbu)
                        pan = int16_t(uint32_t(randomUInt16()) % 0x168u);
                    else
                    {
                        int32_t g = int32_t(toneReg(w1));
                        if (g < 0) g = -g;
                        if (g > 0x7f) g = 0x7f;
                        pan = int16_t((g * 0x168) / 0x7f);
                    }
                }
                else
                {
                    int32_t g = int32_t(toneReg(w1));
                    if (g < 0) g = -g;
                    if (g > 0x7f) g = 0x7f;
                    pan = int16_t((g * 0x168) / 0x7f);
                }
            }
            else
                pan = int16_t(words[1]);
            uint32_t bank = h->block.addr;
            int32_t sound;
            if (int32_t(words[3]) < 0)
            {
                uint32_t found = 0;
                sound = findSoundByName(0, data + 0x10, &found);
                if (sound < 0 || found == 0)
                {
                    sound = findSoundByName(h->block.addr, data + 0x10, &found);
                    if (sound < 0) return 0;   // the original prints "Didn't find child sound" unless silent (printf: no counterpart)
                }
                bank = found;
            }
            else
                sound = int32_t(words[3]);
            SndPlayParams params{};
            params.mask = 0x8000007cu;
            params.vol = (int32_t(h->App_Vol) * int32_t(h->SH.Original_Vol)) / 0x7f;
            params.pan = int32_t(h->App_Pan);
            params.pitch_mod = h->App_PM;
            params.pitch_bend = h->App_PB;
            for (int i = 0; i < 4; ++i) params.reg[i] = h->Registers[i];
            lockMasterTick();
            const uint32_t child = playSFXWithStruct({bank}, sound, int16_t(vol), pan, params);
            if (child != 0) attachSoundToHandlersChildList(handler, child);
            unlockMasterTick();
            return 0;
        }

        case kGrainStopChild:
        {
            // snd_SFX_GRAIN_TYPE_STOPCHILDSOUND [0xa7e8, release 0x5618]: stops this handler's children that play the named (or indexed) sound
            const uint32_t data = dataAt();
            const uint32_t *words = ap<uint32_t>(data);
            lockMasterTick();
            uint32_t bank;
            int32_t sound;
            if (int32_t(words[3]) < 0)
            {
                uint32_t found = 0;
                sound = findSoundByName(0, data + 0x10, &found);
                if (sound < 0 || found == 0)
                {
                    sound = findSoundByName(h->block.addr, data + 0x10, &found);
                    if (sound < 0)
                    {
                        unlockMasterTick();
                        return 0;
                    }
                }
                bank = found;
            }
            else
            {
                sound = int32_t(words[3]);
                bank = h->block.addr;
            }
            const uint32_t wanted = ap<SFXBlock>(bank)->FirstSound.addr + uint32_t(sound) * uint32_t(sizeof(SFX));
            uint32_t child = h->SH.child.addr;
            while (child != 0)
            {
                const uint32_t next = ap<GenericSoundHandler>(child)->child.addr;
                if (ap<GenericSoundHandler>(child)->Sound.addr == wanted) stopHandlerPtrImpl(child, 0, 0);
                child = next;
            }
            unlockMasterTick();
            return 0;
        }

        case kGrainPlugin: // UNVERIFIED: not executed by the recorded or synthetic runs
            // snd_SFX_GRAIN_TYPE_PLUGIN_MESSAGE [0x9d24, release 0x50b4]: snd_DoExternCall into the registry of extern procedure tables (gExternHandlersList)
            throw Unsupported("SCREAM: the PLUGIN_MESSAGE grain calls an extern procedure (snd_RegisterExternProcHandler is not translated)"); // UNVERIFIED: not executed by the recorded or synthetic runs

        case kGrainBranch:
        {
            // snd_SFX_GRAIN_TYPE_BRANCH [0x9ddc, release 0x510c]: the handler becomes another sound (this bank's or found by name): its voices are
            // silenced and it starts that sound's grains
            // (no bank of the recordings holds a BRANCH grain; the synthetic streams do)
            const uint32_t data = dataAt();
            const int32_t *words = ap<int32_t>(data);
            uint32_t victim = 0, bank;
            int32_t sound;
            if (words[3] < 0)
            {
                uint32_t found = 0;
                sound = findSoundByName(0, data + 0x10, &found);
                if (sound < 0 || found == 0)
                {
                    sound = findSoundByName(h->block.addr, data + 0x10, &found);
                    if (sound < 0) return -1;
                }
                bank = found;
            }
            else
            {
                bank = h->block.addr;
                sound = words[3];
            }
            silenceVoicesEx(h->SH.Voices, false);
            h->SH.Voices.core[1] = 0;
            h->SH.Voices.core[0] = 0;
            const uint32_t target = ap<SFXBlock>(bank)->FirstSound.addr + uint32_t(sound) * uint32_t(sizeof(SFX));
            SFX *t = ap<SFX>(target);
            if ((t->Flags & 8) != 0)
            {
                if (checkInstanceLimit(target, int32_t(h->App_Vol), 0, &victim) == 0) return -1;
                if (victim != 0 && victim != handler) stopHandlerPtrImpl(victim, 1, 0);
            }
            t->Flags |= 0x4000;
            if (t->NumGrains == 0) return -1;
            h->SH.Sound = {target};
            h->SH.Original_Vol = int16_t(t->Vol);
            h->SH.Original_Pan = t->Pan;
            h->SH.Current_Vol = int16_t((int32_t(h->App_Vol) * int32_t(t->Vol)) >> 10);
            h->SH.VolGroup = t->VolGroup;
            h->CountDown = int16_t(ap<SFXGrain>(t->FirstGrain.addr)->Delay);
            h->NextGrain = -1;
            h->sk_doing_skipping_play = 0;
            h->sk_grains_to_play = 0;
            h->sk_grains_to_skip = 0;
            h->block = {bank};
            return 0;
        }

        case kGrainLoopEnd:
        {
            // snd_SFX_GRAIN_TYPE_LOOP_END [0x84bc, release 0x459c]: back to the nearest LOOP_START before (error 8 when there is none)
            bool found = false;
            int32_t at = h->NextGrain;
            while (at = at - 1, -1 < at && !found)
                if (grainType(at) == kGrainLoopStart)
                {
                    h->NextGrain = int16_t(at - 1);
                    found = true;
                }
            if (found) return 0;
            showError(8);
            return -1;
        }

        case kGrainLoopContinue:
        {
            // snd_SFX_GRAIN_TYPE_LOOP_CONTINUE [0x85e8, release 0x462c]: forward to the next LOOP_END (error 9)
            // (no bank of the recordings holds a LOOP_CONTINUE grain; the synthetic streams do)
            bool found = false;
            int32_t at = h->NextGrain;
            while (at = at + 1, at < int32_t(sfx->NumGrains) && !found)
                if (grainType(at) == kGrainLoopEnd)
                {
                    h->NextGrain = int16_t(at);
                    found = true;
                }
            if (found) return 0;
            showError(9);
            return -1;
        }

        case kGrainStop:
            // snd_SFX_GRAIN_TYPE_STOP [0x871c, release 0x46c8]: the sound is over
            return -1;

        case kGrainRandPlay:
        {
            // snd_SFX_GRAIN_TYPE_RAND_PLAY [0x8818, release 0x4714]: plays one of Arg0 groups of Arg1 grains (not the one played last: it is kept in Arg2,
            // which the original writes into the bank image)
            if (h->sk_doing_skipping_play == 0)
            {
                if (arg[0] == 0) divideByZero();
                int32_t pick = int32_t(randomUInt16()) % int32_t(arg[0]);
                if (pick == arg[2])
                {
                    pick = pick + 1;
                    if (pick == arg[0]) pick = 0;
                }
                arg[2] = int8_t(pick);
                h->NextGrain = int16_t(h->NextGrain + int16_t(arg[1]) * int16_t(pick));
                h->sk_grains_to_play = int16_t(arg[1] + 1);
                h->sk_grains_to_skip = int16_t(int16_t((arg[0] - 1) - int16_t(pick)) * int16_t(arg[1]));
                h->sk_doing_skipping_play = 1;
                return 0;
            }
            showError(10, ap<SFXBlock>(h->block.addr)->BlockID, uint32_t(getSoundIndexInBlock(h->block.addr, sfxAddress)), uint32_t(int32_t(h->NextGrain) + 1));
            return -1;
        }

        case kGrainRandDelay:
        {
            // snd_SFX_GRAIN_TYPE_RAND_DELAY [0x89fc, release 0x4824]: a random delay of 0..Arg ticks
            const uint32_t r = randomUInt16();
            const uint32_t modulus = (opcode & 0xffffffu) + 1u;
            if (modulus == 0) divideByZero();
            return int32_t(r % modulus);
        }

        case kGrainRandPb:
        {
            // snd_SFX_GRAIN_TYPE_RAND_PB [0x8a78, release 0x4870]: a random pitch bend of up to +-Arg percent of the range
            const uint32_t r = randomUInt16();
            const uint32_t spread = ((r % 0x7fffu) * 0xffffu) / 0x7fffu - 0x8000u;
            const int32_t value = int32_t(uint32_t(int32_t(arg[0])) * spread) / 100;
            setSFXPitchbend(h->SH.OwnerID, int16_t(value));
            return 0;
        }

        case kGrainPb:
        {
            // snd_SFX_GRAIN_TYPE_PB [0x8b88, release 0x4938]: a pitch bend of Arg / 127 of the range
            int16_t bend;
            if (arg[0] < 0)
            {
                int32_t v = int32_t(arg[0]) * -0x8000;
                if (v < 0) v += 0x7f;
                bend = int16_t(-int16_t(v >> 7));
            }
            else
                bend = int16_t((int32_t(arg[0]) * 0x7fff) / 0x7f);
            setSFXPitchbend(h->SH.OwnerID, bend);
            return 0;
        }

        case kGrainAddPb:
        {
            // snd_SFX_GRAIN_TYPE_ADD_PB [0x8c78, release 0x49b0]: the pitch bend moves by Arg / 127 of the range, within the 16-bit range
            int32_t v = int32_t(h->Current_PB) + (int32_t(arg[0]) * 0x7fff) / 0x7f;
            if (v > 0x7fff) v = 0x7fff;
            if (v < -0x8000) v = -0x8000;
            setSFXPitchbend(h->SH.OwnerID, int16_t(v));
            return 0;
        }

        case kGrainSetRegister:
            // snd_SFX_GRAIN_TYPE_SET_REGISTER [0x8d58, release 0x4a34]
            reg(arg[0]) = arg[1];
            return 0;

        case kGrainSetRegisterRand:
        {
            // snd_SFX_GRAIN_TYPE_SET_REGISTER_RAND [0x8e1c, release 0x4a70]: (no bank of the recordings holds it; the synthetic streams do)
            const int32_t span = (int32_t(arg[2]) - int32_t(arg[1])) + 1;
            const int32_t r = int32_t(randomUInt16());
            if (span == 0) divideByZero();
            reg(arg[0]) = int8_t(int8_t(r % span) + arg[1]);
            return 0;
        }

        case kGrainIncRegister:
        {
            // snd_SFX_GRAIN_TYPE_INC_REGISTER [0x8f44, release 0x4b04]: saturating at 127
            int8_t &r = reg(arg[0]);
            int32_t v = int32_t(r) + 1;
            if (v > 0x7f) v = 0x7f;
            r = int8_t(v);
            return 0;
        }

        case kGrainDecRegister:
        {
            // snd_SFX_GRAIN_TYPE_DEC_REGISTER [0x9090, release 0x4b74]: (no bank of the recordings holds it; the synthetic streams do)
            int8_t &r = reg(arg[0]);
            int32_t v = int32_t(r) - 1;
            if (v < -0x80) v = -0x80;
            r = int8_t(v);
            return 0;
        }

        case kGrainTestRegister:
        {
            // snd_SFX_GRAIN_TYPE_TEST_REGISTER [0x91dc, release 0x4be4]: skips the next grain unless the register (>= for 0, == for 1, <= for 2) the value
            const int8_t value = reg(arg[0]);
            if (arg[1] == 1)
            {
                if (value != arg[2]) h->NextGrain = int16_t(h->NextGrain + 1);
            }
            else if (arg[1] < 2)
            {
                if (arg[1] == 0 && arg[2] <= value) h->NextGrain = int16_t(h->NextGrain + 1);
            }
            else if (arg[1] == 2 && value <= arg[2])
                h->NextGrain = int16_t(h->NextGrain + 1);
            return 0;
        }

        case kGrainGotoMarker:
        {
            // snd_SFX_GRAIN_TYPE_GOTO_MARKER [0x93d8, release 0x4cb0]: (no bank of the recordings holds it; the synthetic streams do)
            const int8_t wanted = arg[0];
            bool found = false;
            for (int32_t i = 0; i < int32_t(sfx->NumGrains) && !found; ++i)
                if (grainType(i) == kGrainMarker && grainArg0(i) == wanted)
                {
                    h->NextGrain = int16_t(i - 1);
                    found = true;
                }
            if (found) return 0;
            showError(0xb);
            return -1;
        }

        case kGrainGotoRandomMarker:
        {
            // snd_SFX_GRAIN_TYPE_GOTO_RANDOM_MARKER [0x9544, release 0x4d58]: (no bank of the recordings holds it; the synthetic streams do)
            const int32_t span = (int32_t(arg[1]) - int32_t(arg[0])) + 1;
            const int32_t r = int32_t(randomUInt16());
            if (span == 0) divideByZero();
            const int32_t wanted = r % span + int32_t(arg[0]);
            bool found = false;
            for (int32_t i = 0; i < int32_t(sfx->NumGrains) && !found; ++i)
                if (grainType(i) == kGrainMarker && int32_t(grainArg0(i)) == wanted)
                {
                    h->NextGrain = int16_t(i - 1);
                    found = true;
                }
            if (found) return 0;
            showError(0xc, uint32_t(wanted));
            return -1;
        }

        case kGrainWaitForAllVoices:
            // snd_SFX_GRAIN_TYPE_WAIT_FOR_ALL_VOICES [0x9708, release 0x4e54]: (no bank of the recordings holds it; the synthetic streams do)
            if (h->SH.Voices.core[0] == 0 && h->SH.Voices.core[1] == 0) return 0;
            h->NextGrain = int16_t(h->NextGrain - 1);
            return 1;

        case kGrainPlayCycle:
        {
            // snd_SFX_GRAIN_TYPE_PLAY_CYCLE [0x97a4, release 0x4e90]: plays the Arg0 groups of Arg1 grains in turn (the group is kept in Arg2)
            // (no bank of the recordings holds it; the synthetic streams do)
            if (h->sk_doing_skipping_play == 0)
            {
                const int8_t played = arg[2];
                arg[2] = int8_t(arg[2] + 1);
                if (arg[2] == arg[0]) arg[2] = 0;
                h->NextGrain = int16_t(h->NextGrain + int16_t(arg[1]) * int16_t(played));
                h->sk_grains_to_play = int16_t(arg[1] + 1);
                h->sk_grains_to_skip = int16_t(int16_t((arg[0] - 1) - int16_t(played)) * int16_t(arg[1]));
                h->sk_doing_skipping_play = 1;
                return 0;
            }
            showError(0xd);
            return -1;
        }

        case kGrainAddRegister:
        {
            // snd_SFX_GRAIN_TYPE_ADD_REGISTER [0x9924, release 0x4f5c]: (no bank of the recordings holds it; the synthetic streams do)
            int8_t &r = reg(arg[1]);
            int32_t v = int32_t(r) + int32_t(arg[0]);
            if (v > 0x7f) v = 0x7f;
            if (v < -0x80) v = -0x80;
            r = int8_t(v);
            return 0;
        }

        case kGrainKeyOffVoices:
            // snd_SFX_GRAIN_TYPE_KEY_OFF_VOICES [0x9ac0, release 0x4fc0]: the sound's voices are released; it owns none afterwards
            keyOffVoicesEx(h->SH.Voices, false);
            h->SH.Voices.core[1] = 0;
            h->SH.Voices.core[0] = 0;
            return 0;

        case kGrainKillVoices:
            // snd_SFX_GRAIN_TYPE_KILL_VOICES [0x9b30, release 0x4ff8]: the sound's voices are silenced
            silenceVoicesEx(h->SH.Voices, false);
            h->SH.Voices.core[1] = 0;
            h->SH.Voices.core[0] = 0;
            return 0;

        case kGrainOnStopMarker:
            // snd_SFX_GRAIN_TYPE_ON_STOP_MARKER [0x9ba0, release 0x5030]: the normal play ends here: next is the last grain
            // (no bank of the recordings holds it; the stop path looks for it)
            h->NextGrain = int16_t(int32_t(sfx->NumGrains) - 1);
            return 0;

        case kGrainCopyRegister:
        {
            // snd_SFX_GRAIN_TYPE_COPY_REGISTER [0x9bf4, release 0x5050]: (no bank of the recordings holds it; the synthetic streams do)
            const int8_t value = reg(arg[0]);
            reg(arg[1]) = value;
            return 0;
        }

        default:
            // snd_SFX_UNKNOWN_GRAIN_TYPE [0xaa38, release not matched]
            showError(0x5f);
            return -1;
        }
    }

    // snd_GetSoundIndexInBlock [0x8754]: the index of a sound (by its SFX address) in a bank, -1 when it is not there
    int32_t Driver::getSoundIndexInBlock(uint32_t bank, uint32_t sfxAddress)
    {
        const SFXBlock *b = ap<SFXBlock>(bank);
        for (int32_t i = 0; i < int32_t(b->NumSounds); ++i)
            if (uint32_t(i) * 0xcu + b->FirstSound.addr == sfxAddress) return i;
        return -1; // UNVERIFIED: not executed by the recorded or synthetic runs
    }

    // snd_FindSoundByName [playsnd.c, 0x123f0, release 0x9b70] with snd_CalcSoundNameHash [0x12768, release 0x9d08]: the sound of that 16-byte name in a bank
    // (the banks flagged as having names) or, with bank 0, in the first loaded bank that has it; the bank it was found in goes to *found. -1: not found.
    // (only the synthetic streams name a child sound)
    int32_t Driver::findSoundByName(uint32_t bank, uint32_t nameAddress, uint32_t *found)
    {
        if (bank == 0)
        {
            for (uint32_t b = m_blockListHead.addr; b != 0; b = ap<SFXBlock>(b)->NextBlock.addr)
            {
                const int32_t index = findSoundByName(b, nameAddress, found);
                if (index > -1)
                {
                    *found = b;
                    return index;
                }
            }
            return -1;
        }
        const SFXBlock *block = ap<SFXBlock>(bank);
        if (block->DataID != 0x6b6c4253u || (block->Flags & 0x100u) == 0) return -1;
        const uint32_t names = block->BlockNames.addr;
        const uint32_t table = ap<uint32_t>(names + 8u)[0];
        const int8_t *name = reinterpret_cast<const int8_t *>(ap<uint32_t>(nameAddress));
        int32_t sum = int32_t(name[0]) + int32_t(name[4]) + int32_t(name[8]) + int32_t(name[0xc]);
        if (sum < 0) sum = -sum;
        const int32_t hash = sum - (sum / 0x20) * 0x20;   // `local_10 + (iVar1 >> 5) * -0x20` for a non-negative sum
        int32_t at = int32_t(*ap<int16_t>(names + 0x18u + uint32_t(hash) * 2u));
        const uint32_t *wanted = ap<uint32_t>(nameAddress);
        for (;; ++at)
        {
            const uint32_t *entry = ap<uint32_t>(table + uint32_t(at) * 0x14u);
            if (entry[0] == 0) return -1;
            if (entry[0] == wanted[0] && entry[1] == wanted[1] && entry[2] == wanted[2] && entry[3] == wanted[3])
            {
                if (found) *found = bank;
                return int32_t(*ap<int16_t>(table + uint32_t(at) * 0x14u + 0x10u));
            }
        }
    }

    // snd_SFXOwnerProc [0xbc84, no standalone release counterpart]: the voice owner's callback of a block sound's voices (messages 1, 2 and 3 are the
    // same to it): the voice leaves the handler's set; when the handler then has no voices, no more grains and no children (or is a child), it is
    // deactivated (and so is its parent when that has nothing left).
    void Driver::sfxOwnerProc(int32_t voice, uint32_t owner)
    {
        GenericSoundHandler *h = ap<GenericSoundHandler>(owner);
        h->Voices.core[voice / 0x18] &= ~(1u << (uint32_t(voice % 0x18) & 0x1fu));
        const BlockSoundHandler *b = ap<BlockSoundHandler>(owner);
        if (h->Voices.core[0] == 0 && h->Voices.core[1] == 0 && b->NextGrain == -1 && (h->parent.addr != 0 || h->child.addr == 0))
        {
            lockMasterTick();
            removeLFOsForHandler(owner);
            deactivateHandler(owner, 0);
            if (h->parent.addr != 0)
            {
                const uint32_t parentAddress = h->parent.addr;
                GenericSoundHandler *parent = ap<GenericSoundHandler>(parentAddress);
                parent->child = h->child;
                if (h->child.addr != 0) ap<GenericSoundHandler>(h->child.addr)->parent = h->parent;
                h->parent = {0};
                const BlockSoundHandler *pb = ap<BlockSoundHandler>(parentAddress);
                if (parent->child.addr == 0 && parent->Voices.core[0] == 0 && parent->Voices.core[1] == 0 && pb->NextGrain == -1 && (parent->flags & kFlagStopping) == 0)
                {
                    removeLFOsForHandler(parentAddress);
                    deactivateHandler(parentAddress, 0);
                }
            }
            unlockMasterTick();
        }
    }

    // snd_ScalePriorityForVolume [0xc0c8, release 0x62bc]: a tone's priority, lowered with the sound's volume when the tone's flags (bits 1..2: 1 a fifth,
    // 2 a half of the priority at volume 0) ask for it. `volume` is the handler's App_Vol (1024 = full, 0x3b6 and up leaves the priority alone).
    int32_t Driver::scalePriorityForVolume(int32_t volume, uint32_t toneAddress)
    {
        const Tone *tone = ap<Tone>(toneAddress);
        int8_t priority = tone->Priority;
        int32_t scale = int32_t(priority);
        const uint16_t mode = uint16_t((int32_t(tone->Flags) >> 1) & 3);
        if ((uint16_t(tone->Flags) & 6) == 0) return int32_t(priority);
        if (mode == 1)
            scale = scale / 5;
        else if (mode == 2)
            scale = scale / 2;
        if (scale == 0) return int32_t(priority);
        if (volume < 0x3b7)
        {
            priority = int8_t(priority - (int8_t(scale) - int8_t((scale * volume) / 0x3b6)));
            return int32_t(priority);
        }
        return int32_t(priority);
    }

    // snd_CollapsePan [0xbf54, no standalone release counterpart]: a pan (0..359 degrees) pulled to the centre-front as the volume falls: 0 below volume
    // 0xab (one sound volume unit = 1/1024), unchanged from 0x356 up
    int32_t Driver::collapsePan(int32_t pan, int32_t volume)
    {
        int32_t result = pan;
        if (volume < 0x356)
        {
            if (volume < 0xab)
                result = 0; // UNVERIFIED: not executed by the recorded or synthetic runs
            else if (pan < 0xb5)
                result = ((volume - 0xaa) * pan) / 0x2ac;
            else
                result = 0x168 - ((0x168 - pan) * (volume - 0xaa)) / 0x2ac;
        }
        return result;
    }

    // ---- volume, pan and pitch of a block sound (blocksnd.c) -----------------------------------------------------------------------------------------

    // snd_SetSFXVolPan [0xad24, release 0x58dc]: a new volume (`volume` < 0: -volume, 0x7fffffff: unchanged; a change removes the volume effect) and pan
    // (-1 the sound's own, -2 unchanged) for a playing sound; the handler's current volume and pan are worked out (volume with the LFO's, pan with the
    // app pan and LFO's), the children get it too (unless `fromLfo`), and when it changed every voice of the sound gets new volumes (and, unless paused, its
    // volume registers are written).
    void Driver::setSFXVolPan(uint32_t handle, int32_t volume, int32_t pan, int32_t fromLfo)
    {
        int32_t voice = -1;
        const IopPtr<GenericSoundHandler> found = checkHandlerStillActive(handle);
        if (found.addr == 0) return;
        const uint32_t handler = found.addr;
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        const uint32_t sfxAddress = h->SH.Sound.addr;
        const SFX *sfx = ap<SFX>(sfxAddress);
        if (volume < 0)
            h->App_Vol = int16_t(-volume);
        else if (volume != 0x7fffffff && volume != h->App_Vol)
        {
            removeEffect(handler, 2);
            h->App_Vol = int16_t(volume);
        }
        if (pan == -1)
            h->App_Pan = sfx->Pan;
        else if (pan != -2)
            h->App_Pan = int16_t(pan);
        int32_t newVol = ((int32_t(h->App_Vol) * int32_t(h->SH.Original_Vol)) >> 10) + int32_t(h->LFO_Vol);
        if (newVol > 0x7f) newVol = 0x7f;
        if (newVol < 0) newVol = 0;
        int32_t newPan = int32_t(h->App_Pan) + int32_t(h->LFO_Pan);
        while (newPan > 0x167) newPan -= 0x168;
        while (newPan < 0) newPan += 0x168;
        if (newVol == h->SH.Current_Vol && newPan == h->SH.Current_Pan) return;
        if (fromLfo == 0 && h->SH.child.addr != 0 && h->SH.parent.addr == 0)
            for (uint32_t child = h->SH.child.addr; child != 0; child = ap<GenericSoundHandler>(child)->child.addr)
                setSFXVolPan(ap<GenericSoundHandler>(child)->OwnerID, (int32_t(h->App_Vol) * int32_t(h->SH.Original_Vol)) / 0x7f, pan, 0);
        h->SH.Current_Vol = int16_t(newVol);
        h->SH.Current_Pan = int16_t(newPan);
        const bool lockedHere = lockVoiceAllocator(true);
        while (voice = getNextHandlerVoice(handler, voice + 1), voice != -1)
        {
            VoiceAttributes *v = vrec(voice);
            int32_t voicePan;
            if ((ap<SFX>(h->SH.Sound.addr)->Flags & kSfxCollapsePan) == 0)
                voicePan = int32_t(v->OwnerData.BlockData.g_pan);
            else
                voicePan = collapsePan(int32_t(v->OwnerData.BlockData.g_pan), int32_t(h->App_Vol));
            makeVolumes(0x7f, 0, h->SH.Current_Vol, h->SH.Current_Pan, int32_t(v->OwnerData.BlockData.g_vol), voicePan, voiceAddress(uint32_t(voice)) + 0x20u);
            if ((h->SH.flags & 2) == 0)
            {
                const uint32_t left = uint32_t(adjustVolToGroup(v->Volume.left, int32_t(h->SH.VolGroup)));
                const uint16_t l = uint16_t((left & 0xffffu) >> 1);
                const uint32_t right = uint32_t(adjustVolToGroup(v->Volume.right, int32_t(h->SH.VolGroup)));
                const uint16_t rr = uint16_t((right & 0xffffu) >> 1);
                const uint32_t entry = (uint32_t(voice / 0x18) | (uint32_t(voice % 0x18) * 2u)) & 0xffffu;
                m_sd.setParam(entry, l);
                m_sd.setParam(entry | 0x100u, rr);
            }
            v->Priority = uint8_t(scalePriorityForVolume(int32_t(h->App_Vol), v->Tone.addr));
        }
        if (lockedHere) unlockVoiceAllocator();
    }

    // snd_SetSFXPitchbend [0xb554, release 0x5d04] / snd_SetSFXPitchModifier [0xb658, release 0x5d90]: the app's pitch bend / modifier of a playing sound
    // (and of its children), then the pitch of its voices follows
    void Driver::setSFXPitchbend(uint32_t handle, int16_t bend)
    {
        const IopPtr<GenericSoundHandler> found = checkHandlerStillActive(handle);
        if (found.addr == 0) return;
        BlockSoundHandler *h = ap<BlockSoundHandler>(found.addr);
        if (h->SH.child.addr != 0 && h->SH.parent.addr == 0)
            for (uint32_t child = h->SH.child.addr; child != 0; child = ap<GenericSoundHandler>(child)->child.addr)
                setSFXPitchbend(ap<GenericSoundHandler>(child)->OwnerID, bend);
        h->App_PB = bend;
        updateSFXPitch(found.addr);
    }
    void Driver::setSFXPitchModifier(uint32_t handle, int16_t modifier)
    {
        const IopPtr<GenericSoundHandler> found = checkHandlerStillActive(handle);
        if (found.addr == 0) return;
        BlockSoundHandler *h = ap<BlockSoundHandler>(found.addr);
        if (h->SH.child.addr != 0 && h->SH.parent.addr == 0)
            for (uint32_t child = h->SH.child.addr; child != 0; child = ap<GenericSoundHandler>(child)->child.addr)
                setSFXPitchModifier(ap<GenericSoundHandler>(child)->OwnerID, modifier);
        h->App_PM = modifier;
        updateSFXPitch(found.addr);
    }

    // snd_UpdateSFXPitch [0xb75c, release 0x5e1c]: the handler's pitch modifier (app + LFO) and bend (app + LFO, saturated to 16 bits) are worked out and
    // handed to every voice of the sound: a tone voice gets a new pitch register (unless paused), a noise voice a new clock.
    void Driver::updateSFXPitch(uint32_t handler)
    {
        BlockSoundHandler *h = ap<BlockSoundHandler>(handler);
        int32_t voice = -1;
        h->SH.Current_PM = int16_t(h->App_PM + h->LFO_PM);
        const int32_t bend = int32_t(h->App_PB) + int32_t(h->LFO_PB);
        if (bend < 0x8000)
            h->Current_PB = bend < -0x8000 ? int16_t(-0x8000) : int16_t(bend);
        else
            h->Current_PB = 0x7fff;
        const bool lockedHere = lockVoiceAllocator(true);
        while (voice = getNextHandlerVoice(handler, voice + 1), voice != -1)
        {
            VoiceAttributes *v = vrec(voice);
            v->Current_PB = h->Current_PB;
            v->Current_PM = h->SH.Current_PM;
            if ((h->SH.flags & 2) == 0)
            {
                const Tone *tone = ap<Tone>(v->Tone.addr);
                if ((uint16_t(tone->Flags) & 8) == 0)
                {
                    int32_t note, fine;
                    pitchBendTone(*tone, int32_t(h->Current_PB), int32_t(h->SH.Current_PM), int32_t(h->Current_Note), int32_t(h->Current_Fine), note, fine);
                    const uint16_t pitch = ps1Note2Pitch(tone->CenterNote, tone->CenterFine, uint16_t(note), int16_t(fine));
                    m_sd.setParam(((uint32_t(voice / 0x18) | (uint32_t(voice % 0x18) * 2u)) & 0xffffu) | 0x200u, pitch);
                }
                else
                {
                    int32_t clock = int32_t(tone->CenterNote) + (int32_t(v->Current_PB) * 0x20) / 0x7fff;
                    if (clock < 0) clock = 0;
                    if (clock > 0x3f) clock = 0x3f;
                    m_sd.setCoreAttr((uint32_t(voice / 0x18) & 0xffffu) | 8u, uint16_t(clock));
                }
            }
        }
        if (lockedHere) unlockVoiceAllocator();
    }
}

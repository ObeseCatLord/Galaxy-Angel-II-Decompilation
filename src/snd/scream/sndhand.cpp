// sndhand.c of SCREAM (tasks A3a and A3b): the handler table, the handle check, the front halves of the commands that act on a handle (stop, pause,
// continue) and, from A3b, everything behind them: finding and activating handlers, instance limits, the stop / pause / continue bodies, the handler
// update of the tick and the effect chains. Translated from SCREAM_D (-O0); each function names its debug address and the release offset of its
// counterpart. The sound handlers and effects live in the arena with the module's layout and are used through pointers into it (`ap<T>`), as the original
// does; CpuSuspendIntr / CpuResumeIntr pairs have no counterpart (the host is one thread).
//
// Host changes: the handler table (gBlockSoundHandler, 64 x BlockSoundHandler) is allocated in the arena on first use, where the original has .bss.
#include "ga2/snd/scream_driver.h"

namespace ga2::snd::scream
{
    namespace
    {
        // snd_LockMasterTick / snd_UnlockMasterTick as a scope: the original has no exceptions; the host leaves a seam by throwing Unsupported and
        // must not leave the lock count raised.
        struct TickLock
        {
            explicit TickLock(Driver &d) : driver(d) { driver.lockMasterTick(); }
            ~TickLock() { driver.unlockMasterTick(); }
            Driver &driver;
        };
    }

    // snd_InitHandlers [SCREAM_D 0x136f4, release 0xa678]: `count` handlers of `stride` bytes from `table`; OwnerID = 1 | slot << 16 | type << 24
    // (the generation starts at 1: the first handle handed out has generation 2), no sound, no effects, no voices.
    void Driver::initHandlers(uint32_t table, int32_t count, int32_t type, uint32_t stride)
    {
        uint32_t at = table;
        for (int32_t i = 0; i < count; ++i, at += stride)
        {
            GenericSoundHandler h = m_arena.load<GenericSoundHandler>(at);
            h.OwnerID = 1;
            h.OwnerID = h.OwnerID | (uint32_t(i) << 16) | (uint32_t(type) << 24);
            h.Sound = {0};
            h.Effects = {0};
            h.flags = 0;
            h.VolGroup = 0;
            h.Voices.core[1] = 0;
            h.Voices.core[0] = 0;
            m_arena.store(at, h);
        }
    }

    // snd_InitSoundHandlers [SCREAM_D 0x137f8, release 0xa6c4]: the 64 block-sound handlers (type 5), the 64 basic effects, an empty active list.
    // The basic-effect table (gBasicEffect, A3b) is zeroed in its words 0 and 2 (Flags and next) here.
    void Driver::initSoundHandlers()
    {
        ensureEngineTables();
        initHandlers(m_handlerTable, int32_t(kNumHandlers), 5, uint32_t(sizeof(BlockSoundHandler)));
        for (uint32_t i = 0; i < kNumHandlers; ++i)   // gBasicEffect[i].ec.Flags and .next
        {
            BasicEffect *e = ap<BasicEffect>(m_basicEffectTable + i * uint32_t(sizeof(BasicEffect)));
            e->ec.Flags = 0;
            e->ec.next = {0};
        }
        m_activeSoundListHead = {0};
        m_activeSoundListTail = {0};
    }

    // snd_CheckHandlerStillActive [SCREAM_D 0x14264, release 0xac28]: the handler a handle names, 0 when the handle is 0 or the handler has since
    // been given to another sound or deactivated (the stored OwnerID, with bit 31, differs).
    IopPtr<GenericSoundHandler> Driver::checkHandlerStillActive(uint32_t handle)
    {
        const int32_t slot = int32_t((handle >> 16) & 0xffu);
        if (handle == 0) return {0};
        if (handle == 0xffffffffu)
        {
            showError(100);
            return {0};
        }
        if (slot < 0 || slot >= int32_t(kNumHandlers))
        {
            showError(101, handle);
            return {0};
        }
        const uint32_t at = handlerAddress(uint32_t(slot));
        return m_arena.load<GenericSoundHandler>(at).OwnerID == handle ? IopPtr<GenericSoundHandler>{at} : IopPtr<GenericSoundHandler>{0};
    }

    // snd_StopSound [playsnd.c, SCREAM_D 0x11920, release 0x94f0]
    void Driver::stopSound(uint32_t handle)
    {
        TickLock lock(*this);
        const IopPtr<GenericSoundHandler> h = checkHandlerStillActive(handle);
        if (h.addr == 0) return;
        if (m_options.hostEngine) { stopHandlerPtrImpl(h.addr, 1, 0); return; }
        if (!engine.stopHandlerPtr) throw Unsupported("SCREAM: snd_StopHandlerPtr needs the sound handlers and voices (tasks A3b, A4b)"); // UNVERIFIED: not executed by the recorded or synthetic runs
        engine.stopHandlerPtr(h, 1, 0);
    }

    // snd_PauseSound [SCREAM_D 0x120ac, release 0x99b8]
    void Driver::pauseSound(uint32_t handle)
    {
        TickLock lock(*this);
        const IopPtr<GenericSoundHandler> h = checkHandlerStillActive(handle);
        if (h.addr == 0) return;
        if (m_options.hostEngine) { pauseHandlerPtrImpl(h.addr, 1); return; }
        if (!engine.pauseHandlerPtr) throw Unsupported("SCREAM: snd_PauseHandlerPtr needs the sound handlers and voices (tasks A3b, A4b)"); // UNVERIFIED: not executed by the recorded or synthetic runs
        engine.pauseHandlerPtr(h, 1);
    }

    // snd_ContinueSound [SCREAM_D 0x12118, release 0x99fc]
    void Driver::continueSound(uint32_t handle)
    {
        TickLock lock(*this);
        const IopPtr<GenericSoundHandler> h = checkHandlerStillActive(handle);
        if (h.addr == 0) return;
        if (m_options.hostEngine) { continueHandlerPtrImpl(h.addr, 1); return; }
        if (!engine.continueHandlerPtr) throw Unsupported("SCREAM: snd_ContinueHandlerPtr needs the sound handlers and voices (tasks A3b, A4b)"); // UNVERIFIED: not executed by the recorded or synthetic runs
        engine.continueHandlerPtr(h, 1);
    }

    // ---- task A3b: the handlers behind the commands ----------------------------------------------------------------------------------------------

    namespace
    {
        constexpr uint32_t kHandlerActive = 0x80000000u;   // OwnerID bit 31: the handler is in the active list
        constexpr uint8_t kFlagPaused = 2, kFlagStopping = 4;   // GenericSoundHandler.flags
        constexpr uint32_t kHandlerType = 5;                // OwnerID bits 24..28: 5 = block sound
        constexpr uint16_t kSfxLimited = 0x8, kSfxLowestVolume = 0x10, kSfxOldest = 0x20;   // SFX.Flags used by the instance limit
    }

    // snd_FindFreeHandler [SCREAM_D 0x138d4, release 0xa720]: the first handler of the table with no sound; its generation (the low half of OwnerID) is
    // advanced and its links cleared. 0 when all are in use.
    uint32_t Driver::findFreeHandler(uint32_t table, int32_t count, int32_t type, uint32_t stride)
    {
        uint32_t at = table;
        int32_t i = 0;
        for (;; ++i, at += stride)
        {
            if (count <= i) return 0;
            if (ap<GenericSoundHandler>(at)->Sound.addr == 0) break;
        }
        GenericSoundHandler *h = ap<GenericSoundHandler>(at);
        h->OwnerID = (((h->OwnerID & 0xffffu) + 1u) & 0xffffu) | (uint32_t(i) << 16) | (uint32_t(type) << 24);
        h->next = {0};
        h->parent = {0};
        h->child = {0};
        h->flags = 0;
        return at;
    }

    // snd_CheckInstanceLimit [0x13a60, release 0xa7f8]: may a sound with an instance limit start? 0 = no. `victim` receives the handler to stop first (0:
    // none): of the sound's instances the one with the lowest volume (SFX flag 0x10) or the oldest (0x20). `checkOriginal`: also count the handlers
    // that were started as this sound (orig_sound) and now play another (a branch grain).
    int32_t Driver::checkInstanceLimit(uint32_t sfxAddress, int32_t volume, int32_t checkOriginal, uint32_t *victim)
    {
        int32_t count = 0;
        uint32_t best = 0, walk = m_activeSoundListHead.addr;
        const SFX *sfx = ap<SFX>(sfxAddress);
        if (sfx->InstanceLimit == 0) return 0;
        if (victim) *victim = 0;
        for (; walk != 0; walk = ap<GenericSoundHandler>(walk)->next.addr)
        {
            const BlockSoundHandler *w = ap<BlockSoundHandler>(walk);
            if (((checkOriginal != 0 && w->orig_sound.addr == sfxAddress) || w->SH.Sound.addr == sfxAddress))
            {
                ++count;
                const BlockSoundHandler *b = best != 0 ? ap<BlockSoundHandler>(best) : nullptr;
                if (best == 0 || ((sfx->Flags & kSfxLowestVolume) != 0 && w->App_Vol < b->App_Vol) || ((sfx->Flags & kSfxOldest) != 0 && w->start_tick < b->start_tick))
                    best = walk;
            }
        }
        if (int32_t(sfx->InstanceLimit) - 1 < count)
        {
            if (best == 0 || ((((sfx->Flags & kSfxLowestVolume) == 0 || volume <= ap<BlockSoundHandler>(best)->App_Vol)) && (sfx->Flags & kSfxOldest) == 0)) return 0;
            *victim = best;
        }
        return 1;
    }

    // snd_GetFreeBlockSoundHandler [0x13d08, release 0xa91c]: a handler for a new sound, after the instance limit has had its say (a handler of the
    // sound's own instances may be stopped to make room).
    uint32_t Driver::getFreeBlockSoundHandler(uint32_t sfxAddress, int32_t volume, int32_t checkInstances)
    {
        uint32_t victim = 0;
        if (sfxAddress != 0 && (ap<SFX>(sfxAddress)->Flags & kSfxLimited) != 0 && checkInstances != 0)
        {
            if (checkInstanceLimit(sfxAddress, volume, checkInstances, &victim) == 0) return 0;
            if (victim != 0) stopHandlerPtrImpl(victim, 1, 0);
        }
        return findFreeHandler(m_handlerTable, int32_t(kNumHandlers), int32_t(kHandlerType), uint32_t(sizeof(BlockSoundHandler)));
    }

    // snd_ActivateHandler [0x13df8, release 0xa994]: the handler joins the end of the active list and its OwnerID gets bit 31.
    void Driver::activateHandler(uint32_t handler)
    {
        GenericSoundHandler *h = ap<GenericSoundHandler>(handler);
        h->next = {0};
        h->OwnerID |= kHandlerActive;
        uint32_t head = handler, tail = handler;
        if (m_activeSoundListTail.addr != 0)
        {
            head = m_activeSoundListHead.addr;
            tail = m_activeSoundListTail.addr;
            if (m_activeSoundListTail.addr != handler)
            {
                ap<GenericSoundHandler>(m_activeSoundListTail.addr)->next = {handler};
                head = m_activeSoundListHead.addr;
                tail = handler;
            }
        }
        m_activeSoundListTail = {tail};
        m_activeSoundListHead = {head};
    }

    // snd_DeactivateHandler [0x13ee0, release 0xaa10]: the handler leaves the active list, loses its sound (it is free again) and its effects; `children`
    // does the same to its child sounds.
    void Driver::deactivateHandler(uint32_t handler, int32_t children)
    {
        GenericSoundHandler *h = ap<GenericSoundHandler>(handler);
        uint32_t walk = m_activeSoundListHead.addr, previous = 0;
        h->Sound = {0};
        h->OwnerID &= ~kHandlerActive;
        for (; walk != 0 && walk != handler; walk = ap<GenericSoundHandler>(walk)->next.addr) previous = walk;
        if (walk == 0) return;
        if (previous == 0)
            m_activeSoundListHead = ap<GenericSoundHandler>(walk)->next;
        else
            ap<GenericSoundHandler>(previous)->next = ap<GenericSoundHandler>(walk)->next;
        if (ap<GenericSoundHandler>(walk)->next.addr == 0) m_activeSoundListTail = {previous};
        if (h->Effects.addr != 0)
        {
            freeEffectChain(h->Effects.addr);
            h->Effects = {0};
        }
        if (children != 0 && h->child.addr != 0) deactivateHandler(h->child.addr, children);
    }

    // snd_AttachSoundToHandlersChildList [0x140f0, release 0xab5c]: `childHandle` becomes the last child of `parent` (a child that already has a parent, or
    // one that is the parent or already in its list, is refused: errors 0x75 / 0x76).
    void Driver::attachSoundToHandlersChildList(uint32_t parent, uint32_t childHandle)
    {
        lockMasterTick();
        const IopPtr<GenericSoundHandler> child = checkHandlerStillActive(childHandle);
        if (child.addr == 0)
        {
            unlockMasterTick(); // UNVERIFIED: not executed by the recorded or synthetic runs
            return;
        }
        uint32_t at = parent;
        if (parent == child.addr || ap<GenericSoundHandler>(child.addr)->parent.addr != 0)
        {
            showError(0x75); // UNVERIFIED: not executed by the recorded or synthetic runs
            unlockMasterTick();
            return;
        }
        for (; ap<GenericSoundHandler>(at)->child.addr != 0; at = ap<GenericSoundHandler>(at)->child.addr)
        {
            if (ap<GenericSoundHandler>(at)->child.addr == child.addr)
            {
                showError(0x76); // UNVERIFIED: not executed by the recorded or synthetic runs
                unlockMasterTick();
                return;
            }
        }
        ap<GenericSoundHandler>(at)->child = child;
        ap<GenericSoundHandler>(child.addr)->parent = {at};
        unlockMasterTick();
    }

    // snd_StopHandler [0x143f0, release 0xacf4]: by handle (the slot is in bits 16..23)
    void Driver::stopHandler(uint32_t handle, int32_t children, int32_t silence)
    {
        stopHandlerPtrImpl(handlerAddress((handle >> 16) & 0xffu), children, silence);
    }

    // snd_StopHandlerPtr [0x14944, release 0xb068]: a block sound is told to stop (its on-stop grains run; it may go on sounding: then it stops later);
    // otherwise its voices are keyed off (released) or, paused or `silence`, silenced, and the handler leaves the active list. A child is taken out of
    // its parent's list; `children` stops the siblings after it too.
    void Driver::stopHandlerPtrImpl(uint32_t handler, int32_t children, int32_t silence)
    {
        GenericSoundHandler *h = ap<GenericSoundHandler>(handler);
        bool stopNow = true;
        if (((h->OwnerID >> 24) & 0x1fu) == kHandlerType)
        {
            h->flags |= kFlagStopping;
            stopNow = doBlockSoundStop(handler, silence) == 0;
        }
        if (stopNow)
        {
            lockVoiceAllocator(true);
            if (silence == 0 && (h->flags & kFlagPaused) == 0)
                keyOffVoicesEx(h->Voices, true);
            else
                silenceVoicesEx(h->Voices, true);
            unlockVoiceAllocator();
            if ((h->OwnerID & kHandlerActive) != 0) deactivateHandler(handler, 0);
        }
        if (h->parent.addr != 0)
        {
            GenericSoundHandler *parent = ap<GenericSoundHandler>(h->parent.addr);
            if (parent->child.addr == handler)
                parent->child = h->child;
            // else: the original prints "Tell Buzz, I'm not my parent's child" (printf: no counterpart)
        }
        if (h->child.addr != 0)
        {
            GenericSoundHandler *child = ap<GenericSoundHandler>(h->child.addr);
            if (child->parent.addr == handler) child->parent = h->parent;
            if (children != 0) stopHandlerPtrImpl(h->child.addr, children, silence);
        }
        h->child = {0};
    }

    // snd_PauseHandlerPtr [0x1447c, release 0xad38] / snd_ContinueHandlerPtr [0x14514, release 0xad94]
    void Driver::pauseHandlerPtrImpl(uint32_t handler, int32_t children)
    {
        GenericSoundHandler *h = ap<GenericSoundHandler>(handler);
        h->flags |= kFlagPaused;
        pauseVoicesOwnedWithOwner({handler});
        if (children != 0 && h->child.addr != 0) pauseHandlerPtrImpl(h->child.addr, 1);
    }
    void Driver::continueHandlerPtrImpl(uint32_t handler, int32_t children)
    {
        GenericSoundHandler *h = ap<GenericSoundHandler>(handler);
        unPauseVoicesOwnedWithOwner({handler});
        if (children != 0 && h->child.addr != 0) continueHandlerPtrImpl(h->child.addr, 1);
        h->flags = uint8_t(h->flags & 0xfdu);
    }

    // snd_StopAllHandlersForSound [0x14bbc, release 0xb1b0]
    void Driver::stopAllHandlersForSoundImpl(uint32_t sfx, int32_t silence)
    {
        for (uint32_t walk = m_activeSoundListHead.addr; walk != 0; walk = ap<GenericSoundHandler>(walk)->next.addr)
            if (ap<GenericSoundHandler>(walk)->Sound.addr == sfx) stopHandler(ap<GenericSoundHandler>(walk)->OwnerID, 1, silence);
    }

    // snd_StopAllSounds [0x14818, release 0xaf90]: every handler without a parent is stopped (silenced), every voice is silenced; the original then
    // sleeps (33 ms at a time) until the tick has taken the last handler off the list.
    void Driver::stopAllSoundsImpl()
    {
        uint32_t walk = m_activeSoundListHead.addr;
        lockMasterTick();
        for (; walk != 0; walk = ap<GenericSoundHandler>(walk)->next.addr)
        {
            const GenericSoundHandler *w = ap<GenericSoundHandler>(walk);
            if (w->parent.addr == 0 && (w->OwnerID & kHandlerActive) != 0) stopHandlerPtrImpl(walk, 1, 1);
        }
        silenceVoicesEx(VoiceFlags{{0xffffffffu, 0xffffffffu}}, true);
        unlockMasterTick();
        while (m_activeSoundListHead.addr != 0)
        {
            // (no recorded or synthetic stream stops sounds that outlive the silencing)
            if (!engine.delayThread) throw Unsupported("SCREAM: snd_StopAllSounds waits for the tick thread to take the last handler off the list"); // UNVERIFIED: not executed by the recorded or synthetic runs
            engine.delayThread();
        }
    }

    // snd_StopAllSoundsInGroup [0x14684, release 0xae80]: every sound of the volume groups in the mask
    void Driver::stopAllSoundsInGroupImpl(uint32_t groups)
    {
        uint32_t walk = m_activeSoundListHead.addr;
        lockMasterTick();
        for (; walk != 0; walk = ap<GenericSoundHandler>(walk)->next.addr)
            if (((1u << (uint32_t(int32_t(ap<GenericSoundHandler>(walk)->VolGroup)) & 0x1fu)) & groups) != 0) stopSound(ap<GenericSoundHandler>(walk)->OwnerID);
        unlockMasterTick();
    }

    // snd_GetNextHandlerVoice [0x14c68, release 0xb21c]: the next voice (from `from` on) the handler owns, -1 when none
    int32_t Driver::getNextHandlerVoice(uint32_t handler, int32_t from)
    {
        const GenericSoundHandler *h = ap<GenericSoundHandler>(handler);
        for (int32_t v = from; v <= 0x2f; ++v)
            if (((1u << (uint32_t(v % 0x18) & 0x1fu)) & h->Voices.core[v / 0x18]) != 0) return v;
        return -1;
    }

    // snd_UpdateHandlers [0x14d8c, release 0xb294]: one tick of every active handler that is not paused: the block sound's grains, then its effect chain;
    // a handler whose sound has run out is stopped.
    void Driver::updateHandlersImpl()
    {
        // `children` is snd_StopHandlerPtr's second argument (stop the child sounds too): set once a handler without a parent has finished, and then kept for
        // the handlers after it (the original's local is not reset in the loop)
        int32_t finished = 0, children = 0;
        for (uint32_t walk = m_activeSoundListHead.addr; walk != 0; walk = ap<GenericSoundHandler>(walk)->next.addr)
        {
            GenericSoundHandler *h = ap<GenericSoundHandler>(walk);
            if (((h->OwnerID >> 24) & 0x1fu) == kHandlerType && (h->flags & kFlagPaused) == 0)
            {
                finished = processBlockSoundTick(walk);
                if (finished != 0 && h->parent.addr == 0) children = 1;
            }
            if (finished == 0 && h->Effects.addr != 0 && (h->flags & kFlagPaused) == 0) finished = updateEffect(h->Effects.addr, walk);
            if (finished != 0)
            {
                stopHandlerPtrImpl(walk, children, 0);
                finished = 0;
            }
        }
    }

    // snd_UpdateEffect [0x14f30, release 0xb37c]: the effects of a chain, last first; the first that finishes (1) ends the walk. An effect that is not
    // being edited counts its interval down (when it has one) and runs its procedure when the count reaches zero.
    int32_t Driver::updateEffect(uint32_t effect, uint32_t handler)
    {
        EffectChain *ec = ap<EffectChain>(effect);
        if (ec->next.addr != 0 && updateEffect(ec->next.addr, handler) == 1) return 1;
        if ((ec->Flags & kHandlerActive) != 0) return 0;
        if (ec->delta_type == 1) ec->delta_counter = int16_t(ec->delta_counter - 1);
        if (ec->delta_counter != 0) return 0;
        switch (ec->proc.addr)
        {
        case 1: return autoPanHandler(effect, handler);
        case 2: return autoVolHandler(effect, handler);
        default: throw Unsupported("SCREAM: an effect procedure other than snd_AutoPanHandler and snd_AutoVolHandler (snd_AutoPitch and snd_AutoPitchBend are not translated)"); // UNVERIFIED: not executed by the recorded or synthetic runs
        }
    }

    // snd_FreeEffectChain [0x15058, release 0xb420]: the original walks the chain and writes each effect's Flags back unchanged (the effects are
    // not freed: the 64 effects of a run are never given back by a handler that ends; snd_RemoveEffectFromHandler is what frees one)
    void Driver::freeEffectChain(uint32_t effect)
    {
        EffectChain *ec = ap<EffectChain>(effect);
        if (ec->next.addr != 0) freeEffectChain(ec->next.addr);
        ec->Flags = ec->Flags;
    }

    // snd_RemoveEffect [0x150c8] / snd_FindEffect [0x1512c]: the effect of a handler whose flags match the mask. No standalone release counterpart.
    void Driver::removeEffect(uint32_t handler, uint32_t mask)
    {
        const uint32_t e = findEffect(handler, mask);
        if (e != 0) removeEffectFromHandler(handler, e);
    }
    uint32_t Driver::findEffect(uint32_t handler, uint32_t mask)
    {
        uint32_t e = ap<GenericSoundHandler>(handler)->Effects.addr;
        while (e != 0 && (ap<EffectChain>(e)->Flags & mask) == 0) e = ap<EffectChain>(e)->next.addr;
        return e;
    }

    // snd_GetFreeBasicEffect [0x151d8]: the first of the 64 basic effects whose in-use bit is clear, marked used with no next effect; 0 when none is free
    uint32_t Driver::getFreeBasicEffect()
    {
        for (uint32_t i = 0; i < kNumHandlers; ++i)
        {
            const uint32_t at = m_basicEffectTable + i * uint32_t(sizeof(BasicEffect));
            BasicEffect *e = ap<BasicEffect>(at);
            if ((e->ec.Flags & 1u) == 0)
            {
                e->ec.Flags = 1;
                e->ec.next = {0};
                return at;
            }
        }
        return 0;
    }

    // snd_AddEffectToHandler [0x152fc]: at the end of the handler's chain
    void Driver::addEffectToHandler(uint32_t handler, uint32_t effect)
    {
        GenericSoundHandler *h = ap<GenericSoundHandler>(handler);
        if (h->Effects.addr == 0)
        {
            h->Effects = {effect};
            return;
        }
        uint32_t e = h->Effects.addr;
        while (ap<EffectChain>(e)->next.addr != 0) e = ap<EffectChain>(e)->next.addr;
        ap<EffectChain>(e)->next = {effect};
    }

    // snd_RemoveEffectFromHandler [0x153b4, release 0xb54c]: the effect's in-use bit is cleared and it leaves the handler's chain
    void Driver::removeEffectFromHandler(uint32_t handler, uint32_t effect)
    {
        if (effect == 0) return;
        GenericSoundHandler *h = ap<GenericSoundHandler>(handler);
        ap<EffectChain>(effect)->Flags &= 0xfffffffeu;
        if (effect == h->Effects.addr)
            h->Effects = ap<EffectChain>(effect)->next;
        else
            for (uint32_t e = h->Effects.addr; e != 0;)
            {
                if (ap<EffectChain>(e)->next.addr == effect)
                {
                    ap<EffectChain>(e)->next = ap<EffectChain>(effect)->next;
                    e = 0;
                }
                else
                    e = ap<EffectChain>(e)->next.addr; // UNVERIFIED: not executed by the recorded or synthetic runs
            }
    }

    // snd_PauseAllSoundsInGroup [0x145ac, release 0xadf0] / snd_ContinueAllSoundsInGroup [0x14740, release 0xaf00]: every sound of the volume groups in the mask
    // that is not paused / is paused
    void Driver::pauseAllSoundsInGroup(uint32_t groups)
    {
        uint32_t walk = m_activeSoundListHead.addr;
        lockMasterTick();
        for (; walk != 0; walk = ap<GenericSoundHandler>(walk)->next.addr)
        {
            const GenericSoundHandler *w = ap<GenericSoundHandler>(walk);
            if (((1u << (uint32_t(int32_t(w->VolGroup)) & 0x1fu)) & groups) != 0 && (w->flags & kFlagPaused) == 0) pauseHandlerPtrImpl(walk, 1);
        }
        unlockMasterTick();
    }
    void Driver::continueAllSoundsInGroup(uint32_t groups)
    {
        uint32_t walk = m_activeSoundListHead.addr;
        lockMasterTick();
        for (; walk != 0; walk = ap<GenericSoundHandler>(walk)->next.addr)
        {
            const GenericSoundHandler *w = ap<GenericSoundHandler>(walk);
            if (((1u << (uint32_t(int32_t(w->VolGroup)) & 0x1fu)) & groups) != 0 && (w->flags & kFlagPaused) != 0) continueHandlerPtrImpl(walk, 1);
        }
        unlockMasterTick();
    }
}

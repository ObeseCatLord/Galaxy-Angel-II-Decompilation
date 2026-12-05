#pragma once
// The sound engine's state in a form both the real driver and the host driver can be reduced to (task A3b, docs/snd/EVENTLOG.md section 9).
//
// The real driver's state is the raw words of the module's .data and .bss (the harness's a3b-regions.bin: ga2_snd_harness --a3b-regions); the host's is its
// arena (the handlers, effects and voice records the engine uses through pointers, with the module's layout) plus the driver's scalar engine globals
// (Driver::engineGlobals). Both are reduced to the same list of (label, 32-bit value) words:
//   * pointers become what they point at: a handler or voice or effect by its index in its table, an LFO by (handler, LFO) , a sound, a tone or a bank
//     by (position of the bank in the block list, offset in the block); a function pointer by the function's identity;
//   * a handler that has no sound (free) is reduced to the fields the module sets for a free one, an effect that is not in use likewise, a voice that is free
//     or hard-locked to its status and links (the rest of their bytes is stale and nothing reads it);
//   * the 15-bit random number generator's state, the master and duck multipliers, the duckers, the LFO list, the global registers, the reverb state.
// The two lists are compared word by word; the first differences are named (describe()).
#include "ga2/snd/scream_driver.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace a3b
{
    using namespace ga2::snd::scream;

    // the module's .data / .bss as the harness dumps it (release image offsets), and how a debug-build symbol maps into it
    constexpr uint32_t kRegionStart = 0xfcec, kRegionEnd = 0x187a0, kDebugShift = 0xf078;

    struct BlockRef
    {
        uint32_t oracle = 0, host = 0, size = 0;   // the bank's pointer in the real driver, in the host's arena, and the size of its block (chunk 0)
    };

    struct Word
    {
        uint32_t label = 0, value = 0;
    };
    using Canon = std::vector<Word>;

    enum Section : uint32_t { kHandler = 1, kEffect = 2, kVoice = 3, kGlobal = 4 };
    inline uint32_t label(Section s, uint32_t item, uint32_t field) { return (uint32_t(s) << 28) | (item << 16) | field; }

    // global fields (kGlobal, item = index within the array, field = this)
    enum Global : uint32_t
    {
        gActiveLFOs, gNumLFOs, gBlockGlobalReg, gDuckers, gGroupDuck, gMasterVol, gPlaybackMode, gPanTable, gReverbDepthL, gReverbDepthR, gAwaitingChange, gAwaitingTick,
        gVerbFX, gR250Index, gR250Buffer, gTick, gLockMasterTick, gActiveHead, gActiveTail, gCount
    };

    struct Layout
    {
        uint32_t handlerBase = 0, effectBase = 0, voiceBase = 0;   // addresses of handler 0, effect 0, voice 0 in the view's address space
        std::vector<std::pair<uint32_t, uint32_t>> blocks;        // (start, size) of the live banks in list order, in the view's address space
        uint64_t maskHandlerBlock = 0;                             // handlers (bit = slot) whose `block` is not set yet: see staleHandlerBlocks
        std::vector<std::array<uint32_t, 3>> dead;                // (start, size, load number) of banks that were unloaded (the game may play a sound of one: the memory is intact)
        std::array<uint32_t, 4> effectProcs{0, 0, 0, 0};          // the addresses of snd_AutoPanHandler, AutoVolHandler, AutoPitchHandler, AutoPitchBendHandler
    };

    // a view of the memory that holds the engine's tables: the real driver's raw region or the host's arena
    struct MemView
    {
        virtual ~MemView() = default;
        virtual uint32_t u32(uint32_t address) const = 0;
        virtual uint16_t u16(uint32_t address) const = 0;
        virtual uint8_t u8(uint32_t address) const = 0;
    };

    // the scalar globals, from either side
    struct Globals
    {
        uint32_t activeLFOs = 0;   // an address of an LFOTracker, 0 none
        int32_t numLFOs = 0;
        std::array<int8_t, 32> regs{};
        std::array<int32_t, 24> duckers{};
        std::array<int32_t, 32> masterVol{}, groupDuck{};
        uint32_t playbackMode = 0;
        uint32_t panTable = 0;   // 1, 2 or 0
        std::array<int16_t, 2> depthL{}, depthR{};
        std::array<int32_t, 2> awaiting{}, awaitingTick{};
        std::array<std::array<int16_t, 28>, 2> verbFX{};
        int16_t r250Index = 0;
        std::array<uint16_t, 250> r250{};
        uint32_t tick = 0;
        int32_t lockMasterTick = 0;
        uint32_t activeHead = 0, activeTail = 0;
    };

    inline uint32_t refOfBlockPointer(const Layout &l, uint32_t pointer)
    {
        if (pointer == 0) return 0;
        for (size_t i = 0; i < l.blocks.size(); ++i)
            if (pointer >= l.blocks[i].first && pointer - l.blocks[i].first < l.blocks[i].second) return (uint32_t(i + 1) << 24) | (pointer - l.blocks[i].first);
        for (size_t i = l.dead.size(); i-- > 0;)
            if (pointer >= l.dead[i][0] && pointer - l.dead[i][0] < l.dead[i][1]) return ((0x80u + l.dead[i][2]) << 24) | (pointer - l.dead[i][0]);
        return 0xff000000u | (pointer & 0xffffffu);
    }
    inline uint32_t refOfIndexed(uint32_t pointer, uint32_t base, uint32_t stride, uint32_t count)
    {
        if (pointer == 0) return 0xffffffffu;
        if (pointer < base || (pointer - base) % stride != 0 || (pointer - base) / stride >= count) return 0xfffffffeu;
        return (pointer - base) / stride;
    }
    // an LFOTracker pointer: ((handler * 4 + lfo) + 1), 0 for none
    inline uint32_t refOfLfo(const Layout &l, uint32_t pointer)
    {
        if (pointer == 0) return 0;
        if (pointer < l.handlerBase) return 0xffffffffu;
        const uint32_t d = pointer - l.handlerBase, slot = d / 284u, rem = d % 284u;
        if (slot >= 64 || rem < 0x54 || (rem - 0x54) % 0x30 != 0 || (rem - 0x54) / 0x30 >= 4) return 0xffffffffu;
        return slot * 4 + (rem - 0x54) / 0x30 + 1;
    }

    // The handlers whose `block` field is not meaningful at this instant: snd_PlaySFXWithStruct takes a handler, sets its sound, and sets `block` only after
    // it has released the master tick (the harness can look in between: at the end of snd_UnlockMasterTick, the first of the allocator calls of the engine).
    // Until then the field holds what the handler's previous sound left, which may be the address of a bank that has been unloaded since (and, in the host's
    // arena, the address a later bank was loaded at). A handler whose block is not the start of a live bank in the REAL driver's view is masked in both; a host
    // handler that is wrong where the real one is right is a difference.
    inline uint64_t staleHandlerBlocks(const MemView &m, const Layout &l)
    {
        uint64_t mask = 0;
        for (uint32_t i = 0; i < 64; ++i)
        {
            const uint32_t h = l.handlerBase + i * 284u;
            if (m.u32(h + 4) == 0) continue;
            const uint32_t block = m.u32(h + 0x50);
            bool live = false;
            for (const auto &b : l.blocks) live = live || b.first == block;
            if (!live) mask |= 1ull << i;
        }
        return mask;
    }

    inline void build(const MemView &m, const Layout &l, const Globals &g, Canon &out)
    {
        out.clear();
        const auto put = [&](Section s, uint32_t item, uint32_t field, uint32_t value) { out.push_back({label(s, item, field), value}); };
        for (uint32_t i = 0; i < 64; ++i)
        {
            const uint32_t h = l.handlerBase + i * 284u;
            const uint32_t sound = m.u32(h + 4);
            put(kHandler, i, 0, m.u32(h));
            put(kHandler, i, 1, refOfBlockPointer(l, sound));
            put(kHandler, i, 2, refOfIndexed(m.u32(h + 8), l.effectBase, 28, 64));
            put(kHandler, i, 8, m.u8(h + 0x16));
            put(kHandler, i, 9, m.u8(h + 0x17));
            put(kHandler, i, 10, m.u32(h + 0x18));
            put(kHandler, i, 11, m.u32(h + 0x1c));
            put(kHandler, i, 12, refOfIndexed(m.u32(h + 0x20), l.handlerBase, 284, 64));
            put(kHandler, i, 13, refOfIndexed(m.u32(h + 0x24), l.handlerBase, 284, 64));
            put(kHandler, i, 14, refOfIndexed(m.u32(h + 0x28), l.handlerBase, 284, 64));
            if (sound == 0) continue;
            put(kHandler, i, 3, m.u16(h + 0xc));
            put(kHandler, i, 4, m.u16(h + 0xe));
            put(kHandler, i, 5, m.u16(h + 0x10));
            put(kHandler, i, 6, m.u16(h + 0x12));
            put(kHandler, i, 7, m.u16(h + 0x14));
            put(kHandler, i, 15, m.u8(h + 0x2c));
            put(kHandler, i, 16, m.u8(h + 0x2d));
            for (uint32_t f = 0; f < 10; ++f) put(kHandler, i, 17 + f, m.u16(h + 0x2e + 2 * f));   // PB, LFO_Vol, App_Vol, LFO_Pan, App_Pan, LFO_PB, App_PB, LFO_PM, App_PM, CountDown
            put(kHandler, i, 27, m.u16(h + 0x42));
            for (uint32_t r = 0; r < 4; ++r) put(kHandler, i, 28 + r, m.u8(h + 0x44 + r));
            put(kHandler, i, 32, m.u8(h + 0x48));
            put(kHandler, i, 33, m.u16(h + 0x4a));
            put(kHandler, i, 34, m.u16(h + 0x4c));
            put(kHandler, i, 35, (l.maskHandlerBlock >> i & 1u) != 0 ? 1u : refOfBlockPointer(l, m.u32(h + 0x50)));
            put(kHandler, i, 36, m.u32(h + 0x114));
            put(kHandler, i, 37, refOfBlockPointer(l, m.u32(h + 0x118)));
            for (uint32_t k = 0; k < 4; ++k)
            {
                const uint32_t a = h + 0x54 + 0x30 * k, f0 = 40 + 16 * k;
                put(kHandler, i, f0 + 0, m.u16(a));
                put(kHandler, i, f0 + 1, m.u8(a + 2));
                put(kHandler, i, f0 + 2, m.u8(a + 3));
                put(kHandler, i, f0 + 3, m.u8(a + 4));
                put(kHandler, i, f0 + 4, m.u8(a + 5));
                put(kHandler, i, f0 + 5, m.u16(a + 6));
                put(kHandler, i, f0 + 6, m.u32(a + 8));
                put(kHandler, i, f0 + 7, m.u32(a + 0xc));
                put(kHandler, i, f0 + 8, m.u32(a + 0x10));
                put(kHandler, i, f0 + 9, m.u32(a + 0x14));
                put(kHandler, i, f0 + 10, m.u32(a + 0x18));
                put(kHandler, i, f0 + 11, m.u32(a + 0x1c));
                put(kHandler, i, f0 + 12, m.u32(a + 0x20));
                put(kHandler, i, f0 + 13, m.u32(a + 0x24));
                put(kHandler, i, f0 + 14, refOfIndexed(m.u32(a + 0x28), l.handlerBase, 284, 64));
                put(kHandler, i, f0 + 15, refOfLfo(l, m.u32(a + 0x2c)));
            }
        }
        for (uint32_t i = 0; i < 64; ++i)
        {
            const uint32_t e = l.effectBase + i * 28u;
            const uint32_t flags = m.u32(e);
            put(kEffect, i, 0, flags);
            put(kEffect, i, 3, refOfIndexed(m.u32(e + 8), l.effectBase, 28, 64));
            if ((flags & 1u) == 0) continue;
            put(kEffect, i, 1, m.u16(e + 4));
            put(kEffect, i, 2, m.u16(e + 6));
            const uint32_t proc = m.u32(e + 0xc);
            uint32_t id = 0xffu;
            for (uint32_t k = 0; k < 4; ++k)
                if (l.effectProcs[k] != 0 && proc == l.effectProcs[k]) id = k + 1;
            if (proc == 0) id = 0;
            put(kEffect, i, 4, id);
            put(kEffect, i, 5, m.u32(e + 0x10));
            put(kEffect, i, 6, m.u16(e + 0x14));
            put(kEffect, i, 7, m.u16(e + 0x16));
            put(kEffect, i, 8, m.u16(e + 0x18));
        }
        for (uint32_t i = 0; i < 48; ++i)
        {
            const uint32_t v = l.voiceBase + i * 48u;
            const uint32_t status = m.u32(v + 8);
            put(kVoice, i, 0, refOfIndexed(m.u32(v), l.voiceBase, 48, 48));
            put(kVoice, i, 1, m.u32(v + 4));
            put(kVoice, i, 2, status);
            put(kVoice, i, 3, refOfIndexed(m.u32(v + 0xc), l.handlerBase, 284, 64));
            if (status == 0 || status == 3) continue;
            put(kVoice, i, 8, m.u8(v + 0x1a));
            put(kVoice, i, 9, m.u8(v + 0x1b));
            put(kVoice, i, 10, m.u32(v + 0x1c));
            if (status == 2) continue;   // allocated, not yet started: the engine has not filled in the rest (what is there is the voice's previous use)
            const uint32_t proc = m.u32(v + 0x10);
            put(kVoice, i, 4, proc == 0 ? 0u : 1u);   // the only voice callback is snd_SFXOwnerProc
            put(kVoice, i, 5, refOfBlockPointer(l, m.u32(v + 0x14)));
            put(kVoice, i, 6, m.u8(v + 0x18));
            put(kVoice, i, 7, m.u8(v + 0x19));
            put(kVoice, i, 11, m.u16(v + 0x20));
            put(kVoice, i, 12, m.u16(v + 0x22));
            put(kVoice, i, 13, m.u16(v + 0x24));
            put(kVoice, i, 14, m.u16(v + 0x26));
            put(kVoice, i, 15, m.u32(v + 0x28));
            put(kVoice, i, 16, m.u32(v + 0x2c));
        }
        put(kGlobal, 0, gActiveLFOs, refOfLfo(l, g.activeLFOs));
        put(kGlobal, 0, gNumLFOs, uint32_t(g.numLFOs));
        for (uint32_t i = 0; i < 32; ++i) put(kGlobal, i, gBlockGlobalReg, uint8_t(g.regs[i]));
        for (uint32_t i = 0; i < 24; ++i) put(kGlobal, i, gDuckers, uint32_t(g.duckers[i]));
        for (uint32_t i = 0; i < 32; ++i) put(kGlobal, i, gGroupDuck, uint32_t(g.groupDuck[i]));
        for (uint32_t i = 0; i < 32; ++i) put(kGlobal, i, gMasterVol, uint32_t(g.masterVol[i]));
        put(kGlobal, 0, gPlaybackMode, g.playbackMode);
        put(kGlobal, 0, gPanTable, g.panTable);
        for (uint32_t i = 0; i < 2; ++i)
        {
            put(kGlobal, i, gReverbDepthL, uint16_t(g.depthL[i]));
            put(kGlobal, i, gReverbDepthR, uint16_t(g.depthR[i]));
            put(kGlobal, i, gAwaitingChange, uint32_t(g.awaiting[i]));
            put(kGlobal, i, gAwaitingTick, uint32_t(g.awaitingTick[i]));
            for (uint32_t k = 0; k < 28; ++k) put(kGlobal, i * 28 + k, gVerbFX, uint16_t(g.verbFX[i][k]));
        }
        put(kGlobal, 0, gR250Index, uint16_t(g.r250Index));
        for (uint32_t i = 0; i < 250; ++i) put(kGlobal, i, gR250Buffer, g.r250[i]);
        put(kGlobal, 0, gTick, g.tick);
        put(kGlobal, 0, gLockMasterTick, uint32_t(g.lockMasterTick));
        put(kGlobal, 0, gActiveHead, refOfIndexed(g.activeHead, l.handlerBase, 284, 64));
        put(kGlobal, 0, gActiveTail, refOfIndexed(g.activeTail, l.handlerBase, 284, 64));
    }

    inline std::string describe(uint32_t lab)
    {
        static const char *const handlerFields[] = {"OwnerID", "Sound", "Effects", "Original_Vol", "Original_Pan", "Current_Vol", "Current_Pan", "Current_PM", "flags", "VolGroup", "Voices[0]",
                                                    "Voices[1]", "next", "parent", "child", "Current_Note", "Current_Fine", "Current_PB", "LFO_Vol", "App_Vol", "LFO_Pan", "App_Pan",
                                                    "LFO_PB", "App_PB", "LFO_PM", "App_PM", "CountDown", "NextGrain", "Registers[0]", "Registers[1]", "Registers[2]", "Registers[3]",
                                                    "sk_doing_skipping_play", "sk_grains_to_play", "sk_grains_to_skip", "block", "start_tick", "orig_sound"};
        static const char *const lfoFields[] = {"type", "target", "target_extra", "setup_flags", "running_flags", "depth", "orig_depth", "next_step", "step_size", "orig_step_size",
                                                "state_hold1", "state_hold2", "range", "last_lfo", "handler", "next"};
        static const char *const effectFields[] = {"Flags", "delta_counter", "delta_type", "next", "proc", "value", "delta_value", "delta_time", "destination"};
        static const char *const voiceFields[] = {"playlist", "voice", "Status", "Owner", "OwnerProc", "Tone", "StartNote", "StartFine", "Priority", "VolGroup", "StartTick", "Volume.left",
                                                  "Volume.right", "Current_PB", "Current_PM", "Flags", "OwnerData"};
        static const char *const globalNames[] = {"gActiveLFOs", "gNumLFOsInUse", "gBlockGlobalReg", "gDuckers", "gGroupDuckMult", "gMasterVol", "gStereoOrMono", "gPanTable", "gReverbDepthL",
                                                  "gReverbDepthR", "gAwaitingReverbChange", "gAwaitingReverbChangeTick", "gVerbFX (halfword)", "r250_index", "r250_buffer", "sTick",
                                                  "gLockMasterTick", "gActiveSoundListHead", "gActiveSoundListTail"};
        const uint32_t s = lab >> 28, item = (lab >> 16) & 0xfff, field = lab & 0xffff;
        char b[160];
        switch (s)
        {
        case kHandler:
            if (field < 38) std::snprintf(b, sizeof b, "handler %u %s", item, handlerFields[field]);
            else std::snprintf(b, sizeof b, "handler %u lfo[%u].%s", item, (field - 40) / 16, lfoFields[(field - 40) % 16]);
            break;
        case kEffect: std::snprintf(b, sizeof b, "effect %u %s", item, effectFields[field < 9 ? field : 0]); break;
        case kVoice: std::snprintf(b, sizeof b, "voice %u %s", item, voiceFields[field < 17 ? field : 0]); break;
        default: std::snprintf(b, sizeof b, "%s[%u]", globalNames[field < gCount ? field : 0], item); break;
        }
        return b;
    }

    // the first `limit` differences, one per line
    inline std::vector<std::string> diff(const Canon &real, const Canon &host, size_t limit = 6)
    {
        std::vector<std::string> out;
        if (real.size() != host.size())
        {
            // the lists have the same labels at the same places unless a free / used decision differs: find the first label that differs
            size_t i = 0;
            while (i < real.size() && i < host.size() && real[i].label == host[i].label) ++i;
            char b[200];
            std::snprintf(b, sizeof b, "the lists differ in shape at word %zu (real %s, host %s): a free / used decision differs", i,
                          i < real.size() ? describe(real[i].label).c_str() : "end", i < host.size() ? describe(host[i].label).c_str() : "end");
            out.push_back(b);
            return out;
        }
        for (size_t i = 0; i < real.size() && out.size() < limit; ++i)
        {
            if (real[i].label != host[i].label)
            {
                char b[200];
                std::snprintf(b, sizeof b, "the lists differ in shape at word %zu (real %s, host %s)", i, describe(real[i].label).c_str(), describe(host[i].label).c_str());
                out.push_back(b);
                return out;
            }
            if (real[i].value != host[i].value)
            {
                char b[200];
                std::snprintf(b, sizeof b, "%s: real %08x (%d), host %08x (%d)", describe(real[i].label).c_str(), real[i].value, int32_t(real[i].value), host[i].value, int32_t(host[i].value));
                out.push_back(b);
            }
        }
        return out;
    }

    // ---- the real side: the dumped region ----
    struct RealMem final : MemView
    {
        const std::vector<uint8_t> &region;
        uint32_t base;   // the module's base address in IOP RAM
        RealMem(const std::vector<uint8_t> &r, uint32_t b) : region(r), base(b) {}
        const uint8_t *at(uint32_t address, uint32_t n) const
        {
            static const uint8_t zeros[8] = {0, 0, 0, 0, 0, 0, 0, 0};
            const uint32_t off = address - (base + kRegionStart);
            if (address < base + kRegionStart || off + n > region.size()) return zeros;   // outside the dumped data (a block pointer's target): not read by build()
            return region.data() + off;
        }
        uint32_t u32(uint32_t a) const override { uint32_t v; std::memcpy(&v, at(a, 4), 4); return v; }
        uint16_t u16(uint32_t a) const override { uint16_t v; std::memcpy(&v, at(a, 2), 2); return v; }
        uint8_t u8(uint32_t a) const override { return *at(a, 1); }
        uint32_t debugAddress(uint32_t debugImageOffset) const { return base + debugImageOffset - kDebugShift; }
    };

    // release image offsets of the globals (debug offset - 0xf078)
    constexpr uint32_t kRelHandlers = 0x1238c, kRelEffects = 0x16a8c, kRelVoices = 0x17e3c, kRelActiveLFOs = 0x10e48, kRelNumLFOs = 0x10e4c, kRelGlobalReg = 0x10e68,
                       kRelDuckers = 0x1873c, kRelGroupDuck = 0x118ec, kRelMasterVol = 0x1186c, kRelPlaybackMode = 0x1196c, kRelPanTable = 0x111d8, kRelPanTable1 = 0x111dc,
                       kRelPanTable2 = 0x114ac, kRelDepthL = 0x11798, kRelDepthR = 0x1179c, kRelAwaiting = 0x117a0, kRelAwaitingTick = 0x117a8, kRelVerbFX = 0x11acc,
                       kRelActiveHead = 0x117dc, kRelActiveTail = 0x117e0, kRelTick = 0x117ec, kRelLock = 0x117f0, kRelR250Index = 0x10fdc, kRelR250 = 0x10fe0;

    inline Globals realGlobals(const RealMem &m)
    {
        Globals g;
        const uint32_t b = m.base;
        g.activeLFOs = m.u32(b + kRelActiveLFOs);
        g.numLFOs = int32_t(m.u32(b + kRelNumLFOs));
        for (uint32_t i = 0; i < 32; ++i) g.regs[i] = int8_t(m.u8(b + kRelGlobalReg + i));
        for (uint32_t i = 0; i < 24; ++i) g.duckers[i] = int32_t(m.u32(b + kRelDuckers + 4 * i));
        for (uint32_t i = 0; i < 32; ++i)
        {
            g.masterVol[i] = int32_t(m.u32(b + kRelMasterVol + 4 * i));
            g.groupDuck[i] = int32_t(m.u32(b + kRelGroupDuck + 4 * i));
        }
        g.playbackMode = m.u16(b + kRelPlaybackMode);
        const uint32_t pan = m.u32(b + kRelPanTable);
        g.panTable = pan == b + kRelPanTable1 ? 1u : pan == b + kRelPanTable2 ? 2u : 0u;
        for (uint32_t i = 0; i < 2; ++i)
        {
            g.depthL[i] = int16_t(m.u16(b + kRelDepthL + 2 * i));
            g.depthR[i] = int16_t(m.u16(b + kRelDepthR + 2 * i));
            g.awaiting[i] = int32_t(m.u32(b + kRelAwaiting + 4 * i));
            g.awaitingTick[i] = int32_t(m.u32(b + kRelAwaitingTick + 4 * i));
            for (uint32_t k = 0; k < 28; ++k) g.verbFX[i][k] = int16_t(m.u16(b + kRelVerbFX + 0x38 * i + 2 * k));
        }
        g.r250Index = int16_t(m.u16(b + kRelR250Index));
        for (uint32_t i = 0; i < 250; ++i) g.r250[i] = m.u16(b + kRelR250 + 2 * i);
        g.tick = m.u32(b + kRelTick);
        g.lockMasterTick = int32_t(m.u32(b + kRelLock));
        g.activeHead = m.u32(b + kRelActiveHead);
        g.activeTail = m.u32(b + kRelActiveTail);
        return g;
    }

    inline Layout realLayout(uint32_t base, const std::vector<BlockRef> &blocks, const std::vector<BlockRef> &history)
    {
        Layout l;
        l.handlerBase = base + kRelHandlers;
        l.effectBase = base + kRelEffects;
        l.voiceBase = base + kRelVoices;
        for (const BlockRef &b : blocks) l.blocks.emplace_back(b.oracle, b.size);
        for (size_t i = 0; i < history.size(); ++i) l.dead.push_back({history[i].oracle, history[i].size, uint32_t(i)});
        l.effectProcs = {base + 0x2648, base + 0x3494, base + 0x2d54, base + 0x2a34};   // release snd_AutoPanHandler, AutoVolHandler, AutoPitchHandler, AutoPitchBendHandler
        return l;
    }

    // ---- the host side ----
    struct HostMem final : MemView
    {
        IopArena &arena;
        explicit HostMem(IopArena &a) : arena(a) {}
        uint32_t u32(uint32_t a) const override { return arena.load<uint32_t>(a); }
        uint16_t u16(uint32_t a) const override { return arena.load<uint16_t>(a); }
        uint8_t u8(uint32_t a) const override { return arena.load<uint8_t>(a); }
    };

    inline Globals hostGlobals(const Driver::EngineGlobals &e)
    {
        Globals g;
        g.activeLFOs = e.activeLFOs;
        g.numLFOs = e.numLFOsInUse;
        g.regs = e.blockGlobalReg;
        for (uint32_t i = 0; i < 4; ++i)
        {
            g.duckers[i * 6 + 0] = e.duckers[i].source_group;
            g.duckers[i * 6 + 1] = int32_t(e.duckers[i].target_groups);
            g.duckers[i * 6 + 2] = e.duckers[i].full_duck_mult;
            g.duckers[i * 6 + 3] = e.duckers[i].attack_time;
            g.duckers[i * 6 + 4] = e.duckers[i].release_time;
            g.duckers[i * 6 + 5] = e.duckers[i].current_duck_mult;
        }
        g.masterVol = e.masterVol;
        g.groupDuck = e.groupDuck;
        g.playbackMode = e.playbackMode;
        g.panTable = uint32_t(e.panTable);
        g.depthL = e.reverbDepthL;
        g.depthR = e.reverbDepthR;
        g.awaiting = e.awaitingReverbChange;
        g.awaitingTick = e.awaitingReverbChangeTick;
        g.verbFX = e.verbFX;
        g.r250Index = e.r250Index;
        g.r250 = e.r250Buffer;
        g.tick = e.tick;
        g.lockMasterTick = e.lockMasterTick;
        g.activeHead = e.activeHead;
        g.activeTail = e.activeTail;
        return g;
    }

    inline Layout hostLayout(Driver &d, const std::vector<BlockRef> &blocks, const std::vector<BlockRef> &history, const Driver::EngineGlobals &e)
    {
        Layout l;
        l.handlerBase = d.handlerAddress(0);
        l.effectBase = e.effectTable;
        l.voiceBase = d.voiceAddress(0);
        for (const BlockRef &b : blocks) l.blocks.emplace_back(b.host, b.size);
        for (size_t i = 0; i < history.size(); ++i) l.dead.push_back({history[i].host, history[i].size, uint32_t(i)});
        l.effectProcs = {1, 2, 3, 4};   // the host's effect procedure numbers
        return l;
    }
}

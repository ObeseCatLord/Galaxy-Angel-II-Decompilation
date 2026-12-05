#pragma once
// The A4b part of the replay tool (task A4b, docs/snd/EVENTLOG.md section 8): the real driver's voice allocator and sound tick as a trace of calls
// (`a4b.trace`, `a4b-state.bin` of ga2_snd_harness --a4b-trace), and the host driver run through the same calls.
//
// What the trace holds: every entry into a watched function of the real SCREAM.IRX (the tick handler, the master-tick and voice-allocator locks, the
// allocator, the key-on / key-off paths) with its arguments and result, the libsd calls made inside each (and the values the reads returned), and the
// allocator's state after the functions that change it. Roots are the calls a thread makes into the allocator or the tick (the tick thread's handler,
// the command thread's locks, allocations and voice starts), nested calls are what those functions call themselves.
//
// How the host is driven: in the order of the real driver's clock, every root is executed by the host:
//   * the tick handler is the host's own (Driver::soundTickHandler), fired where the real timer fired ("schedule supplied": the hook that decides
//     whether a fire runs, defers or catches up is the host's, on lock counts the replay keeps equal to the reference's);
//   * the calls the sound engine (task A3b, not translated) makes into the allocator - the locks, snd_AllocateVoice, snd_StartVAGVoice (whose record
//     the engine had filled in: the fields it owns come from the trace), snd_KeyOffVoicesEx, snd_SilenceVoicesEx, snd_Pause/UnPauseVoicesOwnedWithOwner -
//     are supplied from the trace, with the trace's arguments, and the host's result is compared with the real one;
//   * the engine's calls from inside the tick (snd_UpdateHandlers, snd_CheckVerb, snd_HandleLFOs, snd_CheckDuckers) and from inside a voice owner's
//     callback are the seams; each runs the nested calls the trace shows for that invocation;
//   * the host's libsd calls of each such step are compared, call by call, with the real ones (ordinal and arguments); reads the real library answered
//     from the hardware (envelope registers, switch registers) are answered with the real value ("supplied"), and Note2Pitch's answer is compared;
//   * after each step the allocator state (voice records' allocator fields and the module's allocator and tick globals) is compared with the trace's.
#include "ga2/snd/scream_driver.h"

#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace a4b
{
    using namespace ga2::snd;
    using namespace ga2::snd::scream;

    struct Lib
    {
        int64_t entry = -1;
        uint32_t thread = 0;
        uint64_t cycle = 0;
        unsigned ordinal = 0;
        uint32_t a[5] = {};
        uint32_t v0 = 0;
        bool hasReturn = false;
        bool used = false;   // matched with a host call
    };

    struct Entry
    {
        uint32_t seq = 0;
        int64_t parent = -1;
        uint32_t thread = 0;
        uint64_t cycle = 0, exitCycle = 0;
        std::string name;
        uint32_t sp = 0, a[4] = {};
        uint32_t v0 = 0;
        long snapshot = -1, effective = -1;   // the state blob written at the exit (-1: none) and the latest one at or before it
        uint32_t tickAfter = 0;
        bool exited = false;
        // extras
        std::vector<uint8_t> rec, tone, recs;
        int owner = -1000;
        uint32_t mask[2] = {0, 0};
        uint32_t tickBefore = 0, lock = 0, inUse = 0, attention = 0;
        std::vector<uint32_t> children, libs;
        std::vector<uint32_t> ownedLibs;   // the libsd calls this step is answerable for (see Trace::finish)
    };

    struct Trace
    {
        std::vector<Entry> e;
        std::vector<Lib> libs;
        std::vector<uint8_t> state;
        uint32_t base = 0, blobBytes = 0;
        std::vector<uint32_t> roots;   // executable roots, in the order of the real run

        static std::vector<uint8_t> unhex(const std::string &s)
        {
            std::vector<uint8_t> out;
            for (size_t i = 0; i + 1 < s.size(); i += 2) out.push_back(uint8_t(std::strtoul(s.substr(i, 2).c_str(), nullptr, 16)));
            return out;
        }
        // names of the functions that a replayed step is made of: the host reproduces these as one unit and compares them with the trace
        static bool isStep(const std::string &n)
        {
            static const std::set<std::string> steps = {"tick", "lockmt", "unlockmt", "lockva", "unlockva", "alloc", "allocn", "start", "keyoffex",
                                                        "silence", "pause", "unpause", "upd", "verb", "lfo", "duck", "ownerproc"};
            return steps.count(n) != 0;
        }
        static bool isApi(const std::string &n)
        {
            static const std::set<std::string> api = {"lockmt", "unlockmt", "lockva", "unlockva", "alloc", "allocn", "start", "keyoffex", "silence", "pause", "unpause"};
            return api.count(n) != 0;
        }

        bool load(const char *textPath, const char *statePath, std::string &error)
        {
            std::ifstream f(textPath);
            if (!f) { error = std::string("cannot read ") + textPath; return false; }
            std::vector<uint8_t> raw;
            {
                std::ifstream s(statePath, std::ios::binary);
                if (!s) { error = std::string("cannot read ") + statePath; return false; }
                state.assign(std::istreambuf_iterator<char>(s), {});
            }
            std::string line;
            long lastSnapshot = -1;
            std::map<uint32_t, std::vector<size_t>> pendingLib;   // thread -> indices of libs awaiting their return
            while (std::getline(f, line))
            {
                if (line.empty()) continue;
                if (line[0] == '#')
                {
                    unsigned b = 0, n = 0;
                    if (std::sscanf(line.c_str(), "# GA2A4BTRACE 1 base=%x state_blob=%u", &b, &n) == 2) { base = b; blobBytes = n; }
                    continue;
                }
                std::istringstream is(line);
                std::string tag;
                is >> tag;
                if (tag == "E")
                {
                    Entry x;
                    std::string sp, a0, a1, a2, a3;
                    int64_t parent;
                    if (!(is >> x.seq >> parent >> x.thread >> x.cycle >> x.name >> sp >> a0 >> a1 >> a2 >> a3)) { error = "bad E line"; return false; }
                    x.parent = parent;
                    const auto h = [](const std::string &s) { return uint32_t(std::strtoull(s.c_str(), nullptr, 16)); };
                    x.sp = h(sp); x.a[0] = h(a0); x.a[1] = h(a1); x.a[2] = h(a2); x.a[3] = h(a3);
                    std::string extra;
                    while (is >> extra)
                    {
                        const size_t eq = extra.find('=');
                        if (eq == std::string::npos) continue;
                        const std::string key = extra.substr(0, eq), value = extra.substr(eq + 1);
                        if (key == "rec") x.rec = unhex(value);
                        else if (key == "tone") x.tone = unhex(value);
                        else if (key == "recs") x.recs = unhex(value);
                        else if (key == "owner") x.owner = int(std::strtol(value.c_str(), nullptr, 10));
                        else if (key == "mask") std::sscanf(value.c_str(), "%x,%x", &x.mask[0], &x.mask[1]);
                        else if (key == "tick") x.tickBefore = uint32_t(std::strtoul(value.c_str(), nullptr, 10));
                        else if (key == "lock") x.lock = uint32_t(std::strtoul(value.c_str(), nullptr, 10));
                        else if (key == "inuse") x.inUse = uint32_t(std::strtoul(value.c_str(), nullptr, 10));
                        else if (key == "attn") x.attention = uint32_t(std::strtoul(value.c_str(), nullptr, 10));
                    }
                    if (x.seq != e.size()) { error = "E lines out of order"; return false; }
                    if (x.parent >= 0) e[size_t(x.parent)].children.push_back(x.seq);
                    e.push_back(std::move(x));
                }
                else if (tag == "X")
                {
                    uint32_t seq, tickAfter;
                    uint64_t cycle;
                    std::string v0;
                    long snapshot;
                    if (!(is >> seq >> cycle >> v0 >> snapshot >> tickAfter) || seq >= e.size()) { error = "bad X line"; return false; }
                    Entry &x = e[seq];
                    x.exitCycle = cycle;
                    x.v0 = uint32_t(std::strtoull(v0.c_str(), nullptr, 16));
                    x.snapshot = snapshot;
                    if (snapshot >= 0) lastSnapshot = snapshot;
                    x.effective = lastSnapshot;
                    x.tickAfter = tickAfter;
                    x.exited = true;
                }
                else if (tag == "L" || tag == "Y")
                {
                    int64_t entry;
                    uint32_t thread;
                    uint64_t cycle;
                    unsigned ordinal;
                    if (!(is >> entry >> thread >> cycle >> ordinal)) { error = "bad L/Y line"; return false; }
                    const auto h = [](const std::string &s) { return uint32_t(std::strtoull(s.c_str(), nullptr, 16)); };
                    if (tag == "L")
                    {
                        Lib l;
                        l.entry = entry; l.thread = thread; l.cycle = cycle; l.ordinal = ordinal;
                        std::string w;
                        for (int k = 0; k < 5 && (is >> w); ++k) l.a[k] = h(w);
                        pendingLib[thread].push_back(libs.size());
                        if (entry >= 0) e[size_t(entry)].libs.push_back(uint32_t(libs.size()));
                        libs.push_back(l);
                    }
                    else
                    {
                        std::string w;
                        is >> w;
                        auto &p = pendingLib[thread];
                        for (size_t i = p.size(); i-- > 0;)
                            if (libs[p[i]].ordinal == ordinal)
                            {
                                libs[p[i]].v0 = h(w);
                                libs[p[i]].hasReturn = true;
                                p.erase(p.begin() + long(i));
                                break;
                            }
                    }
                }
            }
            finish();
            return true;
        }

        // the step that answers for a libsd call: the innermost entry that is a replayed step (a call inside an internal function belongs to the step
        // that function was called from), -1 when it was made outside any step (by the command layer, whose own comparison is the replay tool's)
        // (the allocator that snd_AllocateNoiseVoice calls is one step with it: the host's allocateNoiseVoice calls allocateVoice itself)
        bool stepEntry(const Entry &x) const
        {
            return isStep(x.name) && !(x.name == "alloc" && x.parent >= 0 && e[size_t(x.parent)].name == "allocn");
        }
        int64_t ownerOf(int64_t entry) const
        {
            while (entry >= 0 && !stepEntry(e[size_t(entry)])) entry = e[size_t(entry)].parent;
            return entry;
        }

        void finish()
        {
            for (uint32_t i = 0; i < libs.size(); ++i)
            {
                const int64_t o = ownerOf(libs[i].entry);
                if (o >= 0) e[size_t(o)].ownedLibs.push_back(i);
            }
            for (const Entry &x : e)
            {
                if (x.parent < 0 && (x.name == "tick" || isApi(x.name))) roots.push_back(x.seq);
                if (x.name == "tick" && x.exited) { tickSpans.emplace_back(x.cycle, x.exitCycle); tickRoots.push_back(x.seq); }
            }
        }

        std::vector<std::pair<uint64_t, uint64_t>> tickSpans;   // (entry cycle, exit cycle) of the tick handler runs, in order
        bool tickRunningAt(uint64_t cycle) const
        {
            size_t lo = 0, hi = tickSpans.size();
            while (lo < hi)
            {
                const size_t mid = (lo + hi) / 2;
                if (tickSpans[mid].first <= cycle) lo = mid + 1; else hi = mid;
            }
            return lo > 0 && cycle < tickSpans[lo - 1].second;
        }
        // the tick counter as the real driver had it at `cycle`: the value its latest tick handler run that began at or before `cycle` left
        uint32_t tickAt(uint64_t cycle) const
        {
            size_t lo = 0, hi = tickRoots.size();
            while (lo < hi)
            {
                const size_t mid = (lo + hi) / 2;
                if (e[tickRoots[mid]].cycle <= cycle) lo = mid + 1; else hi = mid;
            }
            return lo == 0 ? 0u : e[tickRoots[lo - 1]].tickAfter;
        }
        std::vector<uint32_t> tickRoots;
        // the trace's libsd calls are those of events.log, in the same order (one observer feeds both): the entry that answers for events.l[k], -1 when none
        int64_t ownerOfLib(size_t k) const { return k < libs.size() ? ownerOf(libs[k].entry) : -1; }

        const uint8_t *blob(long index) const
        {
            if (index < 0 || (uint64_t(index) + 1) * blobBytes > state.size()) return nullptr;
            return state.data() + size_t(index) * blobBytes;
        }
    };

    // The allocator's state in the trace's blob layout (ga2_snd_harness.cpp: a4bBlob), from the host driver.
    inline std::vector<uint8_t> hostBlob(Driver &d, IopArena &arena)
    {
        std::vector<uint8_t> out;
        const auto u32 = [&](uint32_t v) { const auto *p = reinterpret_cast<const uint8_t *>(&v); out.insert(out.end(), p, p + 4); };
        const auto &va = d.voiceAllocator();
        for (uint32_t v = 0; v < 48; ++v)
        {
            const VoiceAttributes a = d.voiceRecord(v);
            u32(a.Status);
            u32(a.StartTick);
            out.push_back(a.Priority);
            out.push_back(uint8_t(a.VolGroup));
            uint8_t next = 0xff;
            if (a.playlist.addr != 0) next = uint8_t((a.playlist.addr - d.voiceAddress(0)) / sizeof(VoiceAttributes));
            out.push_back(next);
            out.push_back(a.OwnerProc.addr != 0 ? 1 : 0);
            out.push_back(d.autoFreeState(v));
            int16_t slot = -1;
            if (a.Owner.addr != 0)
            {
                const uint32_t first = d.handlerAddress(0);
                slot = a.Owner.addr >= first && a.Owner.addr < first + 64u * sizeof(BlockSoundHandler) && (a.Owner.addr - first) % sizeof(BlockSoundHandler) == 0
                           ? int16_t((a.Owner.addr - first) / sizeof(BlockSoundHandler)) : int16_t(-2);
            }
            out.push_back(uint8_t(slot));
            out.push_back(uint8_t(slot >> 8));
            out.push_back(0);
        }
        u32(va.playingListHead.addr == 0 ? 0xffffffffu : (va.playingListHead.addr - d.voiceAddress(0)) / uint32_t(sizeof(VoiceAttributes)));
        for (const uint32_t *arr : {va.awaitingKeyOn, va.awaitingKeyOff, va.keyedOnVoices, va.keyedOffVoices, va.reverbVoices, va.noTouchVoices})
            for (int c = 0; c < 2; ++c) u32(arr[c]);
        for (int c = 0; c < 2; ++c) u32(uint32_t(va.noiseOwnerPriority[size_t(c)]));
        for (int c = 0; c < 2; ++c) u32(uint32_t(va.noiseOwnerVoice[size_t(c)]));
        u32(uint32_t(d.masterTickLockCount()));
        u32(uint32_t(va.voiceAllocatorInUse));
        u32(uint32_t(va.tickAttentionNeeded));
        u32(uint32_t(va.noDirectSound));
        for (const VoiceRange &r : va.voiceRanges) u32(uint32_t(uint16_t(r.min)) | uint32_t(uint16_t(r.max)) << 16);
        (void)arena;
        return out;
    }

    // names of the blob's fields, for the difference report
    inline std::string blobField(size_t offset)
    {
        char b[96];
        if (offset < 48 * 16)
        {
            static const char *const names[16] = {"Status", "Status", "Status", "Status", "StartTick", "StartTick", "StartTick", "StartTick", "Priority", "VolGroup",
                                                  "playlist", "OwnerProc", "autoFree", "owner slot", "owner slot", "pad"};
            std::snprintf(b, sizeof b, "voice %zu %s", offset / 16, names[offset % 16]);
            return b;
        }
        static const char *const globals[] = {"playing list head", "awaitingKeyOn[0]", "awaitingKeyOn[1]", "awaitingKeyOff[0]", "awaitingKeyOff[1]", "keyedOn[0]", "keyedOn[1]",
                                              "keyedOff[0]", "keyedOff[1]", "reverb[0]", "reverb[1]", "noTouch[0]", "noTouch[1]", "noiseOwnerPriority[0]", "noiseOwnerPriority[1]",
                                              "noiseOwnerVoice[0]", "noiseOwnerVoice[1]", "gLockMasterTick", "gVoiceAllocatorInUse", "gTickAttentionNeeded", "gNoDirectSound"};
        const size_t g = (offset - 48 * 16) / 4;
        if (g < sizeof globals / sizeof *globals) return globals[g];
        std::snprintf(b, sizeof b, "voice range of group %zu", g - sizeof globals / sizeof *globals);
        return b;
    }

    struct Counters
    {
        uint64_t stepsRun = 0, stepsBad = 0, resultsCompared = 0, resultsBad = 0, statesCompared = 0, statesBad = 0, libsdCompared = 0, libsdBad = 0;
        uint64_t libsdSuppliedReads = 0, libsdExtra = 0, libsdMissing = 0, procsMatched = 0, procsBad = 0, procsUnexpected = 0, ticksFired = 0, ticksDeferred = 0, ticksCaughtUp = 0, ticksMaxBodies = 0;
        uint64_t tickCounterBad = 0, interleaved = 0;
        std::map<std::string, uint64_t> byName;
        std::map<unsigned, uint64_t> compared, supplied;
    };

    class Replay;

    // The SdApi the driver runs on in the A4b replay: forwards every call to the recording libsd shim, compares the calls a step makes with the ones the
    // real driver made inside that step (the step's expectation queue), and answers reads from the hardware with the real values.
    class ReplaySd final : public SdApi
    {
    public:
        explicit ReplaySd(SdApi &inner) : m_inner(inner) {}
        void setReplay(Replay *r) { m_replay = r; }
        void setTransIntrHandler(int channel, LibSd::TransCallback callback, void *argument) override { m_inner.setTransIntrHandler(channel, std::move(callback), argument); }
        int32_t voiceTrans(int16_t channel, uint16_t mode, void *data, uint32_t address, uint32_t size) override { return m_inner.voiceTrans(channel, mode, data, address, size); }
        int32_t init(int flag) override { return m_inner.init(flag); }
        void setParam(uint32_t entry, uint16_t value) override;
        int32_t setCoreAttr(uint32_t entry, uint16_t value) override;
        uint16_t getParam(uint32_t entry) override;
        void setSwitch(uint32_t entry, uint32_t value) override;
        uint32_t getSwitch(uint32_t entry) override;
        void setAddr(uint32_t entry, uint32_t value) override;
        uint16_t note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine) override;

    private:
        SdApi &m_inner;
        Replay *m_replay = nullptr;
    };

    class Replay
    {
    public:
        Replay(Trace &trace, Driver &driver, IopArena &arena, ReplaySd &sd, std::function<void(const std::string &)> report)
            : m_t(trace), m_d(driver), m_arena(arena), m_sd(sd), m_report(std::move(report))
        {
            m_sd.setReplay(this);
            m_proc = m_d.registerOwnerProc([this](int32_t voice, IopPtr<GenericSoundHandler> owner, int32_t message) { onOwnerProc(voice, owner, message); });
            m_d.engine.updateHandlers = [this] { seam("upd"); };
            m_d.engine.checkVerb = [this] { seam("verb"); };
            m_d.engine.handleLFOs = [this] { seam("lfo"); };
            m_d.engine.checkDuckers = [this] { seam("duck"); };
            // The harness hands a command to the real driver at an arbitrary instruction, so a command can run between the entry of a tick handler and its
            // work (in the game the tick thread, the higher priority, would have run to the end first): what such a command did before a part of the tick
            // is in the state that part saw, so it runs before it.
            m_d.engine.tickPhase = [this](const char *phase)
            {
                if (m_scope.empty()) return;
                const char *marker = !std::strcmp(phase, "body") ? "upd" : !std::strcmp(phase, "stop") ? "stoppend" : "startpend";
                const Entry &tick = *m_scope.back().entry;
                if (tick.name != "tick") return;
                size_t &cursor = m_phaseCursor[&tick][marker];
                size_t seen = 0;
                for (uint32_t ch : tick.children)
                    if (m_t.e[ch].name == marker && seen++ == cursor)
                    {
                        ++cursor;
                        runUntil(m_t.e[ch].cycle - 1);
                        return;
                    }
            };
        }

        Counters c;
        bool inStep() const { return !m_scope.empty(); }

        // runs every root whose entry is at or before `cycle`
        void runUntil(uint64_t cycle)
        {
            while (m_next < m_t.roots.size() && m_t.e[m_t.roots[m_next]].cycle <= cycle) runRoot(m_t.e[m_t.roots[m_next++]]);
        }
        void finish() { runUntil(~0ull); }
        // a tick is running at `cycle` in the real driver (its entry at or before and its exit after): a state read then is mid-tick
        bool tickRunningAt(uint64_t cycle) const { return m_t.tickRunningAt(cycle); }
        // libsd hooks (ReplaySd)
        const Lib *nextExpected() { return m_scope.empty() ? nullptr : m_scope.back().cursor < m_scope.back().entry->ownedLibs.size() ? &m_t.libs[m_scope.back().entry->ownedLibs[m_scope.back().cursor++]] : nullptr; }
        bool stepActive() const { return !m_scope.empty(); }
        void hostCall(unsigned ordinal, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t *answer, uint32_t hostAnswer, bool compareAnswer, bool suppliedRead)
        {
            if (m_scope.empty()) return;
            Scope &s = m_scope.back();
            if (s.cursor >= s.entry->ownedLibs.size())
            {
                ++c.libsdExtra;
                ++c.libsdBad;
                fail(*s.entry, "the host made a libsd call (ordinal %u, %x %x) the real driver did not make inside this step", ordinal, a0, a1);
                return;
            }
            const Lib &l = m_t.libs[s.entry->ownedLibs[s.cursor++]];
            ++c.libsdCompared;
            ++c.compared[ordinal];
            bool same = l.ordinal == ordinal;
            if (same)
            {
                switch (ordinal)
                {
                case 5: case 7: case 9: case 11: same = l.a[0] == a0 && (ordinal == 5 || ordinal == 11 ? (l.a[1] & 0xffffu) == (a1 & 0xffffu) : l.a[1] == a1); break;
                case 6: case 8: same = l.a[0] == a0; break;
                case 13: same = (l.a[0] & 0xffffu) == (a0 & 0xffffu) && (l.a[1] & 0xffffu) == (a1 & 0xffffu) && (l.a[2] & 0xffffu) == (a2 & 0xffffu) && (l.a[3] & 0xffffu) == (a3 & 0xffffu); break;
                default: same = false;
                }
            }
            if (!same)
            {
                ++c.libsdBad;
                fail(*s.entry, "libsd call differs: host ordinal %u (%x %x %x %x), the real driver ordinal %u (%x %x %x %x)", ordinal, a0, a1, a2, a3, l.ordinal, l.a[0], l.a[1], l.a[2], l.a[3]);
            }
            if (suppliedRead)
            {
                ++c.libsdSuppliedReads;
                ++c.supplied[ordinal];
                if (answer) *answer = l.v0;
            }
            else if (compareAnswer && l.hasReturn && (l.v0 & 0xffffu) != (hostAnswer & 0xffffu))
            {
                ++c.libsdBad;
                fail(*s.entry, "libsd ordinal %u: the host's answer is %x, the real driver's %x", ordinal, hostAnswer, l.v0);
            }
        }

        template <class... A>
        void fail(const Entry &e, const char *fmt, A... args)
        {
            char b[300];
            std::snprintf(b, sizeof b, fmt, args...);
            char head[96];
            std::snprintf(head, sizeof head, "A4b %s (trace entry %u, cycle %" PRIu64 "): ", e.name.c_str(), e.seq, e.cycle);
            m_report(std::string(head) + b);
        }

    private:
        struct Scope
        {
            const Entry *entry;
            size_t cursor = 0;
            std::deque<uint32_t> procs;   // the owner callbacks the real driver made inside this step, in order
        };

        Trace &m_t;
        Driver &m_d;
        IopArena &m_arena;
        ReplaySd &m_sd;
        std::function<void(const std::string &)> m_report;
        IopFn m_proc{0};
        size_t m_next = 0;
        std::vector<Scope> m_scope;
        std::map<const Entry *, std::map<std::string, size_t>> m_phaseCursor;
        std::map<const Entry *, std::map<std::string, size_t>> m_markerCursor;   // which marker of a tick comes next
        std::map<uint32_t, uint32_t> m_toneOf;   // the real driver's tone address -> the arena's

        // owner callbacks inside a step: the "ownerproc" entries reachable through internal functions only
        void collectProcs(const Entry &e, std::deque<uint32_t> &out) const
        {
            for (uint32_t ch : e.children)
            {
                const Entry &x = m_t.e[ch];
                if (x.name == "ownerproc") out.push_back(ch);
                else if (!m_t.stepEntry(x)) collectProcs(x, out);
            }
        }

        void runRoot(const Entry &e) { runStep(e); }

        // executes one step: the host's counterpart of the real driver's entry `e`
        void runStep(const Entry &e)
        {
            Scope s;
            s.entry = &e;
            collectProcs(e, s.procs);
            m_scope.push_back(std::move(s));
            ++c.stepsRun;
            ++c.byName[e.name];
            const size_t errorsBefore = m_d.errors().size();
            bool compareState = true;
            try
            {
                if (e.name == "tick")
                {
                    if (m_d.tick() != e.tickBefore)
                    {
                        ++c.tickCounterBad;
                        fail(e, "the host's tick counter is %u, the real driver's %u", m_d.tick(), e.tickBefore);
                    }
                    ++c.ticksFired;
                    if (e.lock != 0 || e.inUse != 0) ++c.ticksDeferred;
                    else if (e.attention > 0) ++c.ticksCaughtUp;
                    m_d.soundTickHandler();
                    if (m_d.tick() != e.tickAfter)
                    {
                        ++c.tickCounterBad;
                        fail(e, "after the tick the host's counter is %u, the real driver's %u", m_d.tick(), e.tickAfter);
                    }
                    c.ticksMaxBodies = std::max<uint64_t>(c.ticksMaxBodies, e.tickAfter - e.tickBefore);
                }
                else if (e.name == "lockmt") m_d.lockMasterTick();
                else if (e.name == "unlockmt") m_d.unlockMasterTick();
                else if (e.name == "lockva")
                {
                    const bool got = m_d.lockVoiceAllocator(e.a[0] != 0);
                    result(e, got ? 1u : 0u);
                }
                else if (e.name == "unlockva") m_d.unlockVoiceAllocator();
                else if (e.name == "alloc") result(e, uint32_t(m_d.allocateVoice(int32_t(e.a[0]), int32_t(e.a[1]))));
                else if (e.name == "allocn") result(e, uint32_t(m_d.allocateNoiseVoice(int32_t(e.a[0]), int32_t(e.a[1]))));
                else if (e.name == "start")
                {
                    supplyRecord(e.a[0], e.rec.data(), e.tone, true);
                    m_d.startVAGVoice(int32_t(e.a[0]), e.a[1] != 0);
                }
                else if (e.name == "keyoffex") m_d.keyOffVoicesEx(VoiceFlags{{e.mask[0], e.mask[1]}}, e.a[1] != 0);
                else if (e.name == "silence") m_d.silenceVoicesEx(VoiceFlags{{e.mask[0], e.mask[1]}}, e.a[1] != 0);
                else if (e.name == "pause" || e.name == "unpause")
                {
                    for (uint32_t v = 0; v < 48 && e.recs.size() >= 48 * 48; ++v) supplyRecord(v, e.recs.data() + v * 48, {}, false);
                    const IopPtr<GenericSoundHandler> owner{e.owner >= 0 ? m_d.handlerAddress(uint32_t(e.owner)) : 0u};
                    if (e.name == "pause") m_d.pauseVoicesOwnedWithOwner(owner);
                    else m_d.unPauseVoicesOwnedWithOwner(owner);
                }
                else
                {
                    fail(e, "no host counterpart for this step");
                    compareState = false;
                }
            }
            catch (const std::exception &x)
            {
                ++c.stepsBad;
                fail(e, "the host threw: %s", x.what());
                compareState = false;
            }
            Scope done = std::move(m_scope.back());
            m_scope.pop_back();
            if (done.cursor < e.ownedLibs.size())
            {
                c.libsdMissing += e.ownedLibs.size() - done.cursor;
                c.libsdBad += e.ownedLibs.size() - done.cursor;
                fail(e, "the real driver made %zu more libsd call(s) in this step than the host", e.ownedLibs.size() - done.cursor);
            }
            if (!done.procs.empty())
            {
                c.procsBad += done.procs.size();
                fail(e, "the real driver called %zu voice owner callback(s) in this step that the host did not", done.procs.size());
            }
            if (m_d.errors().size() != errorsBefore)
                fail(e, "the host reported driver error %d", m_d.lastError());
            // what the command thread did while the tick was in progress (the tick thread waits: the 40 us sleeps, the allocator lock) is part of the state
            // the tick's exit saw: run it before the comparison
            if (e.name == "tick" && e.exited) runUntil(e.exitCycle);
            // A root that the real driver ran while a tick was in progress (the tick thread sleeps 40 us after each key-on and key-off write, and the
            // command thread runs meanwhile) saw the tick half done; the host runs the tick whole first, so the state after such a root is not comparable
            if (compareState && e.parent < 0 && e.name != "tick" && m_t.tickRunningAt(e.cycle)) { ++c.interleaved; compareState = false; }
            if (compareState && e.snapshot != -2 && e.effective >= 0 && e.exited) compareStateAfter(e);
        }

        void result(const Entry &e, uint32_t host)
        {
            ++c.resultsCompared;
            if (host != e.v0)
            {
                ++c.resultsBad;
                fail(e, "the host's result is %d, the real driver's %d", int32_t(host), int32_t(e.v0));
            }
        }

        // the engine's side of a voice record, from the trace (the allocator's side is the host's own: only checked)
        void supplyRecord(uint32_t voice, const uint8_t *rec, const std::vector<uint8_t> &tone, bool check)
        {
            if (voice >= 48) return;
            VoiceAttributes h = m_d.voiceRecord(voice);
            VoiceAttributes o;
            std::memcpy(&o, rec, sizeof o);
            if (check && (h.Status != o.Status || h.Priority != o.Priority || h.VolGroup != o.VolGroup || h.StartTick != o.StartTick))
            {
                ++c.stepsBad;
                fail(m_t.e[m_scope.back().entry->seq], "voice %u at the start: host status %u priority %u group %d tick %u, the real driver's %u %u %d %u", voice, h.Status, h.Priority,
                     int(h.VolGroup), h.StartTick, o.Status, o.Priority, int(o.VolGroup), o.StartTick);
            }
            h.Owner = {0};
            const int slot = ownerSlot(rec);
            if (slot >= 0) h.Owner = {m_d.handlerAddress(uint32_t(slot))};
            h.OwnerProc = o.OwnerProc.addr != 0 ? m_proc : IopFn{0};
            h.StartNote = o.StartNote;
            h.StartFine = o.StartFine;
            h.Volume = o.Volume;
            h.Current_PB = o.Current_PB;
            h.Current_PM = o.Current_PM;
            h.Flags = o.Flags;
            h.OwnerData = o.OwnerData;
            if (o.Tone.addr != 0)
            {
                uint32_t &mapped = m_toneOf[o.Tone.addr];
                if (mapped == 0) mapped = m_arena.allocate(sizeof(Tone));
                if (tone.size() == sizeof(Tone)) std::memcpy(m_arena.bytes(mapped, sizeof(Tone)), tone.data(), sizeof(Tone));
                h.Tone = {mapped};
            }
            else
                h.Tone = {0};
            m_d.setVoiceRecord(voice, h);
        }

        // the owner of a record as a handler slot: the trace has it for a start (owner=N); in a records dump the owner is an address of the real driver
        int ownerSlot(const uint8_t *rec) const
        {
            if (m_scope.empty()) return -1;
            const Entry &e = *m_scope.back().entry;
            if (e.name == "start") return e.owner;
            VoiceAttributes o;
            std::memcpy(&o, rec, sizeof o);
            if (o.Owner.addr == 0) return -1;
            const uint32_t first = m_t.base + 0x1238c;
            if (o.Owner.addr >= first && o.Owner.addr < first + 64u * 284u && (o.Owner.addr - first) % 284u == 0) return int((o.Owner.addr - first) / 284u);
            return -1;
        }

        void compareStateAfter(const Entry &e)
        {
            const uint8_t *oracle = m_t.blob(e.effective);
            if (!oracle) return;
            const std::vector<uint8_t> host = hostBlob(m_d, m_arena);
            ++c.statesCompared;
            if (host.size() != m_t.blobBytes)
            {
                ++c.statesBad;
                fail(e, "state blob sizes differ (%zu, %u)", host.size(), m_t.blobBytes);
                return;
            }
            if (std::memcmp(host.data(), oracle, host.size()) == 0) return;
            ++c.statesBad;
            unsigned shown = 0;
            for (size_t i = 0; i < host.size() && shown < 4; ++i)
                if (host[i] != oracle[i])
                {
                    size_t start = i & ~size_t(3);
                    if (i < 48 * 16) start = i;   // byte fields inside a voice
                    fail(e, "state differs: %s (byte %zu: host %02x, the real driver's %02x)", blobField(i).c_str(), i, host[i], oracle[i]);
                    ++shown;
                    (void)start;
                    if (i < 48 * 16) i = (i / 16 + 1) * 16 - 1; else i = (i & ~size_t(3)) + 3;
                }
        }

        // the marker functions of the tick (snd_UpdateHandlers ...): the engine's; run the calls into the allocator the real driver's one made
        void seam(const char *name)
        {
            if (m_scope.empty()) return;
            const Entry &tick = *m_scope.back().entry;
            size_t &cursor = m_markerCursor[&tick][name];
            // the next marker of this name among the tick's children
            size_t seen = 0;
            for (uint32_t ch : tick.children)
            {
                const Entry &x = m_t.e[ch];
                if (x.name != name) continue;
                if (seen++ != cursor) continue;
                ++cursor;
                runChildren(x);
                return;
            }
            // not in the trace: the real driver did not run this marker (cannot happen for a body the host runs: the counts of the bodies agree)
            ++c.stepsBad;
            fail(tick, "the host ran %s more often than the real driver", name);
        }

        void runChildren(const Entry &marker)
        {
            // the marker is a step of its own for libsd (its own calls are the engine's: not compared), its API children are steps
            Scope s;
            s.entry = &marker;
            m_scope.push_back(std::move(s));
            for (uint32_t ch : marker.children)
            {
                const Entry &x = m_t.e[ch];
                if (Trace::isApi(x.name)) runStep(x);
            }
            m_scope.pop_back();
        }

        void onOwnerProc(int32_t voice, IopPtr<GenericSoundHandler> owner, int32_t message)
        {
            if (m_scope.empty() || m_scope.back().procs.empty())
            {
                ++c.procsUnexpected;
                if (!m_scope.empty()) fail(*m_scope.back().entry, "the host called a voice owner callback (voice %d, message %d) the real driver did not", voice, message);
                return;
            }
            const uint32_t seq = m_scope.back().procs.front();
            m_scope.back().procs.pop_front();
            const Entry &p = m_t.e[seq];
            int slot = -1;
            if (owner.addr != 0) slot = int((owner.addr - m_d.handlerAddress(0)) / sizeof(BlockSoundHandler));
            if (uint32_t(voice) != p.a[0] || slot != p.owner || uint32_t(message) != p.a[2])
            {
                ++c.procsBad;
                fail(*m_scope.back().entry, "owner callback: host (voice %d, owner slot %d, message %d), the real driver (%u, %d, %u)", voice, slot, message, p.a[0], p.owner, p.a[2]);
            }
            else
                ++c.procsMatched;
            runChildren(p);
        }
    };

    inline void ReplaySd::setParam(uint32_t entry, uint16_t value)
    {
        if (m_replay) m_replay->hostCall(5, entry, value, 0, 0, nullptr, 0, false, false);
        m_inner.setParam(entry, value);
    }
    inline int32_t ReplaySd::setCoreAttr(uint32_t entry, uint16_t value)
    {
        if (m_replay) m_replay->hostCall(11, entry, value, 0, 0, nullptr, 0, false, false);
        return m_inner.setCoreAttr(entry, value);
    }
    inline uint16_t ReplaySd::getParam(uint32_t entry)
    {
        uint32_t answer = m_inner.getParam(entry);
        if (m_replay && m_replay->stepActive()) m_replay->hostCall(6, entry, 0, 0, 0, &answer, 0, false, true);
        return uint16_t(answer);
    }
    inline void ReplaySd::setSwitch(uint32_t entry, uint32_t value)
    {
        if (m_replay) m_replay->hostCall(7, entry, value, 0, 0, nullptr, 0, false, false);
        m_inner.setSwitch(entry, value);
    }
    inline uint32_t ReplaySd::getSwitch(uint32_t entry)
    {
        uint32_t answer = m_inner.getSwitch(entry);
        if (m_replay && m_replay->stepActive()) m_replay->hostCall(8, entry, 0, 0, 0, &answer, 0, false, true);
        return answer;
    }
    inline void ReplaySd::setAddr(uint32_t entry, uint32_t value)
    {
        if (m_replay) m_replay->hostCall(9, entry, value, 0, 0, nullptr, 0, false, false);
        m_inner.setAddr(entry, value);
    }
    inline uint16_t ReplaySd::note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine)
    {
        const uint16_t answer = m_inner.note2Pitch(centerNote, centerFine, note, fine);
        if (m_replay) m_replay->hostCall(13, centerNote, centerFine, note, uint16_t(fine), nullptr, answer, true, false);
        return answer;
    }
}

#pragma once
// The A3b part of the replay tool (task A3b, docs/snd/EVENTLOG.md sections 8 and 9): the host's own sound engine against the real driver's, with nothing fed
// from the reference except what the host cannot compute: the answers of libsd reads that came from the hardware (envelopes, switches) and the instants the
// real timer fired.
//
// What the trace and the region log hold. a4b.trace (`ga2_snd_harness --a4b-trace`): every entry into a watched function of the real SCREAM.IRX (the tick
// handler, the master-tick and voice-allocator locks, the allocator and the key-on / key-off paths) with its arguments, its result, the thread and the
// time, and every libsd call with the thread and the time. a3b-regions.bin (`--a3b-regions`): the module's whole .data and .bss after every root entry's exit
// (an entry that no other watched function of its thread is open under: a tick, or a call a command thread made into the allocator) and after every RPC call.
//
// How the host is driven. The stream's calls go through Driver::commandMessage / loaderMessage in order (replay.cpp). The tick is the host's own
// (Driver::soundTickHandler), fired at the instants the real timer fired ("schedule supplied"), where the real driver's tick roots are in the trace:
//   * before a call: every tick that began before the call did;
//   * inside a call: before each of the engine's calls into the voice allocator (the real driver's command thread was preempted by the tick thread
//     between two of them, if at all: the host's engine reports each outermost call through EngineSeams::apiEnter / apiExit, and the replay runs the ticks
//     that began before the matching real call, then compares the call (name, arguments, result) with the real one);
//   * after a call: every tick that began before the call ended.
// Compared: every reply word; for each tick root and for each call of the engine into the allocator, the host's libsd calls (ordinal and arguments; the
// answers of reads are supplied from the trace, the answer of Note2Pitch is compared) against the real driver's in the same window and thread; the whole
// engine state after each tick, after each allocator call and after each RPC call (a3b_state.h) unless the real driver had a tick half done at that time;
// the voice events (key on / off with the registers) by tick; the allocator calls' sequence and results; the tick counter.
#include "a3b_state.h"
#include "a4b_replay.h"

#include <algorithm>
#include <deque>
#include <memory>

namespace a3b
{
    using namespace ga2::snd;
    using namespace ga2::snd::scream;
    using a4b::Entry;
    using a4b::Lib;
    using a4b::Trace;

    // a3b-regions.bin: word deltas of the module's data after each root exit and each call (the harness writes them in the order of its clock)
    class RegionLog
    {
    public:
        uint32_t base = 0;
        bool load(const char *path, std::string &error)
        {
            std::ifstream f(path, std::ios::binary);
            if (!f) { error = std::string("cannot read ") + path; return false; }
            m_file.assign(std::istreambuf_iterator<char>(f), {});
            if (m_file.size() < 24 || std::memcmp(m_file.data(), "GA2A3BRG", 8) != 0) { error = "a3b-regions.bin: bad header"; return false; }
            uint32_t h[4];
            std::memcpy(h, m_file.data() + 8, 16);
            if (h[0] != 1 || h[1] != kRegionStart || h[2] != kRegionEnd) { error = "a3b-regions.bin: other region or version"; return false; }
            base = h[3];
            size_t at = 24;
            while (at + 12 <= m_file.size())
            {
                uint32_t r[3];
                std::memcpy(r, m_file.data() + at, 12);
                m_recs.push_back({r[0], r[1], at + 12, r[2]});
                at += 12 + size_t(r[2]) * 8;
            }
            for (size_t i = 0; i < m_recs.size(); ++i) (m_recs[i].kind == 1 ? m_root : m_call)[m_recs[i].id] = i;
            m_cur.assign(kRegionEnd - kRegionStart, 0);
            return true;
        }
        long recordOfRoot(uint32_t seq) const { const auto it = m_root.find(seq); return it == m_root.end() ? -1 : long(it->second); }
        long recordOfCall(uint32_t index) const { const auto it = m_call.find(index); return it == m_call.end() ? -1 : long(it->second); }
        size_t records() const { return m_recs.size(); }
        // the module's data as of record `n`
        const std::vector<uint8_t> &at(size_t n)
        {
            if (m_applied == 0 || n + 1 < m_applied)
            {
                size_t from = 0;
                for (auto it = m_checkpoints.rbegin(); it != m_checkpoints.rend(); ++it)
                    if (it->first <= n) { m_cur = it->second; from = it->first; break; }
                if (from == 0) std::fill(m_cur.begin(), m_cur.end(), 0);
                m_applied = from;
            }
            while (m_applied <= n && m_applied < m_recs.size())
            {
                const Rec &r = m_recs[m_applied];
                for (uint32_t k = 0; k < r.words; ++k)
                {
                    uint32_t w, v;
                    std::memcpy(&w, m_file.data() + r.offset + 8 * size_t(k), 4);
                    std::memcpy(&v, m_file.data() + r.offset + 8 * size_t(k) + 4, 4);
                    std::memcpy(m_cur.data() + 4 * size_t(w), &v, 4);
                }
                ++m_applied;
                if (m_applied % 512 == 0) m_checkpoints.emplace_back(m_applied, m_cur);
            }
            return m_cur;
        }

    private:
        struct Rec { uint32_t kind, id; size_t offset; uint32_t words; };
        std::vector<uint8_t> m_file, m_cur;
        std::vector<Rec> m_recs;
        std::map<uint32_t, size_t> m_root, m_call;
        size_t m_applied = 0;   // records applied to m_cur (0: nothing)
        std::vector<std::pair<size_t, std::vector<uint8_t>>> m_checkpoints;   // (records applied, state)
    };

    struct Counters
    {
        uint64_t statesMasked = 0, ticksInterleaved = 0, ticksRun = 0, ticksDeferred = 0, ticksCaughtUp = 0, ticksMaxBodies = 0, tickCounterBad = 0;
        uint64_t apiCompared = 0, apiBad = 0, apiResultsCompared = 0, apiResultsBad = 0, apiExtra = 0, apiMissing = 0;
        uint64_t libsdCompared = 0, libsdBad = 0, libsdSupplied = 0, libsdExtra = 0, libsdMissing = 0;
        uint64_t statesCompared = 0, statesBad = 0, statesSkipped = 0, wordsCompared = 0;
        uint64_t stepsThrew = 0;
        std::map<unsigned, uint64_t> libsdByOrdinal, suppliedByOrdinal;
        std::map<std::string, uint64_t> apiByName;
    };

    class Replay3;

    // The SdApi the host runs on in the A3b replay: forwards everything, compares the calls of the engine's libsd ordinals with the real driver's (the next
    // expected call of the current context), answers reads from the hardware with the real driver's value.
    class Sd3 final : public SdApi
    {
    public:
        explicit Sd3(SdApi &inner) : m_inner(inner) {}
        void setReplay(Replay3 *r) { m_replay = r; }
        void setTransIntrHandler(int channel, LibSd::TransCallback callback, void *argument) override { m_inner.setTransIntrHandler(channel, std::move(callback), argument); }
        int32_t voiceTrans(int16_t channel, uint16_t mode, void *data, uint32_t address, uint32_t size) override { return m_inner.voiceTrans(channel, mode, data, address, size); }
        int32_t init(int flag) override;
        void setParam(uint32_t entry, uint16_t value) override;
        int32_t setCoreAttr(uint32_t entry, uint16_t value) override;
        uint16_t getParam(uint32_t entry) override;
        void setSwitch(uint32_t entry, uint32_t value) override;
        uint32_t getSwitch(uint32_t entry) override;
        void setAddr(uint32_t entry, uint32_t value) override;
        uint16_t note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine) override;

    private:
        SdApi &m_inner;
        Replay3 *m_replay = nullptr;
    };

    class Replay3
    {
    public:
        Replay3(Trace &trace, RegionLog &regions, Driver &driver, IopArena &arena, Sd3 &sd, std::function<void(const std::string &)> report)
            : m_t(trace), m_r(regions), m_d(driver), m_arena(arena), m_sd(sd), m_report(std::move(report))
        {
            m_sd.setReplay(this);
            for (const Entry &x : m_t.e)
            {
                if (x.name == "tick") m_tickThread = x.thread;
            }
            for (const Entry &x : m_t.e)
                if (x.parent < 0 && x.name != "tick" && Trace::isApi(x.name) && x.thread != m_tickThread) m_apiRoots.push_back(x.seq);
            // A tick as the real driver's clock has it: its entry (the fire is counted, the playing voices are looked at) and its body in four stages, each beginning
            // at one of the tick's markers (snd_UpdateHandlers, snd_StopPendingVoices, snd_StartPendingVoices, snd_CheckVerb ...). The harness hands a command to the
            // driver at an arbitrary instruction, so a command can run between any two of these (the real driver's own threads would not: DV-112): the host runs the
            // stages apart (Driver::tickEnter / tickBodyStep) and puts the command's calls between them.
            for (size_t i = 0; i < m_t.tickRoots.size(); ++i)
            {
                const Entry &x = m_t.e[m_t.tickRoots[i]];
                m_events.push_back({x.cycle, uint32_t(i), -1});
                for (uint32_t ch : x.children)
                {
                    const std::string &n = m_t.e[ch].name;
                    const int stage = n == "upd" ? 0 : n == "stoppend" ? 1 : n == "startpend" ? 2 : n == "verb" ? 3 : -2;
                    if (stage >= 0) m_events.push_back({m_t.e[ch].cycle, uint32_t(i), stage});
                }
            }
            m_eventLibs.resize(m_events.size());
            // the libsd calls of a tick root (the tick thread's, made under it) belong to the stage they were made in
            std::map<uint32_t, std::pair<size_t, size_t>> eventsOfTick;   // root seq -> [first, last] event index
            for (size_t k = 0; k < m_events.size(); ++k)
            {
                const uint32_t seq = m_t.tickRoots[m_events[k].tick];
                auto it = eventsOfTick.find(seq);
                if (it == eventsOfTick.end()) eventsOfTick[seq] = {k, k};
                else it->second.second = k;
            }
            for (uint32_t i = 0; i < m_t.libs.size(); ++i)
            {
                const Lib &l = m_t.libs[i];
                if (!relevant(l.ordinal)) continue;
                int64_t at = l.entry;
                while (at >= 0 && m_t.e[size_t(at)].parent >= 0) at = m_t.e[size_t(at)].parent;
                if (at < 0 || m_t.e[size_t(at)].name != "tick") continue;
                const auto it = eventsOfTick.find(uint32_t(at));
                if (it == eventsOfTick.end()) continue;
                size_t k = it->second.first;   // the last event of the tick that began at or before the call
                for (size_t j = it->second.first; j <= it->second.second; ++j)
                    if (m_events[j].when <= l.cycle) k = j;
                m_eventLibs[k].push_back(i);
            }
            // The entry's work (the playing voices are looked at) begins at the first of its envelope reads, not at the function's entry: the harness can hand a command to the
            // driver in between (at the first instruction after the entry), and what the command did is then what the scan sees.
            // A scan that read nothing (no voice was left to look at) cannot say when it ran: it is taken to run with the body that follows it, after any command that the harness
            // delivered at the entry (such a command is why there was nothing to read).
            for (size_t k = 0; k < m_events.size(); ++k)
                if (m_events[k].stage < 0 && k + 1 < m_events.size() && m_events[k + 1].tick == m_events[k].tick)
                {
                    if (!m_eventLibs[k].empty())
                    {
                        const uint64_t first = m_t.libs[m_eventLibs[k].front()].cycle;
                        if (first > m_events[k].when && first <= m_events[k + 1].when) m_events[k].when = first;
                    }
                    else
                        m_events[k].when = m_events[k + 1].when;
                }
            m_d.engine.apiEnter = [this](const char *name, uint32_t a0, uint32_t a1) { onApiEnter(name, a0, a1); };
            m_d.engine.apiExit = [this](const char *name, uint32_t result) { onApiExit(name, result); };
            // snd_StopAllSounds sleeps until the tick has taken the last handler off the list: the real timer's next fires are what end it
            m_d.engine.delayThread = [this] { onDelayThread(); };
        }

        Counters c;
        std::vector<BlockRef> blocks;   // the live banks in list order (the caller keeps them)
        std::vector<BlockRef> history;  // every bank that was loaded, in load order (live or not)

        static bool relevant(unsigned ordinal) { return ordinal == 4 || ordinal == 5 || ordinal == 6 || ordinal == 7 || ordinal == 8 || ordinal == 9 || ordinal == 11 || ordinal == 13; }

        // ---- per call ----
        // runs every tick that began at or before the call, and sets up the call's expectations (its libsd calls and its calls into the allocator)
        void beginCall(uint32_t index, uint64_t begin, uint64_t end)
        {
            runTicks(begin, true);
            m_callIndex = index;
            m_callBegin = begin;
            m_callEnd = end;
            m_cmdLibs.clear();
            m_cmdCursor = 0;
            while (m_libCursor < m_t.libs.size() && m_t.libs[m_libCursor].cycle < begin) ++m_libCursor;
            for (size_t k = m_libCursor; k < m_t.libs.size() && m_t.libs[k].cycle <= end; ++k)
                if (m_t.libs[k].thread != m_tickThread && relevant(m_t.libs[k].ordinal)) m_cmdLibs.push_back(uint32_t(k));
            m_cmdApis.clear();
            m_apiCursorNext = 0;
            while (m_apiCursor < m_apiRoots.size() && m_t.e[m_apiRoots[m_apiCursor]].cycle < begin) ++m_apiCursor;
            for (size_t k = m_apiCursor; k < m_apiRoots.size() && m_t.e[m_apiRoots[k]].cycle <= end; ++k) m_cmdApis.push_back(m_apiRoots[k]);
            m_ctx = Ctx::Command;
        }
        // after the host's command returned: what the real driver did that the host did not, the ticks up to the end of the call, the state after the call
        void endCall(bool threw)
        {
            if (!threw)
            {
                if (m_apiCursorNext < m_cmdApis.size())
                {
                    c.apiMissing += m_cmdApis.size() - m_apiCursorNext;
                    c.apiBad += m_cmdApis.size() - m_apiCursorNext;
                    fail(m_t.e[m_cmdApis[m_apiCursorNext]], "the real driver made %zu more call(s) into the voice allocator in this command than the host", m_cmdApis.size() - m_apiCursorNext);
                }
                if (m_cmdCursor < m_cmdLibs.size())
                {
                    c.libsdMissing += m_cmdLibs.size() - m_cmdCursor;
                    c.libsdBad += m_cmdLibs.size() - m_cmdCursor;
                    failCall("the real driver made %zu more libsd call(s) in this command than the host (first: ordinal %u at %" PRIu64 ")", m_cmdLibs.size() - m_cmdCursor,
                             m_t.libs[m_cmdLibs[m_cmdCursor]].ordinal, m_t.libs[m_cmdLibs[m_cmdCursor]].cycle);
                }
            }
            m_ctx = Ctx::None;
            m_apiCursor += m_cmdApis.size();
            runTicks(m_callEnd, true);
            if (!threw)
            {
                const long rec = m_r.recordOfCall(m_callIndex);
                if (rec >= 0 && !m_t.tickRunningAt(m_callEnd)) compareState(uint32_t(rec), nullptr, "after the call");
                else ++c.statesSkipped;
            }
        }
        void finish() { runTicks(~0ull, true); }
        bool inCommand() const { return m_ctx == Ctx::Command; }

        // ---- libsd (Sd3) ----
        void hostLib(unsigned ordinal, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t *answer, uint32_t hostAnswer, bool compareAnswer, bool read)
        {
            if (m_ctx == Ctx::None) return;
            const std::vector<uint32_t> &list = m_ctx == Ctx::Tick ? m_tickList : m_cmdLibs;
            size_t &cursor = m_ctx == Ctx::Tick ? m_tickCursor : m_cmdCursor;
            if (cursor >= list.size())
            {
                ++c.libsdExtra;
                ++c.libsdBad;
                if (c.libsdBad < 40) failCall("the host made a libsd call (ordinal %u, %x %x) the real driver did not make in this %s", ordinal, a0, a1, m_ctx == Ctx::Tick ? "tick" : "command");
                return;
            }
            const Lib &l = m_t.libs[list[cursor++]];
            ++c.libsdCompared;
            ++c.libsdByOrdinal[ordinal];
            bool same = l.ordinal == ordinal;
            if (same)
            {
                switch (ordinal)
                {
                case 4: same = l.a[0] == a0; break;
                case 5: case 11: same = l.a[0] == a0 && (l.a[1] & 0xffffu) == (a1 & 0xffffu); break;
                case 7: case 9: same = l.a[0] == a0 && l.a[1] == a1; break;
                case 6: case 8: same = l.a[0] == a0; break;
                case 13: same = (l.a[0] & 0xffffu) == (a0 & 0xffffu) && (l.a[1] & 0xffffu) == (a1 & 0xffffu) && (l.a[2] & 0xffffu) == (a2 & 0xffffu) && (l.a[3] & 0xffffu) == (a3 & 0xffffu); break;
                default: same = false;
                }
            }
            if (!same)
            {
                ++c.libsdBad;
                if (c.libsdBad < 40)
                    failCall("libsd call differs: host ordinal %u (%x %x %x %x), the real driver's ordinal %u (%x %x %x %x) at cycle %" PRIu64, ordinal, a0, a1, a2, a3, l.ordinal, l.a[0], l.a[1], l.a[2], l.a[3], l.cycle);
            }
            if (read)
            {
                ++c.libsdSupplied;
                ++c.suppliedByOrdinal[ordinal];
                if (answer) *answer = l.v0;
            }
            else if (compareAnswer && l.hasReturn && (l.v0 & 0xffffu) != (hostAnswer & 0xffffu))
            {
                ++c.libsdBad;
                if (c.libsdBad < 40) failCall("libsd ordinal %u: the host's answer is %x, the real driver's %x", ordinal, hostAnswer, l.v0);
            }
        }

        template <class... A>
        void failCall(const char *fmt, A... args)
        {
            char b[360];
            std::snprintf(b, sizeof b, fmt, args...);
            char head[96];
            std::snprintf(head, sizeof head, "A3b %s: ", m_ctx == Ctx::Tick ? "tick" : "call");
            m_report(std::string(head) + b);
        }
        template <class... A>
        void fail(const Entry &e, const char *fmt, A... args)
        {
            char b[360];
            std::snprintf(b, sizeof b, fmt, args...);
            char head[96];
            std::snprintf(head, sizeof head, "A3b %s (trace entry %u, cycle %" PRIu64 "): ", e.name.c_str(), e.seq, e.cycle);
            m_report(std::string(head) + b);
        }

    private:
        enum class Ctx { None, Command, Tick };
        struct TickEvent { uint64_t when; uint32_t tick; int stage; };   // stage -1: the entry; 0..3: the body's stages

        // the engine's calls into the allocator, from the host (outermost only; not while a tick runs)
        void onApiEnter(const char *name, uint32_t a0, uint32_t a1)
        {
            if (m_ctx != Ctx::Command) return;
            if (m_apiCursorNext >= m_cmdApis.size())
            {
                ++c.apiExtra;
                ++c.apiBad;
                failCall("the host made a call into the voice allocator (%s %x %x) the real driver did not make in this command", name, a0, a1);
                m_pendingApi = nullptr;
                return;
            }
            const Entry &r = m_t.e[m_cmdApis[m_apiCursorNext]];
            runTicks(r.cycle, false);   // the real tick thread preempted the command thread before this call
            ++c.apiCompared;
            ++c.apiByName[name];
            bool same = r.name == name;
            if (same)
            {
                if (r.name == "alloc" || r.name == "allocn") same = a0 == r.a[0] && a1 == r.a[1];
                else if (r.name == "start") same = a0 == r.a[0] && (a1 != 0) == (r.a[1] != 0);
                else if (r.name == "lockva") same = (a0 != 0) == (r.a[0] != 0);
                else if (r.name == "keyoffex" || r.name == "silence") same = a0 == r.mask[0] && a1 == r.mask[1];
                else if (r.name == "pause" || r.name == "unpause") same = int(slotOf(a0)) == r.owner;
            }
            if (!same)
            {
                ++c.apiBad;
                fail(r, "the host called %s (%x %x), the real driver %s (%x %x)", name, a0, a1, r.name.c_str(), r.a[0], r.a[1]);
            }
            m_pendingApi = &r;
        }
        void onApiExit(const char *name, uint32_t result)
        {
            if (m_ctx != Ctx::Command || !m_pendingApi) return;
            const Entry &r = *m_pendingApi;
            m_pendingApi = nullptr;
            ++m_apiCursorNext;
            if (r.name != name) return;
            if (name == std::string("alloc") || name == std::string("allocn") || name == std::string("lockva"))
            {
                ++c.apiResultsCompared;
                if (result != r.v0)
                {
                    ++c.apiResultsBad;
                    fail(r, "the host's result is %d, the real driver's %d", int32_t(result), int32_t(r.v0));
                }
            }
            const long rec = m_r.recordOfRoot(r.seq);
            if (rec >= 0 && !m_t.tickRunningAt(r.exitCycle)) compareState(uint32_t(rec), &r, "after the call into the allocator");
            else ++c.statesSkipped;
        }
        void onDelayThread()
        {
            // the real tick that follows takes the last handler off the list: run the next tick (all of its stages)
            if (m_eventCursor >= m_events.size()) throw Unsupported("SCREAM: snd_StopAllSounds waits for a tick the trace does not have");
            do runEvent(m_eventCursor++);
            while (m_bodiesPending && m_eventCursor < m_events.size());
        }

        int slotOf(uint32_t address)
        {
            if (address == 0) return -1;
            const uint32_t first = m_d.handlerAddress(0);
            return address >= first && address < first + 64u * sizeof(BlockSoundHandler) ? int((address - first) / sizeof(BlockSoundHandler)) : -2;
        }

        // every tick event (entry or stage) at or before (`inclusive`) / before `cycle`
        void runTicks(uint64_t cycle, bool inclusive)
        {
            while (m_eventCursor < m_events.size())
            {
                const TickEvent &ev = m_events[m_eventCursor];
                if (inclusive ? ev.when > cycle : ev.when >= cycle) break;
                runEvent(m_eventCursor++);
            }
        }

        void runEvent(size_t index)
        {
            const TickEvent ev = m_events[index];
            const Entry &e = m_t.e[m_t.tickRoots[ev.tick]];
            const bool lastOfTick = index + 1 >= m_events.size() || m_events[index + 1].tick != ev.tick;
            const Ctx saved = m_ctx;
            const std::vector<uint32_t> savedList = m_tickList;
            const size_t savedCursor = m_tickCursor;
            m_ctx = Ctx::Tick;
            m_tickList = m_eventLibs[index];
            m_tickCursor = 0;
            bool threw = false;
            try
            {
                if (ev.stage < 0)
                {
                    if (m_d.tick() != e.tickBefore)
                    {
                        ++c.tickCounterBad;
                        fail(e, "the host's tick counter is %u, the real driver's %u", m_d.tick(), e.tickBefore);
                    }
                    ++c.ticksRun;
                    if (e.lock != 0 || e.inUse != 0) ++c.ticksDeferred;
                    else if (e.attention > 0) ++c.ticksCaughtUp;
                    m_bodiesPending = m_d.tickEnter();
                    const bool realBody = !lastOfTick;
                    if (m_bodiesPending != realBody)
                    {
                        ++c.stepsThrew;
                        fail(e, "the host %s a body for this tick, the real driver %s", m_bodiesPending ? "runs" : "has no", realBody ? "ran one" : "ran none");
                        if (m_bodiesPending) m_d.tickBodies();
                        m_bodiesPending = false;
                    }
                }
                else
                {
                    const bool more = m_d.tickBodyStep();
                    m_bodiesPending = more;
                    if (more == lastOfTick)
                    {
                        ++c.stepsThrew;
                        fail(e, "after stage %d the host %s, the real driver's tick %s", ev.stage, more ? "has more to do" : "is done", lastOfTick ? "ends" : "goes on");
                        if (more) m_d.tickBodies();
                        m_bodiesPending = false;
                    }
                }
                if (lastOfTick)
                {
                    if (m_d.tick() != e.tickAfter)
                    {
                        ++c.tickCounterBad;
                        fail(e, "after the tick the host's counter is %u, the real driver's %u", m_d.tick(), e.tickAfter);
                    }
                    c.ticksMaxBodies = std::max<uint64_t>(c.ticksMaxBodies, e.tickAfter - e.tickBefore);
                }
            }
            catch (const std::exception &x)
            {
                threw = true;
                m_bodiesPending = false;
                ++c.stepsThrew;
                fail(e, "the host threw: %s", x.what());
            }
            if (!threw && m_tickCursor < m_tickList.size())
            {
                c.libsdMissing += m_tickList.size() - m_tickCursor;
                c.libsdBad += m_tickList.size() - m_tickCursor;
                fail(e, "the real driver made %zu more libsd call(s) in this part of the tick than the host", m_tickList.size() - m_tickCursor);
            }
            const long rec = m_r.recordOfRoot(e.seq);
            if (!threw && lastOfTick && rec >= 0)
            {
                // a call of the command thread that the real driver ran while this tick was in progress left its mark on the state the tick's exit has; the host
                // puts such a call between the tick's stages, but not between the steps of one: those ticks' states are not comparable (the next tick's is)
                const auto first = std::upper_bound(m_apiRoots.begin(), m_apiRoots.end(), e.cycle, [this](uint64_t t, uint32_t seq) { return t < m_t.e[seq].cycle; });
                if (first != m_apiRoots.end() && m_t.e[*first].cycle < e.exitCycle) ++c.statesSkipped, ++c.ticksInterleaved;
                else compareState(uint32_t(rec), &e, "after the tick");
            }
            m_tickList = savedList;
            m_tickCursor = savedCursor;
            m_ctx = saved;
        }

        // the engine's whole state against the real driver's after record `rec`
        void compareState(uint32_t rec, const Entry *e, const char *when)
        {
            const std::vector<uint8_t> &region = m_r.at(rec);
            const RealMem real(region, m_r.base);
            Layout rl = realLayout(m_r.base, blocks, history);
            Canon realCanon, hostCanon;
            const Driver::EngineGlobals eg = m_d.engineGlobals();
            Layout hl = hostLayout(m_d, blocks, history, eg);
            HostMem host(m_arena);
            if (const uint64_t stale = staleHandlerBlocks(real, rl))   // by the real driver's view only: a host handler whose block is wrong where the real one's is set is a difference
            {
                rl.maskHandlerBlock = hl.maskHandlerBlock = stale;
                ++c.statesMasked;
            }
            build(real, rl, realGlobals(real), realCanon);
            build(host, hl, hostGlobals(eg), hostCanon);
            ++c.statesCompared;
            c.wordsCompared += realCanon.size();
            bool same = realCanon.size() == hostCanon.size();
            for (size_t i = 0; same && i < realCanon.size(); ++i) same = realCanon[i].label == hostCanon[i].label && realCanon[i].value == hostCanon[i].value;
            if (same) return;
            ++c.statesBad;
            if (c.statesBad > 60) return;
            for (const std::string &line : diff(realCanon, hostCanon, c.statesBad <= 3 ? 24 : 6))
            {
                if (e) fail(*e, "state %s: %s", when, line.c_str());
                else failCall("state %s: %s", when, line.c_str());
            }
        }

        Trace &m_t;
        RegionLog &m_r;
        Driver &m_d;
        IopArena &m_arena;
        Sd3 &m_sd;
        std::function<void(const std::string &)> m_report;
        uint32_t m_tickThread = 0;
        std::vector<uint32_t> m_apiRoots;
        std::vector<std::vector<uint32_t>> m_eventLibs;   // by event: the real driver's libsd calls made in it
        std::vector<TickEvent> m_events;   // the entries and bodies of the real ticks, in order
        size_t m_eventCursor = 0;
        bool m_bodiesPending = false;      // the host's tickEnter said the body has to run
        size_t m_libCursor = 0, m_apiCursor = 0;
        Ctx m_ctx = Ctx::None;
        std::vector<uint32_t> m_cmdLibs, m_tickList, m_cmdApis;
        size_t m_cmdCursor = 0, m_tickCursor = 0, m_apiCursorNext = 0;
        const Entry *m_pendingApi = nullptr;
        uint32_t m_callIndex = 0;
        uint64_t m_callBegin = 0, m_callEnd = 0;
    };

    inline int32_t Sd3::init(int flag)
    {
        if (m_replay) m_replay->hostLib(4, uint32_t(flag), 0, 0, 0, nullptr, 0, false, false);
        return m_inner.init(flag);
    }
    inline void Sd3::setParam(uint32_t entry, uint16_t value)
    {
        if (m_replay) m_replay->hostLib(5, entry, value, 0, 0, nullptr, 0, false, false);
        m_inner.setParam(entry, value);
    }
    inline int32_t Sd3::setCoreAttr(uint32_t entry, uint16_t value)
    {
        if (m_replay) m_replay->hostLib(11, entry, value, 0, 0, nullptr, 0, false, false);
        return m_inner.setCoreAttr(entry, value);
    }
    inline uint16_t Sd3::getParam(uint32_t entry)
    {
        uint32_t answer = m_inner.getParam(entry);
        if (m_replay) m_replay->hostLib(6, entry, 0, 0, 0, &answer, 0, false, true);
        return uint16_t(answer);
    }
    inline void Sd3::setSwitch(uint32_t entry, uint32_t value)
    {
        if (m_replay) m_replay->hostLib(7, entry, value, 0, 0, nullptr, 0, false, false);
        m_inner.setSwitch(entry, value);
    }
    inline uint32_t Sd3::getSwitch(uint32_t entry)
    {
        uint32_t answer = m_inner.getSwitch(entry);
        if (m_replay) m_replay->hostLib(8, entry, 0, 0, 0, &answer, 0, false, true);
        return answer;
    }
    inline void Sd3::setAddr(uint32_t entry, uint32_t value)
    {
        if (m_replay) m_replay->hostLib(9, entry, value, 0, 0, nullptr, 0, false, false);
        m_inner.setAddr(entry, value);
    }
    inline uint16_t Sd3::note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine)
    {
        const uint16_t answer = m_inner.note2Pitch(centerNote, centerFine, note, fine);
        if (m_replay) m_replay->hostLib(13, centerNote, centerFine, note, uint16_t(fine), nullptr, answer, true, false);
        return answer;
    }
}

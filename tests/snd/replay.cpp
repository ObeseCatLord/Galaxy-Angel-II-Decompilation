// Replay of a recorded SCREAM RPC stream through the host driver, compared with the real SCREAM.IRX (tasks A2, A3a).
//
//   ga2d_snd_replay --stream <x.sndrpc> --events <events.log> [--libsd-data <libsd-data.bin>] [--banks <banks.bin>] [--state <state.bin>]
//                   [--a4b <a4b.trace> --a4b-state <a4b-state.bin> [--a3b <a3b-regions.bin>]] [--out <dir>] [--verbose] [--fail-alloc]
//
// The stream is what a game run sent to the sound driver (docs/snd/EVENTLOG.md section 1); the other files are what the reference harness
// (ga2_snd_harness --bank-log --state-log) wrote when it replayed the same stream through the real driver in the IOP emulator. This tool runs the
// stream through the host Driver (Driver::commandMessage / loaderMessage over the arena and the libsd shim; no IOP emulation) and compares, call by call:
//
//   replies     every word of the reply buffer the EE reads (n * 4 + 8 bytes: both marks and the slots between), against the harness's R line; the
//               loader's reply (a bank pointer) as zero / non-zero (the pointer itself is the arena's);
//   libsd       the calls the commands make that the driver translates here (Init, SetParam, SetCoreAttr of INIT and SETMASTERVOL) against the L lines
//               inside the call's time window, ordinal and arguments; the loader's SetTransIntrHandler / VoiceTrans sequence and the sound-RAM DMA blocks as a whole;
//   state       before each call, the state the commands own (master volumes, playback mode, pan table, hard-lock masks) against the snapshot of state.bin, and the voice and
//               handler tables INIT and HARDLOCKVOICES build (see below); after each sound-memory event the blocks, the sound-RAM allocator and the driver's error lines
//               against banks.bin.
//
// What the host cannot compute yet (the sound engine: handlers, grains, voice allocation, the tick: tasks A3b and A4b) is fed from the reference and said so:
//   * before each call the voice table (status, owner, volumes, group), the handlers' OwnerID, flags and group and the groups' duck multipliers are set
//     from the reference's snapshot ("oracle-fed state"); where nothing plays and the previous call reached no seam, the host's tables as its own code left them
//     (INIT, HARDLOCKVOICES) are compared with the snapshot first. Commands whose reply or effect reads them (SOUNDISSTILLPLAYING, SETSOUNDPARAMS, GETVOICEALLOC, the
//     voice loop of SETMASTERVOL, STOPSOUND ...) are computed by the host from that state; they count as "fed" while any sound plays in the reference
//     and as "own" while none does;
//   * where a command reaches the engine (the rest of PLAYSOUND, the bodies of stop / pause / continue / set-params), the seam is a recording stub that
//     does nothing, except PLAYSOUND's: it returns the reference's handle ("oracle-supplied" - the one reply word this tool does not compute).
// The summary lists the count of each kind per command, so a number of "equal replies" is never read as more than it is.
//
// With --a4b (task A4b) the voices stop being fed: the voice allocator and the sound tick are the host's own (tests/snd/a4b_replay.h): the host runs the
// real driver's calls into the allocator and its tick, compares the libsd calls of each and the allocator's state after it, and the voice table the
// commands read is the host's. What stays fed is the engine's (task A3b): the handler table and the duck multipliers, and the volumes of the voices
// (the engine writes them); the calls the engine makes into the allocator are supplied from the trace (as arguments, never as results).
//
// With --a3b (task A3b, a3b_replay.h; needs --a4b and --a4b-state) nothing is fed or supplied any more: the host's whole sound engine (handlers, grains,
// effects, LFOs, duckers, the volume maker, the tick) runs on its own; the tick fires where the real timer fired, the engine's calls into the allocator are
// compared with the real driver's (name, arguments, result) and the engine's state is compared after each of them, after each tick and after each call.
//
// Output (--out): events.log (R and L lines in the format of the harness, cycles = the call's begin; the hashes are of the host's reply bytes), banks.bin
// (the host's blocks and allocator after each sound-memory event, host pointers) and summary.txt. Exit 0: no difference. 1: a difference. 2: bad input.
#include "a3b_replay.h"
#include "a4b_replay.h"
#include "oracle_io.h"
#include "sd_fixture.h"

#include "ga2/snd/scream_driver.h"

#include <algorithm>
#include <array>
#include <deque>
#include <filesystem>
#include <iostream>
#include <memory>
#include <set>

using namespace ga2::snd;
using namespace ga2::snd::scream;
using namespace sdfixture;
using namespace oracle;

namespace
{
    struct Stats
    {
        // per command id (loader fno 59 is counted under 1000 + fno)
        struct Cmd
        {
            uint64_t calls = 0, repliesOwn = 0, repliesDriven = 0, repliesFed = 0, repliesSupplied = 0, repliesBad = 0, libsdCompared = 0, libsdDeferred = 0, libsdBad = 0;
        };
        std::map<int32_t, Cmd> cmd;
        uint64_t stateCompared = 0, stateBad = 0, tablesCompared = 0, tablesBad = 0, errorEvents = 0, errorBad = 0, allocStates = 0, nodesCompared = 0, nodesBad = 0;
        uint64_t blockCompares = 0, wordsIdentical = 0, wordsRebased = 0, wordsBad = 0, spuBytes = 0, spuBad = 0;
        uint64_t voiceStatusCompared = 0, voiceStatusBad = 0, voiceStatusSkippedMidTick = 0;
        uint64_t libsdTrans = 0, libsdTransBad = 0, dmaCompared = 0, dmaBad = 0, dmaPadding = 0, hostThrew = 0, recordedVsOracle = 0, recordedVsOracleBad = 0;
        std::map<std::string, uint64_t> seam;   // seam stub calls by name
    };

    int g_differences = 0;
    bool g_verbose = false;
    void difference(uint32_t call, const char *what)
    {
        ++g_differences;
        if (g_differences <= 200) std::printf("DIFF call %u: %s\n", call, what);
    }

    // The commands in a call: (command id, byte offset of its argument words in `send`); a direct call is one command at offset 0.
    std::vector<std::pair<int32_t, uint32_t>> commandsOf(uint32_t fno, const std::vector<uint8_t> &send)
    {
        std::vector<std::pair<int32_t, uint32_t>> out;
        if (fno != 50) { out.emplace_back(int32_t(fno), 0u); return out; }
        if (send.size() < 4) return out;
        int32_t n;
        std::memcpy(&n, send.data(), 4);
        uint32_t at = 4;
        for (int32_t i = 0; i < n && at + 4 <= send.size(); ++i)
        {
            uint16_t cmd, size;
            std::memcpy(&cmd, &send[at], 2);
            std::memcpy(&size, &send[at + 2], 2);
            at += 4;
            out.emplace_back(int16_t(cmd), at);
            int32_t sz = int16_t(size);
            if (size & 3u) sz = sz + 4 - (sz - (sz / 4) * 4);
            at += uint32_t(sz);
        }
        return out;
    }

    uint32_t word(const std::vector<uint8_t> &b, size_t at)
    {
        uint32_t v = 0;
        if (at + 4 <= b.size()) std::memcpy(&v, &b[at], 4);
        return v;
    }
    void putWord(std::vector<uint8_t> &b, size_t at, uint32_t v)
    {
        if (at + 4 <= b.size()) std::memcpy(&b[at], &v, 4);
    }
}

int main(int argc, char **argv)
{
    const char *streamPath = nullptr, *eventsPath = nullptr, *dataPath = nullptr, *banksPath = nullptr, *statePath = nullptr, *outDir = nullptr;
    const char *a4bPath = nullptr, *a4bStatePath = nullptr, *a3bPath = nullptr;
    bool failAlloc = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        const auto next = [&]() -> const char * { return i + 1 < argc ? argv[++i] : nullptr; };
        if (a == "--stream") streamPath = next();
        else if (a == "--events") eventsPath = next();
        else if (a == "--libsd-data") dataPath = next();
        else if (a == "--banks") banksPath = next();
        else if (a == "--state") statePath = next();
        else if (a == "--out") outDir = next();
        else if (a == "--a4b") a4bPath = next();
        else if (a == "--a4b-state") a4bStatePath = next();
        else if (a == "--a3b") a3bPath = next();
        else if (a == "--verbose") g_verbose = true;
        else if (a == "--fail-alloc") failAlloc = true;
        else { streamPath = nullptr; break; }
    }
    if (!streamPath || !eventsPath || (a4bPath != nullptr) != (a4bStatePath != nullptr) || (a4bPath && !statePath) || (a3bPath && !a4bPath))
    {
        std::fprintf(stderr, "usage: ga2d_snd_replay --stream <x.sndrpc> --events <events.log> [--libsd-data F] [--banks banks.bin] [--state state.bin] [--a4b a4b.trace --a4b-state a4b-state.bin [--a3b a3b-regions.bin]] [--out DIR] [--verbose] [--fail-alloc]\n");
        return 2;
    }
    std::vector<StreamCall> calls;
    EventsLog events;
    std::vector<BankEvent> bankEvents;
    StateLog stateLog;
    std::vector<uint8_t> libsdData;
    std::string error;
    if (!readStream(streamPath, calls, error)) { std::fprintf(stderr, "replay: %s\n", error.c_str()); return 2; }
    if (!readEvents(eventsPath, events)) { std::fprintf(stderr, "replay: cannot read %s\n", eventsPath); return 2; }
    if (events.r.size() != calls.size())
    {
        std::fprintf(stderr, "replay: the stream has %zu calls, the event log %zu R lines\n", calls.size(), events.r.size());
        return 2;
    }
    if (banksPath)
    {
        std::vector<uint8_t> raw;
        if (!readAll(banksPath, raw) || !parseBanks(raw, bankEvents, error)) { std::fprintf(stderr, "replay: %s\n", error.empty() ? "cannot read banks.bin" : error.c_str()); return 2; }
    }
    if (statePath)
    {
        std::vector<uint8_t> raw;
        if (!readAll(statePath, raw) || !parseState(raw, stateLog, error)) { std::fprintf(stderr, "replay: %s\n", error.empty() ? "cannot read state.bin" : error.c_str()); return 2; }
    }
    if (dataPath && !readAll(dataPath, libsdData)) { std::fprintf(stderr, "replay: cannot read %s\n", dataPath); return 2; }

    // the reference's libsd calls of the loader (SetTransIntrHandler 26, VoiceTrans 17), in order, for the piece sizes and the whole-run comparison
    struct OracleCall { char kind; uint32_t channel, callbackOrMode, spuAddress, size; uint64_t dataOffset, dataLength; };
    std::vector<OracleCall> oracleLoaderCalls;
    for (const LLine &l : events.l)
    {
        if (l.ordinal == 26) oracleLoaderCalls.push_back({'H', l.a[0], l.a[1], 0, 0, 0, 0});
        else if (l.ordinal == 17) oracleLoaderCalls.push_back({'T', l.a[0], l.a[1], l.a[3], l.a[4], l.dataOffset, l.dataLength});
    }
    std::map<uint32_t, std::vector<BankEvent *>> bankEventsAt;
    for (BankEvent &e : bankEvents) bankEventsAt[e.callIndex].push_back(&e);

    a4b::Trace trace;
    const bool a4bActive = a4bPath != nullptr;
    if (a4bActive && !trace.load(a4bPath, a4bStatePath, error)) { std::fprintf(stderr, "replay: %s\n", error.c_str()); return 2; }
    if (a4bActive && trace.libs.size() != events.l.size())
    {
        std::fprintf(stderr, "replay: the A4b trace has %zu libsd calls, the event log %zu\n", trace.libs.size(), events.l.size());
        return 2;
    }
    const bool a3bActive = a3bPath != nullptr;
    a3b::RegionLog regionLog;
    if (a3bActive && !regionLog.load(a3bPath, error)) { std::fprintf(stderr, "replay: %s\n", error.c_str()); return 2; }
    IopArena arena;
    FakeEe ee;
    SdWorld sd;
    a4b::ReplaySd replaySd(sd.api);
    a3b::Sd3 sd3(sd.api);
    Driver::Options options;
    options.failHighAllocations = failAlloc;
    options.hostEngine = a3bActive;   // A3a / A4b comparisons: the engine's parts are the seams below; --a3b: the host's own engine
    Driver driver(arena, ee, a3bActive ? static_cast<SdApi &>(sd3) : a4bActive ? static_cast<SdApi &>(replaySd) : static_cast<SdApi &>(sd.api), options);
    Stats st;
    uint32_t currentCall = 0;
    std::unique_ptr<a4b::Replay> a4bReplay;
    std::unique_ptr<a3b::Replay3> a3bReplay;
    // the voice events (EVENTLOG.md section 3's V lines) the host's register writes make, with the driver's tick counter at the time
    struct HostVoiceEvent
    {
        uint32_t tick, core, voice;
        bool on;
        uint16_t pitch, voll, volr, adsr1, adsr2;
        uint32_t ssa, lsa;
    };
    std::vector<HostVoiceEvent> hostVoiceEvents;
    if (a4bActive)
    {
        struct Regs { uint16_t voll = 0, volr = 0, pitch = 0, adsr1 = 0, adsr2 = 0, ssah = 0, ssal = 0, lsah = 0, lsal = 0; };
        auto regs = std::make_shared<std::array<std::array<Regs, 24>, 2>>();
        sd.bus.onWrite = [&driver, regs, &hostVoiceEvents](uint32_t offset, uint16_t value)
        {
            if (offset >= 0x800u) return;
            const uint32_t core = (offset >> 10) & 1u, reg = offset & 0x3ffu;
            auto &vs = (*regs)[core];
            if (reg < 0x180u)
            {
                const uint32_t n = reg / 0x10u, f = reg % 0x10u;
                if (n >= 24u) return;
                Regs &v = vs[n];
                switch (f)
                {
                case 0x0: v.voll = value; break;
                case 0x2: v.volr = value; break;
                case 0x4: v.pitch = value; break;
                case 0x6: v.adsr1 = value; break;
                case 0x8: v.adsr2 = value; break;
                default: break;
                }
                return;
            }
            if (reg >= 0x1c0u && reg < 0x1c0u + 24u * 12u)
            {
                const uint32_t n = (reg - 0x1c0u) / 12u, f = (reg - 0x1c0u) % 12u;
                Regs &v = vs[n];
                if (f == 0) v.ssah = value; else if (f == 2) v.ssal = value; else if (f == 4) v.lsah = value; else if (f == 6) v.lsal = value;
                return;
            }
            if (reg == 0x1a0u || reg == 0x1a2u || reg == 0x1a4u || reg == 0x1a6u)
            {
                const bool on = reg == 0x1a0u || reg == 0x1a2u;
                const uint32_t base = (reg == 0x1a0u || reg == 0x1a4u) ? 0u : 16u;
                for (uint32_t bit = 0; bit < 16u; ++bit)
                {
                    if (!(value & (1u << bit)) || base + bit >= 24u) continue;
                    const Regs &v = vs[base + bit];
                    hostVoiceEvents.push_back({driver.tick(), core, base + bit, on, v.pitch, v.voll, v.volr, v.adsr1, v.adsr2,
                                               (uint32_t(v.ssah) << 16) | v.ssal, (uint32_t(v.lsah) << 16) | v.lsal});
                }
            }
        };
    }
    if (a4bActive && !a3bActive) a4bReplay = std::make_unique<a4b::Replay>(trace, driver, arena, replaySd, [&](const std::string &text) { difference(currentCall, text.c_str()); });
    if (a3bActive) a3bReplay = std::make_unique<a3b::Replay3>(trace, regionLog, driver, arena, sd3, [&](const std::string &text) { difference(currentCall, text.c_str()); });

    // ---- the engine seams: recording stubs, PLAYSOUND's returns the reference's handle ---------------------------------------------------------------------
    std::deque<uint32_t> suppliedHandles;   // the reference's handle for each PLAYSOUND of the current call that reaches the engine
    bool seamTouched = false;               // a seam was reached during the current call
    bool suppliedUsed = false;              // a PLAYSOUND handle of the reference was returned during the current call
    uint64_t currentEnd = 0;
    // (with --a4b the engine's calls into the allocator that this command made in the real driver run now, so that a later command of the same batch sees them)
    const auto seam = [&](const char *name) { seamTouched = true; ++st.seam[name]; if (!a4bReplay) return;
        // the command holds the tick lock while it is in the engine; the real driver's calls that ran meanwhile ran under that lock, which the trace's own lock steps stand for
        const int held = driver.masterTickLockCount();
        for (int i = 0; i < held; ++i) driver.unlockMasterTick();
        a4bReplay->runUntil(currentEnd);
        for (int i = 0; i < held; ++i) driver.lockMasterTick();
    };
    if (!a3bActive)
    {
    driver.engine.startBlockSound = [&](const Driver::BlockSoundRequest &) -> uint32_t
    {
        seam("startBlockSound (PLAYSOUND: handle supplied by the reference)");
        if (suppliedHandles.empty()) throw std::runtime_error("PLAYSOUND reached the engine without a reference handle");
        const uint32_t h = suppliedHandles.front();
        suppliedHandles.pop_front();
        suppliedUsed = true;
        return h;
    };
    driver.engine.stopHandlerPtr = [&](IopPtr<GenericSoundHandler>, int32_t, int32_t) { seam("stopHandlerPtr"); };
    driver.engine.pauseHandlerPtr = [&](IopPtr<GenericSoundHandler>, int32_t) { seam("pauseHandlerPtr"); };
    driver.engine.continueHandlerPtr = [&](IopPtr<GenericSoundHandler>, int32_t) { seam("continueHandlerPtr"); };
    driver.engine.stopAllSounds = [&]() { seam("stopAllSounds"); };
    driver.engine.stopAllSoundsInGroup = [&](uint32_t) { seam("stopAllSoundsInGroup"); };
    driver.engine.setSoundParams = [&](IopPtr<GenericSoundHandler>, uint32_t, int32_t, int32_t, int16_t, int16_t) { seam("setSoundParams"); };
    driver.stopAllHandlersForSound = [&](IopPtr<SFX>, int32_t) { seam("stopAllHandlersForSound (bank unload)"); };
    }

    // ---- output files -----------------------------------------------------------------------------------------------------------------------------------------
    std::FILE *outEvents = nullptr, *outBanks = nullptr;
    if (outDir)
    {
        std::filesystem::create_directories(outDir);
        outEvents = std::fopen((std::filesystem::path(outDir) / "events.log").c_str(), "wb");
        outBanks = std::fopen((std::filesystem::path(outDir) / "banks.bin").c_str(), "wb");
        if (!outEvents || !outBanks) { std::fprintf(stderr, "replay: cannot create the output files\n"); return 2; }
        std::fputs("# GA2SNDLOG 1 host replay (R: cycle = the call's begin, end = begin; L: the libsd calls of the commands the host translates)\n", outEvents);
        std::fwrite("GA2SNDBK", 1, 8, outBanks);
        const uint32_t header[2] = {3u, 0u};
        std::fwrite(header, 4, 2, outBanks);
    }

    std::map<uint32_t, uint32_t> hostOfRecorded;   // the bank pointer the game's run saw -> the host's
    std::map<uint32_t, uint32_t> hostOfOracle;     // the bank pointer of the harness's replay -> the host's
    std::map<uint32_t, uint32_t> handleOfRecorded; // the handle the game run's PLAYSOUND returned -> the harness's (they are equal in the recordings; a hand-made stream may guess)
    std::map<uint32_t, uint32_t> oracleSize;       // oracle bank pointer -> block size
    std::set<uint32_t> seenFlags;
    size_t oracleCursor = 0, stateCursor = 0;
    uint32_t loads = 0, unloads = 0, marks = 0, resolves = 0, maxPieces = 0;
    uint64_t lCursor = 0;   // index into events.l for the call windows (L lines are in time order)
    const Snapshot *snap = nullptr;
    size_t sdLogBefore = 0;
    bool prevClean = true;        // the previous call left the host's engine tables as its own code computed them (see compareEngineTables)
    bool prevPlayingFree = true;  // nothing played in the previous call's snapshot

    const auto stateAt = [&](uint32_t i) -> const Snapshot *
    {
        while (stateCursor < stateLog.records.size() && stateLog.records[stateCursor].first <= i) ++stateCursor;
        return stateCursor == 0 ? nullptr : &stateLog.records[stateCursor - 1].second;
    };

    // The A3a-owned scalars against the reference's snapshot: master volumes, playback mode, pan table, hard-lock masks.
    const auto compareOwnedState = [&](uint32_t where, const Snapshot &s, const char *when)
    {
        ++st.stateCompared;
        bool bad = false;
        char b[200];
        for (uint32_t g = 0; g < 32; ++g)
            if (uint32_t(driver.masterVolume(g)) != s.masterVol[g])
            {
                std::snprintf(b, sizeof b, "%s: master volume of group %u is %d, the real driver's %u", when, g, driver.masterVolume(g), s.masterVol[g]);
                difference(where, b);
                bad = true;
            }
        if (driver.playbackMode() != s.playbackMode) { std::snprintf(b, sizeof b, "%s: playback mode %u, the real driver's %u", when, driver.playbackMode(), s.playbackMode); difference(where, b); bad = true; }
        if (uint32_t(driver.panTableId()) != s.panTable) { std::snprintf(b, sizeof b, "%s: pan table %d, the real driver's %u", when, driver.panTableId(), s.panTable); difference(where, b); bad = true; }
        for (uint32_t c = 0; c < 2; ++c)
        {
            if (driver.noTouchVoices(c) != s.noTouch[c]) { std::snprintf(b, sizeof b, "%s: hard-lock mask of core %u is %x, the real driver's %x", when, c, driver.noTouchVoices(c), s.noTouch[c]); difference(where, b); bad = true; }
        }
        if (bad) ++st.stateBad;
    };

    // Whether the reference's snapshot has anything playing: a voice outside the hard-locked set with a status, or an activated handler.
    const auto engineActive = [](const Snapshot &s)
    {
        for (uint32_t i = 0; i < 48; ++i)
            if ((s.noTouch[i / 24] >> (i % 24) & 1u) == 0 && s.voice[i].status != 0) return true;
        for (uint32_t i = 0; i < 64; ++i)
            if ((s.handler[i].ownerId & 0x80000000u) != 0) return true;
        return false;
    };

    // The host's voice statuses and owners and handler OwnerIDs, as INIT and HARDLOCKVOICES left them, against the reference's snapshot. Only meaningful when
    // nothing has been fed since: the previous call reached no seam and nothing played before or plays now (then the tick changed nothing in these tables).
    const auto compareEngineTables = [&](uint32_t where, const Snapshot &s)
    {
        ++st.tablesCompared;
        bool bad = false;
        char b[200];
        for (uint32_t i = 0; i < 48; ++i)
        {
            const VoiceAttributes v = arena.load<VoiceAttributes>(driver.voiceAddress(i));
            const int32_t owner = v.Owner.addr == 0 ? -1 : int32_t((v.Owner.addr - driver.handlerAddress(0)) / sizeof(BlockSoundHandler));
            if (v.Status != s.voice[i].status || (s.voice[i].ownerSlot != -2 && owner != s.voice[i].ownerSlot))
            {
                std::snprintf(b, sizeof b, "voice %u: host status %u owner %d, the real driver's %u owner %d", i, v.Status, owner, s.voice[i].status, s.voice[i].ownerSlot);
                difference(where, b);
                bad = true;
            }
        }
        for (uint32_t i = 0; i < 64; ++i)
        {
            const uint32_t id = arena.load<GenericSoundHandler>(driver.handlerAddress(i)).OwnerID;
            if (id != s.handler[i].ownerId)
            {
                std::snprintf(b, sizeof b, "handler %u: host OwnerID %08x, the real driver's %08x", i, id, s.handler[i].ownerId);
                difference(where, b);
                bad = true;
            }
        }
        if (bad) ++st.tablesBad;
    };

    // The reference's sound-engine state into the host's tables (see the file comment).
    const auto feed = [&](const Snapshot &s) -> bool
    {
        bool playing = false;
        for (uint32_t i = 0; i < 48; ++i)
        {
            const uint32_t at = driver.voiceAddress(i);
            VoiceAttributes v = arena.load<VoiceAttributes>(at);
            const bool locked = (s.noTouch[i / 24] >> (i % 24) & 1u) != 0;
            if (a4bActive)
            {
                // the allocator is the host's own: only what the sound engine writes into the record is the reference's (the volumes), and only for a voice that sounds
                if (!locked && s.voice[i].status != 0)
                {
                    playing = true;
                    if (v.Status != 0) { v.Volume = {s.voice[i].volLeft, s.voice[i].volRight}; arena.store(at, v); }
                }
                continue;
            }
            v.Status = s.voice[i].status;
            v.Owner = {s.voice[i].ownerSlot >= 0 ? driver.handlerAddress(uint32_t(s.voice[i].ownerSlot)) : 0u};
            v.Volume = {s.voice[i].volLeft, s.voice[i].volRight};
            v.VolGroup = char(s.voice[i].volGroup);
            arena.store(at, v);
            if (!locked && s.voice[i].status != 0) playing = true;
        }
        for (uint32_t i = 0; i < 64; ++i)
        {
            const uint32_t at = driver.handlerAddress(i);
            GenericSoundHandler h = arena.load<GenericSoundHandler>(at);
            h.OwnerID = s.handler[i].ownerId;
            h.flags = s.handler[i].flags;
            h.VolGroup = char(s.handler[i].volGroup);
            arena.store(at, h);
            if ((s.handler[i].ownerId & 0x80000000u) != 0) playing = true;
        }
        for (uint32_t g = 0; g < 32; ++g) driver.setGroupDuckMultiplier(g, int32_t(s.groupDuck[g]));
        return playing;
    };

    for (uint32_t index = 0; index < calls.size(); ++index)
    {
        const StreamCall &rec = calls[index];
        const RLine &ref = events.r[index];
        const bool loader = rec.sid == 0x123457u;
        currentCall = index;
        currentEnd = ref.end;
        if (a4bReplay) a4bReplay->runUntil(ref.begin);   // the real driver's tick and the calls of its sound engine up to this call's time
        if (a3bReplay) a3bReplay->beginCall(index, ref.begin, ref.end);   // the real driver's ticks up to this call's time; the call's expectations
        seamTouched = false;
        suppliedUsed = false;
        suppliedHandles.clear();

        // state before the call
        bool playing = false, hostVoicesActive = false;
        snap = statePath ? stateAt(index) : nullptr;
        if (snap)
        {
            compareOwnedState(index, *snap, "before the call");
            const bool activeNow = engineActive(*snap);
            if (!a3bActive && prevClean && !activeNow) compareEngineTables(index, *snap);
            if (!a3bActive) playing = feed(*snap);
            if (a4bReplay)
            {
                if (a4bReplay->tickRunningAt(ref.begin)) ++st.voiceStatusSkippedMidTick;   // the snapshot was taken inside a tick: not a state to compare
                else
                {
                    ++st.voiceStatusCompared;
                    bool bad = false;
                    for (uint32_t i = 0; i < 48; ++i)
                        if (driver.voiceStatus(i) != snap->voice[i].status)
                        {
                            char b[200];
                            std::snprintf(b, sizeof b, "voice %u: host status %u, the real driver's %u (before the call)", i, driver.voiceStatus(i), snap->voice[i].status);
                            difference(index, b);
                            bad = true;
                        }
                    if (bad) ++st.voiceStatusBad;
                }
                for (uint32_t i = 0; i < 48 && !hostVoicesActive; ++i)
                    if ((driver.noTouchVoices(i / 24) >> (i % 24) & 1u) == 0 && driver.voiceStatus(i) != 0) hostVoicesActive = true;
            }
            prevClean = false;   // set again after the call when it reached no seam and nothing plays
            prevPlayingFree = !activeNow;
        }

        // the call's payload with the game run's bank pointers replaced by the host's
        std::vector<uint8_t> send = rec.send;
        const auto cmds = commandsOf(rec.fno, send);
        if (!loader)
            for (const auto &[cmd, at] : cmds)
                if (cmd == 4 || cmd == 13 || cmd == 22)   // UNLOADBANK, PLAYSOUND, ISSOUNDALOOPER: the first word is a bank pointer (-1 and 0 are not)
                {
                    const uint32_t w = word(send, at);
                    const auto it = hostOfRecorded.find(w);
                    if (it != hostOfRecorded.end()) putWord(send, at, it->second);
                }
        if (!loader)
            for (const auto &[cmd, at] : cmds)
                if (cmd == 15 || cmd == 16 || cmd == 17 || cmd == 21 || cmd == 23 || cmd == 27 || cmd == 28 || cmd == 29 || cmd == 30 || cmd == 31 || cmd == 62 || cmd == 63)   // the first word is a sound handle
                {
                    const auto it = handleOfRecorded.find(word(send, at));
                    if (it != handleOfRecorded.end()) putWord(send, at, it->second);
                }
        if (!loader)
            for (size_t k = 0; k < cmds.size(); ++k)
                if (cmds[k].first == 13 && ref.words.size() > k + 1)
                {
                    suppliedHandles.push_back(ref.words[k + 1]);
                    const uint32_t recorded = word(rec.reply, (k + 1) * 4);
                    if (recorded != 0 && ref.words[k + 1] != 0) handleOfRecorded[recorded] = ref.words[k + 1];
                }

        sdLogBefore = sd.log.size();
        const uint32_t piecesBeforeCall = driver.transferPieces();
        const size_t errorsBefore = driver.errors().size();
        bool threw = false;
        std::vector<int32_t> hostReply;
        uint32_t loaderReply = 0;
        try
        {
            if (loader)
            {
                // EE memory as the driver saw it: the largest recorded read at each address (the bank image; the smaller reads at the same address are
                // its header pulled first)
                ee.clear();
                std::map<uint32_t, const StreamRead *> largest;
                for (const StreamRead &r : rec.reads)
                {
                    const auto f = largest.find(r.address);
                    if (f == largest.end() || f->second->bytes.size() < r.bytes.size()) largest[r.address] = &r;
                }
                for (const auto &[address, r] : largest) ee.put(address, r->bytes);
                // the piece size the reference used for this load: the sizes of its VoiceTrans calls until the sample chunk is covered
                uint32_t chunk1 = 0;
                if (const auto f = largest.find(word(send, 0)); f != largest.end() && f->second->bytes.size() >= 24) chunk1 = word(f->second->bytes, 20);
                uint32_t cap = 0;
                if (!oracleLoaderCalls.empty() && ref.words.size() > 0 && ref.words[0] != 0)
                {
                    uint32_t sum = 0, pieces = 0, first = 0;
                    while (sum < chunk1 && oracleCursor < oracleLoaderCalls.size())
                    {
                        const OracleCall &c = oracleLoaderCalls[oracleCursor++];
                        if (c.kind != 'T') continue;
                        if (pieces++ == 0) first = c.size;
                        sum += c.size;
                    }
                    if (sum != chunk1) difference(index, "the reference's transfer sizes do not add up to the sample chunk");
                    cap = pieces > 1 ? first : 0;
                    maxPieces = std::max(maxPieces, pieces);
                }
                driver.options().maxTransferPiece = cap;
                loaderReply = driver.loaderMessage(rec.fno, send.data(), uint32_t(send.size()));
            }
            else
            {
                const int32_t *words = driver.commandMessage(rec.fno, send.data(), uint32_t(send.size()));
                const uint32_t n = std::max<uint32_t>(rec.recvSize / 4, 0);
                hostReply.assign(words, words + std::min<size_t>(n, driver.returnBuffer().size()));
            }
        }
        catch (const std::exception &e)
        {
            threw = true;
            ++st.hostThrew;
            char b[300];
            std::snprintf(b, sizeof b, "the host driver threw: %s", e.what());
            difference(index, b);
        }

        prevClean = snap != nullptr && !seamTouched && prevPlayingFree && !threw;
        // ---- the reply ----
        const int32_t key = loader ? 1000 + int32_t(rec.fno) : (cmds.empty() ? -1 : cmds[0].first);
        Stats::Cmd &cs = st.cmd[key];
        ++cs.calls;
        if (!threw)
        {
            bool bad = false;
            if (loader)
            {
                const uint32_t oracleReply = ref.words.empty() ? 0 : ref.words[0];
                if ((loaderReply != 0) != (oracleReply != 0)) { difference(index, "the load succeeded on one side only"); bad = true; }
                if (loaderReply != 0)
                {
                    hostOfOracle[oracleReply] = loaderReply;
                    hostOfRecorded[word(rec.reply, 0)] = loaderReply;
                }
                if (loaderReply == 0) std::printf("load, call %u: refused by both (reply 0)\n", index);
            }
            else
            {
                const size_t n = std::min(hostReply.size(), ref.words.size());
                for (size_t k = 0; k < n && !bad; ++k)
                    if (uint32_t(hostReply[k]) != ref.words[k])
                    {
                        char b[200];
                        std::snprintf(b, sizeof b, "command %d (%s): reply word %zu is %08x, the real driver's %08x", key, Driver::commandName(key), k, uint32_t(hostReply[k]), ref.words[k]);
                        difference(index, b);
                        bad = true;
                    }
                // the game run's own reply against the harness's (the same driver, two runs)
                if (!rec.reply.empty())
                {
                    ++st.recordedVsOracle;
                    for (size_t k = 0; k < std::min<size_t>(ref.words.size(), rec.reply.size() / 4); ++k)
                        if (word(rec.reply, k * 4) != ref.words[k]) { ++st.recordedVsOracleBad; break; }
                }
            }
            if (bad) ++cs.repliesBad;
            else if (a3bActive) ++cs.repliesOwn;   // nothing is fed or supplied: the host's own engine computed the reply
            else if (suppliedUsed) ++cs.repliesSupplied;
            else if (a4bReplay && key == 39 && hostVoicesActive) ++cs.repliesDriven;   // the host's own allocator, built from the engine's supplied calls
            else if (a4bReplay && key == 39) ++cs.repliesOwn;
            else if (playing && !loader && (key == 21 || key == 29 || key == 39 || key == 6 || key == 17 || key == 15 || key == 16 || key == 4 || key == 20 || key == 66)) ++cs.repliesFed;
            else ++cs.repliesOwn;
        }

        // ---- libsd calls of the commands the host translates ----
        if (!loader && !threw && !a3bActive)
        {
            std::vector<const LLine *> expect;
            while (lCursor < events.l.size() && events.l[lCursor].cycle < ref.begin) ++lCursor;
            for (size_t k = lCursor; k < events.l.size() && events.l[k].cycle <= ref.end; ++k)
                if ((events.l[k].ordinal == 4 || events.l[k].ordinal == 5 || events.l[k].ordinal == 11) && !(a4bReplay && trace.ownerOfLib(k) >= 0))
                    expect.push_back(&events.l[k]);   // (with the trace: not the calls of the allocator's steps, which the A4b comparison covers)
            std::vector<const SdCall *> got;
            for (size_t k = sdLogBefore; k < sd.log.size(); ++k)
                if (sd.log[k].kind == 'I' || sd.log[k].kind == 'P' || sd.log[k].kind == 'C') got.push_back(&sd.log[k]);
            if (seamTouched)
                cs.libsdDeferred += expect.size();   // the engine's own libsd calls are in the window: not comparable until A3b / A4b
            else
            {
                bool same = got.size() == expect.size();
                for (size_t k = 0; same && k < got.size(); ++k)
                {
                    const SdCall &h = *got[k];
                    const LLine &o = *expect[k];
                    if (h.kind == 'I') same = o.ordinal == 4 && uint32_t(h.mode) == o.a[0];
                    else same = o.ordinal == (h.kind == 'P' ? 5u : 11u) && h.spuAddress == o.a[0] && (h.size & 0xffffu) == (o.a[1] & 0xffffu);
                }
                if (!got.empty() || !expect.empty())
                {
                    cs.libsdCompared += expect.size();
                    if (!same)
                    {
                        ++cs.libsdBad;
                        char b[200];
                        std::snprintf(b, sizeof b, "command %d: the libsd calls differ (host %zu, the real driver's %zu)", key, got.size(), expect.size());
                        difference(index, b);
                    }
                }
            }
        }

        // ---- host output: events.log ----
        if (outEvents)
        {
            std::vector<uint8_t> raw;
            if (loader) { raw.resize(4); std::memcpy(raw.data(), &loaderReply, 4); }
            else for (int32_t w : hostReply) { raw.resize(raw.size() + 4); std::memcpy(&raw[raw.size() - 4], &w, 4); }
            std::fprintf(outEvents, "R %" PRIu64 " %" PRIu64 " %" PRIu64 " %x %u send=%zu:%016" PRIx64 " reply=%zu:%016" PRIx64, ref.begin, ref.begin, rec.frame, rec.sid, rec.fno,
                         rec.send.size(), fnv1a(rec.send.data(), rec.send.size()), raw.size(), fnv1a(raw.data(), raw.size()));
            for (size_t k = 0; k < raw.size() / 4 && k < 16; ++k) std::fprintf(outEvents, " %08x", word(raw, k * 4));
            std::fputc('\n', outEvents);
            for (size_t k = sdLogBefore; k < sd.log.size(); ++k)
            {
                const SdCall &c = sd.log[k];
                if (c.kind == 'I') std::fprintf(outEvents, "L %" PRIu64 " 4 %08x\n", ref.begin, c.mode);
                else if (c.kind == 'P') std::fprintf(outEvents, "L %" PRIu64 " 5 %08x %08x\n", ref.begin, c.spuAddress, c.size);
                else if (c.kind == 'C') std::fprintf(outEvents, "L %" PRIu64 " 11 %08x %08x\n", ref.begin, c.spuAddress, c.size);
                else if (c.kind == 'H') std::fprintf(outEvents, "L %" PRIu64 " 26 %08x %08x\n", ref.begin, uint32_t(c.channel), c.hasCallback ? 1u : 0u);
                else if (c.kind == 'T') std::fprintf(outEvents, "L %" PRIu64 " 17 %08x %08x %08x %08x %08x\n", ref.begin, uint32_t(c.channel), c.mode, 0u, c.spuAddress, c.size);
            }
        }

        // ---- the sound-memory events of this call: error lines, allocator, blocks, sound RAM ----
        const auto it = bankEventsAt.find(index);
        if (it != bankEventsAt.end() && !threw)
        {
            const auto &evs = it->second;
            for (size_t ei = 0; ei < evs.size(); ++ei)
            {
                const BankEvent &e = *evs[ei];
                const bool last = ei + 1 == evs.size();
                if (e.kind == 2) ++marks;
                else if (e.kind == 3) ++loads;
                else if (e.kind == 4) ++unloads;
                else if (e.kind == 5) ++resolves;
                if (e.kind == 3 && e.reply0 != 0)
                    for (const OracleBlock &o : e.blocks)
                        if (o.pointer == e.reply0) oracleSize[o.pointer] = o.size;
                if (e.kind == 3 && e.reply0 != 0 && a3bReplay && loaderReply != 0)
                    for (const OracleBlock &o : e.blocks)
                        if (o.pointer == e.reply0) a3bReplay->history.push_back({o.pointer, loaderReply, o.size});
                // error lines of this call (attached to the call's first event)
                if (ei == 0)
                {
                    std::vector<ErrorRecord> hostNew(driver.errors().begin() + long(errorsBefore), driver.errors().end());
                    bool same = hostNew.size() == e.errors.size();
                    for (size_t k = 0; same && k < hostNew.size(); ++k)
                    {
                        same = hostNew[k].cause == e.errors[k].cause;
                        const uint32_t h[4] = {hostNew[k].a1, hostNew[k].a2, hostNew[k].a3, hostNew[k].a4};
                        for (int a = (e.errors[k].cause == 84 ? 1 : 0); a < 4; ++a) same = same && h[a] == e.errors[k].args[a];
                    }
                    ++st.errorEvents;
                    if (!same)
                    {
                        ++st.errorBad;
                        std::string text = "error lines differ: the real driver's";
                        for (const auto &er : e.errors) text += " " + std::to_string(er.cause);
                        text += ", host";
                        for (const auto &er : hostNew) text += " " + std::to_string(er.cause);
                        difference(index, text.c_str());
                    }
                }
                if (!last) continue;   // the state is the end of the call's: only the last event of a call can be compared whole
                // the sound-RAM allocator
                {
                    ++st.allocStates;
                    const auto idx = [](uint32_t pointer, uint32_t storage) -> int64_t
                    {
                        if (pointer == 0) return -1;
                        if (pointer < storage || (pointer - storage) % 24 != 0 || (pointer - storage) / 24 >= 129) return -2 - int64_t(pointer);
                        return (pointer - storage) / 24;
                    };
                    const uint32_t hostStorage = driver.sramStorageAddress();
                    if (hostStorage != 0)
                    {
                        if (idx(e.sramHead, e.sramStorage) != idx(driver.sramFreeListHead().addr, hostStorage) || int32_t(e.sramInUse) != driver.sramFreeNodesInUse())
                            difference(index, "the sound-RAM allocator's list head or node count differ");
                        for (uint32_t i = 0; i < 129; ++i)
                        {
                            uint32_t on[6];
                            std::memcpy(on, &e.sramNodes[i * 24], 24);
                            const sSRAMNode_tag hn = arena.load<sSRAMNode_tag>(hostStorage + i * 24);
                            ++st.nodesCompared;
                            const bool same = on[0] == hn.loc && on[1] == hn.size && on[2] == hn.in_use && idx(on[3], e.sramStorage) == idx(hn.root.addr, hostStorage) &&
                                              idx(on[4], e.sramStorage) == idx(hn.smaller.addr, hostStorage) && idx(on[5], e.sramStorage) == idx(hn.bigger.addr, hostStorage);
                            if (!same)
                            {
                                ++st.nodesBad;
                                char b[200];
                                std::snprintf(b, sizeof b, "allocator node %u: the real driver's loc %x size %x in_use %u, host loc %x size %x in_use %u", i, on[0], on[1], on[2], hn.loc, hn.size, hn.in_use);
                                difference(index, b);
                            }
                        }
                    }
                    else if (e.kind != 1)
                        difference(index, "the host has no sound-RAM allocator state at a sound-memory event");
                }
                if (e.kind == 1 || e.kind == 2) continue;
                // the block list and every live block, word by word
                std::vector<uint32_t> hostChain;
                for (uint32_t w = driver.blockListHead().addr; w != 0 && hostChain.size() < 64; w = arena.load<SFXBlock>(w).NextBlock.addr) hostChain.push_back(w);
                std::vector<uint32_t> expectChain;
                for (const OracleBlock &o : e.blocks)
                {
                    const auto f = hostOfOracle.find(o.pointer);
                    expectChain.push_back(f == hostOfOracle.end() ? 0u : f->second);
                }
                if (hostChain != expectChain) { difference(index, "the host's block list differs from the real driver's live blocks"); continue; }
                for (const OracleBlock &o : e.blocks)
                {
                    const uint32_t hp = hostOfOracle.at(o.pointer);
                    const uint8_t *hb = arena.bytes(hp, o.size);
                    ++st.blockCompares;
                    uint32_t bad = 0;
                    const uint64_t identicalBefore = st.wordsIdentical, rebasedBefore = st.wordsRebased, badBefore = st.wordsBad;
                    for (uint32_t off = 0; off + 4 <= o.size; off += 4)
                    {
                        uint32_t ow, hw;
                        std::memcpy(&ow, &o.bytes[off], 4);
                        std::memcpy(&hw, hb + off, 4);
                        if (ow == hw) { ++st.wordsIdentical; continue; }
                        bool rebased = false;
                        for (const auto &[oracleBase, hostBase] : hostOfOracle)
                        {
                            const auto sz = oracleSize.find(oracleBase);
                            const uint32_t span = sz == oracleSize.end() ? 0 : sz->second;
                            if (ow >= oracleBase && ow - oracleBase <= span && hw == hostBase + (ow - oracleBase)) { rebased = true; break; }
                        }
                        if (rebased) { ++st.wordsRebased; continue; }
                        ++st.wordsBad;
                        if (++bad <= 8)
                        {
                            char b[160];
                            std::snprintf(b, sizeof b, "block %x +%x: the real driver's %08x, host %08x", o.pointer, off, ow, hw);
                            difference(index, b);
                        }
                    }
                    for (uint32_t off = o.size & ~3u; off < o.size; ++off)
                        if (o.bytes[off] != hb[off]) { ++st.wordsBad; difference(index, "tail byte of a block differs"); }
                    if (e.kind == 3 && o.pointer == e.reply0)
                    {
                        const SFXBlock nb = arena.load<SFXBlock>(hp);
                        std::printf("load, call %u: bank block %u bytes (%d sounds, %d grains): %" PRIu64 " words identical, %" PRIu64 " rebased pointers, %" PRIu64
                                    " different; samples %u bytes at sound RAM %x in %u transfer(s)%s\n",
                                    index, o.size, nb.NumSounds, nb.NumGrains, st.wordsIdentical - identicalBefore, st.wordsRebased - rebasedBefore,
                                    st.wordsBad - badBefore, nb.VagDataSize, nb.VagsInSR.addr, driver.transferPieces() - piecesBeforeCall, o.hasSpu ? "" : " (none)");
                    }
                    seenFlags.insert(arena.load<SFXBlock>(hp).Flags);
                    if (o.hasSpu)
                    {
                        const SFXBlock hb2 = arena.load<SFXBlock>(hp);
                        st.spuBytes += o.spuSize;
                        if (hb2.VagsInSR.addr != o.spuAddress || hb2.VagDataSize != o.spuSize) { ++st.spuBad; difference(index, "VagsInSR / VagDataSize differ"); }
                        else if (!std::equal(o.spu.begin(), o.spu.end(), sd.bus.ram.begin() + o.spuAddress))
                        {
                            ++st.spuBad;
                            uint32_t first = 0;
                            while (first < o.spuSize && o.spu[first] == sd.bus.ram[o.spuAddress + first]) ++first;
                            char b[128];
                            std::snprintf(b, sizeof b, "sound RAM of the bank at %x differs from byte %u", o.spuAddress, first);
                            difference(index, b);
                        }
                    }
                }
            }
        }

        // ---- host output: banks.bin (the host's state after each sound-memory event of the call, host pointers) ----
        if (outBanks && it != bankEventsAt.end() && !threw)
        {
            for (const BankEvent *ep : it->second)
            {
                const BankEvent &e = *ep;
                const auto put32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, outBanks); };
                put32(e.kind);
                put32(index);
                std::fwrite(&ref.begin, 8, 1, outBanks);
                put32(rec.sid);
                put32(rec.fno);
                put32(e.a0);
                put32(e.a1);
                put32(e.kind == 3 ? loaderReply : e.reply0);
                put32(uint32_t(e.image.size()));
                if (!e.image.empty()) std::fwrite(e.image.data(), 1, e.image.size(), outBanks);
                // every live bank: from the block list
                std::vector<uint32_t> chain;
                for (uint32_t w = driver.blockListHead().addr; w != 0 && chain.size() < 64; w = arena.load<SFXBlock>(w).NextBlock.addr) chain.push_back(w);
                put32(uint32_t(chain.size()));
                for (const uint32_t w : chain)
                {
                    uint32_t size = 0;
                    for (const auto &[ob, hbk] : hostOfOracle)
                        if (hbk == w && oracleSize.count(ob)) size = oracleSize[ob];
                    put32(w);
                    put32(size);
                    std::fwrite(arena.bytes(w, size), 1, size, outBanks);
                    const SFXBlock b = arena.load<SFXBlock>(w);
                    const bool present = e.kind == 3 && w == loaderReply && b.VagDataSize != 0;
                    put32(b.VagsInSR.addr);
                    put32(b.VagDataSize);
                    put32(present ? 1u : 0u);
                    if (present) std::fwrite(sd.bus.ram.data() + b.VagsInSR.addr, 1, b.VagDataSize, outBanks);
                }
                const auto &errs = driver.errors();
                const size_t from = ep == it->second.front() ? errorsBefore : errs.size();
                put32(uint32_t(errs.size() - from));
                for (size_t k = from; k < errs.size(); ++k) { put32(uint32_t(errs[k].cause)); put32(errs[k].a1); put32(errs[k].a2); put32(errs[k].a3); put32(errs[k].a4); }
                put32(driver.sramStorageAddress());
                put32(driver.sramFreeListHead().addr);
                put32(uint32_t(driver.sramFreeNodesInUse()));
                std::vector<uint8_t> nodes(129 * 24, 0);
                if (driver.sramStorageAddress() != 0) std::memcpy(nodes.data(), arena.bytes(driver.sramStorageAddress(), 129 * 24), 129 * 24);
                std::fwrite(nodes.data(), 1, nodes.size(), outBanks);
            }
        }

        // the A3b mode: the live banks (for the engine state's pointers), the call's expectations left over, the state after the call
        if (a3bReplay)
        {
            // the live banks as the real driver's list has them after the call's last sound-memory event (oracle pointer and size), with the host's pointers
            if (it != bankEventsAt.end() && !threw && !it->second.empty())
            {
                a3bReplay->blocks.clear();
                for (const OracleBlock &o : it->second.back()->blocks)
                {
                    a3b::BlockRef b;
                    b.oracle = o.pointer;
                    b.size = o.size;
                    const auto f = hostOfOracle.find(o.pointer);
                    b.host = f == hostOfOracle.end() ? 0u : f->second;
                    a3bReplay->blocks.push_back(b);
                }
            }
            a3bReplay->endCall(threw);
        }
    }

    if (a4bReplay) a4bReplay->finish();
    if (a3bReplay) a3bReplay->finish();
    uint64_t voiceEventsCompared = 0, voiceEventsBad = 0, voiceVolumeOnly = 0;
    if (a4bReplay || a3bReplay)
    {
        // the key-on / key-off events by tick: the real driver's V lines (the tick counter the real tick handler had at their time) against the host's
        if (events.v.size() != hostVoiceEvents.size())
        {
            char b[160];
            std::snprintf(b, sizeof b, "voice events: the real driver %zu, host %zu", events.v.size(), hostVoiceEvents.size());
            difference(uint32_t(calls.size()), b);
        }
        for (size_t i = 0; i < std::min(events.v.size(), hostVoiceEvents.size()); ++i)
        {
            const VLine &o = events.v[i];
            const HostVoiceEvent &h = hostVoiceEvents[i];
            ++voiceEventsCompared;
            const uint32_t tick = trace.tickAt(o.cycle);
            bool same = tick == h.tick && o.core == h.core && o.voice == h.voice && o.on == h.on;
            bool volumeOnly = false;
            if (same && o.on)
            {
                same = o.pitch == h.pitch && o.adsr1 == h.adsr1 && o.adsr2 == h.adsr2 && o.ssa == h.ssa && o.lsa == h.lsa;
                if (same && (o.voll != h.voll || o.volr != h.volr)) { same = false; volumeOnly = true; }
            }
            if (same) continue;
            if (volumeOnly) ++voiceVolumeOnly; else ++voiceEventsBad;
            if (voiceEventsBad + voiceVolumeOnly <= 20)
            {
                char b[300];
                std::snprintf(b, sizeof b, "voice event %zu: real driver tick %u core %u voice %u %s pitch %x vol %x/%x adsr %x/%x ssa %x; host tick %u core %u voice %u %s pitch %x vol %x/%x adsr %x/%x ssa %x", i, tick,
                              o.core, o.voice, o.on ? "ON" : "OFF", o.pitch, o.voll, o.volr, o.adsr1, o.adsr2, o.ssa, h.tick, h.core, h.voice, h.on ? "ON" : "OFF", h.pitch, h.voll, h.volr, h.adsr1, h.adsr2, h.ssa);
                difference(uint32_t(calls.size()), b);
            }
        }
    }
    // state after the last call
    if (statePath && !stateLog.records.empty()) compareOwnedState(uint32_t(calls.size()), stateLog.records.back().second, "after the last call");

    // ---- the loader's libsd calls over the whole run, and the sound-RAM DMA blocks ----
    {
        std::vector<const SdCall *> hostCalls;
        for (const SdCall &c : sd.log)
            if (c.kind == 'H' || c.kind == 'T') hostCalls.push_back(&c);
        if (hostCalls.size() != oracleLoaderCalls.size())
        {
            char b[128];
            std::snprintf(b, sizeof b, "libsd loader calls: the real driver %zu, host %zu", oracleLoaderCalls.size(), hostCalls.size());
            difference(0, b);
        }
        for (size_t i = 0; i < std::min(hostCalls.size(), oracleLoaderCalls.size()); ++i)
        {
            const SdCall &h = *hostCalls[i];
            const OracleCall &o = oracleLoaderCalls[i];
            ++st.libsdTrans;
            bool same = h.kind == o.kind && uint32_t(h.channel) == o.channel;
            if (h.kind == 'H') same = same && h.hasCallback == (o.callbackOrMode != 0);
            else same = same && h.mode == o.callbackOrMode && h.spuAddress == o.spuAddress && h.size == o.size;
            if (!same)
            {
                ++st.libsdTransBad;
                char b[160];
                std::snprintf(b, sizeof b, "libsd loader call %zu differs: host %c ch %d %x %x %x, the real driver %c ch %u %x %x %x", i, h.kind, h.channel, h.mode, h.spuAddress, h.size, o.kind, o.channel, o.callbackOrMode, o.spuAddress, o.size);
                difference(0, b);
                if (st.libsdTransBad > 8) break;
            }
        }
        const auto &hostDma = sd.bus.dmaLog;
        if (hostDma.size() != events.d.size())
        {
            char b[128];
            std::snprintf(b, sizeof b, "sound-RAM DMA blocks: the real driver %zu, host %zu", events.d.size(), hostDma.size());
            difference(0, b);
        }
        for (size_t i = 0; i < std::min(hostDma.size(), events.d.size()); ++i)
        {
            const DmaRecord &h = hostDma[i];
            const DLine &o = events.d[i];
            ++st.dmaCompared;
            if (h.core == o.core && h.toSpu == o.toSpu && h.tsa == o.tsa && h.words == o.words && h.hash != o.hash && !libsdData.empty())
            {
                // Same block, other bytes: allowed only behind the data (libsd's DMA moves whole 64-byte blocks: stale IOP RAM in the reference, zeros in the arena: DV-101).
                size_t t = 0;
                for (size_t k = 0, n = 0; k < oracleLoaderCalls.size(); ++k)
                    if (oracleLoaderCalls[k].kind == 'T' && n++ == i) { t = k; break; }
                const OracleCall &c = oracleLoaderCalls[t];
                const bool dataOk = c.dataLength == h.bytes.size() && c.dataOffset + c.dataLength <= libsdData.size() && c.size <= h.bytes.size();
                if (dataOk && std::equal(h.bytes.begin(), h.bytes.begin() + c.size, libsdData.begin() + long(c.dataOffset))) { ++st.dmaPadding; continue; }
            }
            if (h.core != o.core || h.toSpu != o.toSpu || h.tsa != o.tsa || h.words != o.words || h.hash != o.hash)
            {
                ++st.dmaBad;
                char b[200];
                std::snprintf(b, sizeof b, "DMA block %zu: host tsa %x words %u hash %016" PRIx64 ", the real driver tsa %x words %u hash %016" PRIx64, i, h.tsa, h.words, h.hash, o.tsa, o.words, o.hash);
                difference(0, b);
            }
        }
    }

    // ---- summary ----
    std::string summary;
    char line[400];
    const auto add = [&](const char *fmt, auto... args)
    {
        if constexpr (sizeof...(args) == 0) summary += fmt;
        else { std::snprintf(line, sizeof line, fmt, args...); summary += line; }
    };
    add("calls %zu: marks %u, loads %u, unloads %u, resolves %u\n", calls.size(), marks, loads, unloads, resolves);
    add("replies per command (own = computed from the host's own state; fed = computed by the host from engine state the reference supplied, a sound playing;\n"
        "  supplied = the reference's PLAYSOUND handle, not computed; bad = differs):\n");
    if (a4bReplay)
        add("  (with --a4b: driven = computed from the host's own voice allocator while voices play, built from the engine's calls supplied by the trace)\n");
    for (const auto &[key, c] : st.cmd)
    {
        const char *name = key >= 1000 ? "loader BANKLOADFROMEE" : key < 0 ? "(batch of none)" : Driver::commandName(key);
        add("  %5d %-24s calls %8" PRIu64 "  own %8" PRIu64 "  driven %8" PRIu64 "  fed %8" PRIu64 "  supplied %6" PRIu64 "  bad %" PRIu64 "  libsd compared %" PRIu64 " (deferred %" PRIu64 ", bad %" PRIu64 ")\n",
            key, name, c.calls, c.repliesOwn, c.repliesDriven, c.repliesFed, c.repliesSupplied, c.repliesBad, c.libsdCompared, c.libsdDeferred, c.libsdBad);
    }
    add("seams reached (recording stubs; the engine's effects are not simulated):\n");
    for (const auto &[name, n] : st.seam) add("  %-70s %" PRIu64 "\n", name.c_str(), n);
    add("owned state compared before %" PRIu64 " calls (master volumes, playback mode, pan table, lock masks): %" PRIu64 " differ\n", st.stateCompared, st.stateBad);
    add("voice and handler tables as the host's own code left them (INIT, HARDLOCKVOICES), compared before %" PRIu64 " calls at which nothing played and the previous call reached no seam: %" PRIu64 " differ\n", st.tablesCompared, st.tablesBad);
    if (a4bReplay)
    {
        const a4b::Counters &k = a4bReplay->c;
        add("A4b: the host's allocator and tick against the real driver's, step by step (trace %zu entries, %zu libsd calls):\n", trace.e.size(), trace.libs.size());
        add("  steps run %" PRIu64 " (", k.stepsRun);
        for (const auto &[n, v] : k.byName) add("%s %" PRIu64 " ", n.c_str(), v);
        add(")\n");
        add("  results compared %" PRIu64 ", differ %" PRIu64 "; allocator state compared after %" PRIu64 " steps, differs after %" PRIu64 "; steps that threw or failed %" PRIu64 "\n",
            k.resultsCompared, k.resultsBad, k.statesCompared, k.statesBad, k.stepsBad);
        add("  libsd calls compared %" PRIu64 " (of which reads answered with the real value %" PRIu64 ": ", k.libsdCompared, k.libsdSuppliedReads);
        for (const auto &[o, n] : k.supplied) add("ordinal %u %" PRIu64 " ", o, n);
        add("), differ %" PRIu64 " (host extra %" PRIu64 ", host missing %" PRIu64 ")\n", k.libsdBad, k.libsdExtra, k.libsdMissing);
        add("  voice events (key on / key off with the registers they started with) compared by tick: %" PRIu64 " (real driver's %zu, host's %zu), differ %" PRIu64 " (and %" PRIu64
            " that differ only in the volume registers, which the engine writes after the allocator did)\n", voiceEventsCompared, events.v.size(), hostVoiceEvents.size(), voiceEventsBad, voiceVolumeOnly);
        add("  steps the real driver ran while a tick was half done (state not compared): %" PRIu64 "\n", k.interleaved);
        add("  voice owner callbacks matched %" PRIu64 ", differ %" PRIu64 ", unexpected %" PRIu64 "\n", k.procsMatched, k.procsBad, k.procsUnexpected);
        add("  ticks fired %" PRIu64 ": %" PRIu64 " deferred by a lock, %" PRIu64 " caught up on missed fires (most bodies in one fire: %" PRIu64 "); tick counter differs %" PRIu64 " times\n",
            k.ticksFired, k.ticksDeferred, k.ticksCaughtUp, k.ticksMaxBodies, k.tickCounterBad);
        add("  voice statuses compared with the snapshot before %" PRIu64 " calls: %" PRIu64 " differ (%" PRIu64 " calls skipped, a tick was running at their time)\n",
            st.voiceStatusCompared, st.voiceStatusBad, st.voiceStatusSkippedMidTick);
    }
    if (a3bReplay)
    {
        const a3b::Counters &k = a3bReplay->c;
        add("A3b: the host's own sound engine against the real driver's (trace %zu entries, %zu libsd calls, %zu state records):\n", trace.e.size(), trace.libs.size(), regionLog.records());
        add("  ticks run %" PRIu64 " (%" PRIu64 " deferred by a lock, %" PRIu64 " caught up on missed fires, most bodies in one fire %" PRIu64 "); tick counter differs %" PRIu64 " times\n",
            k.ticksRun, k.ticksDeferred, k.ticksCaughtUp, k.ticksMaxBodies, k.tickCounterBad);
        add("  the engine's calls into the voice allocator compared %" PRIu64 " (", k.apiCompared);
        for (const auto &[n, v] : k.apiByName) add("%s %" PRIu64 " ", n.c_str(), v);
        add("), differ %" PRIu64 " (host extra %" PRIu64 ", host missing %" PRIu64 "); results compared %" PRIu64 ", differ %" PRIu64 "\n", k.apiBad, k.apiExtra, k.apiMissing, k.apiResultsCompared, k.apiResultsBad);
        add("  libsd calls compared %" PRIu64 " (", k.libsdCompared);
        for (const auto &[o, n] : k.libsdByOrdinal) add("ordinal %u %" PRIu64 " ", o, n);
        add("; reads answered with the real value %" PRIu64 ": ", k.libsdSupplied);
        for (const auto &[o, n] : k.suppliedByOrdinal) add("ordinal %u %" PRIu64 " ", o, n);
        add("), differ %" PRIu64 " (host extra %" PRIu64 ", host missing %" PRIu64 ")\n", k.libsdBad, k.libsdExtra, k.libsdMissing);
        add("  engine state (handlers, effects, voices, LFOs, duckers, reverb, random numbers: %" PRIu64 " words) compared %" PRIu64 " times (after each tick, each allocator call and each RPC call), differs %" PRIu64
            " times; %" PRIu64 " not compared (a tick was half done in the real driver at that time: %" PRIu64 " of them ticks a command interleaved with); %" PRIu64
            " compared with the block field of a just allocated handler masked (it holds the previous sound's value until PlaySFX sets it)\n", k.statesCompared ? k.wordsCompared / k.statesCompared : 0, k.statesCompared, k.statesBad, k.statesSkipped, k.ticksInterleaved, k.statesMasked);
        add("  steps that threw: %" PRIu64 "\n", k.stepsThrew);
        add("  voice events (key on / key off with the registers they started with) compared by tick: %" PRIu64 " (real driver's %zu, host's %zu), differ %" PRIu64 " (and %" PRIu64
            " that differ only in the volume registers)\n", voiceEventsCompared, events.v.size(), hostVoiceEvents.size(), voiceEventsBad, voiceVolumeOnly);
    }
    add("block compares %" PRIu64 ": words identical %" PRIu64 ", rebased pointers %" PRIu64 ", different %" PRIu64 "\n", st.blockCompares, st.wordsIdentical, st.wordsRebased, st.wordsBad);
    add("error lines compared over %" PRIu64 " events: %" PRIu64 " events differ\n", st.errorEvents, st.errorBad);
    add("sound-RAM allocator: %" PRIu64 " states, %" PRIu64 " nodes with every field: %" PRIu64 " differ\n", st.allocStates, st.nodesCompared, st.nodesBad);
    add("sound RAM: %" PRIu64 " sample bytes compared, %" PRIu64 " bank(s) differ\n", st.spuBytes, st.spuBad);
    add("libsd loader calls: %" PRIu64 " compared, %" PRIu64 " differ; most pieces in one load: %u\n", st.libsdTrans, st.libsdTransBad, maxPieces);
    add("sound-RAM DMA blocks: %" PRIu64 " compared whole: %" PRIu64 " identical, %" PRIu64 " differ only in the padding behind the data (DV-101), %" PRIu64 " differ\n",
        st.dmaCompared, st.dmaCompared - st.dmaPadding - st.dmaBad, st.dmaPadding, st.dmaBad);
    add("game run's recorded replies against the harness's: %" PRIu64 " compared, %" PRIu64 " differ\n", st.recordedVsOracle, st.recordedVsOracleBad);
    add("calls where the host driver threw: %" PRIu64 "\n", st.hostThrew);
    add("coverage: block flag words seen after load:");
    for (uint32_t f : seenFlags) add(" %x", f);
    add("\nhost errors reported: %zu\n", driver.errors().size());
    summary += g_differences ? "RESULT: " + std::to_string(g_differences) + " difference(s)\n" : std::string(a3bActive ? "RESULT: identical\n" : "RESULT: identical (with the engine seams as listed)\n");
    std::fputs(summary.c_str(), stdout);
    if (outDir)
    {
        std::ofstream(std::filesystem::path(outDir) / "summary.txt") << summary;
        std::fclose(outEvents);
        std::fclose(outBanks);
    }
    return g_differences ? 1 : 0;
}

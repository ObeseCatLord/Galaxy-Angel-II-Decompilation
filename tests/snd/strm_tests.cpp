// Public tests of the MultiStream message layer (task A5a): the dispatcher on hand-made requests, the poll reply on a synthetic state, the file table messages. No game
// data: the state is built here at the offsets stream_types.h documents. The comparison against the real module on recorded traffic is strm_replay.cpp.
//
//   ninja ga2d_snd_strm_tests && ga2d_snd_strm_tests
#include "ga2/snd/stream_driver.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace ga2::snd;
using namespace ga2::snd::stream;

namespace
{
    int g_failures = 0;
#define CHECK(cond)                                                                                  \
    do                                                                                               \
    {                                                                                                \
        if (!(cond))                                                                                 \
        {                                                                                            \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);            \
            ++g_failures;                                                                            \
        }                                                                                            \
    } while (0)

    struct Recorder final : Imports
    {
        std::vector<std::string> calls;
        std::vector<uint32_t> prints;
        void rec(const char *n, uint32_t a = 0, uint32_t b = 0) { calls.push_back(std::string(n) + ":" + std::to_string(a) + ":" + std::to_string(b)); }
        int32_t sdInit(int32_t f) override { rec("init", uint32_t(f)); return 0; }
        void sdSetParam(uint32_t e, uint16_t v) override { rec("param", e, v); }
        uint16_t sdGetParam(uint32_t e) override { rec("getparam", e); return 0; }
        void sdSetSwitch(uint32_t e, uint32_t v) override { rec("switch", e, v); }
        uint32_t sdGetSwitch(uint32_t e) override { rec("getswitch", e); return 0; }
        void sdSetAddr(uint32_t e, uint32_t v) override { rec("addr", e, v); }
        uint32_t sdGetAddr(uint32_t e) override { rec("getaddr", e); return 0; }
        int32_t sdSetCoreAttr(uint32_t e, uint16_t v) override { rec("attr", e, v); return 0; }
        int32_t sdProcBatch(uint32_t, uint32_t, uint32_t) override { rec("batch"); return 0; }
        int32_t sdVoiceTransStatus(int32_t, int32_t) override { rec("vts"); return 0; }
        int32_t sdSetTransIntrHandler(int32_t, uint32_t, uint32_t) override { rec("sti"); return 0; }
        int32_t sdBlockTrans(int32_t, uint32_t, uint32_t, uint32_t, uint32_t) override { rec("bt"); return 0; }
        uint32_t sdBlockTransStatus(int32_t, int32_t) override { rec("bts"); return 0x123456; }
        int32_t sdSetEffectAttr(int32_t, uint32_t) override { return 0; }
        int32_t sdClearEffectWorkArea(int32_t, int32_t, int32_t) override { return 0; }
        uint32_t allocSysMemory(uint32_t, uint32_t size, uint32_t) override { rec("alloc", size); return 0x150000 + 0x1000 * allocs++; }
        uint32_t allocs = 0;
        int32_t freeSysMemory(uint32_t a) override { rec("free", a); return 0; }
        uint32_t queryMaxFreeMemSize() override { return 0; }
        int32_t cdSearchFile(uint32_t, uint32_t) override { return 0; }
        int32_t cdInit(int32_t) override { return 0; }
        int32_t cdSetMode(int32_t) override { return 0; }
        int32_t cdSync(int32_t) override { return 0; }
        int32_t cdDiskType() override { return 0; }
        int32_t cdDiskReady(int32_t) override { return 0; }
        int32_t cdCallback(uint32_t f) override { rec("cdcb", f); return 1; }
        int32_t ioOpen(uint32_t, int32_t) override { return -1; }
        int32_t ioClose(int32_t) override { return 0; }
        int32_t ioSeek(int32_t, int32_t, int32_t) override { return 0; }
        void print(uint32_t f, uint32_t a, uint32_t, uint32_t) override { prints.push_back(f); prints.push_back(a); }
        int32_t createStreamerThread(uint32_t, uint32_t) override { return 7; }
        uint32_t usec2SysClock(uint32_t, uint32_t) override { return 99; }
        int32_t timerAlloc(int32_t, int32_t, int32_t) override { return 1; }
        int32_t timerSetHandler(int32_t, uint32_t, uint32_t) override { return 0; }
        int32_t timerSetup(int32_t, int32_t, int32_t, int32_t) override { return 0; }
        int32_t timerStart(int32_t) override { return 0; }
        int32_t sifBindRpc(uint32_t client, uint32_t) override { arena->store<uint32_t>(client + 0x24, 1); return 0; }
        scream::IopArena *arena = nullptr;
        void delayThread(uint32_t) override {}
        int32_t createSema(uint32_t) override { return 1; }
        void screamSetSpuSema(int32_t) override {}
        void screamSetExternSpuMemTransFunc(uint32_t, int32_t) override {}
        void eeDma(uint32_t, uint32_t, uint32_t) override {}
        int32_t signalSema(int32_t) override { return 0; }   // A5b: the message layer signals the streamer's semaphore and the SPU semaphore around key offs
        int32_t waitSema(int32_t) override { return 0; }
    };

    constexpr uint32_t kBase = 0x80000;
    struct Fixture
    {
        scream::IopArena arena{0x10000, 0x1F0000};
        Recorder io;
        Driver driver{arena, kBase, io};
        Fixture() { io.arena = &arena; }
        uint32_t at(uint32_t off) const { return kBase + off; }
        void w32(uint32_t off, uint32_t v) { arena.store<uint32_t>(at(off), v); }
        uint32_t r32(uint32_t off) { return arena.load<uint32_t>(at(off)); }
        // writes a request { 0x48, count, messages... } into the receive buffer
        void request(const std::vector<std::vector<int>> &messages, int version = 0x48)
        {
            uint32_t p = at(kRequestBuffer);
            arena.store<int16_t>(p, int16_t(version));
            arena.store<int16_t>(p + 2, int16_t(messages.size()));
            p += 4;
            for (const auto &m : messages)
            {
                arena.store<int16_t>(p, int16_t(m[0]));
                arena.store<int16_t>(p + 2, int16_t(m.size() - 1));
                p += 4;
                for (size_t i = 1; i < m.size(); ++i, p += 2) arena.store<uint16_t>(p, uint16_t(m[i]));
            }
        }
        // a file table of `n` free entries
        void fileTable(uint32_t table, uint32_t n)
        {
            w32(0x1f26c, table);
            w32(0x1ed38, n);
            arena.store<uint8_t>(at(0x1ed49), 1);
            for (uint32_t i = 0; i < n; ++i) arena.store<uint32_t>(table + i * sizeof(FileEntry), 0xffffffffu);
        }
        FileEntry file(uint32_t table, uint32_t i) { return arena.load<FileEntry>(table + i * sizeof(FileEntry)); }
    };
}

int main()
{
    // the dispatcher: a wrong version prints and does nothing else, a known batch runs in order
    {
        Fixture f;
        f.request({{9, 0xffff, 0}}, 0x47);
        const uint32_t reply = f.driver.message();
        CHECK(reply == f.at(kReplyBuffer));
        CHECK(f.io.prints.size() == 14);                  // the seven lines of the version mismatch message (format address and first argument each)
        CHECK(f.r32(0x1ee14) == 0);                       // no poll ran
        CHECK(f.r32(0x1ee08) == 1);                       // the module leaves "command running" set on this path
    }
    // the poll on an empty state: word 0 = 0 | generation << 8, the sequence word follows, and both counters advance
    {
        Fixture f;
        f.w32(0x1f1e8, 5);
        f.w32(0x1ee14, 41);
        f.request({{9, 0xffff, 0}});
        f.driver.message();
        CHECK(f.arena.load<uint32_t>(f.at(kReplyBuffer)) == (5u << 8));
        CHECK(f.arena.load<uint32_t>(f.at(kReplyBuffer) + 4) == 42);
        CHECK(f.r32(0x1ee14) == 42);
        CHECK(f.r32(0x1f1e8) == 6);
        CHECK(f.arena.load<uint32_t>(f.at(kReplyBuffer) + 0x41 * 4) == 0x123456);   // sdBlockTransStatus & 0xffffff: word 0x41 of an empty poll
    }
    // SetFileInfo then SetFileOffsetAndPlaySize then FreeFileID on a synthetic table
    {
        Fixture f;
        const uint32_t table = 0x150000;
        f.fileTable(table, 4);
        f.request({{30, 0x1000, 0, 0, 0x55, 0, 0x4000, 1, 0, 0x10}});     // id 0x10000000, lsn 0x55, size 0x4000, media 1, play offset 0x10
        f.driver.message();
        const FileEntry e = f.file(table, 0);
        CHECK(e.id == 0x10000000u && e.lsn == 0x55 && e.size == 0x4000 && e.media == 1 && e.default_offset == 0x10 && e.play_size == 0x3ff0);
        CHECK(f.r32(0x1ed40) == 1 && f.r32(0x1ee34) == 1);
        f.request({{41, 0x1000, 0, 0, 0x20, 0, 0x100}});
        f.driver.message();
        CHECK(f.file(table, 0).play_offset == 0x20 && f.file(table, 0).play_size == 0x100);
        f.request({{41, 0x1000, 0, 0, 0, 0, 0}});                         // size 0 restores the default range
        f.driver.message();
        CHECK(f.file(table, 0).play_offset == 0x10 && f.file(table, 0).play_size == 0x3ff0);
        f.io.prints.clear();
        f.request({{30, 0x1000, 0, 0, 0x55, 0, 0x4000, 1, 0, 0x10}});     // the same id again: refused, the table is unchanged
        f.driver.message();
        CHECK(f.r32(0x1ed40) == 1 && !f.io.prints.empty());
        f.request({{32, 0x1000, 0}});
        f.driver.message();
        CHECK(f.file(table, 0).id == 0xffffffffu && f.r32(0x1ed40) == 0);
    }
    // a play size past the end of the file is refused
    {
        Fixture f;
        f.fileTable(0x150000, 2);
        f.request({{30, 0, 7, 0, 0, 0, 0x100, 0, 0, 0}});
        f.driver.message();
        f.io.prints.clear();
        f.request({{41, 0, 7, 0, 0x80, 0, 0x100}});
        f.driver.message();
        CHECK(f.file(0x150000, 0).play_size == 0x100 && f.io.prints.size() == 6);     // unchanged; three lines printed
    }
    // key off of a voice of core 1: switch 0x1601 with the voice's bit, then the envelope read decides
    {
        Fixture f;
        f.request({{4, 0x1a}});
        f.driver.message();
        CHECK(f.io.calls.size() >= 2 && f.io.calls[0] == "switch:5633:4");
    }
    // an id the host does not translate is reported, the others still run
    {
        Fixture f;
        f.request({{16, 0x20}, {0, 0}, {16, 5}});
        f.driver.message();
        CHECK(f.r32(0x1edd4) == 5);
        CHECK(f.driver.unsupported().size() == 1 && f.driver.unsupported()[0] == 0);
    }
    // the engine start: tables allocated through sysmem, the channels reset, the thread and the timer created, the fast-load client bound
    {
        Fixture f;
        f.request({{12, 0, 8, 2, 0x20}, {81, 0, 0}, {81, 1, 1}});
        f.driver.message();
        CHECK(f.driver.unsupported().empty());
        CHECK(f.r32(0x1ed38) == 8 && f.r32(0x1f26c) == 0x150000 && f.arena.load<uint8_t>(f.at(0x1ed49)) == 1);
        CHECK(f.r32(0x1ed3c) == 2 && f.r32(0x1edf4) == 7 && f.r32(0x21d08) == 99 && f.r32(0x21d04) == 1);
        CHECK(f.arena.load<uint8_t>(f.at(0x1f1c7)) == 1 && f.arena.load<uint8_t>(f.at(0x1f1c6)) == 1);
        CHECK(f.arena.load<uint32_t>(0x150000) == 0xffffffffu);
        CHECK(f.arena.load<uint8_t>(f.at(0x2319d)) == 3);                  // channel 0: waiting
        CHECK(f.io.calls.size() >= 2 && f.io.calls[0] == "alloc:320:0");     // 8 files x 0x28 bytes
    }
    if (g_failures == 0) std::printf("ga2d_snd_strm_tests: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}

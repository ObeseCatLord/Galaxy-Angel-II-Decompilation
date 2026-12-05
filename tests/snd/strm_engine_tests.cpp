// Public tests of the MultiStream engine pieces that need no recorded game data (task A5b): the hard timer's handler, the game-time scheduler and the CD seam over an ISO9660
// image built here. The comparison of the streamer thread's passes with the real module is strm_units_replay.cpp.
//
//   ninja ga2d_snd_strm_engine_tests && ga2d_snd_strm_engine_tests
#include "ga2/snd/cd_source.h"
#include "ga2/snd/stream_driver.h"
#include "ga2/snd/stream_engine.h"

#include <cstdio>
#include <cstring>
#include <fstream>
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

    // The imports the timer handler touches: a semaphore signal.
    struct SignalOnly final : Imports
    {
        int signals = 0, lastSema = -1;
        int32_t iSignalSema(int32_t sema) override { ++signals; lastSema = sema; return 0; }
        int32_t sdInit(int32_t) override { return 0; }
        void sdSetParam(uint32_t, uint16_t) override {}
        uint16_t sdGetParam(uint32_t) override { return 0; }
        void sdSetSwitch(uint32_t, uint32_t) override {}
        uint32_t sdGetSwitch(uint32_t) override { return 0; }
        void sdSetAddr(uint32_t, uint32_t) override {}
        uint32_t sdGetAddr(uint32_t) override { return 0; }
        int32_t sdSetCoreAttr(uint32_t, uint16_t) override { return 0; }
        int32_t sdProcBatch(uint32_t, uint32_t, uint32_t) override { return 0; }
        int32_t sdVoiceTransStatus(int32_t, int32_t) override { return 1; }
        int32_t sdSetTransIntrHandler(int32_t, uint32_t, uint32_t) override { return 0; }
        int32_t sdBlockTrans(int32_t, uint32_t, uint32_t, uint32_t, uint32_t) override { return 0; }
        uint32_t sdBlockTransStatus(int32_t, int32_t) override { return 0; }
        int32_t sdSetEffectAttr(int32_t, uint32_t) override { return 0; }
        int32_t sdClearEffectWorkArea(int32_t, int32_t, int32_t) override { return 0; }
        uint32_t allocSysMemory(uint32_t, uint32_t, uint32_t) override { return 0; }
        int32_t freeSysMemory(uint32_t) override { return 0; }
        uint32_t queryMaxFreeMemSize() override { return 0; }
        int32_t cdSearchFile(uint32_t, uint32_t) override { return 0; }
        int32_t cdInit(int32_t) override { return 0; }
        int32_t cdSetMode(int32_t) override { return 0; }
        int32_t cdSync(int32_t) override { return 0; }
        int32_t cdDiskType() override { return 0; }
        int32_t cdDiskReady(int32_t) override { return 0; }
        int32_t cdCallback(uint32_t) override { return 0; }
        int32_t ioOpen(uint32_t, int32_t) override { return 0; }
        int32_t ioClose(int32_t) override { return 0; }
        int32_t ioSeek(int32_t, int32_t, int32_t) override { return 0; }
        void print(uint32_t, uint32_t, uint32_t, uint32_t) override {}
        void delayThread(uint32_t) override {}
        int32_t createStreamerThread(uint32_t, uint32_t) override { return 0; }
        uint32_t usec2SysClock(uint32_t, uint32_t) override { return 0; }
        int32_t timerAlloc(int32_t, int32_t, int32_t) override { return 0; }
        int32_t timerSetHandler(int32_t, uint32_t, uint32_t) override { return 0; }
        int32_t timerSetup(int32_t, int32_t, int32_t, int32_t) override { return 0; }
        int32_t timerStart(int32_t) override { return 0; }
        int32_t sifBindRpc(uint32_t, uint32_t) override { return 0; }
        int32_t createSema(uint32_t) override { return 0; }
        void screamSetSpuSema(int32_t) override {}
        void screamSetExternSpuMemTransFunc(uint32_t, int32_t) override {}
        void eeDma(uint32_t, uint32_t, uint32_t) override {}
    };

    struct CountingHooks final : StreamHooks
    {
        StreamEngine *engine = nullptr;
        std::vector<uint64_t> passes, ticks, cds, spus;
        uint32_t phase = 0;
        uint64_t duration = 0;
        void timerTick(uint64_t c) override { ticks.push_back(c); if (++phase == 312) { phase = 0; engine->signal(c); } }
        void cdCompletion(uint64_t c) override { cds.push_back(c); engine->signal(c); }
        void spuTransferDone(uint64_t c) override { spus.push_back(c); }
        uint64_t pass(uint64_t c) override { passes.push_back(c); return duration; }
    };

    void le32(std::vector<uint8_t> &b, size_t at, uint32_t v) { for (int i = 0; i < 4; ++i) b[at + size_t(i)] = uint8_t(v >> (8 * i)); }
}

int main()
{
    // ---- the timer handler: three counters, the 312th tick signals the semaphore and sets the slide flag ----
    {
        scream::IopArena arena(0x10000, 0x200000);
        SignalOnly io;
        constexpr uint32_t base = 0x6af00;
        Driver d(arena, base, io);
        arena.store<uint32_t>(base + 0x1edf8, 7);          // the streamer's semaphore id
        arena.store<uint32_t>(base + 0x21d08, 1954);       // the timer record's period word, which the handler returns
        uint32_t last = 0;
        for (int i = 0; i < 311; ++i) last = d.timerTick(base + 0x21d00);
        CHECK(last == 1954 && io.signals == 0 && arena.load<uint32_t>(base + 0x1ee24) == 311 && arena.load<uint32_t>(base + 0x1edfc) == 0);
        d.timerTick(base + 0x21d00);
        CHECK(io.signals == 1 && io.lastSema == 7 && arena.load<uint32_t>(base + 0x1ee24) == 0 && arena.load<uint32_t>(base + 0x1edfc) == 1);
        CHECK(arena.load<uint32_t>(base + 0x1ee1c) == 312 && arena.load<uint32_t>(base + 0x1ee20) == 312);
    }
    // ---- the scheduler: timer grid, binary semaphore, dispatch latency, the CPU busy with an RPC call ----
    {
        CountingHooks h;
        StreamEngine e(h, 10);
        h.engine = &e;
        e.startTimer(1000, 100);                            // ticks at 1100, 1200, ...; the 312th at 32200 signals
        e.advanceTo(32199);
        CHECK(h.ticks.size() == 311 && h.passes.empty());
        e.advanceTo(32210);
        CHECK(h.ticks.size() == 312 && h.passes.size() == 1 && h.passes[0] == 32210);
        e.signal(33000); e.signal(33001);                   // binary: two signals, one pass
        e.advanceTo(33100);
        CHECK(h.passes.size() == 2 && h.passes[1] == 33010);
        h.passes.clear();
        e.scheduleCdCompletion(40000);
        e.busyUntil(40500);                                 // an RPC call runs from 39900 to 40500: the pass the callback wakes waits for it
        e.advanceTo(41000);
        CHECK(h.cds.size() == 1 && h.passes.size() == 1 && h.passes[0] == 40500);
    }
    // ---- the CD seam over a small ISO9660 image: name -> (lsn, size) and sector reads ----
    {
        std::vector<uint8_t> img(30 * 2048, 0);
        uint8_t *pvd = img.data() + 16 * 2048;
        pvd[0] = 1; std::memcpy(pvd + 1, "CD001", 5);
        uint8_t *root = pvd + 156;                          // the root directory record: extent 18, one sector
        root[0] = 34; le32(img, size_t(pvd - img.data()) + 156 + 2, 18); le32(img, size_t(pvd - img.data()) + 156 + 10, 2048); root[25] = 2;
        uint8_t *dir = img.data() + 18 * 2048;
        const auto entry = [&](size_t at, const char *name, uint32_t lsn, uint32_t size, uint8_t flags)
        {
            const size_t n = std::strlen(name), len = (33 + n + 1) & ~size_t(1);
            dir[at] = uint8_t(len); le32(img, size_t(dir - img.data()) + at + 2, lsn); le32(img, size_t(dir - img.data()) + at + 10, size);
            dir[at + 25] = flags; dir[at + 32] = uint8_t(n); std::memcpy(dir + at + 33, name, n);
            return at + len;
        };
        size_t at = entry(0, "\0", 18, 2048, 2);            // "."
        at = entry(at, "STRM.DAT;1", 20, 3000, 0);
        at = entry(at, "SUB", 19, 2048, 2);
        for (int i = 0; i < 3000; ++i) img[20 * 2048 + size_t(i)] = uint8_t(i * 7);
        const char *path = "ga2d_strm_engine_tests.iso";
        { std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char *>(img.data()), std::streamsize(img.size())); }
        IsoCdSource cd(path);
        CHECK(cd.ok());
        uint32_t lsn = 0, size = 0;
        CHECK(cd.searchFile("\\STRM.DAT;1", lsn, size) && lsn == 20 && size == 3000);
        CHECK(cd.searchFile("cdrom0:\\strm.dat;1", lsn, size) && lsn == 20);
        CHECK(!cd.searchFile("\\NOPE.DAT;1", lsn, size));
        std::vector<uint8_t> out(2 * 2048);
        CHECK(cd.readSectors(20, 2, out.data()) && out[5] == uint8_t(35) && out[2999] == uint8_t(2999 * 7));
        CHECK(cd.readSectors(29, 3, std::vector<uint8_t>(3 * 2048).data()));     // past the end of the image reads as zeros
        std::remove(path);
    }
    if (g_failures == 0) std::printf("ga2d_snd_strm_engine_tests: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}

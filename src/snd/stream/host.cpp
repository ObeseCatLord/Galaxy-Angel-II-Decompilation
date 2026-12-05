// MultiStream as a running host component (task A5c): the module's imports answered by the host. See ga2/snd/stream_host.h and docs/snd/STREAM.md section 12.
#include "ga2/snd/stream_host.h"

#include "ga2/snd/scream_driver.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <condition_variable>
#include <exception>
#include <map>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace ga2::snd::stream
{
    // ---- the module image ----
    namespace
    {
        template <class T> T rd(std::span<const uint8_t> b, size_t at)
        {
            T v{};
            if (at + sizeof(T) <= b.size()) std::memcpy(&v, b.data() + at, sizeof(T));
            return v;
        }
    }

    std::string loadModuleImage(scream::IopArena &arena, uint32_t base, std::span<const uint8_t> irx)
    {
        if (irx.size() < 0x34 || std::memcmp(irx.data(), "\x7f" "ELF", 4) != 0) return "the module is not an ELF file";
        const uint32_t shoff = rd<uint32_t>(irx, 0x20);
        const uint16_t shentsize = rd<uint16_t>(irx, 0x2e), shnum = rd<uint16_t>(irx, 0x30), shstr = rd<uint16_t>(irx, 0x32);
        if (shentsize < 40 || shnum == 0 || shstr >= shnum || size_t(shoff) + size_t(shnum) * shentsize > irx.size()) return "the module's section headers are damaged";
        const uint32_t strOff = rd<uint32_t>(irx, shoff + size_t(shstr) * shentsize + 16);
        const auto nameOf = [&](size_t header) -> std::string
        {
            std::string s;
            for (size_t i = strOff + rd<uint32_t>(irx, header); i < irx.size() && irx[i] && s.size() < 32; ++i) s.push_back(char(irx[i]));
            return s;
        };
        if (!arena.contains(base, kImageEnd)) return "the arena does not hold the module's image";
        std::memset(arena.bytes(base, kImageEnd), 0, kImageEnd);
        std::vector<bool> loaded(shnum, false);
        for (uint16_t i = 0; i < shnum; ++i)
        {
            const size_t h = size_t(shoff) + size_t(i) * shentsize;
            const std::string name = nameOf(h);
            if (name != ".rodata" && name != ".data") continue;
            const uint32_t addr = rd<uint32_t>(irx, h + 12), off = rd<uint32_t>(irx, h + 16), size = rd<uint32_t>(irx, h + 20);
            if (uint64_t(off) + size > irx.size() || uint64_t(addr) + size > kImageEnd) return "a section of the module lies outside its image";
            std::memcpy(arena.bytes(base + addr, size), irx.data() + off, size);
            loaded[i] = true;
        }
        for (uint16_t i = 0; i < shnum; ++i)
        {
            const size_t h = size_t(shoff) + size_t(i) * shentsize;
            if (rd<uint32_t>(irx, h + 4) != 9) continue;   // SHT_REL
            const uint32_t target = rd<uint32_t>(irx, h + 28);
            if (target >= shnum || !loaded[target]) continue;
            const uint32_t off = rd<uint32_t>(irx, h + 16), size = rd<uint32_t>(irx, h + 20);
            for (uint32_t r = 0; r + 8 <= size; r += 8)
            {
                const uint32_t where = rd<uint32_t>(irx, off + r), info = rd<uint32_t>(irx, off + r + 4);
                if ((info & 0xff) != 2) return "the module has a relocation of a type the loader does not know";   // R_MIPS_32: the word is an image offset, add the base
                if (where + 4 > kImageEnd) return "a relocation lies outside the module's image";
                arena.store<uint32_t>(base + where, arena.load<uint32_t>(base + where) + base);
            }
        }
        // _start (image 0x0): the module creates and starts its RPC thread and keeps the thread id at image 0x1f200 (the streamer wakes it with WakeupThread)
        arena.store<uint32_t>(base + 0x1f200, 1);
        return {};
    }

    // ---- the hand-off thread of a pass that may wait for the EE (StreamHostOptions::parkPasses) ----
    // Strict alternation: either the host's thread or this one runs, never both; every switch is a mutex/condition-variable hand-over, so the module's state and the Device are never
    // touched concurrently and the order of everything is the same as with no thread. The pass runs here so that it can stop in the middle (park) and be continued by a later call.
    class StreamHost::Fiber
    {
    public:
        struct Abandoned {};
        Fiber() : m_thread([this] { loop(); }) {}
        ~Fiber()
        {
            {
                std::unique_lock lock(m_mutex);
                m_quit = true;
                m_turn = Turn::Worker;
            }
            m_cv.notify_all();
            m_thread.join();
        }
        // Host thread: runs `job` until it ends (true) or parks (false).
        bool start(std::function<void()> job)
        {
            m_job = std::move(job);
            m_done = false;
            return handOver();
        }
        bool resume() { return handOver(); }
        bool onWorker() const { return std::this_thread::get_id() == m_thread.get_id(); }
        // Worker: stops here until the host resumes it.
        void park()
        {
            std::unique_lock lock(m_mutex);
            m_turn = Turn::Host;
            m_cv.notify_all();
            m_cv.wait(lock, [this] { return m_turn == Turn::Worker; });
            if (m_quit) throw Abandoned{};
        }

    private:
        enum class Turn { Host, Worker };
        bool handOver()
        {
            std::unique_lock lock(m_mutex);
            m_turn = Turn::Worker;
            m_cv.notify_all();
            m_cv.wait(lock, [this] { return m_turn == Turn::Host; });
            if (m_error) { std::exception_ptr e = std::move(m_error); m_error = nullptr; std::rethrow_exception(e); }
            return m_done;
        }
        void loop()
        {
            for (;;)
            {
                std::unique_lock lock(m_mutex);
                m_cv.wait(lock, [this] { return m_turn == Turn::Worker; });
                if (m_quit) return;
                lock.unlock();
                try { m_job(); }
                catch (const Abandoned &) { return; }
                catch (...) { m_error = std::current_exception(); }
                lock.lock();
                m_done = true;
                m_turn = Turn::Host;
                m_cv.notify_all();
            }
        }
        std::mutex m_mutex;
        std::condition_variable m_cv;
        Turn m_turn = Turn::Host;
        bool m_quit = false, m_done = true;
        std::exception_ptr m_error;
        std::function<void()> m_job;
        std::thread m_thread;
    };

    // ---- the engine's hooks: the Device is stepped to the time of every event first ----
    class StreamHost::Hooks final : public StreamHooks
    {
    public:
        explicit Hooks(StreamHost &host) : m_host(host), m_inner(*host.m_driver) {}
        void timerTick(uint64_t c) override { at(c); m_inner.timerTick(c); }
        void cdCompletion(uint64_t c) override { at(c); m_inner.cdCompletion(c); }
        void spuTransferDone(uint64_t c) override { at(c); m_inner.spuTransferDone(c); }
        uint64_t pass(uint64_t c) override
        {
            at(c);
            ++m_host.m_stats.passes;
            if (!m_host.m_fiber) return m_inner.pass(c);
            const bool finished = m_host.m_fiber->start([this, c] { (void)m_inner.pass(c); });
            if (finished) return 0;
            m_host.service(c);                                  // the pass is parked in the reverse RPC: submit it now
            return m_host.m_parked ? ~0ull / 4 : 0;             // the thread stays busy until the EE has answered
        }

    private:
        void at(uint64_t c)
        {
            m_host.m_now = c;
            if (m_host.m_step) m_host.m_step(c);
            m_host.m_env.libsd->PollAdma();      // the blocks of an AutoDMA the device has consumed up to c
        }
        StreamHost &m_host;
        DriverStreamHooks m_inner;
    };

    // ---- the imports ----
    class StreamHost::HostImports final : public Imports
    {
    public:
        explicit HostImports(StreamHost &host) : h(host) {}

        // libsd
        int32_t sdInit(int32_t flag) override { return sd().Init(flag); }
        void sdSetParam(uint32_t entry, uint16_t value) override { sd().SetParam(entry, value); }
        uint16_t sdGetParam(uint32_t entry) override { return sd().GetParam(entry); }
        void sdSetSwitch(uint32_t entry, uint32_t value) override { sd().SetSwitch(entry, value); }
        uint32_t sdGetSwitch(uint32_t entry) override { return sd().GetSwitch(entry); }
        void sdSetAddr(uint32_t entry, uint32_t value) override { sd().SetAddr(entry, value); }
        uint32_t sdGetAddr(uint32_t entry) override { return sd().GetAddr(entry); }
        int32_t sdSetCoreAttr(uint32_t entry, uint16_t value) override { return sd().SetCoreAttr(entry, value); }
        int32_t sdProcBatch(uint32_t batch, uint32_t result, uint32_t count) override
        {
            std::vector<LibSd::BatchEntry> entries(count);
            for (uint32_t i = 0; i < count; ++i)
            {
                entries[i].func = h.m_arena->load<uint16_t>(batch + i * 8);
                entries[i].entry = h.m_arena->load<uint16_t>(batch + i * 8 + 2);
                entries[i].value = h.m_arena->load<uint32_t>(batch + i * 8 + 4);
            }
            std::vector<uint32_t> results(count, 0);
            const int32_t r = sd().ProcBatch(entries.data(), result ? results.data() : nullptr, count);
            if (result)
                for (uint32_t i = 0; i < count; ++i) h.m_arena->store<uint32_t>(result + i * 4, results[i]);
            return r;
        }
        int32_t sdVoiceTransStatus(int32_t channel, int32_t flag) override { return sd().VoiceTransStatus(int16_t(channel), int16_t(flag)); }
        int32_t sdSetTransIntrHandler(int32_t channel, uint32_t function, uint32_t argument) override
        {
            // The module's handler is image 0x16028 (the only one it installs on channel 1); libsd calls it from the DMA interrupt, a few hundred cycles after the transfer: the engine schedules it.
            if (function == 0)
            {
                (void)sd().SetTransIntrHandler(channel, nullptr, nullptr);
                return 0;
            }
            if (function != h.m_opt.base + 0x16028u || argument != h.m_opt.base + 0x1ee00u || channel != 1)
                throw UnsupportedImport("STREAM.IRX installs a transfer-done handler other than image 0x16028 on libsd channel 1");
            (void)sd().SetTransIntrHandler(channel, [this](int, void *) { spuDone(); }, nullptr);
            return 0;
        }
        int32_t sdBlockTrans(int32_t channel, uint32_t mode, uint32_t address, uint32_t size, uint32_t start) override
        {
            return sd().BlockTrans(int16_t(channel), uint16_t(mode), address ? h.m_arena->bytes(address, size) : nullptr, address, size, start);
        }
        uint32_t sdBlockTransStatus(int32_t channel, int32_t flag) override { return sd().BlockTransStatus(int16_t(channel), int16_t(flag)); }
        int32_t sdSetEffectAttr(int32_t core, uint32_t attributes) override { return sd().SetEffectAttr(core, h.m_arena->bytes(attributes, 24)); }
        int32_t sdClearEffectWorkArea(int32_t core, int32_t channel, int32_t effect) override { return sd().ClearEffectWorkArea(core, channel, uint32_t(effect)); }
        int32_t sdVoiceTrans(int32_t channel, uint32_t mode, uint32_t iopAddress, uint32_t spuAddress, uint32_t size) override
        {
            ++h.m_stats.spuTransfers;
            lastTransferSize = size;
            const uint32_t rounded = (size + 63u) & ~63u;
            return sd().VoiceTrans(int16_t(channel), uint16_t(mode), h.m_arena->bytes(iopAddress, rounded), spuAddress, size);
        }

        // sysmem: the module's allocations come from the arena behind its image
        uint32_t allocSysMemory(uint32_t flags, uint32_t size, uint32_t address) override
        {
            if (flags != 0 || address != 0) throw UnsupportedImport("AllocSysMemory at a fixed address");
            return h.m_arena->allocate(size);
        }
        int32_t freeSysMemory(uint32_t address) override { return h.m_arena->free(address) ? 0 : -1; }
        uint32_t queryMaxFreeMemSize() override { return h.m_arena->largestFree(); }

        // cdvdman: answered by the CD seam
        int32_t cdSearchFile(uint32_t file, uint32_t name) override
        {
            std::string path;
            for (uint32_t i = 0; i < 1024; ++i)
            {
                const char c = char(h.m_arena->load<uint8_t>(name + i));
                if (!c) break;
                path.push_back(c);
            }
            uint32_t lsn = 0, size = 0;
            if (!h.m_env.cd->searchFile(path, lsn, size)) return 0;
            // sceCdlFILE: lsn, size, the leaf name (16 bytes), the date (8 bytes)
            uint8_t out[32] = {};
            std::memcpy(out, &lsn, 4);
            std::memcpy(out + 4, &size, 4);
            const size_t slash = path.find_last_of("\\/");
            const std::string leaf = path.substr(slash == std::string::npos ? 0 : slash + 1);
            std::memcpy(out + 8, leaf.data(), std::min<size_t>(15, leaf.size()));
            std::memcpy(h.m_arena->bytes(file, 32), out, 32);
            return 1;
        }
        int32_t cdInit(int32_t) override { return 1; }
        int32_t cdSetMode(int32_t) override { return 1; }
        int32_t cdSync(int32_t) override { return 0; }                 // no command in flight: the host's reads complete at once, only their callback is late
        int32_t cdDiskType() override { return 0x14; }                 // SCECdPS2DVD
        int32_t cdDiskReady(int32_t) override { return 2; }            // SCECdComplete
        int32_t cdCallback(uint32_t function) override
        {
            const uint32_t previous = cdCallbackFunction;
            cdCallbackFunction = function;
            return int32_t(previous);
        }
        int32_t cdRead(uint32_t lsn, uint32_t sectors, uint32_t buffer, uint32_t) override
        {
            ++h.m_stats.cdReads;
            if (!h.m_env.cd->readSectors(lsn, sectors, h.m_arena->bytes(buffer, sectors * 2048))) return 0;
            h.m_engine->scheduleCdCompletion(h.m_now + h.m_opt.cdLatency);
            return 1;
        }
        int32_t cdGetError() override { return 0; }
        // ioman (host files of the development setup): not available
        int32_t ioOpen(uint32_t, int32_t) override { throw UnsupportedImport("ioman open (host files): the game runs from the disc"); }
        int32_t ioClose(int32_t) override { throw UnsupportedImport("ioman close"); }
        int32_t ioSeek(int32_t, int32_t, int32_t) override { throw UnsupportedImport("ioman lseek"); }

        // stdio: the module's printf, formatted with up to three integer arguments
        void print(uint32_t format, uint32_t a1, uint32_t a2, uint32_t a3) override
        {
            if (!h.m_opt.log) return;
            std::string f;
            for (uint32_t i = 0; i < 256 && h.m_arena->contains(format + i, 1); ++i)
            {
                const char c = char(h.m_arena->load<uint8_t>(format + i));
                if (!c) break;
                f.push_back(c);
            }
            const uint32_t args[3] = {a1, a2, a3};
            std::string out;
            int next = 0;
            for (size_t i = 0; i < f.size(); ++i)
            {
                if (f[i] != '%') { out.push_back(f[i]); continue; }
                size_t j = i + 1;
                while (j < f.size() && std::strchr("-+ #0123456789.l", f[j])) ++j;
                if (j >= f.size()) break;
                std::string spec = f.substr(i, j - i);
                spec.erase(std::remove(spec.begin(), spec.end(), 'l'), spec.end());
                const char conv = f[j];
                char buf[64];
                if (conv == '%') out.push_back('%');
                else if (conv == 's') out += "?";
                else
                {
                    const uint32_t v = next < 3 ? args[next++] : 0;
                    spec.push_back(conv);
                    std::snprintf(buf, sizeof buf, spec.c_str(), v);
                    out += buf;
                }
                i = j;
            }
            h.m_opt.log(out);
        }

        // threads and semaphores: one thread; the streamer's semaphore is the engine's wake-up, the others are counted
        void delayThread(uint32_t) override {}
        int32_t sleepThread() override { return 0; }
        int32_t createStreamerThread(uint32_t, uint32_t) override { threadStarted = true; return 2; }
        int32_t deleteThread(int32_t) override { threadStarted = false; return 0; }
        uint32_t usec2SysClock(uint32_t microseconds, uint32_t globalOffset) override
        {
            const uint32_t clock = uint32_t(uint64_t(microseconds) * 36864000ull / 1000000ull);   // IOP system clock: 36.864 MHz
            h.m_arena->store<uint32_t>(h.m_opt.base + globalOffset, clock);
            h.m_arena->store<uint32_t>(h.m_opt.base + globalOffset + 4, 0);
            return clock;
        }
        int32_t timerAlloc(int32_t, int32_t, int32_t) override { return 0x6bf8014a; }
        int32_t timerSetHandler(int32_t, uint32_t clock, uint32_t) override { timerPeriod = clock; return 0; }
        int32_t timerSetup(int32_t, int32_t, int32_t, int32_t) override { return 0; }
        int32_t timerStart(int32_t) override
        {
            h.m_engine->startTimer(h.m_now, timerPeriod);
            return 0;
        }
        int32_t createSema(uint32_t globalOffset) override
        {
            const int32_t id = int32_t(sema.size()) + 1;
            Sema s;
            s.offset = globalOffset;
            s.count = globalOffset == 0x1edf8 ? 0 : 1;      // the streamer's semaphore starts empty, the SPU rights and DMA-done semaphores free (count 1, max 1)
            sema.push_back(s);
            if (globalOffset == 0x1edf8) streamerSema = id;
            if (globalOffset == 0x1ed10) dmaSema = id;
            return id;
        }
        int32_t signalSema(int32_t id) override { return signalImpl(id); }
        int32_t iSignalSema(int32_t id) override { return signalImpl(id); }
        int32_t waitSema(int32_t id) override
        {
            Sema *s = find(id);
            if (!s) return -409;
            if (id == streamerSema) return 0;       // the pass is the thread's body: it has been woken already
            if (s->count > 0) { --s->count; return 0; }
            ++h.m_stats.semaphoreWaitsRefused;
            throw UnsupportedImport("WaitSema on a semaphore that is not free: the host has no other thread to give it back");
        }
        int32_t pollSema(int32_t id) override
        {
            Sema *s = find(id);
            if (!s) return -409;
            if (s->count > 0) { --s->count; return 0; }
            return -0x1a3;
        }
        int32_t sifBindRpc(uint32_t client, uint32_t serverId) override
        {
            ReverseRpcPort::Binding b = h.m_env.reverse->bind(serverId);
            if (b.result < 0) return b.result;
            uint32_t words[10] = {};
            for (uint32_t i = 0; i < 10; ++i) words[i] = h.m_arena->load<uint32_t>(client + i * 4);
            if (b.result == 0)
            {
                words[5] = b.buffer;
                words[9] = b.server;
                bindWaits = 0;
            }
            else if (++bindWaits > 2000000) return -1;      // the EE never registered its server: the module would wait for ever
            else words[9] = 0;
            for (uint32_t i = 0; i < 10; ++i) h.m_arena->store<uint32_t>(client + i * 4, words[i]);
            return 0;
        }
        void screamSetSpuSema(int32_t) override {}
        void screamSetExternSpuMemTransFunc(uint32_t function, int32_t) override
        {
            if (!h.m_env.scream) return;
            if (function != h.m_opt.base + 0x176fcu) throw UnsupportedImport("STREAM.IRX hands SCREAM a transfer function other than image 0x176fc");
            // SCREAM calls it with a pointer into its own arena: the data is staged in this module's arena (the module addresses its source in IOP memory; in the polling mode it keeps
            // the address until a later pass has sent it, so the copy lives until the module has cleared its pending flag).
            h.m_env.scream->setExternSPUMemTransFunc(
                [this](const void *data, uint32_t spuAddress, uint32_t size) -> int32_t
                {
                    releaseStaging();
                    const uint32_t rounded = (size + 63u) & ~63u;
                    const uint32_t copy = h.m_arena->allocate(rounded ? rounded : 64u);
                    if (!copy) return -1;
                    std::memcpy(h.m_arena->bytes(copy, rounded), data, size);
                    staged = copy;
                    const uint32_t r = h.m_driver->f_176fc(copy, spuAddress, size);
                    if (h.m_arena->load<uint8_t>(h.m_opt.base + 0x221cc) == 0) releaseStaging();   // not parked for a later pass
                    return int32_t(r);
                },
                dmaSema);
        }
        void eeDma(uint32_t iopSource, uint32_t eeDestination, uint32_t bytes) override
        {
            deliver(eeDestination, h.m_arena->bytes(iopSource, bytes), bytes);
        }
        int32_t sifSetDma(uint32_t transfer, int32_t count) override
        {
            for (int32_t i = 0; i < count; ++i)
            {
                const uint32_t d = transfer + uint32_t(i) * 16;
                const uint32_t source = h.m_arena->load<uint32_t>(d), destination = h.m_arena->load<uint32_t>(d + 4), size = h.m_arena->load<uint32_t>(d + 8);
                deliver(destination, h.m_arena->bytes(source, size), size);
            }
            return ++dmaId;
        }
        int32_t sifDmaStat(int32_t) override { return -1; }             // finished: the copy happened inside sceSifSetDma
        int32_t sifCallRpc(uint32_t client, uint32_t function, uint32_t, uint32_t send, uint32_t sendSize, uint32_t receive, uint32_t receiveSize) override
        {
            if (sendSize != 0x28 || receiveSize != 0x40) throw UnsupportedImport("a reverse RPC of a size other than the module's delivery notification");
            Request &r = h.m_request;
            std::memcpy(r.send, h.m_arena->bytes(send, 40), 40);
            r.server = h.m_arena->load<uint32_t>(client + 0x24);
            r.buffer = h.m_arena->load<uint32_t>(client + 0x14);
            r.function = function;
            r.ok = false;
            ++h.m_stats.reverseCalls;
            if (h.m_fiber && h.m_fiber->onWorker())
            {
                // the pass waits for the EE: park; the host submits the request, and resumes the pass when the answer is there
                h.m_needSubmit = true;
                h.m_parked = true;
                h.m_ready = false;
                h.m_fiber->park();
            }
            else
            {
                const auto st = h.m_env.reverse->begin(r.server, r.buffer, r.function, r.send, r.reply, [](bool, const uint8_t (&)[64]) {});
                r.ok = st == ReverseRpcPort::Submit::Done;
                if (st == ReverseRpcPort::Submit::Pending || st == ReverseRpcPort::Submit::Retry) throw UnsupportedImport("an asynchronous reverse RPC needs StreamHostOptions::parkPasses");
            }
            if (!r.ok) return -1;                                  // the module reads the receive buffer as it was
            if (h.onReverseCall) h.onReverseCall(r.send, r.reply);
            std::memcpy(h.m_arena->bytes(receive, 64), r.reply, 64);
            return 0;
        }

        // ---- host state ----
        struct Sema
        {
            uint32_t offset = 0;
            int32_t count = 0;
        };
        Sema *find(int32_t id) { return id >= 1 && size_t(id) <= sema.size() ? &sema[size_t(id) - 1] : nullptr; }
        int32_t signalImpl(int32_t id)
        {
            Sema *s = find(id);
            if (!s) return -409;     // not a semaphore (the module signals the id it has before the thread and the semaphore exist)
            if (id == streamerSema)
            {
                if (threadStarted) h.m_engine->signal(h.m_now);
                return 0;
            }
            if (s->count < 1) s->count = 1;
            if (id == dmaSema && h.m_env.scream) h.m_env.scream->signalExternTransferDone();
            return 0;
        }
        void spuDone()
        {
            h.m_engine->scheduleSpuTransferDone(h.m_now + h.m_opt.spuLatencyBase + lastTransferSize / 2);
        }
        void deliver(uint32_t eeAddress, const uint8_t *data, uint32_t bytes)
        {
            ++h.m_stats.deliveries;
            h.m_stats.deliveredBytes += bytes;
            if (h.onDelivery) h.onDelivery(eeAddress, data, bytes);
            if (!h.m_env.ee->write(eeAddress, data, bytes)) throw UnsupportedImport("the EE refused a delivery");
        }
        void releaseStaging()
        {
            if (staged) { h.m_arena->free(staged); staged = 0; }
        }
        LibSd &sd() { return *h.m_env.libsd; }

        StreamHost &h;
        std::vector<Sema> sema;
        int32_t streamerSema = 0, dmaSema = 0;
        bool threadStarted = false;
        uint32_t timerPeriod = 1953, cdCallbackFunction = 0, lastTransferSize = 0, staged = 0;
        int32_t dmaId = 0;
        uint32_t bindWaits = 0;
    };

    // ---- StreamHost ----
    StreamHost::StreamHost(const StreamHostEnv &env, const StreamHostOptions &options) : m_opt(options), m_env(env)
    {
        if (!env.ee || !env.reverse || !env.cd || !env.libsd) throw std::invalid_argument("StreamHost: the EE bus, the reverse RPC port, the CD source and libsd are required");
        m_arena = std::make_unique<scream::IopArena>(options.base, options.arenaBytes);
        const uint32_t image = m_arena->allocate(kImageEnd);
        if (image != options.base) throw std::logic_error("StreamHost: the module's image is not at the arena's base");
        // scratch for what the original keeps on thread stacks (see Driver::scratchOffset): reserved before the module allocates its tables, which follow the image directly
        const uint32_t scratch = m_arena->allocate(0x1000);
        m_scratchOffset = scratch - options.base;
        const std::string error = loadModuleImage(*m_arena, options.base, env.module);
        if (!error.empty()) throw std::runtime_error("StreamHost: " + error);
        m_imports = std::make_unique<HostImports>(*this);
        m_driver = std::make_unique<Driver>(*m_arena, options.base, *m_imports);
        m_driver->setScratchOffset(m_scratchOffset);
        m_hooks = std::make_unique<Hooks>(*this);
        m_engine = std::make_unique<StreamEngine>(*m_hooks, options.wakeLatency);
        if (options.parkPasses) m_fiber = std::make_unique<Fiber>();
    }

    StreamHost::~StreamHost() = default;

    // A parked pass: submit its reverse RPC (again, when the host refused it) and, when the answer is there, step the Device to the time and continue the pass.
    void StreamHost::service(uint64_t t)
    {
        while (m_parked)
        {
            if (m_needSubmit)
            {
                const auto st = m_env.reverse->begin(m_request.server, m_request.buffer, m_request.function, m_request.send, m_request.reply,
                                                    [this](bool ok, const uint8_t (&reply)[64])
                                                    {
                                                        std::memcpy(m_request.reply, reply, 64);
                                                        m_readyOk = ok;
                                                        m_ready = true;
                                                    });
                using S = ReverseRpcPort::Submit;
                if (st == S::Retry)
                {
                    if (++m_retries <= m_opt.maxRetries) return;
                    m_readyOk = false; m_ready = true;
                }
                else if (st == S::Done) { m_readyOk = true; m_ready = true; }
                else if (st == S::Failed) { m_readyOk = false; m_ready = true; }
                m_needSubmit = false;
            }
            if (!m_ready) return;
            m_now = std::max(m_now, t);
            if (m_step) m_step(m_now);
            m_env.libsd->PollAdma();
            m_request.ok = m_readyOk;
            m_ready = false;
            m_parked = false;
            m_retries = 0;
            if (m_fiber->resume()) m_engine->releaseThread(m_now);   // the pass ended; else it parked again and the loop goes on
        }
    }


    void StreamHost::runUntil(uint64_t t, const std::function<void(uint64_t)> &stepDevice)
    {
        m_step = stepDevice;
        if (m_parked) service(t);
        m_engine->advanceTo(t);
        m_now = std::max(m_now, t);
        if (m_step) m_step(m_now);
    }

    std::span<const uint8_t> StreamHost::handleRpc(uint32_t fno, std::span<const uint8_t> request, uint64_t now)
    {
        if (fno != 0) return {};
        if (m_parked) service(now);
        m_now = std::max(m_now, now);
        ++m_stats.rpcs;
        const uint32_t n = std::min<uint32_t>(uint32_t(request.size()), kRequestBytes);
        std::memcpy(m_arena->bytes(m_opt.base + kRequestBuffer, kRequestBytes), request.data(), n);
        const uint32_t reply = m_driver->message();
        for (int id : m_driver->unsupported()) m_unsupported.push_back(id);
        return {m_arena->bytes(reply, kReplyBytes), kReplyBytes};
    }
}

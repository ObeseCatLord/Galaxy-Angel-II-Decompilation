#pragma once
// MultiStream as a running host component (task A5c): the streamer engine of A5a/A5b (stream_driver.h, stream_engine.h) wired to everything it imports in a running program: the
// module's memory (an IopArena loaded from the module image), semaphores, the CD seam, libsd over the software SPU2 (libsd_host.h), the EE's memory (the delivery's DMA) and the
// reverse RPC to the EE's delivery server, and game time (StreamEngine). Nothing here knows the runtime: every outside thing is one of the small interfaces below, so the same
// object runs in the offline free-running check (tests/snd/strm_free.cpp, the interfaces answered from a recording) and in the game (the A6 SndSystem's StreamPlug, which is a thin
// adapter over this class: src/snd/snd_host.h; the runtime-facing implementations of the interfaces are in stream_host_rt.h).
//
// Execution model (docs/snd/STREAM.md section 12): single threaded, on game time (IOP cycles = EE cycles / 8). `runUntil(t, stepDevice)` runs every event of the module's own schedule up
// to t in time order (its 53 us timer, the CD and SPU callbacks, the streamer thread's passes), stepping the Device to the time of each event first, so that the envelope and address
// reads of a pass see the Device at that time. A pass is atomic, except that it may call the reverse RPC, which blocks (the pass resumes when the EE's server function has returned).
#include "ga2/snd/cd_source.h"
#include "ga2/snd/iop_arena.h"
#include "ga2/snd/libsd_host.h"
#include "ga2/snd/stream_driver.h"
#include "ga2/snd/stream_engine.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace ga2::snd::scream
{
    class Driver;
}

namespace ga2::snd::stream
{
    // The EE's memory, as the module's DMA to the EE writes it (sceSifSetDma; the poll's DSP blocks).
    class EeBus
    {
    public:
        virtual ~EeBus() = default;
        virtual bool write(uint32_t eeAddress, const void *source, uint32_t bytes) = 0;
    };

    // The reverse RPC of the module's delivery path (sceSifBindRpc + sceSifCallRpc on the EE's server 0x12344321): one call is the EE running its server function with the 40 bytes the module
    // sends and returning the 64 bytes the function returns. The module's thread BLOCKS in it. `begin` is called on the host's own thread (the one that runs `runUntil`):
    //   Done:    the reply is in `reply` (a synchronous EE server function, or the offline checks answering from a recording);
    //   Pending: the EE will run the function later; `done(true, reply)` is called on the same thread, from inside a later call of the host (the game: the runtime completes the endpoint on
    //            the EE's executor). The pass that made the call is parked until then (StreamHostOptions::parkPasses);
    //   Retry:   not accepted now (the runtime takes reverse RPCs only inside an IOP call): `begin` is called again at the next entry of the host;
    //   Failed:  refused; the module sees no reply.
    class ReverseRpcPort
    {
    public:
        virtual ~ReverseRpcPort() = default;
        struct Binding
        {
            int32_t result = -1;           // 0: bound, 1: the EE has not registered the server yet (the module asks again), negative: refused
            uint32_t server = 0, buffer = 0;   // the EE's server record and receive buffer (what sceSifBindRpc stores in the client structure, words 9 and 5)
        };
        enum class Submit { Done, Pending, Retry, Failed };
        using Completion = std::function<void(bool ok, const uint8_t (&reply)[64])>;
        virtual Binding bind(uint32_t serverId) = 0;
        virtual Submit begin(uint32_t server, uint32_t buffer, uint32_t function, const uint8_t (&send)[40], uint8_t (&reply)[64], Completion done) = 0;
    };

    // The module image (STREAM.IRX, the file `\MODULES\STREAM.IRX;1` of the game's disc: an ELF with .text, .rodata, .data, .bss and relocations). Loading it puts the module's initial
    // memory in an arena: .rodata and .data at their offsets (relocated by `base`), .bss zero. `base` is the IOP address the module is "loaded" at. Returns an error text, empty when it worked.
    std::string loadModuleImage(scream::IopArena &arena, uint32_t base, std::span<const uint8_t> irx);

    struct StreamHostOptions
    {
        uint32_t base = 0x00100000;                  // the IOP address of the module's image
        uint32_t arenaBytes = 16u << 20;             // the module's image and everything it allocates (sysmem): the IOP's 2 MiB are not enforced (as for SCREAM's arena)
        uint64_t cdLatency = 128;                    // IOP cycles from sceCdRead to the completion callback (the emulated reference: 128; a real drive: milliseconds)
        uint64_t wakeLatency = 0;                    // the kernel's dispatch latency between a semaphore signal and the pass (the emulated reference: 49 to 73)
        uint64_t spuLatencyBase = 430;               // transfer-done callback: base + size / 2 cycles after sdVoiceTrans (what the emulated reference's DMA took)
        bool parkPasses = false;                     // run the streamer's passes on a hand-off thread so that one can wait for an asynchronous reverse RPC (the game); offline: inline
        uint32_t maxRetries = 2000;                  // how many entries of the host a refused (Retry) reverse RPC is tried again before it fails
        std::function<void(const std::string &)> log;   // the module's printf, formatted
    };

    struct StreamHostEnv
    {
        EeBus *ee = nullptr;
        ReverseRpcPort *reverse = nullptr;
        CdSource *cd = nullptr;
        LibSd *libsd = nullptr;
        scream::Driver *scream = nullptr;            // optional: receives the module's sound-RAM transfer function (snd_SetExternSPUMemTransFunc) and its semaphore
        std::span<const uint8_t> module;             // the module image
    };

    class StreamHost
    {
    public:
        StreamHost(const StreamHostEnv &env, const StreamHostOptions &options = {});
        ~StreamHost();
        StreamHost(const StreamHost &) = delete;
        StreamHost &operator=(const StreamHost &) = delete;

        // The server id of the module's RPC server (0x12345) and its reply size.
        static constexpr uint32_t kServerId = 0x12345;
        // The RPC function for `fno == 0`: `request` is the EE's message buffer; returns the module's reply buffer (kReplyBytes bytes, valid until the next call), or an empty span for other `fno`s.
        // `now`: game time of the call. The caller has run `runUntil(now)` first.
        std::span<const uint8_t> handleRpc(uint32_t fno, std::span<const uint8_t> request, uint64_t now);
        // Runs every event of the module's schedule with time <= t (see the file comment). `stepDevice(e)` must bring the Device to time e (it is called with non-decreasing times, before each event).
        void runUntil(uint64_t t, const std::function<void(uint64_t)> &stepDevice);
        // True while a pass waits for the EE's answer to a reverse RPC.
        bool passParked() const { return m_parked; }

        // For tests and tools.
        Driver &driver() { return *m_driver; }
        scream::IopArena &arena() { return *m_arena; }
        StreamEngine &engine() { return *m_engine; }
        uint64_t now() const { return m_now; }
        const std::vector<int> &unsupportedMessages() const { return m_unsupported; }
        // Counters of what the host did (the free-running check prints them).
        struct Stats
        {
            uint64_t rpcs = 0, passes = 0, cdReads = 0, spuTransfers = 0, deliveries = 0, deliveredBytes = 0, reverseCalls = 0, semaphoreWaitsRefused = 0;
        };
        const Stats &stats() const { return m_stats; }
        // Observers (tests): called as the module does the thing, before the host acts on it.
        std::function<void(uint32_t eeAddress, const uint8_t *data, uint32_t bytes)> onDelivery;                 // sceSifSetDma
        std::function<void(const uint8_t (&send)[40], const uint8_t (&reply)[64])> onReverseCall;                // sceSifCallRpc, after the EE answered

    private:
        class HostImports;
        class Hooks;
        class Fiber;
        void service(uint64_t t);
        StreamHostOptions m_opt;
        StreamHostEnv m_env;
        std::unique_ptr<scream::IopArena> m_arena;
        std::unique_ptr<HostImports> m_imports;
        std::unique_ptr<Driver> m_driver;
        std::unique_ptr<Hooks> m_hooks;
        std::unique_ptr<StreamEngine> m_engine;
        std::unique_ptr<Fiber> m_fiber;
        bool m_parked = false, m_needSubmit = false, m_ready = false, m_readyOk = false;
        uint32_t m_retries = 0;
        struct Request { uint32_t server = 0, buffer = 0, function = 0; uint8_t send[40] = {}; uint8_t reply[64] = {}; bool ok = false; } m_request;
        std::function<void(uint64_t)> m_step;
        uint64_t m_now = 0;
        uint32_t m_scratchOffset = 0;
        std::vector<int> m_unsupported;
        Stats m_stats;
    };
}

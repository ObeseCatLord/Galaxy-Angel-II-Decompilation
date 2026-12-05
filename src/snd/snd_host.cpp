#include "ga2/snd/snd_host.h"

#include "ga2/snd/sdr_host.h"

#include "ps2x/iop/iop_trace.h"

#include <ga2/spu_device.h>

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ga2::snd
{
    namespace
    {
        constexpr uint32_t kSidCommand = 0x123456, kSidLoader = 0x123457, kSidStream = 0x12345;
        constexpr uint64_t kIopHz = 36864000ull;
        constexpr uint64_t kDelayCycles = kIopHz * 33 / 1000;   // snd_StopAllSounds sleeps 33 ms at a time (DelayThread 33000)
        constexpr uint32_t kMaxDelayCalls = 1200;               // 40 s of virtual time: a sound that cannot be stopped is a bug, not a wait

        StreamPlugFactory &streamFactory()
        {
            static StreamPlugFactory f;
            return f;
        }

        uint64_t fnv1a(const void *data, size_t size, uint64_t h = 0xcbf29ce484222325ull)
        {
            const auto *p = static_cast<const uint8_t *>(data);
            for (size_t i = 0; i < size; ++i) h = (h ^ p[i]) * 0x100000001b3ull;
            return h;
        }

        constexpr std::array<std::string_view, 4> kReplaced{"libsd", "sdrdrv", "scream", "stream"};
    }

    void setStreamPlugFactory(StreamPlugFactory factory) { streamFactory() = std::move(factory); }

    // The bus SCREAM's libsd shim writes through: the Device, with the event log (S and D lines) beside it when GA2_SND_LOG is on.
    class HostSound::LogBus final : public SpuBus
    {
    public:
        LogBus(ga2::spu::Device &device, const uint64_t &now, std::shared_ptr<ps2x::iop::SndEventLog> log)
            : m_inner(device), m_now(now), m_log(std::move(log)) {}
        uint16_t read16(uint32_t offset) override { return m_inner.read16(offset); }
        void write16(uint32_t offset, uint16_t value) override
        {
            if (m_log) m_log->spuWrite(m_now, offset, value);
            m_inner.write16(offset, value);
        }
        bool dma(uint8_t core, bool toSpu, std::span<uint16_t> words) override
        {
            if (m_log)
            {
                const uint32_t base = core ? 0x400u : 0u;
                const uint32_t tsa = (uint32_t(m_inner.read16(base + 0x1a8)) << 16) | m_inner.read16(base + 0x1aa);
                m_log->line('D', m_now, "%u %c tsa=%06x words=%u iop=%06x hash=%016" PRIx64, unsigned(core), toSpu ? 'W' : 'R', tsa,
                            unsigned(words.size()), 0u, fnv1a(words.data(), words.size_bytes()));
            }
            return m_inner.dma(core, toSpu, words);
        }
        // AutoDMA (MultiStream's ADMA streams): the same device calls as DeviceBus; the registers the DMA programs are written through write16 above and logged there.
        bool adma(uint8_t core, uint32_t iopAddress, std::span<uint16_t> words) override
        {
            if (m_log) m_log->line('A', m_now, "%u start=%06x words=%u hash=%016" PRIx64, unsigned(core), iopAddress, unsigned(words.size()), fnv1a(words.data(), words.size_bytes()));
            return m_inner.adma(core, iopAddress, words);
        }
        uint8_t takeAdmaCompletions() override { return m_inner.takeAdmaCompletions(); }
        void elapse(uint64_t cycles) override { if (m_elapse) m_elapse(cycles); }
        std::function<void(uint64_t)> m_elapse;
        void cancelAdma(uint8_t core) override { m_inner.cancelAdma(core); }

    private:
        DeviceBus m_inner;
        const uint64_t &m_now;
        std::shared_ptr<ps2x::iop::SndEventLog> m_log;
    };

    namespace
    {
        // EE memory as SCREAM sees it (sceSifGetOtherData): the host's guest RAM; the recorder is told what was pulled.
        class EeAdapter final : public scream::EeMemory
        {
        public:
            explicit EeAdapter(ps2x::iop::IopHost &host) : m_host(host) {}
            bool read(uint32_t eeAddress, void *destination, uint32_t bytes) override
            {
                if (!m_host.readGuest(eeAddress, destination, bytes)) return false;
                auto &obs = ps2x::iop::g_sndObservers;
                if (obs.on && obs.eeRead) obs.eeRead(eeAddress, static_cast<const uint8_t *>(destination), bytes);
                return true;
            }

        private:
            ps2x::iop::IopHost &m_host;
        };
    }

    struct HostSound::Stack
    {
        ga2::spu::Device &device;
        LogBus bus;
        LibSd libsd;
        scream::LibSdApi api;
        scream::IopArena arena;
        EeAdapter ee;
        scream::Driver driver;
        SdrServer sdr;

        Stack(ga2::spu::Device &d, const uint64_t &now, std::shared_ptr<ps2x::iop::SndEventLog> log, ps2x::iop::IopHost &host,
              scream::Driver::Options options)
            : device(d), bus(d, now, std::move(log)), libsd(bus), api(libsd), ee(host), driver(arena, ee, api, std::move(options)),
              sdr(libsd, [&host](uint32_t address, void *destination, uint32_t bytes) { return host.readIopMemory(address, destination, bytes); })
        {
        }
    };

    HostSound::HostSound(const ps2x::iop::SndHostEnv &env) : m_system(env.system), m_host(env.host)
    {
        start();
    }

    HostSound::~HostSound()
    {
        stop();
    }

    std::span<const std::string_view> HostSound::replacedModules() const { return kReplaced; }
    scream::Driver *HostSound::driver() { return m_stack ? &m_stack->driver : nullptr; }
    ga2::spu::Device *HostSound::device() { return m_stack ? &m_stack->device : nullptr; }

    void HostSound::fail(const std::string &what)
    {
        m_failures.push_back(what);
        if (m_failures.size() <= 8)
        {
            std::fprintf(stderr, "[snd] host SCREAM: %s\n", what.c_str());
            m_host.log(ps2x::iop::LogLevel::Error, "[snd] host SCREAM: " + what);
        }
    }

    void HostSound::start()
    {
        using ps2x::iop::SndSystem;
        SndSystem::PcmOwner owner;
        owner.reset = [this] { return m_host.resetSpuPcm(); };
        owner.submit = [this](std::span<const int16_t> samples) { return m_host.submitSpuPcm(samples, 48000u); };
        ga2::spu::Device &device = m_system.acquireDevice(std::move(owner));
        m_sids = {kSidCommand, kSidLoader, SdrServer::kServerId};
        m_started = false;
        m_origin = 0;
        m_relative = 0;
        m_deviceTime = 0;
        m_delayCalls = 0;
        if (!m_log)
            if (const char *path = std::getenv("GA2_SND_LOG"); path && *path)
            {
                auto log = std::make_shared<ps2x::iop::SndEventLog>();
                log->out = std::fopen(path, "wb");
                if (log->out)
                {
                    std::fputs("# GA2SNDLOG 1 (cycles: IOP cycles since the replay origin; sample = cycle/768; tick = cycle/153600)\n", log->out);
                    m_log = log;
                }
                else
                    std::fprintf(stderr, "[snd] GA2_SND_LOG: cannot create %s\n", path);
            }
        scream::Driver::Options options;
        options.iopCycles = [this] { return m_relative; };
        options.errorSink = [this](const scream::ErrorRecord &e)
        {
            char b[160];
            std::snprintf(b, sizeof b, "SCREAM Error: cause %d -> %u, %u, %u, %u", e.cause, e.a1, e.a2, e.a3, e.a4);
            m_host.log(ps2x::iop::LogLevel::Warning, b);
        };
        if (const char *v = std::getenv("GA2_SND_FAIL_ALLOC"); v && *v && *v != '0') options.failHighAllocations = true;
        m_stack = std::make_unique<Stack>(device, m_relative, m_log, m_host, std::move(options));
        m_stack->bus.m_elapse = [this](uint64_t cycles) { stepDevice(m_relative + cycles); };
        // snd_StopAllSounds waits (DelayThread 33 ms) until the tick has taken the last handler off the list: the game-time model has no other
        // thread to wait for, so the wait is virtual time (the timeline runs, inside the call; DV-119).
        m_stack->driver.engine.delayThread = [this]
        {
            if (++m_delayCalls > kMaxDelayCalls)
                throw std::runtime_error("snd_StopAllSounds: the handlers did not drain in 40 s of sound time");
            m_system.skip(kDelayCycles);
        };
        // Development switch (no host MultiStream until A5c): GA2_SND_DEV_NOSTREAM=1 binds MultiStream's server (0x12345) and fails every call with
        // a transport error (-5), never a success, so that the game can be run far enough to reach SCREAM. Off: the bind fails and the game waits for it.
        if (!streamFactory())
            if (const char *v = std::getenv("GA2_SND_DEV_NOSTREAM"); v && *v && *v != '0')
            {
                m_devNoStream = true;
                m_sids.push_back(kSidStream);
            }
        if (streamFactory())
        {
            StreamPlug::Env env{m_host, m_system, device, m_stack->bus, m_stack->libsd, m_stack->driver, [this] { return m_relative; }};
            m_stream = streamFactory()(env);
            if (m_stream)
                for (uint32_t sid : m_stream->sids()) m_sids.push_back(sid);
        }
    }

    void HostSound::stop()
    {
        m_stream.reset();
        if (m_stack)
        {
            m_stack.reset();
            // Same order as the emulated IOP's teardown: drain the host's queue, then drop the Device.
            (void)m_host.resetSpuPcm();
            m_system.releaseDevice();
        }
        if (m_log && m_log->out) { std::fclose(m_log->out); m_log->out = nullptr; }
        m_log.reset();
    }

    void HostSound::reset()
    {
        stop();
        start();   // a fresh Device and driver; the next RPC starts the new timeline at that instant
    }

    void HostSound::stepDevice(uint64_t relative)
    {
        if (relative <= m_deviceTime) return;
        m_relative = relative;
        m_deviceTime = relative;
        m_stack->device.advanceTo(relative);
        m_stack->libsd.PollAdma();   // the EE's AutoDMA streams (the SDR driver's BlockTrans): the blocks the device has consumed are replaced
    }

    void HostSound::advanceTo(uint64_t iopCycles)
    {
        if (!m_stack || !m_started || iopCycles < m_origin) return;
        const uint64_t rel = iopCycles - m_origin;
        if (rel <= m_deviceTime) return;
        const auto step = [this](uint64_t t) { stepDevice(t); };
        m_stack->driver.advanceTicks(rel, [this, &step](uint64_t boundary)
        {
            if (m_stream) m_stream->runUntil(boundary, step);
            stepDevice(boundary);
            m_relative = boundary;   // the tick runs at its boundary: its register writes are stamped there
        });
        if (m_stream) m_stream->runUntil(rel, step);
        stepDevice(rel);
        m_relative = rel;
    }

    ps2x::iop::RpcResult HostSound::handleRpc(const ps2x::iop::RpcRequest &request)
    {
        using namespace ps2x::iop;
        const uint64_t absolute = m_system.iopNow();
        if (!m_started)
        {
            // the first RPC: Device time 0 is this instant (the emulated IOP's first SPU2 access is here too)
            m_started = true;
            m_origin = absolute;
        }
        m_delayCalls = 0;
        const uint64_t rel = absolute >= m_origin ? absolute - m_origin : 0;
        advanceTo(absolute);
        m_relative = std::max(rel, m_deviceTime);
        if (m_stream)
            for (uint32_t sid : m_stream->sids())
                if (sid == request.sid) return m_stream->handleRpc(request);
        if (request.sid == SdrServer::kServerId) return handleSdr(request);
        if (m_devNoStream && request.sid == kSidStream)
        {
            RpcResult refused;
            refused.handled = true;
            refused.failureResult = -5;
            refused.serverDispatchPolicy = ServerDispatchPolicy::Suppress;
            refused.callbackPolicy = CallbackPolicy::Suppress;
            if (m_streamRefusals++ == 0) fail("MultiStream call refused (no host STREAM driver; GA2_SND_DEV_NOSTREAM)");
            return refused;
        }
        const uint64_t begin = m_relative;
        ++m_rpcs;

        RpcResult result;
        result.handled = true;
        result.resultAddress = request.receive.address;
        result.serverDispatchPolicy = ServerDispatchPolicy::Suppress;
        result.signalNowaitCompletion = true;
        result.signalCompletion = true;

        std::vector<uint8_t> send(request.send.size);
        if (request.send.size != 0u && !m_host.readGuest(request.send.address, send.data(), send.size()))
        {
            fail("the request's payload is not readable");
            result.failureResult = -5;
            result.callbackPolicy = CallbackPolicy::Suppress;
            return result;
        }
        std::vector<uint8_t> reply;
        try
        {
            if (request.sid == kSidLoader)
            {
                const uint32_t word = m_stack->driver.loaderMessage(request.function, send.data(), uint32_t(send.size()));
                reply.resize(sizeof word);
                std::memcpy(reply.data(), &word, sizeof word);
            }
            else if (request.sid == kSidCommand)
            {
                const int32_t *words = m_stack->driver.commandMessage(request.function, send.data(), uint32_t(send.size()));
                const size_t n = std::min<size_t>(request.receive.size / 4u, m_stack->driver.returnBuffer().size());
                reply.resize(n * 4u);
                std::memcpy(reply.data(), words, reply.size());
            }
            else
                throw std::runtime_error("an RPC server of the host sound driver without a handler");
        }
        catch (const std::exception &e)
        {
            char b[160];
            std::snprintf(b, sizeof b, "sid %x fno %u: ", request.sid, request.function);
            fail(std::string(b) + e.what());
            result.failureResult = -5;
            result.callbackPolicy = CallbackPolicy::Suppress;
            return result;
        }
        // the receive buffer: the first bytes of the driver's reply (the EE copies n * 4 + 8 bytes of a command's), zero behind them
        if (request.receive.address != 0u && request.receive.size != 0u)
        {
            const size_t n = std::min<size_t>(reply.size(), request.receive.size);
            std::vector<uint8_t> out(request.receive.size, 0);
            std::memcpy(out.data(), reply.data(), n);
            (void)m_host.writeGuest(request.receive.address, out.data(), out.size());
            reply = std::move(out);
        }
        if (m_log)
        {
            auto &obs = g_sndObservers;
            const uint64_t frame = obs.gameFrame ? obs.gameFrame() : 0u;
            std::string words;
            char tmp[16];
            for (size_t i = 0; i + 4 <= reply.size() && i < 64; i += 4)
            {
                uint32_t w;
                std::memcpy(&w, reply.data() + i, 4);
                std::snprintf(tmp, sizeof tmp, " %08x", w);
                words += tmp;
            }
            m_log->line('R', begin, "%" PRIu64 " %" PRIu64 " %x %u send=%zu:%016" PRIx64 " reply=%zu:%016" PRIx64 "%s", m_relative, frame, request.sid,
                        request.function, send.size(), fnv1a(send.data(), send.size()), reply.size(), fnv1a(reply.data(), reply.size()), words.c_str());
        }
        return result;
    }

    ps2x::iop::RpcResult HostSound::handleSdr(const ps2x::iop::RpcRequest &request)
    {
        using namespace ps2x::iop;
        RpcResult result;
        result.handled = true;
        result.resultAddress = request.receive.address;
        result.serverDispatchPolicy = ServerDispatchPolicy::Suppress;
        result.signalNowaitCompletion = true;
        result.signalCompletion = true;
        try
        {
            std::vector<uint8_t> send(request.send.size);
            if (request.send.size != 0u && !m_host.readGuest(request.send.address, send.data(), send.size()))
                throw std::runtime_error("the request's payload is not readable");
            uint8_t reply[16];
            m_stack->sdr.handle(request.function, send, reply);
            if (request.receive.address != 0u && request.receive.size != 0u)
            {
                std::vector<uint8_t> out(request.receive.size, 0);
                std::memcpy(out.data(), reply, std::min<size_t>(sizeof reply, out.size()));
                (void)m_host.writeGuest(request.receive.address, out.data(), out.size());
            }
        }
        catch (const std::exception &e)
        {
            char b[160];
            std::snprintf(b, sizeof b, "SDR function %x: ", request.function);
            fail(std::string(b) + e.what());
            result.failureResult = -5;
            result.callbackPolicy = CallbackPolicy::Suppress;
        }
        return result;
    }

    void registerHostSound()
    {
        ps2x::iop::SndSystem::setHostDriverFactory(
            [](const ps2x::iop::SndHostEnv &env) -> std::unique_ptr<ps2x::iop::SndHostDriver> { return std::make_unique<HostSound>(env); });
    }
}

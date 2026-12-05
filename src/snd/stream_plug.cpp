// MultiStream in the host sound system (task A5c): the StreamPlug of snd_host.h over StreamHost (stream_host.h), with the runtime-facing implementations of its seams.
// See docs/snd/STREAM.md section 12.
#include "ga2/snd/snd_host.h"
#include "ga2/snd/stream_host.h"
#include "ga2/snd/stream_plug.h"

#include <cstdio>
#include <cstring>

namespace ga2::snd
{
    namespace
    {
        using namespace ga2::snd::stream;

        // The disc as the emulated cdvdman reads it: the lookups of IopHost::findDiscFile (the runtime's VFS, with the mod overlay), the sectors from the mounted image through readHostFile
        // (which applies the overlay past the image's end).
        class RuntimeCdSource final : public CdSource
        {
        public:
            explicit RuntimeCdSource(ps2x::iop::IopHost &host) : m_host(host) {}
            ~RuntimeCdSource() override { close(); }
            bool searchFile(const std::string &path, uint32_t &lsn, uint32_t &size) override
            {
                ps2x::iop::DiscFile file;
                if (!m_host.findDiscFile(path, file) || file.extents.size() != 1u) return false;
                lsn = file.extents.front().lba;
                size = file.size;
                return true;
            }
            bool readSectors(uint32_t lsn, uint32_t sectors, uint8_t *out) override
            {
                const std::string image = m_host.hostPath(ps2x::iop::HostPathKind::CdImage);
                if (image.empty()) return false;
                const uint64_t generation = m_host.discGeneration();
                if (m_handle == 0 || generation != m_generation || image != m_image)
                {
                    close();
                    m_handle = m_host.openHostFile(image);
                    m_generation = generation;
                    m_image = image;
                    if (m_handle == 0) return false;
                }
                size_t got = 0;
                const size_t want = size_t(sectors) * 2048u;
                const bool ok = m_host.readHostFile(m_handle, uint64_t(lsn) * 2048u, out, want, got) && got == want;
                if (!ok) std::fprintf(stderr, "[stream] CD read failed: lsn %u sectors %u (%zu of %zu bytes) image %s\n", lsn, sectors, got, want, m_image.c_str());
                return ok;
            }

        private:
            void close()
            {
                if (m_handle) m_host.closeHostFile(m_handle);
                m_handle = 0;
            }
            ps2x::iop::IopHost &m_host;
            uint64_t m_handle = 0, m_generation = 0;
            std::string m_image;
        };

        class HostEe final : public EeBus
        {
        public:
            explicit HostEe(ps2x::iop::IopHost &host) : m_host(host) {}
            bool write(uint32_t address, const void *data, uint32_t bytes) override { return m_host.writeGuest(address, data, bytes); }

        private:
            ps2x::iop::IopHost &m_host;
        };

        // The reverse RPC over the runtime's own path (IopHost::submitReverseRpc: the EE's server function runs as a guest invocation and completes later on the EE's executor). The module's
        // pass blocks in it: StreamHost parks the pass on its hand-off thread and calls `begin` again at its next entry while the runtime refuses the request (it takes reverse RPCs only
        // inside an IOP call), then waits for the endpoint's completion.
        class HostReverseRpc final : public ReverseRpcPort
        {
        public:
            HostReverseRpc(ps2x::iop::IopHost &host, std::function<uint64_t()> now) : m_host(host), m_now(std::move(now)) {}
            Binding bind(uint32_t serverId) override
            {
                const ps2x::iop::GuestRpcBinding b = m_host.lookupGuestRpcBinding(serverId);
                if (b.result < 0) return {b.result, 0, 0};
                if (b.serverAddress == 0) return {1, 0, 0};
                return {0, b.serverAddress, b.bufferAddress};
            }
            Submit begin(uint32_t server, uint32_t buffer, uint32_t function, const uint8_t (&send)[40], uint8_t (&reply)[64], Completion done) override
            {
                struct State
                {
                    bool done = false;
                    int32_t result = -1;
                    uint8_t reply[64] = {};
                    Completion callback;
                };
                auto state = std::make_shared<State>();
                state->callback = std::move(done);
                ps2x::iop::ReverseRpcRequest request;
                request.nonce = ++m_nonce;
                request.serverAddress = server;
                request.bufferAddress = buffer;
                request.function = function;
                std::memcpy(request.send.data(), send, 40);
                ps2x::iop::ReverseRpcCompletionEndpoint endpoint;
                endpoint.isCurrent = [state] { return !state->done; };
                const bool trace = std::getenv("GA2_STRM_TRACE") != nullptr;
                if (trace) std::fprintf(stderr, "[stream] reverse rpc submit t=%llu fno=%u\n", (unsigned long long)m_now(), function);
                endpoint.complete = [state, trace, this](int32_t result, std::span<const uint8_t> r)
                {
                    if (state->done) return;
                    if (trace) std::fprintf(stderr, "[stream] reverse rpc complete t=%llu result=%d\n", (unsigned long long)m_now(), result);
                    state->done = true;
                    state->result = result;
                    if (r.size() == 64) std::memcpy(state->reply, r.data(), 64);
                    if (state->callback) state->callback(result == 0 && r.size() == 64, state->reply);
                };
                bool accepted = false;
                try { accepted = m_host.submitReverseRpc(request, endpoint); }
                catch (...) { accepted = false; }
                if (!accepted)
                {
                    state->done = true;      // the endpoint is dead: a late completion must not call the host back
                    ++m_refused;
                    return Submit::Retry;
                }
                if (state->done)             // completed inside the submission
                {
                    state->callback = nullptr;
                    if (state->result != 0) return Submit::Failed;
                    std::memcpy(reply, state->reply, 64);
                    return Submit::Done;
                }
                return Submit::Pending;
            }

        private:
            ps2x::iop::IopHost &m_host;
            std::function<uint64_t()> m_now;
            uint64_t m_nonce = 0, m_refused = 0;
        };

        constexpr uint32_t kSids[] = {StreamHost::kServerId};

        class Plug final : public StreamPlug
        {
        public:
            explicit Plug(const Env &env) : m_env(env), m_cd(env.host), m_ee(env.host), m_reverse(env.host, env.now) {}
            std::span<const uint32_t> sids() const override { return kSids; }

            ps2x::iop::RpcResult handleRpc(const ps2x::iop::RpcRequest &request) override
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
                    StreamHost &host = ensure();
                    std::vector<uint8_t> send(request.send.size);
                    if (request.send.size != 0u && !m_env.host.readGuest(request.send.address, send.data(), send.size()))
                        throw std::runtime_error("the request's payload is not readable");
                    const std::span<const uint8_t> reply = host.handleRpc(request.function, send, m_env.now());
                    if (m_trace)
                    {
                        std::fprintf(stderr, "[stream] rpc %llu fno %u size %zu:", (unsigned long long)host.stats().rpcs, request.function, send.size());
                        for (size_t o = 4, k = 0; send.size() >= 4 && o + 4 <= send.size() && k < uint16_t(send[2] | send[3] << 8) && k < 16; ++k)
                        {
                            const unsigned id = uint16_t(send[o] | send[o + 1] << 8), n = uint16_t(send[o + 2] | send[o + 3] << 8);
                            std::fprintf(stderr, " %u", id);
                            if (id != 9 && std::getenv("GA2_STRM_TRACE_ARGS"))
                            {
                                std::fputc('(', stderr);
                                for (unsigned w = 0; w < n && o + 4 + 2 * (w + 1) <= send.size(); ++w) std::fprintf(stderr, "%s%u", w ? "," : "", unsigned(send[o + 4 + 2 * w] | send[o + 5 + 2 * w] << 8));
                                std::fputc(')', stderr);
                            }
                            o += 4 + 2 * n;
                        }
                        std::fprintf(stderr, "%s\n", host.unsupportedMessages().empty() ? "" : " (some not translated)");
                    }
                    if (m_dump)
                    {
                        std::fprintf(stderr, "[stream] reply %llu t=%llu:", (unsigned long long)host.stats().rpcs, (unsigned long long)m_env.now());
                        for (size_t i = 0; i + 4 <= reply.size(); i += 4) { uint32_t w; std::memcpy(&w, reply.data() + i, 4); std::fprintf(stderr, " %x", w); }
                        const uint8_t *vs = host.arena().bytes(0x00100000u + 0x1ee4cu, 48);
                        std::fprintf(stderr, " | vstate");
                        for (int i = 0; i < 6; ++i) std::fprintf(stderr, " %02x", vs[i]);
                        std::fprintf(stderr, " envx");
                        for (int i = 0; i < 4; ++i) std::fprintf(stderr, " %04x", m_env.libsd.GetParam(0x500u | uint32_t(i) << 1));
                        std::fprintf(stderr, " c1 %04x", m_env.libsd.GetParam(0x501u));
                        std::fputc('\n', stderr);
                    }
                    if (request.receive.address != 0u && request.receive.size != 0u)
                    {
                        std::vector<uint8_t> out(request.receive.size, 0);
                        std::memcpy(out.data(), reply.data(), std::min<size_t>(reply.size(), out.size()));
                        (void)m_env.host.writeGuest(request.receive.address, out.data(), out.size());
                    }
                }
                catch (const std::exception &e)
                {
                    std::fprintf(stderr, "[stream] host MultiStream: %s\n", e.what());
                    result.failureResult = -5;
                    result.callbackPolicy = CallbackPolicy::Suppress;
                }
                return result;
            }

            void runUntil(uint64_t t, const std::function<void(uint64_t)> &stepDevice) override
            {
                if (!m_host) return;       // nothing has happened before the first call: no timer, no thread
                try { m_host->runUntil(t, stepDevice); }
                catch (const std::exception &e)
                {
                    if (!m_failed) std::fprintf(stderr, "[stream] host MultiStream stopped: %s\n", e.what());
                    m_failed = true;
                }
            }

            void reset() override { m_host.reset(); m_failed = false; }

        private:
            stream::StreamHost &ensure()
            {
                if (m_failed) throw std::runtime_error("the host MultiStream stopped earlier");
                if (m_host) return *m_host;
                // The module image is read from the game's disc, as the IOP's loadmodule would.
                ps2x::iop::DiscFile file;
                if (!m_env.host.findDiscFile("cdrom0:\\MODULES\\STREAM.IRX;1", file) || file.extents.size() != 1u) throw std::runtime_error("STREAM.IRX is not on the disc");
                m_image.assign((size_t(file.size) + 2047u) / 2048u * 2048u, 0);
                if (!m_cd.readSectors(file.extents.front().lba, uint32_t(m_image.size() / 2048u), m_image.data())) throw std::runtime_error("STREAM.IRX cannot be read from the disc");
                m_image.resize(file.size);
                stream::StreamHostEnv env;
                env.ee = &m_ee; env.reverse = &m_reverse; env.cd = &m_cd; env.libsd = &m_env.libsd; env.scream = &m_env.scream; env.module = m_image;
                stream::StreamHostOptions options;
                options.parkPasses = true;
                if (std::getenv("GA2_STRM_LOG")) options.log = [](const std::string &s) { std::fputs(("[module] " + s).c_str(), stderr); };
                m_host = std::make_unique<stream::StreamHost>(env, options);
                return *m_host;
            }

            Env m_env;
            RuntimeCdSource m_cd;
            HostEe m_ee;
            HostReverseRpc m_reverse;
            std::vector<uint8_t> m_image;
            std::unique_ptr<stream::StreamHost> m_host;
            bool m_failed = false;
            bool m_trace = std::getenv("GA2_STRM_TRACE") != nullptr;
            bool m_dump = std::getenv("GA2_STRM_DUMP") != nullptr;   // every reply, in words (compare with the capture of the emulated module)
        };
    }

    void registerStreamPlug()
    {
        setStreamPlugFactory([](const StreamPlug::Env &env) -> std::unique_ptr<StreamPlug> { return std::make_unique<Plug>(env); });
    }
}

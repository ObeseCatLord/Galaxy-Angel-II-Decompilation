#pragma once
// The host sound driver (task A6): SCREAM as host code behind the runtime's SndSystem (ps2xIOP/include/ps2x/iop/snd_system.h).
//
// SndSystem (runtime tree) owns the SPU2 Device, the PCM sinks and the audio timeline; this class is what it drives in GA2_SND=host mode:
//   * the arena, the libsd shim over the Device and the SCREAM driver (ga2::snd::scream::Driver) of the decompiled tree;
//   * the SIF RPC servers 0x123456 (commands) and 0x123457 (loader), answered inside the call (design section 8: the EE client busy-waits,
//     the reply is the driver's state at that game time; the SPU effects follow at the next tick boundary);
//   * the timeline: SndSystem hands over game time as IOP cycles (EE cycles / 8); advanceTo() fires the sound tick every 200 SPU frames and
//     steps the Device to each tick boundary before the tick reads envelopes, then to `now` (Driver::advanceTicks);
//   * the seam for MultiStream (STREAM.IRX, task A5b): a StreamPlug, see below.
// The timeline starts at the first RPC (the first access of the emulated IOP to the SPU2 happens there too): Device time 0 = that instant.
//
// Logging: GA2_SND_LOG=<file> writes the sound event log of EVENTLOG.md (R, S, D, V, P lines) with the same writer as the reference harness;
// GA2_SND_CAPTURE=<file> (the runtime's own recorder) sees every call, so a host run is also a replayable RPC stream.
#include "ga2/snd/device_bus.h"
#include "ga2/snd/iop_arena.h"
#include "ga2/snd/libsd_host.h"
#include "ga2/snd/scream_driver.h"

#include "ps2x/iop/snd_eventlog.h"
#include "ps2x/iop/snd_system.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace ga2::snd
{
    // MultiStream's place in the host sound system. The A5b driver implements this and registers a factory with setStreamPlugFactory();
    // until one is registered, GA2_SND=host has no STREAM server (a development mode: no streams). Everything the plug needs is in Env; time
    // is the sound timeline (IOP cycles since the timeline's start, the clock SCREAM's ticks use).
    class StreamPlug
    {
    public:
        struct Env
        {
            ps2x::iop::IopHost &host;           // EE memory, the VFS, reverse RPCs (submitReverseRpc), logging
            ps2x::iop::SndSystem &system;
            ga2::spu::Device &device;
            SpuBus &bus;                        // the bus SCREAM's libsd shim writes through (logged when GA2_SND_LOG is set)
            LibSd &libsd;                       // the one libsd shim: STREAM and SCREAM share the switch shadows and DMA bookkeeping
            scream::Driver &scream;             // setExternSPUMemTransFunc, the voice allocator's hard locks, ...
            std::function<uint64_t()> now;      // the sound timeline's current time
        };
        virtual ~StreamPlug() = default;
        // The RPC servers it answers (0x12345).
        [[nodiscard]] virtual std::span<const uint32_t> sids() const = 0;
        [[nodiscard]] virtual ps2x::iop::RpcResult handleRpc(const ps2x::iop::RpcRequest &request) = 0;
        // Run every event of its own schedule (its timer, the CD and SPU callbacks, the streamer thread's passes) with time <= `t`, in order;
        // before an event at time e it calls `stepDevice(e)` so that the Device (and the envelope reads) are at e. Called by the timeline
        // before each SCREAM tick (t = the tick boundary) and once more up to `now`.
        virtual void runUntil(uint64_t t, const std::function<void(uint64_t)> &stepDevice) = 0;
        virtual void reset() {}
    };
    using StreamPlugFactory = std::function<std::unique_ptr<StreamPlug>(const StreamPlug::Env &)>;
    void setStreamPlugFactory(StreamPlugFactory factory);

    class HostSound final : public ps2x::iop::SndHostDriver
    {
    public:
        explicit HostSound(const ps2x::iop::SndHostEnv &env);
        ~HostSound() override;

        std::span<const uint32_t> sids() const override { return m_sids; }
        std::span<const std::string_view> replacedModules() const override;
        ps2x::iop::RpcResult handleRpc(const ps2x::iop::RpcRequest &request) override;
        void advanceTo(uint64_t iopCycles) override;
        void reset() override;

        // For tests and tools: the live pieces (null before the first RPC).
        scream::Driver *driver();
        ga2::spu::Device *device();
        uint64_t timelineOrigin() const { return m_origin; }
        uint64_t deviceTime() const { return m_deviceTime; }
        uint64_t rpcCount() const { return m_rpcs; }
        // The failures the driver reported instead of answering (an untranslated command, a malformed request), by message.
        const std::vector<std::string> &failures() const { return m_failures; }

    private:
        class LogBus;
        struct Stack;
        ps2x::iop::RpcResult handleSdr(const ps2x::iop::RpcRequest &request);
        void start();
        void stop();
        void stepDevice(uint64_t relative);
        void fail(const std::string &what);

        ps2x::iop::SndSystem &m_system;
        ps2x::iop::IopHost &m_host;
        std::vector<uint32_t> m_sids;
        std::unique_ptr<Stack> m_stack;
        std::unique_ptr<StreamPlug> m_stream;
        bool m_started = false;      // the timeline started (the first RPC came)
        uint64_t m_origin = 0;       // absolute sound-clock time of the first RPC
        uint64_t m_relative = 0;     // timeline time of the call or tick being served (log stamps, the driver's anchor)
        uint64_t m_deviceTime = 0;   // the Device's time
        uint64_t m_rpcs = 0;
        uint32_t m_delayCalls = 0;
        bool m_devNoStream = false;
        uint64_t m_streamRefusals = 0;
        std::vector<std::string> m_failures;
        std::shared_ptr<ps2x::iop::SndEventLog> m_log;
    };

    // Registers HostSound as SndSystem's host driver (called by the register object linked into the game; tests call it too).
    void registerHostSound();
}

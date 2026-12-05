#pragma once
// MultiStream's streamer on game time (task A5b): the scheduling the real module gets from the IOP kernel, as host code.
//
// The module's work is done by one thread (the streamer, image 0x6730) that sleeps on a binary semaphore, and by three interrupt-driven functions: the 53 us hard timer's handler (every
// 312th tick, 16.5 ms, it signals the semaphore), the CD completion callback (after every sceCdRead) and the SPU transfer-done callback (after every voice transfer). The RPC dispatcher
// signals the semaphore at its end, and the passes signal it themselves (the delivery to the EE, a queued channel). `StreamEngine` is that scheduler over game time (IOP cycles = EE
// cycles / 8, the SndSystem time base of scream-design.md section 8): it generates the timer ticks, delivers the callbacks that were scheduled, and runs a pass whenever the semaphore is
// signalled and the thread is free. What happens inside a pass, a callback or a tick is the host code of the Driver (stream_driver.h); the engine only decides when.
//
// Rules (all [verified] on the recorded runs by tests/snd/strm_units_replay.cpp, which feeds the engine the recorded external events and compares its pass times with the recorded ones):
//  * the semaphore is binary: signals while a pass runs or is pending collapse into one more pass;
//  * a pass begins at the signal (plus the kernel's dispatch latency), or when the previous pass ends or the RPC server returns, whichever is later (one CPU);
//  * the timer starts when the module starts it (`startTimer`): tick k is at start + k * period.
#include <cstdint>

namespace ga2::snd::stream
{
    class Driver;

    // What the engine calls. The Driver-backed implementation is `DriverStreamHooks` (below).
    class StreamHooks
    {
    public:
        virtual ~StreamHooks() = default;
        virtual void timerTick(uint64_t cycle) = 0;           // the hard timer handler (may signal the semaphore through the engine)
        virtual void cdCompletion(uint64_t cycle) = 0;        // the CD completion callback
        virtual void spuTransferDone(uint64_t cycle) = 0;     // the SPU transfer-done callback
        virtual uint64_t pass(uint64_t cycle) = 0;            // one pass of the streamer; returns the cycles it took (0: instantaneous, as the host runs it)
    };

    class StreamEngine
    {
    public:
        // `wakeLatency`: cycles between the semaphore signal and the pass's first instruction (the kernel's dispatch; the emulated IOP takes 49 to 73, a host without a kernel takes 0)
        explicit StreamEngine(StreamHooks &hooks, uint64_t wakeLatency = 0) : m_hooks(hooks), m_latency(wakeLatency) {}

        // Wake sources. `cycle` is the game time of the event; events may be given ahead of `advanceTo` (callbacks are scheduled by the code that issues the read or the transfer).
        void signal(uint64_t cycle);                          // the streamer's semaphore was signalled (by a handler, a pass, the RPC dispatcher)
        void scheduleCdCompletion(uint64_t cycle);            // the completion callback of the read just issued runs at `cycle` (the host CD seam decides the latency)
        void scheduleSpuTransferDone(uint64_t cycle);         // the transfer-done callback of the voice transfer just issued
        void startTimer(uint64_t cycle, uint64_t periodCycles);   // timrman start (the first tick is one period later)
        // The RPC server runs to completion on the same CPU: the streamer cannot run until it has returned (a call arrives while a pass is pending: the pass waits).
        void busyUntil(uint64_t cycle) { m_threadFree = m_threadFree > cycle ? m_threadFree : cycle; }
        // A pass that blocked (a pass whose `pass()` returned a huge duration) has finished at `cycle`: the thread is free again (A5c: the delivery's reverse RPC).
        void releaseThread(uint64_t cycle) { m_threadFree = cycle; }

        // Runs everything due up to and including `cycle`, in time order (ties: timer, CD, SPU, then the pass).
        void advanceTo(uint64_t cycle);

        uint64_t now() const { return m_now; }
        uint64_t passes() const { return m_passes; }
        uint64_t threadFreeAt() const { return m_threadFree; }

    private:
        struct Pending
        {
            uint64_t cd[64], spu[64];
            unsigned ncd = 0, nspu = 0;
        };
        void insert(uint64_t *list, unsigned &n, uint64_t cycle);
        StreamHooks &m_hooks;
        uint64_t m_latency = 0;
        uint64_t m_now = 0;
        bool m_timerOn = false;
        uint64_t m_timerNext = 0, m_timerPeriod = 0;
        Pending m_pending;
        bool m_wake = false;
        uint64_t m_wakeAt = 0, m_threadFree = 0, m_passes = 0;
    };

    // The hooks over a Driver: the timer handler's argument is the module's timer record (image 0x21d00), the SPU callback's channel is 1 and its argument the module's word 0x1ee00.
    class DriverStreamHooks final : public StreamHooks
    {
    public:
        explicit DriverStreamHooks(Driver &driver) : m_driver(driver) {}
        void timerTick(uint64_t cycle) override;
        void cdCompletion(uint64_t cycle) override;
        void spuTransferDone(uint64_t cycle) override;
        uint64_t pass(uint64_t cycle) override;

    private:
        Driver &m_driver;
    };
}

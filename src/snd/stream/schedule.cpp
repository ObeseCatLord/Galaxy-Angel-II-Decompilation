// MultiStream's streamer on game time (task A5b). See stream_engine.h.
#include "ga2/snd/stream_engine.h"

#include "ga2/snd/stream_driver.h"

#include <algorithm>

namespace ga2::snd::stream
{
    void StreamEngine::insert(uint64_t *list, unsigned &n, uint64_t cycle)
    {
        if (n == 64) return;                 // more than 64 reads in flight does not happen: the module has one request at a time
        list[n++] = cycle;
        std::sort(list, list + n);
    }

    void StreamEngine::signal(uint64_t cycle)
    {
        if (!m_wake) { m_wake = true; m_wakeAt = cycle; }   // binary: a second signal before the pass begins changes nothing
    }

    void StreamEngine::scheduleCdCompletion(uint64_t cycle) { insert(m_pending.cd, m_pending.ncd, cycle); }
    void StreamEngine::scheduleSpuTransferDone(uint64_t cycle) { insert(m_pending.spu, m_pending.nspu, cycle); }

    void StreamEngine::startTimer(uint64_t cycle, uint64_t periodCycles)
    {
        m_timerOn = true;
        m_timerPeriod = periodCycles;
        m_timerNext = cycle + periodCycles;
    }

    void StreamEngine::advanceTo(uint64_t cycle)
    {
        for (;;)
        {
            // the next thing to happen: a timer tick, a callback, or the pass the semaphore started
            constexpr uint64_t kNever = ~0ull;
            const uint64_t tTimer = m_timerOn ? m_timerNext : kNever;
            const uint64_t tCd = m_pending.ncd ? m_pending.cd[0] : kNever;
            const uint64_t tSpu = m_pending.nspu ? m_pending.spu[0] : kNever;
            const uint64_t tPass = m_wake ? std::max(m_wakeAt + m_latency, m_threadFree) : kNever;
            const uint64_t t = std::min(std::min(tTimer, tCd), std::min(tSpu, tPass));
            if (t == kNever || t > cycle) break;
            m_now = std::max(m_now, t);
            if (t == tTimer) { m_timerNext += m_timerPeriod; m_hooks.timerTick(t); }
            else if (t == tCd) { std::copy(m_pending.cd + 1, m_pending.cd + m_pending.ncd, m_pending.cd); --m_pending.ncd; m_hooks.cdCompletion(t); }
            else if (t == tSpu) { std::copy(m_pending.spu + 1, m_pending.spu + m_pending.nspu, m_pending.spu); --m_pending.nspu; m_hooks.spuTransferDone(t); }
            else
            {
                m_wake = false;              // the thread takes the semaphore
                ++m_passes;
                m_threadFree = t + m_hooks.pass(t);
            }
        }
        m_now = std::max(m_now, cycle);
    }

    void DriverStreamHooks::timerTick(uint64_t) { m_driver.timerTick(m_driver.base() + 0x21d00); } // UNVERIFIED: not executed by the recorded runs
    void DriverStreamHooks::cdCompletion(uint64_t) { m_driver.cdCompletionCallback(); }
    void DriverStreamHooks::spuTransferDone(uint64_t) { m_driver.spuTransIntr(1, m_driver.base() + 0x1ee00); }
    uint64_t DriverStreamHooks::pass(uint64_t) { m_driver.streamerPass(); return 0; }
}

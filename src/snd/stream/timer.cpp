// MultiStream: the 53 us hard-timer handler (task A5b). See docs/snd/STREAM.md section 7.
#include "ga2/snd/stream_driver.h"

namespace ga2::snd::stream
{
    // image 0x1588c: the timer handler (timrman SetTimerHandler, registered by InitStreams with the 0x35 us period; `argument` is the module's timer record at image 0x21d00,
    // whose word +8 is the period in system-clock units and is what the handler returns). Three free-running counters, and every 312th tick (16.5 ms) it sets the "slide due" flag
    // 0x1edfc that the streamer pass tests first and signals the streamer's semaphore (0x1edf8).
    uint32_t Driver::timerTick(uint32_t argument)
    {
        constexpr uint32_t G_tick_counter32 = 0x1ee1c;   // free running
        constexpr uint32_t G_tick_counter2_32 = 0x1ee20; // free running
        constexpr uint32_t G_tick_phase32 = 0x1ee24;     // 0..311
        constexpr uint32_t G_slide_due32 = 0x1edfc;
        constexpr uint32_t G_streamer_sema32 = 0x1edf8;
        const uint32_t counter = g<uint32_t>(G_tick_counter32);
        const uint32_t phase = g<uint32_t>(G_tick_phase32);
        setg<uint32_t>(G_tick_counter32, counter + 1);
        const uint32_t counter2 = g<uint32_t>(G_tick_counter2_32);
        setg<uint32_t>(G_tick_phase32, phase + 1);
        setg<uint32_t>(G_tick_counter2_32, counter2 + 1);
        if (phase + 1 == 312)
        {
            const int32_t sema = g<int32_t>(G_streamer_sema32);
            setg<uint32_t>(G_tick_phase32, 0);
            setg<uint32_t>(G_slide_due32, 1);
            m_io.iSignalSema(sema);
        }
        return rd<uint32_t>(argument + 8);
    }
}

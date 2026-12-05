// MultiStream engine start (task A5a): InitStreams (message 12), InitFastLoad (81) and what they call: the file and spot-FX tables and the statistics print.
// Translated from images 0x3648, 0x16618, 0x16860, 0x16950, 0x32f0, 0x15954, 0x15918, 0x18820. The streamer thread and the timer it creates are seams
// (Imports); starting them for real is A5b.
#include "ga2/snd/stream_driver.h"

#include <cstddef>

namespace ga2::snd::stream
{
    #define CH(ch, abs) (chan(ch) + ((abs) - kChannelBase))

    // image 0x16618: SOUND_AllocateFileMemory(count): the file table, `count` free entries
    void Driver::allocFileMemory(uint32_t count)
    {
        if (count == 0) return;
        if (g<uint8_t>(0x1ed49) == 0)
        {
            const uint32_t block = m_io.allocSysMemory(0, count * sizeof(FileEntry), 0);
            if (block == 0)
            {
                m_io.print(at(0x1d150), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1c360), count * sizeof(FileEntry), 0, 0);
                return;
            }
            setg<uint8_t>(0x1ed49, 1);
            setg<uint32_t>(0x1ed40, 0);
            setg<uint32_t>(0x1ed38, count);
            setg<uint32_t>(0x1f26c, block);
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t e = block + i * sizeof(FileEntry);
                wr<uint32_t>(e + offsetof(FileEntry, id), 0xffffffffu);
                wr<uint32_t>(e + offsetof(FileEntry, size), 0);
                wr<uint32_t>(e + offsetof(FileEntry, default_offset), 0);
                wr<uint32_t>(e + offsetof(FileEntry, play_size), 0);
                wr<uint32_t>(e + offsetof(FileEntry, play_offset), 0);
                wr<uint32_t>(e + offsetof(FileEntry, name), 0);
            }
        }
        else
        {
            m_io.print(at(0x1d150), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d174), 0, 0, 0);
        }
    }

    // image 0x16950: SOUND_FreeAllSpotFXIDs
    void Driver::freeAllSpotFxIds()
    {
        if (g<int8_t>(0x1ed48) == 0) // UNVERIFIED: not executed by the recorded runs
        {
            m_io.print(at(0x1d29c), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d2c0), 0, 0, 0);
            return;
        }
        const uint32_t count = g<uint32_t>(0x1ed3c), table = g<uint32_t>(0x1f2c0); // UNVERIFIED: not executed by the recorded runs
        for (uint32_t i = 0; i < count; ++i) wr<uint32_t>(table + i * sizeof(SpotFxEntry), 0xffffffffu);
    }

    // image 0x16860: SOUND_AllocateSpotFXMemory(count)
    void Driver::allocSpotFxMemory(uint32_t count)
    {
        if (count == 0) return;
        if (g<int8_t>(0x1ed48) == 0) // UNVERIFIED: not executed by the recorded runs
        {
            const uint32_t block = m_io.allocSysMemory(0, count << 4, 0); // UNVERIFIED: not executed by the recorded runs
            if (block == 0)
            {
                m_io.print(at(0x1d208), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1c360), count << 4, 0, 0);
                return;
            }
            setg<uint8_t>(0x1ed48, uint8_t(g<uint8_t>(0x1ed48) + 1)); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(0x1ed3c, count);
            setg<uint32_t>(0x1f2c0, block);
            freeAllSpotFxIds();
        }
        else
        {
            m_io.print(at(0x1d208), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d230), 0, 0, 0);
        }
    }

    // image 0x32f0: SOUND_DisplayStats: the version, the two tables and the allocated streams, as printf lines
    void Driver::displayStats()
    {
        m_io.print(at(0x1b614), 0, 0, 0);
        m_io.print(at(0x1b660), 0, 0, 0);
        m_io.print(at(0x1b674), 0, 0, 0);
        m_io.print(at(0x1b6c0), 7, 2, 0);
        for (const uint32_t s : {0x1b6e0u, 0x1b70cu, 0x1b730u, 0x1b778u, 0x1b790u}) m_io.print(at(s), 0, 0, 0);
        if (g<int8_t>(0x1ed48) == 0) m_io.print(at(0x1b7a0), 0, 0, 0);
        else
        {
            const uint32_t table = g<uint32_t>(0x1f2c0), count = g<uint32_t>(0x1ed3c); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1b7b8), table, 0, 0);
            m_io.print(at(0x1b7e4), count, 0, 0);
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t e = table + i * sizeof(SpotFxEntry); // UNVERIFIED: not executed by the recorded runs
                if (rd<int32_t>(e) != -1) m_io.print(at(0x1b804), i, rd<uint32_t>(e), rd<uint32_t>(e + 4));
            }
            m_io.print(at(0x1b3dc), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        }
        m_io.print(at(0x1b838), 0, 0, 0);
        if (g<int8_t>(0x1ed49) == 0) m_io.print(at(0x1b7a0), 0, 0, 0);
        else
        {
            const uint32_t table = g<uint32_t>(0x1f26c), count = g<uint32_t>(0x1ed38);
            m_io.print(at(0x1b7b8), table, 0, 0);
            m_io.print(at(0x1b844), count, 0, 0);
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t e = table + i * sizeof(FileEntry);
                if (rd<int32_t>(e) != -1)
                    m_io.print(at(0x1b868), i, rd<uint32_t>(e), rd<uint32_t>(e + offsetof(FileEntry, lsn)));   // the module passes the size and the offset as well // UNVERIFIED: not executed by the recorded runs
            }
            m_io.print(at(0x1b3dc), 0, 0, 0);
        }
        m_io.print(at(0x1b8b0), 0, 0, 0);
        int allocated = 0;
        for (uint32_t ch = 0; ch < kMaxChannels; ++ch)
        {
            if (rd<uint8_t>(CH(ch, 0x232b4)) == 0) continue;
            ++allocated; // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1b8c0), ch, rd<uint32_t>(CH(ch, 0x23158)), rd<uint32_t>(CH(ch, 0x231d0)));   // and the SPU address and size
        }
        if (allocated == 0) m_io.print(at(0x1b91c), 0, 0, 0);
        m_io.print(at(0x1b938), 0, 0, 0);
        m_io.print(at(0x1b978), 0, 0, 0);
        for (uint32_t ch = 3; ch < 7; ++ch)
            if (rd<uint8_t>(CH(ch, 0x232b4)) != 0 && rd<uint8_t>(CH(ch, 0x2319c)) == 1)
            {
                // UNVERIFIED: SOUND_DisplayStream (image 0x3034) is not translated; no recorded run starts the engine with a stream of channels 3 to 6 playing
            }
    }

    // image 0x3648 (message 12): SOUND_InitStreams(priority byte, number of files, number of spot FX, thread priority)
    void Driver::initStreams(uint32_t priority, uint32_t files, uint32_t spotFx, uint32_t threadPriority)
    {
        setg<uint8_t>(0x1f28d, 1);
        setg<uint32_t>(0x1ee34, 0);
        setg<uint8_t>(0x1f1c8, 1);
        setg<uint8_t>(0x1f181, 1);
        setg<uint8_t>(0x1f180, uint8_t(priority));
        allocFileMemory(files);
        allocSpotFxMemory(spotFx);
        setg<uint8_t>(0x21d3e, 0);
        setg<uint8_t>(0x21d3c, 0);
        setg<uint32_t>(0x1ede4, 0);
        setg<uint32_t>(0x1ede8, 0);
        setg<uint32_t>(0x1edec, 0);
        setg<uint32_t>(0x1edf0, 0);
        setg<uint8_t>(0x221cc, 0);
        for (uint32_t ch = 0; ch < kMaxChannels; ++ch)
        {
            wr<uint32_t>(CH(ch, 0x231e0), 0);
            wr<uint8_t>(CH(ch, 0x2319c), 0);
            wr<uint16_t>(CH(ch, 0x231a2), 0);
            wr<uint16_t>(CH(ch, 0x231a4), 0);
            wr<uint32_t>(CH(ch, 0x23158), 0);
            wr<uint32_t>(CH(ch, 0x2315c), 0);
            wr<uint8_t>(CH(ch, 0x232b4), 0);
            wr<uint8_t>(CH(ch, 0x2319f), 0);
            wr<uint8_t>(CH(ch, 0x2319d), 3);
            wr<uint32_t>(CH(ch, 0x23280), 0xffffffffu);
            wr<uint32_t>(CH(ch, 0x231d0), 0);
            wr<uint8_t>(CH(ch, 0x232b8), 0);
            wr<uint32_t>(CH(ch, 0x232bc), 0);
        }
        clearSlides();
        for (uint32_t i = 0; i < 0x30; ++i) wr<uint8_t>(at(0x22230) + i, 0);
        if (g<int32_t>(0x1edf8) == 0) setg<int32_t>(0x1edf8, m_io.createSema(0x1edf8));
        if (g<int32_t>(0x1edf4) == 0) setg<int32_t>(0x1edf4, m_io.createStreamerThread(threadPriority & 0xffff, 0x1edf4));
        m_io.sdSetTransIntrHandler(1, at(0x16028), at(0x1ee00));
        // image 0x15954 (0x21d00 is the module's timer record): a 53 microsecond hard timer
        {
            const uint32_t record = at(0x21d00);
            wr<uint32_t>(record + 8, m_io.usec2SysClock(0x35, 0x21d08));
            const int32_t timer = m_io.timerAlloc(1, 0x20, 1);
            uint32_t text = 0x1be78;
            if (0 < timer)
            {
                wr<int32_t>(record + 4, timer);
                const int32_t r = m_io.timerSetHandler(timer, rd<uint32_t>(record + 8), at(0x1588c));
                text = 0x1be9c;
                if (r == 0)
                {
                    if (m_io.timerSetup(timer, 1, 0, 1) == 0) text = 0;
                    else text = 0x1bec4; // UNVERIFIED: not executed by the recorded runs
                }
            }
            if (text != 0) m_io.print(at(text), 0, 0, 0);
            // image 0x15918
            if (m_io.timerStart(rd<int32_t>(record + 4)) != 0) m_io.print(at(0x1bee4), 0, 0, 0);
        }
        displayStats();
    }

    // image 0x18820 (message 81): the EE's fast-load client: command 0 binds the RPC client of the stream-to-EE delivery, 1 sets the notify flags, 5 flags a stream
    void Driver::initFastLoad(uint32_t command, uint32_t value)
    {
        if (command == 0)
        {
            setg<uint8_t>(0x1f1c7, 0);
            do
            {
                if (m_io.sifBindRpc(at(0x22b20), 0x12344321) < 0)
                {
                    m_io.print(at(0x1e484), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    m_io.print(at(0x1e4a0), 0, 0, 0);
                    return;
                }
            } while (rd<int32_t>(at(0x22b44)) == 0);
            setg<uint8_t>(0x1f1c7, 1);
        }
        else if (command == 1)
        {
            if (value == 7) setg<uint8_t>(0x1f1c8, 1);
            else if (value == 6) setg<uint8_t>(0x1f1c8, 0);
            else setg<uint8_t>(0x1f1c6, uint8_t(value));
        }
        else if (command == 5) wr<uint8_t>(CH(value, 0x232e8), 1); // UNVERIFIED: not executed by the recorded runs
    }
}

// MultiStream: the sound-RAM transfer function the module gives SCREAM (task A5c). See docs/snd/STREAM.md section 12.
#include "ga2/snd/stream_driver.h"

namespace ga2::snd::stream
{
    // image 0x176fc: SOUND_TransIOPToSPU (installed by message 7 through snd_SetExternSPUMemTransFunc; SCREAM's bank loader calls it with the semaphore 0x1ed10 it was given). `a1`: IOP source address,
    // `a2`: sound-RAM address, `a3`: byte count. Validates the range (0x112b8), takes the DMA-done semaphore by polling until the count is zero, then either parks the transfer for the streamer's next pass
    // (the module's polling mode, byte 0x21d3c = 1: the pass sends it as ordinary voice transfers of at most one tick's bytes) or transfers it on libsd channel 0 and gives the semaphore back.
    uint32_t Driver::f_176fc(uint32_t a1, uint32_t a2, uint32_t a3)
    {
        constexpr uint32_t G_sema_dma32 = 0x1ed10;          // the DMA-done semaphore (created with the SPU rights semaphore by message 7)
        constexpr uint32_t G_split8 = 0x21d3c;               // 1: polling mode
        constexpr uint32_t G_pending_dst32 = 0x221c0;
        constexpr uint32_t G_pending_src32 = 0x221c4;
        constexpr uint32_t G_pending_size32 = 0x221c8;
        constexpr uint32_t G_pending_flag8 = 0x221cc;
        constexpr int32_t kSemaZero = -0x1a3;
        if (f_112b8(a2, int32_t(a3)) == 0xffffffffu)
        {
            m_io.print(at(0x1dea0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1bcec), 0, 0, 0);
            return 0xffffffffu;
        }
        int32_t polled;
        do polled = m_io.pollSema(g<int32_t>(G_sema_dma32));
        while (polled != kSemaZero);
        const uint8_t polling = g<uint8_t>(G_split8);
        if (polling == 1) // UNVERIFIED: not executed by the recorded runs
        {
            if (g<uint8_t>(G_pending_flag8) != 0)
            {
                m_io.print(at(0x1dec4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1dee4), 0, 0, 0);
                m_io.print(at(0x1df04), 0, 0, 0);
            }
            setg<uint32_t>(G_pending_src32, a1); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_pending_dst32, a2);
            setg<uint32_t>(G_pending_size32, a3);
            setg<uint8_t>(G_pending_flag8, polling);
            return 1;
        }
        m_io.sdVoiceTransStatus(0, 1); // UNVERIFIED: not executed by the recorded runs
        m_io.sdVoiceTrans(0, 0, a1, a2, a3);
        m_io.sdVoiceTransStatus(0, 1);
        setg<uint8_t>(G_pending_flag8, 0);
        m_io.signalSema(g<int32_t>(G_sema_dma32));
        return 0;
    }
}

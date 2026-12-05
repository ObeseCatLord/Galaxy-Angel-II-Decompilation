// MultiStream message 9, the poll: builds the 2048-byte reply (task A5a). Translated from image 0x9d88 (and 0x2b40, the DSP queue drain it calls) of the
// release module; the layout of the reply is documented in docs/snd/STREAM.md section 5. The reply is a function of the module's state only (plus one
// sdBlockTransStatus result): the streamer thread and the SPU machinery that maintain that state are A5b.
#include "ga2/snd/stream_driver.h"

#include <cstddef>

namespace ga2::snd::stream
{
    namespace
    {
        // image offsets of the globals the poll reads (width in the name: 8/16/32; widths from the load/store instructions that use them)
        constexpr uint32_t G_channel_count32 = 0x1edd4;
        constexpr uint32_t G_cd_stream32 = 0x1f27c;       // channel id of the stream the CD reader serves
        constexpr uint32_t G_cd_flags32 = 0x1ee44;
        constexpr uint32_t G_poll_gen32 = 0x1f1e8;        // low byte of the reply's first word, +1 per poll
        constexpr uint32_t G_poll_seq32 = 0x1ee14;        // the reply's sequence number, +1 per poll
        constexpr uint32_t G_load_state32 = 0x1ee10;
        constexpr uint32_t G_load_stream32 = 0x1ee0c;
        constexpr uint32_t G_notify_on8 = 0x1f1c6;
        constexpr uint32_t G_notify_state32 = 0x1f284;
        constexpr uint32_t G_spu_write32 = 0x1eddc;
        constexpr uint32_t G_hook_flag32 = 0x1ede4;
        constexpr uint32_t G_dsp_busy8 = 0x1e9b1;
        constexpr uint32_t G_dsp_count16 = 0x1e9b2;
        constexpr uint32_t G_dsp_table32 = 0x1e9f0;       // pointer: 3-word entries
        constexpr uint32_t G_dsp_in_ptr32 = 0x1f210;      // pointer to int[]
        constexpr uint32_t G_dsp_src_ptr32 = 0x1f20c;     // pointer to u32[]
        constexpr uint32_t G_dsp_base32 = 0x1e9f8;
        constexpr uint32_t G_dsp_flag8 = 0x1ea18;
        constexpr uint32_t G_dsp_mode8 = 0x1e9b0;
    }

    // message 9: ch0 = the stream the EE is interested in (0xffff none), ch1 the mode; the case in the dispatcher itself updates the load request first
    // (message.cpp), this is image 0x9d88. Returns the first reply word.
    void Driver::poll(uint32_t, uint32_t)
    {
        const uint32_t reply = at(kReplyBuffer);
        const auto put = [&](uint32_t word, uint32_t value) { wr<uint32_t>(reply + word * 4, value); };

        int32_t n = 0;                                    // iVar10: words written for the active streams
        const int32_t count = g<int32_t>(G_channel_count32);
        for (int32_t ch = 0; ch < count; ++ch)
        {
            const uint32_t c = chan(uint32_t(ch));
            if (rd<uint8_t>(c + offsetof(Channel, in_use)) != 1) continue;
            const uint8_t type = rd<uint8_t>(c + offsetof(Channel, type));
            uint32_t v = rd<uint8_t>(c + offsetof(Channel, voice));
            if (type == 0x7e) { if (v != 3) v <<= 10; else v = 0x800; }
            else v <<= 10;
            uint32_t u = rd<uint8_t>(c + offsetof(Channel, unk_poll_flag));
            if (u == 2) u = 0;
            v = v | uint32_t(ch) << 4 | u << 2;
            if (g<int32_t>(G_cd_stream32) == ch) v |= g<uint32_t>(G_cd_flags32);
            put(uint32_t(n + 1), v | rd<uint32_t>(c + offsetof(Channel, envx)) << 16);
            put(uint32_t(n + 2), rd<uint32_t>(c + offsetof(Channel, nax)));
            put(uint32_t(n + 3), rd<uint32_t>(c + offsetof(Channel, file_id)));
            uint32_t w4 = type;
            const uint8_t stage = rd<uint8_t>(c + offsetof(Channel, play_stage));
            if (stage == 0 || stage == 7 || (stage == 1 && type > 1)) w4 |= 0x80000000u;
            put(uint32_t(n + 4), w4);
            put(uint32_t(n + 5), type == 0x7d ? rd<uint32_t>(c + offsetof(Channel, ee_src)) : rd<uint32_t>(c + offsetof(Channel, dst_addr)));
            put(uint32_t(n + 6), rd<uint32_t>(c + offsetof(Channel, seg_end)) - rd<uint32_t>(c + offsetof(Channel, seg_pos_a)));
            put(uint32_t(n + 7), rd<uint32_t>(c + offsetof(Channel, ee_total)));
            if (type == 0x7e && rd<uint8_t>(c + offsetof(Channel, voice)) == 2) wr<uint8_t>(c + offsetof(Channel, voice), 3);
            if (stage == 0 || stage == 7)
                put(uint32_t(n + 8), rd<uint16_t>(at(0x1effc) + uint32_t(rd<uint8_t>(c + offsetof(Channel, voice))) * 2));
            else
                put(uint32_t(n + 8), uint32_t(int32_t(int16_t(rd<uint16_t>(c + offsetof(Channel, pitch))))));
            put(uint32_t(n + 8), rd<uint32_t>(reply + uint32_t(n + 8) * 4) | uint32_t(rd<uint8_t>(c + offsetof(Channel, priority))) << 16);
            n += 9;
            put(uint32_t(n), rd<uint32_t>(c + offsetof(Channel, played_ticks)));
        }
        const uint32_t seq = g<uint32_t>(G_poll_seq32) + 1;
        setg<uint32_t>(G_poll_seq32, seq);
        put(0, uint32_t(n / 9) | g<uint32_t>(G_poll_gen32) << 8);
        put(uint32_t(n + 1), seq);
        uint32_t w = 0xffffffffu;
        if (g<int32_t>(G_load_state32) != 2)
        {
            if ((g<int8_t>(G_notify_on8) == 1 && g<int32_t>(G_notify_state32) != 0x7c) || g<int8_t>(G_notify_on8) == 0) w = g<uint32_t>(G_load_stream32);
        }
        put(uint32_t(n + 2), w);
        put(uint32_t(n + 3), g<int32_t>(G_load_state32) == 0 ? 0u : 1u);
        put(uint32_t(n + 4), g<uint32_t>(G_spu_write32));
        put(uint32_t(n + 5), g<uint32_t>(G_hook_flag32));
        for (uint32_t i = 0; i < 3; ++i)                  // the voice states, 16 voices x 2 bits per word
        {
            uint32_t bits = 0;
            for (uint32_t j = 0; j < 0x10; ++j)
            {
                uint32_t s = rd<uint8_t>(at(0x1ee4c) + i * 0x10 + j);
                if (s == 4) s = 1;
                bits = bits << 2 | s;
            }
            put(uint32_t(n) + i + 6, bits);
        }
        put(uint32_t(n + 9), g<uint32_t>(0x1f184));
        put(uint32_t(n + 10), g<uint32_t>(0x1f188));
        put(uint32_t(n + 11), g<uint32_t>(0x1f18c));
        const uint32_t seg = uint32_t(n) + 0xc;
        for (uint32_t i = 0; i < 9; ++i)
        {
            put(seg + i, rd<uint32_t>(at(0x21cd0) + i * 4));
            put(seg + i + 9, rd<uint32_t>(at(0x22a80) + i * 4));
            put(seg + i + 0x12, rd<uint32_t>(at(0x22ab0) + i * 4));
            put(seg + i + 0x1b, rd<uint32_t>(at(0x22200) + i * 4));
        }
        const uint32_t t = uint32_t(n) + 0x30;
        put(t, g<uint32_t>(0x1f2c8));
        put(t + 1, g<uint32_t>(0x1f2d0));
        put(t + 2, g<uint32_t>(0x1edd0));
        put(t + 3, g<uint32_t>(0x1edb4) * 0x100 + g<uint32_t>(0x1edb0));
        put(t + 4, g<uint32_t>(0x1edac));
        put(t + 5, g<uint32_t>(0x1eda8));
        put(t + 6, g<uint32_t>(0x1f2c4));
        put(t + 7, g<uint32_t>(0x1f214));
        put(t + 8, g<uint32_t>(0x1f260));
        put(t + 9, g<uint32_t>(0x1f2ac));
        put(t + 10, g<uint32_t>(0x1edc8) | g<uint32_t>(0x1edcc) << 1 | uint32_t(g<uint8_t>(0x1ee31)) << 2);
        put(t + 11, g<uint32_t>(0x1f284));
        put(t + 12, rd<uint8_t>(at(0x21d3c)));
        put(t + 13, g<uint32_t>(0x1f1a0));
        put(t + 14, g<uint32_t>(0x1f19c));
        const uint32_t pcm = g<uint32_t>(0x1f1ac);
        put(t + 15, pcm);
        put(t + 16, g<uint32_t>(0x1f1b0));
        put(t + 17, 0);
        put(t + 18, pcm == 0 ? 2u : uint32_t(g<uint8_t>(0x1f1bc)));
        put(t + 17, m_io.sdBlockTransStatus(0, 0) & 0xffffff);
        put(t + 19, uint32_t(count));
        for (int32_t i = 0; i < count; ++i) put(t + 0x14 + uint32_t(i), rd<uint32_t>(chan(uint32_t(i)) + offsetof(Channel, iop_buf)));
        const uint32_t u = t + uint32_t(count > 0 ? count : 0);
        put(u + 0x15, rd<uint8_t>(at(0x221cc)));
        for (uint32_t i = 0; i < 0x30; ++i) put(u + 0x16 + i, rd<uint32_t>(at(0x1f0bc) + i * 4));
        put(u + 0x47, g<uint32_t>(0x1ed28));
        put(u + 0x48, g<uint32_t>(0x1ed2c));
        setg<uint32_t>(G_poll_gen32, (g<uint32_t>(G_poll_gen32) + 1) & 0xff);
        for (uint32_t i = 0; i < 8; ++i) put(u + 0x49 + i, rd<uint32_t>(at(0x1e9b4) + i * 4));
        put(u + 0x51, g<uint32_t>(G_dsp_base32));
        while (g<uint8_t>(G_dsp_busy8) != 0) m_io.delayThread(0x14);
        const uint32_t d = u + 0x52;
        drainDspQueue();
        uint32_t k = 0;                                   // iVar10: words written for the DSP queue
        const uint32_t dspCount = g<uint16_t>(G_dsp_count16);
        if (dspCount != 0)
        {
            const uint32_t table = g<uint32_t>(G_dsp_table32); // UNVERIFIED: not executed by the recorded runs
            for (uint32_t i = 0; i < dspCount; ++i)
            {
                const uint32_t e = table + i * 12; // UNVERIFIED: not executed by the recorded runs
                const uint32_t flags = rd<uint32_t>(e + 8);
                if (int32_t(flags) > 0x7fff)
                {
                    put(d + k + 1, flags & 0x7fff); // UNVERIFIED: not executed by the recorded runs
                    put(d + k + 2, rd<uint32_t>(e));
                    put(d + k + 3, rd<uint32_t>(e + 4));
                    k += 3;
                }
            }
        }
        put(d, uint32_t(int32_t(k) / 3));
        put(d + 1 + k, uint32_t(int32_t(g<int8_t>(G_dsp_mode8))));
        put(d + 2 + k, g<uint32_t>(0x1ee2c));
        put(d + 3 + k, g<uint32_t>(0x1edb8));
        put(d + 4 + k, g<uint32_t>(0x1edbc));
        (void)G_dsp_in_ptr32; (void)G_dsp_src_ptr32; (void)G_dsp_flag8;
    }

    // image 0x2b40: sends the queued DSP blocks (0x400 bytes each, from the IOP buffers at *0x1f20c to the EE addresses at *0x1f210) and marks the table entry. The queue is only filled by the DSP engine
    // (messages 109 to 113), which the game does not use: this has never run in recorded traffic.
    void Driver::drainDspQueue()
    {
        // UNVERIFIED: no recorded poll finds the DSP queue non-empty.
        setg<uint8_t>(0x1ea18, 1);
        const uint32_t n = g<uint16_t>(G_dsp_count16);
        const uint32_t table = g<uint32_t>(G_dsp_table32);
        for (uint32_t i = 0; i < n; ++i)
        {
            const uint32_t eeAddress = rd<uint32_t>(g<uint32_t>(G_dsp_in_ptr32) + i * 4); // UNVERIFIED: not executed by the recorded runs
            const uint32_t e = table + i * 12;
            if (eeAddress == 0 || rd<int32_t>(e + 8) != -1) continue;
            m_io.eeDma(rd<uint32_t>(g<uint32_t>(G_dsp_src_ptr32) + i * 4), eeAddress, 0x400);
            wr<uint32_t>(e + 8, i | 0x8000);
            wr<uint32_t>(e, g<uint32_t>(G_dsp_base32) + i * 0x400);
            wr<uint32_t>(e + 4, eeAddress);
            wr<uint32_t>(g<uint32_t>(G_dsp_in_ptr32) + i * 4, 0);
        }
        setg<uint8_t>(0x1ea18, 0);
    }
}

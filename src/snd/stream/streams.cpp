// MultiStream stream-channel messages (task A5a): PlayStream, StopStream and the buffer / parent / child / append messages.
// Translated from the release module; the function image offsets are in the header. What these do is the message-level part: they set up and tear down the
// channel record; the streamer thread, which reads the record and drives the CD and the SPU (A5b), is not part of this layer.
#include "ga2/snd/stream_driver.h"

#include <cstddef>

namespace ga2::snd::stream
{
    namespace
    {
        constexpr uint32_t G_file_count32 = 0x1ed38;
        constexpr uint32_t G_file_used32 = 0x1ed40;
        constexpr uint32_t G_file_table32 = 0x1f26c;
        constexpr uint32_t G_channel_count32 = 0x1edd4;
        constexpr uint32_t G_ee_write_set8 = 0x1ede1;
        constexpr uint32_t G_ee_write32 = 0x1f260;
        constexpr uint32_t G_load_stream32 = 0x1ee0c;
        constexpr uint32_t G_load_state32 = 0x1ee10;
        constexpr uint32_t G_cd_stream32 = 0x1f27c;
        constexpr uint32_t G_cd_active32 = 0x1ee44;
        constexpr uint32_t G_cd_raw32 = 0x1f2d4;
        constexpr uint32_t G_cd_fd32 = 0x1f2a4;
        constexpr uint32_t G_open_files32 = 0x1ed08;
        constexpr uint32_t G_pcm_buffer32 = 0x1f1ac;
        constexpr uint32_t G_pcm_running8 = 0x1f1bc;
        constexpr uint32_t G_pcm_volume_r32 = 0x1f220;
        constexpr uint32_t G_pcm_volume_l32 = 0x1f270;
        constexpr uint32_t G_pcm_stream32 = 0x1f1b8;
        constexpr uint32_t G_pcm_paused8 = 0x1f1c4;
        constexpr uint32_t G_load_source8 = 0x1f180;
        constexpr uint32_t G_pending_owner8 = 0x21d20;
        constexpr uint32_t G_pending_flag8 = 0x21d21;
    }

    // `abs` is an image offset of channel 0 (as the module's code has it): the same field of channel `ch`
    #define CH(ch, abs) (chan(ch) + ((abs) - kChannelBase))

    // image 0x17240: SOUND_CheckStream
    int32_t Driver::checkStream(int32_t stream)
    {
        if (stream < g<int32_t>(G_channel_count32)) return 0;
        m_io.print(at(0x1d9dc), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        if (g<int32_t>(G_channel_count32) == 0) m_io.print(at(0x1d9f8), 0, 0, 0);
        else m_io.print(at(0x1da10), uint32_t(g<int32_t>(G_channel_count32) - 1), 0, 0);
        m_io.print(at(0x1da34), 0, 0, 0);
        return -1;
    }

    // image 0x1a010: the voice of a channel (the pending one while the stream has not started)
    uint32_t Driver::channelVoice(uint32_t ch)
    {
        if (rd<uint8_t>(CH(ch, 0x2319d)) != 2) return rd<uint8_t>(CH(ch, 0x231a0));
        return rd<uint32_t>(CH(ch, 0x231bc)); // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x968c: copies a file-table entry into a channel (mode 0: the play range of the file; 1, 2: the segment records); true when the file is empty
    bool Driver::loadFileSlot(uint32_t ch, uint32_t slot, uint32_t mode)
    {
        const uint32_t e = g<uint32_t>(G_file_table32) + slot * sizeof(FileEntry);
        if (mode == 0)
        {
            wr<uint32_t>(CH(ch, 0x232a8), rd<uint32_t>(e + offsetof(FileEntry, play_offset)));
            wr<uint32_t>(CH(ch, 0x232ac), rd<uint32_t>(e + offsetof(FileEntry, size)));
            wr<uint32_t>(CH(ch, 0x232b0), rd<uint32_t>(e + offsetof(FileEntry, play_size)));
        }
        else if (mode == 1) // UNVERIFIED: not executed by the recorded runs
        {
            wr<uint32_t>(CH(ch, 0x2317c), rd<uint32_t>(e + offsetof(FileEntry, play_offset))); // UNVERIFIED: not executed by the recorded runs
            wr<uint32_t>(CH(ch, 0x23174), rd<uint32_t>(e + offsetof(FileEntry, play_offset)));
            wr<uint32_t>(CH(ch, 0x232a4), rd<uint32_t>(e + offsetof(FileEntry, play_size)));
            wr<uint32_t>(CH(ch, 0x23178), rd<uint32_t>(e + offsetof(FileEntry, play_size)));
            wr<uint32_t>(CH(ch, 0x23170), rd<uint32_t>(e + offsetof(FileEntry, size)));
        }
        if (mode - 1u < 2u)
        {
            wr<uint32_t>(CH(ch, 0x231ac), rd<uint32_t>(e + offsetof(FileEntry, lsn))); // UNVERIFIED: not executed by the recorded runs
            wr<uint32_t>(CH(ch, 0x231e4), rd<uint32_t>(e + offsetof(FileEntry, media)));
        }
        return rd<uint32_t>(e + offsetof(FileEntry, size)) == 0;
    }

    // image 0x3c54: SOUND_PlayStream. `chVoice`: channel in bits 8..15, voice in bits 0..7; flags bit 15 keeps the voice's volume and pitch.
    uint32_t Driver::playStream(uint32_t chVoice, uint32_t volL, uint32_t volR, uint32_t fileId, uint32_t pitch, uint32_t type, uint32_t flags)
    {
        if (g<uint32_t>(G_file_used32) == 0)
        {
            m_io.print(at(0x1b9c4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1b9e0), 0, 0, 0);
            return 0xffffffffu;
        }
        const uint32_t ch = (chVoice >> 8) & 0xff;
        uint32_t voice = chVoice & 0xff;
        const uint32_t keep = (flags >> 15) & 1;
        if (rd<uint8_t>(CH(ch, 0x232b4)) == 0)
        {
            m_io.print(at(0x1b9f4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1ba10), ch, 0, 0);
            return 0xfffffffeu;
        }
        if (checkStream(int32_t(ch)) != 0)
        {
            m_io.print(at(0x1b9f4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1ba40), ch, 0, 0);
            return 0xfffffffeu;
        }
        stopStream(ch, keep);
        int32_t typeArg = int32_t(type);                       // the value stored in the channel's "type argument" word
        bool setType = true;
        if (type != 0x7f)
        {
            if (type == 0x7e || type == 0x7b)
            {
                wr<uint8_t>(CH(ch, 0x2319e), 0x7e);
                setg<uint8_t>(G_ee_write_set8, 0);
                wr<uint32_t>(CH(ch, 0x23154), g<uint32_t>(G_ee_write32));
                voice = 0;
                if (type == 0x7b) typeArg = 0;
                setType = false;
            }
            else if (type != 0x7d)
            {
                if (type == 2) typeArg = 0;
                else if (type != 3)
                {
                    wr<uint8_t>(CH(ch, 0x2319e), 0);
                    setType = false;
                }
                else typeArg = 1; // UNVERIFIED: not executed by the recorded runs
                if (setType)
                {
                    wr<uint8_t>(CH(ch, 0x2319e), 1); // UNVERIFIED: not executed by the recorded runs
                    setg<uint32_t>(G_pcm_stream32, ch);
                    setType = false;
                }
            }
        }
        if (setType) wr<uint8_t>(CH(ch, 0x2319e), uint8_t(type));
        wr<uint8_t>(CH(ch, 0x2319d), 2);
        wr<uint8_t>(CH(ch, 0x232b5), uint8_t(keep));
        wr<uint8_t>(CH(ch, 0x2327a), 0);
        wr<uint32_t>(CH(ch, 0x231bc), voice);
        wr<uint32_t>(CH(ch, 0x23284), 0);
        if (type - 0x7du > 2u)
        {
            wr<uint16_t>(at(0x1ee7c) + voice * 2, uint16_t(volL));
            wr<uint16_t>(at(0x1eedc) + voice * 2, uint16_t(volR));
        }
        wr<uint32_t>(CH(ch, 0x231c0), fileId);
        wr<uint32_t>(CH(ch, 0x231c8), uint32_t(typeArg));
        wr<uint32_t>(CH(ch, 0x231cc), flags & 0x7fff);
        if (rd<uint8_t>(CH(ch, 0x2319e)) == 0)
        {
            if (keep == 0)
            {
                wr<uint16_t>(CH(ch, 0x231a6), uint16_t(pitch));
                wr<uint16_t>(at(0x1effc) + voice * 2, uint16_t(pitch));
            }
            else wr<uint16_t>(CH(ch, 0x231a6), rd<uint16_t>(at(0x1effc) + voice * 2)); // UNVERIFIED: not executed by the recorded runs
        }
        wr<uint8_t>(CH(ch, 0x232b8), 0);
        wr<uint8_t>(CH(ch, 0x2327b), 0);
        wr<uint8_t>(CH(ch, 0x2327c), 0);
        wr<uint8_t>(CH(ch, 0x2328c), 0);
        wr<uint8_t>(CH(ch, 0x23298), 0);
        wr<uint32_t>(CH(ch, 0x232bc), 0);
        wr<uint32_t>(CH(ch, 0x23280), 0xffffffffu);
        wr<uint32_t>(CH(ch, 0x231e0), 0);
        wr<uint32_t>(CH(ch, 0x23198), 0);
        wr<uint32_t>(CH(ch, 0x23164), rd<uint32_t>(CH(ch, 0x231d4)));
        const uint32_t files = g<uint32_t>(G_file_count32);
        const uint32_t table = g<uint32_t>(G_file_table32);
        int32_t slot = -1;
        for (uint32_t i = 0; i < files; ++i)
            if (rd<uint32_t>(table + i * sizeof(FileEntry)) == fileId) { slot = int32_t(i); break; }
        if (slot < 0)
        {
            m_io.print(at(0x1ba70), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1ba90), fileId, 0, 0);
        }
        else
        {
            if (!loadFileSlot(ch, uint32_t(slot), 0))
            {
                if (rd<uint8_t>(CH(ch, 0x2319e)) == 0)
                {
                    wr<uint8_t>(at(0x1ee4c) + voice, 2);
                    wr<uint32_t>(at(0x1ef3c) + voice * 4, 0);
                    wr<uint8_t>(at(0x22230) + voice, 0);
                }
                wr<uint8_t>(CH(ch, 0x232e0), 1);
                const uint8_t source = g<uint8_t>(G_load_source8);
                wr<uint16_t>(CH(ch, 0x232da), 0);
                wr<uint8_t>(CH(ch, 0x232e8), 0);
                wr<uint8_t>(CH(ch, 0x232e9), 0x80);
                wr<uint8_t>(CH(ch, 0x232f0), 0);
                wr<uint8_t>(CH(ch, 0x2319c), 1);
                wr<uint32_t>(CH(ch, 0x232e4), 0);
                wr<uint8_t>(CH(ch, 0x232b6), source);
                return ch;
            }
            m_io.print(at(0x1ba70), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1baac), 0, 0, 0);
        }
        wr<uint8_t>(CH(ch, 0x2319c), 0); // UNVERIFIED: not executed by the recorded runs
        return 0xffffffffu;
    }

    // image 0x11120: SOUND_StopStream(id, flag): id 0..0x3f is a stream, id >= 0x40 is the stream of the voice (id & 0x3f); a MIB parent stops its children too
    void Driver::stopStream(uint32_t id, uint32_t flag)
    {
        uint32_t stream = id;
        if (int32_t(id) > 0x3f)
        {
            stream = 0xffffffffu; // UNVERIFIED: not executed by the recorded runs
            const int32_t count = g<int32_t>(G_channel_count32);
            for (int32_t i = 0; i < count; ++i)
            {
                const uint32_t c = chan(uint32_t(i)); // UNVERIFIED: not executed by the recorded runs
                if (rd<uint8_t>(c + offsetof(Channel, in_use)) == 1)
                {
                    const uint32_t v = rd<uint8_t>(c + offsetof(Channel, play_stage)) == 2 ? rd<uint32_t>(c + offsetof(Channel, voice_alt)) // UNVERIFIED: not executed by the recorded runs
                                                                                          : uint32_t(rd<uint8_t>(c + offsetof(Channel, voice)));
                    if (v == (id & 0x3f) && rd<uint8_t>(c + offsetof(Channel, type)) == 0) { stream = uint32_t(i); break; }
                }
            }
        }
        if (int32_t(stream) < 0) return;
        if (rd<uint32_t>(chan(stream) + offsetof(Channel, il_link)) == stream)
        {
            const int32_t count = g<int32_t>(G_channel_count32);
            for (int32_t i = 0; i < count; ++i)
                if (stream == rd<uint32_t>(chan(uint32_t(i)) + offsetof(Channel, il_link))) stopChannel(uint32_t(i), flag);
        }
        else stopChannel(stream, flag);
    }

    // image 0x3864: stops one channel (flag 0: also silences and releases its voices)
    void Driver::stopChannel(uint32_t ch, uint32_t flag)
    {
        if (rd<uint8_t>(CH(ch, 0x2319c)) == 0) return;
        if (g<uint32_t>(G_load_stream32) == ch)
        {
            setg<uint32_t>(G_load_stream32, 0xffffffffu); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_load_state32, 0);
        }
        if (g<uint32_t>(G_cd_stream32) == ch && g<int32_t>(G_cd_active32) != 0 && g<int32_t>(G_cd_raw32) == 0 &&
            rd<uint8_t>(g<uint32_t>(G_file_table32) + rd<uint32_t>(CH(ch, 0x233b0)) * sizeof(FileEntry) + offsetof(FileEntry, is_open)) == 0) // UNVERIFIED: not executed by the recorded runs
        {
            m_io.ioClose(g<int32_t>(G_cd_fd32)); // UNVERIFIED: not executed by the recorded runs
            setg<int32_t>(G_open_files32, g<int32_t>(G_open_files32) - 1);
        }
        const uint32_t voice = channelVoice(ch);
        if (rd<uint8_t>(at(G_pending_flag8)) == 1 && rd<uint8_t>(at(G_pending_owner8)) == ch) wr<uint8_t>(at(G_pending_flag8), 0);
        wr<uint32_t>(CH(ch, 0x23280), 0xffffffffu);
        wr<uint8_t>(CH(ch, 0x233cc), 0);
        wr<uint8_t>(CH(ch, 0x233b4), 0);
        wr<uint32_t>(CH(ch, 0x233c0), 0);
        wr<uint8_t>(CH(ch, 0x23314), 0);
        wr<uint8_t>(CH(ch, 0x23315), 0);
        wr<uint8_t>(CH(ch, 0x2319c), 0);
        wr<uint8_t>(CH(ch, 0x2327b), 0);
        wr<uint8_t>(CH(ch, 0x2319d), 3);
        wr<uint8_t>(CH(ch, 0x2328c), 0);
        wr<uint8_t>(CH(ch, 0x23298), 0);
        wr<uint32_t>(CH(ch, 0x231e0), 0);
        wr<uint32_t>(CH(ch, 0x233a0), 0);
        const uint8_t type = rd<uint8_t>(CH(ch, 0x2319e));
        if (type == 0)
        {
            wr<uint32_t>(at(0x1ef3c) + voice * 4, 0);
            if (flag == 0)
            {
                wr<uint16_t>(at(0x1f05c) + voice * 2, 0);
                setPitchOfVoice(voice, 0);
                const uint32_t inCore = voiceInCore(int32_t(voice)), core = voiceCore(int32_t(voice));
                if (rd<uint16_t>(CH(ch, 0x232da)) != 0)
                {
                    for (uint32_t i = 0; i < rd<uint16_t>(CH(ch, 0x232da)); ++i) // UNVERIFIED: not executed by the recorded runs
                    {
                        const uint32_t extra = rd<uint16_t>(CH(ch, 0x232c8) + i * 2); // UNVERIFIED: not executed by the recorded runs
                        wr<uint8_t>(at(0x1ee4c) + extra, 0);
                        const uint32_t xi = voiceInCore(int32_t(extra)), xc = voiceCore(int32_t(extra));
                        m_io.waitSema(g<int32_t>(0x1ed0c));
                        m_io.sdSetSwitch((xc & 0xffff) | 0x1600, 1u << (xi & 0x1f));
                        m_io.sdSetParam(((xc | xi << 1) & 0xffff) | 0x400, 0x1fc0);
                        m_io.delayThread(0x28);
                        m_io.signalSema(g<int32_t>(0x1ed0c));
                    }
                    wr<uint16_t>(CH(ch, 0x232da), 0); // UNVERIFIED: not executed by the recorded runs
                }
                m_io.waitSema(g<int32_t>(0x1ed0c));   // the SPU rights semaphore (A5b: the semaphore calls are compared in the streamer's passes)
                m_io.sdSetSwitch((core & 0xffff) | 0x1600, 1u << (inCore & 0x1f));
                m_io.sdSetParam(((core | inCore << 1) & 0xffff) | 0x400, 0x1fc0);
                wr<uint8_t>(at(0x1ee4c) + voice, 0);
                m_io.delayThread(0x28);
                m_io.signalSema(g<int32_t>(0x1ed0c));
            }
        }
        else if (type == 1) // UNVERIFIED: not executed by the recorded runs
        {
            // image 0x18390: SOUND_StopPCM  // UNVERIFIED: no recorded stream is a PCM stream that is stopped
            if (g<uint32_t>(G_pcm_buffer32) == 0) // UNVERIFIED: not executed by the recorded runs
            {
                m_io.print(at(0x1e468), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1e400), 0, 0, 0);
            }
            else
            {
                if (g<uint8_t>(G_pcm_running8) != 0) // UNVERIFIED: not executed by the recorded runs
                {
                    m_io.sdSetParam(0xf80, 0); // UNVERIFIED: not executed by the recorded runs
                    m_io.sdSetParam(0x1080, 0);
                }
                setg<uint32_t>(G_pcm_volume_l32, 0); // UNVERIFIED: not executed by the recorded runs
                setg<uint32_t>(G_pcm_volume_r32, 0);
                setg<uint8_t>(G_pcm_running8, 0);
                setg<uint32_t>(G_pcm_stream32, 0xffffffffu);
                setg<uint8_t>(G_pcm_paused8, 0);
                m_io.sdBlockTrans(0, 2, 0, 0, 0);
            }
        }
    }

    // image 0x979c: SOUND_AllocateStreamBuffer(stream, spu_addr, size): the IOP buffer of a stream, from the heap
    void Driver::allocStreamBuffer(uint32_t ch, uint32_t spuAddress, uint32_t size)
    {
        if (rd<uint8_t>(CH(ch, 0x232b4)) != 0)
        {
            m_io.print(at(0x1c33c), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1c308), ch, 0, 0);
            return;
        }
        if (size != 0)
        {
            const uint32_t block = m_io.allocSysMemory(0, size, 0);
            wr<uint32_t>(CH(ch, 0x23158), block);
            if (rd<uint32_t>(CH(ch, 0x23158)) == 0)
            {
                m_io.print(at(0x1c33c), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1c360), size, 0, 0);
                return;
            }
            wr<uint8_t>(CH(ch, 0x232b4), 1);
            wr<uint32_t>(CH(ch, 0x2315c), rd<uint32_t>(CH(ch, 0x23158)));
        }
        wr<uint32_t>(CH(ch, 0x231d8), size);
        wr<uint32_t>(CH(ch, 0x231d0), size);
        wr<uint32_t>(CH(ch, 0x231d4), size >> 1);
        wr<uint32_t>(CH(ch, 0x231dc), spuAddress);
        wr<uint32_t>(CH(ch, 0x23384), size);
    }

    // image 0x9908: SOUND_ResizeSPUBuffer(stream, size)
    void Driver::resizeSpuBuffer(uint32_t ch, uint32_t size)
    {
        if (checkStream(int32_t(ch)) != 0)
        {
            m_io.print(at(0x1c390), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1c3b0), ch, 0, 0);
            return;
        }
        if (rd<uint32_t>(CH(ch, 0x231d0)) < size)
        {
            m_io.print(at(0x1c390), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1c3cc), size, rd<uint32_t>(CH(ch, 0x231d4)), 0);
        }
        else if (rd<uint8_t>(CH(ch, 0x2327b)) == 0)
        {
            if (rd<uint8_t>(CH(ch, 0x2319c)) == 1 && rd<uint8_t>(CH(ch, 0x2319e)) == 0) stopStream(ch, 0);
            wr<uint32_t>(CH(ch, 0x23384), size == 0 ? rd<uint32_t>(CH(ch, 0x231d0)) : size);
        }
        else
        {
            m_io.print(at(0x1c390), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1c3fc), ch, 0, 0);
            m_io.print(at(0x1c424), 0, 0, 0);
        }
    }

    // image 0x9a94: Stream_ResizeStreamBuffer(stream, size)
    void Driver::resizeStreamBuffer(uint32_t ch, uint32_t size)
    {
        if (rd<uint8_t>(CH(ch, 0x232b4)) == 0)
        {
            m_io.print(at(0x1c45c), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1c4c4), ch, 0, 0);
        }
        else if (rd<uint32_t>(CH(ch, 0x231d8)) < size)
        {
            m_io.print(at(0x1c45c), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1c480), size, ch, rd<uint32_t>(CH(ch, 0x231d8)));
        }
        else if (size != rd<uint32_t>(CH(ch, 0x231d0)))
        {
            stopStream(ch, 0);
            if (size == 0) size = rd<uint32_t>(CH(ch, 0x231d8));
            wr<uint32_t>(CH(ch, 0x231d0), size);
            wr<uint32_t>(CH(ch, 0x231d4), size >> 1);
            if (size < rd<uint32_t>(CH(ch, 0x23384))) wr<uint32_t>(CH(ch, 0x23384), size);
        }
    }

    // image 0x11fc4: SOUND_SetStreamParent(stream, track, track_size): makes the stream the parent of a multi-track (MIB) group
    void Driver::setStreamParent(int32_t ch, int32_t track, uint32_t size)
    {
        if (checkStream(ch) != 0)
        {
            m_io.print(at(0x1dba0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d62c), uint32_t(ch), 0, 0);
            return;
        }
        const uint32_t c = uint32_t(ch);
        if (rd<uint8_t>(CH(c, 0x232b4)) == 0)
        {
            m_io.print(at(0x1dbc8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1dbec), c, 0, 0);
            m_io.print(at(0x1dc1c), 0, 0, 0);
            return;
        }
        if (rd<uint8_t>(CH(c, 0x2319c)) == 0)
        {
            m_io.print(at(0x1dbc8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1da9c), c, 0, 0);
            m_io.print(at(0x1dab8), 0, 0, 0);
            return;
        }
        if (rd<uint8_t>(CH(c, 0x2327b)) == 2)
        {
            m_io.print(at(0x1dbc8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1dc54), c, 0, 0);
            return;
        }
        if (rd<uint8_t>(CH(c, 0x2319e)) != 0)
        {
            m_io.print(at(0x1dbc8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1dc94), 0, 0, 0);
            m_io.print(at(0x1dcc0), 0, 0, 0);
            return;
        }
        const int32_t offset = int32_t(size) * track;
        if (rd<uint8_t>(CH(c, 0x2328c)) != 0)
        {
            m_io.print(at(0x1dbc8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1dcfc), 0, 0, 0);
            m_io.print(at(0x1dd14), 0, 0, 0);
            return;
        }
        if (rd<uint32_t>(CH(c, 0x231d0)) < uint32_t(offset) + size)
        {
            m_io.print(at(0x1dbc8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d7e8), c, 0, 0);
            m_io.print(at(0x1d810), rd<uint32_t>(CH(c, 0x231d0)), 0, 0);
            m_io.print(at(0x1d828), uint32_t(offset), uint32_t(track), 0);
            m_io.print(at(0x1d850), size, 0, 0);
            return;
        }
        setg<uint32_t>(0x1ee04, 1);
        wr<uint8_t>(CH(c, 0x2327b), 1);
        wr<uint32_t>(CH(c, 0x23280), c);
        wr<uint32_t>(CH(c, 0x23284), uint32_t(offset));
        wr<uint32_t>(CH(c, 0x23288), size);
        wr<uint32_t>(CH(c, 0x23164), size);
        wr<uint32_t>(CH(c, 0x233a8), 1);
        wr<uint32_t>(CH(c, 0x233ac), 1);
        if (size < rd<uint32_t>(CH(c, 0x23384)))
        {
            m_io.print(at(0x1dd38), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1dd60), c, rd<uint32_t>(CH(c, 0x23384)), size);
            m_io.print(at(0x1ddb0), c, size, 0);
            m_io.print(at(0x1dde0), 0, 0, 0);
            wr<uint32_t>(CH(c, 0x23384), size);
        }
        setg<uint32_t>(0x1ee04, 0);
    }

    // image 0xf94c: SOUND_SetStreamChild_Int(child << 8 | parent, voice, track, vol_l, vol_r, spu_addr)
    void Driver::setStreamChild(uint32_t childAndParent, int32_t voice, int32_t track, uint32_t volL, uint32_t volR, uint32_t spuAddress)
    {
        const int32_t child = int32_t(childAndParent) >> 8;
        const uint32_t parent = childAndParent & 0xff;
        if (checkStream(child) != 0)
        {
            m_io.print(at(0x1d5e4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d60c), uint32_t(child), 0, 0);
            return;
        }
        if (checkStream(int32_t(parent)) != 0)
        {
            m_io.print(at(0x1d5e4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d62c), parent, 0, 0);
            return;
        }
        if (rd<uint8_t>(CH(parent, 0x2319c)) == 0)
        {
            m_io.print(at(0x1d5e4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d650), parent, 0, 0);
            return;
        }
        if (rd<uint8_t>(CH(parent, 0x2327b)) != 1)
        {
            m_io.print(at(0x1d5e4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d674), parent, 0, 0);
            m_io.print(at(0x1d6a4), 0, 0, 0);
            return;
        }
        if (rd<uint8_t>(CH(parent, 0x2328c)) != 0)
        {
            m_io.print(at(0x1d5e4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            for (const uint32_t s : {0x1d6dc, 0x1d700, 0x1d734, 0x1d764, 0x1d798}) m_io.print(at(s), 0, 0, 0);
            return;
        }
        const uint32_t trackSize = rd<uint32_t>(CH(parent, 0x23288));
        if (rd<uint32_t>(CH(parent, 0x231d0)) < trackSize * uint32_t(track) + trackSize)
        {
            m_io.print(at(0x1d7c4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d7e8), uint32_t(child), 0, 0);
            m_io.print(at(0x1d810), rd<uint32_t>(CH(parent, 0x231d0)), 0, 0);
            m_io.print(at(0x1d828), trackSize * uint32_t(track), uint32_t(track), 0);
            m_io.print(at(0x1d850), trackSize, 0, 0);
            return;
        }
        const uint32_t k = uint32_t(child);
        setg<uint32_t>(0x1ee04, 1);
        stopStream(k, 0);
        wr<uint32_t>(CH(k, 0x231c8), rd<uint32_t>(CH(parent, 0x231c8)));
        wr<uint32_t>(CH(k, 0x231c0), rd<uint32_t>(CH(parent, 0x231c0)));
        wr<uint32_t>(CH(k, 0x23158), rd<uint32_t>(CH(parent, 0x23158)));
        wr<uint32_t>(CH(k, 0x231cc), rd<uint32_t>(CH(parent, 0x231cc)));
        wr<uint32_t>(CH(k, 0x231bc), uint32_t(voice));
        wr<uint16_t>(at(0x1ee7c) + uint32_t(voice) * 2, uint16_t(volL));
        wr<uint16_t>(at(0x1eedc) + uint32_t(voice) * 2, uint16_t(volR));
        if (spuAddress == 0)
        {
            if (rd<uint32_t>(CH(k, 0x2315c)) == 0) // UNVERIFIED: not executed by the recorded runs
            {
                m_io.print(at(0x1d5e4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1d870), 0, 0, 0);
                setg<uint32_t>(0x1ee04, 0);
                return;
            }
            wr<uint32_t>(CH(k, 0x23154), rd<uint32_t>(CH(k, 0x231dc))); // UNVERIFIED: not executed by the recorded runs
        }
        else wr<uint32_t>(CH(k, 0x23154), spuAddress);
        wr<uint32_t>(CH(k, 0x231d0), rd<uint32_t>(CH(parent, 0x231d0)));
        const uint32_t half = rd<uint32_t>(CH(parent, 0x231d4));
        wr<uint8_t>(CH(k, 0x232b8), 0);
        wr<uint32_t>(CH(k, 0x232bc), 0);
        wr<uint32_t>(CH(k, 0x231d4), half);
        wr<uint16_t>(CH(k, 0x231a6), rd<uint16_t>(CH(parent, 0x231a6)));
        wr<uint16_t>(at(0x1effc) + uint32_t(voice) * 2, rd<uint16_t>(CH(parent, 0x231a6)));
        wr<uint8_t>(CH(k, 0x2319d), 2);
        wr<uint8_t>(CH(k, 0x2319e), 0);
        wr<uint8_t>(CH(k, 0x2327b), 2);
        wr<uint8_t>(CH(k, 0x2327c), 0);
        wr<uint32_t>(CH(k, 0x23280), parent);
        wr<uint32_t>(CH(k, 0x23284), uint32_t(track) * rd<uint32_t>(CH(parent, 0x23288)));
        wr<uint32_t>(CH(k, 0x23288), rd<uint32_t>(CH(parent, 0x23288)));
        wr<uint32_t>(CH(k, 0x23164), rd<uint32_t>(CH(parent, 0x23288)));
        wr<uint32_t>(CH(k, 0x23384), rd<uint32_t>(CH(parent, 0x23384)));
        const uint8_t priority = rd<uint8_t>(CH(parent, 0x232e9));
        wr<uint32_t>(CH(k, 0x232ec), 0xffffffffu);
        wr<uint8_t>(CH(k, 0x232e9), priority);
        wr<uint8_t>(at(0x1ee4c) + uint32_t(voice), 2);
        wr<uint8_t>(at(0x22230) + uint32_t(voice), 0);
        wr<uint8_t>(CH(k, 0x2319c), 1);
        setg<uint32_t>(0x1ee04, 0);
    }

    // image 0x491c: SOUND_AppendStream(stream, file_id, flag): flag 0 = switch to the file now, 1 = at the loop point
    int32_t Driver::appendStream(int32_t ch, int32_t fileId, int32_t flag)
    {
        const uint32_t c = uint32_t(ch);
        if (rd<uint8_t>(CH(c, 0x2319c)) != 1)
        {
            m_io.print(at(0x1bd00), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1bd24), 0, 0, 0);
            return -1;
        }
        const uint32_t files = g<uint32_t>(G_file_count32);
        const uint32_t table = g<uint32_t>(G_file_table32);
        int32_t slot = -1;
        for (uint32_t i = 0; i < files; ++i)
            if (rd<int32_t>(table + i * sizeof(FileEntry)) == fileId) { slot = int32_t(i); break; }
        if (slot < 0)
        {
            m_io.print(at(0x1bd00), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1ba90), uint32_t(fileId), 0, 0);
            return -1;
        }
        const uint32_t e = table + uint32_t(slot) * sizeof(FileEntry);
        const uint32_t playOffset = rd<uint32_t>(e + offsetof(FileEntry, play_offset)), size = rd<uint32_t>(e + offsetof(FileEntry, size)),
                       playSize = rd<uint32_t>(e + offsetof(FileEntry, play_size));
        if (flag == 1)
        {
            wr<uint32_t>(CH(c, 0x23184), playOffset);
            wr<uint32_t>(CH(c, 0x23194), playSize);
            wr<uint32_t>(CH(c, 0x23190), uint32_t(fileId));
            wr<uint32_t>(CH(c, 0x2318c), playOffset);
            wr<uint32_t>(CH(c, 0x23188), playSize);
            wr<uint32_t>(CH(c, 0x23180), size);
            wr<uint8_t>(CH(c, 0x233cc), 1);
            return 0;
        }
        if (flag == 0) // UNVERIFIED: not executed by the recorded runs
        {
            loadFileSlot(c, uint32_t(slot), 2); // UNVERIFIED: not executed by the recorded runs
            wr<uint32_t>(CH(c, 0x2317c), playOffset);
            wr<uint32_t>(CH(c, 0x23178), playSize);
            wr<uint32_t>(CH(c, 0x23170), size);
            wr<uint32_t>(CH(c, 0x231a8), uint32_t(fileId));
            wr<uint16_t>(CH(c, 0x23278), 0);
            wr<uint32_t>(CH(c, 0x231e8), uint32_t(fileId));
            wr<uint32_t>(CH(c, 0x2320c), playOffset);
            wr<uint32_t>(CH(c, 0x23254), playSize);
            wr<uint32_t>(CH(c, 0x23230), size);
            return 0;
        }
        m_io.print(at(0x1bd00), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        m_io.print(at(0x1bd50), uint32_t(flag), 0, 0);
        m_io.print(at(0x1bd68), 0, 1, 0);
        return -1;
    }

    // images 0x199c8 (where 0) and 0x19a58 (where 1): the end offset of the multi-track group the stream belongs to
    void Driver::setMibEndOffset(int32_t ch, uint32_t offset, uint32_t where)
    {
        const int32_t parent = rd<int32_t>(CH(uint32_t(ch), 0x23280));
        if (parent == -1)
        {
            m_io.print(at(where == 0 ? 0x1e5cc : 0x1e658), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1e5e4), uint32_t(ch), 0, 0);
            m_io.print(at(0x1e610), 0, 0, 0);
            return;
        }
        wr<uint32_t>(CH(uint32_t(parent), where == 0 ? 0x233a8 : 0x233ac), offset);
    }
}

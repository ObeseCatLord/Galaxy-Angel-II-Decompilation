// MultiStream RPC entry and message dispatcher (task A5a). Translated from image 0x15e34 (the RPC function) and 0xc4b8 (the dispatcher) of the release module.
// Verified against recorded traffic by ga2d_strm_replay (docs/snd/STREAM.md section 9).
#include "ga2/snd/stream_driver.h"

#include <cstddef>
#include <cstring>

namespace ga2::snd::stream
{
    namespace
    {
        constexpr uint32_t G_cmd_running32 = 0x1ee08;     // set while the EE's message buffer is being processed
        constexpr uint32_t G_dsp_busy8 = 0x1e9b1;
        constexpr uint32_t G_stream_running32 = 0x1ed30;  // the streamer thread is mid-pass
        constexpr uint32_t G_rpc_asleep32 = 0x1ed34;      // the dispatcher waits for it
        constexpr uint32_t G_stream_lock32 = 0x1ee04;     // F_18934 / F_18924 (set / cleared around PlayStream)
        constexpr uint32_t G_channel_count32 = 0x1edd4;
        constexpr uint32_t G_spu_write32 = 0x1eddc;       // load address of type 0x7f
        constexpr uint32_t G_spu_write_set8 = 0x1ede0;
        constexpr uint32_t G_ee_write_set8 = 0x1ede1;
        constexpr uint32_t G_ee_write32 = 0x1f260;        // load address of type 0x7e
        constexpr uint32_t G_load_stream32 = 0x1ee0c;
        constexpr uint32_t G_load_state32 = 0x1ee10;
        constexpr uint32_t G_load_request32 = 0x1ee18;
        constexpr uint32_t G_load_value32 = 0x1edd8;
        constexpr uint32_t G_notify_on8 = 0x1f1c6;
        constexpr uint32_t G_kon_pending32 = 0x1f190;     // u32[2]: key-on bits to flush per core at the end of a call
        constexpr uint32_t G_sema_dma_done32 = 0x1ed10;
        constexpr uint32_t G_sema_spu32 = 0x1ed0c;
    }

    // image 0x15e34: the RPC function of server 0x12345 (the SIF layer has copied the request to base + kRequestBuffer); fno 0 only.
    uint32_t Driver::message()
    {
        m_unsupported.clear();
        const uint32_t buffer = at(kRequestBuffer);
        // image 0xc4b8
        setg<uint32_t>(G_cmd_running32, 1);
        while (g<uint8_t>(G_dsp_busy8) != 0) m_io.delayThread(0x14);
        if (g<uint32_t>(G_stream_running32) != 0)
        {
            setg<uint32_t>(G_rpc_asleep32, 1);
            // the real module sleeps here until the streamer thread has finished its pass; the host has no streamer, the state is what the caller fed
        }
        const int16_t version = rd<int16_t>(buffer);
        if (version != int16_t(kVersion))
        {
            // 0x1c6fc, 0x1c720, 0x1c734, 0x1c758 (EE version, major and minor), 0x1c770 (7, 2), then one of the two "older than" lines, then 0x1c6fc
            m_io.print(at(0x1c6fc), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1c720), 0, 0, 0);
            m_io.print(at(0x1c734), 0, 0, 0);
            m_io.print(at(0x1c758), uint32_t(int32_t(version) / 10), uint32_t(int32_t(version) % 10), 0);
            m_io.print(at(0x1c770), 7, 2, 0);
            m_io.print(at(version > 0x48 ? 0x1c788 : 0x1c7b8), 0, 0, 0);
            m_io.print(at(0x1c6fc), 0, 0, 0);
            return at(kReplyBuffer);
        }
        const int32_t count = rd<int16_t>(buffer + 2);
        uint32_t p = buffer + 4;
        for (int32_t i = 0; i < count; ++i)
        {
            const int32_t id = int16_t(rd<uint16_t>(p));
            const int32_t nwords = int16_t(rd<uint16_t>(p + 2));
            p += 4;
            for (int32_t j = 0; j < nwords; ++j, p += 2)
                if (j < int32_t(sizeof(m_args) / sizeof(m_args[0]))) m_args[j] = rd<uint16_t>(p);
            if (!handleMessage(id, m_args)) m_unsupported.push_back(id);
        }
        // the key-on bits queued by the handlers, flushed per core
        for (uint32_t core = 0; core < 2; ++core)
        {
            const uint32_t bits = g<uint32_t>(G_kon_pending32 + core * 4);
            if (bits != 0)
            {
                m_io.waitSema(g<int32_t>(0x1ed0c)); // UNVERIFIED: not executed by the recorded runs
                m_io.sdSetSwitch((core & 0xffff) | 0x1500, bits); // UNVERIFIED: not executed by the recorded runs
                setg<uint32_t>(G_kon_pending32 + core * 4, 0);
                m_io.delayThread(0x28);
                m_io.signalSema(g<int32_t>(0x1ed0c));
            }
        }
        setg<uint32_t>(G_cmd_running32, 0);
        m_io.signalSema(g<int32_t>(0x1edf8));              // wakes the streamer thread (the semaphore of its loop)
        return at(kReplyBuffer);
    }

    // The cases of the dispatcher's switch. `w` are the message's u16 words (words beyond the message's own are the previous message's, as in the module's stack).
    // Returns false for a message id the host has not translated (the module's handler is not run; STREAM.md section 4 lists which).
    bool Driver::handleMessage(int id, const uint16_t *w)
    {
        switch (id)
        {
        case Msg_PlayStream:                                   // case 1
            setg<uint32_t>(G_stream_lock32, 1);                // F_18934
            playStream(w[2], w[3], w[4], argU32(w, 0), w[5], w[6], w[7]);
            setg<uint32_t>(G_stream_lock32, 0);                // F_18924
            return true;
        case Msg_SetVoiceVolume:                               // case 2
        {
            const uint32_t voice = w[0];
            const uint32_t sel = voiceCore(int32_t(voice)) | voiceInCore(int32_t(voice)) << 1;
            wr<uint16_t>(at(0x1ee7c) + voice * 2, w[1]);
            wr<uint16_t>(at(0x1eedc) + voice * 2, w[2]);
            wr<uint8_t>(at(0x21d48) + voice * 0x18, 0);        // F_19834: cancel the volume slide of the voice
            wr<uint8_t>(at(0x21d54) + voice * 0x18, 0);
            m_io.sdSetParam(sel & 0xffff, w[1]);
            m_io.sdSetParam((sel | 0x100) & 0xffff, w[2]);
            const int32_t n = g<int32_t>(G_channel_count32);
            for (int32_t i = 0; i < n; ++i)
            {
                const uint32_t c = chan(uint32_t(i));
                if (rd<uint8_t>(c + offsetof(Channel, in_use)) == 1 && voice == rd<uint8_t>(c + offsetof(Channel, voice)) &&
                    rd<uint8_t>(c + offsetof(Channel, type)) == 0)
                {
                    wr<uint16_t>(c + offsetof(Channel, vol_l), w[1]);
                    wr<uint16_t>(c + offsetof(Channel, vol_r), w[2]);
                }
            }
            return true;
        }
        case Msg_SetVoicePitch:                                // case 3 // UNVERIFIED: not executed by the recorded runs
        {
            const uint32_t sel = voiceCore(int32_t(w[0])) | voiceInCore(int32_t(w[0])) << 1; // UNVERIFIED: not executed by the recorded runs
            m_io.sdSetParam((sel | 0x200) & 0xffff, w[1]);
            wr<uint16_t>(at(0x1effc) + uint32_t(w[0]) * 2, w[1]);
            return true;
        }
        case Msg_KeyOffVoice:                                  // case 4 // UNVERIFIED: not executed by the recorded runs
        {
            uint32_t v, offset; // UNVERIFIED: not executed by the recorded runs
            if (w[0] > 0x17)
            {
                v = w[0] - 0x18u; // UNVERIFIED: not executed by the recorded runs
                setg<uint32_t>(0x1f194, g<uint32_t>(0x1f194) & ~(1u << (v & 0x1f)));
                offset = 4;
            }
            else { v = w[0]; offset = 0; } // UNVERIFIED: not executed by the recorded runs
            const uint32_t core = w[0] > 0x17 ? 1 : 0;
            const uint32_t bit = 1u << (v & 0x1f);
            setg<uint32_t>(G_kon_pending32 + offset, g<uint32_t>(G_kon_pending32 + offset) & ~bit);
            m_io.waitSema(g<int32_t>(0x1ed0c));                // the SPU rights semaphore around the key off (A5b: the semaphore calls are compared in the streamer's passes)
            m_io.sdSetSwitch(core | 0x1600, bit);              // key off (the module takes the SPU semaphore around it and waits 40 us)
            m_io.delayThread(0x28);
            m_io.signalSema(g<int32_t>(0x1ed0c));
            const int16_t envx = int16_t(m_io.sdGetParam(core | (v & 0x7fff) << 1 | 0x500));
            if (envx == 0)
            {
                wr<uint8_t>(at(0x1ee4c) + w[0], 0); // UNVERIFIED: not executed by the recorded runs
                wr<uint32_t>(at(0x1ef3c) + uint32_t(w[0]) * 4, 0);
            }
            return true; // UNVERIFIED: not executed by the recorded runs
        }
        case Msg_StopStream:                                   // case 5
            stopStream(w[0], 0);
            return true;
        case Msg_InitSpu:                                      // case 7
            initSpu();
            return true;
        case Msg_Poll:                                         // case 9
        {
            bool skip = false;
            if (g<int8_t>(G_notify_on8) == 1)
            {
                const uint32_t loading = g<uint32_t>(G_load_stream32);
                if (w[0] == 0xffff || loading != w[0]) skip = true;
                else if (rd<int8_t>(chan(loading) + offsetof(Channel, ee_flag)) == 1 && rd<uint8_t>(chan(loading) + offsetof(Channel, no_ee_xfer)) == 0) skip = true; // UNVERIFIED: not executed by the recorded runs
            }
            if (!skip && g<int32_t>(G_load_state32) != 2)
            {
                setg<uint32_t>(G_load_request32, w[0]); // UNVERIFIED: not executed by the recorded runs
                if (g<uint32_t>(G_load_request32) != 0xffff)
                {
                    setg<uint32_t>(G_load_value32, w[1]); // UNVERIFIED: not executed by the recorded runs
                    setg<int32_t>(G_load_state32, 2);
                }
            }
            poll(w[0], w[1]);
            return true;
        }
        case Msg_PauseAll:                                     // case 10
            pauseAll();
            return true;
        case Msg_ResumeAll:                                    // case 11
            resumeAll();
            return true;
        case Msg_InitStreams:                                  // case 12
            initStreams(w[0], w[1], w[2], w[3]);
            return true;
        case Msg_AllocateStreamBuffer:                         // case 13
            allocStreamBuffer(w[0], argU32(w, 1), argU32(w, 3));
            return true;
        case Msg_SetSpuWriteAddress:                           // case 14 // UNVERIFIED: not executed by the recorded runs
            setg<uint8_t>(G_spu_write_set8, 1);
            setg<uint32_t>(G_spu_write32, argU32(w, 0));
            return true;
        case Msg_CloseStreamBuffer:                            // case 15
        {
            const uint32_t c = chan(w[0]); // UNVERIFIED: not executed by the recorded runs
            if (rd<uint8_t>(c + offsetof(Channel, buf_owner)) == 0)
            {
                m_io.print(at(0x1c6c0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1c6e0), w[0], 0, 0);
                return true;
            }
            stopStream(w[0], 0); // UNVERIFIED: not executed by the recorded runs
            if (rd<uint8_t>(c + offsetof(Channel, buf_owner)) == 1) m_io.freeSysMemory(rd<uint32_t>(c + offsetof(Channel, iop_buf_alloc)));
            wr<uint32_t>(c + offsetof(Channel, iop_buf), 0);
            wr<uint32_t>(c + offsetof(Channel, iop_buf_alloc), 0);
            wr<uint8_t>(c + offsetof(Channel, buf_owner), 0);
            return true;
        }
        case Msg_SetMaxStreamLimit:                            // case 16
            if (w[0] < 0x30) setg<uint32_t>(G_channel_count32, w[0]);
            return true;
        case Msg_SetReverb:                                    // case 19
            if (w[1] == 0) resetReverb(w[0]);
            else setReverb(w[0], w[1], w[2], w[3], w[4], w[5]);
            return true;
        case Msg_ResetReverb:                                  // case 20
            resetReverb(w[0]);
            return true;
        case Msg_VoiceReverbOn:                                // case 24
            voiceReverb(w[0], true);
            return true;
        case Msg_VoiceReverbOff:                               // case 25
            voiceReverb(w[0], false);
            return true;
        case Msg_GetFileInfo:                                  // case 29: the name is the message's own words from w[1] on (the module's stack copy)
        {
            const uint32_t scratch = at(m_scratch + 0x100);
            for (int j = 1; j < 0x100; ++j) wr<uint16_t>(scratch + uint32_t(j - 1) * 2, m_args[j]);
            getFileInfo(w[0], scratch);
            return true;
        }
        case Msg_SetFileInfo:                                  // case 30
            setFileInfo(argU32(w, 0), argU32(w, 2), argU32(w, 4), w[6], uint32_t(w[7]) * 0x10000 + w[8]);
            return true;
        case Msg_FreeFileID:                                   // case 32
            freeFileId(argU32(w, 0));
            return true;
        case Msg_SetFileOffsetAndPlaySize:                     // case 41
            setFileOffsetAndPlaySize(argU32(w, 0), argU32(w, 2), argU32(w, 4));
            return true;
        case Msg_InitCD:                                       // case 42
            initCd(int16_t(w[0]));
            return true;
        case Msg_SetStreamParent:                              // case 43
            setStreamParent(w[0], w[1], argU32(w, 2));
            return true;
        case Msg_SetStreamChildInt:                            // case 44
            setStreamChild(w[0], w[1], w[2], w[3], w[4], uint32_t(w[5]) * 0x10000 + w[6]);
            return true;
        case Msg_InitFastLoad:                                 // case 81
            initFastLoad(w[0], w[1]);
            return true;
        case Msg_SetEeWriteAddress:                            // case 49
            setg<uint8_t>(G_ee_write_set8, 1);
            setg<uint32_t>(G_ee_write32, argU32(w, 0));
            return true;
        case Msg_CheckDisc:                                    // case 55 (image 0xd6bc): the disc is a PS2 disc when sceCdDiskType says 6 or 0x12 .. 0x14; the flag is part of the poll's reply (word t+10, bit 2)
        {
            m_io.cdDiskReady(1);
            const int32_t type = m_io.cdDiskType();
            wr<uint8_t>(at(0x1ee31), (type == 6 || uint32_t(type - 0x12) < 3u) ? 1 : 0);
            return true;
        }
        case Msg_CdCallbackClear:                              // case 58
            m_io.cdCallback(0);
            return true;
        case Msg_DisableSpuTransIntr:                          // case 59
            m_io.sdVoiceTransStatus(1, 1);
            m_io.sdSetTransIntrHandler(1, 0, 0);
            return true;
        case Msg_EnableSpuTransIntr:                           // case 60
            m_io.sdVoiceTransStatus(1, 1);
            m_io.sdSetTransIntrHandler(1, at(0x16028), at(0x1ee00));
            return true;
        case Msg_AppendStream:                                 // case 67
            appendStream(w[0], int32_t(argU32(w, 1)), w[3]);
            return true;
        case Msg_ResizeStreamBuffer:                           // case 71
            resizeStreamBuffer(w[0], argU32(w, 1));
            return true;
        case Msg_ResizeSpuBuffer:                              // case 82
            resizeSpuBuffer(w[0], argU32(w, 1));
            return true;
        case Msg_SetMIBEndOffset:                              // case 99
            setMibEndOffset(w[0], argU32(w, 1), 0);
            return true;
        case Msg_SetReverbAreas:                               // case 103
            setReverbAreas(argU32(w, 0), argU32(w, 2));
            return true;
        case Msg_SetVoiceMasks:                                // case 114
            setg<uint32_t>(0x1ed14, argU32(w, 0));
            setg<uint32_t>(0x1ed18, argU32(w, 2));
            return true;
        case Msg_SetAppendMIBEndOffset:                        // case 116
            setMibEndOffset(w[0], argU32(w, 1), 1);
            return true;
        default: // UNVERIFIED: not executed by the recorded runs
            return false;
        }
    }
}

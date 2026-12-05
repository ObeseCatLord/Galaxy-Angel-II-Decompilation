// MultiStream streamer engine, group C (task A5b), translated from the release module (see docs/snd/STREAM.md): the body of the streamer thread's loop (image
// 0x6730) and the functions it drives: the per-channel state machine (start, key-on, buffer refills, finish), the load-slot arbitration, the voice-position poll,
// the voice-volume slides, the SFX auto-stop and the SPU transfer-done interrupt handler. Image offsets of the module's functions are in the comments.
#include "ga2/snd/stream_driver.h"

#include <cstddef>

namespace ga2::snd::stream
{
    namespace
    {
        // image offsets of the globals (width in the name: 8/16/32 from the load/store instructions that use them; `unk_` where no string or SDK name gives a role)
        constexpr uint32_t G_unk_ed30_32 = 0x1ed30;           // progress marker the streamer writes (0 loop top, 1, 2, 4, 5 inside the pass)
        constexpr uint32_t G_streamer_sema32 = 0x1edf8;       // the streamer thread's semaphore
        constexpr uint32_t G_sema_spu32 = 0x1ed0c;            // the SPU rights semaphore (shared with SCREAM)
        constexpr uint32_t G_channel_count32 = 0x1edd4;
        constexpr uint32_t G_file_count32 = 0x1ed38;
        constexpr uint32_t G_file_table32 = 0x1f26c;
        constexpr uint32_t G_cmd_running32 = 0x1ee08;         // the RPC dispatcher is running a command
        constexpr uint32_t G_unk_edfc_32 = 0x1edfc;           // set by the timer interrupt
        constexpr uint32_t G_unk_ee04_32 = 0x1ee04;
        constexpr uint32_t G_load_stream32 = 0x1ee0c;
        constexpr uint32_t G_load_state32 = 0x1ee10;
        constexpr uint32_t G_unk_ee18_32 = 0x1ee18;
        constexpr uint32_t G_unk_ee38_32 = 0x1ee38;
        constexpr uint32_t G_unk_ee30_8 = 0x1ee30;            // lb
        constexpr uint32_t G_unk_ee31_8 = 0x1ee31;
        constexpr uint32_t G_unk_ee48_8 = 0x1ee48;
        constexpr uint32_t G_unk_edc0_32 = 0x1edc0;
        constexpr uint32_t G_unk_edc4_32 = 0x1edc4;
        constexpr uint32_t G_unk_edc8_32 = 0x1edc8;
        constexpr uint32_t G_unk_edcc_32 = 0x1edcc;
        constexpr uint32_t G_unk_edd8_32 = 0x1edd8;
        constexpr uint32_t G_unk_f18c_32 = 0x1f18c;
        constexpr uint32_t G_spu_write32 = 0x1eddc;           // IOP load address (type 0x7f)
        constexpr uint32_t G_iop_write32 = 0x1f2ac;           // IOP write address (type 0x7d)
        constexpr uint32_t G_ee_write32 = 0x1f260;            // EE write address (type 0x7e)
        constexpr uint32_t G_unk_ede0_8 = 0x1ede0;
        constexpr uint32_t G_unk_ede2_8 = 0x1ede2;
        constexpr uint32_t G_unk_ede4_32 = 0x1ede4;
        constexpr uint32_t G_unk_ede8_32 = 0x1ede8;
        constexpr uint32_t G_unk_edec_32 = 0x1edec;
        constexpr uint32_t G_unk_edf0_32 = 0x1edf0;
        constexpr uint32_t G_dsp_mode8 = 0x1e9b0;             // lb: 2 = shut the DSP engine down
        constexpr uint32_t G_dsp_thread32 = 0x1ea20;
        constexpr uint32_t G_dsp_slots_on8 = 0x1ea01;
        constexpr uint32_t G_dsp_slots8 = 0x21350;            // 8 slots of 0x30 bytes
        constexpr uint32_t G_unk_f1d0_32 = 0x1f1d0;
        constexpr uint32_t G_unk_f1d4_32 = 0x1f1d4;           // the arguments of the last sceCdRead (saved for the retry)
        constexpr uint32_t G_unk_f1d8_32 = 0x1f1d8;
        constexpr uint32_t G_unk_f2e0_32 = 0x1f2e0;
        constexpr uint32_t G_unk_f2e4_32 = 0x1f2e4;
        constexpr uint32_t G_unk_f1e4_32 = 0x1f1e4;
        constexpr uint32_t G_unk_f188_32 = 0x1f188;
        constexpr uint32_t G_unk_f181_8 = 0x1f181;
        constexpr uint32_t G_unk_f284_32 = 0x1f284;
        constexpr uint32_t G_cd_stream32 = 0x1f27c;           // channel id of the stream the CD reader serves
        constexpr uint32_t G_snap_channel8 = 0x1f2a0;         // the channel the snapshot globals of 0x7154 belong to
        constexpr uint32_t G_stats_ee32 = 0x1f1a4;            // EE address of the 0x40-byte statistics block
        constexpr uint32_t G_stats_block32 = 0x1f1a8;         // the block (its first word is a sequence number)
        constexpr uint32_t G_pcm_buffer32 = 0x1f1ac;
        constexpr uint32_t G_pcm_stage8 = 0x1f1bc;
        constexpr uint32_t G_pcm_half32 = 0x1f1c0;
        constexpr uint32_t G_pcm_paused8 = 0x1f1c4;
        constexpr uint32_t G_notify_on8 = 0x1f1c6;            // lb
        constexpr uint32_t G_pcm_volume_r32 = 0x1f220;
        constexpr uint32_t G_pcm_volume_l32 = 0x1f270;
        constexpr uint32_t G_voice_state8 = 0x1ee4c;          // per voice
        constexpr uint32_t G_voice_count32 = 0x1ef3c;         // per voice, u32
        constexpr uint32_t G_voice_vol_l16 = 0x1ee7c;         // per voice
        constexpr uint32_t G_voice_vol_r16 = 0x1eedc;         // per voice
        constexpr uint32_t G_voice_pitch16 = 0x1effc;         // per voice
        constexpr uint32_t G_voice_flag8 = 0x22230;           // per voice
        constexpr uint32_t G_nax_core0_32 = 0x1f0bc;          // NAX of the 24 voices of core 0, then core 1 (0x1f11c)
        constexpr uint32_t G_slide8 = 0x21d44;                // the volume slides: per voice 0x18 bytes, +4 flag L, +5 above-0x3fff L, +6 direction L, +0xc.. the same for R
        constexpr uint32_t G_unk_21d3c_8 = 0x21d3c;
        constexpr uint32_t G_prio_list8 = 0x202f0;            // priorities of the sorted channel list
        constexpr uint32_t G_chan_list8 = 0x20320;            // channel ids of the sorted channel list
        constexpr uint32_t G_reverb_area32 = 0x1ed6c;         // u32[2]: end address of each core's reverb work area
        constexpr uint32_t G_reverb_size32 = 0x1ed74;         // u32[2] (read past the pair by 0x112b8, as the module does)
    }

    // `abs` is an image offset of channel 0 (as the module's code has it): the same field of channel `ch`
    #define CH(ch, abs) (chan(uint32_t(ch)) + ((abs) - kChannelBase))

    // image 0x6730: the streamer thread's loop body from the instruction after WaitSema(0x1edf8) returned (0x67a4) to the jump back to the loop top (0x6760)
    void Driver::streamerPass()
    {
        if (g<int8_t>(G_unk_ee30_8) == 1 && g<int32_t>(G_unk_edc8_32) == 0)
        {
            // the CD reported a read error: redo the read
            const uint32_t snap = g<uint8_t>(G_snap_channel8); // UNVERIFIED: not executed by the recorded runs
            if (rd<int32_t>(CH(snap, 0x231e0)) == 1)
            {
                m_io.print(at(0x1c1a4), g<uint8_t>(G_snap_channel8), g<uint32_t>(G_cd_stream32), 0); // UNVERIFIED: not executed by the recorded runs
                setg<uint32_t>(G_unk_f1d0_32, 0);
                m_io.cdCallback(at(0x4dec));
                m_io.cdSync(0x10);
                const uint32_t lsn = g<uint32_t>(G_unk_f1d4_32), sectors = g<uint32_t>(G_unk_f1d8_32), buffer = g<uint32_t>(G_unk_f2e0_32), mode = g<uint32_t>(G_unk_f2e4_32);
                setg<uint8_t>(G_unk_ee48_8, 1);
                if (m_io.cdRead(lsn, sectors, buffer, mode) == 0)
                {
                    m_io.print(at(0x1c1c8), g<uint32_t>(G_unk_edc8_32), 0, 0); // UNVERIFIED: not executed by the recorded runs
                    f_60d4();
                    setg<uint32_t>(G_unk_edcc_32, 1);
                    setg<uint32_t>(G_unk_edc8_32, 1);
                    setg<uint8_t>(G_unk_ee31_8, 1);
                    goto afterRetry;
                }
                f_12d84(g<uint32_t>(G_cd_stream32), 0, 0, 3); // UNVERIFIED: not executed by the recorded runs
                setg<uint32_t>(G_unk_ee38_32, 1);
            }
            setg<int8_t>(G_unk_ee30_8, 0); // UNVERIFIED: not executed by the recorded runs
        }
    afterRetry:
        setg<uint32_t>(G_unk_ed30_32, 1);
        if (rd<uint8_t>(at(G_unk_21d3c_8)) != 1) f_136b8(0);
        if (g<int32_t>(G_cmd_running32) == 0)
        {
            if (g<int32_t>(G_unk_edfc_32) == 1)
            {
                f_14c54();
                f_e43c();
                f_196ec();
                setg<uint32_t>(G_unk_edfc_32, 0);
            }
            uint32_t pending = 0;                              // iVar3: a completed load was handled by 0x7528
            f_7948();
            f_e530();
            if (g<int32_t>(G_unk_edc8_32) == 0)
            {
                if (g<int32_t>(G_unk_edcc_32) == 0) f_e278(g<uint32_t>(G_unk_ede8_32), g<uint32_t>(G_unk_edec_32), g<uint32_t>(G_unk_edf0_32));
                if (g<int32_t>(G_unk_edc8_32) == 0)
                {
                    setg<uint32_t>(G_unk_ed30_32, 1);
                    f_51d4();
                    pending = f_7528();
                }
            }
            setg<uint32_t>(G_unk_ed30_32, 2);
            if (pending == 0 && g<int32_t>(G_unk_edc8_32) == 0 && g<int32_t>(G_load_state32) == 0 && g<int32_t>(G_channel_count32) != 0)
            {
                if (g<int8_t>(G_dsp_mode8) == 2) f_2d50();
                setg<uint32_t>(G_unk_edc4_32, g<uint32_t>(G_unk_edc0_32));
                if (g<int32_t>(G_unk_edcc_32) == 1)
                {
                    const uint32_t snap = g<uint8_t>(G_snap_channel8); // UNVERIFIED: not executed by the recorded runs
                    if (rd<uint8_t>(CH(snap, 0x2319c)) != 1 || rd<int32_t>(CH(snap, 0x231e0)) == 0)
                    {
                        m_io.print(at(0x1c0bc), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                        m_io.print(at(0x1c0d0), 0, 0, 0);
                        m_io.print(at(0x1c0f8), g<uint8_t>(G_snap_channel8), 0, 0);
                        setg<uint32_t>(G_unk_edcc_32, 0);
                        f_6320();
                    }
                }
                const int32_t count = f_15560();
                for (int32_t i = 0; i < count; ++i)
                {
                    if (g<int32_t>(G_unk_ee38_32) == 1 && g<int32_t>(G_unk_ee04_32) == 0 && g<int32_t>(G_load_stream32) == -1)
                    {
                        uint32_t ch = 0xffffffffu;
                        if (g<int32_t>(G_unk_edcc_32) == 1)
                        {
                            ch = g<uint8_t>(G_snap_channel8); // UNVERIFIED: not executed by the recorded runs
                            if (rd<uint8_t>(CH(ch, 0x2319c)) != 1 || rd<int32_t>(CH(ch, 0x231e0)) == 0)
                            {
                                ch = 0xffffffffu; // UNVERIFIED: not executed by the recorded runs
                                m_io.print(at(0x1c0bc), 0, 0, 0);
                                m_io.print(at(0x1c0d0), 0, 0, 0);
                                m_io.print(at(0x1c0f8), g<uint8_t>(G_snap_channel8), 0, 0);
                                setg<uint32_t>(G_unk_edcc_32, 0);
                                f_6320();
                            }
                        }
                        if (ch == 0xffffffffu) ch = f_19b64(uint32_t(i), uint32_t(count));
                        if (rd<uint8_t>(CH(ch, 0x2319c)) == 1)
                        {
                            setg<uint32_t>(G_unk_ed30_32, 2);
                            const uint8_t status = rd<uint8_t>(CH(ch, 0x2319d));
                            if (status == 2)
                            {
                                f_7154(int32_t(ch), 0);
                                f_740c(int32_t(ch));
                            }
                            else if (status == 6)
                            {
                            queueLoad:
                                f_7154(int32_t(ch), 0);
                                f_7a90(int32_t(ch));
                            }
                            else if (status == 1)
                            {
                                if (rd<uint8_t>(CH(ch, 0x2319e)) != 0x7f || rd<uint8_t>(CH(ch, 0x231a1)) != 2) goto queueLoad;
                                wr<uint8_t>(CH(ch, 0x2319d), 0); // UNVERIFIED: not executed by the recorded runs
                            }
                            else if (status == 0)
                            {
                                const uint8_t type = rd<uint8_t>(CH(ch, 0x2319e));
                                if (type > 1)
                                {
                                    if (rd<uint8_t>(CH(ch, 0x2319f)) == 3)
                                    {
                                        // everything has been transferred: finish the load stream
                                        bool finish = false;
                                        if (type == 0x7d) finish = true;
                                        else if (type == 0x7e) finish = rd<uint8_t>(CH(ch, 0x231a0)) == 3;
                                        else if (rd<int32_t>(CH(ch, 0x23150)) == 2) // UNVERIFIED: not executed by the recorded runs
                                        {
                                            wr<uint32_t>(CH(ch, 0x23150), 0); // UNVERIFIED: not executed by the recorded runs
                                            finish = true;
                                        }
                                        if (finish)
                                        {
                                            f_16d3c(int32_t(ch));
                                            wr<uint8_t>(CH(ch, 0x2319e), 0);
                                            wr<uint8_t>(CH(ch, 0x2319c), 0);
                                            wr<uint32_t>(CH(ch, 0x231e0), 0);
                                            f_6e24(int32_t(ch));
                                        }
                                        continue;
                                    }
                                    if (rd<uint8_t>(CH(ch, 0x231a1)) != 2)
                                    {
                                        if (rd<uint8_t>(CH(ch, 0x232e8)) == 1) goto queueLoad;
                                        continue; // UNVERIFIED: not executed by the recorded runs
                                    }
                                }
                                f_6f54(int32_t(ch));
                                f_16ed8(int32_t(ch));
                            }
                        }
                    }
                }
            }
            if (g<uint32_t>(G_stats_ee32) != 0)
            {
                f_174b0(at(G_stats_block32), g<uint32_t>(G_stats_ee32), 0x40); // UNVERIFIED: not executed by the recorded runs
                setg<uint32_t>(G_stats_block32, (g<uint32_t>(G_stats_block32) + 1) & 0xff);
            }
        }
    }

    // image 0x6e24: SOUND_CheckForNextLoad: after a load stream finished, runs the EE's pending file event and starts the next file the EE asked for
    void Driver::f_6e24(int32_t ch)
    {
        if (rd<uint32_t>(CH(ch, 0x233c0)) != 0)
        {
            setFileOffsetAndPlaySize(rd<uint32_t>(CH(ch, 0x233c0)) - 1, rd<uint32_t>(CH(ch, 0x233c4)), rd<uint32_t>(CH(ch, 0x233c8))); // UNVERIFIED: not executed by the recorded runs
            wr<uint32_t>(CH(ch, 0x233c0), 0);
        }
        const uint8_t type = rd<uint8_t>(CH(ch, 0x233b4));
        if (type != 0)
        {
            const uint32_t address = rd<uint32_t>(CH(ch, 0x233bc)), fileId = rd<uint32_t>(CH(ch, 0x233b8)); // UNVERIFIED: not executed by the recorded runs
            wr<uint8_t>(CH(ch, 0x233b4), 0);
            if (address != 0)
            {
                bool valid = true; // UNVERIFIED: not executed by the recorded runs
                if (type == 0x7e) setg<uint32_t>(G_ee_write32, address);
                else if (type == 0x7d) setg<uint32_t>(G_iop_write32, address);
                else if (type == 0x7f) setg<uint32_t>(G_spu_write32, address);
                else valid = false;
                if (valid) playStream(uint32_t(ch) << 8, 0, 0, fileId, 0, type, 0);
                else m_io.print(at(0x1c1ec), type, 0, 0);
            }
        }
    }

    // image 0x6f54: CheckBufferHalf: decides whether the next half (or chunk) of a playing stream must be loaded
    void Driver::f_6f54(int32_t ch)
    {
        if (rd<uint8_t>(CH(ch, 0x2319e)) == 1)
        {
            // PCM
            const uint32_t half = m_io.sdBlockTransStatus(0, 0) >> 24; // UNVERIFIED: not executed by the recorded runs
            if (g<uint8_t>(G_pcm_stage8) != 1)
            {
                if (g<uint8_t>(G_pcm_stage8) == 2) // UNVERIFIED: not executed by the recorded runs
                {
                    if (half == g<uint32_t>(G_pcm_half32)) return; // UNVERIFIED: not executed by the recorded runs
                    f_12c14(ch);
                    setg<uint32_t>(G_load_stream32, 0xffffffffu);
                    setg<uint32_t>(G_load_state32, 0);
                    setg<uint8_t>(G_pcm_stage8, uint8_t(g<uint8_t>(G_pcm_stage8) + 1));
                    return;
                }
                if (g<uint8_t>(G_pcm_stage8) != 3) return; // UNVERIFIED: not executed by the recorded runs
                if (half != g<uint32_t>(G_pcm_half32)) return;
                stopStream(uint32_t(ch), 0);
                setg<uint32_t>(G_load_state32, 0);
                return;
            }
            if (half == rd<uint8_t>(CH(ch, 0x2319f))) return; // UNVERIFIED: not executed by the recorded runs
        }
        else
        {
            if (rd<uint8_t>(CH(ch, 0x2327b)) == 1)
            {
                // a parent: wait until every child of it is at the same counter
                for (int32_t i = 0; i < g<int32_t>(G_channel_count32); ++i)
                    if (rd<int32_t>(CH(ch, 0x23280)) == rd<int32_t>(CH(i, 0x23280)) && rd<uint8_t>(CH(ch, 0x2327c)) != rd<uint8_t>(CH(i, 0x2327c))) return;
            }
            if (rd<uint8_t>(CH(ch, 0x2319f)) == 3) return;
            if (rd<int32_t>(CH(ch, 0x23150)) != 1) return;
        }
        f_7154(ch, 0);
        f_7a90(ch);
    }

    // image 0x7154: SnapshotChannel: direction 0 copies fourteen fields of a channel to the "current stream" globals (and claims the channel), 1 copies them back
    void Driver::f_7154(int32_t ch, int32_t direction)
    {
        if (direction == 0)
        {
            setg<uint8_t>(0x1f218, rd<uint8_t>(CH(ch, 0x231a0)));
            setg<uint32_t>(0x1f2dc, rd<uint32_t>(CH(ch, 0x2317c)));
            setg<uint32_t>(0x1f29c, rd<uint32_t>(CH(ch, 0x23154)));
            setg<uint32_t>(0x1f258, rd<uint32_t>(CH(ch, 0x23178)));
            setg<uint8_t>(G_snap_channel8, uint8_t(ch));
            setg<uint32_t>(0x1f274, rd<uint32_t>(CH(ch, 0x231ac)));
            setg<uint32_t>(0x1f290, rd<uint32_t>(CH(ch, 0x2316c)));
            setg<uint32_t>(0x1f22c, rd<uint32_t>(CH(ch, 0x23168)));
            setg<uint8_t>(0x1f278, rd<uint8_t>(CH(ch, 0x2319f)));
            setg<uint32_t>(0x1f228, rd<uint32_t>(CH(ch, 0x231a8)));
            setg<uint32_t>(0x1f21c, rd<uint32_t>(CH(ch, 0x23170)));
            setg<uint8_t>(0x1f250, rd<uint8_t>(CH(ch, 0x2319d)));
            setg<uint16_t>(0x1f288, rd<uint16_t>(CH(ch, 0x23278)));
            setg<uint32_t>(0x1f230, rd<uint8_t>(CH(ch, 0x2327c)));
            wr<uint32_t>(CH(ch, 0x231e0), 1);
            setg<uint32_t>(0x1f224, rd<uint32_t>(CH(ch, 0x23150)));
            setg<uint32_t>(0x1f280, rd<uint8_t>(CH(ch, 0x231a1)));
            return;
        }
        if (direction == 1) // UNVERIFIED: not executed by the recorded runs
        {
            const uint32_t c = g<uint8_t>(G_snap_channel8); // UNVERIFIED: not executed by the recorded runs
            wr<uint8_t>(CH(c, 0x231a0), g<uint8_t>(0x1f218));
            wr<uint8_t>(CH(c, 0x2319f), g<uint8_t>(0x1f278));
            wr<uint8_t>(CH(c, 0x2319d), g<uint8_t>(0x1f250));
            wr<uint8_t>(CH(c, 0x2327c), g<uint8_t>(0x1f230));
            wr<uint8_t>(CH(c, 0x231a1), g<uint8_t>(0x1f280));
            wr<uint32_t>(CH(c, 0x2317c), g<uint32_t>(0x1f2dc));
            wr<uint32_t>(CH(c, 0x23154), g<uint32_t>(0x1f29c));
            wr<uint32_t>(CH(c, 0x23178), g<uint32_t>(0x1f258));
            wr<uint16_t>(CH(c, 0x23278), g<uint16_t>(0x1f288));
            wr<uint32_t>(CH(c, 0x231a8), g<uint32_t>(0x1f228));
            wr<uint32_t>(CH(c, 0x23170), g<uint32_t>(0x1f21c));
            wr<uint32_t>(CH(c, 0x231ac), g<uint32_t>(0x1f274));
            wr<uint32_t>(CH(c, 0x2316c), g<uint32_t>(0x1f290));
            wr<uint32_t>(CH(c, 0x23168), g<uint32_t>(0x1f22c));
            wr<uint32_t>(CH(c, 0x23150), g<uint32_t>(0x1f224));
        }
    }

    // image 0x740c: PrepareStart: starts a stream the application asked for (status 2): runs StartStream and queues the load
    void Driver::f_740c(int32_t ch)
    {
        if (g<int32_t>(G_load_stream32) != -1) return;
        wr<uint8_t>(CH(ch, 0x2319d), 5);
        const int32_t result = f_4170(ch, rd<int32_t>(CH(ch, 0x231bc)), rd<int32_t>(CH(ch, 0x231c0)), rd<uint32_t>(CH(ch, 0x231c8)), rd<uint32_t>(CH(ch, 0x231cc)));
        if (result == -1)
        {
            if (rd<uint8_t>(CH(ch, 0x2319e)) == 0) // UNVERIFIED: not executed by the recorded runs
            {
                wr<uint8_t>(at(G_voice_state8) + rd<uint32_t>(CH(ch, 0x231bc)), 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1c228), 0, 0, 0);
            }
        }
        else
        {
            if (rd<uint8_t>(CH(ch, 0x2319e)) == 0) wr<uint8_t>(at(G_voice_state8) + rd<uint32_t>(CH(ch, 0x231bc)), 2);
            f_7a90(ch);
        }
    }

    // image 0x7528: LoadSlotManager: arbitrates the single "currently loading" slot; returns 1 when a completed load was handled in this pass
    uint32_t Driver::f_7528()
    {
        if (g<int8_t>(G_notify_on8) == 1) f_16e24();
        if (g<int32_t>(G_load_stream32) != -1 && g<int8_t>(G_notify_on8) == 1)
        {
            const int32_t loading = g<int32_t>(G_load_stream32);
            if (rd<uint8_t>(CH(loading, 0x2319e)) == 0x7e && rd<uint8_t>(CH(loading, 0x232e8)) != 1)
            {
                setg<uint32_t>(G_unk_f1e4_32, 0); // UNVERIFIED: not executed by the recorded runs
                if (rd<uint8_t>(CH(loading, 0x2319d)) == 5) wr<uint8_t>(CH(loading, 0x2319d), 2);
                setg<int32_t>(G_load_stream32, -1);
                setg<uint32_t>(G_unk_ee18_32, 0xffff);
                setg<uint32_t>(G_load_state32, 0);
            }
            else if (rd<int8_t>(CH(loading, 0x232b7)) == 0) setg<int32_t>(G_unk_ee18_32, loading);
        }
        if (g<int32_t>(G_unk_ee18_32) != 0xffff && g<int32_t>(G_load_stream32) == g<int32_t>(G_unk_ee18_32) &&
            (rd<uint8_t>(CH(g<int32_t>(G_load_stream32), 0x2319d)) == 2 || rd<uint8_t>(CH(g<int32_t>(G_load_stream32), 0x2319c)) == 0))
        {
            setg<int32_t>(G_load_stream32, -1); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_unk_ee18_32, 0xffff);
            setg<uint32_t>(G_load_state32, 0);
        }
        if (g<int32_t>(G_load_stream32) != -1 && rd<uint8_t>(CH(g<int32_t>(G_load_stream32), 0x2319e)) == 0x7e && g<int32_t>(G_unk_ee18_32) != g<int32_t>(G_load_stream32))
        {
            const int32_t loading = g<int32_t>(G_load_stream32); // UNVERIFIED: not executed by the recorded runs
            const int32_t waited = g<int32_t>(G_unk_f1e4_32) + 1;
            setg<int32_t>(G_unk_f1e4_32, waited);
            if (waited > 7)
            {
                setg<uint32_t>(G_unk_f1e4_32, 0); // UNVERIFIED: not executed by the recorded runs
                if (rd<uint8_t>(CH(loading, 0x2319d)) == 5) wr<uint8_t>(CH(loading, 0x2319d), 2);
                setg<int32_t>(G_load_stream32, -1);
                setg<uint32_t>(G_load_state32, 0);
                setg<uint32_t>(G_unk_ee18_32, 0xffff);
                return 0;
            }
        }
        if (g<int32_t>(G_unk_ee18_32) != 0xffff)
        {
            if (g<int32_t>(G_load_stream32) == g<int32_t>(G_unk_ee18_32) && rd<int8_t>(CH(g<int32_t>(G_load_stream32), 0x232b7)) != 0 &&
                g<int32_t>(G_unk_edd8_32) != g<int32_t>(G_unk_f18c_32)) // UNVERIFIED: not executed by the recorded runs
            {
                setg<uint32_t>(G_unk_ee18_32, 0xffff); // UNVERIFIED: not executed by the recorded runs
                return 0;
            }
            if (g<int32_t>(G_unk_ee18_32) != 0xffff && g<int32_t>(G_load_stream32) == g<int32_t>(G_unk_ee18_32))
            {
                if (g<int32_t>(G_unk_edc4_32) == g<int32_t>(G_unk_edc0_32))
                {
                    setg<uint32_t>(G_unk_f1e4_32, 0);
                    if (rd<int8_t>(CH(g<int32_t>(G_load_stream32), 0x232b7)) == 0) f_16e24();
                    const int32_t loaded = g<int32_t>(G_unk_ee18_32);
                    if (g<int32_t>(G_unk_edc8_32) == 1)
                    {
                        setg<int32_t>(G_load_stream32, -1); // UNVERIFIED: not executed by the recorded runs
                        setg<uint32_t>(G_unk_ee18_32, 0xffff);
                    }
                    else
                    {
                        setg<int32_t>(G_load_stream32, -1);
                        setg<uint32_t>(G_unk_ee18_32, 0xffff);
                        if (rd<int8_t>(CH(loaded, 0x232b7)) == 1) f_9340(loaded, g<int32_t>(G_unk_f188_32), 0);
                        else
                        {
                            setg<uint32_t>(G_unk_ed30_32, 4);
                            f_ddb0(loaded, 0);
                            setg<uint32_t>(G_unk_ed30_32, 5);
                        }
                        setg<uint32_t>(G_unk_edc0_32, g<uint32_t>(G_unk_edc0_32) + 1);
                    }
                }
                if (g<int32_t>(G_load_state32) != 2) return 1;
                setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
                return 1;
            }
        }
        if (g<int32_t>(G_load_state32) == 2) setg<uint32_t>(G_load_state32, 0);
        return 0;
    }

    // image 0x7948: PollVoicePositions: NAX and ENVX of the voice of every ON ADPCM stream, then the NAX of all 48 voices
    void Driver::f_7948()
    {
        for (int32_t i = 0; i < g<int32_t>(G_channel_count32); ++i)
        {
            if (rd<uint8_t>(CH(i, 0x2319c)) == 1 && rd<uint8_t>(CH(i, 0x2319e)) == 0)
            {
                const uint32_t entry = voiceSelector(rd<uint8_t>(CH(i, 0x231a0)));
                wr<uint32_t>(CH(i, 0x231b0), m_io.sdGetAddr((entry | 0x2240) & 0xffff));
                wr<uint32_t>(CH(i, 0x231b4), m_io.sdGetParam((entry | 0x500) & 0xffff) & 0xffff);
            }
        }
        for (uint32_t v = 0; v < 0x18; ++v)
        {
            setg<uint32_t>(G_nax_core0_32 + v * 4, m_io.sdGetAddr(((v << 1) & 0xfffe) | 0x2240));
            setg<uint32_t>(G_nax_core0_32 + 0x60 + v * 4, m_io.sdGetAddr(((v << 1) & 0xffff) | 0x2241));
        }
    }

    // image 0x7a90: QueueChannelLoad: makes a channel the one to load next (a MIB child waits for its parent's counter)
    void Driver::f_7a90(int32_t ch)
    {
        if (rd<uint8_t>(CH(ch, 0x2327b)) == 2)
        {
            const int32_t parent = rd<int32_t>(CH(ch, 0x23280));
            if (rd<uint8_t>(CH(ch, 0x2327c)) == rd<uint8_t>(CH(parent, 0x2327c)))
            {
                const uint8_t status = rd<uint8_t>(CH(ch, 0x2319d));
                if (status != 1 && status != 6)
                {
                    if (status != 5) return;
                    wr<uint8_t>(CH(ch, 0x2319d), 2); // UNVERIFIED: not executed by the recorded runs
                    return;
                }
            }
            f_ddb0(ch, 1);
            return;
        }
        if (rd<uint8_t>(CH(ch, 0x2327b)) == 1)
        {
            for (int32_t i = 0; i < g<int32_t>(G_channel_count32); ++i)
                if (rd<int32_t>(CH(ch, 0x23280)) == rd<int32_t>(CH(i, 0x23280)) && rd<uint8_t>(CH(ch, 0x2327c)) != rd<uint8_t>(CH(i, 0x2327c))) return;
            if (rd<uint8_t>(CH(ch, 0x2319d)) == 6)
            {
                f_ddb0(ch, 1);
                return;
            }
        }
        wr<uint32_t>(CH(ch, 0x23150), 0);
        setg<int32_t>(G_load_stream32, ch);
        m_io.signalSema(g<int32_t>(G_streamer_sema32));
        const int8_t immediate = rd<int8_t>(CH(ch, 0x232b7));
        if (immediate == 1)
        {
            setg<uint8_t>(G_unk_f181_8, 0); // UNVERIFIED: not executed by the recorded runs
            if (int32_t(f_ddb0(ch, 0)) == -1) setg<int32_t>(G_load_stream32, -1);
            if (rd<uint8_t>(CH(ch, 0x2319f)) == 3) setg<int32_t>(G_load_stream32, -1);
            setg<uint8_t>(G_unk_f181_8, uint8_t(immediate));
        }
        else setg<uint32_t>(G_unk_f284_32, 0x7c);
    }

    // image 0x4170: StartStream: prepares a channel's record for playing (buffers, voice, volume, the first file segment) and checks the SPU memory range
    int32_t Driver::f_4170(int32_t ch, int32_t voice, int32_t fileId, uint32_t loopMode, uint32_t flags)
    {
        const uint32_t type = rd<uint8_t>(CH(ch, 0x2319e));
        int32_t spuCheck = 0;                                  // iVar13
        if (type < 2)
        {
            if (type == 1)
            {
                const uint32_t pcm = g<uint32_t>(G_pcm_buffer32); // UNVERIFIED: not executed by the recorded runs
                if (pcm == 0)
                {
                    m_io.print(at(0x1bac0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    m_io.print(at(0x1badc), 0, 0, 0);
                    goto fail;
                }
                wr<uint32_t>(CH(ch, 0x23154), pcm); // UNVERIFIED: not executed by the recorded runs
            }
            else if (rd<uint8_t>(CH(ch, 0x2327b)) != 2)
            {
                wr<uint32_t>(CH(ch, 0x23154), rd<uint32_t>(CH(ch, 0x231dc)));
                wr<uint32_t>(CH(ch, 0x23158), rd<uint32_t>(CH(ch, 0x2315c)));
            }
        }
        else if (type == 0x7f)
        {
            const uint32_t address = g<uint32_t>(G_spu_write32); // UNVERIFIED: not executed by the recorded runs
            setg<uint8_t>(G_unk_ede0_8, 0);
            wr<uint32_t>(CH(ch, 0x23154), address);
        }
        {
            uint32_t source;                                   // where the stream's data comes from in IOP memory
            if (rd<uint8_t>(CH(ch, 0x2319e)) == 0x7d)
            {
                source = g<uint32_t>(G_iop_write32); // UNVERIFIED: not executed by the recorded runs
                setg<uint8_t>(G_unk_ede2_8, 0);
                if (source == 0)
                {
                    m_io.print(at(0x1bac0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    m_io.print(at(0x1baf8), 0, 0, 0);
                    m_io.print(at(0x1bb14), 0, 0, 0);
                    goto fail;
                }
            }
            else
            {
                source = rd<uint32_t>(CH(ch, 0x23158));
                if (source == 0)
                {
                    m_io.print(at(0x1bac0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    m_io.print(at(0x1bb40), uint32_t(ch), 0, 0);
                    m_io.print(at(0x1bb64), 0, 0, 0);
                    goto fail;
                }
            }
            wr<uint32_t>(CH(ch, 0x231a8), uint32_t(fileId));
            wr<uint32_t>(CH(ch, 0x23160), rd<uint32_t>(CH(ch, 0x231d0)));
            const uint32_t table = g<uint32_t>(G_file_table32);
            const uint32_t files = g<uint32_t>(G_file_count32);
            uint32_t slot = 0xffffffffu;
            for (uint32_t i = 0; i < files; ++i)
                if (rd<int32_t>(table + i * sizeof(FileEntry)) == fileId) { slot = i; break; }
            if (int32_t(slot) < 0)
            {
                m_io.print(at(0x1bac0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1ba90), uint32_t(fileId), 0, 0);
                goto fail;
            }
            wr<uint8_t>(CH(ch, 0x2319f), 0);
            wr<uint32_t>(CH(ch, 0x231b8), flags);
            const int32_t volumeL = rd<int16_t>(at(G_voice_vol_l16) + uint32_t(voice) * 2);
            const int32_t volumeR = rd<int16_t>(at(G_voice_vol_r16) + uint32_t(voice) * 2);
            if (rd<uint8_t>(CH(ch, 0x2319e)) == 1)
            {
                setg<int32_t>(G_pcm_volume_l32, volumeL); // UNVERIFIED: not executed by the recorded runs
                setg<int32_t>(G_pcm_volume_r32, volumeR);
            }
            wr<uint16_t>(CH(ch, 0x231a2), uint16_t(volumeL));
            wr<uint16_t>(CH(ch, 0x231a4), uint16_t(volumeR));
            wr<uint32_t>(CH(ch, 0x232dc), 0);
            wr<uint32_t>(CH(ch, 0x232e4), 0);
            wr<uint32_t>(CH(ch, 0x2316c), source);
            wr<uint8_t>(CH(ch, 0x231a0), uint8_t(voice));
            wr<uint8_t>(CH(ch, 0x231a1), uint8_t(loopMode));
            wr<uint32_t>(CH(ch, 0x23290), 0);
            wr<uint32_t>(CH(ch, 0x23294), 0);
            wr<uint32_t>(CH(ch, 0x231b0), 0);
            wr<uint32_t>(CH(ch, 0x23168), rd<uint32_t>(CH(ch, 0x231d0)));
            if (loadFileSlot(uint32_t(ch), slot, 2))
            {
                m_io.print(at(0x1bac0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1baac), 0, 0, 0);
                goto fail;
            }
            const int32_t playSize = rd<int32_t>(CH(ch, 0x232b0));
            const int32_t playOffset = rd<int32_t>(CH(ch, 0x232a8));
            const uint32_t startPosition = rd<uint32_t>(CH(ch, 0x23198));
            wr<int32_t>(CH(ch, 0x23178), playSize);
            wr<int32_t>(CH(ch, 0x2317c), playOffset);
            wr<uint32_t>(CH(ch, 0x23178), uint32_t(playSize) - startPosition);
            wr<int32_t>(CH(ch, 0x23174), playOffset);
            wr<int32_t>(CH(ch, 0x232a4), playSize);
            wr<uint32_t>(CH(ch, 0x23170), rd<uint32_t>(CH(ch, 0x232ac)));
            wr<uint32_t>(CH(ch, 0x2317c), uint32_t(playOffset) + startPosition);
            if (startPosition != 0 && rd<uint8_t>(CH(ch, 0x231a1)) == 0 && uint32_t(playSize) - rd<uint32_t>(CH(ch, 0x231d0)) <= startPosition)
            {
                m_io.print(at(0x1bb90), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1bbdc), rd<uint32_t>(CH(ch, 0x23198)), 0, 0);
                m_io.print(at(0x1bc2c), 0, 0, 0);
                m_io.print(at(0x1bc74), uint32_t(ch), rd<uint32_t>(CH(ch, 0x231d0)), 0);
                m_io.print(at(0x1bc94), rd<uint32_t>(CH(ch, 0x232a4)), 0, 0);
                m_io.print(at(0x1bcac), (rd<uint32_t>(CH(ch, 0x232a4)) - rd<uint32_t>(CH(ch, 0x231d0)) - 1) & 0xfffffff0u, 0, 0);
                stopStream(uint32_t(ch), 0);
                return -1;
            }
            const uint32_t segmentStart = rd<uint32_t>(CH(ch, 0x2317c)), segmentLength = rd<uint32_t>(CH(ch, 0x23178)), segmentEnd = rd<uint32_t>(CH(ch, 0x23170));
            wr<uint8_t>(CH(ch, 0x232e8), 1);
            wr<uint16_t>(CH(ch, 0x23278), 0);
            wr<uint32_t>(CH(ch, 0x231e8), uint32_t(fileId));
            wr<uint32_t>(CH(ch, 0x2320c), segmentStart);
            wr<uint32_t>(CH(ch, 0x23254), segmentLength);
            wr<uint32_t>(CH(ch, 0x23230), segmentEnd);
            if (rd<uint8_t>(CH(ch, 0x2319e)) == 0) spuCheck = int32_t(f_112b8(rd<uint32_t>(CH(ch, 0x23154)), rd<int32_t>(CH(ch, 0x23384))));
            else if (rd<uint8_t>(CH(ch, 0x2319e)) == 0x7f) spuCheck = int32_t(f_112b8(rd<uint32_t>(CH(ch, 0x23154)), rd<int32_t>(CH(ch, 0x232a4))));
            if (spuCheck == -1)
            {
                m_io.print(at(0x1bac0), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1bcec), 0, 0, 0);
                goto fail;
            }
            f_19f28(ch, 0, 0);
            wr<uint32_t>(CH(ch, 0x233a0), 0);
            wr<uint32_t>(CH(ch, 0x233a4), 0);
            wr<uint32_t>(CH(ch, 0x2339c), rd<uint32_t>(CH(ch, 0x23154)));
            if (rd<uint8_t>(CH(ch, 0x2327b)) == 2) wr<uint8_t>(CH(ch, 0x232b7), rd<uint8_t>(CH(rd<int32_t>(CH(ch, 0x23280)), 0x232b6)));
            else wr<uint8_t>(CH(ch, 0x232b7), rd<uint8_t>(CH(ch, 0x232b6)));
            f_13488(ch);
            if (rd<uint8_t>(CH(ch, 0x232f0)) != 0) return ch;
            wr<uint8_t>(CH(ch, 0x232e9), rd<uint8_t>(CH(ch, 0x2319e)) < 2 ? 0x40 : 0xc0);
            wr<uint32_t>(CH(ch, 0x232ec), 0xffffffffu);
            return ch;
        }
    fail: // UNVERIFIED: not executed by the recorded runs
        wr<uint8_t>(CH(ch, 0x2319c), 0);
        wr<uint32_t>(CH(ch, 0x231e0), 0);
        return -1;
    }

    // image 0x15560: StreamBuildPriorityList: the ON channels sorted by priority (low value first) into the two lists at 0x20320 (channel) and 0x202f0 (priority); returns their number
    int32_t Driver::f_15560()
    {
        int32_t entries = 0;                                   // iVar8
        for (int32_t ch = 0; ch < g<int32_t>(G_channel_count32); ++ch)
        {
            if (rd<uint8_t>(CH(ch, 0x2319c)) == 1)
            {
                wr<uint8_t>(at(G_chan_list8) + entries, uint8_t(ch));
                wr<uint8_t>(at(G_prio_list8) + entries, rd<uint8_t>(CH(ch, 0x232e9)));
                if (rd<uint32_t>(CH(ch, 0x232ec)) != 0) wr<uint32_t>(CH(ch, 0x232ec), rd<uint32_t>(CH(ch, 0x232ec)) - 1);
                ++entries;
            }
        }
        if (entries == 0) return 0;
        int32_t swapped;
        do
        {
            swapped = 0;
            for (int32_t i = 0; i < entries - 1; ++i)
            {
                const uint8_t first = rd<uint8_t>(at(G_prio_list8) + i);
                const uint8_t second = rd<uint8_t>(at(G_prio_list8) + i + 1);
                if (second < first)
                {
                    wr<uint8_t>(at(G_prio_list8) + i, second);
                    wr<uint8_t>(at(G_prio_list8) + i + 1, first);
                    const uint8_t chFirst = rd<uint8_t>(at(G_chan_list8) + i);
                    const uint8_t chSecond = rd<uint8_t>(at(G_chan_list8) + i + 1);
                    swapped = 1;
                    wr<uint8_t>(at(G_chan_list8) + i, chSecond);
                    wr<uint8_t>(at(G_chan_list8) + i + 1, chFirst);
                }
            }
        } while (swapped == 1);
        return entries;
    }

    // image 0x19b64: PickChannelByPriority: of the list entries with the same priority as entry `index`, the one that waited longest (smallest aging counter); resets its counter
    uint32_t Driver::f_19b64(uint32_t index, uint32_t count)
    {
        for (uint32_t i = 0; i < count; ++i)
        {
            if (rd<uint8_t>(at(G_prio_list8) + i) == rd<uint8_t>(at(G_prio_list8) + index) && index != i &&
                rd<uint32_t>(CH(rd<uint8_t>(at(G_chan_list8) + i), 0x232ec)) < rd<uint32_t>(CH(rd<uint8_t>(at(G_chan_list8) + index), 0x232ec)))
                index = i;
        }
        const uint8_t ch = rd<uint8_t>(at(G_chan_list8) + index);
        wr<uint32_t>(CH(ch, 0x232ec), 0xffffffffu);
        return ch;
    }

    // image 0xe278: SyncPairPitch: when both voices of a linked pair play an ADPCM stream, sets both to the same pitch (once)
    void Driver::f_e278(uint32_t voiceA, uint32_t voiceB, uint32_t pitch)
    {
        bool foundA = false, foundB = false;
        if (g<int32_t>(G_unk_ede4_32) != 0)
        {
            const int32_t count = g<int32_t>(G_channel_count32); // UNVERIFIED: not executed by the recorded runs
            for (int32_t i = 0; i < count; ++i)
            {
                if (rd<uint8_t>(CH(i, 0x2319c)) != 0 && rd<uint8_t>(CH(i, 0x2319d)) == 0) // UNVERIFIED: not executed by the recorded runs
                {
                    if (rd<uint8_t>(CH(i, 0x231a0)) == voiceA && rd<uint8_t>(CH(i, 0x2319e)) == 0) foundA = true; // UNVERIFIED: not executed by the recorded runs
                    else if (rd<uint8_t>(CH(i, 0x2319d)) == 0 && rd<uint8_t>(CH(i, 0x231a0)) == voiceB && rd<uint8_t>(CH(i, 0x2319e)) == 0) foundB = true;
                }
            }
            if (foundA && foundB) // UNVERIFIED: not executed by the recorded runs
            {
                m_io.sdSetParam((voiceSelector(voiceA) | 0x200) & 0xffff, uint16_t(pitch)); // UNVERIFIED: not executed by the recorded runs
                wr<uint16_t>(at(G_voice_pitch16) + voiceA * 2, uint16_t(pitch));
                m_io.sdSetParam((voiceSelector(voiceB) | 0x200) & 0xffff, uint16_t(pitch));
                wr<uint16_t>(at(G_voice_pitch16) + voiceB * 2, uint16_t(pitch));
                setg<uint32_t>(G_unk_ede4_32, 0);
            }
        }
    }

    // image 0xe43c: PollVoiceStates: refreshes the per-voice state byte from ENVX (a voice whose envelope has run out goes back to 0)
    void Driver::f_e43c()
    {
        if (g<int32_t>(G_unk_edfc_32) == 0) return;
        for (uint32_t voice = 0; voice < 0x30; ++voice)
        {
            const uint32_t state = at(G_voice_state8) + voice;
            if (rd<uint8_t>(state) != 2)
            {
                if (rd<uint8_t>(state) != 4)
                {
                    if (m_io.sdGetParam((voiceSelector(voice) | 0x500) & 0xffff) == 0)
                    {
                        if (rd<uint8_t>(state) != 0)
                        {
                            wr<uint8_t>(state, 0);
                            wr<uint32_t>(at(G_voice_count32) + voice * 4, 0);
                        }
                        continue;
                    }
                }
                wr<uint8_t>(state, 1);
            }
        }
    }

    // image 0xe530: ServiceSFXAutoStop: counts down the per-voice counters of the SFX voices and keys them off (end address 0x5000, release) when they run out
    void Driver::f_e530()
    {
        for (uint32_t core = 0; core < 2; ++core)
        {
            uint32_t keyOff = 0;                               // uVar7
            const uint32_t switchState = m_io.sdGetSwitch((core & 0xffff) | 0x1700);
            for (uint32_t i = 0; i < 0x18; ++i)
            {
                const uint32_t voice = core * 0x18 + i;
                if (rd<uint8_t>(at(G_voice_state8) + voice) == 1)
                {
                    const int32_t counter = rd<int32_t>(at(G_voice_count32) + voice * 4);
                    if (counter != 0)
                    {
                        if (counter == 1) // UNVERIFIED: not executed by the recorded runs
                        {
                            m_io.sdSetAddr(((core | i * 2) & 0xffff) | 0x2140, 0x5000); // UNVERIFIED: not executed by the recorded runs
                            wr<int32_t>(at(G_voice_count32) + voice * 4, -1);
                        }
                        else if (((int32_t(switchState) >> (i & 0x1f)) & 1u) == 1) // UNVERIFIED: not executed by the recorded runs
                        {
                            if (counter == -1) // UNVERIFIED: not executed by the recorded runs
                            {
                                m_io.sdSetParam(((core | i * 2) & 0xffff) | 0x400, 0x1fc0); // UNVERIFIED: not executed by the recorded runs
                                wr<int32_t>(at(G_voice_count32) + voice * 4, 0);
                                keyOff |= 1u << (i & 0x1f);
                            }
                            else wr<int32_t>(at(G_voice_count32) + voice * 4, counter - 1); // UNVERIFIED: not executed by the recorded runs
                        }
                    }
                }
            }
            if (keyOff != 0)
            {
                m_io.waitSema(g<int32_t>(G_sema_spu32)); // UNVERIFIED: not executed by the recorded runs
                m_io.sdSetSwitch((core & 0xffff) | 0x1600, keyOff);
                m_io.delayThread(0x28);
                m_io.signalSema(g<int32_t>(G_sema_spu32));
            }
            m_io.sdSetSwitch((core & 0xffff) | 0x1700, 0);
        }
    }

    // image 0xddb0: StreamService: one step of a channel's advance/start state machine (`mode` 1: a MIB child's step; 0: the channel's own); returns -1 on a failed key-on
    uint32_t Driver::f_ddb0(int32_t ch, int32_t mode)
    {
        if (mode == 1) setg<int32_t>(G_cd_stream32, ch);
        if (rd<uint8_t>(CH(ch, 0x2319c)) != 1) return 0;
        const uint8_t status = rd<uint8_t>(CH(ch, 0x2319d));
        setg<uint32_t>(G_load_state32, 1);
        if (status == 5)
        {
            if (mode != 1)
            {
                f_9340(ch, rd<int32_t>(CH(ch, 0x231d0)), at(0x16f74));
                return 0;
            }
            const int32_t parent = rd<int32_t>(CH(ch, 0x23280));
            f_881c(g<uint32_t>(G_cd_stream32), rd<int32_t>(CH(parent, 0x231d0)), 2, at(0x17158));
            return 0;
        }
        if (status != 6)
        {
            if (status == 1)
            {
                if (rd<uint8_t>(CH(ch, 0x2319e)) > 1)
                {
                    setg<int32_t>(G_cd_stream32, ch);
                    wr<uint8_t>(CH(ch, 0x2319d), 7);
                    if (rd<uint8_t>(CH(g<int32_t>(G_cd_stream32), 0x2319d)) == 7) wr<uint8_t>(CH(g<int32_t>(G_cd_stream32), 0x2319d), 0);
                    setg<uint32_t>(G_load_stream32, 0xffffffffu);
                    setg<uint32_t>(G_load_state32, 0);
                    return 0;
                }
                if (rd<int32_t>(CH(ch, 0x2331c)) != 0 || rd<uint8_t>(CH(ch, 0x2319e)) != 0)
                {
                    if (int32_t(f_fe9c(ch)) != -1)
                    {
                        if (rd<uint8_t>(CH(ch, 0x2319e)) == 0) wr<uint8_t>(at(G_voice_state8) + rd<uint8_t>(CH(ch, 0x231a0)), 1);
                        if (uint32_t(rd<uint8_t>(CH(ch, 0x2319f))) - 2 < 2)
                        {
                            wr<uint8_t>(CH(ch, 0x2319d), 0);
                            if (rd<int8_t>(CH(ch, 0x232b7)) == 1)
                            {
                                setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
                                return 0xffffffffu;
                            }
                        }
                        else
                        {
                            wr<uint8_t>(CH(ch, 0x2319d), 7);
                            setg<int32_t>(G_cd_stream32, ch);
                            if (rd<uint8_t>(CH(ch, 0x2319d)) == 7) wr<uint8_t>(CH(ch, 0x2319d), 0);
                            setg<uint32_t>(G_load_stream32, 0xffffffffu);
                        }
                        setg<uint32_t>(G_load_state32, 0);
                        return 0;
                    }
                    if (rd<int8_t>(CH(ch, 0x232b7)) == 1) setg<uint32_t>(G_load_stream32, 0xffffffffu); // UNVERIFIED: not executed by the recorded runs
                    m_io.print(at(0x1cb08), 0, 0, 0);
                }
                setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
                return 0xffffffffu;
            }
            if (status != 0)
            {
                setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
                return 0;
            }
            if (rd<uint8_t>(CH(ch, 0x2319e)) < 2)
            {
                const uint8_t phase = rd<uint8_t>(CH(ch, 0x2319f));
                if (phase == 0)
                {
                    if (mode == 1) f_881c(uint32_t(ch), rd<int32_t>(CH(ch, 0x231d4)), 0, at(0x170c0));
                    else f_9340(ch, rd<int32_t>(CH(ch, 0x231d4)), at(0x18a20));
                }
                else if (phase == 1)
                {
                    if (mode == 1) f_881c(uint32_t(ch), rd<int32_t>(CH(ch, 0x231d4)), 1, at(0x1710c));
                    else f_9340(ch, rd<int32_t>(CH(ch, 0x231d4)), at(0x189b0));
                }
                else if (phase == 3 && rd<uint8_t>(CH(ch, 0x2319e)) == 1 && g<uint8_t>(G_pcm_stage8) == 1) // UNVERIFIED: not executed by the recorded runs
                {
                    setg<uint8_t>(G_pcm_stage8, 2); // UNVERIFIED: not executed by the recorded runs
                    setg<uint32_t>(G_pcm_half32, m_io.sdBlockTransStatus(0, 0) >> 24);
                }
                if (uint32_t(rd<uint8_t>(CH(ch, 0x2319f))) - 2 < 2)
                {
                    setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
                    return 0;
                }
                return 0;
            }
            setg<uint32_t>(G_unk_ed30_32, 0);
            const uint32_t size = rd<uint8_t>(CH(ch, 0x2319e)) < 2 ? rd<uint32_t>(CH(ch, 0x231d4)) : rd<uint32_t>(CH(ch, 0x231d0));
            f_9340(ch, int32_t(size), at(0x193f4));
            return 0;
        }
        setg<int32_t>(G_cd_stream32, ch);
        f_881c(uint32_t(ch), rd<int32_t>(CH(ch, 0x231d0)), 4, at(0x171a4));
        setg<uint32_t>(G_load_stream32, 0xffffffffu);
        return 0;
    }

    // the voice set-up the key-on repeats (see the declaration)
    void Driver::keyOnVoiceSetup(uint32_t voice, uint32_t volumeL, uint32_t volumeR, uint32_t pitch, uint32_t adsr, uint32_t address)
    {
        const uint32_t selector = voiceSelector(voice);
        f_1621c(voice, volumeL, volumeR, 0);
        setPitchOfVoice(voice, uint16_t(pitch));
        m_io.sdSetParam((selector | 0x300) & 0xffff, uint16_t((adsr & 0xff) << 8 | 0xff));
        m_io.sdSetParam((selector | 0x400) & 0xffff, uint16_t((uint32_t(int32_t(adsr) >> 8) | 0x1fc0) & 0xffff));
        m_io.sdSetAddr((selector | 0x2040) & 0xffff, address);
    }

    void Driver::keyOnVoiceSilent(uint32_t voice, uint32_t pitch)
    {
        const uint32_t selector = voiceSelector(voice); // UNVERIFIED: not executed by the recorded runs
        f_1621c(voice, 0, 0, 1);
        setPitchOfVoice(voice, uint16_t(pitch));
        m_io.sdSetParam((selector | 0x300) & 0xffff, 0xff);
        m_io.sdSetParam((selector | 0x400) & 0xffff, 0x1fc0);
        m_io.sdSetAddr((selector | 0x2040) & 0xffff, 0x5000);
    }

    // image 0xfe9c: SOUND_StreamKeyOn: starts the voice(s) of a stream: sets volume, pitch, ADSR and start address of each and keys them on (a MIB child waits for its siblings
    // and the parent keys on the whole group); returns -1 when a sibling is not ready
    uint32_t Driver::f_fe9c(int32_t ch)
    {
        const int32_t parent = rd<int32_t>(CH(ch, 0x23280));
        uint32_t groupMask0 = 0, groupMask1 = 0;               // uStack_7c, uStack_78: the voices of the group, per core
        uint32_t otherCore = 0xffffffffu;                      // uStack_70
        uint32_t core = 0;                                     // uStack_74
        uint32_t coreBits = 0, otherBits = 0;                  // uStack_6c, uStack_68
        if (parent == -1)
        {
            wr<uint8_t>(CH(ch, 0x2328c), 1);
            if (rd<uint8_t>(CH(ch, 0x2319e)) == 0)
            {
                core = voiceCore(rd<uint8_t>(CH(ch, 0x231a0)));
                coreBits = 1u << (voiceInCore(rd<uint8_t>(CH(ch, 0x231a0))) & 0x1f);
                if (rd<uint16_t>(CH(ch, 0x232da)) != 0)
                {
                    for (uint32_t k = 0; k < rd<uint16_t>(CH(ch, 0x232da)); ++k) // UNVERIFIED: not executed by the recorded runs
                    {
                        const uint32_t extra = rd<uint16_t>(CH(ch, 0x232c8) + k * 2); // UNVERIFIED: not executed by the recorded runs
                        const uint32_t extraCore = voiceCore(int32_t(extra));
                        const uint32_t extraBit = voiceInCore(int32_t(extra));
                        if (extraCore == core) coreBits |= 1u << (extraBit & 0x1f);
                        else otherBits |= 1u << (extraBit & 0x1f);
                    }
                    otherCore = (core + 1) & 1; // UNVERIFIED: not executed by the recorded runs
                }
            }
            if (rd<int8_t>(CH(ch, 0x23298)) != 1)
            {
                if (rd<uint8_t>(CH(ch, 0x2319e)) != 1)
                {
                    if (rd<uint8_t>(CH(ch, 0x2319e)) != 0) return 0;
                    const uint32_t voice = rd<uint8_t>(CH(ch, 0x231a0));
                    const uint16_t pitch0 = rd<uint16_t>(at(G_voice_pitch16) + voice * 2);   // uVar4
                    if (rd<int8_t>(CH(ch, 0x232b5)) == 0)
                    {
                        if (rd<uint8_t>(at(G_voice_flag8) + voice) == 0) wr<uint16_t>(CH(ch, 0x231a6), pitch0);
                        keyOnVoiceSetup(rd<uint8_t>(CH(ch, 0x231a0)), uint32_t(int32_t(rd<int16_t>(CH(ch, 0x231a2)))), uint32_t(int32_t(rd<int16_t>(CH(ch, 0x231a4)))),
                                        uint32_t(int32_t(rd<int16_t>(CH(ch, 0x231a6)))), rd<uint32_t>(CH(ch, 0x231b8)), rd<uint32_t>(CH(ch, 0x23154)));
                        for (uint32_t k = 0; k < rd<uint16_t>(CH(ch, 0x232da)); ++k)
                        {
                            const uint32_t extra = rd<uint16_t>(CH(ch, 0x232c8) + k * 2); // UNVERIFIED: not executed by the recorded runs
                            keyOnVoiceSetup(extra, rd<uint16_t>(CH(ch, 0x232ce) + k * 2), rd<uint16_t>(CH(ch, 0x232d4) + k * 2), uint32_t(int32_t(rd<int16_t>(CH(ch, 0x231a6)))),
                                            rd<uint32_t>(CH(ch, 0x231b8)), rd<uint32_t>(CH(ch, 0x23154)));
                            wr<uint8_t>(at(G_voice_state8) + extra, 4);
                        }
                        m_io.waitSema(g<int32_t>(G_sema_spu32));
                        m_io.sdSetSwitch((core & 0xffff) | 0x1500, coreBits);
                        if (otherCore != 0xffffffffu) m_io.sdSetSwitch((otherCore & 0xffff) | 0x1500, otherBits);
                        wr<uint8_t>(at(G_voice_state8) + rd<uint8_t>(CH(ch, 0x231a0)), 4);
                        m_io.delayThread(0x28);
                        m_io.signalSema(g<int32_t>(G_sema_spu32));
                    }
                    else
                    {
                        m_io.sdSetAddr((voiceSelector(rd<uint8_t>(CH(ch, 0x231a0))) | 0x2140) & 0xffff, rd<uint32_t>(CH(ch, 0x23154))); // UNVERIFIED: not executed by the recorded runs
                        for (uint32_t k = 0; k < rd<uint16_t>(CH(ch, 0x232da)); ++k)
                        {
                            const uint32_t extra = rd<uint16_t>(CH(ch, 0x232c8) + k * 2); // UNVERIFIED: not executed by the recorded runs
                            m_io.sdSetAddr((voiceSelector(extra) | 0x2140) & 0xffff, rd<uint32_t>(CH(ch, 0x23154)));
                        }
                    }
                    const uint32_t own = rd<uint8_t>(CH(ch, 0x231a0));
                    if (rd<uint8_t>(at(G_voice_flag8) + own) != 0) wr<uint16_t>(at(G_voice_pitch16) + own * 2, pitch0);
                    return 0;
                }
                if (g<uint8_t>(G_pcm_paused8) != 0) return 0; // UNVERIFIED: not executed by the recorded runs
                startPcm();
                return 0;
            }
            // the stream starts silent (resident voices)
            if (rd<uint8_t>(CH(ch, 0x2319e)) != 0) return 0; // UNVERIFIED: not executed by the recorded runs
            const uint32_t voice = rd<uint8_t>(CH(ch, 0x231a0));
            const uint16_t pitch0 = rd<uint16_t>(at(G_voice_pitch16) + voice * 2);
            keyOnVoiceSilent(voice, pitch0);
            for (uint32_t k = 0; k < rd<uint16_t>(CH(ch, 0x232da)); ++k)
                keyOnVoiceSilent(rd<uint16_t>(CH(ch, 0x232c8) + k * 2), pitch0);
            m_io.waitSema(g<int32_t>(G_sema_spu32));
            m_io.sdSetSwitch((core & 0xffff) | 0x1500, coreBits);
            if (otherBits != 0) m_io.sdSetSwitch((otherCore & 0xffff) | 0x1500, otherBits);
        }
        else
        {
            if (rd<uint8_t>(CH(parent, 0x2328c)) == 1) return 0;
            const int32_t count = g<int32_t>(G_channel_count32);
            for (int32_t i = 0; i < count; ++i)
            {
                if (rd<int32_t>(CH(i, 0x23280)) != parent) continue;
                if (rd<uint8_t>(CH(i, 0x2327c)) != rd<uint8_t>(CH(ch, 0x2327c))) return 0xffffffffu;
                if (rd<uint8_t>(CH(i, 0x2327c)) == 0) return 0xffffffffu;
                const uint32_t voice = rd<uint8_t>(CH(i, 0x231a0));
                if (voice < 0x18) groupMask0 |= 1u << (voice & 0x1f);
                else groupMask1 |= 1u << ((voice - 0x18) & 0x1f); // UNVERIFIED: not executed by the recorded runs
                for (uint32_t k = 0; k < rd<uint16_t>(CH(i, 0x232da)); ++k)
                {
                    const uint32_t extra = rd<uint16_t>(CH(i, 0x232c8) + k * 2); // UNVERIFIED: not executed by the recorded runs
                    if (extra < 0x18) groupMask0 |= 1u << (extra & 0x1f);
                    else groupMask1 |= 1u << ((extra - 0x18) & 0x1f);
                }
            }
            wr<uint8_t>(CH(parent, 0x2328c), 1);
            wr<uint32_t>(CH(parent, 0x23290), groupMask0);
            wr<uint32_t>(CH(parent, 0x23294), groupMask1);
            if (rd<int8_t>(CH(parent, 0x23298)) == 1)
            {
                const uint8_t voiceFlag = rd<uint8_t>(at(G_voice_flag8) + rd<uint8_t>(CH(ch, 0x231a0)));   // cVar1 // UNVERIFIED: not executed by the recorded runs
                for (int32_t i = 0; i < g<int32_t>(G_channel_count32); ++i)
                {
                    if (rd<int32_t>(CH(i, 0x23280)) != rd<int32_t>(CH(ch, 0x23280))) continue; // UNVERIFIED: not executed by the recorded runs
                    const uint16_t pitch0 = rd<uint16_t>(at(G_voice_pitch16) + rd<uint8_t>(CH(ch, 0x231a0)) * 2);
                    if (voiceFlag == 0) wr<uint16_t>(CH(i, 0x231a6), pitch0);
                    keyOnVoiceSilent(rd<uint8_t>(CH(i, 0x231a0)), uint32_t(int32_t(rd<int16_t>(CH(i, 0x231a6)))));
                    for (uint32_t k = 0; k < rd<uint16_t>(CH(i, 0x232da)); ++k)
                        keyOnVoiceSilent(rd<uint16_t>(CH(i, 0x232c8) + k * 2), uint32_t(int32_t(rd<int16_t>(CH(i, 0x231a6)))));
                    if (voiceFlag != 0)
                    {
                        wr<uint16_t>(at(G_voice_pitch16) + rd<uint8_t>(CH(i, 0x231a0)) * 2, pitch0); // UNVERIFIED: not executed by the recorded runs
                        for (uint32_t k = 0; k < rd<uint16_t>(CH(i, 0x232da)); ++k)
                            wr<uint16_t>(at(G_voice_pitch16) + uint32_t(rd<uint16_t>(CH(i, 0x232c8) + k * 2)) * 2, pitch0);
                    }
                }
            }
            else
            {
                const uint8_t voiceFlag = rd<uint8_t>(at(G_voice_flag8) + rd<uint8_t>(CH(ch, 0x231a0)));   // cVar1
                const uint16_t pitch0 = rd<uint16_t>(at(G_voice_pitch16) + rd<uint8_t>(CH(ch, 0x231a0)) * 2);
                for (int32_t i = 0; i < g<int32_t>(G_channel_count32); ++i)
                {
                    if (rd<int32_t>(CH(i, 0x23280)) != rd<int32_t>(CH(ch, 0x23280))) continue;
                    if (rd<int8_t>(CH(ch, 0x232b5)) == 0)
                    {
                        if (voiceFlag == 0) wr<uint16_t>(CH(ch, 0x231a6), pitch0);
                        const uint32_t voice = rd<uint8_t>(CH(i, 0x231a0));
                        keyOnVoiceSetup(voice, uint32_t(int32_t(rd<int16_t>(CH(i, 0x231a2)))), uint32_t(int32_t(rd<int16_t>(CH(i, 0x231a4)))),
                                        uint32_t(int32_t(rd<int16_t>(CH(ch, 0x231a6)))), rd<uint32_t>(CH(i, 0x231b8)), rd<uint32_t>(CH(i, 0x23154)));
                        wr<uint8_t>(at(G_voice_state8) + rd<uint8_t>(CH(i, 0x231a0)), 4);
                        for (uint32_t k = 0; k < rd<uint16_t>(CH(i, 0x232da)); ++k)
                        {
                            const uint32_t extra = rd<uint16_t>(CH(i, 0x232c8) + k * 2); // UNVERIFIED: not executed by the recorded runs
                            keyOnVoiceSetup(extra, rd<uint16_t>(CH(i, 0x232ce) + k * 2), rd<uint16_t>(CH(i, 0x232d4) + k * 2), uint32_t(int32_t(rd<int16_t>(CH(ch, 0x231a6)))),
                                            rd<uint32_t>(CH(i, 0x231b8)), rd<uint32_t>(CH(i, 0x23154)));
                            wr<uint8_t>(at(G_voice_state8) + extra, 4);
                        }
                    }
                    else
                    {
                        m_io.sdSetAddr((voiceSelector(rd<uint8_t>(CH(ch, 0x231a0))) | 0x2140) & 0xffff, rd<uint32_t>(CH(i, 0x23154))); // UNVERIFIED: not executed by the recorded runs
                        for (uint32_t k = 0; k < rd<uint16_t>(CH(ch, 0x232da)); ++k)
                        {
                            const uint32_t extra = rd<uint16_t>(CH(ch, 0x232c8) + k * 2); // UNVERIFIED: not executed by the recorded runs
                            m_io.sdSetAddr((voiceSelector(extra) | 0x2140) & 0xffff, rd<uint32_t>(CH(i, 0x23154)));
                        }
                    }
                    if (voiceFlag != 0)
                    {
                        wr<uint16_t>(at(G_voice_pitch16) + rd<uint8_t>(CH(i, 0x231a0)) * 2, pitch0); // UNVERIFIED: not executed by the recorded runs
                        for (uint32_t k = 0; k < rd<uint16_t>(CH(i, 0x232da)); ++k)
                            wr<uint16_t>(at(G_voice_pitch16) + uint32_t(rd<uint16_t>(CH(i, 0x232c8) + k * 2)) * 2, pitch0);
                    }
                }
            }
            if (rd<int8_t>(CH(ch, 0x232b5)) != 0) return 0;
            m_io.waitSema(g<int32_t>(G_sema_spu32));
            if (groupMask0 != 0) m_io.sdSetSwitch(0x1500, groupMask0);
            if (groupMask1 != 0) m_io.sdSetSwitch(0x1501, groupMask1);
        }
        m_io.delayThread(0x28);
        m_io.signalSema(g<int32_t>(G_sema_spu32));
        return 0;
    }

    // image 0x16ed8: StreamStopIfSilent: stops a stream (not a PCM one) whose voice's envelope has run out
    void Driver::f_16ed8(int32_t ch)
    {
        if (rd<uint8_t>(CH(ch, 0x2319e)) != 1)
        {
            const uint32_t selector = voiceSelector(rd<uint8_t>(CH(ch, 0x231a0)));
            if (m_io.sdGetParam((selector | 0x500) & 0xffff) == 0) stopStream(uint32_t(ch), 0);
        }
    }

    // image 0x112b8: SOUND_CheckSPUMemory: checks that [address, address + size) lies in SPU RAM above the driver's base and outside the reverb work areas; returns -1 and prints when not
    uint32_t Driver::f_112b8(uint32_t address, int32_t size)
    {
        int32_t problem = 0;                                   // iVar3
        uint32_t areaStart = 0;                                // uVar5
        int32_t core = 0;                                      // iVar6
        const uint32_t end = address + uint32_t(size);         // uVar7
        if (end < 0x200000)
        {
            if (address < 0x5010) problem = 3;
            else
            {
                for (uint32_t i = 0; i < 2; ++i)
                {
                    if (problem == 0 && rd<int32_t>(at(G_reverb_size32) + i * 4) != 0)
                    {
                        const uint32_t areaEnd = rd<uint32_t>(at(G_reverb_area32) + i * 4);
                        areaStart = areaEnd - rd<uint32_t>(at(G_reverb_size32) + i * 4) + 1;
                        if ((address <= areaStart && areaStart < end) || (areaStart <= address && address <= areaEnd)) problem = 1;
                        if (address <= areaStart && areaEnd < end) problem = 1;
                    }
                }
                core = 2;                                      // as the module has it: the core number printed is the loop's end value
            }
        }
        else problem = 2; // UNVERIFIED: not executed by the recorded runs
        if (problem == 0) return 0;
        m_io.print(at(0x1d8a4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        if (problem == 1)
        {
            m_io.print(at(0x1d8c8), address, uint32_t(size), uint32_t(core)); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d910), uint32_t(core), areaStart, rd<uint32_t>(at(G_reverb_area32) + uint32_t(core) * 4));
            return 0xffffffffu;
        }
        if (problem == 2) // UNVERIFIED: not executed by the recorded runs
        {
            m_io.print(at(0x1d93c), address, uint32_t(size), 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d980), end, 0, 0);
            return 0xffffffffu;
        }
        if (problem != 3) return 0xffffffffu; // UNVERIFIED: not executed by the recorded runs
        m_io.print(at(0x1d9a4), address, 0, 0);
        return 0xffffffffu;
    }

    // image 0x14e70: SOUND_SetVoiceVolumeSlide (message 96): records the target volumes of a voice and starts the slide
    void Driver::f_14e70(uint32_t voice, int32_t volumeL, int32_t volumeR)
    {
        const int32_t count = g<int32_t>(G_channel_count32); // UNVERIFIED: not executed by the recorded runs
        wr<uint16_t>(at(G_voice_vol_l16) + voice * 2, uint16_t(volumeL));
        wr<uint16_t>(at(G_voice_vol_r16) + voice * 2, uint16_t(volumeR));
        for (int32_t i = 0; i < count; ++i)
        {
            if (rd<uint8_t>(CH(i, 0x2319c)) == 1 && voice == rd<uint8_t>(CH(i, 0x231a0))) // UNVERIFIED: not executed by the recorded runs
            {
                wr<uint16_t>(CH(i, 0x231a2), uint16_t(volumeL)); // UNVERIFIED: not executed by the recorded runs
                wr<uint16_t>(CH(i, 0x231a4), uint16_t(volumeR));
            }
        }
        const uint32_t selector = voiceCore(int32_t(voice)) | voiceInCore(int32_t(voice)) * 2; // UNVERIFIED: not executed by the recorded runs
        const uint32_t currentL = m_io.sdGetParam((selector & 0xffff) | 0x600);
        const uint32_t currentR = m_io.sdGetParam((selector & 0xffff) | 0x700);
        const uint8_t directionL = int32_t((currentL & 0xffff) >> 1) < volumeL ? 1 : 0xff;
        const uint8_t directionR = int32_t((currentR & 0xffff) >> 1) < volumeR ? 1 : 0xff;
        const uint32_t slide = at(G_slide8) + voice * 0x18;
        wr<uint8_t>(slide + 5, volumeL > 0x3fff);
        wr<uint8_t>(slide + 0x11, volumeR > 0x3fff);
        wr<int32_t>(slide + 0xc, volumeR);
        wr<int32_t>(slide, volumeL);
        wr<uint8_t>(slide + 6, directionL);
        wr<uint8_t>(slide + 0x12, directionR);
        wr<uint8_t>(slide + 4, 1);
        wr<uint8_t>(slide + 0x10, 1);
    }

    // image 0x15054: VoiceVolSlideStep: one step of the slide of one side (`side` 0 left, 1 right) of a voice; returns 1 when the slide has reached its target
    uint32_t Driver::f_15054(int32_t voice, int32_t side)
    {
        const uint32_t core = uint32_t(voice / 0x18);          // uVar2 // UNVERIFIED: not executed by the recorded runs
        const int32_t inCore = voice % 0x18;                   // iVar12
        uint32_t readEntry, writeEntry;                        // uVar5, uVar11
        if (side == 0)
        {
            readEntry = 0x600; // UNVERIFIED: not executed by the recorded runs
            writeEntry = 0;
        }
        else
        {
            readEntry = 0x700; // UNVERIFIED: not executed by the recorded runs
            writeEntry = 0x100;
        }
        const uint32_t selector = core | uint32_t(inCore) * 2; // uVar8 // UNVERIFIED: not executed by the recorded runs
        const uint32_t slide = at(G_slide8) + uint32_t(side * 0xc + voice * 0x18);
        uint8_t mode = rd<uint8_t>(slide + 5);                 // cVar10
        const uint32_t target = rd<uint32_t>(slide);           // uVar6
        const uint8_t direction = rd<uint8_t>(slide + 6);      // bVar1
        uint32_t current = m_io.sdGetParam((selector & 0xffff) | readEntry) & 0xffff;   // uVar5
        const int32_t targetDoubled = int32_t(target * 2);     // iVar9
        if (mode == 1)
        {
            mode = 2; // UNVERIFIED: not executed by the recorded runs
            if (current < 0x8000)
            {
                m_io.sdSetParam((selector & 0xffff) | writeEntry, 0xa000); // UNVERIFIED: not executed by the recorded runs
                wr<uint8_t>(slide + 6, uint8_t(-int32_t(direction)));
                wr<uint8_t>(slide + 5, 2);
                return 0;
            }
        }
        else if (mode == 0 && current > 0x7fff) // UNVERIFIED: not executed by the recorded runs
        {
            m_io.sdSetParam((selector & 0xffff) | writeEntry, 0xb000); // UNVERIFIED: not executed by the recorded runs
            wr<uint8_t>(slide + 6, direction);
            wr<uint8_t>(slide + 5, 0);
            return 0;
        }
        int32_t distance;                                      // iVar7 // UNVERIFIED: not executed by the recorded runs
        if (mode == 2)
        {
            if (current == 0) current = 0xffff; // UNVERIFIED: not executed by the recorded runs
        }
        distance = int32_t(current) + int32_t(target) * -2; // UNVERIFIED: not executed by the recorded runs
        if (distance < 0) distance = -distance;
        if (targetDoubled < int32_t(current) && direction == 1) distance = 0;
        if (int32_t(current) < targetDoubled && int32_t(direction) == -1) distance = 0;   // never true: the direction byte is read zero-extended (as the module does)
        if (distance < 0x401)
        {
            m_io.sdSetParam(((core | uint32_t(inCore) * 2) & 0xffff) | writeEntry, uint16_t(target & 0xffff)); // UNVERIFIED: not executed by the recorded runs
            wr<uint8_t>(at(G_slide8) + uint32_t(side * 0xc + voice * 0x18) + 4, 0);
            return 1;
        }
        uint32_t value = uint32_t(f_196ac(distance));          // uVar3 // UNVERIFIED: not executed by the recorded runs
        if (mode == 0)
        {
            if (targetDoubled <= int32_t(current)) value |= 0xa000; // UNVERIFIED: not executed by the recorded runs
            else value |= 0x8000;
        }
        else if (targetDoubled < int32_t(current)) value = (value & 0xfff) | 0x9000; // UNVERIFIED: not executed by the recorded runs
        else if (targetDoubled > int32_t(current)) value = (value & 0xfff) | 0xb000;
        m_io.sdSetParam(((core | uint32_t(inCore) * 2) & 0xffff) | writeEntry, uint16_t(value & 0xffff));
        return 0;
    }

    // image 0x196ec: VolSlideTick: advances the volume slides of every voice that is playing
    void Driver::f_196ec()
    {
        for (int32_t voice = 0; voice < 0x30; ++voice)
        {
            const uint32_t slide = at(G_slide8) + uint32_t(voice) * 0x18;
            if (rd<uint8_t>(at(G_voice_state8) + uint32_t(voice)) == 0)
            {
                wr<uint8_t>(slide + 4, 0);
                wr<uint8_t>(slide + 0x10, 0);
            }
            if (rd<uint8_t>(slide + 4) == 1) f_15054(voice, 0);
            if (rd<uint8_t>(slide + 0x10) == 1) f_15054(voice, 1);
        }
    }

    // image 0x196ac: SlideRateCode: the rate code for a distance (0x23 + 4 * the first of the bits 0x2000 .. 0x400 set in distance / 2)
    int32_t Driver::f_196ac(int32_t distance)
    {
        int32_t i = 0; // UNVERIFIED: not executed by the recorded runs
        for (; i < 4; ++i)
            if (((distance / 2) & (0x2000 >> (i & 0x1f))) != 0) break;
        return i * 4 + 0x23;
    }

    // image 0x1621c: SetVoiceVolume: sets the volume of a voice (cancelling its slide); with `keep` 0 also the volume copied in the ADPCM channels playing on the voice
    void Driver::f_1621c(uint32_t voice, uint32_t volumeL, uint32_t volumeR, int32_t keep)
    {
        const uint32_t selector = voiceSelector(voice);
        wr<uint16_t>(at(G_voice_vol_l16) + voice * 2, uint16_t(volumeL));
        wr<uint16_t>(at(G_voice_vol_r16) + voice * 2, uint16_t(volumeR));
        wr<uint8_t>(at(G_slide8) + voice * 0x18 + 4, 0);       // image 0x19834: cancels the slide
        wr<uint8_t>(at(G_slide8) + voice * 0x18 + 0x10, 0);
        m_io.sdSetParam(selector & 0xffff, uint16_t(volumeL));
        m_io.sdSetParam((selector | 0x100) & 0xffff, uint16_t(volumeR));
        if (keep == 0)
        {
            const int32_t count = g<int32_t>(G_channel_count32);
            for (int32_t i = 0; i < count; ++i)
            {
                if (rd<uint8_t>(CH(i, 0x2319c)) == 1 && voice == rd<uint8_t>(CH(i, 0x231a0)) && rd<uint8_t>(CH(i, 0x2319e)) == 0)
                {
                    wr<uint16_t>(CH(i, 0x231a2), uint16_t(volumeL));
                    wr<uint16_t>(CH(i, 0x231a4), uint16_t(volumeR));
                }
            }
        }
    }

    // image 0x16028: SpuTransIntrHandler: libsd calls it when a transfer of the core it was registered for is done; clears the word it was registered with and wakes the streamer
    uint32_t Driver::f_16028(uint32_t channel, uint32_t argument)
    {
        (void)channel;
        wr<uint32_t>(argument, 0);
        m_io.iSignalSema(g<int32_t>(G_streamer_sema32));
        return 0;
    }

    // image 0x18800: Delay40us
    void Driver::f_18800()
    {
        m_io.delayThread(0x28); // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x2d50: shutdown of the DSP effect engine (the streamer runs it when CloseDsp, message 113, asked: no disc's traffic reaches it)
    void Driver::f_2d50()
    {
        if (g<int32_t>(G_dsp_thread32) > 0) // UNVERIFIED: not executed by the recorded runs
        {
            m_io.sdSetParam(0xf80, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.sdSetParam(0x1080, 0);
            m_io.sdBlockTrans(0, 2, 0, 0, 0);
            m_io.sdSetTransIntrHandler(0, 0, 0);
            m_io.deleteThread(g<int32_t>(G_dsp_thread32));
            setg<uint32_t>(G_dsp_thread32, 0);
            setg<uint8_t>(G_dsp_mode8, 0);
            f_2dd8();
        }
    }

    // image 0x2dd8: clears the DSP effect slots (three bytes of each of the eight) and the flag at 0x1ea01
    void Driver::f_2dd8()
    {
        for (uint32_t slot = 0; slot < 8; ++slot) // UNVERIFIED: not executed by the recorded runs
        {
            wr<uint8_t>(at(G_dsp_slots8) + slot * 0x30, 0); // UNVERIFIED: not executed by the recorded runs
            wr<uint8_t>(at(G_dsp_slots8) + slot * 0x30 + 1, 0);
            wr<uint8_t>(at(G_dsp_slots8) + slot * 0x30 + 2, 0);
        }
        setg<uint8_t>(G_dsp_slots_on8, 0); // UNVERIFIED: not executed by the recorded runs
    }
}

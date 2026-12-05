// MultiStream streamer engine, group B (task A5b): the chunk-done path (StreamReadyToDie, SOUND_HandleSPUTrans), the PCM auto-DMA layout, the queue of IOP -> SPU transfers
// per channel and its pump, the ADPCM ring half bookkeeping, and the delivery of a type-0x7e chunk to the EE (SOUND_TransferDataToEE, the reverse RPC). Translated from the release
// module; the image offset of each function is in its comment. See docs/snd/STREAM.md sections 5 to 7.
//
// Conventions of this file: `ch` is a channel index, `CH(ch, abs)` the field of channel `ch` that channel 0 has at image offset `abs`; `d` is the address of the channel's
// transfer descriptor (channel + 0x1a4, the module addresses its fields as `d + offset`). Every CpuSuspendIntr / CpuResumeIntr pair of the original is omitted (the host runs on one
// thread). The delivery functions' stage-callback pointer parameter (0x881c, 0x18948) is an IOP address (base + image offset), called through callStage(address - base, ...).
#include "ga2/snd/stream_driver.h"

#include <cstddef>

namespace ga2::snd::stream
{
    namespace
    {
        constexpr uint32_t G_cd_stream32 = 0x1f27c;         // channel id of the stream the CD reader serves
        constexpr uint32_t G_unk_1f254_32 = 0x1f254;        // size of the current CD request (a copy of its byte count)
        constexpr uint32_t G_unk_1edc8_32 = 0x1edc8;
        constexpr uint32_t G_channel_count32 = 0x1edd4;
        constexpr uint32_t G_load_stream32 = 0x1ee0c;
        constexpr uint32_t G_load_state32 = 0x1ee10;
        constexpr uint32_t G_dma_sema32 = 0x1ed10;          // the DMA-done semaphore (STREAM.md section 7)
        constexpr uint32_t G_streamer_sema32 = 0x1edf8;     // the streamer's semaphore
        constexpr uint32_t G_voice_pitch_cache16 = 0x1effc; // u16 per voice (the poll reads it for stage 0 and 7)
        constexpr uint32_t G_unk_22230_8 = 0x22230;         // u8 per voice
        constexpr uint32_t G_spu_tick_limit32 = 0x1f17c;
        constexpr uint32_t G_ee_xfer_count32 = 0x1f19c;
        constexpr uint32_t G_ee_xfer_size32 = 0x1f1a0;
        constexpr uint32_t G_pcm_buffer32 = 0x1f1ac;
        constexpr uint32_t G_pcm_size32 = 0x1f1b0;
        constexpr uint32_t G_pcm_cursor32 = 0x1f1b4;
        constexpr uint32_t G_pcm_mode8 = 0x1f1be;
        constexpr uint32_t G_pcm_type8 = 0x1f1bf;
        constexpr uint32_t G_pcm_paused8 = 0x1f1c4;
        constexpr uint32_t G_notify_on8 = 0x1f1c6;          // the poll's name for it: stream-to-EE RPC enabled
        constexpr uint32_t G_notify_bound8 = 0x1f1c7;       // the RPC client is bound (message 81)
        constexpr uint32_t G_notify_pre8 = 0x1f1c8;         // send the "about to deliver" call before a chunk
        constexpr uint32_t G_sif_dma_id32 = 0x1f1f0;        // the id of the last sceSifSetDma
        // the pending IOP -> SPU transfer record
        constexpr uint32_t G_unk_21d10_32 = 0x21d10;
        constexpr uint32_t G_unk_21d14_32 = 0x21d14;
        constexpr uint32_t G_unk_21d18_32 = 0x21d18;
        constexpr uint32_t G_unk_21d1c_32 = 0x21d1c;
        constexpr uint32_t G_unk_21d20_8 = 0x21d20;
        constexpr uint32_t G_unk_21d21_8 = 0x21d21;
        constexpr uint32_t G_unk_21d23_8 = 0x21d23;
        constexpr uint32_t G_unk_21d3c_8 = 0x21d3c;
        // the extern (SCREAM) transfer record
        constexpr uint32_t G_unk_221c0_32 = 0x221c0;
        constexpr uint32_t G_unk_221c4_32 = 0x221c4;
        constexpr uint32_t G_unk_221c8_32 = 0x221c8;
        constexpr uint32_t G_unk_221cc_8 = 0x221cc;
        // the stream-to-EE RPC: the 0x28-byte send buffer, the 0x40-byte receive buffer and the client structure
        constexpr uint32_t G_ee_send = 0x221d0;
        constexpr uint32_t G_ee_recv = 0x22ae0;
        constexpr uint32_t G_ee_client = 0x22b20;

        // the libsd register selector of a voice: core | voice in core << 1 | register
        constexpr uint32_t regSelector(uint32_t voice, uint32_t reg) { return voice / 0x18 | (voice % 0x18) * 2 | reg; }
    }

    // `abs` is an image offset of channel 0 (as the module's code has it): the same field of channel `ch`
    #define CH(ch, abs) (chan(ch) + ((abs) - kChannelBase))

    // ---- helpers (stream_engine_b.inc) ----

    // 0x13d00, 0x1433c, 0x14514, 0x1909c: the pending IOP -> SPU transfer {source, destination, size}, limited per pass in polling mode, and the channel's snapshot of it
    void Driver::setPendingXfer(uint32_t ch, uint32_t source, uint32_t destination, uint32_t size)
    {
        setg<uint32_t>(G_unk_21d10_32, source);
        setg<uint8_t>(G_unk_21d23_8, 1);
        setg<uint32_t>(G_unk_21d1c_32, size);
        if (g<uint8_t>(G_unk_21d3c_8) == 1 && g<uint32_t>(G_spu_tick_limit32) < size) setg<uint32_t>(G_unk_21d1c_32, g<uint32_t>(G_spu_tick_limit32));
        setg<uint8_t>(G_unk_21d21_8, 1);
        setg<uint8_t>(G_unk_21d20_8, uint8_t(ch));
        setg<uint32_t>(G_unk_21d14_32, destination);
        setg<uint32_t>(G_unk_21d18_32, size);
        wr<uint32_t>(CH(ch, 0x23374), source);
        wr<uint32_t>(CH(ch, 0x23378), destination);
        wr<uint32_t>(CH(ch, 0x2337c), size);
    }

    // sysclib memset
    void Driver::memsetIop(uint32_t address, uint8_t value, uint32_t bytes)
    {
        for (uint32_t i = 0; i < bytes; ++i) wr<uint8_t>(address + i, value); // UNVERIFIED: not executed by the recorded runs
    }

    // 0x1288c: the 4-word copy loop (lw x4, sw x4; the original uses lwl/lwr/swl/swr when either address is unaligned: the same bytes move)
    void Driver::copyBlock512(uint32_t source, uint32_t destination)
    {
        for (uint32_t i = 0; i < 0x200; i += 16) // UNVERIFIED: not executed by the recorded runs
        {
            const uint32_t t1 = rd<uint32_t>(source + i); // UNVERIFIED: not executed by the recorded runs
            const uint32_t t2 = rd<uint32_t>(source + i + 4);
            const uint32_t t3 = rd<uint32_t>(source + i + 8);
            const uint32_t t4 = rd<uint32_t>(source + i + 12);
            wr<uint32_t>(destination + i, t1);
            wr<uint32_t>(destination + i + 4, t2);
            wr<uint32_t>(destination + i + 8, t3);
            wr<uint32_t>(destination + i + 12, t4);
        }
    }

    // ---- the chunk-done path ----

    // image 0x7d98: StreamReadyToDie. `a2`: the half / chunk index, `a3`: a size, `a4`: the flag (0 first chunk, 1 / 3 whole buffer, 2 half).
    void Driver::f_7d98(uint32_t a1, int32_t a2, int32_t a3, int32_t a4)
    {
        int32_t iVar10 = 0;
        int32_t iVar7 = 0;
        uint32_t puVar9 = 0;
        int32_t iVar11 = 0;
        setg<uint32_t>(G_cd_stream32, a1);
        if (rd<uint8_t>(CH(a1, 0x2319f)) != 3)
        {
            const uint8_t bVar1 = rd<uint8_t>(CH(a1, 0x2319e));
            if (bVar1 < 2)
            {
                if (a4 == 1 || a4 == 3)
                {
                    iVar10 = rd<int32_t>(CH(a1, 0x23288)); // UNVERIFIED: not executed by the recorded runs
                    iVar7 = rd<int32_t>(CH(a1, 0x23154));
                    puVar9 = rd<uint32_t>(CH(a1, 0x2316c)) + rd<uint32_t>(CH(a1, 0x23284));
                }
                else
                {
                    int32_t iVar3 = 0;
                    if (a4 == 2)
                    {
                        iVar10 = rd<int32_t>(CH(a1, 0x23288)); // UNVERIFIED: not executed by the recorded runs
                        iVar7 = rd<int32_t>(CH(a1, 0x23154));
                        puVar9 = rd<uint32_t>(CH(a1, 0x2316c)) + rd<uint32_t>(CH(a1, 0x23284));
                        iVar3 = iVar10;
                    }
                    else
                    {
                        if (a4 != 0)
                        {
                            m_io.print(at(0x1c28c), uint32_t(a4), 0, 0); // UNVERIFIED: not executed by the recorded runs
                            return;
                        }
                        puVar9 = rd<uint32_t>(CH(a1, 0x2316c));
                        iVar10 = rd<int32_t>(CH(a1, 0x2329c));
                        iVar11 = int32_t(f_8398(int32_t(a1), puVar9));
                        iVar3 = rd<int32_t>(CH(a1, 0x231d4));
                        iVar7 = rd<int32_t>(CH(a1, 0x23154));
                    }
                    iVar7 = iVar7 + iVar3 * a2;
                }
                if (a4 != 1)
                {
                    if (rd<uint8_t>(CH(a1, 0x2319e)) == 0)
                    {
                        if (rd<uint8_t>(CH(a1, 0x232b8)) == 2)
                        {
                            iVar10 = rd<int32_t>(CH(a1, 0x232bc)); // UNVERIFIED: not executed by the recorded runs
                        }
                        else if (iVar10 == 0x10)
                        {
                            iVar10 = 0x20; // UNVERIFIED: not executed by the recorded runs
                            wr<uint32_t>(puVar9 + 0x10, 0);
                            wr<uint32_t>(puVar9 + 0x14, 0);
                            wr<uint32_t>(puVar9 + 0x18, 0);
                            wr<uint32_t>(puVar9 + 0x1c, 0);
                        }
                    }
                    else if (rd<uint8_t>(CH(a1, 0x2319e)) == 1) // UNVERIFIED: not executed by the recorded runs
                    {
                        const uint32_t uVar6 = uint32_t(rd<int32_t>(CH(a1, 0x232a0)) - iVar10) >> 2; // UNVERIFIED: not executed by the recorded runs
                        uint32_t uVar4 = 0;
                        uint32_t puVar5 = puVar9;
                        if (uVar6 != 0)
                        {
                            do // UNVERIFIED: not executed by the recorded runs
                            {
                                wr<uint32_t>(puVar5, 0); // UNVERIFIED: not executed by the recorded runs
                                uVar4 = uVar4 + 1;
                                puVar5 = puVar5 + 4;
                            } while (uVar4 < uVar6);
                        }
                    }
                }
                f_17cb8(int32_t(a1), puVar9 + uint32_t(iVar11), iVar7, iVar10 - iVar11, 2);
            }
            else if (bVar1 == 0x7f)
            {
                iVar11 = int32_t(f_8398(int32_t(a1), rd<uint32_t>(CH(a1, 0x2316c)))); // UNVERIFIED: not executed by the recorded runs
                f_17cb8(int32_t(a1), rd<uint32_t>(CH(a1, 0x2316c)) + uint32_t(iVar11), rd<int32_t>(CH(a1, 0x23154)), g<int32_t>(G_unk_1f254_32) - iVar11, 3);
                wr<int32_t>(CH(a1, 0x232e4), rd<int32_t>(CH(a1, 0x232e4)) + (g<int32_t>(G_unk_1f254_32) - iVar11));
            }
            else if (bVar1 == 0x7e)
            {
                if (rd<uint8_t>(CH(a1, 0x232b7)) == 0)
                {
                    if (g<int8_t>(G_notify_pre8) == 1)
                    {
                        f_12d84(a1 | 0x8000, rd<uint32_t>(CH(a1, 0x232e4)), rd<int32_t>(CH(a1, 0x2329c)), 1);
                    }
                    f_174b0(rd<uint32_t>(CH(a1, 0x2316c)), rd<uint32_t>(CH(a1, 0x23154)), rd<uint32_t>(CH(a1, 0x2329c)));
                    const int32_t size = rd<int32_t>(CH(a1, 0x2329c));
                    wr<int32_t>(CH(a1, 0x232e4), rd<int32_t>(CH(a1, 0x232e4)) + size);
                    setg<int32_t>(G_ee_xfer_size32, size);
                    setg<int32_t>(G_ee_xfer_count32, g<int32_t>(G_ee_xfer_count32) + 1);
                    f_12d84(a1, rd<uint32_t>(CH(a1, 0x232e4)), rd<int32_t>(CH(a1, 0x2329c)), 1);
                }
                const int8_t cVar2 = g<int8_t>(G_notify_on8);
                wr<int32_t>(CH(a1, 0x231b0), a3);
                if (cVar2 == 1 && g<int8_t>(G_notify_bound8) != 0)
                {
                    wr<uint8_t>(CH(a1, 0x231a0), 3);
                }
                else
                {
                    wr<uint8_t>(CH(a1, 0x231a0), 2); // UNVERIFIED: not executed by the recorded runs
                }
            }
            else if (bVar1 == 0x7d) // UNVERIFIED: not executed by the recorded runs
            {
                wr<int32_t>(CH(a1, 0x232e4), rd<int32_t>(CH(a1, 0x232e4)) + a3); // UNVERIFIED: not executed by the recorded runs
            }
        }
    }

    // image 0x8230: FirstHalfTransfer (the transfer of the first half of a chunk to the SPU side)
    void Driver::f_8230(int32_t a1, uint32_t a2, uint32_t a3)
    {
        uint32_t uVar3 = 0;
        uint32_t iVar5 = 0;
        uint32_t uVar2 = 0;
        if (rd<uint8_t>(CH(a1, 0x231a1)) != 2)
        {
            if (rd<uint8_t>(CH(a1, 0x2327b)) == 0)
            {
                if (rd<uint8_t>(CH(a1, 0x2319e)) == 0)
                {
                    iVar5 = rd<uint32_t>(CH(a1, 0x2316c));
                    const uint32_t iVar1 = f_8398(a1, iVar5);
                    iVar5 = iVar5 + iVar1;
                    uVar3 = 0;
                    if (a2 < rd<uint32_t>(CH(a1, 0x2329c)))
                    {
                        uVar2 = a2 - iVar1;
                    }
                    else
                    {
                        wr<uint8_t>(CH(a1, 0x2319f), 2); // UNVERIFIED: not executed by the recorded runs
                        uVar3 = 1;
                        uVar2 = rd<uint32_t>(CH(a1, 0x2329c)) - iVar1;
                    }
                }
                else
                {
                    uVar2 = 0; // UNVERIFIED: not executed by the recorded runs
                    if (rd<uint8_t>(CH(a1, 0x2319e)) == 1)
                    {
                        iVar5 = rd<uint32_t>(CH(a1, 0x2316c)); // UNVERIFIED: not executed by the recorded runs
                        uVar2 = a2;
                    }
                }
            }
            else
            {
                iVar5 = rd<uint32_t>(CH(a1, 0x2316c)) + rd<uint32_t>(CH(a1, 0x23284));
                uVar2 = rd<uint32_t>(CH(a1, 0x23288));
            }
            f_17cb8(a1, iVar5, rd<int32_t>(CH(a1, 0x23154)), int32_t(uVar2), uVar3);
        }
        (void)a3; // the third parameter is not used (it is passed on to 0x8398, which ignores it)
    }

    // image 0x8398: SkipStreamHeader: a "VAGp" / "MSVp" header at the start of the chunk is skipped (0x30 bytes) and its sample rate becomes the stream's pitch; returns the bytes skipped
    uint32_t Driver::f_8398(int32_t a1, uint32_t a2)
    {
        const uint32_t magic = rd<uint32_t>(a2);
        if (magic != 0x70474156 && magic != 0x7056534d) return 0;
        if (rd<uint8_t>(CH(a1, 0x232e0)) == 1 && rd<int8_t>(CH(a1, 0x232b5)) == 0 && rd<uint8_t>(CH(a1, 0x2319e)) == 0)
        {
            const uint32_t rate = rd<uint32_t>(a2 + 0x10);
            const uint16_t uVar3 = uint16_t((((rate >> 8 & 0xff00) | (rate >> 0x18)) << 0xc) / 48000);
            if (g<uint8_t>(G_unk_22230_8 + rd<uint8_t>(CH(a1, 0x231a0))) == 0)
            {
                wr<uint16_t>(CH(a1, 0x231a6), uVar3);
            }
            wr<uint16_t>(at(G_voice_pitch_cache16) + uint32_t(rd<uint8_t>(CH(a1, 0x231a0))) * 2, uVar3);
            if (rd<uint16_t>(CH(a1, 0x232da)) != 0)
            {
                int32_t iVar1 = 0; // UNVERIFIED: not executed by the recorded runs
                if (rd<uint16_t>(CH(a1, 0x232da)) != 0)
                {
                    do // UNVERIFIED: not executed by the recorded runs
                    {
                        // the original indexes the extra-voice array with the channel number here (a1 * 0x282), not with the loop counter
                        wr<uint16_t>(at(G_voice_pitch_cache16) + uint32_t(rd<uint16_t>(CH(a1, 0x232c8) + uint32_t(a1) * 2)) * 2, uVar3); // UNVERIFIED: not executed by the recorded runs
                        iVar1 = iVar1 + 1;
                    } while (iVar1 < int32_t(rd<uint16_t>(CH(a1, 0x232da))));
                }
            }
        }
        if (rd<uint8_t>(CH(a1, 0x2319e)) == 0x7f)
        {
            wr<int32_t>(CH(a1, 0x23168), rd<int32_t>(CH(a1, 0x23168)) - 0x30); // UNVERIFIED: not executed by the recorded runs
        }
        wr<int32_t>(CH(a1, 0x232a4), rd<int32_t>(CH(a1, 0x232a4)) - 0x30);
        wr<int32_t>(CH(a1, 0x23174), rd<int32_t>(CH(a1, 0x23174)) + 0x30);
        wr<int32_t>(CH(a1, 0x2320c), rd<int32_t>(CH(a1, 0x2320c)) + 0x30);
        wr<int32_t>(CH(a1, 0x23254), rd<int32_t>(CH(a1, 0x23254)) - 0x30);
        return 0x30;
    }

    // image 0x85c4: HandleSPUTrans_part
    void Driver::f_85c4(int32_t a1, int32_t a2, int32_t a3)
    {
        int32_t iVar4;
        int32_t iVar3;
        if (rd<uint8_t>(CH(a1, 0x2327b)) == 0)
        {
            iVar4 = rd<int32_t>(CH(a1, 0x2316c));
            iVar3 = rd<int32_t>(CH(a1, 0x23154)) + a3 * rd<int32_t>(CH(a1, 0x231d4));
        }
        else
        {
            a2 = rd<int32_t>(CH(a1, 0x23288));
            iVar4 = rd<int32_t>(CH(a1, 0x2316c)) + rd<int32_t>(CH(a1, 0x23284));
            iVar3 = rd<int32_t>(CH(a1, 0x23154)) + a3 * a2;
        }
        if (rd<uint8_t>(CH(a1, 0x2319e)) == 0 && (a3 == 0 || a3 == 1))
        {
            int32_t iVar1 = 0;
            if (rd<uint8_t>(CH(a1, 0x232b8)) != 0 && (iVar1 = 0, rd<uint32_t>(CH(a1, 0x2316c)) == rd<uint32_t>(CH(a1, 0x232c0))))
            {
                iVar1 = rd<int32_t>(CH(a1, 0x232bc));
                wr<uint8_t>(CH(a1, 0x232b8), 0);
            }
            if (iVar1 != 0)
            {
                a2 = iVar1;
            }
        }
        // the module's inlined copy of 0x17cb8 with the flag 0
        f_17cb8(a1, uint32_t(iVar4), iVar3, a2, 0);
    }

    // image 0x881c: SOUND_HandleSPUTrans (body): moves one chunk of the stream a1 (`a2` bytes; `a3`: 0 first, 1 second, 2 half, 4 loop) towards its destination by type
    // (0 / 1: the SPU ring or the PCM buffer; 0x7d: nothing is moved here, the CD read already went to IOP memory; 0x7e: the EE through 0x174b0 and the two RPC notifications; 0x7f: the
    // SPU RAM at the channel's destination address through the transfer queue 0x132e0), then calls the stage callback `a4` (an image offset) with 1.
    void Driver::f_881c(uint32_t a1, int32_t a2, int32_t a3, uint32_t a4)
    {
        f_7cc0(int32_t(a1));
        const uint8_t stage = rd<uint8_t>(CH(a1, 0x231a1));
        if (stage != 2)
        {
            const uint8_t bVar1 = rd<uint8_t>(CH(a1, 0x2319e));
            if (bVar1 < 2)
            {
                if (a3 == 2)
                {
                    f_8230(int32_t(a1), uint32_t(a2), stage);
                }
                else if (a3 == 4)
                {
                    const int32_t iVar5 = rd<int32_t>(CH(a1, 0x2316c)) + rd<int32_t>(CH(a1, 0x23284)) + a2 / 2;
                    int32_t iVar4;
                    if (rd<uint8_t>(CH(a1, 0x232b8)) == 0)
                    {
                        iVar4 = 0;
                    }
                    else
                    {
                        iVar4 = 0;
                        if (rd<uint32_t>(CH(a1, 0x2316c)) == rd<uint32_t>(CH(a1, 0x232c0)))
                        {
                            iVar4 = rd<int32_t>(CH(a1, 0x232bc));
                            wr<uint8_t>(CH(a1, 0x232b8), 0);
                        }
                    }
                    int32_t iVar7 = rd<int32_t>(CH(a1, 0x23288));
                    if (iVar4 != 0)
                    {
                        iVar7 = iVar4;
                    }
                    iVar4 = rd<int32_t>(CH(a1, 0x23154)) + iVar7;
                    // the module's inlined copy of 0x17cb8 with the flag 0
                    f_17cb8(int32_t(a1), uint32_t(iVar5), iVar4, iVar7, 0);
                }
                else
                {
                    f_85c4(int32_t(a1), a2, a3);
                }
            }
            else if (bVar1 == 0x7f)
            {
                const int32_t iVar5 = int32_t(f_8398(int32_t(a1), rd<uint32_t>(CH(a1, 0x2316c)))); // UNVERIFIED: not executed by the recorded runs
                const int32_t iVar4 = rd<int32_t>(CH(a1, 0x23154));
                const int32_t iVar3 = rd<int32_t>(CH(a1, 0x2316c)) + iVar5;
                a2 = a2 - iVar5;
                // the module's inlined copy of 0x17cb8 with the flag 3: a type-0x7f chunk goes to the SPU through the transfer queue (0x132e0 with kind 3)
                f_17cb8(int32_t(a1), uint32_t(iVar3), iVar4, a2, 3); // UNVERIFIED: not executed by the recorded runs
                wr<int32_t>(CH(a1, 0x232e4), rd<int32_t>(CH(a1, 0x232e4)) + a2);
                wr<int32_t>(CH(a1, 0x23154), rd<int32_t>(CH(a1, 0x23154)) + a2);
            }
            else if (bVar1 == 0x7e)
            {
                int32_t iVar5;
                if (rd<uint8_t>(CH(a1, 0x232b7)) == 0)
                {
                    if (g<int8_t>(G_notify_pre8) == 1)
                    {
                        f_12d84(a1 | 0x8000, rd<uint32_t>(CH(a1, 0x232e4)), a2, 1);
                    }
                    f_174b0(rd<uint32_t>(CH(a1, 0x2316c)), rd<uint32_t>(CH(a1, 0x23154)), uint32_t(a2));
                    setg<int32_t>(G_ee_xfer_size32, a2);
                    wr<int32_t>(CH(a1, 0x232e4), rd<int32_t>(CH(a1, 0x232e4)) + a2);
                    setg<int32_t>(G_ee_xfer_count32, g<int32_t>(G_ee_xfer_count32) + 1);
                    iVar5 = f_12d84(a1, rd<uint32_t>(CH(a1, 0x232e4)), a2, 0);
                }
                else
                {
                    iVar5 = rd<int32_t>(CH(a1, 0x23154)) + a2; // UNVERIFIED: not executed by the recorded runs
                }
                wr<int32_t>(CH(a1, 0x23154), iVar5);
                wr<int32_t>(CH(a1, 0x231b0), a2);
                wr<uint8_t>(CH(a1, 0x231a0), uint8_t((rd<uint8_t>(CH(a1, 0x231a0)) + 1u) & 1));
            }
            else if (bVar1 == 0x7d) // UNVERIFIED: not executed by the recorded runs
            {
                wr<int32_t>(CH(a1, 0x232e4), rd<int32_t>(CH(a1, 0x232e4)) + a2); // UNVERIFIED: not executed by the recorded runs
            }
            int8_t cVar2 = rd<int8_t>(CH(a1, 0x2327b));
            if (cVar2 == 2)
            {
                wr<uint8_t>(CH(a1, 0x231a1), rd<uint8_t>(CH(rd<uint32_t>(CH(a1, 0x23280)), 0x231a1)));
                cVar2 = rd<int8_t>(CH(a1, 0x2327b));
            }
            if (cVar2 == 0 || a3 != 2)
            {
                const int32_t iVar5 = rd<int32_t>(CH(a1, 0x23168)) - a2;
                wr<int32_t>(CH(a1, 0x2316c), rd<int32_t>(CH(a1, 0x2316c)) + a2);
                wr<int32_t>(CH(a1, 0x23168), iVar5);
                if (rd<uint8_t>(CH(a1, 0x2319e)) != 0x7d && iVar5 == 0)
                {
                    wr<uint32_t>(CH(a1, 0x23168), rd<uint32_t>(CH(a1, 0x231d0)));
                    wr<uint32_t>(CH(a1, 0x2316c), rd<uint32_t>(CH(a1, 0x23158)));
                }
                if (a3 != 2 && a3 != 4 && rd<uint8_t>(CH(a1, 0x2327b)) != 2 && g<int32_t>(G_unk_1edc8_32) == 1) return;
            }
            callStage(a4 - m_base, 1, 0, 0);
            return;
        }
        // stage 2
        if (rd<uint8_t>(CH(a1, 0x2327b)) == 0)
        {
            if (a3 == 2 || a3 == 4)
            {
                a3 = 0;
            }
            f_7d98(a1, a3, a2, 0);
        }
        else if (a3 == 2 || a3 == 4) // UNVERIFIED: not executed by the recorded runs
        {
            const uint32_t iVar5 = rd<uint32_t>(CH(a1, 0x23280)); // UNVERIFIED: not executed by the recorded runs
            if (rd<uint8_t>(CH(a1, 0x2327b)) == 1)
            {
                int32_t iVar4 = 0; // UNVERIFIED: not executed by the recorded runs
                if (0 < g<int32_t>(G_channel_count32))
                {
                    do // UNVERIFIED: not executed by the recorded runs
                    {
                        if (iVar5 == rd<uint32_t>(CH(iVar4, 0x23280))) // UNVERIFIED: not executed by the recorded runs
                        {
                            wr<uint8_t>(CH(iVar4, 0x231a1), rd<uint8_t>(CH(a1, 0x231a1))); // UNVERIFIED: not executed by the recorded runs
                            wr<uint32_t>(CH(iVar4, 0x231c8), rd<uint8_t>(CH(a1, 0x231a1)));
                        }
                        iVar4 = iVar4 + 1; // UNVERIFIED: not executed by the recorded runs
                    } while (iVar4 < g<int32_t>(G_channel_count32));
                }
            }
            if (rd<uint32_t>(CH(iVar5, 0x2329c)) < rd<uint32_t>(CH(iVar5, 0x231d0))) // UNVERIFIED: not executed by the recorded runs
            {
                if (a3 == 2) // UNVERIFIED: not executed by the recorded runs
                {
                    a3 = 0; // UNVERIFIED: not executed by the recorded runs
                    f_7d98(a1, a3, a2, 3);
                }
            }
            else if (a3 == 2) // UNVERIFIED: not executed by the recorded runs
            {
                f_7d98(a1, 0, rd<int32_t>(CH(a1, 0x23288)), 1); // UNVERIFIED: not executed by the recorded runs
                a3 = 1;
                wr<uint32_t>(CH(a1, 0x2316c), rd<uint32_t>(CH(a1, 0x2316c)) + rd<uint32_t>(CH(iVar5, 0x231d4)));
                a2 = rd<int32_t>(CH(a1, 0x23288));
                f_7d98(a1, a3, a2, 2);
            }
        }
        else
        {
            f_7d98(a1, a3, a2, 2); // UNVERIFIED: not executed by the recorded runs
            if (rd<uint8_t>(CH(a1, 0x2327b)) == 1)
            {
                int32_t iVar5 = 0; // UNVERIFIED: not executed by the recorded runs
                if (0 < g<int32_t>(G_channel_count32))
                {
                    do // UNVERIFIED: not executed by the recorded runs
                    {
                        if (rd<uint32_t>(CH(a1, 0x23280)) == rd<uint32_t>(CH(iVar5, 0x23280))) // UNVERIFIED: not executed by the recorded runs
                        {
                            wr<uint8_t>(CH(iVar5, 0x231a1), rd<uint8_t>(CH(a1, 0x231a1))); // UNVERIFIED: not executed by the recorded runs
                            wr<uint32_t>(CH(iVar5, 0x231c8), rd<uint8_t>(CH(a1, 0x231a1)));
                        }
                        iVar5 = iVar5 + 1; // UNVERIFIED: not executed by the recorded runs
                    } while (iVar5 < g<int32_t>(G_channel_count32));
                }
            }
        }
        wr<uint8_t>(CH(a1, 0x2319f), 3);
        setg<uint32_t>(G_load_state32, 0);
        callStage(a4 - m_base, 1, 0, 0);
    }

    // image 0x12c14: SOUND_HandleSPUTrans "flush silence": zeroes the channel's chunk buffer and pushes it on (type 1: into the PCM ring, else through the transfer queue)
    void Driver::f_12c14(int32_t a1)
    {
        const uint32_t uVar4 = rd<uint32_t>(CH(a1, 0x232a0)); // UNVERIFIED: not executed by the recorded runs
        uint32_t puVar2 = rd<uint32_t>(CH(a1, 0x23158));
        uint32_t uVar1 = 0;
        if (uVar4 >> 2 != 0)
        {
            do // UNVERIFIED: not executed by the recorded runs
            {
                wr<uint32_t>(puVar2, 0); // UNVERIFIED: not executed by the recorded runs
                uVar1 = uVar1 + 1;
                puVar2 = puVar2 + 4;
            } while (uVar1 < (uVar4 >> 2));
        }
        if (a1 == -1) // UNVERIFIED: not executed by the recorded runs
        {
            m_io.print(at(0x1c2bc), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        }
        else if (rd<uint8_t>(CH(a1, 0x2319e)) == 1) // UNVERIFIED: not executed by the recorded runs
        {
            if ((g<uint8_t>(G_pcm_mode8) == 0 || g<uint8_t>(G_pcm_mode8) == 2) && g<int32_t>(G_pcm_cursor32) != g<int32_t>(G_pcm_buffer32)) // UNVERIFIED: not executed by the recorded runs
            {
                setg<int32_t>(G_pcm_cursor32, g<int32_t>(G_pcm_buffer32) + int32_t(g<uint32_t>(G_pcm_size32) >> 1)); // UNVERIFIED: not executed by the recorded runs
            }
            f_1288c(rd<uint32_t>(CH(a1, 0x23158)), g<uint32_t>(G_pcm_cursor32), rd<uint32_t>(CH(a1, 0x232a0))); // UNVERIFIED: not executed by the recorded runs
        }
        else
        {
            f_132e0(a1, rd<uint32_t>(CH(a1, 0x23158)), int32_t(uVar4), 0); // UNVERIFIED: not executed by the recorded runs
            wr<uint32_t>(CH(a1, 0x232dc), rd<uint32_t>(CH(a1, 0x232dc)) + uVar4);
        }
    }

    // ---- the PCM layout ----

    // image 0xa0: SplitInterleaved: `a3` blocks of 0x400 bytes of interleaved 16-bit samples (two channels) into 0x200-byte left / right halves
    void Driver::f_a0(uint32_t a1, uint32_t a2, int32_t a3)
    {
        int32_t iVar1 = 0; // UNVERIFIED: not executed by the recorded runs
        int32_t iVar2 = 0;
        uint32_t puVar3;
        do
        {
            do // UNVERIFIED: not executed by the recorded runs
            {
                puVar3 = a2; // UNVERIFIED: not executed by the recorded runs
                const uint32_t uVar4 = rd<uint32_t>(a1);
                const uint32_t uVar5 = rd<uint32_t>(a1 + 4);
                const uint32_t uVar6 = rd<uint32_t>(a1 + 8);
                const uint32_t uVar7 = rd<uint32_t>(a1 + 12);
                const uint32_t uVar8 = rd<uint32_t>(a1 + 16);
                const uint32_t uVar9 = rd<uint32_t>(a1 + 20);
                const uint32_t uVar10 = rd<uint32_t>(a1 + 24);
                const uint32_t uVar11 = rd<uint32_t>(a1 + 28);
                a1 = a1 + 0x20;
                wr<uint32_t>(puVar3, (uVar4 & 0xffff) | uVar5 << 0x10);
                wr<uint32_t>(puVar3 + 4, (uVar6 & 0xffff) | uVar7 << 0x10);
                wr<uint32_t>(puVar3 + 0x200, uVar4 >> 0x10 | (uVar5 & 0xffff0000));
                wr<uint32_t>(puVar3 + 0x204, uVar6 >> 0x10 | (uVar7 & 0xffff0000));
                wr<uint32_t>(puVar3 + 8, (uVar8 & 0xffff) | uVar9 << 0x10);
                wr<uint32_t>(puVar3 + 12, (uVar10 & 0xffff) | uVar11 << 0x10);
                wr<uint32_t>(puVar3 + 0x208, uVar8 >> 0x10 | (uVar9 & 0xffff0000));
                wr<uint32_t>(puVar3 + 0x20c, uVar10 >> 0x10 | (uVar11 & 0xffff0000));
                iVar1 = iVar1 + 8;
                a2 = puVar3 + 0x10;
            } while (iVar1 < 0x100);
            iVar1 = 0;
            iVar2 = iVar2 + 1;
            a2 = puVar3 + 0x210;
        } while (iVar2 < a3);
    }

    // image 0x1288c: PCM to auto-DMA layout. `a3` bytes from `a1` into the ring at `a2`; mode 0 (PCM): every 0x200-byte block is written twice (to both channels' halves), mode 2:
    // the block and 0x200 zero bytes; otherwise the interleaved stereo split (0xa0) or a plain copy.
    void Driver::f_1288c(uint32_t a1, uint32_t a2, uint32_t a3)
    {
        if (g<uint8_t>(G_pcm_mode8) == 0) // UNVERIFIED: not executed by the recorded runs
        {
            uint32_t uVar6 = 0; // UNVERIFIED: not executed by the recorded runs
            if (a3 >> 9 != 0)
            {
                do // UNVERIFIED: not executed by the recorded runs
                {
                    copyBlock512(a1, a2); // UNVERIFIED: not executed by the recorded runs
                    copyBlock512(a1, a2 + 0x200);
                    a1 = a1 + 0x200;
                    uVar6 = uVar6 + 1;
                    a2 = a2 + 0x400;
                } while (uVar6 < (a3 >> 9));
            }
        }
        else if (g<uint8_t>(G_pcm_mode8) == 2) // UNVERIFIED: not executed by the recorded runs
        {
            uint32_t uVar6 = 0; // UNVERIFIED: not executed by the recorded runs
            if (a3 >> 9 != 0)
            {
                do // UNVERIFIED: not executed by the recorded runs
                {
                    copyBlock512(a1, a2); // UNVERIFIED: not executed by the recorded runs
                    memsetIop(a2 + 0x200, 0, 0x200);
                    a2 = a2 + 0x400;
                    uVar6 = uVar6 + 1;
                    a1 = a1 + 0x200;
                } while (uVar6 < (a3 >> 9));
            }
        }
        else if (g<uint8_t>(G_pcm_type8) == 1) // UNVERIFIED: not executed by the recorded runs
        {
            f_a0(a1, a2, int32_t(a3 >> 10)); // UNVERIFIED: not executed by the recorded runs
        }
        else
        {
            uint32_t uVar6 = 0; // UNVERIFIED: not executed by the recorded runs
            if (a3 >> 6 != 0)
            {
                do // UNVERIFIED: not executed by the recorded runs
                {
                    uVar6 = uVar6 + 1; // UNVERIFIED: not executed by the recorded runs
                    for (uint32_t i = 0; i < 0x40; i += 8)
                    {
                        const uint32_t w0 = rd<uint32_t>(a1 + i); // UNVERIFIED: not executed by the recorded runs
                        const uint32_t w1 = rd<uint32_t>(a1 + i + 4);
                        wr<uint32_t>(a2 + i, w0);
                        wr<uint32_t>(a2 + i + 4, w1);
                    }
                    a1 = a1 + 0x40; // UNVERIFIED: not executed by the recorded runs
                    a2 = a2 + 0x40;
                } while (uVar6 < (a3 >> 6));
            }
        }
    }

    // ---- the delivery to the EE ----

    // image 0x174b0: SOUND_TransferDataToEE: sceSifSetDma of {IOP source, EE destination, size} and wait until it is done; 0, or -1 when the DMA could not be queued
    uint32_t Driver::f_174b0(uint32_t a1, uint32_t a2, uint32_t a3)
    {
        if (g<int32_t>(G_sif_dma_id32) != 0)
        {
            while (true)
            {
                // CpuSuspendIntr omitted
                const int32_t iVar1 = m_io.sifDmaStat(g<int32_t>(G_sif_dma_id32));
                if (iVar1 < 0) break;
                // CpuResumeIntr omitted
                m_io.delayThread(0x14); // UNVERIFIED: not executed by the recorded runs
            }
            // CpuResumeIntr omitted
        }
        // CpuSuspendIntr omitted
        const uint32_t desc = sifDescriptorScratch(); // the descriptor lives on the thread's stack in the original
        m_a.store<uint32_t>(desc + 12, 0);
        m_a.store<uint32_t>(desc, a1);
        m_a.store<uint32_t>(desc + 4, a2);
        m_a.store<uint32_t>(desc + 8, a3);
        setg<int32_t>(G_sif_dma_id32, m_io.sifSetDma(desc, 1));
        if (g<int32_t>(G_sif_dma_id32) == 0)
        {
            // CpuResumeIntr omitted
            m_io.print(at(0x1de2c), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1de50), 0, 0, 0);
            return 0xffffffffu;
        }
        while (m_io.sifDmaStat(g<int32_t>(G_sif_dma_id32)) >= 0)
        {
            // CpuResumeIntr omitted
            m_io.delayThread(0x14); // UNVERIFIED: not executed by the recorded runs
            // CpuSuspendIntr omitted
        }
        // CpuResumeIntr omitted
        return 0;
    }

    // image 0x12d84: StreamEE_RpcNotify: the reverse RPC to the EE's delivery server. `a1`: the channel (bit 15 set: the "about to deliver" call, word 0 becomes 999), `a2`: bytes delivered
    // so far, `a3`: the chunk size, `a4`: the kind. Applies the reply to the channel and signals the streamer; returns the EE address after the chunk (or the reply's override).
    int32_t Driver::f_12d84(uint32_t a1, uint32_t a2, int32_t a3, uint32_t a4)
    {
        const uint32_t ch = a1 & 0x7fff;
        const uint32_t send = at(G_ee_send);
        wr<uint32_t>(send, ch);
        wr<uint32_t>(send + 4, a2);
        wr<int32_t>(send + 8, a3);
        wr<uint32_t>(send + 12, a4);
        const uint32_t ee = rd<uint32_t>(CH(ch, 0x23154));
        const int8_t notifyOn = g<int8_t>(G_notify_on8);
        wr<uint32_t>(send + 16, ee);
        wr<uint32_t>(send + 24, rd<uint32_t>(CH(ch, 0x231a8)));
        if (notifyOn == 1 && g<int8_t>(G_notify_bound8) != 0)
        {
            if (0x7fff < int32_t(a1))
            {
                wr<uint32_t>(send, 999);
                m_io.sifCallRpc(at(G_ee_client), 0, 0, send, 0x28, at(G_ee_recv), 0x40);
                return 0;
            }
            const uint32_t seq = rd<uint32_t>(CH(ch, 0x233a4)) + 1;
            wr<uint32_t>(CH(ch, 0x233a4), seq);
            wr<uint32_t>(send + 20, seq);
            m_io.sifCallRpc(at(G_ee_client), 0, 0, send, 0x28, at(G_ee_recv), 0x40);
            if (rd<uint32_t>(at(G_ee_recv)) == 1)
            {
                wr<uint8_t>(CH(ch, 0x232e8), 1);
            }
            else
            {
                wr<uint8_t>(CH(ch, 0x232e8), 0); // UNVERIFIED: not executed by the recorded runs
            }
            if (rd<int32_t>(at(G_ee_recv + 0x18)) == 1)
            {
                wr<uint8_t>(CH(ch, 0x233b4), rd<uint8_t>(at(G_ee_recv + 0x1c))); // UNVERIFIED: not executed by the recorded runs
                wr<uint32_t>(CH(ch, 0x233b8), rd<uint32_t>(at(G_ee_recv + 0x20)));
                wr<uint32_t>(CH(ch, 0x233bc), rd<uint32_t>(at(G_ee_recv + 0x24)));
            }
            if (rd<int32_t>(at(G_ee_recv + 8)) == 1)
            {
                wr<int32_t>(CH(ch, 0x233c0), rd<int32_t>(at(G_ee_recv + 0xc)) + 1); // UNVERIFIED: not executed by the recorded runs
                wr<uint32_t>(CH(ch, 0x233c4), rd<uint32_t>(at(G_ee_recv + 0x10)));
                wr<uint32_t>(CH(ch, 0x233c8), rd<uint32_t>(at(G_ee_recv + 0x14)));
            }
            m_io.signalSema(g<int32_t>(G_streamer_sema32));
            if (rd<int32_t>(at(G_ee_recv + 4)) != 0)
            {
                return rd<int32_t>(at(G_ee_recv + 4)); // UNVERIFIED: not executed by the recorded runs
            }
        }
        return rd<int32_t>(CH(ch, 0x23154)) + a3;
    }

    // image 0x17cb8: SOUND_HandleSPUTrans: `a3` is the destination (a PCM ring position for type 1), `a4` the size, `a5` the kind of the queued transfer
    void Driver::f_17cb8(int32_t a1, uint32_t a2, int32_t a3, int32_t a4, uint32_t a5)
    {
        if (a1 == -1)
        {
            m_io.print(at(0x1c2bc), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        }
        else
        {
            if (rd<uint8_t>(CH(a1, 0x2319e)) == 1)
            {
                if ((g<uint8_t>(G_pcm_mode8) == 0 || g<uint8_t>(G_pcm_mode8) == 2) && a3 != g<int32_t>(G_pcm_buffer32)) // UNVERIFIED: not executed by the recorded runs
                {
                    a3 = g<int32_t>(G_pcm_buffer32) + int32_t(g<uint32_t>(G_pcm_size32) >> 1); // UNVERIFIED: not executed by the recorded runs
                }
                setg<int32_t>(G_pcm_cursor32, a3); // UNVERIFIED: not executed by the recorded runs
                f_1288c(a2, uint32_t(a3), rd<uint32_t>(CH(a1, 0x232a0)));
            }
            else
            {
                f_132e0(a1, a2, a4, a5);
                wr<int32_t>(CH(a1, 0x232dc), rd<int32_t>(CH(a1, 0x232dc)) + a4);
            }
        }
    }

    // ---- the per-channel queue of IOP -> SPU transfers ----

    // image 0x132e0: StreamQueueXfer: queues {source `a2`, size `a3`, kind `a4`} in the channel's current slot and flips the slot
    void Driver::f_132e0(int32_t a1, uint32_t a2, int32_t a3, uint32_t a4)
    {
        const uint32_t iVar4 = rd<uint32_t>(CH(a1, 0x2332c));
        wr<uint8_t>(CH(a1, 0x23318), uint8_t(a1));
        wr<uint32_t>(CH(a1, 0x232f4) + iVar4 * 4, a2);
        wr<int32_t>(CH(a1, 0x23320), rd<int32_t>(CH(a1, 0x23320)) + a3);
        wr<int32_t>(CH(a1, 0x232fc) + iVar4 * 4, a3);
        wr<uint32_t>(CH(a1, 0x23324) + iVar4 * 4, a4);
        wr<uint8_t>(CH(a1, 0x23314) + iVar4, 1);
        wr<uint32_t>(CH(a1, 0x2333c), a2);
        wr<int32_t>(CH(a1, 0x23340), a3);
        wr<uint32_t>(CH(a1, 0x23344), rd<uint32_t>(CH(a1, 0x23320)));
        wr<int32_t>(CH(a1, 0x23348) + iVar4 * 4, a3);
        wr<uint8_t>(CH(a1, 0x23316) + iVar4, rd<uint8_t>(CH(a1, 0x2319e)));
        if (rd<uint32_t>(CH(a1, 0x23324) + iVar4 * 4) == 3)
        {
            wr<uint8_t>(CH(a1, 0x23350) + iVar4, 3); // UNVERIFIED: not executed by the recorded runs
        }
        else if (rd<uint8_t>(CH(a1, 0x2336c)) == 0)
        {
            wr<uint8_t>(CH(a1, 0x23350) + iVar4, 2);
            if (rd<uint8_t>(CH(a1, 0x2327b)) == 0)
            {
                wr<uint32_t>(CH(a1, 0x23348) + iVar4 * 4, rd<uint32_t>(CH(a1, 0x23348) + iVar4 * 4) >> 1);
            }
        }
        else
        {
            wr<uint8_t>(CH(a1, 0x23350) + iVar4, 0);
        }
        wr<uint8_t>(CH(a1, 0x2336c), 1);
        wr<int32_t>(CH(a1, 0x2332c), 1 - int32_t(iVar4));
    }

    // image 0x13488: StreamResetXferQueue
    void Driver::f_13488(int32_t a1)
    {
        wr<uint8_t>(CH(a1, 0x23314), 0);
        wr<uint8_t>(CH(a1, 0x23315), 0);
        wr<uint32_t>(CH(a1, 0x2332c), 0);
        wr<uint32_t>(CH(a1, 0x23330), 0);
        wr<uint32_t>(CH(a1, 0x2331c), 0);
        wr<uint32_t>(CH(a1, 0x23334), 0);
        wr<uint32_t>(CH(a1, 0x23338), 0);
        wr<uint32_t>(CH(a1, 0x23320), 0);
        wr<uint8_t>(CH(a1, 0x23380), 0);
        wr<uint8_t>(CH(a1, 0x23381), 0);
        wr<uint8_t>(CH(a1, 0x2336c), 0);
        wr<uint32_t>(CH(a1, 0x23304), rd<uint32_t>(CH(a1, 0x23154)));
        wr<uint32_t>(CH(a1, 0x23308), rd<uint32_t>(CH(a1, 0x23384)));
    }

    // image 0x13550: SpuXferPump: services the one pending IOP -> SPU transfer on libsd channel 1. 0: idle, 1: busy or partial, 2: finished (and its completion ran)
    uint32_t Driver::f_13550()
    {
        int32_t iVar1 = m_io.sdVoiceTransStatus(1, 0);
        if (iVar1 != 0)
        {
            if (g<uint8_t>(G_unk_21d21_8) != 1)
            {
                return 0;
            }
            if (rd<uint8_t>(CH(g<uint8_t>(G_unk_21d20_8), 0x2319c)) != 1)
            {
                setg<uint8_t>(G_unk_21d21_8, 0); // UNVERIFIED: not executed by the recorded runs
                return 2;
            }
            if (g<uint32_t>(G_unk_21d18_32) < g<uint32_t>(G_unk_21d1c_32))
            {
                setg<uint32_t>(G_unk_21d1c_32, g<uint32_t>(G_unk_21d18_32)); // UNVERIFIED: not executed by the recorded runs
            }
            m_io.sdVoiceTrans(1, 0, g<uint32_t>(G_unk_21d10_32), g<uint32_t>(G_unk_21d14_32), g<uint32_t>(G_unk_21d1c_32));
            setg<uint32_t>(G_unk_21d18_32, g<uint32_t>(G_unk_21d18_32) - g<uint32_t>(G_unk_21d1c_32));
            setg<uint32_t>(G_unk_21d14_32, g<uint32_t>(G_unk_21d14_32) + g<uint32_t>(G_unk_21d1c_32));
            setg<uint32_t>(G_unk_21d10_32, g<uint32_t>(G_unk_21d10_32) + g<uint32_t>(G_unk_21d1c_32));
            if (g<uint8_t>(G_unk_21d3c_8) == 1)
            {
                do // UNVERIFIED: not executed by the recorded runs
                {
                    iVar1 = m_io.sdVoiceTransStatus(1, 0); // UNVERIFIED: not executed by the recorded runs
                } while (iVar1 == 0);
            }
            else
            {
                m_io.sdVoiceTransStatus(1, 1);
            }
            if (g<uint32_t>(G_unk_21d18_32) == 0)
            {
                setg<uint8_t>(G_unk_21d21_8, 0);
                const uint32_t ch = g<uint8_t>(G_unk_21d20_8);
                f_1925c(ch, rd<uint32_t>(CH(ch, 0x23330)), CH(ch, 0x232f4));
                return 2;
            }
        }
        return 1; // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x136b8: SpuStreamTick: one tick of the SPU side of the streamer thread. `a1`: the byte limit of a transfer per tick in polling mode
    void Driver::f_136b8(uint32_t a1)
    {
        setg<uint32_t>(G_spu_tick_limit32, a1);
        int32_t iVar2 = int32_t(f_13550());
        if ((g<uint8_t>(G_unk_21d3c_8) != 1 || iVar2 != 2) && iVar2 != 1)
        {
            setg<uint8_t>(G_unk_21d23_8, 0);
            iVar2 = 0;
            if (0 < g<int32_t>(G_channel_count32))
            {
                do
                {
                    if (rd<uint8_t>(CH(iVar2, 0x2319c)) == 1)
                    {
                        const int32_t idx = rd<int32_t>(CH(iVar2, 0x23330));
                        const uint32_t d = chan(uint32_t(iVar2)) + 0x1a4;
                        const uint32_t iVar3 = d + uint32_t(idx);
                        const uint8_t cVar1 = rd<uint8_t>(iVar3 + 0x22);
                        if (cVar1 == 0 || cVar1 == 0x7f)
                        {
                            if (rd<uint8_t>(iVar3 + 0x20) == 1)
                            {
                                if (f_138b8(uint32_t(iVar2), idx, d)) return;
                            }
                            else
                            {
                                f_14044(iVar2, d);
                            }
                        }
                    }
                    iVar2 = iVar2 + 1;
                } while (iVar2 < g<int32_t>(G_channel_count32));
            }
            if (g<uint8_t>(G_unk_21d23_8) == 0 && g<uint8_t>(G_unk_221cc_8) == 1)
            {
                uint32_t uVar4 = g<uint32_t>(G_unk_221c8_32); // UNVERIFIED: not executed by the recorded runs
                if (g<uint8_t>(G_unk_21d3c_8) == 1 && g<uint32_t>(G_spu_tick_limit32) < uVar4)
                {
                    uVar4 = g<uint32_t>(G_spu_tick_limit32); // UNVERIFIED: not executed by the recorded runs
                }
                m_io.sdVoiceTransStatus(1, 1); // UNVERIFIED: not executed by the recorded runs
                m_io.sdVoiceTrans(1, 0, g<uint32_t>(G_unk_221c4_32), g<uint32_t>(G_unk_221c0_32), uVar4);
                setg<uint32_t>(G_unk_221c4_32, g<uint32_t>(G_unk_221c4_32) + uVar4);
                setg<uint32_t>(G_unk_221c0_32, g<uint32_t>(G_unk_221c0_32) + uVar4);
                setg<uint32_t>(G_unk_221c8_32, g<uint32_t>(G_unk_221c8_32) - uVar4);
                if (g<uint32_t>(G_unk_221c8_32) == 0)
                {
                    setg<uint8_t>(G_unk_221cc_8, 0); // UNVERIFIED: not executed by the recorded runs
                    m_io.signalSema(g<int32_t>(G_dma_sema32));
                }
            }
        }
    }

    // image 0x138b8: SpuStartSlotXfer: starts the transfer of slot `a2` of the descriptor `a3` of channel `a1` by the slot's state (byte at a3 + a2 + 0x5c: 3 raw, 2 first chunk, 0 / 1
    // refill). True: the caller's scan of the channels stops here (a transfer is in flight or the pump is busy).
    bool Driver::f_138b8(uint32_t a1, int32_t a2, uint32_t a3)
    {
        const uint8_t cVar1 = rd<uint8_t>(a3 + uint32_t(a2) + 0x5c);
        if (cVar1 == 3)
        {
            if (f_1909c(int32_t(a1), a2, a3) == 0) // UNVERIFIED: not executed by the recorded runs
            {
                if (f_13550() - 1u < 2) return true; // UNVERIFIED: not executed by the recorded runs
                f_1925c(a1, uint32_t(a2), a3);
                return g<uint8_t>(G_unk_21d3c_8) == 1;
            }
        }
        else
        {
            if (cVar1 == 2 && f_13d00(int32_t(a1), a2, a3) == 0)
            {
                if (f_13550() != 2) return true;
                return g<uint8_t>(G_unk_21d3c_8) == 1;
            }
        }
        if (rd<uint8_t>(a3 + uint32_t(a2) + 0x5c) == 0 && !f_19164(int32_t(a1), a2, a3))
        {
            if (f_13550() != 2) return true;
            if (rd<uint8_t>(a3 + uint32_t(a2) + 0x5c) == 1)
            {
                if (g<uint8_t>(G_unk_21d3c_8) != 1) return false;
                return true; // UNVERIFIED: not executed by the recorded runs
            }
        }
        else
        {
            if (rd<uint8_t>(a3 + uint32_t(a2) + 0x5c) != 1) return false;
            f_14514(int32_t(a1), uint32_t(a2), a3);
            if (f_13550() != 2) return true;
            if (g<uint8_t>(G_unk_21d3c_8) == 1) return true;
        }
        return false;
    }

    // image 0x13a4c: StreamChunkDone_Start: the transfer of slot `a2` has finished: advance the descriptor
    void Driver::f_13a4c(int32_t a1, int32_t a2, uint32_t a3)
    {
        const int32_t iVar6 = rd<int32_t>(a3 + 0x60);
        if (rd<int32_t>(a3 + 0x74) == 1)
        {
            wr<uint32_t>(a3 + 0x28, 1); // UNVERIFIED: not executed by the recorded runs
            wr<uint8_t>(CH(a1, 0x23314) + uint32_t(a2), 0);
        }
        bool bVar1 = false;
        if (rd<uint8_t>(CH(a1, 0x2327b)) != 0)
        {
            wr<uint8_t>(CH(a1, 0x23381), 1);
            wr<uint8_t>(CH(a1, 0x23380), uint8_t(rd<uint8_t>(CH(a1, 0x23380)) + 1));
            int32_t iVar5 = 0;
            if (0 < g<int32_t>(G_channel_count32))
            {
                do
                {
                    if (rd<int32_t>(CH(a1, 0x23280)) == rd<int32_t>(CH(iVar5, 0x23280)) && rd<uint8_t>(CH(a1, 0x23380)) != rd<uint8_t>(CH(iVar5, 0x23380)))
                    {
                        wr<uint8_t>(CH(a1, 0x23381), 1);
                        bVar1 = true;
                    }
                    iVar5 = iVar5 + 1;
                } while (iVar5 < g<int32_t>(G_channel_count32));
            }
            if (!bVar1)
            {
                int32_t iVar2 = 0;
                if (0 < g<int32_t>(G_channel_count32))
                {
                    do
                    {
                        if (rd<int32_t>(CH(a1, 0x23280)) == rd<int32_t>(CH(iVar2, 0x23280)))
                        {
                            wr<uint8_t>(CH(iVar2, 0x23381), 0);
                            wr<uint8_t>(CH(iVar2, 0x23380), 0);
                        }
                        iVar2 = iVar2 + 1;
                    } while (iVar2 < g<int32_t>(G_channel_count32));
                }
            }
        }
        const uint32_t piVar4 = a3 + uint32_t(a2) * 4;
        const int32_t iVar5 = rd<int32_t>(piVar4);
        wr<int32_t>(piVar4, iVar5 + iVar6);
        wr<int32_t>(a3 + 0x40, rd<int32_t>(a3 + 0x40) + iVar6);
        wr<int32_t>(a3 + 0x2c, rd<int32_t>(a3 + 0x2c) - iVar6);
        wr<int32_t>(piVar4 + 8, rd<int32_t>(piVar4 + 8) - iVar6);
        const int32_t iVar2 = rd<int32_t>(a3 + 0x28) + 1;
        wr<int32_t>(a3 + 0x28, iVar2);
        if (rd<int32_t>(piVar4 + 8) == 0 && iVar2 != 2)
        {
            wr<uint8_t>(CH(a1, 0x23314) + uint32_t(a2), 0);
            wr<uint32_t>(a3 + 0x3c, (rd<uint32_t>(a3 + 0x3c) + 1u) & 1);
        }
        else
        {
            wr<uint8_t>(a3 + uint32_t(a2) + 0x5c, 0);
            if (rd<int32_t>(a3 + uint32_t(a2) * 4 + 0x30) == 1 && rd<int32_t>(a3 + 0x74) != 1)
            {
                if (g<uint8_t>(G_unk_21d3c_8) != 1) // UNVERIFIED: not executed by the recorded runs
                {
                    m_io.sdVoiceTransStatus(1, 1); // UNVERIFIED: not executed by the recorded runs
                }
                f_1a070(uint32_t(a1), iVar5, iVar6); // UNVERIFIED: not executed by the recorded runs
            }
        }
    }

    // image 0x13d00: StreamPrepareFirstChunk: prepares the first transfer of slot `a2` (0: pending transfer set, 1: wait)
    uint32_t Driver::f_13d00(int32_t a1, int32_t a2, uint32_t a3)
    {
        if (rd<int32_t>(a3 + 0x28) != 0)
        {
            return 1; // UNVERIFIED: not executed by the recorded runs
        }
        wr<uint32_t>(a3 + 0x74, 0);
        if (f_13f00(a1) == 1)
        {
            return 1;
        }
        f_18fec(a2, a3);
        const uint32_t puVar4 = a3 + uint32_t(a2) * 4;
        bool done = false;
        if (rd<int32_t>(puVar4 + 0x30) == 2)
        {
            if (rd<int32_t>(a3 + 0x2c) == rd<int32_t>(a3 + 0x60))
            {
                f_1a3f4(uint32_t(a1), rd<int32_t>(puVar4), rd<int32_t>(a3 + 0x2c));
                wr<uint8_t>(CH(a1, 0x23314) + uint32_t(a2), 0);
                done = true;
            }
        }
        else if (rd<int32_t>(puVar4 + 0x30) == 1)
        {
            f_1a34c(uint32_t(a1), rd<int32_t>(puVar4)); // UNVERIFIED: not executed by the recorded runs
            f_1a294(uint32_t(a1), rd<int32_t>(puVar4), rd<int32_t>(a3 + 0x60));
            if (rd<int32_t>(a3 + 0x2c) == rd<int32_t>(a3 + 0x60))
            {
                wr<uint32_t>(a3 + 0x74, 1); // UNVERIFIED: not executed by the recorded runs
            }
            done = true; // UNVERIFIED: not executed by the recorded runs
        }
        if (!done)
        {
            f_1a34c(uint32_t(a1), rd<int32_t>(puVar4));
            f_1a294(uint32_t(a1), rd<int32_t>(puVar4), rd<int32_t>(a3 + 0x60));
        }
        const uint32_t source = rd<uint32_t>(a3 + uint32_t(a2) * 4);
        const uint32_t destination = rd<uint32_t>(a3 + 0x10);
        const uint32_t size = rd<uint32_t>(a3 + 0x14);
        setPendingXfer(uint32_t(a1), source, destination, size);
        return 0;
    }

    // image 0x13f00: StreamInterleaveGate: 1 when the interleaved parent / child streams of this channel are not ready to go on
    uint32_t Driver::f_13f00(int32_t a1)
    {
        int32_t iVar2;
        if (rd<uint8_t>(CH(a1, 0x2327b)) == 1)
        {
            iVar2 = 0;
            if (0 < g<int32_t>(G_channel_count32))
            {
                do
                {
                    if (rd<int32_t>(CH(a1, 0x23280)) == rd<int32_t>(CH(iVar2, 0x23280)) && rd<uint8_t>(CH(iVar2, 0x23381)) == 0 && iVar2 != a1)
                    {
                        return 1;
                    }
                    iVar2 = iVar2 + 1;
                } while (iVar2 < g<int32_t>(G_channel_count32));
            }
        }
        if (rd<uint8_t>(CH(a1, 0x2327b)) == 2)
        {
            iVar2 = 0;
            if (0 < g<int32_t>(G_channel_count32))
            {
                do
                {
                    if (rd<int32_t>(CH(a1, 0x23280)) == rd<int32_t>(CH(iVar2, 0x23280)) && rd<uint8_t>(CH(iVar2, 0x23380)) < rd<uint8_t>(CH(a1, 0x23380)))
                    {
                        return 1; // UNVERIFIED: not executed by the recorded runs
                    }
                    iVar2 = iVar2 + 1;
                } while (iVar2 < g<int32_t>(G_channel_count32));
            }
        }
        return 0;
    }

    // image 0x14044: StreamMonitorSpuPtr: when the voice's read pointer has left the ring (and the channel is not the one being loaded), ring_state := 1 once it passed the half mark
    void Driver::f_14044(int32_t a1, uint32_t a2)
    {
        uint32_t uVar2 = f_18ee8(a1);
        bool bVar1 = true;
        if (rd<int32_t>(a2 + 0x28) != 2)
        {
            bVar1 = true;
            if (rd<uint32_t>(a2 + 0x10) <= uVar2 && uVar2 <= rd<uint32_t>(a2 + 0x10) + rd<uint32_t>(a2 + 0x14))
            {
                bVar1 = rd<uint8_t>(CH(a1, 0x2319d)) != 0;
            }
        }
        if (!bVar1 && g<int32_t>(G_load_stream32) != a1 && rd<int32_t>(CH(a1, 0x23150)) != 1)
        {
            uVar2 = m_io.sdGetAddr(regSelector(rd<uint8_t>(CH(a1, 0x231a0)), 0x2240));
            if (rd<int32_t>(a2 + 0x44) == 0 && rd<uint32_t>(a2 + 0x68) < uVar2)
            {
                wr<uint32_t>(CH(a1, 0x23150), 1);
            }
            else if (rd<int32_t>(a2 + 0x44) == 1 && uVar2 < rd<uint32_t>(a2 + 0x68))
            {
                wr<uint32_t>(CH(a1, 0x23150), 1); // UNVERIFIED: not executed by the recorded runs
            }
        }
    }

    // image 0x141dc: StreamCheckHalfCrossed: 1 when the stream is the one being loaded or the voice has not crossed into the other half yet; else prepares the refill (0x1433c) and returns 0
    uint32_t Driver::f_141dc(int32_t a1, int32_t a2, uint32_t a3)
    {
        if (g<int32_t>(G_load_stream32) == a1)
        {
            return 1;
        }
        const int32_t iVar3 = rd<int32_t>(a3 + 0x44);
        const uint32_t uVar1 = m_io.sdGetAddr(regSelector(rd<uint8_t>(CH(a1, 0x231a0)), 0x2240));
        if (iVar3 == 0 && rd<uint32_t>(a3 + 0x68) < uVar1)
        {
            wr<uint8_t>(CH(a1, 0x23380), uint8_t(rd<uint8_t>(CH(a1, 0x23380)) + 1));
        }
        else
        {
            if (iVar3 != 1)
            {
                return 1;
            }
            if (rd<uint32_t>(a3 + 0x68) <= uVar1) return 1;
            wr<uint8_t>(CH(a1, 0x23380), uint8_t(rd<uint8_t>(CH(a1, 0x23380)) + 1));
        }
        f_1433c(a1, a2, a3);
        return 0;
    }

    // image 0x1433c: StreamPrepareRefill: prepares the refill of the half the voice has left (ADPCM start / end marks, a pending transfer to the half's SPU address)
    void Driver::f_1433c(int32_t a1, int32_t a2, uint32_t a3)
    {
        const uint32_t puVar6 = a3 + uint32_t(a2) * 4;
        const uint32_t uVar1 = rd<uint32_t>(a3 + 0x14);
        const int32_t iVar3 = rd<int32_t>(a3 + 0x44);
        uint32_t uVar5 = rd<uint32_t>(a3 + 0x60);
        wr<uint32_t>(a3 + 0x6c, 0);
        const int32_t iVar4 = rd<int32_t>(a3 + 100);
        f_1a34c(uint32_t(a1), rd<int32_t>(puVar6));
        if (iVar4 == 0)
        {
            f_1a294(uint32_t(a1), rd<int32_t>(puVar6), uVar5);
        }
        if (rd<uint32_t>(a3 + 0x2c) <= rd<uint32_t>(a3 + 0x14) >> 1)
        {
            if (rd<int32_t>(puVar6 + 0x30) == 2)
            {
                if (uVar5 == 0)
                {
                    const uint32_t puVar2 = rd<uint32_t>(puVar6); // UNVERIFIED: not executed by the recorded runs
                    wr<uint32_t>(puVar2, 0);
                    wr<uint32_t>(puVar2 + 4, 0);
                    wr<uint32_t>(puVar2 + 8, 0);
                    wr<uint32_t>(puVar2 + 12, 0);
                }
                if (uVar5 < 0x20)
                {
                    uVar5 = 0x20; // UNVERIFIED: not executed by the recorded runs
                }
                f_1a3f4(uint32_t(a1), rd<int32_t>(puVar6), int32_t(uVar5));
            }
            else if (rd<int32_t>(puVar6 + 0x30) == 1) // UNVERIFIED: not executed by the recorded runs
            {
                wr<uint32_t>(a3 + 0x6c, 1); // UNVERIFIED: not executed by the recorded runs
            }
        }
        const uint32_t source = rd<uint32_t>(a3 + uint32_t(a2) * 4);
        const uint32_t destination = rd<uint32_t>(a3 + 0x10) + uint32_t(iVar3) * (uVar1 >> 1);
        setPendingXfer(uint32_t(a1), source, destination, uVar5);
    }

    // image 0x14514: StreamContinueChunk: after the first part, issues the leftover bytes (a3 + 0x64) of the chunk
    void Driver::f_14514(int32_t a1, uint32_t a2, uint32_t a3)
    {
        const uint32_t uVar1 = rd<uint32_t>(a3 + 0x14);
        const int32_t iVar2 = rd<int32_t>(a3 + 0x44);
        const uint32_t uVar3 = rd<uint32_t>(a3 + 0x64);
        const int32_t iVar4 = rd<int32_t>(a3 + 0x60);
        if (uVar3 != 0)
        {
            wr<int32_t>(a3 + 0x40, rd<int32_t>(a3 + 0x40) + iVar4);
            wr<int32_t>(a3 + 0x2c, rd<int32_t>(a3 + 0x2c) - iVar4);
            if (rd<int32_t>(a3 + 0x6c) == 0)
            {
                wr<uint8_t>(CH(a1, 0x23314) + a2, 0);
                wr<uint32_t>(a3 + (a2 + 2) * 4, 0);
                a2 = (a2 + 1) & 1;
            }
            else
            {
                wr<uint32_t>(a3 + 0x40, 0); // UNVERIFIED: not executed by the recorded runs
                wr<uint32_t>(a3, rd<uint32_t>(a3 + 0x48));
                wr<uint32_t>(a3 + 8, rd<uint32_t>(a3 + 0x4c));
                wr<uint32_t>(a3 + 0x2c, rd<uint32_t>(a3 + 0x50));
            }
            f_1a294(uint32_t(a1), rd<int32_t>(a3 + a2 * 4), uVar3);
            const uint32_t source = rd<uint32_t>(a3 + a2 * 4);
            const uint32_t destination = rd<uint32_t>(a3 + 0x10) + uint32_t(iVar4) + uint32_t(iVar2) * (uVar1 >> 1);
            setPendingXfer(uint32_t(a1), source, destination, uVar3);
        }
    }

    // image 0x146c8: StreamWaitSpuClear: waits (up to 20 times 400 us) until the voice's read pointer is at least 0x100 bytes away from the half that is about to be written
    void Driver::f_146c8(int32_t a1, uint32_t a2)
    {
        int32_t iVar5 = 0x14;
        // CpuSuspendIntr omitted
        do
        {
            const uint32_t uVar4 = rd<uint8_t>(CH(a1, 0x231a0));
            const int32_t iVar1 = int32_t(m_io.sdGetAddr(regSelector(uVar4, 0x2240)));
            int32_t iVar2;
            int32_t iVar3;
            if (rd<int32_t>(a2 + 0x44) == 0)
            {
                iVar2 = rd<int32_t>(a2 + 0x68);
                iVar3 = iVar2;
            }
            else
            {
                iVar3 = rd<int32_t>(a2 + 0x10);
                iVar2 = rd<int32_t>(a2 + 0x68);
            }
            if (uint32_t((iVar2 - rd<int32_t>(a2 + 0x10)) - (iVar1 - iVar3)) < 0x100)
            {
                iVar5 = iVar5 - 1; // UNVERIFIED: not executed by the recorded runs
                // CpuResumeIntr omitted
                m_io.delayThread(400); // UNVERIFIED: not executed by the recorded runs
                // CpuSuspendIntr omitted
            }
            else
            {
                iVar5 = 0;
            }
        } while (iVar5 != 0);
        // CpuResumeIntr omitted
    }

    // image 0x147f4: StreamAfterXfer: after a half was handed to the SPU: sets the voice's loop start (and its extra voices') to the half, records the SPU range, advances the descriptor
    void Driver::f_147f4(int32_t a1, int32_t a2, uint32_t a3)
    {
        int32_t iVar4 = int32_t(rd<uint32_t>(a3 + 0x44) * (rd<uint32_t>(a3 + 0x14) >> 1));
        bool bVar1 = false;
        if (rd<uint8_t>(CH(a1, 0x2327b)) == 0)
        {
            m_io.sdSetAddr(regSelector(rd<uint8_t>(CH(a1, 0x231a0)), 0x2140), rd<uint32_t>(a3 + 0x10) + uint32_t(iVar4));
            if (rd<int16_t>(CH(a1, 0x232da)) != 0)
            {
                int32_t iVar2 = 0; // UNVERIFIED: not executed by the recorded runs
                uint32_t iVar7 = chan(uint32_t(a1));
                if (rd<int16_t>(CH(a1, 0x232da)) != 0)
                {
                    do // UNVERIFIED: not executed by the recorded runs
                    {
                        m_io.sdSetAddr(regSelector(rd<uint16_t>(iVar7 + 0x232c8 - kChannelBase), 0x2140), rd<uint32_t>(a3 + 0x10) + uint32_t(iVar4)); // UNVERIFIED: not executed by the recorded runs
                        iVar2 = iVar2 + 1;
                        iVar7 = iVar7 + 2;
                    } while (iVar2 < int32_t(rd<uint16_t>(CH(a1, 0x232da))));
                }
            }
            iVar4 = int32_t(rd<uint32_t>(a3 + 0x10)) + iVar4;
            f_19f28(a1, iVar4, uint32_t(iVar4) + (rd<uint32_t>(a3 + 0x14) >> 1));
        }
        else
        {
            int32_t iVar7 = 0;
            if (0 < g<int32_t>(G_channel_count32))
            {
                do
                {
                    if (rd<int32_t>(CH(a1, 0x23280)) == rd<int32_t>(CH(iVar7, 0x23280)) && rd<uint8_t>(CH(a1, 0x23380)) != rd<uint8_t>(CH(iVar7, 0x23380)))
                    {
                        wr<uint8_t>(CH(a1, 0x23381), 1);
                        bVar1 = true;
                    }
                    iVar7 = iVar7 + 1;
                } while (iVar7 < g<int32_t>(G_channel_count32));
            }
            if (!bVar1)
            {
                f_146c8(a1, a3);
                // CpuSuspendIntr omitted
                int32_t iVar6 = 0;
                if (0 < g<int32_t>(G_channel_count32))
                {
                    do
                    {
                        if (rd<int32_t>(CH(a1, 0x23280)) == rd<int32_t>(CH(iVar6, 0x23280)))
                        {
                            const int32_t iVar8 = rd<int32_t>(CH(iVar6, 0x23304));
                            wr<uint8_t>(CH(iVar6, 0x23381), 0);
                            wr<uint8_t>(CH(iVar6, 0x23380), 0);
                            int32_t iVar2 = iVar8 + iVar4;
                            m_io.sdSetAddr(regSelector(rd<uint8_t>(CH(iVar6, 0x231a0)), 0x2140), uint32_t(iVar2));
                            f_19f28(iVar6, iVar2, uint32_t(iVar2) + (rd<uint32_t>(a3 + 0x14) >> 1));
                            if (rd<int16_t>(CH(iVar6, 0x232da)) != 0)
                            {
                                int32_t iVar5 = 0; // UNVERIFIED: not executed by the recorded runs
                                uint32_t p = chan(uint32_t(iVar6));
                                if (rd<int16_t>(CH(iVar6, 0x232da)) != 0)
                                {
                                    do // UNVERIFIED: not executed by the recorded runs
                                    {
                                        m_io.sdSetAddr(regSelector(rd<uint16_t>(p + 0x232c8 - kChannelBase), 0x2140), uint32_t(iVar8 + iVar4)); // UNVERIFIED: not executed by the recorded runs
                                        iVar5 = iVar5 + 1;
                                        p = p + 2;
                                    } while (iVar5 < int32_t(rd<uint16_t>(CH(iVar6, 0x232da))));
                                }
                            }
                        }
                        iVar6 = iVar6 + 1;
                    } while (iVar6 < g<int32_t>(G_channel_count32));
                }
                // CpuResumeIntr omitted
            }
        }
        const uint32_t piVar3 = a3 + uint32_t(a2) * 4;
        wr<int32_t>(piVar3, rd<int32_t>(piVar3) + rd<int32_t>(a3 + 0x60));
        iVar4 = rd<int32_t>(a3 + 0x60);
        wr<int32_t>(a3 + 0x40, rd<int32_t>(a3 + 0x40) + iVar4);
        wr<int32_t>(a3 + 0x2c, rd<int32_t>(a3 + 0x2c) - iVar4);
        wr<int32_t>(piVar3 + 8, rd<int32_t>(piVar3 + 8) - iVar4);
    }

    // image 0x14c54: StreamPlayPosTrack: per playing stream, tracks the voice's read position inside the SPU range (0x19f28) and counts played ticks (0x19fb0)
    void Driver::f_14c54()
    {
        int32_t iVar3 = 0;
        if (0 < g<int32_t>(G_channel_count32))
        {
            do
            {
                const uint32_t puVar4 = CH(iVar3, 0x2339c);
                if (rd<uint8_t>(CH(iVar3, 0x2319c)) == 1 && rd<uint8_t>(CH(iVar3, 0x2319d)) == 0)
                {
                    if (rd<uint8_t>(CH(iVar3, 0x2319e)) == 0)
                    {
                        const uint32_t uVar1 = m_io.sdGetAddr(regSelector(rd<uint8_t>(CH(iVar3, 0x231a0)), 0x2240));
                        if (rd<uint32_t>(CH(iVar3, 0x23388)) < uVar1 && uVar1 < rd<uint32_t>(CH(iVar3, 0x2338c)))
                        {
                            if (rd<uint32_t>(puVar4) <= uVar1)
                            {
                                wr<uint32_t>(puVar4, uVar1);
                                if (rd<int16_t>(CH(iVar3, 0x231a6)) != 0)
                                {
                                    f_19fb0(iVar3);
                                }
                            }
                        }
                        else if (rd<uint32_t>(CH(iVar3, 0x23390)) < uVar1 && uVar1 < rd<uint32_t>(CH(iVar3, 0x23394)))
                        {
                            if (rd<int16_t>(CH(iVar3, 0x231a6)) != 0)
                            {
                                f_19fb0(iVar3);
                            }
                            wr<uint32_t>(CH(iVar3, 0x2339c), 0);
                        }
                    }
                    else if (rd<uint8_t>(CH(iVar3, 0x2319e)) == 1)
                    {
                        if (g<uint8_t>(G_pcm_paused8) == 0) // UNVERIFIED: not executed by the recorded runs
                        {
                            f_19fb0(iVar3); // UNVERIFIED: not executed by the recorded runs
                        }
                    }
                    else
                    {
                        wr<uint32_t>(puVar4, 0);
                    }
                }
                else
                {
                    wr<uint32_t>(puVar4, 0);
                    wr<uint32_t>(CH(iVar3, 0x233a0), 0);
                }
                iVar3 = iVar3 + 1;
            } while (iVar3 < g<int32_t>(G_channel_count32));
        }
    }

    // ---- the chunk-done steps ----

    // image 0x18c78: StreamChunkDone_Cont
    void Driver::f_18c78(uint32_t a1, int32_t a2, uint32_t a3)
    {
        if (rd<int32_t>(a3 + 0x6c) == 1)
        {
            if (g<uint8_t>(G_unk_21d3c_8) != 1) // UNVERIFIED: not executed by the recorded runs
            {
                m_io.sdVoiceTransStatus(1, 1); // UNVERIFIED: not executed by the recorded runs
            }
            f_1a070(a1, rd<int32_t>(a3 + uint32_t(a2) * 4), rd<int32_t>(a3 + 100)); // UNVERIFIED: not executed by the recorded runs
            wr<uint8_t>(a3 + 0x5c, 0);
        }
        wr<uint32_t>(a3 + 0x60, rd<uint32_t>(a3 + 100));
        wr<int32_t>(a3 + 0x6c, rd<int32_t>(a3 + 0x6c) + 1);
    }

    // image 0x18d08: StreamChunkDone_Clear
    void Driver::f_18d08(uint32_t a1, int32_t a2, uint32_t a3)
    {
        if (g<uint8_t>(G_unk_21d3c_8) == 1)
        {
            int32_t iVar1; // UNVERIFIED: not executed by the recorded runs
            do
            {
                iVar1 = m_io.sdVoiceTransStatus(1, 0); // UNVERIFIED: not executed by the recorded runs
            } while (iVar1 == 0);
        }
        else
        {
            m_io.sdVoiceTransStatus(1, 1);
        }
        f_1a070(a1, rd<int32_t>(a3 + uint32_t(a2) * 4), rd<int32_t>(a3 + 0x60));
        if (rd<int32_t>(a3 + 0x6c) == 1)
        {
            f_1a070(a1, rd<int32_t>(a3 + uint32_t(a2) * 4), rd<int32_t>(a3 + 0x60)); // UNVERIFIED: not executed by the recorded runs
            if (rd<uint32_t>(a3 + 100) == 0)
            {
                wr<uint32_t>(a3 + 0x40, 0); // UNVERIFIED: not executed by the recorded runs
                wr<uint32_t>(a3 + 0x60, 0);
                wr<uint32_t>(a3 + 0x6c, 0);
                wr<uint32_t>(a3, rd<uint32_t>(a3 + 0x48));
                wr<uint32_t>(a3 + 8, rd<uint32_t>(a3 + 0x4c));
                wr<uint32_t>(a3 + 0x2c, rd<uint32_t>(a3 + 0x50));
            }
        }
    }

    // image 0x18de4: StreamAdvanceHalf: flips the half and the slot bookkeeping of the descriptor
    void Driver::f_18de4(int32_t a1, int32_t a2, uint32_t a3)
    {
        uint32_t idx = uint32_t(a2);
        wr<uint32_t>(a3 + 0x44, (rd<uint32_t>(a3 + 0x44) + 1u) & 1);
        if (rd<int32_t>(a3 + 0x6c) == 1)
        {
            idx = (idx + 1) & 1;
        }
        const uint32_t uVar2 = rd<uint32_t>(a3 + idx * 4 + 0x54);
        if (uVar2 != 0 && uVar2 <= rd<uint32_t>(a3 + 0x40))
        {
            wr<uint32_t>(CH(a1, 0x23150), 1);
            wr<uint32_t>(a3 + 0x40, rd<uint32_t>(a3 + 0x40) % uVar2);
        }
        const uint32_t iVar3 = a3 + idx * 4;
        int32_t iVar1 = rd<int32_t>(iVar3 + 8);
        if (iVar1 < 0)
        {
            wr<uint32_t>(iVar3 + 8, 0); // UNVERIFIED: not executed by the recorded runs
            iVar1 = rd<int32_t>(iVar3 + 8);
        }
        if (iVar1 == 0 || rd<int32_t>(a3 + 0x6c) == 1)
        {
            if (rd<int32_t>(a3 + 0x6c) != 1)
            {
                wr<uint8_t>(CH(a1, 0x23314) + idx, 0);
            }
            wr<uint32_t>(a3 + 0x3c, (rd<uint32_t>(a3 + 0x3c) + 1u) & 1);
        }
        wr<uint32_t>(a3 + 0x6c, 0);
    }

    // image 0x18ee8: StreamGetNAX: the voice's current read address (libsd NAX)
    uint32_t Driver::f_18ee8(int32_t a1)
    {
        const uint32_t uVar1 = rd<uint8_t>(CH(a1, 0x231a0));
        return m_io.sdGetAddr(regSelector(uVar1, 0x2240));
    }

    // image 0x18f5c: StreamSpuPtrInRing: true when the voice's read address is outside the ring or the stream's stage is not 0
    bool Driver::f_18f5c(int32_t a1, uint32_t a2)
    {
        const uint32_t uVar2 = f_18ee8(a1);
        bool bVar1 = true;
        if (rd<int32_t>(a2 + 0x28) != 2)
        {
            bVar1 = true;
            if (rd<uint32_t>(a2 + 0x10) <= uVar2 && uVar2 <= rd<uint32_t>(a2 + 0x10) + rd<uint32_t>(a2 + 0x14))
            {
                bVar1 = rd<uint8_t>(CH(a1, 0x2319d)) != 0;
            }
        }
        return bVar1;
    }

    // image 0x18fec: StreamComputeChunk: the size of the next transfer (a3 + 0x60 / 0x64 / 0x70) from the ring and slot `a1`; -1 when the other slot is not ready
    uint32_t Driver::f_18fec(int32_t a1, uint32_t a2)
    {
        const uint32_t uVar4 = rd<uint32_t>(a2 + 0x14) >> 1;
        wr<uint32_t>(a2 + 0x68, rd<uint32_t>(a2 + 0x10) + uVar4);
        uint32_t uVar2 = rd<uint32_t>(a2 + 0x14);
        if (rd<int32_t>(a2 + 0x28) != 0)
        {
            uVar2 = uVar4;
        }
        uint32_t uVar1 = rd<uint32_t>(a2 + uint32_t(a1) * 4 + 8);
        uint32_t uVar3 = uVar2 - uVar1;
        if (uVar2 <= uVar1)
        {
            uVar3 = 0;
            uVar1 = uVar2;
        }
        if (rd<int32_t>(a2 + uint32_t(a1) * 4 + 0x30) == 2)
        {
            uVar3 = 0;
        }
        uVar2 = rd<uint32_t>(a2 + uint32_t(1 - a1) * 4 + 8);
        if (uVar2 < uVar3)
        {
            uVar3 = uVar2;
            if (rd<uint8_t>(a2 + uint32_t(1 - a1) + 0x20) == 0)
            {
                return 0xffffffffu;
            }
        }
        wr<uint32_t>(a2 + 0x60, uVar1);
        wr<uint32_t>(a2 + 100, uVar3);
        wr<uint32_t>(a2 + 0x70, uVar4);
        return 0;
    }

    // image 0x1909c: StreamQueueRawXfer: the pending transfer is slot `a2`'s {source, descriptor destination, size}
    uint32_t Driver::f_1909c(int32_t a1, int32_t a2, uint32_t a3)
    {
        const uint32_t puVar2 = a3 + uint32_t(a2) * 4; // UNVERIFIED: not executed by the recorded runs
        const uint32_t source = rd<uint32_t>(puVar2);
        const uint32_t destination = rd<uint32_t>(a3 + 0x10);
        const uint32_t size = rd<uint32_t>(puVar2 + 8);
        setPendingXfer(uint32_t(a1), source, destination, size);
        return 0;
    }

    // image 0x19164: StreamXferBlocked: true when the transfer of slot `a2` must wait
    bool Driver::f_19164(int32_t a1, int32_t a2, uint32_t a3)
    {
        if (f_13f00(a1) == 1 || f_18f5c(a1, a3) == 1 || f_18fec(a2, a3) == 0xffffffffu)
        {
            return true;
        }
        return f_141dc(a1, a2, a3) != 0;
    }

    // image 0x191f0: StreamRawDone
    void Driver::f_191f0(int32_t a1, int32_t a2, uint32_t a3)
    {
        wr<uint32_t>(a3 + 0x10, rd<uint32_t>(a3 + 0x10) + rd<uint32_t>(a3 + uint32_t(a2) * 4 + 8)); // UNVERIFIED: not executed by the recorded runs
        wr<uint8_t>(a3 + uint32_t(a2) + 0x20, 0);
        wr<uint32_t>(a3 + 0x3c, (rd<uint32_t>(a3 + 0x3c) + 1u) & 1);
        if (rd<uint8_t>(CH(a1, 0x231a1)) == 2)
        {
            wr<uint32_t>(CH(a1, 0x23150), 2); // UNVERIFIED: not executed by the recorded runs
        }
    }

    // image 0x1925c: StreamXferComplete: runs when the pending transfer of slot `a2` has gone to the SPU
    void Driver::f_1925c(uint32_t a1, uint32_t a2, uint32_t a3)
    {
        setg<uint8_t>(G_unk_21d21_8, 0);
        const uint8_t cVar1 = rd<uint8_t>(a3 + a2 + 0x5c);
        if (cVar1 == 3)
        {
            f_191f0(int32_t(a1), int32_t(a2), a3); // UNVERIFIED: not executed by the recorded runs
        }
        else if (cVar1 == 2)
        {
            f_13a4c(int32_t(a1), int32_t(a2), a3);
        }
        else
        {
            if (cVar1 == 0)
            {
                f_18d08(a1, int32_t(a2), a3);
                if (rd<uint32_t>(a3 + 100) != 0)
                {
                    wr<uint8_t>(a3 + a2 + 0x5c, 1);
                    return;
                }
            }
            else
            {
                if (cVar1 != 1)
                {
                    setg<uint8_t>(G_unk_21d21_8, 0); // UNVERIFIED: not executed by the recorded runs
                    return;
                }
                f_18c78(a1, int32_t(a2), a3);
                a2 = (a2 + 1) & 1;
            }
            f_147f4(int32_t(a1), int32_t(a2), a3);
            f_18de4(int32_t(a1), int32_t(a2), a3);
        }
    }

    // ---- small helpers of the SPU side ----

    // image 0x19f28: StreamSetSpuRange: records the SPU address range [a2, a3) of the half being filled; the previous range is kept in the next two words
    void Driver::f_19f28(int32_t a1, int32_t a2, uint32_t a3)
    {
        if (a2 == 0)
        {
            a3 = 0x200000;
            wr<uint32_t>(CH(a1, 0x23388), 0);
            wr<uint32_t>(CH(a1, 0x2338c), 0x200000);
        }
        const uint32_t uVar2 = rd<uint32_t>(CH(a1, 0x23388));
        const uint32_t uVar3 = rd<uint32_t>(CH(a1, 0x2338c));
        wr<int32_t>(CH(a1, 0x23388), a2);
        wr<uint32_t>(CH(a1, 0x2338c), a3);
        wr<uint32_t>(CH(a1, 0x23390), uVar2);
        wr<uint32_t>(CH(a1, 0x23394), uVar3);
    }

    // image 0x19fb0: StreamPlayedTick: counts a tick of played time (wraps to 0 after 0x4dab * 0x34bc0 ticks)
    void Driver::f_19fb0(int32_t a1)
    {
        const uint32_t uVar1 = rd<uint32_t>(CH(a1, 0x233a0)) + 1;
        wr<uint32_t>(CH(a1, 0x233a0), uVar1);
        if (0x4dab < uVar1 / 0x34bc0)
        {
            wr<uint32_t>(CH(a1, 0x233a0), 0); // UNVERIFIED: not executed by the recorded runs
        }
    }

    // image 0x1a4b4: AdpcmAddrInBuffer: 0 when the address `a2` lies inside the channel's buffer, else -1
    uint32_t Driver::f_1a4b4(int32_t a1, uint32_t a2)
    {
        const uint32_t uVar1 = rd<uint32_t>(CH(a1, 0x23158));
        if (uVar1 <= a2 && a2 < uVar1 + rd<uint32_t>(CH(a1, 0x231d8)))
        {
            return 0;
        }
        return 0xffffffffu; // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x1a50c: StreamOwner: the channel that owns the buffer of channel `a1` (itself when it has no parent)
    int32_t Driver::f_1a50c(int32_t a1)
    {
        int32_t iVar1 = rd<int32_t>(CH(a1, 0x23280));
        if (iVar1 == -1)
        {
            iVar1 = a1;
        }
        return iVar1;
    }

    // image 0x18948: StreamBufferHalfNotify: starts the CD read of the stream's next buffer-sized piece with the stage callback `a2` (an image offset)
    void Driver::f_18948(int32_t a1, uint32_t a2)
    {
        uint32_t uVar2; // UNVERIFIED: not executed by the recorded runs
        if (rd<uint8_t>(CH(a1, 0x2319e)) < 2)
        {
            uVar2 = rd<uint32_t>(CH(a1, 0x231d4)); // UNVERIFIED: not executed by the recorded runs
        }
        else
        {
            uVar2 = rd<uint32_t>(CH(a1, 0x231d0)); // UNVERIFIED: not executed by the recorded runs
        }
        f_9340(a1, int32_t(uVar2), a2); // UNVERIFIED: not executed by the recorded runs
    }
}

// MultiStream CD read path (task A5b, group A): the read request, the CD completion callback, the read state machine that carries a request out
// (sector arithmetic, the 0x800-byte temp for partial sectors, raw sceCdRead against ioman open/lseek/read, segment advance), the stage callbacks that a
// finished request calls, the CD error pause/resume, and the ADPCM loop marks that patch the IOP buffer. Translated from the release module; the image offset
// of every function is in its comment. Code pointers kept in memory (the done callback of a request, the stage callback of a stream) are IOP addresses
// (base + image offset); callStage turns one back into the host function.
#include "ga2/snd/stream_driver.h"

#include <cstdio>
#include <cstdlib>

#include <cstddef>

namespace ga2::snd::stream
{
    namespace
    {
        // ---- globals (image offsets; the width is in the name and comes from the load/store instructions that use them) ----
        constexpr uint32_t G_streamer_sema32 = 0x1edf8;   // the streamer thread's semaphore
        constexpr uint32_t G_channel_count32 = 0x1edd4;
        constexpr uint32_t G_file_count32 = 0x1ed38;
        constexpr uint32_t G_file_table32 = 0x1f26c;
        constexpr uint32_t G_open_files32 = 0x1ed08;
        constexpr uint32_t G_cd_event32 = 0x1ee3c;        // 1: the last CD operation completed without error (set by the callback), read by the step
        constexpr uint32_t G_cd_idle32 = 0x1ee38;
        constexpr uint32_t G_load_state32 = 0x1ee10;
        constexpr uint32_t G_load_stream32 = 0x1ee0c;
        constexpr uint32_t G_cd_stage32 = 0x1ee44;        // CD_STAGE_DONE 0 / SEEK 1 / READ 2 / CDERROR 0xf4
        constexpr uint32_t G_cd_active8 = 0x1ee48;        // a sceCdRead is in flight
        constexpr uint32_t G_cd_err8 = 0x1ee30;           // 1 read error, 2 tray open
        constexpr uint32_t G_cd_err32 = 0x1ee2c;
        constexpr uint32_t G_cd_err_count32 = 0x1ee28;
        constexpr uint32_t G_cd_errflag32 = 0x1f1d0;
        constexpr uint32_t G_cd_state32 = 0x1edc8;        // streams paused for a CD error
        constexpr uint32_t G_cd_restart32 = 0x1edcc;      // restart the failed stream when it requests again
        constexpr uint32_t G_cd_flag8 = 0x1ee31;
        constexpr uint32_t G_cd_tray32 = 0x1ee34;
        constexpr uint32_t G_unk_ee04_32 = 0x1ee04;
        constexpr uint32_t G_cd_stream32 = 0x1f27c;       // channel the CD reader serves
        constexpr uint32_t G_cd_failed8 = 0x1f2a0;        // channel of the stream a CD error stopped
        constexpr uint32_t G_cd_fd32 = 0x1f2a4;           // ioman handle, or the file's first sector for a raw read
        constexpr uint32_t G_cd_pos32 = 0x1f238;          // byte position in the file
        constexpr uint32_t G_cd_remaining32 = 0x1f2b4;    // bytes of the request still to read
        constexpr uint32_t G_cd_request32 = 0x1f254;
        constexpr uint32_t G_cd_limit32 = 0x1f2b8;
        constexpr uint32_t G_cd_dst32 = 0x1f2bc;          // where the next bytes go
        constexpr uint32_t G_cd_chunk32 = 0x1f2b0;        // bytes of the read in flight
        constexpr uint32_t G_cd_partial32 = 0x1f234;      // 1: the read in flight went to the temp sector
        constexpr uint32_t G_cd_sector_off32 = 0x1f240;   // offset of the wanted bytes in the temp sector
        constexpr uint32_t G_cd_last_sector32 = 0x1f24c;
        constexpr uint32_t G_stage_cb32 = 0x1f244; // the stage callback of the request
        constexpr uint32_t G_cd_done_cb32 = 0x1f2cc;      // called when the request is complete
        constexpr uint32_t G_cd_raw32 = 0x1f2d4;          // 1: sceCdRead of the disc, 0: ioman
        constexpr uint32_t G_cd_lsn32 = 0x1f1d4;          // the arguments of the last sceCdRead (kept for the retry)
        constexpr uint32_t G_cd_sectors32 = 0x1f1d8;
        constexpr uint32_t G_cd_buffer32 = 0x1f2e0;
        constexpr uint32_t G_cd_mode32 = 0x1f2e4;
        constexpr uint32_t G_split8 = 0x21d3c;            // 1: ioman reads are split into 0x800 byte reads
        constexpr uint32_t G_defer_guard8 = 0x1f181;
        constexpr uint32_t G_defer_bytes32 = 0x1f188;
        constexpr uint32_t G_load_dest32 = 0x1f284;
        constexpr uint32_t G_streamer_busy32 = 0x1ed30;
        constexpr uint32_t G_streamer_saved32 = 0x1f2e8;
        constexpr uint32_t G_rpc_asleep32 = 0x1ed34;
        constexpr uint32_t G_rpc_busy32 = 0x1ee08;
        constexpr uint32_t G_rpc_thread32 = 0x1f200;
        constexpr uint32_t G_pcm_running8 = 0x1f1bc;
        constexpr uint32_t G_pcm_paused8 = 0x1f1c4;
        constexpr uint32_t G_pcm_flag8 = 0x1f1c5;
        constexpr uint32_t G_ee_set_8e0 = 0x1ede0;
        constexpr uint32_t G_ee_set_8e1 = 0x1ede1;
        constexpr uint32_t G_ee_set_8e2 = 0x1ede2;
        constexpr uint32_t G_load_addr_1eddc32 = 0x1eddc;
        constexpr uint32_t G_ee_write32 = 0x1f260;
        constexpr uint32_t G_iop_write32 = 0x1f2ac;
        constexpr uint32_t G_voice_flag8 = 0x22230;       // per voice, 48 bytes
        constexpr uint32_t G_voice_paused16 = 0x1f05c;    // per voice, 48 halfwords
        constexpr uint32_t G_voice_pitch16 = 0x1effc;     // per voice, 48 halfwords (the cache of the pitch register)
        constexpr uint32_t G_seg_gen32 = 0x1f18c;
        constexpr uint32_t kSectorBuffer = 0x1faf0;       // the 0x800-byte temp sector
        constexpr uint32_t kCdMode = 0x1f28c;             // the 16-byte mode structure passed to sceCdRead (zero in the image)
    }

    // `abs` is an image offset of channel 0 (as the module's code has it): the same field of channel `ch`
    #define CH(ch, abs) (chan(ch) + ((abs) - kChannelBase))

    // the module's inline search of the file table (open-coded in 0x4b88, 0x51d4 and 0x9130)
    uint32_t Driver::findFileSlot(uint32_t id)
    {
        uint32_t entry = g<uint32_t>(G_file_table32);
        const uint32_t count = g<uint32_t>(G_file_count32);
        if (count != 0)
        {
            uint32_t i = 0;
            for (;;)
            {
                if (rd<uint32_t>(entry) == id) return i;
                ++i;
                if (!(i < count)) break;
                entry += sizeof(FileEntry);
            }
        }
        return 0xffffffffu; // UNVERIFIED: not executed by the recorded runs
    }

    // memcpy (sysclib 12): not an import, done in the arena
    void Driver::copyBytes(uint32_t destination, uint32_t source, uint32_t bytes)
    {
        for (uint32_t i = 0; i < bytes; ++i) wr<uint8_t>(destination + i, rd<uint8_t>(source + i));
    }

    // ---- stage callbacks: the code pointers the module keeps in memory (a request's done callback at 0x1f2cc, the stage callback at 0x1f244, the argument of 0x881c) ----
    // `imageOffset` is the pointer minus the module's load address. The callbacks take one argument (1), which none of them reads, and return nothing.
    uint32_t Driver::callStage(uint32_t imageOffset, uint32_t a0, uint32_t a1, uint32_t a2)
    {
        (void)a0; (void)a1; (void)a2;
        switch (imageOffset)
        {
        case 0x16f74: f_16f74(); return 0;
        case 0x17020: f_17020(); return 0;
        case 0x1706c: f_1706c(); return 0; // UNVERIFIED: not executed by the recorded runs
        case 0x170c0: f_170c0(); return 0;
        case 0x1710c: f_1710c(); return 0;
        case 0x17158: f_17158(); return 0;
        case 0x171a4: f_171a4(); return 0;
        case 0x189b0: f_189b0(); return 0;
        case 0x18a20: f_18a20(); return 0;
        case 0x193f4: f_193f4(); return 0;
        case 0x19d04: f_19d04(); return 0;
        case 0x1aa30: f_1aa30(); return 0;
        default: notTranslated("a stage callback that is not one of the known entries"); // UNVERIFIED: not executed by the recorded runs
        }
    }

    // image 0x4b88: queue a read request (our name: StartCdRead). Returns 0 when a request is already active, else 1.
    // a1: ioman handle or first sector (the channel's 0x231ac), a2: position in the file, a3: destination, a4: end limit, a5: bytes, a6: channel, a7: done callback
    uint32_t Driver::f_4b88(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, int32_t a6, uint32_t a7)
    {
        if (g<uint32_t>(G_cd_stage32) != 0) return 0;
        const uint32_t ch = uint32_t(a6);
        setg<uint32_t>(G_cd_pos32, a2);
        setg<uint32_t>(G_cd_fd32, a1);
        const uint32_t raw = rd<uint32_t>(CH(ch, 0x231e4));
        setg<uint32_t>(G_cd_stream32, ch);
        setg<uint32_t>(G_cd_dst32, a3);
        setg<uint32_t>(G_cd_limit32, a4);
        setg<uint32_t>(G_cd_remaining32, a5);
        setg<uint32_t>(G_cd_request32, a5);
        setg<uint32_t>(G_cd_chunk32, 0);
        setg<uint32_t>(G_cd_stage32, 1);
        setg<uint32_t>(G_cd_partial32, 0);
        setg<uint32_t>(G_cd_sector_off32, 0);
        setg<uint32_t>(G_cd_last_sector32, 0);
        wr<uint32_t>(CH(ch, 0x232c4), a3);
        setg<uint32_t>(G_cd_done_cb32, a7);
        setg<uint32_t>(G_cd_raw32, raw);
        if (rd<int8_t>(CH(ch, 0x232b7)) == 1)
        {
            setg<uint32_t>(G_cd_event32, 1); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_cd_idle32, 0);
            return 1;
        }
        if (raw == 0)
        {
            const uint32_t table = g<uint32_t>(G_file_table32); // UNVERIFIED: not executed by the recorded runs
            const uint32_t slot = findFileSlot(rd<uint32_t>(CH(ch, 0x231a8)));
            const uint32_t entry = table + slot * sizeof(FileEntry);
            wr<uint32_t>(CH(g<uint32_t>(G_cd_stream32), 0x233b0), slot);
            if (rd<uint8_t>(entry + offsetof(FileEntry, is_open)) == 1)
                wr<uint32_t>(CH(g<uint32_t>(G_cd_stream32), 0x231ac), rd<uint32_t>(entry + offsetof(FileEntry, fd)));
            else
            {
                const int32_t fd = m_io.ioOpen(rd<uint32_t>(entry + offsetof(FileEntry, name)), 1); // UNVERIFIED: not executed by the recorded runs
                wr<uint32_t>(CH(g<uint32_t>(G_cd_stream32), 0x231ac), uint32_t(fd));
                setg<uint32_t>(G_open_files32, g<uint32_t>(G_open_files32) + 1);
            }
            setg<uint32_t>(G_cd_idle32, 0); // UNVERIFIED: not executed by the recorded runs
            const uint32_t handle = rd<uint32_t>(CH(g<uint32_t>(G_cd_stream32), 0x231ac));
            setg<uint32_t>(G_cd_event32, 1);
            setg<uint32_t>(G_cd_fd32, handle);
        }
        else
        {
            setg<uint32_t>(G_cd_event32, 1);
            setg<uint32_t>(G_cd_idle32, 0);
        }
        f_51d4();
        return 1;
    }

    // image 0x4dec: the sceCdCallback handler (runs from the CD interrupt in the module; also called by the read step after an ioman read)
    uint32_t Driver::f_4dec()
    {
        if (g<uint32_t>(G_cd_stage32) != 0)
        {
            if (g<uint32_t>(G_cd_raw32) != 0 && g<uint8_t>(G_cd_active8) == 1)
            {
                setg<uint8_t>(G_cd_active8, 0);
                const int32_t error = m_io.cdGetError();
                if (error == 0)
                {
                    setg<uint8_t>(G_cd_err8, 0);
                    setg<uint32_t>(G_cd_err32, 0);
                }
                else if (error == 0x30) // UNVERIFIED: not executed by the recorded runs
                {
                    m_io.print(at(0x1bf04), 0x30, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    setg<uint8_t>(G_cd_err8, 1);
                    setg<uint32_t>(G_cd_errflag32, 1);
                }
                else if (error == 0x31) // UNVERIFIED: not executed by the recorded runs
                {
                    m_io.print(at(0x1bf24), 0x31, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    setg<uint8_t>(G_cd_err8, 2);
                    setg<uint32_t>(G_cd_errflag32, 1);
                }
                else
                {
                    m_io.print(at(0x1bf44), uint32_t(error), 0, 0); // UNVERIFIED: not executed by the recorded runs
                    setg<uint8_t>(G_cd_err8, 0);
                }
                const int32_t code = g<int8_t>(G_cd_err8);
                if (code == 0) setg<uint32_t>(G_cd_err32, 0);
                else
                {
                    setg<int32_t>(G_cd_err32, code); // UNVERIFIED: not executed by the recorded runs
                    setg<uint32_t>(G_cd_err_count32, (g<uint32_t>(G_cd_err_count32) + 1) & 0xffff);
                }
            }
            if (g<uint32_t>(G_cd_errflag32) == 0) setg<uint32_t>(G_cd_event32, 1);
            else setg<uint32_t>(G_cd_event32, 0); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_cd_errflag32, 0);
            m_io.iSignalSema(g<int32_t>(G_streamer_sema32));
        }
        return 0;
    }

    // image 0x4f84: SOUND_FindEndOfData(ch): finds where the data of the last chunk ends (trailing ADPCM padding blocks) and hands the end offset and
    // the data pointer to every channel that is linked to `ch`
    void Driver::f_4f84(int32_t a1)
    {
        const uint32_t ch = uint32_t(a1);
        uint32_t zeros = 0;
        uint32_t end = rd<uint32_t>(CH(ch, 0x233a8));
        if (end == 1)
        {
            bool allPadding = false; // UNVERIFIED: not executed by the recorded runs
            uint32_t p = g<uint32_t>(G_cd_dst32) - 0x10;
            uint32_t word = rd<uint32_t>(p);
            for (;;)
            {
                if (word != 0 && word != 0x77770007) break; // UNVERIFIED: not executed by the recorded runs
                ++zeros;
                p -= 0x10;
                if (rd<uint32_t>(CH(ch, 0x23288)) >> 4 < zeros)
                {
                    allPadding = true; // UNVERIFIED: not executed by the recorded runs
                    break;
                }
                word = rd<uint32_t>(p); // UNVERIFIED: not executed by the recorded runs
            }
            end = rd<uint32_t>(CH(ch, 0x23288)); // UNVERIFIED: not executed by the recorded runs
            if (!allPadding)
            {
                end = end + zeros * uint32_t(-0x10); // UNVERIFIED: not executed by the recorded runs
                if (end < rd<uint32_t>(CH(ch, 0x23164)) >> 1 && rd<uint8_t>(CH(ch, 0x231a1)) == 0)
                {
                    m_io.print(at(0x1bf64), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    m_io.print(at(0x1bf84), end, rd<uint32_t>(CH(ch, 0x23164)) >> 1, 0);
                    m_io.print(at(0x1bfc0), rd<uint32_t>(CH(ch, 0x23164)), 0, 0);
                    m_io.print(at(0x1bfd4), rd<uint32_t>(CH(ch, 0x23164)) >> 1, 0, 0);
                    end = rd<uint32_t>(CH(ch, 0x23164)) >> 1;
                }
            }
        }
        for (int32_t i = 0; i < g<int32_t>(G_channel_count32); ++i)
        {
            if (a1 == rd<int32_t>(CH(uint32_t(i), 0x23280)))
            {
                if (rd<uint8_t>(CH(ch, 0x231a1)) == 0) wr<uint8_t>(CH(uint32_t(i), 0x232b8), 1);
                else wr<uint8_t>(CH(uint32_t(i), 0x232b8), 2); // UNVERIFIED: not executed by the recorded runs
                wr<uint32_t>(CH(uint32_t(i), 0x232bc), end);
                wr<uint32_t>(CH(uint32_t(i), 0x232c0), rd<uint32_t>(CH(ch, 0x232c4)));
            }
        }
    }

    // image 0x51d4: the CD read state machine. Called by the streamer's pass and by f_4b88: when the last read has completed (0x1ee3c) it accounts for the
    // bytes read, advances to the next segment of the stream when the current one is used up, works out the next read (sector aligned straight into the
    // destination, or one whole sector into the temp when the position or the end is not on a sector boundary), issues it (sceCdRead or ioman) and, when the
    // whole request is finished, calls the request's done callback.
    void Driver::f_51d4()
    {
        uint32_t cur, n, pos, dst, remaining, end;
        uint32_t slot = 0, fileId = 0;
        bool partial = false, segDone = false;
        int32_t result = 0;

        if (g<uint32_t>(G_cd_event32) == 0) return;
        setg<uint32_t>(G_cd_event32, 0);
        cur = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(cur, 0x2319c)) == 0 || rd<uint8_t>(CH(cur, 0x2319d)) == 2)
        {
            setg<uint32_t>(G_cd_idle32, 1); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_load_state32, 0);
            setg<uint32_t>(G_cd_stage32, 0);
            return;
        }
        {
            const int32_t stage = g<int32_t>(G_cd_stage32);
            if (stage == 1)
            {
                setg<uint32_t>(G_cd_stage32, 2);
                goto step;
            }
            if (stage < 2)
            {
                if (stage == 0) setg<uint32_t>(G_cd_idle32, 1); // UNVERIFIED: not executed by the recorded runs
                goto after;
            }
            if (stage == 2) goto step;
            if (stage != 0xf4) goto after; // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1bff4), 0, 0, 0);
            setg<uint32_t>(G_cd_stage32, 0);
            goto after;
        }

    step:
        // the bytes of a read that went through the temp sector are copied to their place now
        if (g<uint32_t>(G_cd_partial32) != 0)
        {
            const uint32_t to = g<uint32_t>(G_cd_dst32);
            const uint32_t from = g<uint32_t>(G_cd_sector_off32) + at(kSectorBuffer);
            copyBytes(to, from, g<uint32_t>(G_cd_chunk32));
        }
        // account for the chunk
        n = g<uint32_t>(G_cd_chunk32);
        cur = g<uint32_t>(G_cd_stream32);
        pos = g<uint32_t>(G_cd_pos32) + n;
        remaining = g<uint32_t>(G_cd_remaining32) - n;
        dst = g<uint32_t>(G_cd_dst32) + n;
        {
            const uint32_t segRemaining = rd<uint32_t>(CH(cur, 0x23178)) - n;
            const uint32_t filePos = rd<uint32_t>(CH(cur, 0x2317c)) + n;
            setg<uint32_t>(G_cd_pos32, pos);
            setg<uint32_t>(G_cd_remaining32, remaining);
            setg<uint32_t>(G_cd_dst32, dst);
            wr<uint32_t>(CH(cur, 0x23178), segRemaining);
            wr<uint32_t>(CH(cur, 0x2317c), filePos);
        }
        if (remaining == 0)
        {
            // the request is complete
            if (rd<uint8_t>(CH(cur, 0x2319e)) == 0)
            {
                if (n != 0) f_1a124(cur, int32_t(dst), 0);
                cur = g<uint32_t>(G_cd_stream32);
                if ((rd<uint32_t>(CH(cur, 0x23178)) == 0 || g<uint32_t>(G_cd_pos32) == g<uint32_t>(G_cd_limit32)) &&
                    rd<uint32_t>(CH(cur, 0x23280)) != 0xffffffffu)
                    f_4f84(rd<int32_t>(CH(cur, 0x23280)));
            }
            setg<uint32_t>(G_cd_stage32, 0);
            goto after;
        }
        // more to read; the current segment may be used up
        if (rd<uint32_t>(CH(cur, 0x23178)) == 0 || pos == g<uint32_t>(G_cd_limit32))
        {
            uint16_t idx = uint16_t(rd<uint16_t>(CH(cur, 0x23278)) + 1);
            wr<uint16_t>(CH(cur, 0x23278), idx);
            slot = idx;
            const uint8_t loopMode = rd<uint8_t>(CH(cur, 0x231a1));
            fileId = rd<uint32_t>(CH(cur, 0x231e8) + uint32_t(idx) * 4);
            if ((loopMode == 0 || !(rd<uint8_t>(CH(cur, 0x2327a)) < idx)) && rd<uint8_t>(CH(cur, 0x2319e)) == 0 && n != 0)
                f_1a1dc(cur, int32_t(dst), 0); // UNVERIFIED: not executed by the recorded runs
            cur = g<uint32_t>(G_cd_stream32);
            if (rd<int8_t>(CH(cur, 0x233cc)) == 1)
            {
                // a segment appended at the loop point takes over
                wr<uint8_t>(CH(cur, 0x232b8), 0);
                const uint32_t v23184 = rd<uint32_t>(CH(cur, 0x23184));
                const uint32_t v23194 = rd<uint32_t>(CH(cur, 0x23194));
                const uint32_t v23190 = rd<uint32_t>(CH(cur, 0x23190));
                const uint32_t v2318c = rd<uint32_t>(CH(cur, 0x2318c));
                const uint32_t v23188 = rd<uint32_t>(CH(cur, 0x23188));
                const uint32_t v23180 = rd<uint32_t>(CH(cur, 0x23180));
                const uint32_t v233ac = rd<uint32_t>(CH(cur, 0x233ac));
                wr<uint32_t>(CH(cur, 0x23174), v23184);
                wr<uint32_t>(CH(cur, 0x232a4), v23194);
                wr<uint32_t>(CH(cur, 0x231a8), v23190);
                wr<uint32_t>(CH(cur, 0x2317c), v2318c);
                wr<uint32_t>(CH(cur, 0x23178), v23188);
                wr<uint32_t>(CH(cur, 0x23170), v23180);
                wr<uint32_t>(CH(cur, 0x233a8), v233ac);
                const uint32_t newId = rd<uint32_t>(CH(cur, 0x231a8));
                wr<uint32_t>(CH(cur, 0x232bc), 0);
                slot = findFileSlot(newId);
                wr<uint16_t>(CH(cur, 0x23278), 0);
                loadFileSlot(cur, slot, 2);
                cur = g<uint32_t>(G_cd_stream32);
                if (rd<uint8_t>(CH(cur, 0x2327b)) == 1)
                {
                    const int32_t count = g<int32_t>(G_channel_count32);
                    for (int32_t i = 0; i < count; ++i)
                    {
                        const uint32_t link = rd<uint32_t>(CH(uint32_t(i), 0x23280));
                        if (link == cur) wr<uint32_t>(CH(uint32_t(i), 0x231a8), rd<uint32_t>(CH(link, 0x231a8)));
                    }
                }
            }
            else
            {
                if (rd<uint8_t>(CH(cur, 0x2327a)) < idx)
                {
                    wr<uint16_t>(CH(cur, 0x23278), 0);
                    segDone = true;
                    if (slot == 1)
                    {
                        setg<uint32_t>(G_cd_limit32, rd<uint32_t>(CH(cur, 0x23170)));
                        wr<uint32_t>(CH(cur, 0x23178), rd<uint32_t>(CH(cur, 0x232a4)));
                        wr<uint32_t>(CH(cur, 0x2317c), rd<uint32_t>(CH(cur, 0x23174)));
                    }
                    else
                    {
                        fileId = rd<uint32_t>(CH(cur, 0x231e8)); // UNVERIFIED: not executed by the recorded runs
                        segDone = false;
                    }
                }
            }
            if (!segDone)
            {
                if (rd<int8_t>(CH(cur, 0x233cc)) == 0)
                {
                    slot = findFileSlot(fileId); // UNVERIFIED: not executed by the recorded runs
                    loadFileSlot(cur, slot, 1);
                    cur = g<uint32_t>(G_cd_stream32);
                    const uint32_t seg = rd<uint16_t>(CH(cur, 0x23278));
                    wr<uint32_t>(CH(cur, 0x231a8), fileId);
                    wr<uint32_t>(CH(cur, 0x2317c), rd<uint32_t>(CH(cur, 0x2320c) + seg * 4));
                    wr<uint32_t>(CH(cur, 0x23178), rd<uint32_t>(CH(cur, 0x23254) + seg * 4));
                    wr<uint32_t>(CH(cur, 0x23170), rd<uint32_t>(CH(cur, 0x23230) + seg * 4));
                }
                cur = g<uint32_t>(G_cd_stream32);
                wr<uint8_t>(CH(cur, 0x233cc), 0);
                cur = g<uint32_t>(G_cd_stream32);
                setg<uint32_t>(G_cd_limit32, rd<uint32_t>(CH(cur, 0x23170)));
                setg<uint32_t>(G_cd_raw32, rd<uint32_t>(CH(cur, 0x231e4)));
                if (g<uint32_t>(G_cd_raw32) == 0 && rd<int8_t>(CH(cur, 0x232b7)) != 1)
                {
                    // switch to the next segment's file: close the old one unless it is kept open, open the new one
                    uint32_t entry = g<uint32_t>(G_file_table32) + rd<uint32_t>(CH(cur, 0x233b0)) * sizeof(FileEntry); // UNVERIFIED: not executed by the recorded runs
                    if (rd<uint8_t>(entry + offsetof(FileEntry, is_open)) == 0)
                    {
                        m_io.ioClose(g<int32_t>(G_cd_fd32)); // UNVERIFIED: not executed by the recorded runs
                        setg<uint32_t>(G_open_files32, g<uint32_t>(G_open_files32) - 1);
                    }
                    entry = g<uint32_t>(G_file_table32) + slot * sizeof(FileEntry); // UNVERIFIED: not executed by the recorded runs
                    cur = g<uint32_t>(G_cd_stream32);
                    wr<uint32_t>(CH(cur, 0x233b0), slot);
                    if (rd<uint8_t>(entry + offsetof(FileEntry, is_open)) == 1)
                        wr<uint32_t>(CH(cur, 0x231ac), rd<uint32_t>(entry + offsetof(FileEntry, fd)));
                    else
                    {
                        const int32_t fd = m_io.ioOpen(rd<uint32_t>(entry + offsetof(FileEntry, name)), 1); // UNVERIFIED: not executed by the recorded runs
                        cur = g<uint32_t>(G_cd_stream32);
                        wr<uint32_t>(CH(cur, 0x231ac), uint32_t(fd));
                        setg<uint32_t>(G_open_files32, g<uint32_t>(G_open_files32) + 1);
                    }
                }
                cur = g<uint32_t>(G_cd_stream32);
                setg<uint32_t>(G_cd_fd32, rd<uint32_t>(CH(cur, 0x231ac)));
            }
            cur = g<uint32_t>(G_cd_stream32);
            setg<uint32_t>(G_cd_pos32, rd<uint32_t>(CH(cur, 0x2317c)));
        }
        // the next read: from the position to the end of the request, the segment or the next sector boundary, whichever is first
        pos = g<uint32_t>(G_cd_pos32);
        cur = g<uint32_t>(G_cd_stream32);
        {
            const uint32_t left = g<uint32_t>(G_cd_remaining32);
            const uint32_t segLeft = rd<uint32_t>(CH(cur, 0x23178));
            end = pos + left;
            const uint32_t segEnd = pos + segLeft;
            if (segEnd < end) end = segEnd;
        }
        if ((pos & 0x7ff) == 0)
        {
            const int32_t limit = g<int32_t>(G_cd_limit32);
            if (limit < int32_t(end)) end = uint32_t(limit);
            if ((end & 0x7ff) != 0)
            {
                if (int32_t(end - pos) < 0x801) partial = true;
                else
                {
                    int32_t e = int32_t(end);
                    if (e < 0) e += 0x7ff;
                    end = uint32_t((e >> 11) << 11);
                }
            }
        }
        else
        {
            partial = true;
            int32_t p = int32_t(pos);
            if (p < 0) p += 0x7ff;
            const int32_t boundary = ((p >> 11) + 1) << 11;
            if (boundary < int32_t(end)) end = uint32_t(boundary);
            const int32_t limit = g<int32_t>(G_cd_limit32);
            if (limit < int32_t(end)) end = uint32_t(limit);
        }
        n = end - pos;
        setg<uint32_t>(G_cd_chunk32, n);
        cur = g<uint32_t>(G_cd_stream32);
        if (rd<int8_t>(CH(cur, 0x232b7)) == 1)
        {
            // no real I/O for this stream
            f_4dec(); // UNVERIFIED: not executed by the recorded runs
            result = 1;
            setg<uint32_t>(G_cd_partial32, 0);
        }
        else if (!partial)
        {
            if (g<uint32_t>(G_cd_raw32) == 0)
            {
                f_1a678(); // UNVERIFIED: not executed by the recorded runs
                int32_t p = int32_t(pos);
                if (p < 0) p += 0x7ff;
                m_io.ioSeek(g<int32_t>(G_cd_fd32), (p >> 11) << 11, 0);
                if (g<uint8_t>(G_split8) == 0)
                    m_io.ioRead(g<int32_t>(G_cd_fd32), g<uint32_t>(G_cd_dst32), n);
                else
                {
                    int32_t i = 0; // UNVERIFIED: not executed by the recorded runs
                    for (;;)
                    {
                        int32_t d = int32_t(end - pos); // UNVERIFIED: not executed by the recorded runs
                        if (d < 0) d += 0x7ff;
                        if ((d >> 11) <= i) break;
                        const int32_t offset = i * 0x800;
                        ++i;
                        m_io.ioRead(g<int32_t>(G_cd_fd32), g<uint32_t>(G_cd_dst32) + uint32_t(offset), 0x800);
                    }
                }
                f_1a6d4(); // UNVERIFIED: not executed by the recorded runs
                f_4dec();
                result = 1;
            }
            else
            {
                int32_t p = int32_t(pos);
                if (p < 0) p += 0x7ff;
                const uint32_t lsn = g<uint32_t>(G_cd_fd32) + uint32_t(p >> 11);
                if (lsn > 0x800000u && std::getenv("GA2_STRM_DEBUG"))
                {
                    const uint32_t c2 = g<uint32_t>(G_cd_stream32);
                    std::fprintf(stderr, "[strmdbg] bad lsn %u: fd %u pos %d n %u stream %u raw %u ch.231ac %u ch.231a8(id) %u ch.233b0(slot) %u ch.231e4 %u\n", lsn, g<uint32_t>(G_cd_fd32), p, n, c2, g<uint32_t>(G_cd_raw32),
                                 rd<uint32_t>(CH(c2, 0x231ac)), rd<uint32_t>(CH(c2, 0x231a8)), rd<uint32_t>(CH(c2, 0x233b0)), rd<uint32_t>(CH(c2, 0x231e4)));
                    const uint32_t tab = g<uint32_t>(G_file_table32);
                    for (uint32_t k = 0; k < 8; ++k)
                        std::fprintf(stderr, "[strmdbg]  slot %u id %x size %u lsn %u media %u\n", k, rd<uint32_t>(tab + k * sizeof(FileEntry)), rd<uint32_t>(tab + k * sizeof(FileEntry) + offsetof(FileEntry, size)),
                                     rd<uint32_t>(tab + k * sizeof(FileEntry) + offsetof(FileEntry, lsn)), rd<uint32_t>(tab + k * sizeof(FileEntry) + offsetof(FileEntry, media)));
                }
                m_io.cdCallback(at(0x4dec));
                const uint32_t buffer = g<uint32_t>(G_cd_dst32);
                setg<uint32_t>(G_cd_sectors32, n >> 11);
                setg<uint32_t>(G_cd_lsn32, lsn);
                setg<uint32_t>(G_cd_buffer32, buffer);
                setg<uint32_t>(G_cd_mode32, at(kCdMode));
                m_io.cdSync(0x10);
                const uint32_t a1 = g<uint32_t>(G_cd_lsn32), a2 = g<uint32_t>(G_cd_sectors32), a3 = g<uint32_t>(G_cd_buffer32), a4 = g<uint32_t>(G_cd_mode32);
                setg<uint8_t>(G_cd_active8, 1);
                result = m_io.cdRead(a1, a2, a3, a4);
            }
            setg<uint32_t>(G_cd_partial32, 0);
        }
        else
        {
            // one whole sector into the temp
            int32_t p = int32_t(pos);
            if (p < 0) p += 0x7ff;
            const int32_t sector = p >> 11;
            setg<uint32_t>(G_cd_sector_off32, pos - uint32_t(sector << 11));
            if (g<uint32_t>(G_cd_raw32) == 0)
            {
                setg<uint32_t>(G_cd_last_sector32, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.ioSeek(g<int32_t>(G_cd_fd32), sector << 11, 0);
                f_1a678();
                m_io.ioRead(g<int32_t>(G_cd_fd32), at(kSectorBuffer), 0x800);
                f_1a6d4();
                f_4dec();
                result = 1;
            }
            else
            {
                bool issue = true;
                const uint32_t sectorNo = g<uint32_t>(G_cd_fd32) + uint32_t(sector);
                if (sectorNo == g<uint32_t>(G_cd_last_sector32))
                {
                    if (rd<uint8_t>(CH(cur, 0x2319e)) == 0x7e) // UNVERIFIED: not executed by the recorded runs
                    {
                        f_4dec(); // UNVERIFIED: not executed by the recorded runs
                        result = 1;
                        issue = false;
                    }
                }
                else if (rd<uint8_t>(CH(cur, 0x2319e)) == 0x7e) setg<uint32_t>(G_cd_last_sector32, sectorNo);
                if (issue)
                {
                    int32_t q = int32_t(pos);
                    if (q < 0) q += 0x7ff;
                    const uint32_t lsn = g<uint32_t>(G_cd_fd32) + uint32_t(q >> 11);
                    m_io.cdCallback(at(0x4dec));
                    setg<uint32_t>(G_cd_lsn32, lsn);
                    setg<uint32_t>(G_cd_buffer32, at(kSectorBuffer));
                    setg<uint32_t>(G_cd_sectors32, 1);
                    setg<uint32_t>(G_cd_mode32, at(kCdMode));
                    m_io.cdSync(0x10);
                    const uint32_t a1 = g<uint32_t>(G_cd_lsn32), a2 = g<uint32_t>(G_cd_sectors32), a3 = g<uint32_t>(G_cd_buffer32), a4 = g<uint32_t>(G_cd_mode32);
                    setg<uint8_t>(G_cd_active8, 1);
                    result = m_io.cdRead(a1, a2, a3, a4);
                }
            }
            setg<uint32_t>(G_cd_partial32, 1);
        }
        if (result == 0)
        {
            // the read was refused
            if (g<uint32_t>(G_cd_state32) == 0) // UNVERIFIED: not executed by the recorded runs
            {
                f_60d4(); // UNVERIFIED: not executed by the recorded runs
                setg<uint32_t>(G_cd_state32, 1);
                setg<uint32_t>(G_cd_restart32, 1);
                setg<uint8_t>(G_cd_flag8, 1);
            }
            m_io.print(at(0x1c028), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_cd_idle32, 1);
            return;
        }

    after:
        if (g<uint32_t>(G_cd_stage32) != 0) return;
        // the request is finished: close the file, and if this was the stream a CD error stopped, resume the streams
        if (g<uint32_t>(G_cd_raw32) == 0)
        {
            cur = g<uint32_t>(G_cd_stream32); // UNVERIFIED: not executed by the recorded runs
            if (rd<int8_t>(CH(cur, 0x232b7)) != 1)
            {
                const uint32_t entry = g<uint32_t>(G_file_table32) + rd<uint32_t>(CH(cur, 0x233b0)) * sizeof(FileEntry); // UNVERIFIED: not executed by the recorded runs
                if (rd<uint8_t>(entry + offsetof(FileEntry, is_open)) == 0)
                {
                    m_io.ioClose(g<int32_t>(G_cd_fd32)); // UNVERIFIED: not executed by the recorded runs
                    setg<uint32_t>(G_open_files32, g<uint32_t>(G_open_files32) - 1);
                }
            }
        }
        if (g<uint32_t>(G_cd_state32) == 0 && g<uint32_t>(G_cd_restart32) == 1 && g<uint8_t>(G_cd_failed8) == g<uint32_t>(G_cd_stream32))
        {
            m_io.print(at(0x1c060), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_cd_restart32, 0);
            f_6320();
        }
        setg<uint32_t>(G_cd_idle32, 1);
        callStage(g<uint32_t>(G_cd_done_cb32) - m_base, 1, 0, 0);
    }

    // image 0x60d4: CDError_PauseStreams: silences the voices of the ADPCM streams by setting their pitch to 0 (the stream's pitch, 0x231a6, is kept in the
    // pitch cache to be restored) and pauses the PCM stream
    void Driver::f_60d4()
    {
        m_io.print(at(0x1c088), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        m_io.print(at(0x1c0a0), 0, 0, 0);
        const int32_t count = g<int32_t>(G_channel_count32);
        for (int32_t i = 0; i < count; ++i)
        {
            const uint32_t ch = uint32_t(i); // UNVERIFIED: not executed by the recorded runs
            if (rd<uint8_t>(CH(ch, 0x2319c)) != 1) continue;
            const uint8_t type = rd<uint8_t>(CH(ch, 0x2319e));
            if (type == 0)
            {
                const uint32_t voice = channelVoice(ch); // UNVERIFIED: not executed by the recorded runs
                const uint16_t pitch = rd<uint16_t>(CH(ch, 0x231a6));
                if (rd<uint8_t>(at(G_voice_flag8) + voice) == 1) continue;
                wr<uint16_t>(at(G_voice_paused16) + voice * 2, 1);
                wr<uint8_t>(at(G_voice_flag8) + voice, 0);
                if (rd<uint16_t>(CH(ch, 0x232da)) != 0)
                {
                    int32_t k = 0; // UNVERIFIED: not executed by the recorded runs
                    do
                    {
                        wr<uint8_t>(at(G_voice_flag8) + rd<uint16_t>(CH(ch, 0x232c8) + uint32_t(k) * 2), 0); // UNVERIFIED: not executed by the recorded runs
                        ++k;
                    } while (k < int32_t(rd<uint16_t>(CH(ch, 0x232da))));
                    if (rd<uint16_t>(CH(ch, 0x232da)) != 0)
                    {
                        k = 0; // UNVERIFIED: not executed by the recorded runs
                        do
                        {
                            setPitchOfVoice(rd<uint16_t>(CH(ch, 0x232c8) + uint32_t(k) * 2), 0); // UNVERIFIED: not executed by the recorded runs
                            ++k;
                        } while (k < int32_t(rd<uint16_t>(CH(ch, 0x232da))));
                    }
                }
                setPitchOfVoice(voice, 0); // UNVERIFIED: not executed by the recorded runs
                if (rd<uint16_t>(CH(ch, 0x232da)) != 0)
                {
                    int32_t k = 0; // UNVERIFIED: not executed by the recorded runs
                    do
                    {
                        wr<uint16_t>(at(G_voice_pitch16) + uint32_t(rd<uint16_t>(CH(ch, 0x232c8) + uint32_t(k) * 2)) * 2, pitch); // UNVERIFIED: not executed by the recorded runs
                        ++k;
                    } while (k < int32_t(rd<uint16_t>(CH(ch, 0x232da))));
                }
                wr<uint16_t>(at(G_voice_pitch16) + voice * 2, pitch); // UNVERIFIED: not executed by the recorded runs
            }
            else if (type == 1) // UNVERIFIED: not executed by the recorded runs
            {
                const uint8_t paused = g<uint8_t>(G_pcm_paused8); // UNVERIFIED: not executed by the recorded runs
                pausePcm();
                setg<uint8_t>(G_pcm_flag8, 1);
                setg<uint8_t>(G_pcm_paused8, paused);
            }
        }
    }

    // image 0x6320: (our name for the inverse of CDError_PauseStreams: CDError_ResumeStreams) re-syncs the read position of linked (interleaved) voices, gives the silenced voices their pitch back
    // and restarts the PCM stream
    void Driver::f_6320()
    {
        const auto selector = [this](uint32_t voice) // UNVERIFIED: not executed by the recorded runs
        {
            return (voiceCore(int32_t(voice)) | voiceInCore(int32_t(voice)) << 1 | 0x2240) & 0xffff; // UNVERIFIED: not executed by the recorded runs
        };
        const int32_t count = g<int32_t>(G_channel_count32); // UNVERIFIED: not executed by the recorded runs
        for (int32_t i = 0; i < count; ++i)
        {
            const uint32_t ch = uint32_t(i); // UNVERIFIED: not executed by the recorded runs
            if (!(rd<uint8_t>(CH(ch, 0x2327b)) == 1 && rd<uint8_t>(CH(ch, 0x2319c)) == 1)) continue;
            const uint32_t voice = channelVoice(ch);
            const uint32_t nax = m_io.sdGetAddr(selector(voice));
            const uint32_t delta = nax - rd<uint32_t>(CH(ch, 0x23154));
            if (!(0 < g<int32_t>(G_channel_count32))) continue;
            for (int32_t j = 0; j < g<int32_t>(G_channel_count32); ++j)
            {
                const uint32_t other = uint32_t(j); // UNVERIFIED: not executed by the recorded runs
                if (rd<uint32_t>(CH(other, 0x23280)) == rd<uint32_t>(CH(ch, 0x23280)) && rd<uint8_t>(CH(other, 0x2319c)) == 1 && j != i)
                {
                    const uint32_t v = channelVoice(other); // UNVERIFIED: not executed by the recorded runs
                    m_io.sdSetAddr(selector(v), rd<uint32_t>(CH(other, 0x23154)) + delta);
                    if (rd<uint16_t>(CH(other, 0x232da)) != 0)
                    {
                        int32_t k = 0; // UNVERIFIED: not executed by the recorded runs
                        if (rd<uint16_t>(CH(other, 0x232da)) != 0)
                        {
                            do // UNVERIFIED: not executed by the recorded runs
                            {
                                ++k; // UNVERIFIED: not executed by the recorded runs
                                const uint32_t child = rd<uint16_t>(CH(other, 0x232c8) + uint32_t(k - 1) * 2);
                                m_io.sdSetAddr(selector(child), rd<uint32_t>(CH(other, 0x23154)) + delta);
                            } while (k < int32_t(rd<uint16_t>(CH(other, 0x232da))));
                        }
                    }
                }
            }
        }
        for (int32_t i = 0; i < g<int32_t>(G_channel_count32); ++i) // UNVERIFIED: not executed by the recorded runs
        {
            const uint32_t ch = uint32_t(i); // UNVERIFIED: not executed by the recorded runs
            if (rd<uint8_t>(CH(ch, 0x2319c)) != 1) continue;
            const uint8_t type = rd<uint8_t>(CH(ch, 0x2319e));
            if (type == 0)
            {
                const uint32_t voice = channelVoice(ch); // UNVERIFIED: not executed by the recorded runs
                if (rd<uint16_t>(at(G_voice_paused16) + voice * 2) != 0)
                {
                    if (rd<uint16_t>(CH(ch, 0x232da)) != 0) // UNVERIFIED: not executed by the recorded runs
                    {
                        int32_t k = 0; // UNVERIFIED: not executed by the recorded runs
                        if (rd<uint16_t>(CH(ch, 0x232da)) != 0)
                        {
                            do // UNVERIFIED: not executed by the recorded runs
                            {
                                setPitchOfVoice(rd<uint16_t>(CH(ch, 0x232c8) + uint32_t(k) * 2), rd<uint16_t>(at(G_voice_pitch16) + voice * 2)); // UNVERIFIED: not executed by the recorded runs
                                ++k;
                            } while (k < int32_t(rd<uint16_t>(CH(ch, 0x232da))));
                        }
                    }
                    setPitchOfVoice(voice, rd<uint16_t>(at(G_voice_pitch16) + voice * 2)); // UNVERIFIED: not executed by the recorded runs
                    wr<uint16_t>(CH(ch, 0x231a6), rd<uint16_t>(at(G_voice_pitch16) + voice * 2));
                }
            }
            else if (type == 1) // UNVERIFIED: not executed by the recorded runs
            {
                if (g<uint8_t>(G_pcm_paused8) == 0) // UNVERIFIED: not executed by the recorded runs
                {
                    if (g<uint8_t>(G_pcm_running8) != 0) continuePcm(); // UNVERIFIED: not executed by the recorded runs
                    else if (g<uint8_t>(G_pcm_paused8) != 0) startPcm();
                }
                else if (g<uint8_t>(G_pcm_running8) == 0) // UNVERIFIED: not executed by the recorded runs
                {
                    if (g<uint8_t>(G_pcm_paused8) != 0) startPcm(); // UNVERIFIED: not executed by the recorded runs
                }
                setg<uint8_t>(G_pcm_flag8, 0); // UNVERIFIED: not executed by the recorded runs
            }
        }
        for (int32_t k = 0x2f; k >= 0; --k) wr<uint16_t>(at(G_voice_paused16) + uint32_t(k) * 2, 0); // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x9130: (our name: SaveSegmentState) snapshot of the stream's segment table into the globals (and the tables at 0x21cd0, 0x22a80, 0x22ab0, 0x22200) that the poll reports
    void Driver::f_9130(int32_t a1)
    {
        const uint32_t ch = uint32_t(a1); // UNVERIFIED: not executed by the recorded runs
        setg<uint32_t>(0x1f184, rd<uint32_t>(CH(ch, 0x2316c)));
        const uint32_t seg = rd<uint16_t>(CH(ch, 0x23278));
        const uint32_t segLeft = rd<uint32_t>(CH(ch, 0x23178));
        setg<uint32_t>(0x21cd0, rd<uint32_t>(CH(ch, 0x2320c)));
        const uint32_t last = rd<uint8_t>(CH(ch, 0x2327a));
        setg<uint32_t>(0x22ab0, rd<uint32_t>(CH(ch, 0x23254)));
        const uint32_t filePos = rd<uint32_t>(CH(ch, 0x2317c));
        setg<uint32_t>(0x22a80, rd<uint32_t>(CH(ch, 0x231e8)));
        setg<uint32_t>(0x22200, rd<uint32_t>(CH(ch, 0x231ac)));
        setg<uint32_t>(0x1f2d0, seg);
        setg<uint32_t>(0x1f2c4, segLeft);
        setg<uint32_t>(0x1f2c8, last);
        setg<uint32_t>(0x1f214, filePos);
        {
            int32_t i = 1; // UNVERIFIED: not executed by the recorded runs
            if (i < int32_t(rd<uint8_t>(CH(ch, 0x2327a))) + 1)
            {
                uint32_t offset = 4; // UNVERIFIED: not executed by the recorded runs
                do
                {
                    setg<uint32_t>(0x21cd0 + offset, rd<uint32_t>(CH(ch, 0x2320c) + offset)); // UNVERIFIED: not executed by the recorded runs
                    setg<uint32_t>(0x22a80 + offset, rd<uint32_t>(CH(ch, 0x231e8) + offset));
                    const uint32_t segSize = rd<uint32_t>(CH(ch, 0x23254) + offset);
                    const uint32_t id = g<uint32_t>(0x22a80 + offset);
                    setg<uint32_t>(0x22ab0 + offset, segSize);
                    const uint32_t slot = findFileSlot(id);
                    ++i;
                    setg<uint32_t>(0x22200 + offset, rd<uint32_t>(g<uint32_t>(G_file_table32) + slot * sizeof(FileEntry) + offsetof(FileEntry, lsn)));
                    offset += 4;
                } while (i < int32_t(rd<uint8_t>(CH(ch, 0x2327a))) + 1);
            }
        }
        setg<uint32_t>(G_seg_gen32, (g<uint32_t>(G_seg_gen32) + 1) & 0x3f); // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x9340: (our name: RequestRead) works out how many bytes the stream still has to read in all its segments, latches the stage callback `a3` and issues the
    // read request (f_4b88) for `a2` bytes, or defers it (0x1f188) when the deferral guard is off. `a3` is an IOP address.
    uint32_t Driver::f_9340(int32_t a1, int32_t a2, uint32_t a3)
    {
        const uint32_t ch = uint32_t(a1);
        if (g<uint8_t>(G_defer_guard8) == 0)
        {
            f_9130(a1); // UNVERIFIED: not executed by the recorded runs
            if (rd<uint8_t>(CH(ch, 0x2319e)) == 0x7e) setg<uint32_t>(G_load_dest32, 0x7e);
            else setg<uint32_t>(G_load_dest32, 0x7d);
        }
        if (rd<uint8_t>(CH(ch, 0x231a1)) == 2)
        {
            wr<uint8_t>(CH(ch, 0x2319f), 3); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_load_state32, 0);
            if (rd<uint8_t>(CH(ch, 0x2319e)) < 2) return 0;
            setg<uint32_t>(G_cd_stream32, ch);
            callStage(a3 - m_base, 1, 0, 0);
            return 0;
        }
        int32_t total = rd<int32_t>(CH(ch, 0x23178));
        uint32_t seg = rd<uint16_t>(CH(ch, 0x23278));
        if (rd<int8_t>(CH(ch, 0x232b7)) == 1 && g<uint8_t>(G_defer_guard8) != 0)
            total = rd<int32_t>(CH(ch, 0x2329c)); // UNVERIFIED: not executed by the recorded runs
        else
        {
            wr<int32_t>(CH(ch, 0x232a0), a2);
            if (int32_t(seg) < int32_t(rd<uint8_t>(CH(ch, 0x2327a))))
            {
                do // UNVERIFIED: not executed by the recorded runs
                {
                    ++seg; // UNVERIFIED: not executed by the recorded runs
                    total += rd<int32_t>(CH(ch, 0x23254) + seg * 4);
                } while (int32_t(seg) < int32_t(rd<uint8_t>(CH(ch, 0x2327a))));
            }
            if (rd<int8_t>(CH(ch, 0x233cc)) == 1) total += rd<int32_t>(CH(ch, 0x23188));
        }
        wr<int32_t>(CH(ch, 0x2329c), total);
        if (a3 != 0) setg<uint32_t>(G_stage_cb32, a3);
        if (a2 < total || rd<uint8_t>(CH(ch, 0x231a1)) == 0)
        {
            if (g<uint8_t>(G_defer_guard8) == 0)
            {
                setg<int32_t>(G_defer_bytes32, a2); // UNVERIFIED: not executed by the recorded runs
                return 0;
            }
            f_4b88(rd<uint32_t>(CH(ch, 0x231ac)), rd<uint32_t>(CH(ch, 0x2317c)), rd<uint32_t>(CH(ch, 0x2316c)), rd<uint32_t>(CH(ch, 0x23170)), uint32_t(a2), a1, at(0x19d04));
        }
        else
        {
            if (rd<uint8_t>(CH(ch, 0x231a1)) != 1 && rd<uint8_t>(CH(ch, 0x2319e)) < 2) return 0xffffffffu;
            if (g<uint8_t>(G_defer_guard8) == 0)
            {
                setg<int32_t>(G_defer_bytes32, total); // UNVERIFIED: not executed by the recorded runs
                return 0;
            }
            f_4b88(rd<uint32_t>(CH(ch, 0x231ac)), rd<uint32_t>(CH(ch, 0x2317c)), rd<uint32_t>(CH(ch, 0x2316c)), rd<uint32_t>(CH(ch, 0x23170)), uint32_t(total), a1, at(0x1aa30));
        }
        return 0;
    }

    // image 0x7cc0: (our name: AdvanceMibCounter)(ch): a parent of an interleaved group counts up (unless its status is 5), a child copies its parent's counter
    void Driver::f_7cc0(int32_t a1)
    {
        const uint32_t ch = uint32_t(a1);
        if (rd<uint8_t>(CH(ch, 0x2327b)) == 1 && rd<uint8_t>(CH(ch, 0x2319d)) != 5)
        {
            wr<uint8_t>(CH(ch, 0x2327c), uint8_t(rd<uint8_t>(CH(ch, 0x2327c)) + 1));
            return;
        }
        if (rd<uint8_t>(CH(ch, 0x2327b)) == 2)
        {
            if (rd<uint8_t>(CH(ch, 0x2319d)) != 5)
                wr<uint8_t>(CH(ch, 0x2327c), rd<uint8_t>(CH(rd<uint32_t>(CH(ch, 0x23280)), 0x2327c)));
        }
    }

    // image 0x16d3c: (our name: AddLoadedBytes)(ch): after a load, advances the shared write address of its destination type (0x7e: 0x1f260, 0x7d: 0x1f2ac, 0x7f: 0x1eddc) unless its first-chunk flag is set
    void Driver::f_16d3c(int32_t a1)
    {
        const uint32_t ch = uint32_t(a1);
        const uint8_t type = rd<uint8_t>(CH(ch, 0x2319e));
        uint32_t add = rd<uint32_t>(CH(ch, 0x232e4));
        if (type == 0x7e)
        {
            if (g<uint8_t>(G_ee_set_8e1) == 0) setg<uint32_t>(G_ee_write32, g<uint32_t>(G_ee_write32) + add);
        }
        else if (type == 0x7d) // UNVERIFIED: not executed by the recorded runs
        {
            if (g<uint8_t>(G_ee_set_8e2) == 0) setg<uint32_t>(G_iop_write32, g<uint32_t>(G_iop_write32) + add); // UNVERIFIED: not executed by the recorded runs
        }
        else if (type == 0x7f) // UNVERIFIED: not executed by the recorded runs
        {
            add = rd<uint32_t>(CH(ch, 0x232dc)) + 15; // UNVERIFIED: not executed by the recorded runs
            if (g<uint8_t>(G_ee_set_8e0) == 0) setg<uint32_t>(G_load_addr_1eddc32, g<uint32_t>(G_load_addr_1eddc32) + (add & 0xfffffff0u));
        }
    }

    // image 0x16e24: (our name: DetectTrayOpen) the CD reported the tray open while a stream was reading: pauses all streams and tells the EE
    void Driver::f_16e24()
    {
        const int32_t one = g<int32_t>(G_cd_tray32);
        if (one == 1 && g<int32_t>(G_unk_ee04_32) == 0 && g<int8_t>(G_cd_err8) == 2)
        {
            setg<uint32_t>(G_cd_idle32, 0); // UNVERIFIED: not executed by the recorded runs
            if (g<uint32_t>(G_cd_state32) == 0)
            {
                f_60d4(); // UNVERIFIED: not executed by the recorded runs
                setg<uint8_t>(G_cd_flag8, uint8_t(one));
                setg<int32_t>(G_cd_restart32, one);
                setg<int32_t>(G_cd_state32, one);
                m_io.print(at(0x1c238), 0, 0, 0);
                f_12d84(g<uint32_t>(G_cd_stream32), 0, 0, 2);
            }
        }
    }

    // ---- the ADPCM end marks: patch the loop flags (byte 1 of a 16-byte ADPCM block) in the stream's IOP buffer ----
    // `a1` is the channel; the mark is only written when the address lies in the buffer of the channel that owns the data (0x1a50c, 0x1a4b4 say which)
    void Driver::adpcmMarkError(uint32_t format, uint32_t address, uint32_t owner)
    {
        m_io.print(at(format), address, 0, 0); // UNVERIFIED: not executed by the recorded runs
        m_io.print(at(0x1e89c), owner, rd<uint32_t>(CH(owner, 0x23158)), 0);
        m_io.print(at(0x1e8bc), owner, rd<uint32_t>(CH(owner, 0x231d0)), 0);
    }

    // image 0x1a070: _AdpcmSetMarkClearEND(ch, buffer, size): clears the flag byte of the last block
    uint32_t Driver::f_1a070(uint32_t a1, int32_t a2, int32_t a3)
    {
        const uint32_t owner = uint32_t(f_1a50c(int32_t(a1)));
        const uint32_t end = uint32_t(a2) + uint32_t(a3);
        if (f_1a4b4(int32_t(owner), end - 0xf) == 0)
        {
            wr<uint8_t>(end - 0xf, 0);
            return 0;
        }
        adpcmMarkError(0x1e96c, uint32_t(a2), owner); // UNVERIFIED: not executed by the recorded runs
        return 0xffffffffu;
    }

    // image 0x1a124: _AdpcmSetMarkRESTART(ch, buffer, size): clears the flag bytes of the last two blocks
    uint32_t Driver::f_1a124(uint32_t a1, int32_t a2, int32_t a3)
    {
        const uint32_t owner = uint32_t(f_1a50c(int32_t(a1)));
        const uint32_t end = uint32_t(a2) + uint32_t(a3);
        if (f_1a4b4(int32_t(owner), end - 0x1f) == 0)
        {
            wr<uint8_t>(end - 0xf, 0);
            wr<uint8_t>(end - 0x1f, 0);
            return 0;
        }
        adpcmMarkError(0x1e938, uint32_t(a2), owner); // UNVERIFIED: not executed by the recorded runs
        return 0xffffffffu;
    }

    // image 0x1a1dc: a second copy of _AdpcmSetMarkRESTART (the one the read step calls)
    uint32_t Driver::f_1a1dc(uint32_t a1, int32_t a2, int32_t a3)
    {
        const uint32_t owner = uint32_t(f_1a50c(int32_t(a1))); // UNVERIFIED: not executed by the recorded runs
        const uint32_t end = uint32_t(a2) + uint32_t(a3);
        if (f_1a4b4(int32_t(owner), end - 0x1f) == 0)
        {
            wr<uint8_t>(end - 0xf, 0); // UNVERIFIED: not executed by the recorded runs
            wr<uint8_t>(end - 0x1f, 0);
            return 0;
        }
        adpcmMarkError(0x1e938, uint32_t(a2), owner); // UNVERIFIED: not executed by the recorded runs
        return 0xffffffffu;
    }

    // image 0x1a294: _AdpcmSetMarkEND(ch, buffer, size): flag byte of the last block := 3 (end, repeat)
    uint32_t Driver::f_1a294(uint32_t a1, int32_t a2, int32_t a3)
    {
        const uint32_t owner = uint32_t(f_1a50c(int32_t(a1)));
        const uint32_t end = uint32_t(a2) + uint32_t(a3);
        if (f_1a4b4(int32_t(owner), end - 0xf) == 0)
        {
            wr<uint8_t>(end - 0xf, 3);
            return 0;
        }
        adpcmMarkError(0x1e908, uint32_t(a2), owner); // UNVERIFIED: not executed by the recorded runs
        return 0xffffffffu;
    }

    // image 0x1a34c: _AdpcmSetMarkSTART(ch, buffer): flag byte of the first block := 6 (loop start, repeat)
    uint32_t Driver::f_1a34c(uint32_t a1, int32_t a2)
    {
        const uint32_t owner = uint32_t(f_1a50c(int32_t(a1)));
        if (f_1a4b4(int32_t(owner), uint32_t(a2) + 1) == 0)
        {
            wr<uint8_t>(uint32_t(a2) + 1, 6);
            return 0;
        }
        adpcmMarkError(0x1e8d8, uint32_t(a2), owner); // UNVERIFIED: not executed by the recorded runs
        return 0xffffffffu;
    }

    // image 0x1a3f4: _AdpcmSetMarkFINAL(ch, buffer, size): last block's flag byte := 7, the one before it := 1
    uint32_t Driver::f_1a3f4(uint32_t a1, int32_t a2, int32_t a3)
    {
        const uint32_t owner = uint32_t(f_1a50c(int32_t(a1)));
        const uint32_t end = uint32_t(a2) + uint32_t(a3);
        if (f_1a4b4(int32_t(owner), end - 0x1f) == 0)
        {
            wr<uint8_t>(end - 0xf, 7);
            wr<uint8_t>(end - 0x1f, 1);
            return 0;
        }
        adpcmMarkError(0x1e86c, uint32_t(a2), owner); // UNVERIFIED: not executed by the recorded runs
        return 0xffffffffu;
    }

    // ---- the pause handshake with the RPC thread around an ioman read: the streamer lets the RPC thread run when it asks to ----
    // image 0x1a558: if the RPC thread asked the streamer to stop (0x1ed34), clears the request and wakes it (thbase ordinal 25, called with the RPC thread's id
    // from 0x1f200: it is WakeupThread by the SDK's numbering, the Imports class names that ordinal sleepThread)
    void Driver::f_1a558()
    {
        if (g<int32_t>(G_rpc_asleep32) == 1) // UNVERIFIED: not executed by the recorded runs
        {
            setg<uint32_t>(G_rpc_asleep32, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.sleepThread();
        }
    }

    // image 0x1a678: before an ioman read: remembers the streamer's progress marker, clears it, and lets the RPC thread run if it waits
    void Driver::f_1a678()
    {
        const uint32_t marker = g<uint32_t>(G_streamer_busy32); // UNVERIFIED: not executed by the recorded runs
        setg<uint32_t>(G_streamer_busy32, 0);
        const int32_t waiting = g<int32_t>(G_rpc_asleep32);
        setg<uint32_t>(G_streamer_saved32, marker);
        if (waiting == 1)
        {
            setg<uint32_t>(G_rpc_asleep32, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.sleepThread();
        }
    }

    // image 0x1a6d4: after an ioman read: restores the progress marker and waits (waking the RPC thread when it asks) while an EE command is running.
    // The original spins here without a yield: a host with a real scheduler lets the RPC side run through the Imports calls.
    void Driver::f_1a6d4()
    {
        setg<uint32_t>(G_streamer_busy32, g<uint32_t>(G_streamer_saved32)); // UNVERIFIED: not executed by the recorded runs
        while (g<int32_t>(G_rpc_busy32) == 1)
        {
            if (g<int32_t>(G_rpc_asleep32) == 1) // UNVERIFIED: not executed by the recorded runs
            {
                setg<uint32_t>(G_rpc_asleep32, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.sleepThread();
            }
        }
    }

    // image 0x19d04: calls the stage callback of the request (the pointer at 0x1f244)
    void Driver::f_19d04()
    {
        callStage(g<uint32_t>(G_stage_cb32) - m_base, 1, 0, 0);
    }

    // image 0x1aab4: SearchForFileID: the first free entry of the file table that comes before an entry with this id; 0 when the id exists or the table is full
    uint32_t Driver::f_1aab4(int32_t a1)
    {
        const uint32_t count = g<uint32_t>(G_file_count32); // UNVERIFIED: not executed by the recorded runs
        uint32_t entry = g<uint32_t>(G_file_table32);
        if (count != 0)
        {
            uint32_t i = 0; // UNVERIFIED: not executed by the recorded runs
            do
            {
                const uint32_t id = rd<uint32_t>(entry); // UNVERIFIED: not executed by the recorded runs
                if (id == 0xffffffffu) return entry;
                ++i;
                if (id == uint32_t(a1)) return 0;
                entry += sizeof(FileEntry);
            } while (i < count);
        }
        m_io.print(at(0x1ce88), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        return 0;
    }

    // image 0x1a904: the second StartCdRead: registers the completion callback, (when `a1` is 0) saves the read's arguments, and issues sceCdRead with the saved ones
    void Driver::f_1a904(int32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
    {
        m_io.cdCallback(at(0x4dec)); // UNVERIFIED: not executed by the recorded runs
        if ((a1 & 0xff) == 0)
        {
            setg<uint32_t>(G_cd_lsn32, a2); // UNVERIFIED: not executed by the recorded runs
            setg<uint32_t>(G_cd_sectors32, a3);
            setg<uint32_t>(G_cd_buffer32, a4);
            setg<uint32_t>(G_cd_mode32, a5);
        }
        m_io.cdSync(0x10); // UNVERIFIED: not executed by the recorded runs
        const uint32_t lsn = g<uint32_t>(G_cd_lsn32), sectors = g<uint32_t>(G_cd_sectors32), buffer = g<uint32_t>(G_cd_buffer32), mode = g<uint32_t>(G_cd_mode32);
        setg<uint8_t>(G_cd_active8, 1);
        m_io.cdRead(lsn, sectors, buffer, mode);
    }

    // ---- the stage callbacks (code 0x16f74 .. 0x171e8, 0x189b0, 0x18a20, 0x193f4, 0x1a9c0/0x1aa30; no decompilation: read from the disassembly) ----
    // The channel they work on is the one the CD reader serves (0x1f27c). Statuses (0x2319d): 5 preTRANSFER1, 6 preTRANSFER2, 7 KEYED_ON, 0 PLAYING, 1 PLAY.

    // image 0x16f74: the request for a stream in status 5: refills the first half through 0x881c (callback 0x17020, or 0x17158 for a parent of an interleaved
    // group), else clears the load state
    void Driver::f_16f74()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319d)) == 5)
        {
            if (rd<uint8_t>(CH(ch, 0x2327b)) == 0) f_881c(ch, rd<int32_t>(CH(ch, 0x231d0)), 2, at(0x17020));
            else f_881c(ch, rd<int32_t>(CH(ch, 0x231d0)), 2, at(0x17158));
        }
        else setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x17020: status 5 -> 1 (PLAY), load state cleared
    void Driver::f_17020()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319d)) == 5) wr<uint8_t>(CH(ch, 0x2319d), 1);
        setg<uint32_t>(G_load_state32, 0);
    }

    // image 0x1706c: status 7 -> 0, load state cleared, no stream loading (0x1ee0c := -1)
    void Driver::f_1706c()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32); // UNVERIFIED: not executed by the recorded runs
        if (rd<uint8_t>(CH(ch, 0x2319d)) == 7) wr<uint8_t>(CH(ch, 0x2319d), 0);
        setg<uint32_t>(G_load_state32, 0);
        setg<int32_t>(G_load_stream32, -1);
    }

    // image 0x170c0: phase (0x2319f) := 1 unless it is 3, load state cleared
    void Driver::f_170c0()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319f)) != 3) wr<uint8_t>(CH(ch, 0x2319f), 1);
        setg<uint32_t>(G_load_state32, 0);
    }

    // image 0x1710c: phase (0x2319f) := 0 unless it is 3, load state cleared
    void Driver::f_1710c()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319f)) != 3) wr<uint8_t>(CH(ch, 0x2319f), 0);
        setg<uint32_t>(G_load_state32, 0);
    }

    // image 0x17158: status 5 -> 6 (preTRANSFER2), load state cleared
    void Driver::f_17158()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319d)) == 5) wr<uint8_t>(CH(ch, 0x2319d), 6);
        setg<uint32_t>(G_load_state32, 0);
    }

    // image 0x171a4: status 6 -> 1 (PLAY), load state cleared
    void Driver::f_171a4()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319d)) == 6) wr<uint8_t>(CH(ch, 0x2319d), 1);
        setg<uint32_t>(G_load_state32, 0);
    }

    // image 0x189b0: in status 0 (PLAYING): refills the half (0x231d4 bytes) through 0x881c (callback 0x1710c), else clears the load state
    void Driver::f_189b0()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319d)) == 0) f_881c(ch, rd<int32_t>(CH(ch, 0x231d4)), 1, at(0x1710c));
        else setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x18a20: as 0x189b0 with phase 0 and callback 0x170c0
    void Driver::f_18a20()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319d)) == 0) f_881c(ch, rd<int32_t>(CH(ch, 0x231d4)), 0, at(0x170c0));
        else setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x193f4: as 0x189b0 with the whole buffer (0x231d0 bytes)
    void Driver::f_193f4()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (rd<uint8_t>(CH(ch, 0x2319d)) == 0) f_881c(ch, rd<int32_t>(CH(ch, 0x231d0)), 1, at(0x1710c));
        else setg<uint32_t>(G_load_state32, 0); // UNVERIFIED: not executed by the recorded runs
    }

    // image 0x1a9c0: when the stream has a pending end offset (0x232b8) and its data pointer is the one recorded (0x232c0): clears the pending state and
    // returns the offset (0x232bc), else 0
    uint32_t Driver::f_1a9c0(int32_t a1)
    {
        const uint32_t ch = uint32_t(a1); // UNVERIFIED: not executed by the recorded runs
        if (rd<uint8_t>(CH(ch, 0x232b8)) == 0) return 0;
        const uint32_t data = rd<uint32_t>(CH(ch, 0x2316c));
        const uint32_t recorded = rd<uint32_t>(CH(ch, 0x232c0));
        if (data != recorded) return 0;
        wr<uint8_t>(CH(ch, 0x232b8), 0);
        return rd<uint32_t>(CH(ch, 0x232bc));
    }

    // image 0x1aa30: the stage callback of a request that ends the stream's data: a one-shot or loop-less stream (type < 2 with 0x231a1 == 1, or type >= 2)
    // gets 0x231a1 := 2 and the stage callback at 0x1f244 is called
    void Driver::f_1aa30()
    {
        const uint32_t ch = g<uint32_t>(G_cd_stream32);
        if (!(rd<uint8_t>(CH(ch, 0x2319e)) < 2) || rd<uint8_t>(CH(ch, 0x231a1)) == 1)
        {
            wr<uint8_t>(CH(ch, 0x231a1), 2);
            callStage(g<uint32_t>(G_stage_cb32) - m_base, 1, 0, 0);
        }
    }
}

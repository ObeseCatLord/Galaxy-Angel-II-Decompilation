// MultiStream voice, reverb and pause messages (task A5a): translated from images 0x9bd8, 0xad38, 0xb3d8, 0xe6d8, 0xe84c, 0xe9ac, 0x15a04, 0x19ae8,
// 0x16364, 0x197a8, 0x17b4c, 0x18444, 0x184a4. Voices are numbered 0..0x2f: voice / 0x18 is the SPU2 core, voice % 0x18 the voice in the core.
#include "ga2/snd/stream_driver.h"

#include <cstddef>

namespace ga2::snd::stream
{
    namespace
    {
        constexpr uint32_t G_voice_mask32 = 0x1ed14;       // u32[2]: the voices the driver manages, per core
        constexpr uint32_t G_reverb_send32 = 0x1ed54;      // u32[2]: reverb-send bits per core
        constexpr uint32_t G_reverb_mode32 = 0x1ed5c;      // u32[2]: reverb mode per core (0 = off)
        constexpr uint32_t G_reverb_area_a32 = 0x1ed64;
        constexpr uint32_t G_reverb_area_b32 = 0x1ed68;
        constexpr uint32_t G_reverb_area32 = 0x1ed6c;      // u32[2]: end address of each core's work area
        constexpr uint32_t G_reverb_size32 = 0x1ed74;      // u32[2]
        constexpr uint32_t G_reverb_sizes32 = 0x1ed7c;     // u32[]: work-area size per mode
        constexpr uint32_t G_effect_attr = 0x22a60;        // the sceSdEffectAttr the module keeps in its bss
        constexpr uint32_t G_channel_count32 = 0x1edd4;
        constexpr uint32_t G_pcm_paused8 = 0x1f1c4;
        constexpr uint32_t G_pcm_buffer32 = 0x1f1ac;
        constexpr uint32_t G_pcm_size32 = 0x1f1b0;
        constexpr uint32_t G_pcm_running8 = 0x1f1bc;
        constexpr uint32_t G_pcm_mode8 = 0x1f1be;
        constexpr uint32_t G_pcm_vol_l32 = 0x1f270;
        constexpr uint32_t G_pcm_vol_r32 = 0x1f220;
        constexpr uint32_t G_pcm_pos32 = 0x1f264;
        constexpr uint32_t G_pcm_pause_req8 = 0x1f1c5;
        constexpr uint32_t G_cd_pause32 = 0x1edcc;
        constexpr uint32_t G_sema_spu32 = 0x1ed0c;
        constexpr uint32_t G_sema_dma32 = 0x1ed10;
    }

    #define CH(ch, abs) (chan(ch) + ((abs) - kChannelBase))

    // image 0x9bd8 (message 7): initialises the SPU2 for the streamer and creates the two semaphores shared with SCREAM
    void Driver::initSpu()
    {
        m_io.sdInit(0);
        m_io.sdSetCoreAttr(10, 0x800);
        m_io.sdSetParam(0x980, 0x3fff);
        m_io.sdSetParam(0xa80, 0x3fff);
        m_io.sdSetParam(0x981, 0x3fff);
        m_io.sdSetParam(0xa81, 0x3fff);
        setg<uint32_t>(0x1ed54, 0);
        setg<uint32_t>(0x1ed58, 0);
        setg<uint32_t>(0x1ed4c, 0xffffff);
        setg<uint32_t>(0x1ed50, 0xffffff);
        if (g<int32_t>(G_sema_spu32) == -1)
        {
            setg<int32_t>(G_sema_spu32, m_io.createSema(G_sema_spu32));
            if (g<int32_t>(G_sema_spu32) < 0)
            {
                m_io.print(at(0x1c500), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1c518), 0, 0, 0);
                return;                                     // the module spins forever here
            }
            m_io.screamSetSpuSema(g<int32_t>(G_sema_spu32));
        }
        if (g<int32_t>(G_sema_dma32) == -1)
        {
            setg<int32_t>(G_sema_dma32, m_io.createSema(G_sema_dma32));
            if (g<int32_t>(G_sema_dma32) < 0)
            {
                m_io.print(at(0x1c500), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1c540), 0, 0, 0);
                return;
            }
            m_io.screamSetExternSpuMemTransFunc(at(0x176fc), g<int32_t>(G_sema_dma32));
        }
    }

    // image 0xf7c8 (message 42): SOUND_InitCD(type): 1 CD, 2 DVD (initialise the disc library), 3 (re-sync), 4 / 5 (mode flags), 6 (print the statistics)
    void Driver::initCd(int32_t type)
    {
        constexpr uint32_t G_cd_mode8 = 0x1f1ec, G_cd_flag_a8 = 0x1f28c, G_cd_flag_b8 = 0x1f28d, G_cd_flag_c8 = 0x1f28e;
        if (type != 3)
        {
            int32_t mode;
            if (type == 1) mode = 1;
            else
            {
                mode = 2;
                if (type != 2)
                {
                    if (type == 4) { setg<uint8_t>(G_cd_mode8, 1); setg<uint8_t>(G_cd_flag_b8, 1); return; }
                    if (type == 5) { setg<uint8_t>(G_cd_mode8, 1); setg<uint8_t>(G_cd_flag_b8, 0); return; }
                    if (type == 6) return;                  // UNVERIFIED: SOUND_DisplayStats (image 0x32f0) is not translated
                    m_io.print(at(0x1d52c), 0, 0, 0);
                    m_io.print(at(0x1d548), 0, 0, 0);
                    m_io.print(at(0x1d578), 0, 0, 0);
                    return;
                }
            }
            setg<uint8_t>(G_cd_flag_a8, 0);
            if (g<uint8_t>(G_cd_mode8) == 0) setg<uint8_t>(G_cd_flag_b8, 1);
            setg<uint8_t>(G_cd_flag_c8, 0);
            m_io.cdInit(0);
            m_io.cdSetMode(mode);
        }
        else
        {
            if (g<uint8_t>(G_cd_mode8) == 0) setg<uint8_t>(G_cd_flag_b8, 1);
            setg<uint8_t>(G_cd_flag_a8, 0);
            setg<uint8_t>(G_cd_flag_c8, 0);
            m_io.cdSync(0x10);
        }
        m_io.cdDiskReady(0);
        while (m_io.cdCallback(at(0x4dec)) == 0) {}
    }

    // image 0x16364: sets the pitch register and the cached pitch of a voice
    void Driver::setPitchOfVoice(uint32_t voice, uint16_t pitch)
    {
        m_io.sdSetParam((voiceCore(int32_t(voice)) | voiceInCore(int32_t(voice)) << 1 | 0x200) & 0xffff, pitch);
        wr<uint16_t>(at(0x1effc) + voice * 2, pitch);
    }

    // images 0xe84c (on) and 0xe9ac (off): the reverb send of one managed voice
    void Driver::voiceReverb(uint32_t voice, bool on)
    {
        const uint32_t managed = voice < 0x18 ? ((1u << (voice & 0x1f)) & g<uint32_t>(G_voice_mask32))
                                              : ((1u << ((voice - 0x18) & 0x1f)) & g<uint32_t>(G_voice_mask32 + 4));
        if (managed == 0) return;
        const uint32_t core = voiceCore(int32_t(voice)), bit = voiceInCore(int32_t(voice));
        const uint32_t sendAt = G_reverb_send32 + core * 4, maskAt = G_voice_mask32 + core * 4;
        if (on) setg<uint32_t>(sendAt, g<uint32_t>(sendAt) | 1u << (bit & 0x1f));
        else setg<uint32_t>(sendAt, g<uint32_t>(sendAt) & ~(1u << (bit & 0x1f)));
        for (const uint32_t reg : {0x1900u, 0x1b00u})
        {
            const uint32_t entry = (core & 0xffff) | reg;
            const uint32_t cur = m_io.sdGetSwitch(entry);
            m_io.sdSetSwitch(entry, (cur & ~g<uint32_t>(maskAt)) | (g<uint32_t>(sendAt) & g<uint32_t>(maskAt)));
        }
    }

    // image 0xe6d8: switches the effect of a core off and clears its work area
    void Driver::resetReverb(uint32_t core)
    {
        const uint32_t other = ((core + 1) & 1) * 4;
        uint32_t area = g<uint32_t>(G_reverb_area_a32);
        if (g<uint32_t>(G_reverb_mode32 + other) != 0 && g<uint32_t>(G_reverb_area32 + other) == g<uint32_t>(G_reverb_area_a32)) area = g<uint32_t>(G_reverb_area_b32);
        setg<uint32_t>(G_reverb_area32 + core * 4, area);
        setg<uint32_t>(G_reverb_mode32 + core * 4, 0);
        setg<uint32_t>(G_reverb_size32 + core * 4, g<uint32_t>(G_reverb_sizes32));
        m_io.sdSetAddr((core & 0xffff) | 0x1d00, g<uint32_t>(G_reverb_area32 + core * 4));
        const uint32_t attr = (core & 0xffff) | 2;
        m_io.sdSetCoreAttr(attr, 0);
        wr<uint32_t>(at(G_effect_attr + 4), 0);
        wr<uint32_t>(at(G_effect_attr + 0xc), 0);
        wr<uint32_t>(at(G_effect_attr + 0x10), 0);
        wr<uint16_t>(at(G_effect_attr + 8), 0);
        wr<uint16_t>(at(G_effect_attr + 0xa), 0);
        m_io.sdSetEffectAttr(int32_t(core), at(G_effect_attr));
        m_io.sdClearEffectWorkArea(int32_t(core), 0, 0);
        m_io.sdSetCoreAttr(attr, 1);
        m_io.sdSetParam((core & 0xffff) | 0xb80, 0);
        m_io.sdSetParam((core & 0xffff) | 0xc80, 0);
        setg<uint32_t>(G_reverb_size32 + core * 4, 0);
        m_io.sdSetCoreAttr(attr, 0);
    }

    // image 0x15a04: switches the effect of a core on with the given mode, depth, delay and feedback
    void Driver::setReverb(uint32_t core, uint32_t mode, uint32_t depthL, uint32_t depthR, uint32_t delay, uint32_t feedback)
    {
        const uint32_t other = ((core + 1) & 1) * 4;
        uint32_t area = g<uint32_t>(G_reverb_area_a32);
        if (g<uint32_t>(G_reverb_mode32 + other) != 0 && g<uint32_t>(G_reverb_area32 + other) == g<uint32_t>(G_reverb_area_a32)) area = g<uint32_t>(G_reverb_area_b32);
        setg<uint32_t>(G_reverb_area32 + core * 4, area);
        const uint32_t size = g<uint32_t>(G_reverb_sizes32 + mode * 4);
        setg<uint32_t>(G_reverb_mode32 + core * 4, mode);
        setg<uint32_t>(G_reverb_size32 + core * 4, size);
        m_io.sdSetAddr((core & 0xffff) | 0x1d00, g<uint32_t>(G_reverb_area32 + core * 4));
        const uint32_t attr = (core & 0xffff) | 2;
        m_io.sdSetCoreAttr(attr, 0);
        wr<uint32_t>(at(G_effect_attr + 0xc), delay);
        wr<uint16_t>(at(G_effect_attr + 8), 0);
        wr<uint16_t>(at(G_effect_attr + 0xa), 0);
        wr<uint32_t>(at(G_effect_attr + 0x10), feedback);
        wr<uint32_t>(at(G_effect_attr + 4), mode);
        m_io.sdSetEffectAttr(int32_t(core), at(G_effect_attr));
        m_io.sdClearEffectWorkArea(int32_t(core), 0, int32_t(mode));
        m_io.sdSetCoreAttr(attr, 1);
        m_io.sdSetParam((core & 0xffff) | 0xb80, uint16_t(depthL));
        m_io.sdSetParam((core & 0xffff) | 0xc80, uint16_t(depthR));
    }

    // image 0x19ae8 (message 103): the two work areas the cores may use; cores with an active effect are reset first
    void Driver::setReverbAreas(uint32_t a, uint32_t b)
    {
        for (uint32_t core = 0; core < 2; ++core)
            if (g<uint32_t>(G_reverb_mode32 + core * 4) != 0) resetReverb(core);
        setg<uint32_t>(G_reverb_area_a32, a);
        setg<uint32_t>(G_reverb_area_b32, b);
    }

    // image 0x197a8: cancels the volume slides of the managed voices
    void Driver::clearSlides()
    {
        for (uint32_t v = 0; v < 0x30; ++v)
        {
            const uint32_t managed = v < 0x18 ? ((1u << (v & 0x1f)) & g<uint32_t>(G_voice_mask32)) : ((1u << ((v - 0x18) & 0x1f)) & g<uint32_t>(G_voice_mask32 + 4));
            if (managed != 0)
            {
                wr<uint8_t>(at(0x21d48) + v * 0x18, 0);
                wr<uint8_t>(at(0x21d54) + v * 0x18, 0);
            }
        }
    }

    // image 0x17b4c: zero pitch and volume on every managed voice
    void Driver::silenceVoices()
    {
        uint32_t entry = 0;
        for (uint32_t v = 0; v < 0x18; ++v, entry += 2)
        {
            const uint32_t bit = 1u << (v & 0x1f);
            if (bit & g<uint32_t>(G_voice_mask32))
            {
                m_io.sdSetParam((entry | 0x200) & 0xffff, 0);
                m_io.sdSetParam(entry & 0xffff, 0);
                m_io.sdSetParam((entry | 0x100) & 0xffff, 0);
            }
            if (bit & g<uint32_t>(G_voice_mask32 + 4))
            {
                m_io.sdSetParam((entry | 0x201) & 0xffff, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.sdSetParam((entry | 1) & 0xffff, 0);
                m_io.sdSetParam((entry | 0x101) & 0xffff, 0);
            }
        }
    }

    // image 0x18444: pauses the PCM stream (message 89)
    void Driver::pausePcm()
    {
        setg<uint8_t>(G_pcm_paused8, 1); // UNVERIFIED: not executed by the recorded runs
        m_io.sdSetParam(0xf80, 0);
        m_io.sdSetParam(0x1080, 0);
        const uint32_t position = m_io.sdBlockTrans(0, 2, 0, 0, 0);
        setg<uint32_t>(G_pcm_pos32, position & 0xffffff);
    }

    // image 0x184a4: continues the PCM stream (message 90)
    void Driver::continuePcm()
    {
        const uint32_t l = g<uint32_t>(G_pcm_vol_l32), r = g<uint32_t>(G_pcm_vol_r32); // UNVERIFIED: not executed by the recorded runs
        setg<uint8_t>(G_pcm_paused8, 0);
        if (g<uint8_t>(G_pcm_running8) == 0) setg<uint8_t>(G_pcm_running8, 1);
        if (g<uint8_t>(G_pcm_running8) != 0)
        {
            m_io.sdSetParam(0xf80, uint16_t(l)); // UNVERIFIED: not executed by the recorded runs
            m_io.sdSetParam(0x1080, uint16_t(r));
        }
        setg<uint32_t>(G_pcm_vol_r32, r); // UNVERIFIED: not executed by the recorded runs
        setg<uint32_t>(G_pcm_vol_l32, l);
        m_io.sdBlockTrans(0, 0x13, g<uint32_t>(G_pcm_buffer32), g<uint32_t>(G_pcm_size32), g<uint32_t>(G_pcm_pos32));
    }

    // image 0x181e8: starts the PCM stream
    void Driver::startPcm()
    {
        if (g<uint32_t>(G_pcm_buffer32) == 0) // UNVERIFIED: not executed by the recorded runs
        {
            m_io.print(at(0x1e3e4), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1e400), 0, 0, 0);
            m_io.print(at(0x1e41c), 0, 0, 0);
            return;
        }
        m_io.sdSetCoreAttr(10, g<uint8_t>(G_pcm_mode8) == 2 ? 1 : 0); // UNVERIFIED: not executed by the recorded runs
        const uint32_t l = g<uint32_t>(G_pcm_vol_l32), r = g<uint32_t>(G_pcm_vol_r32);
        setg<uint8_t>(G_pcm_paused8, 0);
        setg<uint8_t>(G_pcm_running8, 1);
        m_io.sdSetParam(0xf80, uint16_t(l));
        m_io.sdSetParam(0x1080, uint16_t(r));
        setg<uint32_t>(G_pcm_vol_r32, r);
        setg<uint32_t>(G_pcm_vol_l32, l);
        m_io.sdBlockTrans(0, 0x10, g<uint32_t>(G_pcm_buffer32), g<uint32_t>(G_pcm_size32), 0);
    }

    // image 0xad38 (message 10): pauses every managed voice (pitch to 0, remembering the pitch) and the PCM stream
    void Driver::pauseAll()
    {
        clearSlides();
        const int32_t count = g<int32_t>(G_channel_count32);
        for (int32_t i = 0; i < count; ++i)
        {
            const uint32_t c = chan(uint32_t(i));
            if (rd<uint8_t>(CH(uint32_t(i), 0x2319c)) != 1) continue;
            uint8_t type = rd<uint8_t>(CH(uint32_t(i), 0x2319e)); // UNVERIFIED: not executed by the recorded runs
            if (type == 1)
            {
                if (g<uint8_t>(0x1f1c4) == 0) pausePcm(); // UNVERIFIED: not executed by the recorded runs
                type = rd<uint8_t>(CH(uint32_t(i), 0x2319e));
            }
            if (type != 0) continue; // UNVERIFIED: not executed by the recorded runs
            const uint32_t voice = channelVoice(uint32_t(i));
            const uint32_t extras = rd<uint16_t>(c + offsetof(Channel, extra_count));
            if (g<uint32_t>(G_cd_pause32) == 0)
            {
                for (uint32_t j = 0; j < extras; ++j) wr<uint8_t>(at(0x22230) + rd<uint16_t>(c + offsetof(Channel, extra_voice) + j * 2), 1); // UNVERIFIED: not executed by the recorded runs
                wr<uint16_t>(c + offsetof(Channel, pitch), 0);
                wr<uint8_t>(at(0x22230) + voice, 1);
            }
            else if (rd<uint8_t>(at(0x22230) + voice) != 2) // UNVERIFIED: not executed by the recorded runs
            {
                for (uint32_t j = 0; j < extras; ++j) wr<uint8_t>(at(0x22230) + rd<uint16_t>(c + offsetof(Channel, extra_voice) + j * 2), 2); // UNVERIFIED: not executed by the recorded runs
                wr<uint16_t>(c + offsetof(Channel, pitch), 0);
                wr<uint8_t>(at(0x22230) + voice, 2);
            }
        }
        if (g<uint8_t>(0x1f1c4) == 0 && g<uint8_t>(G_pcm_running8) == 1) pausePcm();
        for (uint32_t v = 0; v < 0x30; ++v)
        {
            const uint32_t managed = v < 0x18 ? ((1u << (v & 0x1f)) & g<uint32_t>(G_voice_mask32)) : ((1u << ((v - 0x18) & 0x1f)) & g<uint32_t>(G_voice_mask32 + 4));
            if (managed != 0)
            {
                if (rd<uint8_t>(at(0x22230) + v) == 0)
                    wr<uint16_t>(at(0x1effc) + v * 2, m_io.sdGetParam((voiceCore(int32_t(v)) | voiceInCore(int32_t(v)) << 1 | 0x200) & 0xffff));
                wr<uint16_t>(at(0x1f05c) + v * 2, 0);
            }
        }
        silenceVoices();
    }

    // image 0xb3d8 (message 11): undoes pauseAll
    void Driver::resumeAll()
    {
        uint32_t entries = 0;                                // the batch kept at 0x22b50: { u16 1, u16 register, u32 value } per voice
        const uint32_t batch = at(0x22b50);
        const int32_t count = g<int32_t>(G_channel_count32);
        for (int32_t v = 0; v < 0x30; ++v)
        {
            const uint32_t managed = v < 0x18 ? ((1u << (v & 0x1f)) & g<uint32_t>(G_voice_mask32)) : ((1u << ((v - 0x18) & 0x1f)) & g<uint32_t>(G_voice_mask32 + 4));
            if (managed == 0 || rd<uint8_t>(at(0x22230) + uint32_t(v)) != 0) continue;
            if (v < count && rd<uint8_t>(CH(uint32_t(v), 0x2319c)) == 1)
            {
                const uint32_t vc = channelVoice(uint32_t(v)); // UNVERIFIED: not executed by the recorded runs
                if (rd<uint16_t>(at(0x1f05c) + vc * 2) != 0) continue;
            }
            m_io.sdSetParam((voiceCore(v) | voiceInCore(v) << 1 | 0x200) & 0xffff, rd<uint16_t>(at(0x1effc) + uint32_t(v) * 2));
        }
        for (int32_t i = 0; i < count; ++i)                  // re-sync the voices of multi-track groups
        {
            if (rd<uint8_t>(CH(uint32_t(i), 0x2327b)) != 1 || rd<uint8_t>(CH(uint32_t(i), 0x2319c)) != 1) continue;
            const uint32_t voice = channelVoice(uint32_t(i)); // UNVERIFIED: not executed by the recorded runs
            const uint32_t nax = m_io.sdGetAddr((voiceCore(int32_t(voice)) | voiceInCore(int32_t(voice)) << 1 | 0x2240) & 0xffff);
            const int32_t delta = int32_t(nax & 0xfffffff0u) - rd<int32_t>(CH(uint32_t(i), 0x23154));
            const uint32_t extras = rd<uint16_t>(CH(uint32_t(i), 0x232da));
            for (uint32_t j = 0; j < extras; ++j)
            {
                const uint32_t ev = rd<uint16_t>(CH(uint32_t(i), 0x232c8) + j * 2); // UNVERIFIED: not executed by the recorded runs
                m_io.sdSetAddr((voiceCore(int32_t(ev)) | voiceInCore(int32_t(ev)) << 1 | 0x2240) & 0xffff, nax & 0xfffffff0u);
            }
            for (int32_t k = 0; k < count; ++k) // UNVERIFIED: not executed by the recorded runs
            {
                if (rd<int32_t>(CH(uint32_t(k), 0x23280)) != rd<int32_t>(CH(uint32_t(i), 0x23280)) || rd<uint8_t>(CH(uint32_t(k), 0x2319c)) != 1 || k == i) continue; // UNVERIFIED: not executed by the recorded runs
                const uint32_t kv = channelVoice(uint32_t(k));
                const uint32_t target = uint32_t(rd<int32_t>(CH(uint32_t(k), 0x23154)) + delta);
                m_io.sdSetAddr((voiceCore(int32_t(kv)) | voiceInCore(int32_t(kv)) << 1 | 0x2240) & 0xffff, target);
                for (uint32_t j = 0; j < rd<uint16_t>(CH(uint32_t(i), 0x232da)); ++j)
                {
                    const uint32_t ev = rd<uint16_t>(CH(uint32_t(i), 0x232c8) + j * 2); // UNVERIFIED: not executed by the recorded runs
                    m_io.sdSetAddr((voiceCore(int32_t(ev)) | voiceInCore(int32_t(ev)) << 1 | 0x2240) & 0xffff, target);
                }
            }
        }
        uint32_t slot = 0;
        for (int32_t i = 0; i < count; ++i)
        {
            const uint32_t c = chan(uint32_t(i));
            if (rd<uint8_t>(CH(uint32_t(i), 0x2319c)) != 1) continue;
            const uint8_t type = rd<uint8_t>(CH(uint32_t(i), 0x2319e)); // UNVERIFIED: not executed by the recorded runs
            if (type == 1)
            {
                if (g<uint8_t>(G_pcm_pause_req8) == 0) // UNVERIFIED: not executed by the recorded runs
                {
                    if (g<uint8_t>(G_pcm_running8) == 0) // UNVERIFIED: not executed by the recorded runs
                    {
                        if (g<uint8_t>(G_pcm_paused8) != 0) startPcm(); // UNVERIFIED: not executed by the recorded runs
                        else setg<uint8_t>(G_pcm_paused8, 0);
                    }
                    else continuePcm(); // UNVERIFIED: not executed by the recorded runs
                }
                else setg<uint8_t>(G_pcm_paused8, 0); // UNVERIFIED: not executed by the recorded runs
            }
            else if (type == 0) // UNVERIFIED: not executed by the recorded runs
            {
                const uint32_t vc = channelVoice(uint32_t(i)); // UNVERIFIED: not executed by the recorded runs
                if (g<uint32_t>(G_cd_pause32) == 1) { wr<uint16_t>(at(0x1f05c) + vc * 2, 1); continue; }
                if (rd<uint8_t>(at(0x22230) + vc) == 0) continue;
                setg<uint32_t>(0x1f298, voiceCore(int32_t(vc)));
                const uint32_t inCore = voiceInCore(int32_t(vc));
                setg<uint16_t>(0x1f294, rd<uint16_t>(at(0x1effc) + vc * 2));
                wr<uint16_t>(batch + slot * 8, 1);
                setg<uint32_t>(0x1f248, inCore << 1);
                setg<uint32_t>(0x1f2d8, g<uint32_t>(0x1f298) | g<uint32_t>(0x1f248) | 0x200);
                wr<uint16_t>(batch + slot * 8 + 2, uint16_t(g<uint32_t>(0x1f2d8)));
                wr<uint32_t>(batch + slot * 8 + 4, g<uint16_t>(0x1f294));
                ++slot; ++entries;
                const uint32_t extras = rd<uint16_t>(c + offsetof(Channel, extra_count));
                for (uint32_t j = 0; j < extras; ++j)
                {
                    const uint32_t ev = rd<uint16_t>(c + offsetof(Channel, extra_voice) + j * 2); // UNVERIFIED: not executed by the recorded runs
                    ++entries;
                    setg<uint32_t>(0x1f298, voiceCore(int32_t(ev)));
                    const uint32_t evIn = voiceInCore(int32_t(ev));
                    setg<uint16_t>(0x1f294, rd<uint16_t>(at(0x1effc) + vc * 2));
                    setg<uint32_t>(0x1f248, evIn << 1);
                    wr<uint16_t>(batch + slot * 8, 1);
                    setg<uint32_t>(0x1f2d8, g<uint32_t>(0x1f298) | g<uint32_t>(0x1f248) | 0x200);
                    wr<uint16_t>(batch + slot * 8 + 2, uint16_t(g<uint32_t>(0x1f2d8)));
                    wr<uint32_t>(batch + slot * 8 + 4, g<uint16_t>(0x1f294));
                    ++slot;
                    wr<uint8_t>(at(0x22230) + ev, 0);
                }
                wr<uint16_t>(c + offsetof(Channel, pitch), rd<uint16_t>(at(0x1effc) + vc * 2)); // UNVERIFIED: not executed by the recorded runs
                wr<uint8_t>(at(0x22230) + vc, 0);
            }
        }
        if (entries != 0) m_io.sdProcBatch(batch, 0, entries);
        uint32_t entry = 0, cursor = 0x30;                   // the module walks one byte offset (0x30 + 2 v) over two cache arrays
        for (uint32_t v = 0; v < 0x18; ++v, entry += 2, cursor += 2)
        {
            const uint32_t bit = 1u << (v & 0x1f);
            if (g<uint32_t>(G_voice_mask32) & bit)
            {
                m_io.sdSetParam(entry & 0xffff, rd<uint16_t>(at(0x1ee4c) + cursor));
                m_io.sdSetParam((entry | 0x100) & 0xffff, rd<uint16_t>(at(0x1eeac) + cursor));
            }
            if (g<uint32_t>(G_voice_mask32 + 4) & bit)
            {
                m_io.sdSetParam((entry | 1) & 0xffff, rd<uint16_t>(at(0x1ee7c) + cursor)); // UNVERIFIED: not executed by the recorded runs
                m_io.sdSetParam((entry | 0x101) & 0xffff, rd<uint16_t>(at(0x1eedc) + cursor));
            }
        }
        if (g<uint8_t>(0x1f1c4) == 1 && g<uint8_t>(G_pcm_running8) == 1) continuePcm();
    }
}

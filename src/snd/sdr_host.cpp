#include "ga2/snd/sdr_host.h"

#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

namespace ga2::snd
{
    namespace
    {
        // the request buffer as the module reads it: words at +4, +8, +0xc, +0x10, +0x14 (halfwords and words at the same offsets)
        struct Args
        {
            std::span<const uint8_t> b;
            uint32_t w(size_t at) const
            {
                uint32_t v = 0;
                if (at + 4 <= b.size()) std::memcpy(&v, b.data() + at, 4);
                return v;
            }
            uint16_t u16(size_t at) const { return uint16_t(w(at) & 0xffffu); }
            int16_t s16(size_t at) const { return int16_t(w(at) & 0xffffu); }
        };
    }

    SdrServer::SdrServer(LibSd &libsd, ReadIop readIop) : m_libsd(libsd), m_readIop(std::move(readIop)) {}

    void SdrServer::handle(uint32_t function, std::span<const uint8_t> send, uint8_t (&reply)[16])
    {
        const Args a{send};
        switch (function & 0xfff0u)
        {
        case 0x8000: m_result = uint32_t(m_libsd.Init(int(a.w(4)))); break;                                   // sceSdInit(flag)
        case 0x8010: m_libsd.SetParam(a.u16(4), a.u16(8)); break;                                              // SetParam(entry, value): no result
        case 0x8020: m_result = m_libsd.GetParam(a.u16(4)); break;                                             // GetParam(entry) & 0xffff
        case 0x8030: m_libsd.SetSwitch(a.u16(4), a.w(8)); break;                                               // SetSwitch(entry, value): no result
        case 0x8040: m_result = m_libsd.GetSwitch(a.u16(4)); break;
        case 0x8050: m_libsd.SetAddr(a.u16(4), a.w(8)); break;                                                 // SetAddr(entry, value): no result
        case 0x8060: m_result = m_libsd.GetAddr(a.u16(4)); break;
        case 0x8070: (void)m_libsd.SetCoreAttr(a.u16(4), a.u16(8)); break;                                     // SetCoreAttr(entry, value): no result
        case 0x8090: m_result = LibSd::Note2Pitch(a.u16(4), a.u16(8), a.u16(12), a.s16(16)); break;            // Note2Pitch(center note, center fine, note, fine) & 0xffff
        case 0x80d0:                                                                                           // VoiceTrans(channel, mode, iop address, sound RAM address, size)
        {
            const uint32_t size = a.w(0x14);
            const uint32_t rounded = (size + 63u) & ~63u;           // the DMA moves whole 64-byte blocks: what follows the buffer is transferred too
            m_stage.assign(rounded, 0);
            if ((a.u16(8) & 3u) == 0 && !m_readIop(a.w(12), m_stage.data(), rounded)) throw Unsupported("SDR VoiceTrans: the IOP buffer is unreadable");
            m_result = uint32_t(m_libsd.VoiceTrans(a.s16(4), a.u16(8), m_stage.data(), a.w(0x10), size));
            break;
        }
        case 0x80e0:                                                                                           // BlockTrans(channel, mode, iop address, size, start)
        {
            const uint32_t size = a.w(0x10);
            m_stage.assign((size + 63u) & ~63u, 0);
            if ((a.u16(8) & 3u) != 2 && size != 0) (void)m_readIop(a.w(12), m_stage.data(), size);
            // the loop mode refills the blocks from live IOP memory (the EE writes the next half while the first one plays)
            m_libsd.SetAdmaFetch([this](uint32_t iop, void *dst, uint32_t bytes) { return m_readIop(iop, dst, bytes); });
            m_result = uint32_t(m_libsd.BlockTrans(a.s16(4), a.u16(8), m_stage.data(), a.w(12), size, a.w(0x14)));
            break;
        }
        case 0x80f0: m_result = uint32_t(m_libsd.VoiceTransStatus(a.s16(4), a.s16(8))); break;
        case 0x8100: m_result = m_libsd.BlockTransStatus(a.s16(4), a.s16(8)); break;
        default:
        {
            char b[96];
            std::snprintf(b, sizeof b, "the SDR driver's command 0x%x is not translated", function);
            throw Unsupported(b);
        }
        }
        std::memset(reply, 0, sizeof reply);
        std::memcpy(reply, &m_result, 4);
    }
}

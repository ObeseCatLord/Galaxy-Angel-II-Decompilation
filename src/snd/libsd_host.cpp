// libsd as host code, see ga2/snd/libsd_host.h. Addresses in comments are .text offsets of LIBSD.IRX (all five discs'
// copies are identical).
#include "ga2/snd/libsd_host.h"

#include <array>
#include <algorithm>
#include <cstring>

namespace ga2::snd
{
    namespace
    {
        // The register table at LIBSD .data+0x4ca0 (entry >> 8 selects the register; offsets inside the SPU2 window) [code 0x39a0].
        constexpr std::array<uint16_t, 0x29> kRegTable = {
            0x000, 0x002, 0x004, 0x006, 0x008, 0x00a, 0x00c, 0x00e, 0x198, 0x760, 0x762, 0x764, 0x766, 0x768,
            0x76a, 0x76c, 0x76e, 0x770, 0x772, 0x180, 0x184, 0x1a0, 0x1a4, 0x340, 0x188, 0x18c, 0x190, 0x194,
            0x2e0, 0x33c, 0x1a8, 0x19c, 0x1c0, 0x1c4, 0x1c8, 0x19a, 0x1a8, 0x1ac, 0x1ae, 0x1b0, 0x344};

        // Pitch tables of sceSdNote2Pitch [code 0x3bd0]: 12 semitone factors followed by 128 fine steps (the code indexes
        // the first table with 12 on a rounding edge, which reads the first entry of the second).
        constexpr std::array<uint16_t, 12 + 128> kPitch = {
            0x8000, 0x879c, 0x8fac, 0x9837, 0xa145, 0xaadc, 0xb504, 0xbfc8, 0xcb2f, 0xd744, 0xe411, 0xf1a1,
            0x8000, 0x800e, 0x801d, 0x802c, 0x803b, 0x804a, 0x8058, 0x8067, 0x8076, 0x8085, 0x8094, 0x80a3, 0x80b1, 0x80c0,
            0x80cf, 0x80de, 0x80ed, 0x80fc, 0x810b, 0x811a, 0x8129, 0x8138, 0x8146, 0x8155, 0x8164, 0x8173, 0x8182, 0x8191,
            0x81a0, 0x81af, 0x81be, 0x81cd, 0x81dc, 0x81eb, 0x81fa, 0x8209, 0x8218, 0x8227, 0x8236, 0x8245, 0x8254, 0x8263,
            0x8272, 0x8282, 0x8291, 0x82a0, 0x82af, 0x82be, 0x82cd, 0x82dc, 0x82eb, 0x82fa, 0x830a, 0x8319, 0x8328, 0x8337,
            0x8346, 0x8355, 0x8364, 0x8374, 0x8383, 0x8392, 0x83a1, 0x83b0, 0x83c0, 0x83cf, 0x83de, 0x83ed, 0x83fd, 0x840c,
            0x841b, 0x842a, 0x843a, 0x8449, 0x8458, 0x8468, 0x8477, 0x8486, 0x8495, 0x84a5, 0x84b4, 0x84c3, 0x84d3, 0x84e2,
            0x84f1, 0x8501, 0x8510, 0x8520, 0x852f, 0x853e, 0x854e, 0x855d, 0x856d, 0x857c, 0x858b, 0x859b, 0x85aa, 0x85ba,
            0x85c9, 0x85d9, 0x85e8, 0x85f8, 0x8607, 0x8617, 0x8626, 0x8636, 0x8645, 0x8655, 0x8664, 0x8674, 0x8683, 0x8693,
            0x86a2, 0x86b2, 0x86c1, 0x86d1, 0x86e0, 0x86f0, 0x8700, 0x870f, 0x871f, 0x872e, 0x873e, 0x874e, 0x875d, 0x876d,
            0x877d, 0x878c};

        // Bit of C_ATTR (0x19a) that SetCoreAttr(entry & 0xe) changes, table at .data+0x55e2 [code 0x3f50]. Entries 8 and
        // 10 (noise clock, SPDIF) have their own code.
        constexpr std::array<uint16_t, 8> kCoreAttrBit = {0, 7, 6, 14, 8, 0, 0, 0};
        static_assert(kCoreAttrBit.size() == 8);

        // The effect presets of sceSdSetEffectAttr (LIBSD .data+0x60: 10 modes of 17 words: a register mask, 0 = all, then the 32 halfwords of reverb parameters) [code 0xc2c] and the work-area size of each mode in 8-byte units (.data+0x38).
        constexpr std::array<uint32_t, 10> kEffectSize = {0x2, 0x4d8, 0x3e8, 0x908, 0xdfc, 0x15bc, 0x1ed8, 0x3008, 0x3008, 0x780};
        constexpr uint32_t kEffectPreset[10][17] = {
            {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x10001, 0x0, 0x0, 0x0, 0x10001, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
            {0x0, 0x5b007d, 0x54b86d80, 0xbed0, 0xba800000, 0x53005800, 0x33304d6, 0x22703f0, 0x1ef0374, 0x1b70336, 0x1b60335, 0x1b50334, 0x1b50334, 0x1b50334, 0x13601b4, 0x5c00b8, 0x80008000},
            {0x0, 0x250033, 0x4fa870f0, 0x4410bce0, 0x9c00c0f0, 0x4ec05280, 0x31b03e4, 0x2af03a4, 0x2660372, 0x25d031c, 0x18e025c, 0x135022f, 0xb701d2, 0xb5018f, 0x8000b4, 0x26004c, 0x80008000},
            {0x0, 0x7f00b1, 0x4fa870f0, 0x4510bce0, 0xb4c0bef0, 0x4ec05280, 0x76b0904, 0x65f0824, 0x61607a2, 0x5ed076c, 0x42e05ec, 0x305050f, 0x2b70462, 0x265042f, 0x1b20264, 0x800100, 0x80008000},
            {0x0, 0xa900e3, 0x4fa86f60, 0x4510bce0, 0xa680bef0, 0x52c05680, 0xb580dfb, 0xa3c0d09, 0x9730bd9, 0x8da0b59, 0x5e908d9, 0x4b007ec, 0x3d206ef, 0x31d05ea, 0x238031c, 0xaa0154, 0x80008000},
            {0x0, 0x13901a5, 0x50006000, 0xb8004c00, 0xc000bc00, 0x5c006000, 0x11bb15ba, 0x10bd14c2, 0xdc111bc, 0xdc311c0, 0x9c10dc0, 0x7c10bc4, 0x6cd0a00, 0x5c109c2, 0x41a05c0, 0x13a0274, 0x80008000},
            {0x0, 0x231033d, 0x50007e00, 0xb000b400, 0xb0004c00, 0x54006000, 0x1a311ed6, 0x183b1d14, 0x16b21bc2, 0x15ef1a32, 0x105515ee, 0xf2d1334, 0xc5d11f6, 0xae11056, 0x7a20ae0, 0x2320464, 0x80008000},
            {0x0, 0x30003, 0x7fff7fff, 0x0, 0x81000000, 0x0, 0xffd1ffd, 0x91009, 0x0, 0x91009, 0x1fff1fff, 0x1ffe1ffe, 0x1ffe1ffe, 0x1ffe1ffe, 0x10041008, 0x40008, 0x80008000},
            {0x0, 0x30003, 0x7fff7fff, 0x0, 0x0, 0x0, 0xffd1ffd, 0x91009, 0x0, 0x91009, 0x1fff1fff, 0x1ffe1ffe, 0x1ffe1ffe, 0x1ffe1ffe, 0x10041008, 0x40008, 0x80008000},
            {0x0, 0x130017, 0x4fa870f0, 0x4510bce0, 0x8500bef0, 0x54c05f80, 0x2af0371, 0x1df02e5, 0x1d702b0, 0x26a0358, 0x11e01d6, 0xb1012d, 0x59011f, 0xe301a0, 0x400058, 0x140028, 0x80008000},
        };

        constexpr uint32_t kCAttr = 0x19a;  // C_ATTR, core 1 at +0x400
        constexpr uint32_t kStat = 0x344;   // core status; 0x80 = DMA ready, 0x400 = DMA busy
    }

    LibSd::LibSd(SpuBus &bus) : m_bus(bus) {}

    uint32_t LibSd::paramAddress(uint32_t entry) const
    {
        const uint32_t index = (entry >> 8) & 0xff;
        if (index >= kRegTable.size()) throw Unsupported("libsd: entry beyond the register table");
        const uint32_t stride = (entry & 0x80) ? 0x28u : 0x400u;
        return kRegTable[index] + (entry & 1) * stride + ((entry & 0x3e) << 3);
    }


    // 4 [code 0x48e4]: the sequence of register writes of sceSdInit(flag). The real function also sets up the IOP DMA
    // channels and the interrupt handlers and sleeps in delay loops between the writes; none of that touches the SPU2.
    // `flag & 0xf` == 0 is the full initialisation SCREAM asks for [log: 622 register writes].
    int LibSd::Init(int flag)
    {
        const bool full = (flag & 0xf) == 0;
        // 0x15e8: SPDIF media and mode
        put(0x7c6, 0x900);
        put(0x7c8, 0x200);
        put(0x7ca, 0x8);
        if (full)
        {
            // 0x206c: reset both cores
            put(0x7c0, 0);
            put(0x7c0, 0x8000);
            for (const uint32_t reg : {0x760u, 0x762u, 0x788u, 0x78au, 0x1b0u, 0x5b0u, 0x19au, 0x59au})
                put(reg, 0);
            put(0x19a, 0x8000);
            put(0x59a, 0x8000);
            for (const uint32_t reg : {0x760u, 0x762u, 0x788u, 0x78au})
                put(reg, 0);
            // wait for both cores' status registers to clear (bounded poll; the real code gives up after 3840 turns)
            for (const uint32_t reg : {0x344u, 0x744u})
                for (int turn = 0; turn < 3841 && (m_bus.read16(reg) & 0x7ff); ++turn) {}
            put(0x1a4, 0xffff);
            put(0x1a6, 0x00ff);
            put(0x5a4, 0xffff);
            put(0x5a6, 0x00ff);
            for (const uint32_t reg : {0x180u, 0x182u, 0x580u, 0x582u, 0x184u, 0x186u, 0x584u, 0x586u})
                put(reg, 0);
        }
        // 0x4644: library state; for the full initialisation the two cores' 0x2e0 pair
        if (full)
        {
            put(0x2e0, 0x000e);
            put(0x2e2, 0xfff8);
            put(0x6e0, 0x000f);
            put(0x6e2, 0xfff8);
        }
        // 0x4344: effect work area and voice registers
        uint16_t attr = m_bus.read16(kCAttr);
        put(kCAttr, uint16_t(attr & 0xffcf));
        put(0x1a8, 0);
        put(0x1aa, 0x2800);
        {
            constexpr uint16_t kPreset[8] = {0x700, 0, 0, 0, 0, 0, 0, 0};  // .data+0x5668
            for (const uint16_t word : kPreset)
                put(0x1ac, word);
        }
        attr = m_bus.read16(kCAttr);
        put(kCAttr, uint16_t((attr & 0xffcf) | 0x10));
        for (int turn = 0; turn < 0x1000000 && (m_bus.read16(kStat) & 0x400); ++turn) {}
        attr = m_bus.read16(kCAttr);
        put(kCAttr, uint16_t(attr & 0xffcf));
        for (uint32_t voice = 0; voice < 24; ++voice)
        {
            // core 1's registers are written first and read back into core 0's
            const uint32_t reg1 = 0x400 + voice * 0x10, reg0 = voice * 0x10;
            const uint16_t init[5] = {0, 0, 0x3fff, 0, 0};  // VOLL VOLR PITCH ADSR1 ADSR2
            for (uint32_t i = 0; i < 5; ++i)
            {
                put(reg1 + 2 * i, init[i]);
                put(reg0 + 2 * i, m_bus.read16(reg1 + 2 * i));
            }
            const uint32_t ssa1 = 0x5c0 + voice * 12, ssa0 = 0x1c0 + voice * 12;
            put(ssa1, 0);
            put(ssa0, m_bus.read16(ssa1));
            put(ssa1 + 2, 0x2800);
            put(ssa0 + 2, m_bus.read16(ssa1 + 2));
        }
        for (const uint32_t pair : {0x1a0u, 0x1a4u})
        {
            // the reference: key on at IOP cycle 14,679 to 14,687, key off at 20,521 to 20,529 (the zettai harness run): the device needs the voices to start before they are released
            if (pair == 0x1a4u) m_bus.elapse(5834);
            put(0x400 + pair, 0xffff);
            put(pair, m_bus.read16(0x400 + pair));
            put(0x400 + pair + 2, 0x00ff);
            put(pair + 2, m_bus.read16(0x400 + pair + 2));
        }
        put(0x342, 0);
        put(0x340, m_bus.read16(0x342));
        put(0x742, 0);
        put(0x740, m_bus.read16(0x742));
        // 0x1638: output attributes, voice switches, mixer
        put(0x7c0, 0xc032);
        put(kCAttr, full ? 0xc000 : 0xc080);
        put(kCAttr + 0x400, full ? 0xc001 : 0xc081);
        for (const uint32_t reg : {0x188u, 0x18au, 0x190u, 0x192u, 0x18cu, 0x18eu, 0x194u, 0x196u, 0x588u, 0x58au, 0x590u,
                                  0x592u, 0x58cu, 0x58eu, 0x594u, 0x596u})
            put(reg, (reg & 2) ? 0x00ff : 0xffff);
        put(0x198, 0x0ff0);
        put(0x598, 0x0ffc);
        if (full)
            for (const uint32_t reg : {0x760u, 0x762u, 0x788u, 0x78au, 0x764u, 0x766u, 0x78cu, 0x78eu})
                put(reg, 0);
        if (full)
        {
            put(0x33c, 0x000e);
            put(0x73c, 0x000f);
        }
        put(0x768, 0);
        put(0x76a, 0);
        put(0x790, 0x7fff);
        put(0x792, 0x7fff);
        put(0x76c, 0);
        put(0x76e, 0);
        put(0x794, 0);
        put(0x796, 0);
        return 0;
    }

    // 5 [code 0x39a0]
    void LibSd::SetParam(uint32_t entry, uint16_t value) { put(paramAddress(entry), value); }
    // 6 [code 0x39fc]
    uint16_t LibSd::GetParam(uint32_t entry) { return m_bus.read16(paramAddress(entry)); }

    // 7 [code 0x3a5c]: the low halfword, then the high byte
    void LibSd::SetSwitch(uint32_t entry, uint32_t value)
    {
        const uint32_t index = (entry >> 8) & 0xff;
        if (index >= kRegTable.size()) throw Unsupported("libsd: entry beyond the register table");
        const uint32_t reg = kRegTable[index] + (entry & 1) * 0x400u;
        put(reg, uint16_t(value));
        put(reg + 2, uint16_t((value >> 16) & 0xff));
    }
    // 8 [code 0x3a94]
    uint32_t LibSd::GetSwitch(uint32_t entry)
    {
        const uint32_t index = (entry >> 8) & 0xff;
        if (index >= kRegTable.size()) throw Unsupported("libsd: entry beyond the register table");
        const uint32_t reg = kRegTable[index] + (entry & 1) * 0x400u;
        const uint32_t low = m_bus.read16(reg);
        const uint32_t high = m_bus.read16(reg + 2);
        return low | (high << 16);
    }

    // 9 [code 0x3acc]: byte address -> halfword address in two registers (the second is not written for entry class 0x1d00)
    void LibSd::SetAddr(uint32_t entry, uint32_t value)
    {
        const uint32_t index = (entry >> 8) & 0xff;
        if (index >= kRegTable.size()) throw Unsupported("libsd: entry beyond the register table");
        const uint32_t reg = kRegTable[index] + (entry & 1) * 0x400u + (entry & 0x3e) * 6u;
        put(reg, uint16_t(value >> 17));
        if ((entry & 0xff00) != 0x1d00)
            put(reg + 2, uint16_t((value >> 1) & 0xfff8));
    }
    // 10 [code 0x3b30]
    uint32_t LibSd::GetAddr(uint32_t entry)
    {
        const uint32_t index = (entry >> 8) & 0xff;
        if (index >= kRegTable.size()) throw Unsupported("libsd: entry beyond the register table");
        const uint32_t reg = kRegTable[index] + (entry & 1) * 0x400u + (entry & 0x3e) * 6u;
        const uint32_t klass = entry & 0xff00;
        uint32_t high = uint32_t(m_bus.read16(reg)) << 17;
        uint32_t low = 0x1ffff;
        if (klass != 0x1d00)
        {
            low = uint32_t(m_bus.read16(reg + 2)) << 1;
            if (klass == 0x2100 || klass == 0x2200)
            {
                // The loop and next-address registers change while a voice plays: read a second time and keep the
                // second reading when the high halves differ, or when both halves agree.
                const uint32_t high2 = uint32_t(m_bus.read16(reg)) << 17;
                const uint32_t low2 = uint32_t(m_bus.read16(reg + 2)) << 1;
                if (high != high2 || low == low2)
                {
                    high = high2;
                    low = low2;
                }
            }
        }
        return high | low;
    }

    // 11 [code 0x3fec]
    int32_t LibSd::SetCoreAttr(uint32_t entry, uint16_t value)
    {
        const uint32_t core = entry & 1;
        if ((entry & 0xfffe) == 10)
        {
            // SPDIF mode (code 0x3e20): registers 0x7c0 (S_SPDIF_OUT), 0x7c6 (S_SPDIF_MODE), 0x7c8 (S_SPDIF_MEDIA)
            uint16_t out = m_bus.read16(0x7c0) & 0xfe57u;
            uint16_t mode = m_bus.read16(0x7c6) & 0xfff9u;
            switch (value & 0xf)
            {
            case 0: out |= 0x20; break;
            case 1: out |= 0x100; mode |= 2; break;
            case 2: break;
            case 3: out |= 0x100; break;
            default: return -100;
            }
            if (value & 0x80) mode |= 0x8000; else mode &= 0x7fff;
            switch (value & 0xf00)
            {
            case 0x800: put(0x7c8, 0x200); mode = uint16_t((mode & 0xc0ff) | 0x1900); break;
            case 0x400: put(0x7c8, 0); mode = uint16_t((mode & 0xc0ff) | 0x0100); break;
            default: put(0x7c8, 0x200); mode = uint16_t((mode & 0xc0ff) | 0x0900); break;
            }
            put(0x7c0, out);
            put(0x7c6, mode);
            return 0;
        }
        const uint32_t attr = 0x2300u | core;  // C_ATTR as a SetParam entry
        if ((entry & 0xfffe) == 8)
        {
            // noise clock: bits 8-13 of C_ATTR (code 0x4034)
            uint16_t v = GetParam(attr);
            v = uint16_t((v & 0xc0ffu) | ((value & 0x3fu) << 8));
            SetParam(attr, v);
            return 0;
        }
        // one flag bit of C_ATTR (code 0x3f50)
        const uint32_t bit = kCoreAttrBit[(entry & 0xe) >> 1];
        uint16_t v = GetParam(attr);
        v = uint16_t((v & ~(1u << bit)) | (uint32_t(value & 1u) << bit));
        SetParam(attr, v);
        return 0;
    }

    // 13 [code 0x3bd0]: a transcription of the MIPS (the comments name the registers' roles)
    uint16_t LibSd::Note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine)
    {
        int32_t rem = int32_t(fine) + int32_t(centerFine);             // a3: fine + centre fine
        const int32_t q = (rem >= 0 ? rem : rem + 127) >> 7;           // v1/a2: whole semitones in it, toward zero
        const int32_t s = int16_t(uint16_t(int32_t(note) + q - int32_t(centerNote)));  // a1: semitone distance
        const int32_t hi = int32_t((int64_t(s) * int64_t(0x2aaaaaab)) >> 32);
        rem -= q << 7;                                                  // the remainder, in 1/128 semitone
        const int32_t octave = (hi >> 1) - (s < 0 ? -1 : 0);            // s / 12 toward zero
        int32_t shift = octave - 2;                                     // t0
        const int32_t m = s - octave * 12;                              // semitone inside the octave (signed)
        int32_t index = m;
        if (m < 0 || (m == 0 && rem < 0))
        {
            index = m + 12;
            shift = octave - 3;
        }
        if (rem < 0)
        {
            index = (index - 1) + q;
            rem += (q + 1) << 7;
        }
        const int32_t i1 = int16_t(uint16_t(index));
        if (i1 < 0 || i1 >= 12 + 128 || rem < 0 || rem >= 128) throw Unsupported("libsd Note2Pitch: table index out of range");
        int32_t result = int32_t(uint32_t(kPitch[size_t(i1)]) * uint32_t(kPitch[12 + size_t(rem)])) >> 16;
        const int32_t sh = int16_t(uint16_t(shift));
        if (sh < 0)
        {
            const int32_t n = -sh;
            result = int32_t((uint32_t(result) + (1u << (n - 1))) >> n);   // round, then shift down
        }
        return uint16_t(result);
    }

    // 17 [code 0x1890]: a block transfer between host memory and sound RAM through the core's DMA. The real function programs
    // the IOP DMA channel and returns; the transfer finishes later, from the DMA interrupt (handler: code 0x25b4 and the
    // event flags), which clears the DMA bits of C_ATTR and calls the callback of SetTransIntrHandler. Here the transfer is
    // synchronous: the same SPU2 accesses happen in the same order with the interrupt part right after the block.
    int32_t LibSd::VoiceTrans(int16_t channel, uint16_t mode, void *data, uint32_t spuAddress, uint32_t size)
    {
        const uint32_t core = uint32_t(channel) & 1;
        const uint32_t base = core * 0x400;
        if (size == 0) return -100;
        // busy check (code 0x23ec): the DMA bits of C_ATTR and the transfer register 0x1b0 must be clear
        if ((m_bus.read16(base + kCAttr) & 0x30) != 0) return -210;
        if (m_bus.read16(base + 0x1b0) != 0) return -210;
        const uint32_t kind = mode & 3;
        if (kind > 1) return -100;                       // 2 and 3 (stop, write-from) are refused by this entry
        if (mode & 8) unsupported("VoiceTrans in programmed-I/O mode (mode bit 3)");
        // transfer address: byte address -> halfword address, 8-halfword aligned; low half first
        const uint32_t tsa = (spuAddress >> 1) & ~7u;
        put(base + 0x1aa, uint16_t(tsa));
        put(base + 0x1a8, uint16_t(tsa >> 16));
        (void)m_bus.read16(base + 0x1a8);
        const uint32_t rounded = (size + 63u) & ~63u;     // the DMA moves whole 64-byte blocks
        const uint16_t attr = m_bus.read16(base + kCAttr);
        put(base + kCAttr, kind == 0 ? uint16_t((attr & 0xffcf) | 0x20) : uint16_t(attr | 0x30));
        // the DMA moves whole 64-byte blocks: `data` must hold `rounded` bytes (the real library reads what follows the buffer)
        std::vector<uint16_t> words(rounded / 2, 0);
        if (kind == 0) std::memcpy(words.data(), data, rounded);
        if (!m_bus.dma(uint8_t(core), kind == 0, words)) return -1;
        if (kind == 1) std::memcpy(data, words.data(), rounded);
        // the DMA-complete interrupt (code 0x25b4 / 0x2698): clear the DMA bits, the transfer register, then the callback
        const uint16_t after = m_bus.read16(base + kCAttr);
        if (after & 0x30)
        {
            put(base + kCAttr, uint16_t(after & 0xffcf));
            (void)m_bus.read16(base + kCAttr);
        }
        if ((m_bus.read16(base + 0x1b0) & 7) != 0) put(base + 0x1b0, 0);
        if (m_channel[core].callback) m_channel[core].callback(int(core), m_channel[core].argument);
        return int32_t(rounded);
    }

    // 0x13c: the register image of an effect preset (the 32 halfwords after its mask word) written to the core's reverb parameter registers, in the library's order. Fields 0, 1 and 10 to 29 (halfword
    // index 0x172, 0x174, 0x176 ...) are 18-bit values written as a pair of registers (value << 2: high half first); the others (index 2 to 9, 30, 31) are single registers of the common block at 0x774.
    // Every preset has the mask 0 (all fields) [data].
    void LibSd::writeReverbFields(uint32_t core, const uint16_t *f)
    {
        const uint32_t base = core * 0x400;
        for (uint32_t i = 0; i < 32; ++i)
        {
            const uint16_t value = f[i];
            if (i < 2 || (i >= 10 && i < 30))
            {
                const uint32_t index = i < 2 ? 0x172u + i * 2u : 0x176u + (i - 10u) * 2u;
                const uint32_t wide = uint32_t(value) << 2;
                put(base + index * 2u, uint16_t(wide >> 16));
                put(base + index * 2u + 2u, uint16_t(wide));
            }
            else
                put(core * 0x28 + 0x774u + (i < 10 ? (i - 2u) * 2u : (i - 30u) * 2u + 0x10u), value);
        }
    }

    // 23 [code 0xc2c]
    int32_t LibSd::SetEffectAttr(int32_t coreArg, const void *attrBytes)
    {
        const uint32_t core = uint32_t(coreArg) & 1;
        const uint8_t *attr = static_cast<const uint8_t *>(attrBytes);
        const auto word = [&](size_t at) { uint32_t v; std::memcpy(&v, attr + at, 4); return v; };
        const auto half = [&](size_t at) { uint16_t v; std::memcpy(&v, attr + at, 2); return v; };
        const uint32_t modeWord = word(4);
        const uint32_t base = core * 0x400;
        bool clearAreas = false;
        uint32_t clearChannel = 0, previousMode = 0;
        if (modeWord & 0x100)
        {
            clearAreas = true;
            previousMode = m_effect[core].mode;
            clearChannel = (modeWord & 0x200) ? 1u : 0u;
        }
        const uint32_t mode = modeWord & 0xff;
        if (mode >= 10) return -100;
        Effect &e = m_effect[core];
        e.mode = mode;
        const uint32_t end = (uint32_t(m_bus.read16(base + 0x33c)) << 17) | 0x1ffffu;       // 0x1100: the core's EEA register
        e.area = end - (kEffectSize[mode] * 8u - 1u);
        // the preset: mask word, then 32 halfwords
        uint16_t f[32];
        std::memcpy(f, &kEffectPreset[mode][1], sizeof f);
        if (mode == 7) { e.feedback = 0x80; e.delay = 0x80; }
        else if (mode == 8) { e.feedback = 0; e.delay = 0x80; }
        else { e.feedback = 0; e.delay = 0; }
        if (mode == 7 || mode == 8)
        {
            // echo and delay: the delay and the feedback of the attributes move the preset's buffer addresses (field i is the halfword at preset offset 4 + 2 i)
            const uint32_t delay = word(0xc);
            e.delay = delay;
            const uint32_t units = delay + 1;
            f[10] = uint16_t((units << 6) - f[0]);                  // +0x18 = (delay + 1) * 64 - (+4)
            f[11] = uint16_t((units << 5) - f[1]);                  // +0x1a = (delay + 1) * 32 - (+6)
            f[16] = uint16_t(f[17] + (units << 5));                 // +0x24 = (+0x26) + (delay + 1) * 32
            f[12] = uint16_t(f[13] + (units << 5));                 // +0x1c = (+0x1e) + ...
            f[27] = uint16_t(f[29] + (units << 5));                 // +0x3a = (+0x3e) + ...
            f[26] = uint16_t(f[28] + (units << 5));                 // +0x38 = (+0x3c) + ...
            const uint32_t feedback = word(0x10);
            e.feedback = feedback;
            f[7] = uint16_t(feedback * 129u * 2u);                  // +0x12 = feedback * 258
        }
        // the effect is switched off (C_ATTR bit 7) while the registers change
        const bool wasOn = ((m_bus.read16(base + kCAttr) >> 7) & 1) != 0;
        if (wasOn)
        {
            put(base + kCAttr, uint16_t(m_bus.read16(base + kCAttr) & 0xff7f));
            if (clearAreas)
            {
                const int32_t r = ClearEffectWorkArea(int32_t(core), int32_t(clearChannel), previousMode);
                if (r < 0)
                {
                    put(base + kCAttr, uint16_t(m_bus.read16(base + kCAttr) | 0x80));
                    return r;
                }
            }
        }
        put(core * 0x28 + 0x764u, half(8));                  // depth L, then R
        put(core * 0x28 + 0x766u, half(0xa));
        writeReverbFields(core, f);
        put(base + 0x2e0, uint16_t(e.area >> 17));            // the work area's start: ESA
        put(base + 0x2e2, uint16_t(e.area >> 1));
        (void)m_bus.read16(base + 0x2e2);
        int32_t result = 0;
        if (clearAreas) result = ClearEffectWorkArea(int32_t(core), int32_t(clearChannel), mode);
        if (wasOn) put(base + kCAttr, uint16_t(m_bus.read16(base + kCAttr) | 0x80));
        return result;
    }

    // 25 [code 0x660]
    int32_t LibSd::ClearEffectWorkArea(int32_t coreArg, int32_t channelArg, uint32_t effect)
    {
        const uint32_t core = uint32_t(coreArg) & 1, channel = uint32_t(channelArg) & 1;
        effect &= 0xff;
        if (effect >= 10) return -100;
        if (effect == 0) return 0;
        if ((m_bus.read16(channel * 0x400 + kCAttr) & 0x30) != 0 || m_bus.read16(channel * 0x400 + 0x1b0) != 0) return -210;   // 0x2358 function 4 for the channel's core
        const uint32_t end = (uint32_t(m_bus.read16(core * 0x400 + 0x33c)) << 17) | 0x1ffffu;
        uint32_t bytes = kEffectSize[effect] * 8u;
        uint32_t start = end - (bytes - 1u);
        // the library silences the channel's callbacks while it clears
        TransCallback saved = std::move(m_channel[channel].callback);
        m_channel[channel].callback = nullptr;
        std::vector<uint8_t> buffer(0x400, 0);
        int32_t result = 0;
        const auto send = [&](uint32_t address, uint32_t size) -> bool
        {
            result = VoiceTrans(int16_t(channel), 0, buffer.data(), address & ~1u, size);
            if (result < 0) return false;
            result = VoiceTransStatus(int16_t(channel), 1);
            return result >= 0;
        };
        bool ok = true;
        if (bytes & 0x3f)
        {
            // the part that is not a whole number of 64-byte blocks is covered by a block at the start; the rest is cleared from the first whole block on
            bytes &= ~0x3fu;
            ok = send(start, 0x40);
            start = end - (bytes - 1u);
        }
        for (uint32_t remaining = bytes; ok && remaining != 0;)
        {
            const uint32_t chunk = remaining < 0x401 ? remaining : 0x400u;
            ok = send(start, chunk);
            if (remaining <= 0x400) break;
            remaining -= 0x400;
            start += 0x400;
        }
        m_channel[channel].callback = std::move(saved);
        return ok ? 0 : result;
    }

    // 18 [code 0x1c70, helpers 0x2f4c, 0x2358 (functions 4 and 10) and the interrupt handler 0x2c00 .. 0x2e90]: AutoDMA. The real library programs the IOP's DMA channel for the core with a block of the buffer;
    // the SPU2 pulls it at the sample rate, and when the block is consumed the DMA interrupt handler programs the other half and calls the transfer callback. Here the block goes to the device
    // (SpuBus::adma) and PollAdma does what the interrupt handler does. The register writes are the library's, in its order.
    int32_t LibSd::BlockTrans(int16_t channel, uint16_t mode, void *data, uint32_t iopAddress, uint32_t size, uint32_t start)
    {
        const uint32_t core = uint32_t(channel) & 1;
        const uint32_t base = core * 0x400;
        const uint32_t kind = mode & 3;
        AdmaFetch fetch = std::move(m_nextFetch);      // meant for this call only
        m_nextFetch = nullptr;
        Adma &a = m_adma[core];
        if (kind == 1) unsupported("BlockTrans in read mode (ADMA read)");
        if (kind == 2)
        {
            // stop (code 0x1fac -> 0x2358 function 10, handler 0x25b4): cancels the running block, clears the DMA bits and the AutoDMA enable, and reports where the transfer was
            uint32_t madr = 0, half = 0;
            if (a.active)
            {
                madr = a.madr;
                half = a.half;
                m_bus.cancelAdma(uint8_t(core));
                a.active = false;
            }
            uint16_t attr = m_bus.read16(base + kCAttr);
            if (attr & 0x30)
            {
                put(base + kCAttr, uint16_t(attr & 0xffcf));
                for (int turn = 0; turn < 0xf01 && (m_bus.read16(base + kCAttr) & 0x30); ++turn) {}
            }
            const bool enabled = (m_bus.read16(base + 0x1b0) & 7) != 0;
            if (enabled) put(base + 0x1b0, 0);
            return (madr != 0 && enabled) ? int32_t((madr & 0xffffffu) | (half << 24)) : 0;
        }
        if (mode & 0x80) unsupported("BlockTrans with a continuation callback (mode bit 7)");
        if (size == 0) return -100;
        // busy (code 0x23ec): the DMA bits of C_ATTR, a running block, or the AutoDMA enable
        if ((m_bus.read16(base + kCAttr) & 0x30) != 0 || a.active || m_bus.read16(base + 0x1b0) != 0) return -210;
        const bool loop = (mode & 0x10) != 0;
        const uint32_t halfSize = loop ? size >> 1 : size;
        if (kind != 3) start = 0;
        // 0x2f4c: where the first block begins and how long it is
        a = Adma{};
        a.data = static_cast<const uint8_t *>(data);
        a.fetch = std::move(fetch);
        a.iop = iopAddress;
        a.bytes = size;
        a.halfSize = halfSize;
        a.loop = loop;
        uint32_t first = iopAddress;
        int32_t remaining = int32_t(halfSize);
        if (start != 0)
        {
            uint32_t offset = start - iopAddress;
            if (offset >= halfSize)
            {
                if (!loop) { a = Adma{}; return -100; }
                offset -= halfSize;
                if (offset >= halfSize) { a = Adma{}; return -100; }
                a.half = 1;
            }
            remaining = int32_t(halfSize - offset);
            first = start;
            if (remaining % 1024 > 0)
            {
                remaining = (remaining / 1024 + 1) * 1024;
                first = iopAddress + a.half * halfSize + (halfSize - uint32_t(remaining));
            }
        }
        if (remaining <= 0 || first < iopAddress || uint64_t(first - iopAddress) >= size) { a = Adma{}; return -100; }
        uint16_t attr = m_bus.read16(base + kCAttr);
        put(base + kCAttr, uint16_t(attr & 0xffcf));
        put(base + 0x1a8, 0);
        put(base + 0x1aa, 0);
        put(base + 0x1b0, uint16_t(1u << core));
        startAdmaBlock(core, first - iopAddress, uint32_t(remaining));
        if (!a.active)
        {
            put(base + 0x1b0, 0);
            return -1;
        }
        return int32_t(halfSize);
    }

    // The IOP DMA channel's work for one block: `bytes` from `offset` of the buffer in 64-byte units (the real DMA moves whole units: what follows the buffer is read as zero here), to the device.
    void LibSd::startAdmaBlock(uint32_t core, uint32_t offset, uint32_t bytes)
    {
        Adma &a = m_adma[core];
        const uint32_t units = (bytes + 63u) / 64u;
        std::vector<uint16_t> words(size_t(units) * 32u, 0);
        const uint32_t available = offset < a.bytes ? a.bytes - offset : 0;
        if (a.fetch)
        {
            if (!a.fetch(a.iop + offset, words.data(), std::min<uint32_t>(units * 64u, available))) std::fill(words.begin(), words.end(), uint16_t(0));
        }
        else
            std::memcpy(words.data(), a.data + offset, std::min<uint32_t>(units * 64u, available));
        a.madr = a.iop + offset;
        a.active = m_bus.adma(uint8_t(core), a.madr, words);
    }

    // The interrupt handler of the DMA channel (code 0x2c00 .. 0x2e90) for a block the device has consumed.
    void LibSd::PollAdma()
    {
        if (!AdmaRunning()) return;
        const uint8_t done = m_bus.takeAdmaCompletions();
        for (uint32_t core = 0; core < 2; ++core)
        {
            Adma &a = m_adma[core];
            if (!(done & (1u << core)) || !a.active) continue;
            const uint32_t base = core * 0x400;
            if (a.loop)
            {
                a.half ^= 1u;
                startAdmaBlock(core, a.half * a.halfSize, a.halfSize);
                if (!a.active) put(base + 0x1b0, 0);
            }
            else
            {
                a.active = false;
                const uint16_t attr = m_bus.read16(base + kCAttr);
                put(base + kCAttr, uint16_t(attr & 0xffcf));
                put(base + 0x1b0, 0);
            }
            if (m_channel[core].callback) m_channel[core].callback(int(core), m_channel[core].argument);
        }
    }

    // 20 [code 0x2eb8]
    uint32_t LibSd::BlockTransStatus(int16_t channel, int16_t)
    {
        const uint32_t core = uint32_t(channel) & 1;
        const Adma &a = m_adma[core];
        const bool enabled = (m_bus.read16(core * 0x400 + 0x1b0) & 7) != 0;
        return (a.half << 24) | (enabled ? a.madr & 0xffffffu : 0u);
    }

    // 19 [code 0x1b10]: 1 when no transfer is in flight
    int32_t LibSd::VoiceTransStatus(int16_t, int16_t) { return 1; }

    // 15 [code 0x33fc]: one entry per 8 bytes {u16 func, u16 entry, u32 value}; the library stops at the first invalid func
    // and returns -1 - its index
    int32_t LibSd::ProcBatch(const BatchEntry *batch, uint32_t *results, uint32_t count)
    {
        for (uint32_t i = 0; i < count; ++i)
        {
            const BatchEntry &e = batch[i];
            uint32_t result = 0;
            switch (e.func)
            {
            case 1: SetParam(e.entry, uint16_t(e.value)); break;
            case 2: SetSwitch(e.entry, e.value); break;
            case 3: SetAddr(e.entry, e.value); break;
            case 4: (void)SetCoreAttr(e.entry, uint16_t(e.value)); break;
            case 17: result = GetParam(e.entry); break;
            case 18: result = GetSwitch(e.entry); break;
            case 19: result = GetAddr(e.entry); break;
            case 5: case 6: case 7: case 20: unsupported("ProcBatch func 5, 6, 7 and 20");
            default: return -1 - int32_t(i);
            }
            if (results) results[i] = result;
        }
        return int32_t(count);
    }

    // 26 [code 0x416c]
    LibSd::TransCallback LibSd::SetTransIntrHandler(int channel, TransCallback callback, void *argument)
    {
        if (channel < 0 || channel > 1) throw Unsupported("libsd SetTransIntrHandler: channel");
        TransCallback old = std::move(m_channel[channel].callback);
        m_channel[channel].callback = std::move(callback);
        m_channel[channel].argument = argument;
        return old;
    }
    // 28 [code 0x41a8]
    void *LibSd::GetTransIntrHandlerArgument(int channel)
    {
        if (channel < 0 || channel > 1) throw Unsupported("libsd GetTransIntrHandlerArgument: channel");
        return m_channel[channel].argument;
    }

    std::vector<LibSd::Coverage> LibSd::coverage()
    {
        return {{4, "Init", true, ""}, {5, "SetParam", true, ""}, {6, "GetParam", true, ""}, {7, "SetSwitch", true, ""},
                {8, "GetSwitch", true, ""}, {9, "SetAddr", true, ""}, {10, "GetAddr", true, ""}, {11, "SetCoreAttr", true, ""},
                {13, "Note2Pitch", true, ""}, {15, "ProcBatch", true, "funcs 1-4 and 17-19; 5-7 and 20 throw Unsupported"},
                {17, "VoiceTrans", true, "modes 0 and 1; programmed I/O (mode bit 3) throws Unsupported"},
                {18, "BlockTrans", true, "AutoDMA write, write-from and stop (A5c); read mode and the continuation callback (bit 7) throw Unsupported"},
                {19, "VoiceTransStatus", true, "always 1: transfers are synchronous"},
                {20, "BlockTransStatus", true, "the half and the block address of the AutoDMA (A5c)"},
                {23, "SetEffectAttr", true, "reverb set-up (A5c; MultiStream's, never called by SCREAM)"},
                {25, "ClearEffectWorkArea", true, "reverb work area (A5c)"},
                {26, "SetTransIntrHandler", true, ""}, {28, "GetTransIntrHandlerArgument", true, ""}};
    }
}

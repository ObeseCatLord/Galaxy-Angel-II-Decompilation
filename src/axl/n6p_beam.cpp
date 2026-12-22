// The Axl "beam" strip builder (N6 group P): a strip of points the plug-in appends to the packet buffer as
// a VIF1 packet of the Sce packet structure (kData_BeamPacket_2cedbc: +0 write pointer, +4 base, +8 the open tag; the Sce_Packet_*
// functions). l_BeamBegin (C04542) flips the Axl packet buffer and opens the structure on it, AxlBeamAddPoint (C04544) appends
// a point (0x40 bytes of matrix, a time word and two zero words, 0x50 bytes) and interpolates it with the last one, l_BeamEnd
// (C04543) closes the VIF packet (header words, DMA tag) and moves the Axl buffer base behind it. Names from the strings in
// the program (l_BeamBegin, l_BeamEnd, AxlBeamAddPoint; also "Plugin is diffrent."), the wrappers are descriptive.
//
// Complete since 2026-12-21 (no fast path): the plug-in check (Axl_GetObjectPtr must be the object at kData_BeamObject_2cede0)
// reports through C05648 (two calls) and returns, the flips wait for a busy buffer and a missing buffer asserts in
// Axl_SetPacketBase; every load and store is made where the original makes it.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kFloat24 = kData_SubmitBlock_7f8c20 + 0x24u; // float read by C04544 (zettai 0x7f8c44)
    constexpr uint32_t kFloat18 = kData_SubmitBlock_7f8c20 + 0x18u; // float read by C04544 (zettai 0x7f8c38)

    float bitsToFloat(uint32_t b)
    {
        float f;
        std::memcpy(&f, &b, 4);
        return f;
    }
    uint32_t floatToBits(float f)
    {
        uint32_t b;
        std::memcpy(&b, &f, 4);
        return b;
    }
    float loadF(uint32_t address) { return bitsToFloat(::ga2::load<uint32_t>(address)); }
    void storeF(uint32_t address, float v) { ::ga2::store<uint32_t>(address, floatToBits(v)); }

    bool pluginDiffers() { return Axl_GetObjectPtr().addr != kData_BeamObject_2cede0; }

    // The report of a differing plug-in: "WARNING: %s: " with the function's name, then the message. `a2` and `a3` are what
    // the argument registers hold at the first call (the formats do not read them). Result: the second call's.
    int32_t reportPlugin(uint32_t function, uint64_t a2, uint64_t a3)
    {
        const auto word = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
        (void)Libc_printf(gptr<const char>(kData_Str_BeamWarningFormat_fp), word(function), a2, a3, 0u, 0u, 0u, 0u, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        return Libc_printf(gptr<const char>(kData_Str_BeamPluginMessage_fp), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                           0.0f, 0.0f, 0.0f, 0.0f);
    }

    // Appends one word at the write pointer of the Sce packet structure.
    void pushWord(uint32_t word)
    {
        const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
        const uint32_t wp = at<uint32_t>(pk);
        ::ga2::store<uint32_t>(wp, word);
        at<uint32_t>(pk) = wp + 4u;
    }

    // ---------------------------------------------------------------------------------------------- AxlBeamAddPoint
    // The bytes of the point block of AxlBeamAddPoint: 0x40 bytes copied from the point, 0x10 of words.
    void copyPointTo(uint32_t point)
    {
        const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
        const uint32_t wp = at<uint32_t>(pk);
        for (uint32_t half = 0; half < 0x40u; half += 0x20u)
        {
            uint64_t words[4];
            for (uint32_t i = 0; i < 4u; ++i)
                words[i] = ::ga2::load<uint64_t>(point + half + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                ::ga2::store<uint64_t>(wp + half + 8u * i, words[i]);
        }
    }

    // The word behind the point block, the pointer behind it and three words (the time word and two zeros). The original
    // stores the zero word before or after the pointer update by the place of the call.
    void finishBlock(uint32_t wordBits, bool zeroFirst)
    {
        const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
        const uint32_t wp = at<uint32_t>(pk);
        if (zeroFirst)
        {
            ::ga2::store<uint32_t>(wp + 0x40u, 0u);
            at<uint32_t>(pk) = wp + 0x44u;
        }
        else
        {
            at<uint32_t>(pk) = wp + 0x44u;
            ::ga2::store<uint32_t>(wp + 0x40u, 0u);
        }
        pushWord(wordBits);
        pushWord(0u);
        pushWord(0u);
        at<uint32_t>(kData_BeamPointCount_2cedc4) = at<uint32_t>(kData_BeamPointCount_2cedc4) + 1u;
    }
} // namespace

// orig zettai 0x00221ab0, mugen-1 0x0023b508, mugen-2 0x00223560, eigou-1 0x00248208, eigou-2 0x0023c578; cluster 4542
// Opens a beam: unless one is open (the word at 0x2cedd0 is 1: result 1), marks it open, flips the Axl packet buffer, opens
// the Sce packet structure on the new buffer (init, reset, an open tag of no bits), clears the point count, records the write
// pointer as the start of the header and moves the pointer behind the 0x24 byte header. Result: the start pointer; with a
// differing plug-in, the report's result. Name from the string l_BeamBegin.
uint32_t l_BeamBegin()
{
    if (pluginDiffers())
        return static_cast<uint32_t>(reportPlugin(kData_Str_BeamBeginName_fp, static_cast<uint64_t>(kData_BeamActive_2cedd0), 1u));
    if (at<int32_t>(kData_BeamActive_2cedd0) == 1)
        return 1u; // v0 = the word compared
    at<int32_t>(kData_BeamActive_2cedd0) = 1;
    const uint32_t base = Axl_FlipPacketBuffer().addr;
    Sce_Packet_Init(gptr<void>(at<uint32_t>(kData_BeamPacket_2cedbc)), base);
    Sce_Packet_Reset(gptr<void>(at<uint32_t>(kData_BeamPacket_2cedbc)));
    Sce_Packet_OpenTag(gptr<void>(at<uint32_t>(kData_BeamPacket_2cedbc)), 0u);
    at<int32_t>(kData_BeamPointCount_2cedc4) = 0;
    const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
    const uint32_t wp = at<uint32_t>(pk);
    at<uint32_t>(kData_BeamTagStart_2cedc0) = wp;
    at<uint32_t>(pk) = wp + 0x24u;
    return wp;
}

// orig zettai 0x00221b70, mugen-1 0x0023b5c8, mugen-2 0x00223620, eigou-1 0x002482c8, eigou-2 0x0023c638; cluster 4543
// Closes a beam. With none open and arg == 1 it only flips and sets bit 1 of the word before the new buffer. With one open it
// pushes the closing VIF word, writes the header (counts, the flags words, the arg bit) at the start, aligns the packet and,
// when it holds points, flips the Axl buffer and moves its base behind the packet and counts the beam. Name from the string
// l_BeamEnd.
void l_BeamEnd(uint32_t arg)
{
    const uint32_t count = at<uint32_t>(kData_BeamPointCount_2cedc4);
    const uint32_t words = count * 5u + 2u;
    if (pluginDiffers())
    {
        (void)reportPlugin(kData_Str_BeamEndName_fp, 0u, 0u);
        return;
    }
    if (at<int32_t>(kData_BeamActive_2cedd0) == 0)
    {
        if (arg != 1u)
            return;
        // no beam open: a flip and bit 1 set in the word before the buffer
        const uint32_t buffer = Axl_FlipPacketBuffer().addr;
        const uint32_t word = ::ga2::load<uint32_t>(buffer - 4u);
        ::ga2::store<uint32_t>(buffer - 4u, word | 2u);
        return;
    }
    at<int32_t>(kData_BeamActive_2cedd0) = 0;
    pushWord(at<int32_t>(kData_BeamSegmentCount_2cedc8) == 0 ? 0x14000000u : 0x17000000u);
    uint32_t start = at<uint32_t>(kData_BeamTagStart_2cedc0);
    const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
    ::ga2::store<uint32_t>(start, (words << 16) | 0x6c008000u);
    start += 4u;
    const uint32_t writePointer = at<uint32_t>(pk); // lw t3,0(a0)
    at<uint32_t>(pk) = start;
    pushWord((at<uint32_t>(kData_BeamPointCount_2cedc4) << 1) | 0x8000u);
    pushWord(0x302e4000u);
    {
        // one word is reserved and filled after the count test
        const uint32_t pk2 = at<uint32_t>(kData_BeamPacket_2cedbc);
        const uint32_t slot = at<uint32_t>(pk2);
        at<uint32_t>(pk2) = slot + 4u;
        const uint32_t flag = at<uint32_t>(kData_BeamSegmentCount_2cedc8) < 1u ? 1u : 0u;
        ::ga2::store<uint32_t>(slot, (arg << 1) | flag);
    }
    pushWord(at<uint32_t>(kData_BeamPointCount_2cedc4));
    if (at<int32_t>(kData_BeamFlagD8_2cedd8) == 1)
    {
        pushWord(0x8000u);
        pushWord(0u);
        pushWord(0u);
        pushWord(0u);
    }
    else
    {
        pushWord(at<uint32_t>(kData_BeamPointCount_2cedc4) | 0x8000u);
        pushWord(0x60254000u);
        pushWord(0x00fff41fu);
        pushWord(0u);
    }
    at<uint32_t>(pk) = writePointer; // the delay slot of the AlignQw call: the pointer is the one before the header
    Sce_Packet_AlignQw(gptr<void>(pk));
    if (at<int32_t>(kData_BeamPointCount_2cedc4) == 0)
        return;
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    const uint32_t pk3 = at<uint32_t>(kData_BeamPacket_2cedbc);
    const uint32_t base = at<uint32_t>(pk3 + 4u), wp = at<uint32_t>(pk3);
    Axl_SetPacketBase(buffer + (wp - base));
    at<int32_t>(kData_BeamSegmentCount_2cedc8) = at<int32_t>(kData_BeamSegmentCount_2cedc8) + 1;
}

// orig zettai 0x00222580, mugen-1 0x0023bfd8, mugen-2 0x00224030, eigou-1 0x00248cd8, eigou-2 0x0023d048; cluster 4545
// Stores its three arguments in the beam parameter words (0x2cedcc, 0x2cedd4, 0x2cedd8), clears the beam count (0x2cedc8) and
// opens a beam (l_BeamBegin, a tail call; result its result).
uint32_t Axl_BeamBegin(int32_t paramA, int32_t flagD4, int32_t flagD8)
{
    at<int32_t>(kData_BeamParamA_2cedcc) = paramA;
    at<int32_t>(kData_BeamFlagD4_2cedd4) = flagD4;
    at<int32_t>(kData_BeamFlagD8_2cedd8) = flagD8;
    at<int32_t>(kData_BeamSegmentCount_2cedc8) = 0;
    return l_BeamBegin();
}

// orig zettai 0x002225b8, mugen-1 0x0023c010, mugen-2 0x00224068, eigou-1 0x00248d10, eigou-2 0x0023d080; cluster 4546
// Closes the beam: l_BeamEnd(1) (tail call).
void Axl_BeamEnd()
{
    l_BeamEnd(1u);
}

// orig zettai 0x00221e18, mugen-1 0x0023b870, mugen-2 0x002238c8, eigou-1 0x00248570, eigou-2 0x0023c8e0; cluster 4544
// Appends a point (the 0x40 byte matrix at `point`, mode, time t) to the open beam (opening one first). Mode 0 only records the
// start time (cvt.w.s). Mode 1 and the mode of the last parameter (word 0x2cedcc minus 1) first build the interpolation
// with the previous point (the 0x50 byte block before the write pointer, taken back): the distance of the positions (VU0:
// vsub, vmul, vaddy/vaddz, vsqrt), the weights A and B from it (through the libgcc double routines), the blended matrix, and a
// time word; then the point itself is appended with its time word. When the strip holds 25 points or its time span exceeds 24
// (and the mode is not the last parameter's) the beam is closed and a new one opened with the point. The mode parameter word is
// read again at each of its three tests. Name from the string AxlBeamAddPoint.
void AxlBeamAddPoint(gptr<void> point, int32_t mode, float t)
{
    const uint32_t P = point.addr;
    if (pluginDiffers())
    {
        (void)reportPlugin(kData_Str_BeamAddPointName_fp, 0u, 0u);
        return;
    }
    if (at<int32_t>(kData_BeamActive_2cedd0) == 0)
        l_BeamBegin();
    // "the mode of the last parameter": read from its word where the original tests it
    const auto lastMode = [mode] { return mode == static_cast<int32_t>(at<uint32_t>(kData_BeamParamA_2cedcc) - 1u); };

    if (mode == 0)
    {
        at<float>(kData_BeamStart_2cedb8) = static_cast<float>(::ga2::cvtWS(t));
    }
    else if (mode == 1 || lastMode())
    {
        uint32_t V[16]; // the 0x40 bytes of the previous point (the original's stack block)
        for (uint32_t s1 = 0; s1 < 2u; ++s1)
        {
            if (s1 == 0u ? mode != 1 : !lastMode())
                continue;
            float f6 = loadF(kFloat24);
            if (s1 == 0u)
                f6 = f6 + f6;
            // take the write pointer back 0x50 bytes, copy the previous point out of the packet, set the pointer 0x10 back
            {
                const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
                const uint32_t wp = at<uint32_t>(pk);
                at<uint32_t>(pk) = wp - 0x50u;
            }
            {
                const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
                const uint32_t wp = at<uint32_t>(pk);
                for (uint32_t i = 0; i < 16u; ++i)
                    V[i] = ::ga2::load<uint32_t>(wp + 4u * i);
                at<uint32_t>(pk) = wp + 0x40u;
            }
            float f21;
            {
                const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
                const uint32_t wp = at<uint32_t>(pk);
                f21 = loadF(wp + 4u);
                at<uint32_t>(pk) = wp + 0x10u;
            }
            float f20 = t - at<float>(kData_BeamStart_2cedb8);
            // VU0: the distance between the previous point's position (V[12..15]) and this point's (P + 0x30)
            ::ga2::vu0::Vec vf4 = _mm_castsi128_ps(_mm_set_epi32(static_cast<int32_t>(V[15]), static_cast<int32_t>(V[14]),
                                                                  static_cast<int32_t>(V[13]), static_cast<int32_t>(V[12])));
            ::ga2::vu0::Vec vf5 = ::ga2::vu0::lqc2(P + 0x30u);
            vf5 = ::ga2::vu0::sub<::ga2::vu0::XYZ>(vf5, vf4, vf5);
            vf5 = ::ga2::vu0::mul<::ga2::vu0::XYZ>(vf5, vf5, vf5);
            vf5 = ::ga2::vu0::add<::ga2::vu0::X>(vf5, vf5, ::ga2::vu0::bc<1>(vf5));
            vf5 = ::ga2::vu0::add<::ga2::vu0::X>(vf5, vf5, ::ga2::vu0::bc<2>(vf5));
            const float q = ::ga2::vu0::sqrt(::ga2::vu0::lane<0>(vf5));
            ::ga2::vu0::set(4, vf4);
            ::ga2::vu0::set(5, vf5);
            ::ga2::vu0::setQ(q);
            const float f7 = q;
            if (s1 == 1u && at<int32_t>(kData_BeamFlagD4_2cedd4) == 0)
            {
                // the point is moved on by its velocity (the words at +0x20): the old position takes the place in V
                f21 = f20;
                const float f0 = loadF(P + 0x20u), f4 = loadF(P + 0x30u), f1 = loadF(P + 0x34u), f2 = loadF(P + 0x38u), f3 = loadF(P + 0x3cu);
                V[13] = floatToBits(f1);
                V[14] = floatToBits(f2);
                V[15] = floatToBits(f3);
                V[12] = floatToBits(f4);
                storeF(P + 0x30u, f4 + f0 * f6);
                const float v24 = loadF(P + 0x24u) * f6, v28 = loadF(P + 0x28u) * f6, v2c = loadF(P + 0x2cu) * f6;
                const float n34 = loadF(P + 0x34u) + v24, n38 = loadF(P + 0x38u) + v28, n3c = loadF(P + 0x3cu) + v2c;
                storeF(P + 0x34u, n34);
                storeF(P + 0x38u, n38);
                storeF(P + 0x3cu, n3c);
                f20 = t + loadF(kFloat18);
            }
            if (!(f6 < f7))
                continue;
            float A, B;
            if (s1 == 0u)
            {
                const float r = ::ga2::fdivS(f6, f7);
                B = r;
                A = Libgcc_truncdfsf2(Libgcc_subdf3(0x3ff0000000000000ull, Libgcc_extendsfdf2(r)));
            }
            else if (at<int32_t>(kData_BeamFlagD4_2cedd4) == 0)
            {
                A = 1.0f;
                B = bitsToFloat(0u);
            }
            else
            {
                const float r = ::ga2::fdivS(f6, f7);
                A = r;
                B = Libgcc_truncdfsf2(Libgcc_subdf3(0x3ff0000000000000ull, Libgcc_extendsfdf2(r)));
            }
            for (uint32_t i = 0; i < 16u; ++i)
                V[i] = floatToBits(bitsToFloat(V[i]) * A + loadF(P + 4u * i) * B);
            {
                const uint32_t pk = at<uint32_t>(kData_BeamPacket_2cedbc);
                const uint32_t wp = at<uint32_t>(pk);
                for (uint32_t i = 0; i < 8u; ++i)
                    ::ga2::store<uint64_t>(wp + 8u * i, static_cast<uint64_t>(V[2u * i]) | (static_cast<uint64_t>(V[2u * i + 1u]) << 32));
            }
            const float w = f21 * A + f20 * B;
            finishBlock(floatToBits(w), true);
        }
    }

    // the tail: the point itself with its time since the beam's start
    copyPointTo(P);
    const float span = t - at<float>(kData_BeamStart_2cedb8);
    finishBlock(floatToBits(span), false);
    const uint32_t count = at<uint32_t>(kData_BeamPointCount_2cedc4);
    if (count < 0x19u && !(24.0f < span))
        return;
    if (lastMode())
        return;
    l_BeamEnd(0u);
    at<float>(kData_BeamStart_2cedb8) = static_cast<float>(::ga2::cvtWS(t));
    l_BeamBegin();
    copyPointTo(P);
    const float span2 = t - at<float>(kData_BeamStart_2cedb8);
    finishBlock(floatToBits(span2), true);
}

GA2_END_DISC_NS

// my_rand.c of SCREAM (task A4b): the sound system's random numbers, used by the grains (random delay, random play, random pitch) and the LFOs
// (A3b). An R250 shift-register generator (taps 250, 147) seeded from a 15-bit linear congruential generator. Translated from SCREAM_D (-O0);
// each function names its debug address and the release offset of its counterpart.
//
// Where the module seeds it is not visible in the module: snd_RandInit has no caller in the debug build's call graph, and none is needed: r250_buffer
// is initialised data of the module (the same 250 words in the debug and the release build; they are what snd_RandInit(12345) makes: init.cpp builds them
// in the Driver's constructor, DV-115), index 0 and the LCG seed 1. Nothing in the game's traffic reseeds it (the harness's state log shows the buffer
// advance only by snd_RandomUInt16).
#include "ga2/snd/scream_driver.h"

namespace ga2::snd::scream
{
    namespace
    {
        // myrand [SCREAM_D 0x110dc, release 0x9024]: seed = seed * 0x015a4e35 + 1; 15 bits of it
        uint16_t myrand(uint32_t &seed)
        {
            seed = seed * 0x015a4e35u + 1u;
            return uint16_t((seed >> 16) & 0x7fffu);
        }
    }

    // snd_RandInit [SCREAM_D 0x10d54, release 0x8ea8]: mysrand (0x11148, release 0x9050) sets the LCG seed; 250 words from it; each gets bit 15 when a
    // further draw is above 16384; then 16 words (every eleventh from the fourth) get a one-bit pattern (a mask that narrows by one bit each time, and
    // a single bit that moves down: the R250 linear independence set-up).
    void Driver::randInit(uint16_t seed)
    {
        m_randSeed = seed;
        m_r250Index = 0;
        for (int j = 0; j < 250; ++j) m_r250Buffer[size_t(j)] = myrand(m_randSeed);
        for (int j = 0; j < 250; ++j)
            if (myrand(m_randSeed) > 16384) m_r250Buffer[size_t(j)] |= 0x8000;
        uint16_t msb = 0x8000, mask = 0xffff;
        for (int j = 0; j < 16; ++j)
        {
            const size_t k = size_t(j * 11 + 3);
            m_r250Buffer[k] = uint16_t(m_r250Buffer[k] & mask);
            m_r250Buffer[k] = uint16_t(m_r250Buffer[k] | msb);
            mask >>= 1;
            msb >>= 1;
        }
    }

    // snd_RandomUInt16 [SCREAM_D 0x10fbc, release 0x8fbc]
    uint16_t Driver::randomUInt16()
    {
        const int index = m_r250Index;
        const int other = index >= 147 ? index - 147 : index + 103;
        m_r250Buffer[size_t(index)] = uint16_t(m_r250Buffer[size_t(index)] ^ m_r250Buffer[size_t(other)]);
        const uint16_t result = m_r250Buffer[size_t(index)];
        m_r250Index = index >= 249 ? int16_t(0) : int16_t(index + 1);
        return result;
    }
}

#pragma once
// Synthetic number tables and a reentrancy struct with Bigint free lists for the tests that run Libc_strtod / Libc_strtod_r
// on real numbers without the game's data: the character dispatch table, the powers of ten, the overflow word, the rounding
// thresholds, and per reentrancy struct a free list per Bigint size class (so the program's allocator is never needed).
// The values are those of the newlib tables (dtoa.c: tens, bigtens, tinytens, the HUGE_VAL word); the dispatch table
// follows the scanner's landings (skip, sign, end of text, anything else starts the number).
#include "w_t40_env.h"

#include "ga2/data_addr.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace strtodenv
    {
        inline uint32_t leadingTable() { return t40::perDisc(0x4e5300u, 0x502ed0u, 0x4e6fa0u, 0x511740u, 0x504360u); }
        inline void put64(uint32_t address, uint64_t value) { std::memcpy(::ga2test::mem(address), &value, sizeof value); }
        inline uint64_t bits(double value)
        {
            uint64_t b;
            std::memcpy(&b, &value, sizeof b);
            return b;
        }

        // Writes the shared number tables (once per arena).
        inline void seedTables()
        {
            const uint32_t entry = kAddr_Libc_strtod_r, table = leadingTable();
            for (uint32_t c = 0; c != 0x2eu; ++c)
            {
                uint32_t landing = 0x98u; // starts the number
                if (c == 0u)
                    landing = 0x3f4u; // end of text: no number
                else if (c == 9u || c == 0x20u)
                    landing = 0x90u; // white space
                else if (c == 0x2du)
                    landing = 0x70u; // '-'
                else if (c == 0x2bu)
                    landing = 0x78u; // '+'
                t40::wr(table + 4u * c, entry + landing);
            }
            // dtoa.c's rounding tests: adj < 0.4999999, adj > 0.5000001, and 0.4999999 / FLT_RADIX for a power-of-two mantissa
            put64(table + 0xb8u, bits(0.4999999));
            put64(table + 0xb8u + 8u, bits(0.5000001));
            put64(table + 0xb8u + 16u, bits(0.4999999 / 2.0));
            const uint32_t tens = table + 0x390u, large = table + 0x458u, tiny = table + 0x480u, overflow = table + 0x4a8u;
            // _pow5mult's p05 = {5, 25, 125}, read at (tens - 0x14) + 4 * (n & 3)
            t40::wr(tens - 0x10u, 5u);
            t40::wr(tens - 0xcu, 25u);
            t40::wr(tens - 0x8u, 125u);
            double p = 1.0;
            for (uint32_t i = 0; i != 23u; ++i, p *= 10.0)
                put64(tens + 8u * i, bits(p));
            put64(large + 0x00u, bits(1e16));
            put64(large + 0x08u, bits(1e32));
            put64(large + 0x10u, bits(1e64));
            put64(large + 0x18u, bits(1e128));
            put64(large + 0x20u, bits(1e256));
            put64(tiny + 0x00u, bits(1e-16));
            put64(tiny + 0x08u, bits(1e-32));
            put64(tiny + 0x10u, bits(1e-64));
            put64(tiny + 0x18u, bits(1e-128));
            put64(tiny + 0x20u, bits(9007199254740992.0e-256));
            put64(overflow, 0x7ff0000000000000ull);
        }

        // Points reent + 0x4c at a table of Bigint free lists (size classes 0..9, six nodes each) built at pool.
        // The normalisation tables Libgcc_udivdi3 / Libgcc_umoddi3 read when entered at their guest pc (as the strtol and
        // strtoul guest bodies do): entry i is the bit width of i.
        inline void seedDivisionTables()
        {
            const uint32_t udiv = t40::perDisc(0x4e6018u, 0x503be8u, 0x4e7cb8u, 0x512458u, 0x505078u);
            const uint32_t umod = t40::perDisc(0x4e6118u, 0x503ce8u, 0x4e7db8u, 0x512558u, 0x505178u);
            for (uint32_t i = 0; i != 256u; ++i)
            {
                uint8_t w = 0;
                for (uint32_t v = i; v; v >>= 1)
                    ++w;
                *::ga2test::mem(udiv + i) = w;
                *::ga2test::mem(umod + i) = w;
            }
        }

        inline void seedFreeLists(uint32_t reent, uint32_t pool)
        {
            t40::wr(reent, 0u);
            t40::wr(reent + 0x4cu, pool);
            uint32_t at = pool + 0x40u;
            for (uint32_t k = 0; k != 10u; ++k)
            {
                uint32_t head = 0u;
                const uint32_t size = (0x14u + (4u << k) + 15u) & ~15u;
                for (uint32_t n = 0; n != 6u; ++n, at += size)
                {
                    t40::wr(at, head);
                    t40::wr(at + 4u, k);
                    t40::wr(at + 8u, 1u << k);
                    head = at;
                }
                t40::wr(pool + 4u * k, head);
            }
        }
    }
}
GA2_END_DISC_NS

#pragma once
// A synthetic CIdxRead table (sections of key/value text) in guest memory plus the libc data its integer and float parsers need,
// for the wave t44 tests of the routines that read a section of the game's tables.
#include "w_strtod_env.h"

#include "ga2/data_addr.h"
#include "ga2/types/CIdxRead.h"

#include <cstdlib>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t44idx
    {
        struct Entry
        {
            std::string key, value;
        };
        struct Section
        {
            std::string name;
            std::vector<Entry> entries;
        };

        constexpr uint32_t kReader = 0x00640000u, kText = 0x00600000u, kSections = 0x00610000u, kKeys = 0x00620000u,
                           kData = 0x00630000u, kReent = 0x00900000u, kPool = 0x00910000u;

        inline uint32_t hashOf(const std::string &s)
        {
            uint32_t h = 0;
            for (unsigned char c : s)
                h = h * 0x25 + c;
            return h;
        }
        inline void putText(uint32_t at, const std::string &s) { std::memcpy(::ga2test::mem(at), s.c_str(), s.size() + 1); }

        // The program's character class table (newlib layout: entry 0 for EOF, entry c + 1 for c), the reentrancy struct with the
        // Bigint free lists and the number tables of strtod.
        inline void setupLibc()
        {
            uint8_t *table = ::ga2test::mem(kData_CtypeTable - 1);
            table[0] = 0;
            for (int c = 0; c < 256; ++c)
            {
                uint8_t f = 0;
                if (c < 32 || c == 127)
                    f = 0x20;
                if (c >= 9 && c <= 13)
                    f = 0x28;
                if (c == ' ')
                    f = 0x88;
                if ((c >= 33 && c <= 47) || (c >= 58 && c <= 64) || (c >= 91 && c <= 96) || (c >= 123 && c <= 126))
                    f = 0x10;
                if (c >= '0' && c <= '9')
                    f = 0x04;
                if (c >= 'A' && c <= 'Z')
                    f = (c <= 'F') ? 0x41 : 0x01;
                if (c >= 'a' && c <= 'z')
                    f = (c <= 'f') ? 0x42 : 0x02;
                table[1 + c] = f;
            }
            strtodenv::seedTables();
            strtodenv::seedFreeLists(kReent, kPool);
            t40::wr(kData_ReentVar, kReent);
            t40::wr(kData_EmptyStringVar, kData_EmptyString);
            ::ga2test::mem(kData_EmptyString)[0] = 0;
        }

        // Lays the table out as the loader does: strings in a text block, a 12 byte record per section (hash, name, first key
        // index), a 20 byte record per key (hash, id, key text, value text, value length); the reader is loaded, no section open.
        inline void buildTable(const std::vector<Section> &secs)
        {
            uint32_t textAt = kText, keyIndex = 0;
            for (size_t s = 0; s < secs.size(); ++s)
            {
                const uint32_t name = textAt;
                putText(name, secs[s].name);
                textAt += static_cast<uint32_t>(secs[s].name.size()) + 1;
                t40::wr(kSections + 12 * s + 0, hashOf(secs[s].name));
                t40::wr(kSections + 12 * s + 4, name);
                t40::wr(kSections + 12 * s + 8, keyIndex);
                for (const Entry &e : secs[s].entries)
                {
                    const uint32_t key = textAt;
                    putText(key, e.key);
                    textAt += static_cast<uint32_t>(e.key.size()) + 1;
                    const uint32_t value = textAt;
                    putText(value, e.value);
                    textAt += static_cast<uint32_t>(e.value.size()) + 1;
                    const uint32_t at = kKeys + 20 * keyIndex;
                    t40::wr(at + 0, hashOf(e.key));
                    t40::wr(at + 4, !e.key.empty() && e.key[0] == '#' ? static_cast<uint32_t>(std::atoi(e.key.c_str() + 1)) : 0xffffffffu);
                    t40::wr(at + 8, key);
                    t40::wr(at + 12, value);
                    t40::wr(at + 16, static_cast<uint32_t>(e.value.size()));
                    ++keyIndex;
                }
            }
            t40::wr(kData + 0, 1u);
            t40::wr(kData + 4, kText);
            t40::wr(kData + 8, kSections);
            t40::wr(kData + 12, kKeys);
            t40::wr(kData + 16, static_cast<uint32_t>(secs.size()));
            t40::wr(kData + 20, keyIndex);
            t40::wr(kReader + 0, 0u);
            t40::wr(kReader + 4, 1u);
            t40::wr(kReader + 8, 0u);
            t40::wr(kReader + 12, kData);
        }
    } // namespace t44idx
} // namespace tests
GA2_END_DISC_NS

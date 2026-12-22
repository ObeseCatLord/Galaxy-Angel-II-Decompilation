// t183: C04821, the path utilities' self test. The strings are laid out as in the program; the expected lines follow the
// listing: line number, the string checked against, and whether the built text is printed before it.
#include "ga2/data_addr_wave_t183.h"
#include "w_t183_support.h"

#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t183test;

    static std::string row(const char *form, uint32_t line, const char *one, const char *two)
    {
        char text_[200];
        std::snprintf(text_, sizeof text_, form, line, one, two);
        return text_;
    }

    int runW183PathSelfTest()
    {
        const int before = counters().failures;
        struct String
        {
            uint32_t offset;
            const char *text;
        };
        const String strings[] = {
            {0x0, "file.c"},
            {0x48, "host0:"}, // the prefix C04820 copies
            {0x70, "Y %s %d %s|"},
            {0x98, "N %s %d %s|"},
            {0xb0, "y %s %d %s %s|"},
            {0xc8, "n %s %d %s %s|"},
            {0x40, "cdrom0:"},
            {0x50, "cdrom0:/aaa/b/cccccc.ddd"},
            {0x88, "bRet == TRUE"},
            {0xe0, "/aaa/b/"},
            {0xe8, "cccccc"},
            {0xf0, ".ddd"},
            {0xf8, ""},
            {0x100, "/aaa/b/.ddd"},
            {0x110, "cdrom0:cccccc"},
            {0x120, "cdrom0:/aaa/b/1234567.dddddd"},
            {0x140, "1234567"},
            {0x148, ".dddddd"},
            {0x150, "bRet == FALSE"},
            {0x160, "cdro"},
            {0x168, "/aaa"},
            {0x170, "cccc"},
            {0x178, "cdrom0:\\AAA\\B\\CCCCCC.DDD;1"},
            {0x198, "\\AAA\\B\\"},
            {0x1a0, "CCCCCC"},
            {0x1a8, ".DDD"},
            {0x1b0, ";1"},
            {0x1b8, "/aaa/b/ccc.ddd"},
            {0x1c8, "cdrom0:\\AAA\\B\\CCC.DDD;1"},
            {0x1e0, "host0:aaa/b/ccc.ddd"},
            {0x1f8, "cdrom0:AAA\\B\\CCC.DDD;1"},
            {0x210, "host0:/aaa/b/ccc.ddd"},
            {0x228, "host0:/AAA/B/CCC.DDD"},
        };
        struct Check
        {
            uint32_t line, offset;
            bool builtFirst;
        };
        const Check checks[] = {
            {480, 0x88, false},
            {481, 0x40, false},
            {482, 0xe0, false},
            {483, 0xe8, false},
            {484, 0xf0, false},
            {485, 0xf8, false},
            {489, 0x88, false},
            {490, 0xf8, false},
            {491, 0xe0, false},
            {492, 0xf8, false},
            {493, 0xf0, false},
            {494, 0xf8, false},
            {498, 0x88, false},
            {499, 0x40, false},
            {500, 0xf8, false},
            {501, 0xe8, false},
            {502, 0xf8, false},
            {503, 0xf8, false},
            {507, 0x88, false},
            {508, 0x40, false},
            {509, 0xe0, false},
            {510, 0x140, false},
            {511, 0x148, false},
            {512, 0xf8, false},
            {516, 0x150, false},
            {517, 0x160, false},
            {518, 0x168, false},
            {519, 0x170, false},
            {520, 0xf0, false},
            {521, 0xf8, false},
            {525, 0x88, false},
            {526, 0x40, false},
            {527, 0x198, false},
            {528, 0x1a0, false},
            {529, 0x1a8, false},
            {530, 0x1b0, false},
            {534, 0x88, false},
            {535, 0x198, false},
            {539, 0x88, false},
            {540, 0x1a0, false},
            {544, 0x88, false},
            {545, 0x1a8, false},
            {554, 0x88, false},
            {555, 0x1c8, true},
            {559, 0x88, false},
            {560, 0x1c8, true},
            {564, 0x88, false},
            {565, 0x1f8, true},
            {569, 0x88, false},
            {570, 0x1c8, true},
            {574, 0x150, false},
            {578, 0x88, false},
            {579, 0x210, true},
            {583, 0x88, false},
            {584, 0x228, true},
            {588, 0x88, false},
            {589, 0x210, true},
            {593, 0x150, false},
        };
        // 0: as in the program; 1: two expected strings changed; 2: the first path shortened (the 5 byte split succeeds)
        for (const int variant : {0, 1, 2})
        {
            World w;
            GA2T_CHECK(w.env.ok);
            for (const String &s : strings)
                text(kData_Str_PathUtil_t183 + s.offset, s.text);
            if (variant == 1)
            {
                text(kData_Str_PathUtil_t183 + 0xe0u, "/zz/");
                text(kData_Str_PathUtil_t183 + 0x210u, "host9:");
            }
            if (variant == 2)
                text(kData_Str_PathUtil_t183 + 0x50u, "a.b");
            (void)invoke<&Axl_PathUtilSelfTest_C04821>(w.env, false, kAddr_Axl_PathUtilSelfTest_C04821);
            const std::string out = w.out();
            GA2T_CHECK(w.env.preserved() && w.lastBreak() == 0u);
            if (variant == 2)
            {
                GA2T_CHECK(out.find("N file.c 516 bRet == FALSE|") != std::string::npos);
                GA2T_CHECK(out.find("Y file.c 516") == std::string::npos);
                continue;
            }
            std::string want;
            for (const Check &c : checks)
            {
                const std::string expected(reinterpret_cast<const char *>(mem(kData_Str_PathUtil_t183 + c.offset)));
                if (expected.rfind("bRet", 0) == 0)
                {
                    want += row("Y file.c %u %s%s|", c.line, expected.c_str(), "");
                    continue;
                }
                std::string built = expected;
                bool same = true;
                // The program's own check at line 565 fails: C04819 inserts a backslash behind "cdrom0:" when the path does not
                // start with a slash (sb 0x5c at dst + 7, zettai 0x2356a0), and the expected string there has none.
                if (c.line == 565u)
                {
                    built = "cdrom0:\\AAA\\B\\CCC.DDD;1";
                    same = false;
                }
                if (variant == 1 && (c.offset == 0xe0u || c.offset == 0x210u))
                {
                    built = c.offset == 0xe0u ? "/aaa/b/" : "host0:/aaa/b/ccc.ddd";
                    same = false;
                }
                const std::string &one = c.builtFirst ? built : expected, &two = c.builtFirst ? expected : built;
                want += row(same ? "y file.c %u %s %s|" : "n file.c %u %s %s|", c.line, one.c_str(), two.c_str());
            }
            GA2T_CHECK(out == want);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW183PathSelfTest);
}
GA2_END_DISC_NS

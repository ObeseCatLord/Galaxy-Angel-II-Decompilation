// Tests of the wave t35 natives, part c: script text tokenizer (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/field.h"
#include "test_support.h"

#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

        struct TokenCase
        {
            std::string text;
            int32_t start; // expected token start index, -1 for "none" (both outputs 0, return 0)
            int32_t end;
            int32_t ret;
        };

        void runTokenCase(const TokenCase &c, int line)
        {
            constexpr uint32_t kBuf = 0x00160100u, kOut = 0x00160000u;
            installArena();
            for (size_t i = 0; i < c.text.size(); ++i)
                at<uint8_t>(kBuf + static_cast<uint32_t>(i)) = static_cast<uint8_t>(c.text[i]);
            at<uint8_t>(kBuf + static_cast<uint32_t>(c.text.size())) = 0;
            at<uint32_t>(kOut) = 0xdeadbeefu;
            at<uint32_t>(kOut + 4) = 0xdeadbeefu;
            const gptr<char> r = Game_NextScriptToken_C04186(gptr<char>(kBuf), gptr<uint32_t>(kOut), gptr<uint32_t>(kOut + 4));
            if (c.start < 0)
            {
                check(r.addr == 0u && at<uint32_t>(kOut) == 0u && at<uint32_t>(kOut + 4) == 0u, "no token", GA2_DISC_NAME, line);
                return;
            }
            check(at<uint32_t>(kOut) == kBuf + static_cast<uint32_t>(c.start), "token start", GA2_DISC_NAME, line);
            check(at<uint32_t>(kOut + 4) == kBuf + static_cast<uint32_t>(c.end), "token end", GA2_DISC_NAME, line);
            check(r.addr == kBuf + static_cast<uint32_t>(c.ret), "return pointer", GA2_DISC_NAME, line);
        }
    } // namespace

    int runW35ScriptToken()
    {
        const int before = counters().failures;
        const TokenCase cases[] = {
            {"abc def", 0, 3, 3},
            {"  abc def", 2, 5, 5},
            {"\t \tx;y", 3, 4, 4},
            {"ab//c", 0, 2, 2},
            {"a/b c", 0, 3, 3},
            {"/x", 0, 2, 2},
            {"/", 0, 1, 1},
            {"ab\r", 0, 2, 2},
            {"ab\ncd", 0, 2, 2},
            {"ab\tcd", 0, 2, 2},
            {"a\"b c", 0, 3, 3},
            {"a;", 0, 1, 1},
            {"", -1, 0, 0},
            {"   ", -1, 0, 0},
            {"\r", -1, 0, 0},
            {"  \n abc", -1, 0, 0},
            {";abc", -1, 0, 0},
            {" //abc", -1, 0, 0},
            {"\"ab cd\" x", 1, 6, 7},
            {"  \"ab cd\" x", 3, 8, 9},
            {"\"\"", 1, 1, 2},
            {"\"abc\ndef\"", 1, 4, 4},
            {"\"abc\rdef\"", 1, 4, 4},
            {"\"abc", 1, 4, 4},
            {"\"a;b//c\" d", 1, 7, 8},
            {"\"\x81\x22x\" y", 1, 4, 5},    // the lead byte hides the quote byte behind it
            {"\"\xe0\x22\x22", 1, 3, 4},     // 0xe0 is a lead byte, then 0x22 is skipped, the next quote ends
            {"\"\xa0\x22z", 1, 2, 3},        // 0xa0 is not a lead byte: the quote ends the token
            {"\"\xfd\x22z", 1, 2, 3},        // 0xfd is not a lead byte
            {"\x81\x40 ab", 0, 2, 2},        // an unquoted token with a high byte
            {" \xff\xfe;", 1, 3, 3},
        };
        int line = 0;
        for (const TokenCase &c : cases)
            runTokenCase(c, 100 + line++);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35ScriptToken);
} // namespace tests
GA2_END_DISC_NS

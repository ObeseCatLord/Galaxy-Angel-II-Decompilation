// t151: art-free tests of the printf family: printf (C05648), vfprintf (C05685), __sbprintf (C05684) and _vfprintf_r (C05686).
// Output is observed through a string stream (flags 0x208: __sfvwrite copies into the buffer) and through a write function stub
// (unbuffered streams). Expected strings and counts follow the listing's rules; the number tables of dtoa are newlib's.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kReent151 = 0x00900000u, kOut151 = 0x00901000u, kFmt151 = 0x00902000u, kStr151 = 0x00903000u;
        constexpr uint32_t kList151 = 0x00904000u, kPoint151 = 0x00905000u, kCounts151 = 0x00906000u, kFreeTables = 0x00908000u;
        constexpr uint32_t kBuffer151 = 0x00910000u;
        constexpr uint32_t kWriter = 0x002bfe00u;

        struct Writes
        {
            std::vector<std::string> chunks;
            std::vector<uint32_t> cookies;
            int failAt = -1; // the call with this index returns 0
            std::string all() const
            {
                std::string s;
                for (const auto &c : chunks)
                    s += c;
                return s;
            }
        };
        Writes g_writes;

        void writeStub151(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t data = static_cast<uint32_t>(get(*ctx, 5u));
            const uint32_t length = static_cast<uint32_t>(get(*ctx, 6u));
            g_writes.cookies.push_back(static_cast<uint32_t>(get(*ctx, 4u)));
            const bool fail = static_cast<int>(g_writes.chunks.size()) == g_writes.failAt;
            g_writes.chunks.emplace_back(reinterpret_cast<const char *>(mem(data)), length);
            set(*ctx, 2u, fail ? 0u : length);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        uint32_t localeAddress()
        {
            constexpr uint32_t table[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
            return table[GA2_DISC];
        }
        uint32_t infinityAddress()
        {
            constexpr uint32_t table[]{0x4e55e0u, 0x5031b0u, 0x4e7280u, 0x511a20u, 0x504640u};
            return table[GA2_DISC];
        }

        void seedStrings()
        {
            std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
            std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
            std::memcpy(mem(kData_Str_Inf_t151), "Inf", 4u);
            std::memcpy(mem(kData_Str_NaN_t151), "NaN", 4u);
            std::memcpy(mem(kData_Str_HexLower_t151), "0123456789abcdef", 17u);
            std::memcpy(mem(kData_Str_Null_t151), "(null)", 7u);
            std::memcpy(mem(kData_Str_HexUpper_t151), "0123456789ABCDEF", 17u);
            std::memcpy(mem(kData_Str_Zero_t151), "0", 2u);
            std::memcpy(mem(kData_Str_Point_t151), ".", 2u);
            put32(kData_Word_MbCurMax_t151, 1u);
            put32(kData_Ptr_Reent_t151, kReent151);
            put32(localeAddress(), kPoint151);
            std::memcpy(mem(kPoint151), ".", 2u);
            // dtoa: its strings, the estimate constants, _pow5mult's 5 / 25 / 125, tens and bigtens
            const uint32_t inf = infinityAddress();
            std::memcpy(mem(inf), "Infinity", 9u);
            std::memcpy(mem(inf + 0x10u), "NaN", 4u);
            std::memcpy(mem(inf + 0x18u), "0", 2u);
            put64(inf + 0x20u, 0x3fd287a7636f4360ull);
            put64(inf + 0x28u, 0x3fc68a288b60c8b2ull);
            put64(inf + 0x30u, 0x3fd34413509f79fbull);
            put32(inf + 0xa0u, 5u);
            put32(inf + 0xa4u, 25u);
            put32(inf + 0xa8u, 125u);
            double p = 1.0;
            for (uint32_t i = 0; i < 25u; ++i, p *= 10.0)
                put64(inf + 0xb0u + 8u * i, strtodenv::bits(p));
            const double large[]{1e16, 1e32, 1e64, 1e128, 1e256};
            for (uint32_t i = 0; i < 5u; ++i)
                put64(inf + 0x178u + 8u * i, strtodenv::bits(large[i]));
            strtodenv::seedDivisionTables();
        }

        // A FILE: flags +0xc, file +0xe, cursor +0, room +8, buffer +0x10 / +0x14, cookie +0x1c, write +0x24, reent +0x54.
        void makeStream(uint32_t stream, uint16_t flags, int16_t file, uint32_t buffer = kBuffer151)
        {
            std::memset(mem(stream), 0, 0x60u);
            put32(stream, buffer);
            put32(stream + 8u, 0x4000u);
            put16(stream + 0xcu, flags);
            put16(stream + 0xeu, static_cast<uint16_t>(file));
            put32(stream + 0x10u, buffer);
            put32(stream + 0x14u, 0x4000u);
            put32(stream + 0x1cu, 0x00abc000u);
            put32(stream + 0x24u, kWriter);
        }

        struct World
        {
            Env env;
            PS2Runtime::RecompiledFunction oldWriter{};
            bool ok = false;
            World()
            {
                if (!env.ok)
                    return;
                auto &runtime = env.scope.runtime;
                oldWriter = runtime.hasFunction(kWriter) ? runtime.lookupFunction(kWriter) : PS2Runtime::RecompiledFunction{};
                ok = runtime.registerFunction(kWriter, &writeStub151);
                seedStrings();
                std::memset(mem(kReent151), 0, 0x100u);
                put32(kReent151 + 8u, kOut151);
                put32(kReent151 + 0x38u, 1u);
                strtodenv::seedFreeLists(kReent151, kFreeTables);
                std::memset(mem(kBuffer151), 0, 0x4000u);
                makeStream(kOut151, 0x208u, 1);
                std::memcpy(mem(kStr151), "hello", 6u);
                g_writes = Writes{};
                env.prepare();
            }
            ~World()
            {
                if (env.scope.ready)
                    env.scope.runtime.registerFunction(kWriter, oldWriter);
            }
            std::string buffered() const
            {
                const uint32_t end = get32(kOut151);
                return std::string(reinterpret_cast<const char *>(mem(kBuffer151)), end - kBuffer151);
            }
        };

        struct Args
        {
            uint64_t v[7]{};
        };

        uint64_t D(double d) { return strtodenv::bits(d); }
        uint64_t S(int64_t v) { return static_cast<uint64_t>(v); }

        struct Case
        {
            const char *format;
            std::vector<uint64_t> args;
            std::string expected;
        };

        void setList(const std::vector<uint64_t> &args)
        {
            std::memset(mem(kList151), 0, 0x200u);
            for (size_t i = 0; i < args.size(); ++i)
                put64(kList151 + 8u * static_cast<uint32_t>(i), args[i]);
        }

        // Each case through vfprintf into the string stream, as a guest entry and as a C++ call.
        int runCases(const std::vector<Case> &cases)
        {
            const int before = counters().failures;
            for (const bool guest : {true, false})
                for (const Case &c : cases)
                {
                    World w;
                    GA2T_CHECK(w.ok);
                    if (!w.ok)
                        break;
                    std::memcpy(mem(kFmt151), c.format, std::strlen(c.format) + 1u);
                    setList(c.args);
                    const uint64_t got = invoke<&Libc_vfprintf>(w.env, guest, kAddr_Libc_vfprintf, gptr<void>(kOut151),
                                                                 gptr<const char>(kFmt151), gptr<void>(kList151));
                    const std::string out = w.buffered();
                    const bool good = out == c.expected && static_cast<int32_t>(got) == static_cast<int32_t>(c.expected.size());
                    if (!good)
                        std::printf("t151 '%s' (%s): got '%s' (%d), expected '%s'\n", c.format, guest ? "guest" : "c++", out.c_str(),
                                    static_cast<int32_t>(got), c.expected.c_str());
                    GA2T_CHECK(good);
                    GA2T_CHECK(!guest || w.env.preserved());
                    GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
                    GA2T_CHECK(get32(kOut151 + 0x54u) == kReent151);
                }
            return counters().failures - before;
        }
    }

    int runW151Text()
    {
        const std::string long17(17u, ' '), long40(40u, '0');
        return runCases({
            {"", {}, ""},
            {"plain text", {}, "plain text"},
            {"a%%b", {}, "a%b"},
            {"%5%|", {}, "    %|"},
            {"%c%c|", {'A', 0x142u}, "AB|"},
            {"%3c|%-3c|%05c|", {'A', 'B', 'C'}, "  A|B  |0000C|"},
            {"%s|", {kStr151}, "hello|"},
            {"%.2s|%.9s|%.0s|", {kStr151, kStr151, kStr151}, "he|hello||"},
            {"%8s|%-8s|%08s|", {kStr151, kStr151, kStr151}, "   hello|hello   |000hello|"},
            {"%s|%.3s|", {0u, 0u}, "(null)|(nu|"},
            {"%.*s|%.*s|", {S(3), kStr151, S(-5), kStr151}, "hel|hello|"},
            {"abc%", {}, "abc"},
            {"abc%-5", {}, "abc"},
            {"%k|%z|%y", {}, "k|z|y"},
            {"%\xff|", {}, "\xff|"},
            {"%17s|", {0u}, std::string(11u, ' ') + "(null)|"},
            {"%23s|", {0u}, long17 + "(null)|"},
            {"%040d|", {0u}, long40 + "|"},
        });
    }
    GA2T_REGISTER(runW151Text);

    int runW151Integers()
    {
        return runCases({
            {"%d|%i|%d", {42u, S(-5), 0u}, "42|-5|0"},
            {"%d", {0x80000000u}, "-2147483648"},
            {"%d", {0x1234567800000007ull}, "7"},
            {"% d|% d|%+d|%+d", {42u, S(-42), 42u, S(-42)}, " 42|-42|+42|-42"},
            {"%+ d|% +d", {1u, 2u}, "+1|+2"},
            {"%5d|%-5d|%05d|%-05d|", {42u, 42u, S(-42), S(-42)}, "   42|42   |-0042|-42  |"},
            {"%+06d", {42u}, "+00042"},
            {"%.5d|%8.3d|%08.3d|%-8.3d|", {42u, 42u, 42u, S(-42)}, "00042|     042|     042|-042    |"},
            {"%.0d|%5.0d|%+.0d|% .0d|", {0u, 0u, 0u, 0u}, "|     |+| |"},
            {"%.0d|%.d", {7u, 0u}, "7|"},
            {"%*d|%-*d|%*d|", {S(5), 1u, S(4), 2u, S(-4), 3u}, "    1|2   |3   |"},
            {"%.*d|%.*d|%.*d", {S(3), 7u, S(-1), 8u, S(-9), 9u}, "007|8|9"},
            {"%6.-d|", {42u}, "42    |"},
            {"%.x|", {255u}, "ff|"},
            {"%12.3d|", {S(-7)}, "        -007|"},
            {"%ld|%lu|%D", {S(-5000000000ll), ~0ull, 1ull << 40}, "-5000000000|18446744073709551615|1099511627776"},
            {"%ld", {0x8000000000000000ull}, "-9223372036854775808"},
            {"%lld|%qd|%llu", {0x100000005ull, 0x2ffffffffull, 0x1fffffffeull}, "5|-1|4294967294"},
            {"%hd|%hu|%hx|%ho", {0x1ffffu, 0x1ffffu, 0x1abcdu, 0x10008u}, "-1|65535|abcd|10"},
            {"%hhd", {0x10081u}, "129"},
            {"%u|%U", {S(-1), 0x123456789ull}, "4294967295|4886718345"},
            {"%o|%#o|%#o|%#.0o|%O", {8u, 8u, 0u, 0u, 1ull << 33}, "10|010|0||100000000000"},
            {"%lo", {~0ull}, "1777777777777777777777"},
            {"%#8o|%-#8o|", {8u, 8u}, "     010|010     |"},
            {"%x|%X|%#x|%#X|%#x", {0xbeefu, 0xbeefu, 0xbeefu, 0xbeefu, 0u}, "beef|BEEF|0xbeef|0XBEEF|0"},
            {"%#08x|%#-8x|%#8x|", {0xbeu, 0xbeu, 0xbeu}, "0x0000be|0xbe    |    0xbe|"},
            {"%#.4x", {0xau}, "0x000a"},
            {"%x|%lx", {S(-1), ~0ull}, "ffffffff|ffffffffffffffff"},
            {"%p|%p|%p", {0x1234u, 0x80001000u, 0u}, "0x1234|0xffffffff80001000|0x0"},
            {"%10p|", {0xabcu}, "     0xabc|"},
            {"%Ld|%L5d|", {3u, 4u}, "3|    4|"},
            {"%.3ld", {5u}, "005"},
        });
    }
    GA2T_REGISTER(runW151Integers);

    int runW151Floats()
    {
        const double inf = __builtin_inf();
        const uint64_t nan = 0x7ff8000000000000ull;
        return runCases({
            {"%f|%f|%f", {D(1.5), D(-1.5), D(0.0)}, "1.500000|-1.500000|0.000000"},
            {"%.2f|%.3f|%+.1f", {D(1234.5), D(0.25), D(100.0)}, "1234.50|0.250|+100.0"},
            {"%.0f|%.0f|%#.0f|%.0f|%#.0f", {D(2.5), D(3.0), D(2.0), D(0.0), D(0.0)}, "2|3|2.|0|0."},
            {"%10.2f|%010.2f|%-10.2f|", {D(-2.5), D(-2.5), D(-2.5)}, "     -2.50|-000002.50|-2.50     |"},
            {"%f|%.10f", {D(0.0001220703125), D(0.0001220703125)}, "0.000122|0.0001220703"},
            {"%.2f", {D(0.0001220703125)}, "0.00"},
            {"%.20f", {D(0.5)}, "0.50000000000000000000"},
            {"%Lf", {D(1.0)}, "1.000000"},
            {"%e|%.2E|%.0e|%#.0e", {D(1234.5), D(-0.25), D(3.0), D(3.0)}, "1.234500e+03|-2.50E-01|3e+00|3.e+00"},
            {"%e|%.0e|%#.0e", {D(0.0), D(0.0), D(0.0)}, "0.000000e+00|0e+00|0.e+00"},
            {"%.1e|%14.3e|", {D(1e100), D(-1.5)}, "1.0e+100|    -1.500e+00|"},
            {"%g|%g|%g|%g|%g", {D(1234.5), D(100.0), D(1e10), D(0.5), D(0.0)}, "1234.5|100|1e+10|0.5|0"},
            {"%g|%g", {D(0.0001220703125), D(0.00006103515625)}, "0.00012207|6.10352e-05"},
            {"%#g|%.0g|%G|%.3g|%.3G", {D(1.5), D(3.0), D(1e10), D(1234.5), D(1234.5)}, "1.50000|3|1E+10|1.23e+03|1.23E+03"},
            {"%g|%#.3g", {D(123456.0), D(0.0)}, "123456|0.00"},
            {"%#g", {D(100000.0)}, "100000."},
            {"%f|%f|%+f|%5f|%05f|", {D(inf), D(-inf), D(inf), D(inf), D(inf)}, "Inf|-Inf|+Inf|  Inf|00Inf|"},
            {"%f|%e|%g|%-5G|", {nan, nan, nan, nan}, "NaN|NaN|NaN|NaN  |"},
        });
    }
    GA2T_REGISTER(runW151Floats);

    int runW151Counts()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.ok);
            if (!w.ok)
                break;
            std::memset(mem(kCounts151), 0xaa, 0x40u);
            const char format[] = "ab%ncd%hn%s%ln|%lnx";
            std::memcpy(mem(kFmt151), format, sizeof format);
            setList({kCounts151, kCounts151 + 8u, kStr151, kCounts151 + 0x10u, kCounts151 + 0x18u});
            const uint64_t got = invoke<&Libc_vfprintf>(w.env, guest, kAddr_Libc_vfprintf, gptr<void>(kOut151),
                                                         gptr<const char>(kFmt151), gptr<void>(kList151));
            GA2T_CHECK(w.buffered() == "abcdhello|x" && got == 11u);
            GA2T_CHECK(get32(kCounts151) == 2u && get32(kCounts151 + 4u) == 0xaaaaaaaau);
            GA2T_CHECK(get16(kCounts151 + 8u) == 4u && get16(kCounts151 + 10u) == 0xaaaau);
            GA2T_CHECK(get64(kCounts151 + 0x10u) == 9u && get64(kCounts151 + 0x18u) == 10u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW151Counts);

    // printf: the variadic registers through both entries, the stdout stream and its reent.
    int runW151Printf()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            World w;
            GA2T_CHECK(w.ok);
            if (!w.ok)
                break;
            const char format[] = "%d %s %x %ld %c %u %d";
            std::memcpy(mem(kFmt151), format, sizeof format);
            const uint64_t got = invoke<&Libc_printf>(w.env, guest, kAddr_Libc_printf, gptr<const char>(kFmt151), S(-1),
                                                       uint64_t{kStr151}, uint64_t{0xabc}, uint64_t{1} << 33, uint64_t{'z'},
                                                       uint64_t{9}, S(-8), 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f);
            const std::string expected = "-1 hello abc 8589934592 z 9 -8";
            GA2T_CHECK(w.buffered() == expected && static_cast<int32_t>(got) == static_cast<int32_t>(expected.size()));
            GA2T_CHECK(!guest || w.env.preserved());
            GA2T_CHECK(get32(kOut151 + 0x54u) == kReent151);
            // the 0x70 byte frame below the caller's sp: ra, the floats at +0x18, the argument registers at +0x38
            const uint32_t frame = kStack - 0x70u;
            GA2T_CHECK(!guest || ::ga2::load<uint64_t>(frame) == kReturn);
            for (uint32_t i = 0; i < 8u; ++i)
                GA2T_CHECK(::ga2::load<float>(frame + 0x18u + 4u * i) == static_cast<float>(i + 1u));
            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x38u) == S(-1) && ::ga2::load<uint64_t>(frame + 0x68u) == S(-8));
            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x48u) == 0xabcu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW151Printf);

    namespace
    {
        int32_t print151(World &w, bool guest, const char *format, const std::vector<uint64_t> &args, uint32_t stream = kOut151)
        {
            std::memcpy(mem(kFmt151), format, std::strlen(format) + 1u);
            setList(args);
            return static_cast<int32_t>(invoke<&Libc_vfprintf>(w.env, guest, kAddr_Libc_vfprintf, gptr<void>(stream),
                                                                gptr<const char>(kFmt151), gptr<void>(kList151)));
        }
    }

    // Unbuffered streams without a file number write each iovec: the segmentation of the pads, the 8 entry uio and failures.
    int runW151Unbuffered()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            {
                World w;
                GA2T_CHECK(w.ok);
                if (!w.ok)
                    break;
                makeStream(kOut151, 0x0au, -1);
                GA2T_CHECK(print151(w, guest, "a=%+05d;%-#6x|%.3d", {42u, 0x1fu, 7u}) == 18);
                const std::vector<std::string> expected3{"a=", "+", "00", "42", ";", "0x", "1f", "  ", "|", "00", "7"};
                GA2T_CHECK(g_writes.all() == "a=+0042;0x1f  |007");
                GA2T_CHECK(g_writes.chunks == expected3);
                GA2T_CHECK(!g_writes.cookies.empty() && g_writes.cookies[0] == 0x00abc000u);
                GA2T_CHECK((get16(kOut151 + 0xcu) & 0x40u) == 0u);
            }
            {
                // 100 blanks of padding are 16 byte pieces, the uio being flushed every 8
                World w;
                makeStream(kOut151, 0x0au, -1);
                GA2T_CHECK(print151(w, guest, "%150s|%.20d", {kStr151, 5u}) == 171);
                std::vector<std::string> expected(9u, std::string(16u, ' '));
                expected.push_back(" ");
                expected.push_back("hello");
                expected.push_back("|");
                expected.push_back(std::string(16u, '0'));
                expected.push_back("000");
                expected.push_back("5");
                GA2T_CHECK(g_writes.chunks == expected);
            }
            {
                // the float pieces
                World w;
                makeStream(kOut151, 0x0au, -1);
                GA2T_CHECK(print151(w, guest, "%.3f|%e|%g", {D(12.5), D(-2.5), D(0.001953125)}) == 31);
                const std::vector<std::string> expected{"12", ".", "500", "|", "-", "2.", "500000", "e+00", "|",
                                                        "0", ".", "00", "195312"};
                GA2T_CHECK(g_writes.all() == "12.500|-2.500000e+00|0.00195312");
                GA2T_CHECK(g_writes.chunks == expected);
            }
            {
                // the first write fails: -1 and the error bit; nothing more is written
                World w;
                makeStream(kOut151, 0x0au, -1);
                g_writes.failAt = 0;
                GA2T_CHECK(print151(w, guest, "ab%dcd", {1u}) == -1);
                GA2T_CHECK(g_writes.chunks.size() == 1u);
                GA2T_CHECK((get16(kOut151 + 0xcu) & 0x40u) != 0u);
            }
            {
                // a flush of a full uio fails inside a pad
                World w;
                makeStream(kOut151, 0x0au, -1);
                g_writes.failAt = 2;
                GA2T_CHECK(print151(w, guest, "%200s", {kStr151}) == -1);
                GA2T_CHECK(g_writes.chunks.size() == 3u);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW151Unbuffered);

    // Unbuffered streams with a file number go through __sbprintf's buffered copy.
    int runW151Sbprintf()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            {
                World w;
                GA2T_CHECK(w.ok);
                if (!w.ok)
                    break;
                makeStream(kOut151, 0x0au, 2);
                const std::vector<uint8_t> image(mem(kOut151), mem(kOut151) + 0x60u);
                GA2T_CHECK(print151(w, guest, "n=%d [%s]", {S(-3), kStr151}) == 12);
                GA2T_CHECK(g_writes.chunks == std::vector<std::string>{"n=-3 [hello]"});
                GA2T_CHECK(g_writes.cookies == std::vector<uint32_t>{0x00abc000u});
                // the stream itself is untouched but for the reent it already got
                std::vector<uint8_t> now(mem(kOut151), mem(kOut151) + 0x60u);
                std::memcpy(now.data() + 0x54u, image.data() + 0x54u, 4u);
                GA2T_CHECK(now == image);
                GA2T_CHECK(!guest || w.env.preserved());
            }
            {
                // longer than the 0x400 byte buffer
                World w;
                makeStream(kOut151, 0x0au, 0);
                GA2T_CHECK(print151(w, guest, "%1500s|", {kStr151}) == 1501);
                GA2T_CHECK(g_writes.all() == std::string(1495u, ' ') + "hello|");
                GA2T_CHECK(g_writes.chunks.size() == 2u && g_writes.chunks[0].size() == 0x400u);
            }
            {
                // the flush fails: -1, and the copy's error bit reaches the stream
                World w;
                makeStream(kOut151, 0x0au, 3);
                g_writes.failAt = 0;
                GA2T_CHECK(print151(w, guest, "xy", {}) == -1);
                GA2T_CHECK(get16(kOut151 + 0xcu) == (0x0au | 0x40u));
            }
            {
                // __sbprintf itself: its frame and the copy it built
                World w;
                makeStream(kOut151, 0x0au, 4);
                put32(kOut151 + 0x54u, kReent151);
                std::memcpy(mem(kFmt151), "q%d", 4u);
                setList({7u});
                const uint64_t got = invoke<&Libc___sbprintf>(w.env, guest, kAddr_Libc___sbprintf, gptr<void>(kOut151),
                                                               gptr<const char>(kFmt151), gptr<void>(kList151));
                GA2T_CHECK(got == 2u && g_writes.all() == "q7");
                const uint32_t frame = kStack - 0x480u;
                GA2T_CHECK(get16(frame + 0xcu) == 0x08u && get16(frame + 0xeu) == 4u);
                GA2T_CHECK(get32(frame + 0x10u) == frame + 0x60u && get32(frame + 0x14u) == 0x400u);
                GA2T_CHECK(get32(frame + 0x54u) == kReent151 && get32(frame + 0x24u) == kWriter);
                GA2T_CHECK(!guest || (w.env.preserved() && ::ga2::load<uint64_t>(frame + 0x470u) == kReturn));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW151Sbprintf);

    int runW151Streams()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            {
                // not writable: the setup fails
                World w;
                GA2T_CHECK(w.ok);
                if (!w.ok)
                    break;
                makeStream(kOut151, 0u, 1);
                GA2T_CHECK(print151(w, guest, "abc", {}) == -1);
                GA2T_CHECK(w.buffered().empty() && g_writes.chunks.empty());
                GA2T_CHECK(!guest || w.env.preserved());
            }
            {
                // a read/write stream is switched to writing by the setup
                World w;
                makeStream(kOut151, 0x210u, 1);
                GA2T_CHECK(print151(w, guest, "ab%d", {3u}) == 3);
                GA2T_CHECK((get16(kOut151 + 0xcu) & 8u) != 0u);
            }
            {
                // the error bit already set: the text is written, the result is -1
                World w;
                makeStream(kOut151, 0x248u, 1);
                GA2T_CHECK(print151(w, guest, "ab", {}) == -1);
                GA2T_CHECK(w.buffered() == "ab");
            }
            {
                // vfprintf keeps a reent the stream has, and calls _vfprintf_r with it
                World w;
                constexpr uint32_t other = 0x00907000u;
                std::memset(mem(other), 0, 0x100u);
                put32(other + 0x38u, 1u);
                put32(kOut151 + 0x54u, other);
                GA2T_CHECK(print151(w, guest, "ok", {}) == 2);
                GA2T_CHECK(get32(kOut151 + 0x54u) == other && w.buffered() == "ok");
            }
            {
                // a reent that is not set up yet: vfprintf runs __sinit first
                World w;
                put32(kReent151 + 0x38u, 0u);
                GA2T_CHECK(print151(w, guest, "up", {}) == 2);
                GA2T_CHECK(get32(kReent151 + 0x38u) == 1u && get32(kReent151 + 0x1e0u) == kReent151 + 0x1e4u);
                GA2T_CHECK(w.buffered() == "up");
            }
            {
                // mbtowc fails (limit 0): the format ends at once
                World w;
                put32(kData_Word_MbCurMax_t151, 0u);
                GA2T_CHECK(print151(w, guest, "never", {}) == 0);
                GA2T_CHECK(w.buffered().empty());
            }
            {
                // _vfprintf_r itself
                World w;
                std::memcpy(mem(kFmt151), "r=%d", 5u);
                setList({9u});
                const uint64_t got = invoke<&Libc__vfprintf_r>(w.env, guest, kAddr_Libc__vfprintf_r, gptr<void>(kReent151),
                                                                gptr<void>(kOut151), gptr<const char>(kFmt151), gptr<void>(kList151));
                GA2T_CHECK(got == 3u && w.buffered() == "r=9");
                GA2T_CHECK(!guest || w.env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW151Streams);
}
GA2_END_DISC_NS

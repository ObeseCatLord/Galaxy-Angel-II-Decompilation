// Art-free tests of the sound queue natives of wave t93 (compiled once per disc): SOUND_AddString C04332, SOUND_AddLongData C04333,
// SOUND_AddMultiChannelPitch C04392 and the staffroll constant retry C04373. The failure paths call the Deci2 buffered diagnostic
// printer (C05848), which runs for real on a sparse function table with its output callback replaced by a recorder (the setup of
// tests/w_t88_print_tests.cpp); what a native prints is the text the recorder collects, one terminated line per printer call. The
// per-disc addresses are the generated t93 header's; tools/audit_fn.py and a scan of every listing (lui/addiu/ori/lw/sw
// operands) checked them against each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t93.h"
#include "w_t93_literals.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;

    namespace
    {
        constexpr uint32_t kStack = 0x01fc0000u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kEmit = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
        const char *const kTextAddString = "Error: SOUND_AddString\n";
        const char *const kTextAddLong = "Error: SOUND_AddLongData\n";
        const char *const kTextFull = "RPC buffer full. Call SOUND_FlushIOPCommand\n";
        const char *const kTextPitch = ">>>>> ERROR: SOUND_AddMultiChannelPitch\n";
        const char *const kTextNotInit = "SOUND_InitMultiChannelPitch not called\n";
        const char *const kTextRange = "SPU channel %d out of range (must be 0-47\n";

        // the data of C04373's callee (Unknown_CopyStaffrollConstants_C04388, the per-disc fixed record)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kD4Source = 0x002cec40u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kD4Source = 0x002eb240u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kD4Source = 0x002d0740u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kD4Source = 0x002f9340u;
#else
        constexpr uint32_t kD4Source = 0x002ec300u;
#endif

        std::vector<uint32_t> g_chars;

        // The formatter's output callback: records the character (a2), returns 1.
        void recordChar(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_chars.push_back(static_cast<uint32_t>(get(*ctx, 6u)) & 0xffu);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void seedFormatTable()
        {
            const uint32_t base = kFormatTables[GA2_DISC];
            for (unsigned index = 0u; index < 89u; ++index)
                put32(base + index * 4u, kFormatter + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    put32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        // A runtime with the printer's callees registered; restores them and the native call environment afterwards.
        struct PrinterRig
        {
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context *ctx = nullptr;
            RuntimeScope *scope = nullptr;
            PS2Runtime::RecompiledFunction oldFormatter{}, oldEmit{}, oldProbe{};
            bool ready = false;

            PrinterRig()
            {
                installArena();
                ctx = &installContext();
                scope = new RuntimeScope(*ctx);
                ready = scope->ready;
                if (!ready)
                    return;
                PS2Runtime &runtime = scope->runtime;
                const auto previous = [&](uint32_t address) {
                    return runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{};
                };
                oldFormatter = previous(kFormatter);
                oldEmit = previous(kEmit);
                oldProbe = previous(kFormatter + 0x59cu);
                GA2T_CHECK(runtime.registerFunction(kFormatter + 0x59cu, &recordChar));
                GA2T_CHECK(runtime.registerFunction(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
                GA2T_CHECK(runtime.registerFunction(kEmit, &recordChar));
                seedFormatTable();
            }
            ~PrinterRig()
            {
                if (ready)
                {
                    PS2Runtime &runtime = scope->runtime;
                    runtime.registerFunction(kFormatter, oldFormatter);
                    runtime.registerFunction(kEmit, oldEmit);
                    runtime.registerFunction(kFormatter + 0x59cu, oldProbe);
                }
                delete scope;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
            }
            // Registers as a C++ call from a function body: a valid stack, a return address, no entry pc.
            void prepare()
            {
                g_chars.clear();
                ctx->cop0_status |= kEie;
                for (unsigned reg = 1u; reg < 32u; ++reg)
                    set(*ctx, reg, 0x4b5a690000000000ull + reg);
                set(*ctx, 29u, kStack);
                set(*ctx, 31u, 0x00401230u);
                ctx->pc = 0x00400100u;
                ctx->branch_pc = 0x123450u;
                ctx->in_delay_slot = false;
                const auto text = [&](uint32_t address, const char *chars) { std::memcpy(mem(address), chars, std::strlen(chars) + 1u); };
                text(kData_Str_2e6b88_t93, kTextAddString);
                text(kData_Str_2e6b68_t93, kTextAddLong);
                text(kData_Str_2e6b38_t93, kTextFull);
                text(kData_Str_2e7e60_t93, kTextPitch);
                text(kData_Str_2e7e90_t93, kTextNotInit);
                text(kData_Str_2e7eb8_t93, kTextRange);
            }
        };

        // What the printer collects for the given texts: the characters of each, then a terminator.
        std::vector<uint32_t> printed(std::initializer_list<std::string> texts)
        {
            std::vector<uint32_t> want;
            for (const std::string &text : texts)
            {
                for (const char c : text)
                    want.push_back(static_cast<uint8_t>(c));
                want.push_back(0u);
            }
            return want;
        }

        std::vector<uint8_t> snapshot(uint32_t address, uint32_t size)
        {
            return std::vector<uint8_t>(mem(address), mem(address) + size);
        }
        void putHalf(uint32_t address, uint16_t value) { std::memcpy(mem(address), &value, 2); }
        uint32_t getHalf(uint32_t address)
        {
            uint16_t value;
            std::memcpy(&value, mem(address), 2);
            return value;
        }
        constexpr uint32_t kBufferWindow = 0x400u;
        // The window around the RPC buffer the natives may touch: 0x100 bytes below it, kBufferWindow above.
        constexpr uint32_t kWindowBase = kData_Buf_7ec200_t93 - 0x100u;
    }

    // ------------------------------------------------------------------------------------------------ C04332
    int runW93SoundAddString()
    {
        const int before = counters().failures;
        PrinterRig rig;
        GA2T_CHECK(rig.ready);
        if (!rig.ready)
            return counters().failures - before;
        struct Case
        {
            uint16_t flag;       // the halfword full flag; exactly 1 prints the error pair
            uint32_t index;      // the fill index word (halfwords)
            std::string text;
        };
        const Case cases[] = {
            {0, 0, ""}, {0, 0, "a"}, {0, 3, "ab"}, {0, 0x10, "abc"}, {0, 0, "abcdefg"}, {2, 5, "hello!"},
            {0x8001, 7, "xyz"}, {0xFFFF, 1, "q"}, {0, 0xFFFFFFFDu, "back"}, {0x0100, 2, "Sound"},
            {1, 0, "full"}, {1, 9, ""}, {1, 0xFFFFFFF0u, "long text that is not stored"},
        };
        for (const Case &c : cases)
        {
            rig.prepare();
            std::memset(mem(kWindowBase), 0x5A, kBufferWindow);
            const uint32_t source = 0x00900000u;
            std::memcpy(mem(source), c.text.c_str(), c.text.size() + 1u);
            // the halfword flag sits in a word whose other half is noise
            put32(kData_Half_2ce120_t93 & ~3u, 0xA5A50000u | 0u);
            putHalf(kData_Half_2ce120_t93, c.flag);
            put32(kData_Word_2ce3e0_t93, c.index);
            const auto image = snapshot(kWindowBase, kBufferWindow);
            const int32_t got = Common_SoundAddString_C04332(gptr<const char>(source));
            if (c.flag == 1u)
            {
                GA2T_CHECK(got == 0);
                GA2T_CHECK(g_chars == printed({kTextAddString, kTextFull}));
                GA2T_CHECK(snapshot(kWindowBase, kBufferWindow) == image);
                GA2T_CHECK(get32(kData_Word_2ce3e0_t93) == c.index);
            }
            else
            {
                const int32_t words = static_cast<int32_t>(c.text.size() + 2u) / 2;
                GA2T_CHECK(got == words);
                GA2T_CHECK(g_chars.empty());
                auto expect = image;
                const uint32_t at = kData_Buf_7ec200_t93 + c.index * 2u - kWindowBase;
                for (size_t i = 0; i <= c.text.size(); ++i)
                    if (at + i < expect.size())
                        expect[at + i] = static_cast<uint8_t>(i < c.text.size() ? c.text[i] : 0);
                GA2T_CHECK(snapshot(kWindowBase, kBufferWindow) == expect);
                GA2T_CHECK(get32(kData_Word_2ce3e0_t93) == c.index + static_cast<uint32_t>(words));
            }
            GA2T_CHECK(getHalf(kData_Half_2ce120_t93) == c.flag);
            GA2T_CHECK(std::memcmp(mem(source), c.text.c_str(), c.text.size() + 1u) == 0);
            GA2T_CHECK((rig.ctx->cop0_status & kEie) != 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93SoundAddString);

    // ------------------------------------------------------------------------------------------------ C04333
    int runW93SoundAddLongData()
    {
        const int before = counters().failures;
        PrinterRig rig;
        GA2T_CHECK(rig.ready);
        if (!rig.ready)
            return counters().failures - before;
        const uint64_t values[] = {0u, 0x12345678u, 0xFFFFFFFFu, 0x80000000u, 0x00010002u, 0xAABBCCDD89ABCDEFull, 0x0000000100000000ull,
                                   0xFFFFFFFF7FFF8000ull};
        const uint32_t indices[] = {0u, 7u, 0xFFFFFFFDu, 0x100u};
        for (const uint16_t flag : {uint16_t{0}, uint16_t{1}, uint16_t{0xFFFF}, uint16_t{0x8001}})
            for (const uint32_t index : indices)
                for (const uint64_t value : values)
                {
                    rig.prepare();
                    std::memset(mem(kWindowBase), 0x5A, kBufferWindow);
                    putHalf(kData_Half_2ce120_t93, flag);
                    put32(kData_Word_2ce3e0_t93, index);
                    const auto image = snapshot(kWindowBase, kBufferWindow);
                    const int64_t got = Common_SoundAddLongData_C04333(value);
                    if (flag == 1u)
                    {
                        GA2T_CHECK(g_chars == printed({kTextAddLong, kTextFull}));
                        GA2T_CHECK(snapshot(kWindowBase, kBufferWindow) == image);
                        GA2T_CHECK(get32(kData_Word_2ce3e0_t93) == index);
                        // the result is the second printer call's (a tail jump)
                        g_chars.clear();
                        const uint32_t high = static_cast<uint32_t>(value) >> 16;
                        const int64_t printerResult = Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6b38_t93), 1u, 0u, value, high, 0u, 0u, 0u);
                        GA2T_CHECK(got == printerResult);
                    }
                    else
                    {
                        GA2T_CHECK(g_chars.empty());
                        auto expect = image;
                        const uint32_t first = kData_Buf_7ec200_t93 + index * 2u - kWindowBase;
                        const uint16_t high = static_cast<uint16_t>(static_cast<uint32_t>(value) >> 16);
                        const uint16_t low = static_cast<uint16_t>(value);
                        if (first + 4u <= expect.size())
                        {
                            std::memcpy(&expect[first], &high, 2);
                            std::memcpy(&expect[first + 2u], &low, 2);
                        }
                        GA2T_CHECK(snapshot(kWindowBase, kBufferWindow) == expect);
                        GA2T_CHECK(get32(kData_Word_2ce3e0_t93) == index + 2u);
                        GA2T_CHECK(got == static_cast<int64_t>(static_cast<int32_t>(index + 2u)));
                    }
                    GA2T_CHECK((rig.ctx->cop0_status & kEie) != 0u);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93SoundAddLongData);

    // ------------------------------------------------------------------------------------------------ C04392
    int runW93SoundAddMultiChannelPitch()
    {
        const int before = counters().failures;
        PrinterRig rig;
        GA2T_CHECK(rig.ready);
        if (!rig.ready)
            return counters().failures - before;
        const uint64_t channels[] = {0u, 1u, 5u, 0x17u, 0x18u, 0x19u, 0x2Fu, 0x30u, 0x31u, 0x100u, 0x80000000u,
                                     0x100000005ull, 0x1000000018ull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFF00000001ull};
        for (const uint32_t flag : {1u, 0u, 2u, 0xFFFFFFFFu, 0x80000001u})
            for (const uint64_t channel : channels)
            {
                rig.prepare();
                put32(kData_Word_2cdc28_t93, flag);
                put32(kData_Word_2cdc1c_t93, 0x01000100u);
                put32(kData_Word_2cdc20_t93, 0x00800001u);
                const int32_t got = Common_SoundAddMultiChannelPitch_C04392(channel);
                uint32_t low = 0x01000100u, highWord = 0x00800001u;
                if (flag != 1u)
                {
                    GA2T_CHECK(got == -1);
                    GA2T_CHECK(g_chars == printed({kTextPitch, kTextNotInit}));
                }
                else if (channel >= 0x30u)
                {
                    GA2T_CHECK(got == -1);
                    GA2T_CHECK(g_chars == printed({kTextPitch, "SPU channel " + std::to_string(static_cast<int32_t>(channel)) +
                                                                 " out of range (must be 0-47\n"}));
                }
                else
                {
                    GA2T_CHECK(got == 0);
                    GA2T_CHECK(g_chars.empty());
                    if (channel < 0x18u)
                        low |= 1u << channel;
                    else
                        highWord |= 1u << (channel - 0x18u);
                }
                GA2T_CHECK(get32(kData_Word_2cdc1c_t93) == low);
                GA2T_CHECK(get32(kData_Word_2cdc20_t93) == highWord);
                GA2T_CHECK(get32(kData_Word_2cdc28_t93) == flag);
                GA2T_CHECK((rig.ctx->cop0_status & kEie) != 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93SoundAddMultiChannelPitch);

    // ------------------------------------------------------------------------------------------------ C04373
    // The callee (C04388) never touches the retry byte, so the loop runs once whatever the byte was; the byte is cleared first
    // only on the gate-zero path.
    int runW93RetryCopyStaffrollConstants()
    {
        const int before = counters().failures;
        const auto oldCtx = ::ga2::g_env.ctx;
        const auto oldRdram = ::ga2::g_env.rdram;
        for (const uint32_t gate : {0u, 1u, 0x80000000u, 0xFFFFFFFFu, 0x100u})
            for (const uint8_t byte : {uint8_t{0}, uint8_t{1}, uint8_t{2}, uint8_t{0x7F}, uint8_t{0x80}, uint8_t{0xFF}})
            {
                installArena();
                installContext();
                const uint32_t dest = 0x00900000u;
                for (uint32_t off = 0; off <= 0x28; off += 4)
                    put32(kD4Source + off, 0xa5000000u | off);
                std::memset(mem(dest), 0x33, 0x40);
                put32(kData_Word_2ce3f0_t93, gate);
                *mem(kData_Byte_2ce3f4_t93) = byte;
                const int32_t got = Unknown_RetryCopyStaffrollConstants_C04373(gptr<void>(dest));
                GA2T_CHECK(got == static_cast<int32_t>(static_cast<int8_t>(byte)));
                GA2T_CHECK(*mem(kData_Byte_2ce3f4_t93) == (gate == 0u ? 0u : byte));
                constexpr uint32_t src[10] = {0x14, 0x18, 0, 4, 8, 0xc, 0x10, 0x20, 0x24, 0x28};
                constexpr uint32_t dst[10] = {0x14, 0x18, 0, 4, 8, 0xc, 0x1c, 0x20, 0x24, 0x28};
                for (unsigned i = 0; i != 10; ++i)
                    GA2T_CHECK(get32(dest + dst[i]) == (0xa5000000u | src[i]));
                GA2T_CHECK(get32(dest + 0x10u) == 0x33333333u && get32(dest + 0x2cu) == 0x33333333u);
            }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW93RetryCopyStaffrollConstants);
}
GA2_END_DISC_NS

// t165: art-free tests of the interrupt-safe INTC wrappers (C05813, C05814), the SIF command senders (C05857, C05858), the
// formatted window append (C00291) and the group membership update (C00133). Expected values are computed from the
// listings; the kernel calls are observed through syscall overrides that name no function (the kernel answers -1).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "w_t157_support.h"
#include "w_t57_env.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <set>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace t165a
    {
        using namespace t157test;

        constexpr uint32_t kNoFunction = 0x00180000u, kSpA = 0x01fc0000u, kEie = 0x10000u;
        constexpr uint64_t kRa = 0x7766554400108000ull;

        uint64_t s64(int64_t v) { return static_cast<uint64_t>(v); }
    }

    // ------------------------------------------------------------------------------------------------ C05813 / C05814
    int runW165IntcWrappers()
    {
        using namespace t165a;
        const int before = counters().failures;
        struct Wrapper
        {
            int32_t (*call)(uint64_t);
            void (*thunk)(uint8_t *, R5900Context *, PS2Runtime *);
            uint32_t address;
            int32_t number;
        };
        const Wrapper wrappers[]{
            {&DisableIntc, &::ga2::abi::callin<&DisableIntc, 0u>, kAddr_DisableIntc, 0x15},
            {&EnableIntc, &::ga2::abi::callin<&EnableIntc, 0u>, kAddr_EnableIntc, 0x14},
        };
        for (const Wrapper &w : wrappers)
            for (const bool guest : {false, true})
                for (const bool enabled : {false, true})
                    for (const uint64_t cause : {uint64_t{3}, uint64_t{0x1234567800000009ull}, ~uint64_t{0}})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            continue;
                        const ::ga2::Env saved = ::ga2::g_env;
                        auto &scheduler = env.scope.runtime.eeScheduler();
                        scheduler.bindMainContextForSyscall(env.ctx, ::ga2::g_arena);
                        R5900Context *const active = scheduler.currentContext();
                        GA2T_CHECK(active != nullptr);
                        if (!active)
                            continue;
                        R5900Context &ctx = *active;
                        ::ga2::g_env.ctx = &ctx;
                        ::ga2::g_env.rdram = ::ga2::g_arena;
                        ::ga2::g_env.runtime = &env.scope.runtime;
                        env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, static_cast<uint32_t>(w.number), kNoFunction);
                        ::t36test::set(ctx, 16u, 0x1111222233334444ull);
                        ::t36test::set(ctx, 17u, 0x5555666677778888ull);
                        ::t36test::set(ctx, 29u, kSpA);
                        ::t36test::set(ctx, 31u, kRa);
                        ctx.cop0_status = enabled ? (ctx.cop0_status | kEie) : (ctx.cop0_status & ~kEie);
                        std::memset(mem(kSpA - 0x30u), 0x77, 0x30u);
                        uint64_t result;
                        if (guest)
                        {
                            ::t36test::set(ctx, 4u, cause);
                            ctx.pc = w.address;
                            w.thunk(::ga2::g_arena, &ctx, &env.scope.runtime);
                            result = ::t36test::get(ctx, 2u);
                            GA2T_CHECK(ctx.pc == 0x00108000u);
                        }
                        else
                        {
                            ctx.pc = 0x00104000u;
                            result = s64(w.call(cause));
                            GA2T_CHECK(ctx.pc == 0x00104000u);
                        }
                        GA2T_CHECK(result == ~0ull);
                        GA2T_CHECK(::t36test::get(ctx, 4u) == cause);
                        GA2T_CHECK(::t36test::get(ctx, 3u) == s64(w.number));
                        GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == enabled);
                        GA2T_CHECK(::t36test::get(ctx, 29u) == kSpA);
                        GA2T_CHECK(get64(kSpA - 0x30u) == 0x1111222233334444ull);
                        GA2T_CHECK(get64(kSpA - 0x20u) == 0x5555666677778888ull);
                        GA2T_CHECK(get64(kSpA - 0x10u) == kRa);
                        env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, static_cast<uint32_t>(w.number), 0u);
                        ::ga2::g_env = saved;
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW165IntcWrappers);

    // ------------------------------------------------------------------------------------------------ C05857 / C05858
    int runW165SifSend()
    {
        using namespace t165a;
        const int before = counters().failures;
        constexpr uint32_t kPacket = 0x00920000u, kData = 0x00abcdefu, src = 0x00a10000u, dest = 0x80001000u;
        struct Case
        {
            uint64_t size;
            int64_t length;
        };
        const Case cases[]{{0x10u, 0}, {0x70u, 0x40}, {0x20u, -1}, {0x100000030ull, 0x100}, {0x0fu, 8}};
        for (const unsigned mode : {0u, 1u})
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        continue;
                    const ::ga2::Env saved = ::ga2::g_env;
                    auto &scheduler = env.scope.runtime.eeScheduler();
                    scheduler.bindMainContextForSyscall(env.ctx, ::ga2::g_arena);
                    R5900Context *const active = scheduler.currentContext();
                    GA2T_CHECK(active != nullptr);
                    if (!active)
                        continue;
                    R5900Context &ctx = *active;
                    ::ga2::g_env.ctx = &ctx;
                    ::ga2::g_env.rdram = ::ga2::g_arena;
                    ::ga2::g_env.runtime = &env.scope.runtime;
                    for (const int number : {119, -119})
                        env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, static_cast<uint32_t>(number), kNoFunction);
                    put32(kData_Word_SifCmdData_t157, kData);
                    std::memset(mem(kPacket), 0xee, 0x80u);
                    put32(kPacket, 0xaabbcc55u);
                    std::memset(mem(kSpA - 0x90u), 0x77, 0x90u);
                    ::t36test::set(ctx, 29u, kSpA);
                    ::t36test::set(ctx, 31u, kRa);
                    ::t36test::set(ctx, 3u, 0x999u);
                    const uint64_t command = 0x1234567880000002ull;
                    uint64_t got;
                    if (guest)
                    {
                        const uint64_t args[]{command, kPacket, c.size, src, dest, s64(c.length)};
                        for (unsigned i = 0; i < 6u; ++i)
                            ::t36test::set(ctx, 4u + i, args[i]);
                        ctx.pc = mode ? kAddr_isceSifSendCmd : kAddr_sceSifSendCmd;
                        if (mode)
                            ::ga2::abi::callin<&isceSifSendCmd, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                        else
                            ::ga2::abi::callin<&sceSifSendCmd, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                        got = ::t36test::get(ctx, 2u);
                        GA2T_CHECK(ctx.pc == 0x00108000u);
                    }
                    else
                    {
                        ctx.pc = 0x00104000u;
                        got = s64(mode ? isceSifSendCmd(command, gptr<void>(kPacket), c.size, gptr<void>(src),
                                                        gptr<void>(dest), c.length)
                                       : sceSifSendCmd(command, gptr<void>(kPacket), c.size, gptr<void>(src),
                                                       gptr<void>(dest), c.length));
                        GA2T_CHECK(ctx.pc == 0x00104000u);
                    }
                    const uint32_t size = static_cast<uint32_t>(c.size);
                    // the wrapper's frame of 0x10, then the sender's frame of 0x80
                    const uint32_t frame = kSpA - 0x90u;
                    GA2T_CHECK(get64(kSpA - 0x10u) == kRa);
                    if (size < 0x10u || size > 0x70u)
                    {
                        GA2T_CHECK(got == 0u);
                        GA2T_CHECK(get32(kPacket) == 0xaabbcc55u);
                    }
                    else
                    {
                        const bool extra = c.length > 0;
                        const uint32_t length = static_cast<uint32_t>(c.length);
                        GA2T_CHECK(got == ~0ull);
                        GA2T_CHECK(::t36test::get(ctx, 3u) == s64(mode ? -119 : 119));
                        GA2T_CHECK(::t36test::get(ctx, 4u) == frame);
                        GA2T_CHECK(::t36test::get(ctx, 5u) == (extra ? 2u : 1u));
                        GA2T_CHECK(get32(kPacket) == (((extra ? length << 8 : 0u) & 0xffffff00u) | size));
                        GA2T_CHECK(get32(kPacket + 4u) == (extra ? dest : 0u));
                        GA2T_CHECK(get32(kPacket + 8u) == 0x80000002u);
                        uint32_t entry = frame;
                        if (extra)
                        {
                            GA2T_CHECK(get32(entry) == src && get32(entry + 4u) == dest && get32(entry + 8u) == length);
                            entry += 0x10u;
                        }
                        GA2T_CHECK(get32(entry) == kPacket && get32(entry + 4u) == kData);
                        GA2T_CHECK(get32(entry + 8u) == size && get32(entry + 0xcu) == 0x44u);
                    }
                    GA2T_CHECK(::t36test::get(ctx, 29u) == kSpA);
                    for (const int number : {119, -119})
                        env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, static_cast<uint32_t>(number), 0u);
                    ::ga2::g_env = saved;
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW165SifSend);

    // ------------------------------------------------------------------------------------------------ C00291
    int runW165FormattedAppend()
    {
        using namespace t165a;
        const int before = counters().failures;
        constexpr uint32_t kObj = 0x00c60000u, kRows = 0x00c61000u, kFormat = 0x00c62000u, kWord = 0x00c62100u,
                           kTxt = 0x00c63000u, kEnd = 0x00c64000u;
        struct Case
        {
            bool enabled;
            uint32_t width, rows, used, scroll, view;
            const char *format;
            uint64_t a2, a3;
            const char *expected;
        };
        static const std::string kLong(1400u, 'x'), kCut(1022u, 'x');
        const Case cases[]{
            {false, 16u, 4u, 0u, 0u, 2u, "%d", 5u, 0u, ""},
            {true, 16u, 4u, 0u, 0u, 2u, "n=%d %s", 42u, kWord, "n=42 ab"},
            {true, 16u, 4u, 3u, 0u, 1u, "%s\n", kWord, 0u, "ab\n"},   // scroll + view < used: the cursor moves
            {true, 16u, 4u, 3u, 1u, 2u, "%s\n", kWord, 0u, "ab\n"},   // not below: no adjustment
            {true, 8u, 64u, 0u, 0u, 100u, "%x", 0x1234abcdu, 0u, "1234abcd"},
            {true, 64u, 32u, 0u, 0u, 100u, "%s", 0u, 0u, nullptr},    // the text is cut at the buffer size
        };
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                seedStdio();
                env.prepare();
                const ::ga2::Env saved = ::ga2::g_env;
                std::memset(mem(kObj), 0, 0x40u);
                std::memset(mem(kRows), 0x55, 0x900u);
                put32(kObj + 0x14u, c.enabled ? kRows : 0u);
                put32(kObj + 0x0cu, c.width);
                put32(kObj + 0x1cu, c.rows);
                put32(kObj + 0x24u, c.used);
                put32(kObj + 0x28u, c.scroll);
                put32(kObj + 0x10u, c.view);
                putText(kWord, "ab");
                const bool cut = c.expected == nullptr;
                if (cut)
                    putText(kWord + 0x10u, kLong.c_str());
                const uint64_t a2 = cut ? kWord + 0x10u : c.a2;
                const std::string expected = cut ? kCut : std::string(c.expected);
                putText(kFormat, c.format);
                std::vector<uint8_t> start(mem(kObj), mem(kObj) + (kEnd - kObj));
                const uint32_t frame = ::t115test::kStack - 0x480u;
                std::memset(mem(frame), 0x66, 0x480u);
                const float floats[8]{1.5f, -2.0f, 3.25f, 4.0f, 5.0f, 6.0f, 7.0f, -0.0f};
                const uint64_t varargs[6]{a2, c.a3, 0x1111222233334444ull, 0x5555666677778888ull, 0x99aabbccddeeff00ull,
                                          0x0123456789abcdefull};
                if (guest)
                {
                    ::t36test::set(env.ctx, 4u, kObj);
                    ::t36test::set(env.ctx, 5u, kFormat);
                    for (unsigned i = 0; i < 6u; ++i)
                        ::t36test::set(env.ctx, 6u + i, varargs[i]);
                    for (unsigned i = 0; i < 8u; ++i)
                        env.ctx.f[12u + i] = floats[i];
                    env.ctx.pc = kAddr_Common_AppendFormattedText_C00291;
                    ::ga2::abi::callin<&Common_AppendFormattedText_C00291, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                    GA2T_CHECK(env.ctx.pc == static_cast<uint32_t>(::t115test::kReturn));
                }
                else
                    Common_AppendFormattedText_C00291(gptr<void>(kObj), gptr<const char>(kFormat), varargs[0], varargs[1],
                                                      varargs[2], varargs[3], varargs[4], varargs[5], floats[0], floats[1],
                                                      floats[2], floats[3], floats[4], floats[5], floats[6], floats[7]);
                GA2T_CHECK(::t36test::get(env.ctx, 29u) == ::t115test::kStack);
                GA2T_CHECK(env.preserved() || !guest);
                // the spilled variadic area
                for (unsigned i = 0; i < 6u; ++i)
                    GA2T_CHECK(get64(frame + 0x450u + 8u * i) == varargs[i]);
                for (unsigned i = 0; i < 8u; ++i)
                    GA2T_CHECK(get32(frame + 0x430u + 4u * i) == ::t115test::floatBitsOf(floats[i]));
                const std::vector<uint8_t> native(mem(kObj), mem(kObj) + (kEnd - kObj));
                if (!c.enabled)
                {
                    GA2T_CHECK(native == start);
                    GA2T_CHECK(get32(frame) == 0x66666666u && get32(frame + 0x10u) == 0x66666666u);
                }
                else
                {
                    GA2T_CHECK(get32(frame) == frame + 0x450u);
                    GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(frame + 0x10u))) == expected);
                    GA2T_CHECK(*mem(frame + 0x40fu) == 0u);
                    // the listing's two callees with the expected text on the starting state
                    std::memcpy(mem(kObj), start.data(), start.size());
                    putText(kTxt + 0x800u, expected.c_str());
                    std::vector<uint8_t> model;
                    Common_AppendTextToRows_C00290(gptr<void>(kObj), gptr<const char>(kTxt + 0x800u));
                    const int32_t used = static_cast<int32_t>(get32(kObj + 0x24u));
                    const uint32_t scroll = get32(kObj + 0x28u), view = get32(kObj + 0x10u);
                    if (static_cast<int32_t>(scroll + view) < used)
                        ShortD3_C00295(gptr<void>(kObj), static_cast<int32_t>(static_cast<uint32_t>(used) - scroll + view));
                    model.assign(mem(kObj), mem(kObj) + (kTxt - kObj));
                    GA2T_CHECK(std::equal(model.begin(), model.end(), native.begin()));
                }
                ::ga2::g_env = saved;
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW165FormattedAppend);

    // ------------------------------------------------------------------------------------------------ C00133
    int runW165Membership()
    {
        using namespace t57env;
        const int before = ::ga2test::counters().failures;
        constexpr uint32_t kRecs = 0x00c60000u, kList = kRecs, kTrees = kRecs + 0x100u, kHeads = kRecs + 0x1000u,
                           kBefore = kRecs + 0x3000u, kAfter = kRecs + 0x3100u, kKey = kRecs + 0x3200u, kOut = kRecs + 0x3210u;
        const auto head = [&](uint32_t i) { return kHeads + i * 0x20u; };
        const auto tree = [&](uint32_t i) { return kTrees + i * 0x10u; };
        struct Walk
        {
            static void run(uint32_t node, std::set<uint32_t> &keys)
            {
                if (node == 0u)
                    return;
                run(get32(node + 8u), keys);
                keys.insert(get32(node + 0x10u));
                run(get32(node + 0xcu), keys);
            }
        };
        const uint32_t key = 0x80000005u;
        for (const bool guest : {false, true})
            for (uint32_t round = 0; round < 3u; ++round)
            {
                Env57 env;
                const uint32_t n = round == 2u ? 0u : 36u;
                std::memset(mem(kRecs), 0, 0x3300u);
                uint32_t before_[2]{0u, 0u}, after_[2]{0u, 0u};
                for (uint32_t i = 0; i < 40u; ++i)
                {
                    put32(tree(i) + 4u, head(i));
                    put32(head(i) + 8u, head(i));
                    put32(head(i) + 0xcu, head(i));
                    // the four combinations in turn, shifted between rounds
                    const uint32_t kind = (i + round) & 3u;
                    before_[i >> 5] |= ((kind & 1u) ? 1u : 0u) << (i & 31u);
                    after_[i >> 5] |= ((kind & 2u) ? 1u : 0u) << (i & 31u);
                }
                put32(kBefore, before_[0]);
                put32(kBefore + 4u, before_[1]);
                put32(kAfter, after_[0]);
                put32(kAfter + 4u, after_[1]);
                // trees where the key counts as present; every fifth tree holds it although neither set says so
                std::vector<std::set<uint32_t>> expected(40u);
                for (uint32_t i = 0; i < 12u; ++i)
                {
                    const uint32_t kind = (i + round) & 3u;
                    if ((kind & 1u) || (i % 5u) == 0u)
                    {
                        put32(kKey, key);
                        Game_InsertUniqueTaskGroupKey_C06110(kOut, gptr<void>(tree(i)), gptr<const uint32_t>(kKey));
                        expected[i].insert(key);
                    }
                }
                for (uint32_t i = 0; i < n; ++i)
                {
                    const uint32_t kind = (i + round) & 3u;
                    if (kind == 1u)
                        expected[i].erase(key);
                    else if (kind == 2u)
                        expected[i].insert(key);
                }
                put32(kList + 4u, kTrees);
                put32(kList + 8u, kTrees + n * 16u + (round == 2u ? 15u : 0u));
                auto &ctx = env.ctx;
                const uint32_t frame = kStack57 - 0x70u;
                std::memset(mem(frame), 0x66, 0x70u);
                if (guest)
                {
                    ::t36test::set(ctx, 4u, kList);
                    ::t36test::set(ctx, 5u, 0xffffffff00000000ull | key);
                    ::t36test::set(ctx, 6u, kBefore);
                    ::t36test::set(ctx, 7u, kAfter);
                    ctx.pc = kAddr_Common_UpdateTaskGroupMembership_C00133;
                    ::ga2::abi::callin<&Common_UpdateTaskGroupMembership_C00133, 0u>(::ga2::g_arena, &ctx,
                                                                                     &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == 0x12345678u);
                }
                else
                    Common_UpdateTaskGroupMembership_C00133(gptr<void>(kList), key, gptr<const uint32_t>(kBefore),
                                                            gptr<const uint32_t>(kAfter));
                GA2T_CHECK(::t36test::get(ctx, 29u) == kStack57);
                GA2T_CHECK(get32(frame) == key);
                for (uint32_t i = 0; i < 40u; ++i)
                {
                    std::set<uint32_t> keys;
                    Walk::run(get32(head(i) + 4u), keys);
                    GA2T_CHECK(keys == expected[i]);
                }
                if (n != 0u)
                {
                    // the last insert's result and its copy
                    GA2T_CHECK(get32(frame + 0x10u) == get32(frame + 0x20u));
                    GA2T_CHECK(get32(frame + 0x14u) == get32(frame + 0x24u));
                }
                else
                    GA2T_CHECK(get32(frame + 0x10u) == 0x66666666u);
            }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW165Membership);
}
GA2_END_DISC_NS

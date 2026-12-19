// t124 art-free tests (compiled once per disc): C02724 (random offset around a model position) and C05533 (libgcc
// find_exception_handler). Indirect calls are served by the stubs of w_t111_stub.h; each case runs as a guest entry through
// the call-in thunk and as a C++ call.
#include "ga2gen.h"

#include "ga2/bits.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t124.h"
#include "w_t111_stub.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        float flt(uint32_t bits) { return ::ga2::floatFromBits(bits); }
        uint32_t bitsOf(float f) { return ::ga2::bitsOfFloat(f); }
        void putFloat(uint32_t at, float f) { put32(at, bitsOf(f)); }
        float getFloat(uint32_t at) { return flt(get32(at)); }
        void lanes(const __m128 v, uint32_t out[4]) { std::memcpy(out, &v, 16); }

        constexpr uint32_t kObj = 0x00a40000u, kModel = 0x00a50000u, kVt = 0x00b00000u, kRes = 0x00a60000u, kInner = 0x00a70000u,
                           kOut = 0x00a80000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kStateMatch = 0x14u, kModelWord = 0x764u, kMatrixAt = 0x870u;
#else
        constexpr uint32_t kStateMatch = 0xau, kModelWord = 0x684u, kMatrixAt = 0x780u;
#endif
    }

    // ------------------------------------------------------------------------------------------------ C02724
    int runW124RandomOffset()
    {
        const int before = counters().failures;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        if constexpr (kOnDisc_Game_RandomOffsetAroundModel_C02724)
        {
            Env57 env;
            for (const bool guest : {true, false})
                for (unsigned scenario = 0; scenario < 12u; ++scenario)
                {
                    // scenario: 0..3 the state matches (scale at model + 0x30), row = scenario; 4..7 the virtual function
                    // supplies the scale (adjust -0x10 / +0x20), row = scenario - 4; 8 no object; 9..11 other rows / scale values
                    env.reseed();
                    auto &ctx = env.ctx;
                    StubScope stubs(env.scope.runtime);
                    junkRegisters(ctx, kStack57);
                    ctx.f[20] = 7.5f;
                    const unsigned row = scenario < 8u ? scenario % 4u : (scenario - 8u) % 4u;
                    const bool viaCall = (scenario >= 4u && scenario < 8u) || scenario == 11u;
                    const bool noObject = scenario == 8u;
                    float scale = scenario == 9u ? -3.0f : (scenario == 10u ? 0.0f : 2.5f + static_cast<float>(scenario));
                    float table[4][3];
                    for (unsigned r = 0; r < 4u; ++r)
                        for (unsigned c = 0; c < 3u; ++c)
                        {
                            table[r][c] = 1.0f + static_cast<float>(r) * 0.5f - static_cast<float>(c) * 0.375f;
                            putFloat(kData_Table_C02724_Offsets_t124 + 12u * r + 4u * c, table[r][c]);
                        }
                    float matrix[4][4];
                    for (unsigned r = 0; r < 4u; ++r)
                        for (unsigned c = 0; c < 4u; ++c)
                        {
                            matrix[r][c] = 0.5f + static_cast<float>(r) * 0.25f + static_cast<float>(c) * 0.0625f;
                            putFloat(kObj + kMatrixAt + 16u * r + 4u * c, matrix[r][c]);
                        }
                    const float position[4] = {10.0f, -20.0f, 30.0f, 1.0f};
                    for (unsigned c = 0; c < 4u; ++c)
                        putFloat(kObj + 0x190u + 4u * c, position[c]);
                    put32(kData_Ptr_C02724_Object_t124, noObject ? 0u : kObj);
                    put32(kObj + 0x16cu, viaCall ? kStateMatch + 1u : kStateMatch);
                    put32(kObj + kModelWord, kModel);
                    putFloat(kModel + 0x30u, scale);
                    const int16_t adjust = scenario % 2u == 0u ? -0x10 : 0x20;
                    put32(kModel, kVt);
                    put16(kVt + 0xa8u, static_cast<uint16_t>(adjust));
                    put32(kVt + 0xacu, kStubAddr[0]);
                    put32(kRes + 0x20u, kInner);
                    putFloat(kInner + 0x24u, scale);
                    script(0).push_back(0x1234567800000000ull | kRes); // v0 of the virtual function (a whole register)
                    // the random generator: the next call returns the state word 1
                    put32(kData_RandomIndex, 0u);
                    put32(kData_RandomState + 4u, (row << 1) | 0x9e3779b0u & ~7u);
                    for (unsigned c = 0; c < 4u; ++c)
                        put32(kOut + 4u * c, 0xdeadbeefu);
                    put32(kOut + 0x190u, 0x77u);
                    int32_t result;
                    if (guest)
                    {
                        set(ctx, 4u, kOut);
                        ctx.pc = kAddr_Game_RandomOffsetAroundModel_C02724;
                        ::ga2::abi::callin<&Game_RandomOffsetAroundModel_C02724, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                        GA2T_CHECK(ctx.pc == kReturn);
                        result = static_cast<int32_t>(get(ctx, 2u));
                        GA2T_CHECK(get(ctx, 2u) == sx(static_cast<uint32_t>(result)));
                    }
                    else
                    {
                        ctx.pc = 0x00400100u;
                        result = Game_RandomOffsetAroundModel_C02724(gptr<void>(kOut));
                    }
                    GA2T_CHECK(callerState(ctx, kStack57));
                    // the frame: s0 +0x20, s1 +0x28, ra +0x30, f20 +0x38 of 0x40 bytes
                    GA2T_CHECK(get64(kStack57 - 0x20u) == kJunk + 16u && get64(kStack57 - 0x18u) == kJunk + 17u);
                    GA2T_CHECK(get64(kStack57 - 0x10u) == kReturn && get32(kStack57 - 8u) == bitsOf(7.5f));
                    GA2T_CHECK(bitsOf(ctx.f[20]) == bitsOf(7.5f));
                    if (noObject)
                    {
                        GA2T_CHECK(result == 0 && get32(kOut + 0x190u) == 0xffffffffu && get32(kOut) == 0xdeadbeefu);
                        GA2T_CHECK(recs().empty());
                        continue;
                    }
                    GA2T_CHECK(result == 1 && get32(kOut + 0x190u) == 1u);
                    if (viaCall)
                    {
                        const auto &r = recs();
                        GA2T_CHECK(r.size() == 1u);
                        if (!r.empty())
                        {
                            GA2T_CHECK(r[0].a0 == sx(kModel + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
                            GA2T_CHECK(r[0].sp < kStack57 - 0x40u);
                        }
                    }
                    else
                        GA2T_CHECK(recs().empty());
                    // expected: the row's x and y scaled and then by 0.25, z scaled; transformed by the matrix; plus the position
                    const float x = (scale * table[row][0]) * 0.25f, y = (scale * table[row][1]) * 0.25f, z = scale * table[row][2], w = 0.0f;
                    float expect[4];
                    for (unsigned l = 0; l < 4u; ++l)
                    {
                        float acc = matrix[0][l] * x;
                        acc = acc + matrix[1][l] * y;
                        acc = acc + matrix[2][l] * z;
                        const float res = acc + matrix[3][l] * w;
                        expect[l] = res + position[l];
                    }
                    for (unsigned l = 0; l < 4u; ++l)
                        GA2T_CHECK(get32(kOut + 4u * l) == bitsOf(expect[l]));
                    uint32_t v[4];
                    lanes(ctx.vu0_vf[4], v);
                    for (unsigned l = 0; l < 4u; ++l)
                        GA2T_CHECK(v[l] == bitsOf(expect[l]));
                    lanes(ctx.vu0_vf[5], v);
                    for (unsigned l = 0; l < 4u; ++l)
                        GA2T_CHECK(v[l] == bitsOf(position[l]));
                    lanes(ctx.vu0_vf[8], v);
                    GA2T_CHECK(v[0] == bitsOf(x) && v[1] == bitsOf(y) && v[2] == bitsOf(z) && v[3] == 0u);
                    GA2T_CHECK(bitsOf(ctx.f[0]) == bitsOf(z) && bitsOf(ctx.f[1]) == bitsOf(y) && bitsOf(ctx.f[2]) == bitsOf(x));
                    GA2T_CHECK(bitsOf(ctx.f[3]) == 0x3e800000u);
                }
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124RandomOffset);

    // ------------------------------------------------------------------------------------------------ C02727
    int runW124OrbitAroundTarget()
    {
        const int before = counters().failures;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        if constexpr (kOnDisc_Game_OrbitAroundTarget_C02727)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTargetWord = 0x360u;
#else
            constexpr uint32_t kTargetWord = 0x340u;
#endif
            constexpr uint32_t kTarget = 0x00ac0000u;
            Env57 env;
            for (const bool guest : {true, false})
                for (unsigned scenario = 0; scenario < 7u; ++scenario)
                {
                    // 0, 1: the state matches (scale at model + 0x30); 2, 3: the virtual function supplies it (adjust 0x20 / -0x10);
                    // 4: no object; 5: no target; 6: the target straight above the object (dx = dz = 0)
                    env.reseed();
                    auto &ctx = env.ctx;
                    StubScope stubs(env.scope.runtime);
                    junkRegisters(ctx, kStack57);
                    ctx.f[20] = 7.5f;
                    ctx.f[21] = 8.5f;
                    ctx.f[22] = 9.5f;
                    ctx.f[23] = 10.5f;
                    const bool viaCall = scenario == 2u || scenario == 3u;
                    const float scale = scenario == 1u ? -1.25f : 2.5f + static_cast<float>(scenario);
                    const float dt = scenario == 1u ? -0.5f : 0.75f;
                    const float objectPos[4] = {1.0f, 2.0f, 3.0f, 1.0f};
                    const float targetPos[4] = {scenario == 6u ? 1.0f : 7.5f, 9.0f, scenario == 6u ? 3.0f : -4.25f, 1.0f};
                    const float angle = 0.3f, rate = scenario == 1u ? -2.0f : 0.5f;
                    for (unsigned c = 0; c < 4u; ++c)
                    {
                        putFloat(kObj + 0x190u + 4u * c, objectPos[c]);
                        putFloat(kTarget + 0x190u + 4u * c, targetPos[c]);
                        put32(kOut + 0x1b0u + 4u * c, 0xdeadbeefu);
                        put32(kOut + 4u * c, 0xdeadbeefu);
                    }
                    putFloat(kOut + 0x198u, angle);
                    putFloat(kOut + 0x1a0u, rate);
                    put32(kData_Ptr_C02724_Object_t124, scenario == 4u ? 0u : kObj);
                    put32(kObj + kTargetWord, scenario == 5u ? 0u : kTarget);
                    put32(kObj + 0x16cu, viaCall ? kStateMatch + 1u : kStateMatch);
                    put32(kObj + kModelWord, kModel);
                    putFloat(kModel + 0x30u, scale);
                    const int16_t adjust = scenario == 2u ? 0x20 : -0x10;
                    put32(kModel, kVt);
                    put16(kVt + 0xa8u, static_cast<uint16_t>(adjust));
                    put32(kVt + 0xacu, kStubAddr[0]);
                    put32(kRes + 0x20u, kInner);
                    putFloat(kInner + 0x24u, scale);
                    script(0).push_back(0x1234567800000000ull | kRes);
                    put32(kOut + 0x190u, 0x77u);
                    if (guest)
                    {
                        set(ctx, 4u, kOut);
                        ctx.f[12] = dt;
                        ctx.pc = kAddr_Game_OrbitAroundTarget_C02727;
                        ::ga2::abi::callin<&Game_OrbitAroundTarget_C02727, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                        GA2T_CHECK(ctx.pc == kReturn);
                    }
                    else
                    {
                        ctx.pc = 0x00400100u;
                        Game_OrbitAroundTarget_C02727(gptr<void>(kOut), dt);
                    }
                    GA2T_CHECK(callerState(ctx, kStack57));
                    GA2T_CHECK(bitsOf(ctx.f[20]) == bitsOf(7.5f) && bitsOf(ctx.f[21]) == bitsOf(8.5f));
                    GA2T_CHECK(bitsOf(ctx.f[22]) == bitsOf(9.5f) && bitsOf(ctx.f[23]) == bitsOf(10.5f));
                    // the frame: s0 +0x30, s1 +0x38, ra +0x40, f20 .. f23 at +0x48, +0x50, +0x58, +0x60 of 0x70 bytes
                    GA2T_CHECK(get64(kStack57 - 0x40u) == kJunk + 16u && get64(kStack57 - 0x38u) == kJunk + 17u && get64(kStack57 - 0x30u) == kReturn);
                    GA2T_CHECK(get32(kStack57 - 0x28u) == bitsOf(7.5f) && get32(kStack57 - 0x20u) == bitsOf(8.5f));
                    GA2T_CHECK(get32(kStack57 - 0x18u) == bitsOf(9.5f) && get32(kStack57 - 0x10u) == bitsOf(10.5f));
                    if (scenario == 4u || scenario == 5u)
                    {
                        GA2T_CHECK(get32(kOut + 0x190u) == 0xffffffffu && get32(kOut) == 0xdeadbeefu && get32(kOut + 0x1b0u) == 0xdeadbeefu);
                        GA2T_CHECK(recs().empty());
                        continue;
                    }
                    if (viaCall)
                    {
                        GA2T_CHECK(recs().size() == 1u);
                        if (!recs().empty())
                        {
                            GA2T_CHECK(recs()[0].a0 == sx(kModel + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
                            GA2T_CHECK(recs()[0].sp < kStack57 - 0x70u);
                        }
                    }
                    else
                        GA2T_CHECK(recs().empty());
                    // expected, in the listing's order of single precision steps (the sin / cos / atan2f natives as callees)
                    const float dx = targetPos[0] - objectPos[0], dy = targetPos[1] - objectPos[1], dz = targetPos[2] - objectPos[2];
                    float sum = dx * dx;
                    sum = sum + dy * dy;
                    sum = sum + dz * dz;
                    const float length = std::sqrt(std::fabs(sum));
                    const float yaw = Libc_Atan2fWrapper_C05484(dx, dz);
                    float horizontal2 = dx * dx;
                    horizontal2 = horizontal2 + dz * dz;
                    const float horizontal = std::sqrt(std::fabs(horizontal2));
                    const float pitch = Libc_Atan2fWrapper_C05484(dy, horizontal) + angle;
                    const float distance = length + scale * 2.5f;
                    const float expectX = targetPos[0] - (distance * Libc_cosf(pitch)) * Libc_sinf(yaw);
                    const float expectY = targetPos[1] - distance * Libc_sinf(pitch);
                    const float expectZ = targetPos[2] - (distance * Libc_cosf(pitch)) * Libc_cosf(yaw);
                    GA2T_CHECK(get32(kOut) == bitsOf(expectX) && get32(kOut + 4u) == bitsOf(expectY));
                    GA2T_CHECK(get32(kOut + 8u) == bitsOf(expectZ) && get32(kOut + 0xcu) == 0u);
                    GA2T_CHECK(get32(kOut + 0x198u) == bitsOf(angle + rate * dt));
                    for (unsigned c = 0; c < 4u; ++c)
                        GA2T_CHECK(get32(kOut + 0x1c0u + 4u * c) == bitsOf(targetPos[c]));
                    GA2T_CHECK(get32(kOut + 0x1b0u) == 0u && get32(kOut + 0x1b4u) == 0x3f800000u && get32(kOut + 0x1b8u) == 0u &&
                               get32(kOut + 0x1bcu) == 0x3f800000u);
                    GA2T_CHECK(get32(kOut + 0x190u) == 0x77u); // untouched on success
                    uint32_t v[4];
                    lanes(ctx.vu0_vf[4], v);
                    GA2T_CHECK(v[0] == bitsOf(sum));
                    lanes(ctx.vu0_vf[5], v);
                    for (unsigned c = 0; c < 4u; ++c)
                        GA2T_CHECK(v[c] == bitsOf(objectPos[c]));
                    GA2T_CHECK(bitsOf(ctx.vu0_q) == bitsOf(length));
                }
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124OrbitAroundTarget);

    // ------------------------------------------------------------------------------------------------ C05533
    int runW124FindExceptionHandler()
    {
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00a40000u, kContext = 0x00a50000u, kStatus = 0x00a60000u;
        struct Entry
        {
            uint32_t start, end, handler, matcher;
        };
        struct Case
        {
            uint64_t table;
            bool useFlag;        // a3 nonzero: a0 is a pointer into the entry array
            uint32_t pc;         // a0 (for the flag case: the entry pointer; its word +4 is the pc)
            uint32_t flagPc;     // word +4 of the object when flag is set
            bool context;        // the context word +0 holds a callback
            std::vector<uint64_t> answers;
            uint32_t expect;
            unsigned calls;
            bool statusZero;
        };
        const std::vector<Entry> entries = {{0x1000u, 0x2000u, 0xa1u, 0u},       // 0
                                            {0x1800u, 0x3000u, 0xa2u, 0x41u},    // 1 matcher
                                            {0x2800u, 0x2c00u, 0xa3u, 0u},       // 2
                                            {0x2900u, 0x2a00u, 0xa4u, 0x42u},    // 3 matcher
                                            {0x8000u, 0x9000u, 0xa5u, 0x43u}};   // 4 matcher
        const uint32_t entryBase = kTable + 8u;
        const Case cases[] = {
            {0, false, 0x1001u, 0, true, {}, 0u, 0u, false},                      // no table: 0
            {kTable, false, 0x0800u, 0, true, {}, 0u, 0u, false},                 // below every entry: all are skipped, 0
            {kTable, false, 0x1001u, 0, true, {}, 0xa1u, 0u, false},              // lookup 0x1000: entry 0 only (no matcher)
            {0x5500000000ull | kTable, false, 0x1001u, 0, true, {}, 0xa1u, 0u, false}, // the table register's upper half is ignored
            {kTable, false, 0x1901u, 0, true, {0}, 0xa1u, 1u, false},             // entries 0 and 1 cover it; entry 1's matcher says no
            {kTable, false, 0x1901u, 0, true, {5}, 0xa1u, 1u, true},              // the matcher says yes: the remembered handler
            {kTable, false, 0x2801u, 0, true, {0}, 0xa3u, 1u, false},             // entry 1 says no; entry 2 (no matcher) is remembered
            {kTable, false, 0x2801u, 0, true, {9}, 0xa2u, 1u, true},              // entry 1 says yes with nothing remembered: its handler
            {kTable, false, 0x2901u, 0, true, {0, 7}, 0xa3u, 2u, true},           // entry 2 remembered, then entry 3's matcher says yes
            {kTable, false, 0x8001u, 0, true, {0}, 0u, 1u, false},                // matcher says no: nothing remembered
            {kTable, false, 0x8001u, 0, false, {}, 0u, 0u, false},                // matcher entry but the context has no callback
            {kTable, true, entryBase + 0x10u, 0x2901u, true, {0}, 0xa3u, 1u, false}, // flag: scan starts after entry 1
            {kTable, true, entryBase + 0x10u, 0x2801u, true, {}, 0xa3u, 0u, false},  // flag: entry 3 starts above the lookup
            {kTable, true, entryBase + 0x30u, 0x8001u, true, {1}, 0xa5u, 1u, true},  // flag: starts at entry 4
            {kTable, true, entryBase + 0x40u, 0x8001u, true, {1}, 0u, 0u, false},    // flag: the next entry is the end marker
            {kTable, true, entryBase + 0x50u, 0x1001u, true, {}, 0u, 0u, false},     // flag: the selected entry is the end marker
        };
        (void)entries;
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env57 env;
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                // the table: header 8 bytes, 16 byte entries, a final start word of -1
                for (size_t i = 0; i < entries.size(); ++i)
                {
                    put32(entryBase + 0x10u * i, entries[i].start);
                    put32(entryBase + 0x10u * i + 4u, entries[i].end);
                    put32(entryBase + 0x10u * i + 8u, entries[i].handler);
                    put32(entryBase + 0x10u * i + 0xcu, entries[i].matcher);
                }
                put32(entryBase + 0x10u * entries.size(), 0xffffffffu);
                put32(kContext, c.context ? kStubAddr[0] : 0u);
                put32(kStatus, 0x99u);
                if (c.useFlag)
                    put32(c.pc + 4u, c.flagPc); // the pc is the end word of the entry the pointer names
                for (uint64_t a : c.answers)
                    script(0).push_back(a);
                const uint64_t pc = c.useFlag ? c.pc : c.pc;
                const uint64_t a2 = 0x1111000000000000ull | kContext; // a whole register passed to the matcher callback
                uint32_t result;
                if (guest)
                {
                    set(ctx, 4u, pc);
                    set(ctx, 5u, c.table);
                    set(ctx, 6u, a2);
                    set(ctx, 7u, c.useFlag ? 0x100000000ull : 0ull);
                    set(ctx, 8u, kStatus);
                    ctx.pc = kAddr_Libgcc_find_exception_handler_C05533;
                    ::ga2::abi::callin<&Libgcc_find_exception_handler_C05533, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                    result = static_cast<uint32_t>(get(ctx, 2u));
                    GA2T_CHECK(get(ctx, 2u) == sx(result));
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    result = Libgcc_find_exception_handler_C05533(static_cast<uint32_t>(pc), c.table, a2, c.useFlag ? 0x100000000ull : 0ull,
                                                                  gptr<void>(kStatus));
                }
                GA2T_CHECK(callerState(ctx, kStack57));
                GA2T_CHECK(result == c.expect);
                GA2T_CHECK(get32(kStatus) == (c.statusZero ? 0u : 1u));
                GA2T_CHECK(recs().size() == c.calls);
                for (size_t i = 0; i < recs().size() && i < c.calls; ++i)
                {
                    GA2T_CHECK(recs()[i].a0 == a2 && recs()[i].a2 == c.table && recs()[i].sp < kStack57 - 0x40u);
                    GA2T_CHECK(recs()[i].a1 >= 0x41u && recs()[i].a1 <= 0x43u);
                }
                if (c.table != 0u)
                {
                    // s0 .. s6 at +0 .. +0x30 and ra at +0x38 of the 0x40 byte frame
                    for (unsigned i = 0; i < 7u; ++i)
                        GA2T_CHECK(get64(kStack57 - 0x40u + 8u * i) == kJunk + 16u + i);
                    GA2T_CHECK(get64(kStack57 - 0x40u + 0x38u) == kReturn);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124FindExceptionHandler);
} // namespace tests
GA2_END_DISC_NS

// t158: art-free tests of the script list dump (C03257), the id/name vector loader (C04083) and the emitter update (C03519).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t158.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr.h"
#include "ga2/types/CIdxRead.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kReentT = 0x00900000u, kOutT = 0x00901000u, kBufferT = 0x00902000u;
        constexpr uint32_t kData3 = 0x00910000u;

        uint32_t word3(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        void set3(uint32_t at, uint32_t v) { std::memcpy(mem(at), &v, 4); }
        void setF(uint32_t at, float v) { std::memcpy(mem(at), &v, 4); }
        float getF(uint32_t at)
        {
            float v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        void text3(uint32_t at, const std::string &s) { std::memcpy(mem(at), s.c_str(), s.size() + 1u); }
        struct Restore3
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~Restore3() { ::ga2::g_env.ctx = old; }
        };
    }

    // ---------------------------------------------------------------- C03257
    int runW158ScriptLists()
    {
        const int before = counters().failures;
        Restore3 restore;
        constexpr uint32_t kSelf = kData3, kRecords = kData3 + 0x1000u;
        const auto seedOut = [] {
            std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
            std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
            set3(kData_Word_MbCurMax_t151, 1u);
            set3(kData_Ptr_Reent_t151, kReentT);
            std::memset(mem(kReentT), 0, 0x100u);
            set3(kReentT + 8u, kOutT);
            set3(kReentT + 0x38u, 1u);
            std::memset(mem(kOutT), 0, 0x60u);
            set3(kOutT, kBufferT);
            set3(kOutT + 8u, 0x2000u);
            put16(kOutT + 0xcu, 0x208u);
            put16(kOutT + 0xeu, 1u);
            set3(kOutT + 0x10u, kBufferT);
            set3(kOutT + 0x14u, 0x2000u);
            text3(kData_Str_EyeHdr_C03257_t158, "E%u ");
            text3(kData_Str_RmbHdr_C03257_t158, "R%u ");
            text3(kData_Str_SlgHdr_C03257_t158, "S%u ");
            text3(kData_Str_Script_C03257_t158, "s=%s;");
            text3(kData_Str_Range_C03257_t158, "%d-%d;");
            text3(kData_Str_Next_C03257_t158, "n=%d;");
        };
        struct Record
        {
            int32_t type;
            uint32_t value;
            const char *name;
        };
        const std::vector<Record> lists[3] = {
            {{0, 0, "ab"}, {1, 0x00050007u, nullptr}, {1, 0xfffe8001u, nullptr}, {2, 9u, nullptr}},
            {{3, 0xffffffffu, nullptr}, {-1, 5u, nullptr}, {4, 5u, nullptr}},
            {{1, 0x7fffffffu, nullptr}, {0, 0, ""}, {3, 12u, nullptr}},
        };
        const std::string expect = "E0 s=ab;E1 5-7;E2 -2-32769;E3 " "R0 n=-1;R1 R2 " "S0 32767-65535;S1 s=;S2 n=12;";
        for (const bool guest : {true, false})
            for (const unsigned emptyMask : {0u, 1u, 2u, 4u, 7u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                std::memset(mem(kData3), 0, 0x2000u);
                seedOut();
                std::string wanted;
                for (unsigned l = 0; l < 3u; ++l)
                {
                    const uint32_t base = kRecords + 0x400u * l;
                    const uint32_t count = (emptyMask >> l) & 1u ? 0u : static_cast<uint32_t>(lists[l].size());
                    set3(kSelf + 0x08u + 0x10u * l + 4u, base);
                    set3(kSelf + 0x08u + 0x10u * l + 8u, base + 0x24u * count);
                    for (uint32_t i = 0; i < count; ++i)
                    {
                        const Record &r = lists[l][i];
                        set3(base + 0x24u * i, static_cast<uint32_t>(r.type));
                        if (r.name)
                            text3(base + 0x24u * i + 4u, r.name);
                        else
                            set3(base + 0x24u * i + 4u, r.value);
                    }
                }
                const size_t second = expect.find("R0"), third = expect.find("S0");
                if (!(emptyMask & 1u))
                    wanted += expect.substr(0, second);
                if (!(emptyMask & 2u))
                    wanted += expect.substr(second, third - second);
                if (!(emptyMask & 4u))
                    wanted += expect.substr(third);
                env.prepare();
                invoke<&Game_PrintScriptLists_C03257>(env, guest, kAddr_Game_PrintScriptLists_C03257, gptr<void>(kSelf));
                const uint32_t end = word3(kOutT);
                const std::string out(reinterpret_cast<const char *>(mem(kBufferT)), end - kBufferT);
                GA2T_CHECK(out == wanted);
                if (guest)
                {
                    const uint32_t sp = kStack - 0x50u;
                    const unsigned saved[]{16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u};
                    for (unsigned i = 0; i < 9u; ++i)
                        GA2T_CHECK(::ga2::load<uint64_t>(sp + 8u * i) == pattern(saved[i]));
                    GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x48u) == kReturn);
                    GA2T_CHECK(env.preserved());
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158ScriptLists);

    // ---------------------------------------------------------------- C04083
    int runW158IdNameVector()
    {
        const int before = counters().failures;
        Restore3 restore;
        constexpr uint32_t kReader = kData3, kIdxData3 = kData3 + 0x40u, kSection = kData3 + 0x80u, kKeys = kData3 + 0x100u,
                           kText = kData3 + 0x800u, kSelf = kData3 + 0x1000u, kOld = kData3 + 0x1100u, kBlock3 = 0x00a00000u;
        struct Key
        {
            const char *key;
            int32_t id;
            const char *value;
        };
        const std::vector<std::vector<Key>> tables = {
            {},
            {{"name", -1, "x"}},
            {{"#3", 3, "three"}, {"plain", -1, "no"}, {"#7", 7, ""}, {"#-1", -5, "minus one"}},
        };
        for (const bool guest : {true, false})
            for (const std::vector<Key> &table : tables)
                for (const uint32_t oldSize : {0u, 1u, 3u, 5u})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    seedHeap(kData_Heap_Default, kBlock3, 0x20000u);
                    std::memset(mem(kData3), 0, 0x2000u);
                    set3(kReader + 4u, 3u);
                    set3(kReader + 0xcu, kIdxData3);
                    set3(kIdxData3 + 8u, kSection);
                    set3(kIdxData3 + 0xcu, kKeys);
                    set3(kIdxData3 + 0x10u, 1u);
                    set3(kIdxData3 + 0x14u, static_cast<uint32_t>(table.size()));
                    uint32_t at = kText;
                    for (size_t i = 0; i < table.size(); ++i)
                    {
                        const uint32_t entry = kKeys + 0x14u * static_cast<uint32_t>(i);
                        set3(entry + 4u, static_cast<uint32_t>(table[i].id));
                        set3(entry + 8u, at);
                        text3(at, table[i].key);
                        set3(entry + 0xcu, at + 0x20u);
                        text3(at + 0x20u, table[i].value);
                        at += 0x80u;
                    }
                    std::vector<Key> numbered;
                    for (const Key &k : table)
                        if (k.key[0] == '#')
                            numbered.push_back(k);
                    const uint32_t wanted = static_cast<uint32_t>(numbered.size());
                    set3(kSelf + 4u, kOld);
                    set3(kSelf + 8u, kOld + 8u * oldSize);
                    set3(kSelf + 0xcu, kOld + 8u * oldSize); // no spare room: growing reallocates
                    for (uint32_t i = 0; i < oldSize; ++i)
                        set3(kOld + 8u * i, 0x100u + i);
                    env.prepare();
                    invoke<&Game_LoadIdNameVecFromIdx_C04083>(env, guest, kAddr_Game_LoadIdNameVecFromIdx_C04083,
                                                              gptr<void>(kSelf), gptr<CIdxRead>(kReader));
                    const uint32_t first = word3(kSelf + 4u);
                    GA2T_CHECK(word3(kSelf + 8u) - first == 8u * wanted);
                    GA2T_CHECK(wanted > oldSize || first == kOld);
                    for (uint32_t i = 0; i < wanted; ++i)
                    {
                        GA2T_CHECK(word3(first + 8u * i) == static_cast<uint32_t>(numbered[i].id));
                        const uint32_t name = word3(first + 8u * i + 4u);
                        GA2T_CHECK(name >= kBlock3 &&
                                   std::strcmp(reinterpret_cast<const char *>(mem(name)), numbered[i].value) == 0);
                    }
                    if (wanted < oldSize)
                        GA2T_CHECK(word3(kOld + 8u * wanted) == 0x100u + wanted); // the erased tail is left as it was
                    if (guest)
                    {
                        const uint32_t sp = kStack - 0x80u;
                        const unsigned saved[]{16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u, 31u};
                        for (unsigned i = 0; i < 9u; ++i)
                            GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x30u + 8u * i) == pattern(saved[i]));
                        GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x78u) == kReturn);
                        GA2T_CHECK(env.preserved());
                    }
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158IdNameVector);

    // ---------------------------------------------------------------- C03519
    int runW158Emitter()
    {
        const int before = counters().failures;
        Restore3 restore;
        constexpr uint32_t kEmitter = kData3, kDef = kData3 + 0x100u, kParticles = kData3 + 0x400u, kSeed = kData3 + 0x900u;
        struct Case
        {
            float dt, age, limit, timer;
            int32_t capacity, live;
        };
        // limit: C03525 allows an emission when +0x24 is negative or +0x20 (the age) is below it
        const Case cases[] = {
            {0.0f, 1.0f, -1.0f, 5.0f, 4, 2},  {-0.5f, 1.0f, -1.0f, 5.0f, 4, 2}, {0.25f, 1.0f, -1.0f, 5.0f, 4, 2},
            {0.25f, 1.0f, 100.0f, 0.25f, 4, 2}, {0.25f, 1.0f, -1.0f, 0.125f, 4, 2}, {0.25f, 1.0f, 0.5f, 0.125f, 4, 2},
            {0.25f, 1.0f, -1.0f, 5.0f, 0, 2},  {0.25f, 1.0f, -1.0f, 5.0f, 4, 0},  {0.25f, 1.0f, -1.0f, 5.0f, 4, 1},
            {0.25f, 1.0f, -1.0f, 5.0f, 1, 2},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                std::memset(mem(kData3), 0, 0x1000u);
                const float position[4] = {1.0f, 2.0f, 3.0f, 7.0f};
                std::memcpy(mem(kEmitter), position, sizeof position);
                set3(kEmitter + 0x10u, kDef);
                set3(kEmitter + 0x14u, kParticles);
                set3(kEmitter + 0x18u, 0x12340000u);
                set3(kEmitter + 0x1cu, static_cast<uint32_t>(c.live));
                setF(kEmitter + 0x20u, c.age);
                setF(kEmitter + 0x24u, c.limit);
                setF(kEmitter + 0x28u, c.timer);
                const float wind[4] = {4.0f, 8.0f, -4.0f, 9.0f}, drift[4] = {16.0f, -8.0f, 4.0f, 5.0f};
                std::memcpy(mem(kDef), wind, sizeof wind);
                std::memcpy(mem(kDef + 0xb0u), drift, sizeof drift);
                setF(kDef + 0x94u, 1.0f);
                set3(kDef + 0xc0u, static_cast<uint32_t>(c.capacity));
                setF(kDef + 0xc4u, 2.0f);
                setF(kDef + 0xc8u, 3.0f);
                // particle 0 free, 1 stays alive, 2 dies this step, 3 alive (beyond the live count of 2)
                const bool alive[4] = {false, true, true, true};
                const float life[4] = {10.0f, 10.0f, 0.125f, 10.0f};
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const uint32_t p = kParticles + 0x40u * i;
                    set3(p + 0x0cu, alive[i] ? 1u : 0u);
                    setF(p + 0x10u, 1.0f);
                    setF(p + 0x3cu, life[i]);
                }
                set3(kData_RngState_7fd890, 0x1234567u);
                set3(kSeed, 0x1234567u);
                (void)Rng_Next(gptr<uint32_t>(kSeed)); // the emission call takes the first number (it emits nothing)
                const uint32_t second = Rng_Next(gptr<uint32_t>(kSeed));
                env.prepare();
                env.ctx.f[20] = 6.5f;
                invoke<&Game_UpdateEmitter_C03519>(env, guest, kAddr_Game_UpdateEmitter_C03519, gptr<void>(kEmitter), c.dt);
                const uint32_t sp = kStack - 0x60u;
                GA2T_CHECK(getF(sp + 0x58u) == 6.5f && env.ctx.f[20] == 6.5f);
                if (guest)
                {
                    for (unsigned i = 0; i < 6u; ++i)
                        GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x20u + 8u * i) == pattern(16u + i));
                    GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x50u) == kReturn);
                }
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (c.dt <= 0.0f)
                {
                    GA2T_CHECK(getF(kEmitter + 0x20u) == c.age && getF(kEmitter) == 1.0f && getF(kParticles + 0x78u) == 0.0f);
                    continue;
                }
                GA2T_CHECK(getF(kEmitter + 0x20u) == c.age + c.dt);
                // the loop visits live particles until the capacity or the live count at entry is reached
                const bool step1 = c.capacity > 1 && c.live > 0, step2 = c.capacity > 2 && c.live > 1;
                const bool step3 = c.capacity > 3 && c.live > 2;
                GA2T_CHECK(getF(kParticles + 0x40u + 0x38u) == (step1 ? c.dt : 0.0f));
                GA2T_CHECK(getF(kParticles + 0xc0u + 0x38u) == (step3 ? c.dt : 0.0f));
                // particle 1: velocity (1, 0, 0) + wind * dt, position += velocity * dt
                GA2T_CHECK(getF(kParticles + 0x40u + 0x10u) == (step1 ? 1.0f + 4.0f * c.dt : 1.0f));
                GA2T_CHECK(getF(kParticles + 0x40u) == (step1 ? (1.0f + 4.0f * c.dt) * c.dt : 0.0f));
                if (step2)
                {
                    GA2T_CHECK(word3(kParticles + 0x80u) == 0x12340000u && word3(kParticles + 0x8cu) == 0u);
                    GA2T_CHECK(word3(kEmitter + 0x18u) == kParticles + 0x80u);
                    GA2T_CHECK(word3(kEmitter + 0x1cu) == static_cast<uint32_t>(c.live - 1));
                }
                else
                {
                    GA2T_CHECK(word3(kParticles + 0x8cu) == 1u && word3(kEmitter + 0x18u) == 0x12340000u);
                    GA2T_CHECK(word3(kEmitter + 0x1cu) == static_cast<uint32_t>(c.live));
                }
                const bool allowed = c.limit < 0.0f || c.age + c.dt < c.limit;
                const float left = c.timer - c.dt;
                if (!allowed)
                    GA2T_CHECK(getF(kEmitter + 0x28u) == c.timer && word3(kData_RngState_7fd890) == 0x1234567u);
                else if (left > 0.0f)
                    GA2T_CHECK(getF(kEmitter + 0x28u) == left && word3(kData_RngState_7fd890) == 0x1234567u);
                else
                {
                    uint32_t bits = 0x34000001u;
                    float unit;
                    std::memcpy(&unit, &bits, 4);
                    const float expect = 2.0f + 3.0f * (static_cast<float>(static_cast<int32_t>(second) >> 8) * unit);
                    GA2T_CHECK(floatBitsOf(getF(kEmitter + 0x28u)) == floatBitsOf(expect));
                    GA2T_CHECK(word3(kData_RngState_7fd890) == word3(kSeed));
                }
                for (unsigned i = 0; i < 3u; ++i)
                    GA2T_CHECK(getF(kEmitter + 4u * i) == position[i] + drift[i] * c.dt);
                GA2T_CHECK(getF(kEmitter + 12u) == 7.0f);
                GA2T_CHECK(getF(sp) == wind[0] * c.dt && getF(sp + 12u) == 9.0f);
                GA2T_CHECK(getF(sp + 0x10u) == drift[0] * c.dt && getF(sp + 0x1cu) == 5.0f);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW158Emitter);
}
GA2_END_DISC_NS

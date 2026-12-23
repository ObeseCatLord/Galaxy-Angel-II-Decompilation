// Tests of the wave t35 natives, part o: state record selection (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t35.h"
#include "ga2/field.h"
#include "test_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kS = 0x18u; // eigou-1 listing: lw 0xE0 -> 0xF8, sw 0x1A8 -> 0x1C0, 0x1AC -> 0x1C4, 0x1B0 -> 0x1C8
#else
        constexpr uint32_t kS = 0u;
#endif
        constexpr uint32_t S = 0x00360000u, kMgr = 0x00361000u, kObjA = 0x00362000u, kObjB = 0x00362100u;

        uint32_t word(const uint8_t *m, uint32_t o) { uint32_t v; std::memcpy(&v, m + o, 4); return v; }
        void setWord(uint8_t *m, uint32_t o, uint32_t v) { std::memcpy(m + o, &v, 4); }

        // the table entries: state k has the nine words 0x10000 * (k + 1) + i (the word 0x18 of the second table is a float: 0 for
        // the states 2 and 4, 1.0 otherwise)
        uint32_t t1(uint32_t state, uint32_t i) { return 0x10000u * (state + 1u) + i + 1u; }
        uint32_t t2(uint32_t state, uint32_t i)
        {
            if (i == 6)
                return (state == 2u || state == 4u) ? 0u : 0x3f800000u;
            return 0x20000u * (state + 1u) + i + 1u;
        }

        void build(float fadeWord, float word164, uint32_t oldState, uint32_t oldVariant, uint32_t flag1a8, int32_t oldIndex)
        {
            installArena();
            for (uint32_t st = 0; st < 6; ++st)
            {
                for (uint32_t i = 0; i < 9; ++i)
                    at<uint32_t>(kData_Table_2e46a8 + st * 0x24u + 4u * i) = t1(st, i);
                for (uint32_t i = 0; i < 7; ++i)
                    at<uint32_t>(kData_Table_2e48c8 + st * 0x1cu + 4u * i) = t2(st, i);
            }
            for (uint32_t o = 0xe0 + kS; o < 0x1b4 + kS; o += 4)
                at<uint32_t>(S + o) = 0xcafe0000u + o;
            at<uint32_t>(S + 0x48) = kMgr;
            at<uint32_t>(S + 0x50) = kObjA;
            at<uint32_t>(S + 0x54) = kObjB;
            at<int32_t>(S + 0xe0 + kS) = oldIndex;
            at<float>(S + 0x100 + kS) = fadeWord;
            at<float>(S + 0x164 + kS) = word164;
            at<uint32_t>(S + 0x1a8 + kS) = flag1a8;
            at<uint32_t>(S + 0x1ac + kS) = oldState;
            at<uint32_t>(S + 0x1b0 + kS) = oldVariant;
            at<uint32_t>(kObjA + 0x10) = 0x20000000u;
            at<uint32_t>(kObjB + 0x10) = 0x20000000u;
        }

        void snapshot(uint8_t *m) { std::memcpy(m, &at<uint8_t>(S), 0x1b4 + kS); }
        void copy(uint8_t *m, uint32_t dst, const uint8_t *src, uint32_t n) { std::memmove(m + dst, src, n); }
        void entry1(uint8_t *tmp, uint32_t state) { for (uint32_t i = 0; i < 9; ++i) setWord(tmp, 4u * i, t1(state, i)); }
        void entry2(uint8_t *tmp, uint32_t state) { for (uint32_t i = 0; i < 7; ++i) setWord(tmp, 4u * i, t2(state, i)); }
    } // namespace

    int runW35SelectState()
    {
        const int before = counters().failures;
        const gptr<void> self(S);
        uint8_t m[0x1b4 + kS], e[0x1b4 + kS], tmp[0x40];
        const uint32_t kNeg1f = 0xbf800000u;
        // dt <= 0: everything loaded at once
        for (float dt : {0.0f, -2.0f})
        {
            build(0.0f, 0.0f, 3, 3, 1, 0);
            snapshot(e);
            Game_SelectStateRecords_C03287(dt, self, 2, 5, 0);
            snapshot(m);
            // expected
            setWord(e, 0x1a8 + kS, 1);
            setWord(e, 0x1ac + kS, 2);
            setWord(e, 0x1b0 + kS, 5);
            entry1(tmp, 2);
            copy(e, 0xe0 + kS, tmp, 0x24);
            copy(e, 0x128 + kS, e + 0xe0 + kS, 0x24);
            copy(e, 0x104 + kS, e + 0x128 + kS, 0x24);
            entry2(tmp, 2);
            copy(e, 0x14c + kS, tmp, 0x1c);
            copy(e, 0x184 + kS, e + 0x14c + kS, 0x1c);
            copy(e, 0x168 + kS, e + 0x184 + kS, 0x1c);
            setWord(e, 0x1a4 + kS, kNeg1f);
            GA2T_CHECK(std::memcmp(m, e, 0x1b4 + kS) == 0);
            // the old object (word +0xe0 + kS = 0 -> the first pointer) was hidden, the second stays
            GA2T_CHECK((at<uint32_t>(kObjA + 0x10) & 0x20000000u) == 0u && (at<uint32_t>(kObjB + 0x10) & 0x20000000u) != 0u);
        }
        // a negative old index hides nothing
        build(0.0f, 0.0f, 3, 3, 1, -1);
        Game_SelectStateRecords_C03287(0.0f, self, 1, 0, 0);
        GA2T_CHECK((at<uint32_t>(kObjA + 0x10) & 0x20000000u) != 0u && (at<uint32_t>(kObjB + 0x10) & 0x20000000u) != 0u);
        // dt > 0 and the same state and variant with the flag set: nothing changes
        build(0.0f, 0.0f, 2, 5, 1, 0);
        snapshot(e);
        Game_SelectStateRecords_C03287(0.5f, self, 2, 5, 0);
        snapshot(m);
        GA2T_CHECK(std::memcmp(m, e, 0x1b4 + kS) == 0);
        // the compare is a whole 64-bit register compare: upper bits make the state differ
        build(0.0f, 0.0f, 2, 5, 1, 0);
        snapshot(e);
        Game_SelectStateRecords_C03287(0.5f, self, 2 + (1ll << 32), 5, 0);
        snapshot(m);
        GA2T_CHECK(std::memcmp(m, e, 0x1b4 + kS) != 0 && at<uint32_t>(S + 0x1ac + kS) == 2u);
        // dt > 0, reload path (fade word zero): records loaded into +0x104 + kS, copied to +0x128 + kS and +0xe0 + kS, zeros at +0x120 + kS / +0x124 + kS
        for (int64_t force : {0ll, 1ll, 1ll << 33})
        {
            build(0.0f, 0.0f, 3, 3, 1, 0);
            snapshot(e);
            Game_SelectStateRecords_C03287(0.5f, self, 1, 7, force);
            snapshot(m);
            setWord(e, 0x1a8 + kS, 1);
            setWord(e, 0x1b0 + kS, 7);
            setWord(e, 0x1ac + kS, 1);
            setWord(e, 0xe0 + kS, t1(1, 0));
            entry1(tmp, 1);
            copy(e, 0x104 + kS, tmp, 0x24);
            copy(e, 0x128 + kS, e + 0x104 + kS, 0x24);
            setWord(e, 0x124 + kS, 0);
            setWord(e, 0x120 + kS, 0);
            copy(e, 0xe0 + kS, e + 0x104 + kS, 0x24);
            entry2(tmp, 1);
            copy(e, 0x168 + kS, tmp, 0x1c);
            copy(e, 0x184 + kS, e + 0x168 + kS, 0x1c);
            setWord(e, 0x180 + kS, 0);
            copy(e, 0x14c + kS, e + 0x168 + kS, 0x1c);
            setWord(e, 0x1a0 + kS, 0x3f000000u);
            setWord(e, 0x1a4 + kS, 0);
            GA2T_CHECK(std::memcmp(m, e, 0x1b4 + kS) == 0);
        }
        // dt > 0, keep path (fade word and word +0x164 + kS non-zero, no force, ordinary states): the old record moves on and the
        // new one is staged with the fade words set to 1.0
        build(1.0f, 2.0f, 3, 3, 1, 0);
        snapshot(e);
        Game_SelectStateRecords_C03287(0.25f, self, 1, 9, 0);
        snapshot(m);
        setWord(e, 0x1a8 + kS, 1);
        setWord(e, 0x1b0 + kS, 9);
        setWord(e, 0x1ac + kS, 1);
        setWord(e, 0xe0 + kS, t1(1, 0));
        copy(e, 0x104 + kS, e + 0xe0 + kS, 0x24);
        entry1(tmp, 1);
        copy(e, 0x128 + kS, tmp, 0x24);
        setWord(e, 0x148 + kS, 0x3f800000u);
        setWord(e, 0x144 + kS, 0x3f800000u);
        copy(e, 0x168 + kS, e + 0x14c + kS, 0x1c);
        entry2(tmp, 1);
        copy(e, 0x184 + kS, tmp, 0x1c); // the table word +0x18 of the state 1 is 1.0 (not zero): the record itself
        setWord(e, 0x1a0 + kS, 0x3e800000u);
        setWord(e, 0x1a4 + kS, 0);
        GA2T_CHECK(std::memcmp(m, e, 0x1b4 + kS) == 0);
        // the same with a table word +0x18 of zero (states 2 and 4): the old second record is kept and its last word zeroed
        build(1.0f, 2.0f, 0, 3, 1, 0);
        snapshot(e);
        Game_SelectStateRecords_C03287(0.25f, self, 2, 9, 0);
        snapshot(m);
        setWord(e, 0x1a8 + kS, 1);
        setWord(e, 0x1b0 + kS, 9);
        setWord(e, 0x1ac + kS, 2);
        setWord(e, 0xe0 + kS, t1(2, 0));
        copy(e, 0x104 + kS, e + 0xe0 + kS, 0x24);
        entry1(tmp, 2);
        copy(e, 0x128 + kS, tmp, 0x24);
        setWord(e, 0x148 + kS, 0x3f800000u);
        setWord(e, 0x144 + kS, 0x3f800000u);
        copy(e, 0x168 + kS, e + 0x14c + kS, 0x1c);
        copy(e, 0x184 + kS, e + 0x14c + kS, 0x1c);
        setWord(e, 0x19c + kS, 0);
        setWord(e, 0x1a0 + kS, 0x3e800000u);
        setWord(e, 0x1a4 + kS, 0);
        GA2T_CHECK(std::memcmp(m, e, 0x1b4 + kS) == 0);
        // The keep path is left (reload) when the old or the new state is in the forced ranges. The listings: new state - 0xb < 4,
        // old state - 0xb < 5 (zettai 0x1cf358 .. 0x1cf374); eigou-1 new state - 0xd < 6, old state - 0xd < 7 (0x1f0db0 .. 0x1f0dcc).
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t firstForced = 0xdu, lastNew = 0x12u, lastOld = 0x13u;
#else
        const uint32_t firstForced = 0xbu, lastNew = 0xeu, lastOld = 0xfu;
#endif
        const auto reloaded = [] { return at<uint32_t>(S + 0x120 + kS) == 0u && at<uint32_t>(S + 0x124 + kS) == 0u; };
        for (uint32_t oldState : {3u, 0xau, 0xbu, 0xcu, 0xdu, 0xeu, 0xfu, 0x10u, 0x12u, 0x13u, 0x14u})
        {
            build(1.0f, 2.0f, oldState, 3, 1, 0);
            Game_SelectStateRecords_C03287(0.25f, self, 1, 9, 0);
            GA2T_CHECK(reloaded() == (oldState >= firstForced && oldState <= lastOld));
        }
        // the new state's record lies past the six seeded ones; only the path taken is checked
        for (uint32_t newState : {3u, 0xau, 0xbu, 0xcu, 0xdu, 0xeu, 0xfu, 0x12u, 0x13u})
        {
            build(1.0f, 2.0f, 3, 3, 1, 0);
            Game_SelectStateRecords_C03287(0.25f, self, newState, 9, 0);
            GA2T_CHECK(reloaded() == (newState >= firstForced && newState <= lastNew));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35SelectState);
} // namespace tests
GA2_END_DISC_NS

// Wave t35, game: sum of two entry positions clamped by half limits (cluster C02807).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "ga2/abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001befd0, eigou-1 0x001c4b08, eigou-2 0x001bfb68; cluster C02807
// descriptive name: the entries of the game table (kData_GamePtr_2cca6c) named by the index bytes 0 and 1 of self
// (Common_GetIndexedByte2 / 2B) have a position vector at +0x190; their sum (all four lanes, on VU0) is written back to the
// position of the second entry after each of its x, y and z lanes was limited to half of the matching float of
// Game_FieldAddr500 (the limit and the compare in soft double precision: Libgcc_*). A lane whose magnitude is above the half
// limit becomes +half (positive lane) or -half. vf4 and vf5 are left holding the sum and the second position, $t9 the result.
int32_t Game_ClampPositionSum_C02807(gptr<void> self)
{
    namespace vu = ::ga2::vu0;
    const gptr<void> game0(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(EIGOU_1)
    const int32_t indexA = Common_GetIndexedByte2B(self, 0u);
    const uint32_t entryA = Game_GetTableWord174(game0, indexA);
#else
    const int32_t indexA = Common_GetIndexedByte2(self, 0u);
    const uint32_t entryA = Game_GetTableWord178(game0, indexA);
#endif
    const gptr<void> game1(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(EIGOU_1)
    const int32_t indexB = Common_GetIndexedByte2B(self, 1u);
    const uint32_t entryB = Game_GetTableWord174(game1, indexB);
#else
    const int32_t indexB = Common_GetIndexedByte2(self, 1u);
    const uint32_t entryB = Game_GetTableWord178(game1, indexB);
#endif
    float a[4], b[4];
    for (int i = 0; i < 4; ++i)
        a[i] = at<float>(entryA + 0x190u + 4u * static_cast<uint32_t>(i));
    for (int i = 0; i < 4; ++i)
        b[i] = at<float>(entryB + 0x190u + 4u * static_cast<uint32_t>(i));
    vu::Vec vf4 = _mm_loadu_ps(a);
    vu::Vec vf5 = _mm_loadu_ps(b);
    vf4 = vu::add<vu::XYZW>(vf4, vf4, vf5);
    float sum[4];
    _mm_storeu_ps(sum, vf4);
    const gptr<void> fields = Game_FieldAddr500(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)));
    float limit[4];
    for (int i = 0; i < 4; ++i)
        limit[i] = at<float>(fields.addr + 4u * static_cast<uint32_t>(i));
    for (int k = 0; k < 3; ++k)
    {
        const uint64_t dLimit = Libgcc_extendsfdf2(limit[k]);
        const uint64_t dHalf = Libgcc_muldf3(dLimit, 0x3FE0000000000000ull);
        const float half = Libgcc_truncdfsf2(dHalf);
        uint64_t dValue = Libgcc_extendsfdf2(sum[k]);
        if (Libgcc_cmpdf2(dValue, 0ull) < 0)
            dValue = Libgcc_subdf3(0ull, dValue);
        if (Libgcc_cmpdf2(dValue, Libgcc_extendsfdf2(half)) > 0)
            sum[k] = (0.0f < sum[k]) ? half : -half;
    }
    const vu::Vec result = _mm_loadu_ps(sum);
    ::ga2::store128(entryB + 0x190u, _mm_castps_si128(result));
    vu::set(4, vf4);
    vu::set(5, vf5);
    ::ga2::setGpr128(25, _mm_castps_si128(result));
    return 0;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001ba248, eigou-1 0x001bfcb0, eigou-2 0x001bade0; cluster C02719
// descriptive name: finds the next usable entry of the game table (Game_GetTableWord178; 174 on eigou-1) after the cursor
// word at self + 0x188, going round the 7 (13 on eigou-1) slots. An entry is usable with the word at +0x3bc (+0x3ec) set and a
// positive word at +0x204 (+0x208); the first one found sets *out to -1.0 and remembers its slot. A usable entry whose
// Game_GetWord2F4 is 2 or 3 and which has a link (+0x340; +0x360) is measured to it (VU0 distance, vsqrt, of the positions at
// +0x190); the first one below 5000.0 is returned at once with its distance in *out and the cursor behind it. Otherwise one
// of the measured entries is drawn by Common_RandomNext31 (distance to *out, the cursor behind it, the table word of the slot
// after it is returned); with none measured but a usable entry the cursor goes behind the first usable slot and the table
// word of the slot after it is returned; with no usable entry 0 is returned. vf4, vf5, Q and $t9 are left as the original
// leaves them.
gptr<void> Game_FindNextEntry_C02719(gptr<void> self, gptr<float> out)
{
    namespace vu = ::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kSlots = 13;
    constexpr uint32_t kOffA = 0x3ecu, kOffB = 0x208u, kOffLink = 0x360u;
#else
    constexpr int32_t kSlots = 7;
    constexpr uint32_t kOffA = 0x3bcu, kOffB = 0x204u, kOffLink = 0x340u;
#endif
    auto tableWord = [](int32_t slot) {
#if GA2_DISC_IS(EIGOU_1)
        return Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), slot);
#else
        return Game_GetTableWord178(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), slot);
#endif
    };
    // signed remainder as the compiler's div / mfhi gives it
    auto rem = [](int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<int64_t>(a) % static_cast<int64_t>(b)); };
    int32_t slotIndex[kSlots];
    float slotDistance[kSlots];
    for (int i = 0; i < kSlots; ++i)
    {
        slotIndex[i] = -1;
        slotDistance[i] = 0.0f;
    }
    int32_t measured = 0;
    int32_t first = -1;
    int32_t cursor = field<int32_t>(self, 0x188);
    for (int32_t pass = 0; pass < kSlots; ++pass)
    {
        const int32_t next = cursor + 1;
        const gptr<void> entry(tableWord(next));
        if (entry.addr != 0u && field<uint32_t>(entry, kOffA) != 0u && field<int32_t>(entry, kOffB) > 0)
        {
            if (first < 0)
            {
                *out = -1.0f;
                first = cursor;
            }
            const uint32_t link = field<uint32_t>(entry, kOffLink);
            const uint32_t kind = Game_GetWord2F4(entry);
            if (link != 0u && (kind == 2u || kind == 3u))
            {
                vu::Vec vf4 = vu::lqc2(entry.addr + 0x190u);
                const vu::Vec vf5 = vu::lqc2(link + 0x190u);
                vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
                vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
                vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
                vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
                const float q = vu::sqrt(vu::lane<vu::x>(vf4));
                vu::set(4, vf4);
                vu::set(5, vf5);
                vu::setQ(q);
                if (auto *ctx = ::ga2::g_env.ctx)
                    ::ga2::abi::setScalarReg(ctx->r[25], static_cast<int64_t>(static_cast<int32_t>(vu::bits(q))));
                slotDistance[measured] = q;
                slotIndex[measured] = cursor;
                ++measured;
                if (q < ::ga2::floatFromBits(0x459C4000u))
                {
                    *out = q;
                    field<int32_t>(self, 0x188) = rem(next, kSlots);
                    return entry;
                }
            }
        }
        cursor = rem(next, kSlots);
    }
    if (measured <= 0)
    {
        if (first < 0)
            return gptr<void>(0u);
        field<int32_t>(self, 0x188) = rem(first + 1, kSlots);
        return gptr<void>(tableWord(first + 1));
    }
    const int32_t pick = rem(static_cast<int32_t>(Common_RandomNext31()), measured);
    const int32_t chosen = slotIndex[pick];
    *out = slotDistance[pick];
    field<int32_t>(self, 0x188) = rem(chosen + 1, kSlots);
    return gptr<void>(tableWord(chosen + 1));
}
#endif
GA2_END_DISC_NS

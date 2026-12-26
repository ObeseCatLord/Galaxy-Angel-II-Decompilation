#include "ga2gen.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

// Page offsets from the five entry points, in disc order.
constexpr uint32_t bankSlots[]{0x2d3be4, 0x2f01e4, 0x2d56e4, 0x2fe2e4, 0x2f12a4};
constexpr uint32_t selections[]{0x3c, 0xbc, 0x3c, 0xdc, 0xbc};
constexpr uint32_t rowSlots[]{0x58, 0xd8, 0x58, 0xf8, 0xd8};
constexpr uint32_t recordSlots[]{0x64, 0xe8, 0x64, 0x108, 0xe8};
constexpr uint32_t recordSizes[]{0x9c, 0xa0, 0x9c, 0xbc, 0xb8};
constexpr uint32_t outputs[]{0x5c54, 0x7324, 0x5c5c, 0x769c, 0x7328};
constexpr uint32_t modes[]{4, 4, 4, 6, 3};
constexpr uint32_t page = 0x900000, result = 0x901000, object = 0x902000;
constexpr uint32_t bank = 0x903000, children = 0x904000, keys = 0x905000, child = 0x906000;
constexpr uint32_t rows = 0x907000, records = 0x908000, scene = 0x909000, data = 0x910000;
constexpr uint32_t selection = selections[GA2_DISC], timer = selection + 0x18;
constexpr uint32_t rowSize = GA2_FAMILY_IS(A) ? 0x7c : 0x8c;
constexpr uint32_t window = GA2_FAMILY_IS(A) ? 0x60 : 0x70;
constexpr uint32_t command = result + (GA2_DISC_IS(EIGOU_1) ? 0x1c : 0x18);
constexpr uint32_t output = data + outputs[GA2_DISC];

void prepare(Env &env, uint32_t selected, bool enabled, bool active)
{
    env.prepare();
    put32(page, result);
    put32(page + 8, enabled);
    put32(page + (GA2_FAMILY_IS(A) ? 0x18 : 0x1c), object);
    put32(object + 8, 4);
    put32(object + 0x10, active ? 4 : 0);
    put32(page + selection, selected);
    put32(page + selection + 4, 3);
    put32(page + selection + 8, selected);
    put32(page + rowSlots[GA2_DISC], rows);
    put32(page + recordSlots[GA2_DISC], records);
    put32(page + timer, floatBitsOf(0.25f));
    put32(page + timer - 12, floatBitsOf(37.f));
    put32(page + timer - 8, floatBitsOf(19.f));
    put32(page + timer - 4, floatBitsOf(7.f));
    put32(bankSlots[GA2_DISC], bank);
    put32(bankSlots[GA2_DISC] + 4, scene);
    put32(scene + 0x1c, data);
    put32(bank + 0x24, children);
    put32(children, child);
    put32(children + 0x48, keys);
    vtableSlot(child, child + 0x100, 0x20, 4, stubAddress(0));
    vtableSlot(child, child + 0x100, 0x10, 8, stubAddress(1));
    for (unsigned key : {1u, 2u, 5u, 6u})
        put32(keys + key * 4, key);
    // All voice slots are busy, so the sound calls return after scanning them.
    put32(kData_Word_VoiceManager_t227, 0x920000);
    for (unsigned i = 0; i < 24; ++i)
        put32(0x920008 + 4 * i, 0x921000);
    put32(0x921008, 3);
    for (unsigned i = 0; i < 3; ++i)
    {
        put32(command + 4 * i, 0xfeedu);
        const uint32_t row = rows + rowSize * i;
        put32(row + window, floatBitsOf(3.f + i));
        put32(row + window + 0x10, floatBitsOf(2.f));
        put32(row + window + 0x14, floatBitsOf(6.f));
        put32(row + window + 0x18, floatBitsOf(2.f));
        const uint32_t record = records + i * recordSizes[GA2_DISC];
        put32(record, 0x1234u + i);
        put32(record + 4, 0x8042u);
        put32(record + 8, 0x6578u + i);
        put32(record + 0x10, 3);
        put32(record + 0x14, 1);
    }
    for (unsigned i = 0; i <= 0x31; ++i)
        put32(output + 4 * i, 0xbeefu);
}

void runPage(Env &env, bool guest, float step)
{
    (void)invoke<&COmakeScoreAttackPage_vfn_2>(env, guest,
        kAddr_COmakeScoreAttackPage_vfn_2, step, gptr<void>(page));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(kStack - 0x10) == 0x3f000014u);
}

void windows(bool guest, bool enabled, bool active)
{
    Env env;
    if (!env.ok)
        return;
    prepare(env, 1, enabled, active);
    runPage(env, guest, 0.125f);
    GA2T_CHECK(stubs().seen.size() == (enabled && active ? 4u : 0u));
    for (unsigned i = 0; i < 3; ++i)
    {
        const float expected = 3.f + i + (!active && i < 2 ? 0.125f : 0.f);
        const uint32_t row = rows + i * rowSize;
        GA2T_CHECK(get32(row + window) == floatBitsOf(expected));
        if (!active && i < 2)
            GA2T_CHECK(get32(row + window + 4) == floatBitsOf(i == 0 ? 0.4375f : 0.0625f));
    }
}

void animation(bool guest, float step, float expectedTime, float expectedPosition)
{
    Env env;
    if (!env.ok)
        return;
    prepare(env, 1, true, true);
    put32(page + timer, floatBitsOf(0.125f));
    // Curve 6 at (0.125 + 0.0625) * 4 = 0.75, sample 75 is 1/4.
    put16(kData_CurveTable + 2 * 675, 1024);
    runPage(env, guest, step);
    GA2T_CHECK(get32(page + timer) == floatBitsOf(expectedTime));
    GA2T_CHECK(get32(page + timer - 12) == floatBitsOf(expectedPosition));
    const float start = GA2_FAMILY_IS(A) ? 103.f : 95.f;
    GA2T_CHECK(get32(rows + window - 4) == floatBitsOf(start - expectedPosition));
    GA2T_CHECK(get32(rows + window) == floatBitsOf(3.f));
}

void navigate(bool guest, uint32_t selected, bool previous, uint32_t expected)
{
    Env env;
    if (!env.ok)
        return;
    prepare(env, selected, true, true);
    stubs().results[0] = {previous, 1};
    runPage(env, guest, 0.0625f);
    GA2T_CHECK(get32(page + selection) == expected);
    GA2T_CHECK(stubs().served[0] == (previous ? 1u : 2u));
    if (selected != expected)
        for (unsigned i = 0; i < 3; ++i)
            GA2T_CHECK(get32(rows + i * rowSize) == (i == expected));
    else
        GA2T_CHECK(get32(page + timer - 12) == floatBitsOf(37.f));
}

void confirm(bool guest, bool accept, bool available)
{
    Env env;
    if (!env.ok)
        return;
    prepare(env, 1, true, true);
    const uint32_t record = records + recordSizes[GA2_DISC];
    if (!available)
        put32(record + (GA2_DISC_IS(EIGOU_1) ? 0x14 : 0x10), 0);
    stubs().results[1] = {accept, 1};
    runPage(env, guest, 0.0625f);
    GA2T_CHECK(stubs().served[1] == (accept ? 1u : 2u));
    if (accept && !available && !GA2_FAMILY_IS(A))
    {
        GA2T_CHECK(get32(command) == 0xfeedu);
        GA2T_CHECK(get32(output) == 0xbeefu);
        return;
    }
    GA2T_CHECK(get32(command) == (accept ? (GA2_DISC_IS(EIGOU_1) ? 9u : 10u) : 2u));
    GA2T_CHECK(get32(command + 4) == modes[GA2_DISC]);
    GA2T_CHECK(get32(command + 8) == (accept ? 0x12358042u : 0u));
    const unsigned copies = GA2_FAMILY_IS(A) ? 5 : 6;
    for (unsigned i = 0; i < copies; ++i)
        GA2T_CHECK(get32(output + 4 * i) == (accept ? 0x6579u : 0xbeefu));
    GA2T_CHECK(get32(output + 4 * copies) == 0xbeefu);
    GA2T_CHECK(get32(output + (GA2_FAMILY_IS(A) ? 0x50 : 0x60)) == (accept ? 0u : 0xbeefu));
    GA2T_CHECK(get32(output + 0xc4) == (accept && GA2_DISC_IS(EIGOU_1) ? 3u : 0xbeefu));
}
}

int runWT426C01142()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        windows(guest, false, false);
        windows(guest, false, true);
        windows(guest, true, false);
        animation(guest, 0.0625f, 0.1875f, 10.f);
        animation(guest, 0.125f, 0.25f, 19.f);
        animation(guest, 0.1875f, 0.25f, 19.f);
        navigate(guest, 1, true, 0);
        navigate(guest, 0, true, 0);
        navigate(guest, 1, false, 2);
        navigate(guest, 2, false, 2);
        confirm(guest, true, true);
        confirm(guest, true, false);
        confirm(guest, false, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runWT426C01142);
}
GA2_END_DISC_NS

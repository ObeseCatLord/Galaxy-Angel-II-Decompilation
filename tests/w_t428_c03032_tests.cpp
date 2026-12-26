// Projection along a transformed axis and timer expiry through both entry paths.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/data_addr_wave_t198.h"
#include "w_t115_support.h"
#include <cmath>



GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object = 0x00951000u;
constexpr uint32_t game = 0x00952000u;
constexpr uint32_t rangeRecord = 0x00953000u;
constexpr uint32_t modelRecord = 0x00954000u;
constexpr uint32_t selected = 0x00955000u;
constexpr uint32_t transferTarget = 0x00958000u;
constexpr uint32_t radiusHandle = 0x00959000u;
constexpr uint32_t radiusEntries = 0x00959100u;
constexpr uint32_t radiusRecords = 0x00959200u;
constexpr uint32_t radiusRecord = 0x00959300u;
constexpr uint32_t radiusObject = 0x00959400u;

#if GA2_FAMILY_IS(A)
constexpr uint32_t modeOffset = 0x448u;
#else
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t modeOffset = 0x4f0u;
#else
constexpr uint32_t modeOffset = 0x450u;
#endif
#endif

void seedProjection(uint32_t matrix)
{
    // Third row is the projection axis. The fourth supplies the ray origin.
    put32(matrix + 0x20u, floatBitsOf(0.5f));
    put32(matrix + 0x24u, floatBitsOf(-1.0f));
    put32(matrix + 0x28u, floatBitsOf(2.0f));
    put32(matrix + 0x30u, floatBitsOf(3.0f));
    put32(matrix + 0x34u, floatBitsOf(6.0f));
    put32(matrix + 0x38u, floatBitsOf(8.0f));
    put32(matrix + 0x3cu, floatBitsOf(1.0f));
}

void project(bool guest, bool enabled, bool expire)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    std::memset(mem(object), 0, 0x100u);
    std::memset(mem(game), 0, 0x700u);
    std::memset(mem(rangeRecord), 0, 0x300u);
    std::memset(mem(modelRecord), 0, 0x200u);
    std::memset(mem(selected), 0, 0x900u);
    put32(kData_GamePtr_2cca6c, game);
    put32(kData_Word_C00090_HandleTable_t131, 0x00956000u);
    put32(object + 0x30u, 0u);
    put32(object + 0x64u, rangeRecord);
    constexpr uint32_t matrix = 0x00957000u;
    put32(object + 0x80u, modelRecord);
    put32(object + 0x84u, floatBitsOf(expire ? 0.0f : 2.0f));
    put32(object + 0x88u, matrix);
    put32(object + 0x8cu, enabled ? 1u : 0u);
    put32(rangeRecord + 0xcu, floatBitsOf(2.0f));
    put32(rangeRecord + 0x14u, 13u);
    put32(rangeRecord + 0x20u, 15u);
    put32(modelRecord + 0x168u, 0u);
    seedProjection(matrix);
#if GA2_FAMILY_IS(A)
    put32(game + modeOffset, 0u);
    put32(game + 0x174u, selected);
    put32(selected + 0x364u, 0u); // no slot in the C06807 scan
    put32(selected + 0x278u, 1u);  // amount scale is read before that scan
#else
    put32(game + modeOffset, 9u); // Both probe searches reject this mode.
    put32(game + 0x178u, selected);
#if GA2_DISC_IS(EIGOU_1)
    put32(selected + 0x2d8u, 0x3f800000u);
#else
    put32(selected + 0x2c4u, 0x3f800000u);
#endif
#endif

    invoke<&C03032>(env, guest, kAddr_C03032, 0.25f, gptr<void>(object));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(object + 0x68u) == floatBitsOf(3.0f));
    GA2T_CHECK(get32(object + 0x6cu) == floatBitsOf(6.0f));
    GA2T_CHECK(get32(object + 0x70u) == floatBitsOf(8.0f));
    GA2T_CHECK(get32(object + 0x74u) == floatBitsOf(4.0f));
    GA2T_CHECK(get32(object + 0x78u) == floatBitsOf(4.0f));
    GA2T_CHECK(get32(object + 0x7cu) == floatBitsOf(12.0f));
    GA2T_CHECK(get32(object + 0x84u) == floatBitsOf(expire ? -0.25f : 1.75f));
    GA2T_CHECK(get32(object + 0x8cu) == (enabled ? 1u : 0u));
}

#if !GA2_FAMILY_IS(A)
void hitTransfer(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    std::memset(mem(object), 0, 0x100u);
    std::memset(mem(game), 0, 0x700u);
    std::memset(mem(rangeRecord), 0, 0x300u);
    std::memset(mem(modelRecord), 0, 0x200u);
    std::memset(mem(selected), 0, 0x900u);
    std::memset(mem(transferTarget), 0, 0x900u);
    put32(kData_GamePtr_2cca6c, game);
    put32(kData_Holder_t64, game);
    put32(kData_Word_C00090_HandleTable_t131, 0x00956000u);
    put32(kData_Word_SlgFrame_t198, 0x00abcde0u);
    put32(object + 0x30u, 0u);
    put32(object + 0x64u, rangeRecord);
    put32(object + 0x80u, modelRecord);
    put32(object + 0x84u, floatBitsOf(2.0f));
    seedProjection(0x00957000u);
    put32(object + 0x88u, 0x00957000u);
    // Preserve the probe amount and enable the receiving slot on Eigou 1.
    put32(game + (GA2_DISC_IS(EIGOU_1) ? 0x764u : 0x6a0u), 1u);
    if (GA2_DISC_IS(EIGOU_1)) put32(transferTarget + 0x2ccu, 1u);
    put32(object + 0x8cu, 1u);
    put32(object + 0x90u, 0x00abcde0u); // suppress task creation after the real intersection
    put32(rangeRecord + 0xcu, floatBitsOf(2.0f));
    put32(rangeRecord + 0x14u, 13u);
    put32(rangeRecord + 0x20u, 15u);
    put32(modelRecord + 0x168u, 0u); // C01652 owner-list index, also copied into the transfer request
    put32(modelRecord + 0x18u, floatBitsOf(100.0f));
    put32(game + modeOffset, 0u); // C01652 walks record zero's signed-byte slot list
    put32(game + 0x178u, selected);
    put32(game + 0x178u + 10u * 4u, transferTarget);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t listOffset = 0x904u, aliveOffset = 0x3ecu, scaleOffset = 0x964u;
    constexpr uint32_t hpOffset = 0x208u, validOffset = 0x3ecu, hitOffset = 0x50u;
    constexpr uint32_t amountOffset = 0x2e4u, spentOffset = 0x754u, receivedOffset = 0x758u;
#else
    constexpr uint32_t listOffset = 0x804u, aliveOffset = 0x3bcu, scaleOffset = 0x85cu;
    constexpr uint32_t hpOffset = 0x204u, validOffset = 0x3bcu, hitOffset = 0x4cu;
    constexpr uint32_t amountOffset = 0x2d0u, spentOffset = 0x674u, receivedOffset = 0x678u;
#endif
    const int8_t listIndex = 0;
    const int8_t end = -1;
    std::memcpy(mem(game + listOffset), &listIndex, 1u);
    std::memcpy(mem(game + listOffset + 1u), &end, 1u);
    put32(selected + 0x174u, 0u); // the holder list record selected by the probe owner
    put32(selected + 0x168u, 10u); // range base 10; slot hit id used by C01654
    put32(selected + 0x16cu, 1u); // live state, distinct from the excluded state 10/0x14
    put32(selected + aliveOffset, 1u);
    put32(selected + scaleOffset, floatBitsOf(1.0f));
    put32(selected + 0x190u, floatBitsOf(3.5f));
    put32(selected + 0x194u, floatBitsOf(5.0f));
    put32(selected + 0x198u, floatBitsOf(10.0f)); // center lies inside the generated probe segment's sphere
    // Game_GetFloatByState16C resolves the radius through Common_CurrentRecordWord4.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t radiusTableOffset = 0x76cu;
#else
    constexpr uint32_t radiusTableOffset = 0x68cu;
#endif
    put32(selected + radiusTableOffset, radiusHandle);
    put32(radiusHandle + 0x50u, 0u);
    put32(radiusHandle + 0x44u, radiusEntries);
    put32(radiusHandle + 0x24u, radiusRecords);
    put32(radiusEntries, 0x00959500u);
    put32(0x00959500u, 0u);
    put32(radiusRecords, radiusRecord);
    put32(radiusRecord + 4u, radiusObject);
    put32(radiusObject + 0x20u, 0x00959600u);
    put32(0x00959600u + 0x24u, floatBitsOf(1.5f));

    put32(transferTarget + validOffset, 1u);
    put32(transferTarget + 0x168u, 77u); // nonzero and different from current index, allowing transfer amount application
    put32(transferTarget + hpOffset, 100u);
    put32(transferTarget + amountOffset, floatBitsOf(1.0f));
    put32(selected + validOffset, 1u);
    put32(selected + receivedOffset, 0u);

    invoke<&C03032>(env, guest, kAddr_C03032, 0.25f, gptr<void>(object));

    GA2T_CHECK(env.preserved());
    const uint32_t frameSp = kStack - 0x100u; // C03032 uses a 0x100-byte frame on these non-A discs.
    GA2T_CHECK(get32(frameSp + hitOffset) == 10u); // C01652 returned the configured slot's hit id
    GA2T_CHECK(get32(frameSp + 0x80u) == 10u);
    GA2T_CHECK(get32(frameSp + 0x84u) == 13u);
    GA2T_CHECK(get32(frameSp + 0x88u) == 0u);
    GA2T_CHECK(get32(frameSp + 0x8cu) == 15u);
    GA2T_CHECK(get32(object + 0x8cu) == 0u); // hit transfer consumes the pending flag
    GA2T_CHECK(get32(transferTarget + hpOffset) == 87u);
    GA2T_CHECK(get32(transferTarget + spentOffset) == 13u);
    GA2T_CHECK(get32(selected + receivedOffset) == 13u);
    // The sphere center lies halfway along (1,-2,4). Move back one
    // radius along the unit direction to obtain the near intersection.
    const float t = 0.5f - 1.5f / std::sqrt(21.f);
    GA2T_CHECK(std::fabs(floatOf(get32(object + 0x74u)) - (3.f + t)) < 0.0001f);
    GA2T_CHECK(std::fabs(floatOf(get32(object + 0x78u)) - (6.f - 2.f*t)) < 0.0001f);
    GA2T_CHECK(std::fabs(floatOf(get32(object + 0x7cu)) - (8.f + 4.f*t)) < 0.0001f);
    GA2T_CHECK(get32(object + 0x84u) == floatBitsOf(1.75f));
}
#endif
}

int runW428C03032()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        project(guest, false, false);
        project(guest, true, false);
        project(guest, true, true);
#if !GA2_FAMILY_IS(A)
        hitTransfer(guest);
#endif
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW428C03032);
}
GA2_END_DISC_NS

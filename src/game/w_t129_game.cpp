// t129, game: small natives: C02206, C01821, C03954, C04097, C04030 and C06920 (the ones that call through a pointer are in
// w_t129_thunk.cpp, so this file has no indirect call).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t129.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The register image of a 32 bit result (addu / addiu / lw sign-extend).
    inline uint64_t sx32(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x18eda0, eigou-1 0x194400, eigou-2 0x18f900; cluster C02206 (no code on zettai and mugen-2)
// Descriptive name. Converts the two integer arguments (low words, cvt.s.w) to floats and runs Game_SetCgListPositions with them
// on the three embedded list objects at +0x890, +0x8B4, +0x8D8 (+0x998, +0x9BC, +0x9E0 on eigou-1). f20 / f21 hold the floats
// across the calls (the callee-saved registers the original spills: f21 at 0x18, f20 at 0x10, s0 at 0, ra at 8 of a 0x20 frame).
void Game_SetCgListPositionsFromInts_C02206(gptr<void> self, int32_t x, int32_t y)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFirst = 0x998u, kSecond = 0x9bcu, kThird = 0x9e0u;
#else
    constexpr uint32_t kFirst = 0x890u, kSecond = 0x8b4u, kThird = 0x8d8u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint32_t>(frame.addr() + 0x18u, std::bit_cast<uint32_t>(ctx->f[21]));
    const float savedF21 = ctx->f[21];
    ::ga2::store<uint32_t>(frame.addr() + 0x10u, std::bit_cast<uint32_t>(ctx->f[20]));
    const float savedF20 = ctx->f[20];
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const float fx = static_cast<float>(x);
    const float fy = static_cast<float>(y);
    ctx->f[21] = fy;
    ctx->f[20] = fx;
    Game_SetCgListPositions(gptr<void>(self.addr + kFirst), fx, fy);
    Game_SetCgListPositions(gptr<void>(self.addr + kSecond), fx, fy);
    Game_SetCgListPositions(gptr<void>(self.addr + kThird), fx, fy);
    ctx->f[21] = savedF21;
    ctx->f[20] = savedF20;
}
#endif

// orig zettai 0x169a80, mugen-1 0x1744b0, mugen-2 0x16b520, eigou-1 0x178170, eigou-2 0x174fd0; cluster C01821
// Descriptive name. The index is the low byte of the second argument; only 0..2 are looked at: the 0x38 byte entry's word at
// +0x1c (entry = self + index * 0x38) is compared, as a sign-extended word, with the whole second argument and when equal
// Game_ReleaseTableEntry_C01814(self, index) runs and its result is returned. Otherwise v0 is what the listing leaves: index * 7
// for an index above 2 (the subu in the branch delay slot), the entry address (32 bit sum) for a mismatch. Frame 0x10: ra at 0.
uint64_t Game_ReleaseEntryIfIdMatches_C01821(uint64_t self, uint64_t id)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const uint32_t index = static_cast<uint32_t>(id) & 0xffu;
    const uint32_t times7 = (index << 3) - index;
    if (!(index < 3u))
        return sx32(times7);
    const uint32_t entry = static_cast<uint32_t>(self) + (times7 << 3);
    if (sx32(field<uint32_t>(gptr<void>(entry), 0x1cu)) != id)
        return sx32(entry);
    return Game_ReleaseTableEntry_C01814(self, static_cast<int32_t>(index));
}

// orig zettai 0x1f8478, mugen-1 0x211a30, mugen-2 0x1f9f20, eigou-1 0x21e0c8, eigou-2 0x212790; cluster C03954
// Descriptive name. When Game_GetBit0OfWord4 is not zero nothing else happens (v0 is that bit); otherwise bit 0 of the word at
// +4 is set, then Game_SetRaHandleIndexedBitsAndVisible_C03959(self, 1), Game_UpdateCgDisplayFromFlags_C03936(self) and
// Game_StoreReturnValue_C04183(word at +0x18) run, and v0 is the last one's result. Frame 0x10: s0 at 0, ra at 8.
uint64_t Game_SetBit0AndRefresh_C03954(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t already = Game_GetBit0OfWord4(self);
    if (already != 0u)
        return already;
    field<uint32_t>(self, 4u) = field<uint32_t>(self, 4u) | 1u;
    Game_SetRaHandleIndexedBitsAndVisible_C03959(self, 1u);
    Game_UpdateCgDisplayFromFlags_C03936(self);
    return sx32(static_cast<uint32_t>(Game_StoreReturnValue_C04183(gptr<void>(field<uint32_t>(self, 0x18u)))));
}

// orig zettai 0x2006b8, mugen-1 0x219d58, mugen-2 0x202160, eigou-1 0x226958, eigou-2 0x21adc8; cluster C04097
// Descriptive name. Looks the string up in the table of three (name pointer, value) pairs at kData_Table_C04097_2e61c0_t129 with
// Libc_strcmp, in order, and returns the value word of the first equal name; 3 when none matches. Frame 0x20: s0 at 0, s1 at 8,
// s2 at 0x10, ra at 0x18.
int32_t Game_FindNamedValue_C04097(gptr<const char> name)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    uint32_t entry = kData_Table_C04097_2e61c0_t129;
    uint32_t count = 0u;
    do
    {
        const int32_t difference = Libc_strcmp(gptr<const char>(at<uint32_t>(entry)), name);
        ++count;
        if (difference == 0)
            return at<int32_t>(entry + 4u);
        entry += 8u;
    } while (count < 3u);
    return 3;
}

// orig zettai 0x1fc840, mugen-1 0x215df0, mugen-2 0x1fe2e8, eigou-1 0x222768, eigou-2 0x216b50; cluster C04030
// Descriptive name. With a non-negative index (the whole register) takes the list node Common_ListNodeAt(word at +4, index) and
// maps the halfword at +0xA of the node to a code: 0 -> 3, 1 -> 0, 2 -> 1, 3 -> 2, anything else -> 3. No node (or a negative
// index) gives 3. Frame 0x10: ra at 0.
int32_t Game_ClassifyListNode_C04030(gptr<void> self, int64_t index)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    gptr<void> node(0u);
    if (index >= 0)
        node = Common_ListNodeAt(gptr<void>(field<uint32_t>(self, 4u)), static_cast<uint32_t>(index));
    if (node.addr == 0u)
        return 3;
    const uint32_t kind = field<uint16_t>(node, 0xAu);
    if (kind == 2u)
        return 1;
    if (kind >= 3u)
        return kind == 3u ? 2 : 3;
    return kind == 1u ? 0 : 3;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x185a28, mugen-2 0x1874c8; cluster C06920 (no code on the other discs)
// Descriptive name. When Game_RangeBaseOfWord168 is 10 the floats at +0x6A0 and +0x6A4 (the embedded object at +0x650, words
// +0x50 and +0x54) are copied to the addresses in the second and third arguments. Returns the range base xor 10 (the xori the
// listing leaves in v0). Frame 0x20: s0 at 0, s1 at 8, s2 at 0x10, ra at 0x18.
int32_t Game_CopyRange10Floats_C06920(gptr<void> self, gptr<void> first, gptr<void> second)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const int32_t result = Game_RangeBaseOfWord168(self) ^ 0xA;
    if (result == 0)
    {
        at<uint32_t>(first.addr) = field<uint32_t>(self, 0x6a0u);
        at<uint32_t>(second.addr) = field<uint32_t>(self, 0x6a4u);
    }
    return result;
}
#endif
GA2_END_DISC_NS

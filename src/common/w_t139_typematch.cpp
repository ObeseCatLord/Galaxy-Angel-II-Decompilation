// Wave t139, common (owner unknown): C05608, the type match of two type_info nodes (a pointer / member style comparison built on the
// dynamic query C05612 and the string slot comparison C05571).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The code addresses the listing passes as a1 (kTag1 .. kTag4: the lui / addiu pairs at -0x7a88, -0x7638, -0x7580, -0x7410 on
    // zettai) and t0 (kTagThird: -0x7ca0) of every call of C05612, per disc.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTag1 = 0x2a0000u - 0x7a88u, kTag2 = 0x2a0000u - 0x7638u, kTag3 = 0x2a0000u - 0x7580u, kTag4 = 0x2a0000u - 0x7410u,
                       kTagThird = 0x2a0000u - 0x7ca0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTag1 = 0x2b0000u + 0x4a30u, kTag2 = 0x2b0000u + 0x4e80u, kTag3 = 0x2b0000u + 0x4f38u, kTag4 = 0x2b0000u + 0x50a8u,
                       kTagThird = 0x2b0000u + 0x4818u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTag1 = 0x2a0000u - 0x5f78u, kTag2 = 0x2a0000u - 0x5b28u, kTag3 = 0x2a0000u - 0x5a70u, kTag4 = 0x2a0000u - 0x5900u,
                       kTagThird = 0x2a0000u - 0x6190u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTag1 = 0x2c0000u + 0x2aa0u, kTag2 = 0x2c0000u + 0x2ef0u, kTag3 = 0x2c0000u + 0x2fa8u, kTag4 = 0x2c0000u + 0x3118u,
                       kTagThird = 0x2c0000u + 0x2888u;
#else
    constexpr uint32_t kTag1 = 0x2b0000u + 0x5ab0u, kTag2 = 0x2b0000u + 0x5f00u, kTag3 = 0x2b0000u + 0x5fb8u, kTag4 = 0x2b0000u + 0x6128u,
                       kTagThird = 0x2b0000u + 0x5898u;
#endif

    // The call sequence the listing repeats for a register s (a whole register): zero gives 0 (the branch's delay slot clears v0, or the
    // caller's own register); otherwise the table word +4 of the node supplies the thunk (+4 of the table) and the this-adjust
    // (halfword +0), and Common_RunThreeThunksAndQuery_C05612(thunk, tag, 0, node + adjust, kTagThird, node) is the answer (v0, sign
    // extended).
    uint64_t query(uint64_t node, uint32_t tag)
    {
        if (node == 0u)
            return 0u;
        const uint32_t base = static_cast<uint32_t>(node);
        const uint32_t table = at<uint32_t>(base + 4u);
        const int32_t adjust = static_cast<int16_t>(at<uint16_t>(table));
        const uint32_t thunk = at<uint32_t>(table + 4u);
        const int32_t result = Common_RunThreeThunksAndQuery_C05612(widen(thunk), tag, 0u, widen(base + static_cast<uint32_t>(adjust)),
                                                                    kTagThird, node);
        return static_cast<uint64_t>(static_cast<int64_t>(result));
    }

    // C05571 as the listing calls it (whole registers in, v0 tested whole).
    bool same(uint64_t a, uint64_t b) { return Common_StringSlotsEqual_C05571(a, b) != 0u; }

    struct Outcome
    {
        bool tail;       // a tail call of Common_CallEntry0x10WithLocals_C05575 after the frame is popped
        uint64_t self;   // a0 of the tail call
        uint64_t second; // a1 of the tail call
        int32_t result;  // v0 otherwise
    };
}

// orig zettai 0x00264678, mugen-1 0x00280280, mugen-2 0x00266128, eigou-1 0x0028d000, eigou-2 0x002812f0; cluster C05608
// Descriptive name (the C05571 / C05612 / C05575 / C05613 callees are the program's type_info code): a0 and a1 are the two type_info
// nodes (whole registers), a2 a value that is stored to *a3 first, a3 the output pointer. Result 1 when the nodes are the same
// (Common_StringSlotsEqual_C05571) or a conversion is possible, 0 when not; the result of Common_CallEntry0x10WithLocals_C05575 is
// the answer through a tail call (frame popped, a0 = the query result, a1 = the other node, a2 the value, a3 the pointer) when a
// node answers the first query (kTag1). Otherwise both nodes must answer the second (kTag2, a pointer / member record; its word +8
// is the target node), the targets' qualifier records (kTag3, words +8 node and +0xc flags: bit 0 and bit 1) must not lose
// qualifiers, the target nodes are compared again, the void node (Common_TypeInfo_C05613) lets a null / kTag4 target through, and
// then the chain is followed (a loop over the nested pointer records with the flags checked in both directions until the first
// level that had bit 0 differs). Frame 0x50: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, s5 +0x28, s6 +0x30, s7 +0x38, fp +0x40,
// ra +0x48.
int32_t Common_TypeMatch_C05608(uint64_t a0, uint64_t a1, uint64_t a2, gptr<void> out)
{
    const auto body = [&]() -> Outcome {
        ::ga2::GuestFrame frame(0x50u);
        ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(20u));
        ::ga2::store<uint64_t>(frame.addr() + 0x28u, gpr(21u));
        ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
        ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
        ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(18u));
        ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(19u));
        ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(22u));
        ::ga2::store<uint64_t>(frame.addr() + 0x38u, gpr(23u));
        ::ga2::store<uint64_t>(frame.addr() + 0x40u, gpr(30u));
        ::ga2::store<uint64_t>(frame.addr() + 0x48u, gpr(31u));
        uint64_t s0 = a1, s1 = a0, s2, s3, s4, s6;
        at<uint32_t>(out.addr) = static_cast<uint32_t>(a2); // sw $s4, 0($s5): the delay slot of the first call
        if (same(s1, s0))
            return {false, 0u, 0u, 1};
        uint64_t v = query(s0, kTag1);
        if (v != 0u)
            return {true, v, s1, 0};
        s2 = query(s0, kTag2);
        if (s2 == 0u)
            return {false, 0u, 0u, 0};
        uint64_t a0q = query(s1, kTag2);
        if (a0q == 0u)
            return {false, 0u, 0u, 0};
        s0 = widen(at<uint32_t>(static_cast<uint32_t>(s2) + 8u));
        s1 = widen(at<uint32_t>(static_cast<uint32_t>(a0q) + 8u));
        v = query(s0, kTag3);
        if (v == 0u)
            s3 = 0u;
        else
        {
            s0 = widen(at<uint32_t>(static_cast<uint32_t>(v) + 8u));
            s3 = widen(at<uint32_t>(static_cast<uint32_t>(v) + 0xCu));
        }
        v = query(s1, kTag3);
        if (v == 0u)
            s2 = 0u;
        else
        {
            s1 = widen(at<uint32_t>(static_cast<uint32_t>(v) + 8u));
            s2 = widen(at<uint32_t>(static_cast<uint32_t>(v) + 0xCu));
        }
        s6 = s2 & 1u;
        if (s6 < (s3 & 1u))
            return {false, 0u, 0u, 0};
        if ((s2 & 2u) < (s3 & 2u))
            return {false, 0u, 0u, 0};
        if (same(s1, s0))
            return {false, 0u, 0u, 1};
        if (same(s1, widen(Common_TypeInfo_C05613().addr)))
        {
            if (s0 == 0u)
                return {false, 0u, 0u, 1};
            if (query(s0, kTag4) == 0u)
                return {false, 0u, 0u, 1};
        }
        v = query(s0, kTag1);
        if (v != 0u)
            return {true, v, s1, 0};
        s4 = query(s0, kTag2);
        if (s4 == 0u)
            return {false, 0u, 0u, 0};
        uint64_t s3q = query(s1, kTag2);
        if (s3q == 0u)
            return {false, 0u, 0u, 0};
        s1 = widen(at<uint32_t>(static_cast<uint32_t>(s3q) + 8u));
        s0 = widen(at<uint32_t>(static_cast<uint32_t>(s4) + 8u));
        for (;;)
        {
            v = query(s0, kTag3);
            if (v == 0u)
                s3 = 0u;
            else
            {
                s0 = widen(at<uint32_t>(static_cast<uint32_t>(v) + 8u));
                s3 = widen(at<uint32_t>(static_cast<uint32_t>(v) + 0xCu));
            }
            v = query(s1, kTag3);
            if (v == 0u)
                s2 = 0u;
            else
            {
                s1 = widen(at<uint32_t>(static_cast<uint32_t>(v) + 8u));
                s2 = widen(at<uint32_t>(static_cast<uint32_t>(v) + 0xCu));
            }
            const uint64_t a2bit = s3 & 1u, a1bit = s2 & 1u;
            if (a1bit < a2bit)
                return {false, 0u, 0u, 0};
            const uint64_t a0bit = s3 & 2u, v1bit = s2 & 2u;
            if (v1bit < a0bit)
                return {false, 0u, 0u, 0};
            if (s6 == 0u)
            {
                if (a2bit < a1bit)
                    return {false, 0u, 0u, 0};
                if (a0bit < v1bit)
                    return {false, 0u, 0u, 0};
            }
            if (same(s1, s0))
                return {false, 0u, 0u, 1};
            s3q = query(s1, kTag2);
            s4 = query(s0, kTag2);
            if (s3q == 0u)
                return {false, 0u, 0u, 0};
            if (s4 == 0u)
                return {false, 0u, 0u, 0};
            s1 = widen(at<uint32_t>(static_cast<uint32_t>(s3q) + 8u));
            s0 = widen(at<uint32_t>(static_cast<uint32_t>(s4) + 8u));
            if (((s2 ^ 1u) & 1u) != 0u)
                s6 = 0u;
        }
    };
    const Outcome outcome = body();
    if (outcome.tail)
        return Common_CallEntry0x10WithLocals_C05575(gptr<void>(static_cast<uint32_t>(outcome.self)), outcome.second, a2, out);
    return outcome.result;
}

GA2_END_DISC_NS

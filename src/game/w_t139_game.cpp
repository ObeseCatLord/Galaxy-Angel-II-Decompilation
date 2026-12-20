// Wave t139, game: small wrappers around Common_QueueTreeOfWord30_C00090 (queueing the tree of the handle word +0x30 of an object) and
// the matching teardown of a model collision resource cache member. Names are descriptive (no symbols); every number that differs
// between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t139.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2) // the cluster does not exist on these discs
// orig mugen-1 0x0019e9d0, eigou-1 0x001a3e90, eigou-2 0x0019f558; cluster C02364
// Descriptive name: Common_QueueTreeOfWord30_C00090(self) with the argument passed on untouched. Void. Frame 0x10: ra at +0.
void Game_QueueTreeOfWord30Wrapper_C02364(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31u));
    Common_QueueTreeOfWord30_C00090(self);
}
#endif

// orig zettai 0x00179470, mugen-1 0x00184168, mugen-2 0x0017af10, eigou-1 0x00188088, eigou-2 0x00184c88; cluster C02041
// Descriptive name: when the word +0x5c is set it is queued through Common_QueueTreeOfWord30_C00090 and then cleared. Void.
// Frame 0x10: s0 +0, ra +8.
void Game_QueueTreeAt5CAndClear_C02041(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31u));
    const uint32_t node = field<uint32_t>(self, 0x5C);
    if (node == 0u)
        return;
    Common_QueueTreeOfWord30_C00090(gptr<void>(node));
    field<uint32_t>(self, 0x5C) = 0u;
}

// orig zettai 0x001c8330, mugen-1 0x001cc9d8, mugen-2 0x001c9dd0, eigou-1 0x001d4058, eigou-2 0x001cd570; cluster C03054
// As Game_QueueTreeAt5CAndClear_C02041 for the word +0x58. Void. Frame 0x10: s0 +0, ra +8.
void Game_QueueTreeAt58AndClear_C03054(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31u));
    const uint32_t node = field<uint32_t>(self, 0x58);
    if (node == 0u)
        return;
    Common_QueueTreeOfWord30_C00090(gptr<void>(node));
    field<uint32_t>(self, 0x58) = 0u;
}

// orig zettai 0x0016b560, mugen-1 0x00175f50, mugen-2 0x0016d000, eigou-1 0x00179c10, eigou-2 0x00176a70; cluster C01845
// Descriptive name: a0 is ignored. When the global word kData_Word_C01845_First_t139 equals a1 (the whole register against the
// sign-extended word) a1 is queued through Common_QueueTreeOfWord30_C00090 and the First word is cleared; else when the Second
// word (+4) equals a1 it is queued and cleared. Neither: nothing. Void. Frame 0x10: s0 +0, ra +8.
void Game_QueueTreeIfGlobalWord_C01845(int64_t unk_a0, int64_t target)
{
    (void)unk_a0;
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31u));
    const uint32_t first = ::ga2::at<uint32_t>(kData_Word_C01845_First_t139);
    if (static_cast<int64_t>(widen(first)) == target)
    {
        Common_QueueTreeOfWord30_C00090(gptr<void>(static_cast<uint32_t>(target)));
        ::ga2::at<uint32_t>(kData_Word_C01845_First_t139) = 0u;
        return;
    }
    const uint32_t second = ::ga2::at<uint32_t>(kData_Word_C01845_Second_t139);
    if (static_cast<int64_t>(widen(second)) != target)
        return;
    Common_QueueTreeOfWord30_C00090(gptr<void>(second));
    ::ga2::at<uint32_t>(kData_Word_C01845_Second_t139) = 0u;
}

// orig zettai 0x0016c4a0, mugen-1 0x00176e98, mugen-2 0x0016df40, eigou-1 0x0017ab58, eigou-2 0x001779b8; cluster C01878
// Descriptive name: walks the singly linked list whose head word is at +0x10 of self (next link at +0 of a node) and queues every
// node whose word +0x34 is 0x9d through Common_QueueTreeOfWord30_C00090; the link is read after the call. A zero self (the whole
// register) does nothing. Void. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_QueueTreesOfKind9D_C01878(uint64_t self)
{
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(31u));
    if (self == 0u)
        return;
    uint32_t node = ::ga2::at<uint32_t>(static_cast<uint32_t>(self) + 0x10u);
    while (node != 0u)
    {
        if (::ga2::at<uint32_t>(node + 0x34u) == 0x9Du)
            Common_QueueTreeOfWord30_C00090(gptr<void>(node));
        node = ::ga2::at<uint32_t>(node);
    }
}

// orig zettai 0x0016f0c8, mugen-1 0x001799e0, mugen-2 0x00170b68, eigou-1 0x0017d6a8, eigou-2 0x0017a500; cluster C01909
// Descriptive name: when the word kFlag is set it is cleared with kClear, then for every i < the count word +0x17c (re-read after
// each pass) the 0x40 byte matrix kMatrixSrc (word, 4 quadword copies) is copied to kDst + 0x40 * i and the float word
// kFloats[i] is set to 0.0; kDone is cleared. Then, when the word kQueue is set (whether or not the flag was), self is queued
// through Common_QueueTreeOfWord30_C00090. Void. Frame 0x10: ra +0.
// zettai and mugen-2 use the first set of offsets; the other discs the second.
void Game_ResetMatrixListAndQueue_C01909(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFlag = 0x1FC, kClear = 0x234, kDst = 0x1F0, kMatrixSrc = 0x19C, kFloats = 0x1F4, kDone = 0x208, kQueue = 0x238;
#else
    constexpr uint32_t kFlag = 0x20C, kClear = 0x244, kDst = 0x200, kMatrixSrc = 0x1A0, kFloats = 0x204, kDone = 0x218, kQueue = 0x264;
#endif
    constexpr uint32_t kCount = 0x17C;
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31u));
    if (field<uint32_t>(self, kFlag) != 0u)
    {
        const int32_t count = field<int32_t>(self, kCount);
        field<uint32_t>(self, kFlag) = 0u;
        field<uint32_t>(self, kClear) = 0u;
        if (count > 0)
        {
            ::ga2::g_env.ctx->f[0] = 0.0f; // mtc1 $zero, $f0
            int32_t index = 0;
            bool more = false;
            do
            {
                const uint32_t dst = field<uint32_t>(self, kDst) + (static_cast<uint32_t>(index) << 6);
                const uint32_t src = field<uint32_t>(self, kMatrixSrc);
                const __m128i q0 = ::ga2::load128(src);
                const __m128i q1 = ::ga2::load128(src + 0x10u);
                const __m128i q2 = ::ga2::load128(src + 0x20u);
                const __m128i q3 = ::ga2::load128(src + 0x30u);
                ::ga2::setGpr128(8u, q0);
                ::ga2::setGpr128(9u, q1);
                ::ga2::setGpr128(10u, q2);
                ::ga2::setGpr128(11u, q3);
                ::ga2::store128(dst, q0);
                ::ga2::store128(dst + 0x10u, q1);
                ::ga2::store128(dst + 0x20u, q2);
                ::ga2::store128(dst + 0x30u, q3);
                const uint32_t floats = field<uint32_t>(self, kFloats);
                const int32_t again = field<int32_t>(self, kCount);
                ++index;
                more = index < again;
                ::ga2::at<uint32_t>(floats + (static_cast<uint32_t>(index - 1) << 2)) = 0u; // swc1 $f0 (0.0f) in the branch delay slot
            } while (more);
        }
        field<uint32_t>(self, kDone) = 0u;
    }
    if (field<uint32_t>(self, kQueue) != 0u)
        Common_QueueTreeOfWord30_C00090(self);
}

// orig zettai 0x001fc3e8, mugen-1 0x00215998, mugen-2 0x001fde90, eigou-1 0x00222310, eigou-2 0x002166f8; cluster C04019
// Descriptive name: Game_MakeRoomForWholeRingAndClear_C04021(self); then the default-heap blocks held at +4 (C00060) and +8 (C00062)
// are released and their words cleared when set. Void. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_ReleaseTwoHeapBlocksAfterRing_C04019(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(31u));
    (void)Game_MakeRoomForWholeRingAndClear_C04021(self);
    const uint32_t first = field<uint32_t>(self, 4);
    if (first != 0u)
    {
        (void)C00060(gptr<void>(first));
        field<uint32_t>(self, 4) = 0u;
    }
    const uint32_t second = field<uint32_t>(self, 8);
    if (second != 0u)
    {
        (void)C00062(gptr<void>(second));
        field<uint32_t>(self, 8) = 0u;
    }
}

GA2_END_DISC_NS

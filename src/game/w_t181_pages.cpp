// t181: release functions of the omake pages (layouts differ between the discs; each block follows its own listing) and
// the clump placement of C03691.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t sext181p(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
    inline void releasePage181(uint32_t slot) { Common_ReleasePoolNode_C00195(sext181p(at<uint32_t>(slot))); }
    // the node goes back only when the word is set
    inline void releaseSet181(uint32_t slot)
    {
        const uint32_t node = at<uint32_t>(slot);
        if (node != 0u)
            Common_ReleasePoolNode_C00195(sext181p(node));
    }
    inline void releaseCgOfPage181(gptr<void> self, uint32_t member)
    {
        const uint32_t owner = field<uint32_t>(self, 0x4);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(field<uint32_t>(self, member)));
    }
    // the object named by the word at slot (when set) is deleted through its vtable (+0x24, entry +8/+0xc) with argument 3
    inline void deletePageChild181(uint32_t slot)
    {
        const uint32_t child = at<uint32_t>(slot);
        if (child == 0u)
            return;
        const uint32_t table = field<uint32_t>(gptr<void>(child), 0x24) + 8u;
        const int16_t adjust = at<int16_t>(table);
        const uint32_t function = at<uint32_t>(table + 4u);
        ::ga2::call<void(uint64_t, uint64_t)>(
            function, sext181p(child + 0x1cu + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 3u);
        at<uint32_t>(slot) = 0u;
    }
}

// orig zettai 0x00146740, mugen-1 0x001494b8, mugen-2 0x00146fa8, eigou-1 0x0014a550, eigou-2 0x0014a028; cluster C01163
// Releases the CG node(s) and pool nodes of the omake top page and, on the discs that have one, deletes its child object.
void Game_ReleaseOmakePage_C01163(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    ::ga2::GuestFrame frame(0x20u);
    releaseCgOfPage181(self, 0x14u);
    for (uint32_t i = 0; i < 7u; ++i)
    {
        releasePage181(self.addr + 0x38u + 8u * i);
        releasePage181(self.addr + 0x3cu + 8u * i);
        releaseSet181(self.addr + 0x70u + 4u * i);
    }
#elif GA2_DISC_IS(MUGEN_1)
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    releaseCgOfPage181(self, 0x14u);
    for (uint32_t i = 0; i < 7u; ++i)
    {
        releasePage181(self.addr + 0x38u + 8u * i);
        releasePage181(self.addr + 0x3cu + 8u * i);
        releaseSet181(self.addr + 0x70u + 4u * i);
    }
    deletePageChild181(self.addr + 0x90u);
#elif GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x20u);
    releaseCgOfPage181(self, 0x14u);
    for (uint32_t i = 0; i < 2u; ++i)
    {
        releasePage181(self.addr + 0x20u + 8u * i);
        releasePage181(self.addr + 0x24u + 8u * i);
    }
#elif GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    releaseCgOfPage181(self, 0x14u);
    releaseCgOfPage181(self, 0x18u);
    for (uint32_t i = 0; i < 5u; ++i)
        releasePage181(self.addr + 0x34u + 4u * i);
    releasePage181(self.addr + 0x70u);
    deletePageChild181(self.addr + 0x78u);
#else // EIGOU_2
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    releaseCgOfPage181(self, 0x14u);
    for (uint32_t i = 0; i < 3u; ++i)
    {
        releasePage181(self.addr + 0x24u + 8u * i);
        releasePage181(self.addr + 0x28u + 8u * i);
    }
    deletePageChild181(self.addr + 0x40u);
#endif
}

// orig zettai 0x001445b0, mugen-1 0x00147000, mugen-2 0x00144ed0, eigou-1 0x00147e10, eigou-2 0x00147b20; cluster C01141
// The score attack page: the pool node of each of its `count` records (array pointer and count are reread only after a
// release), the record array and a second heap block, two CG nodes, the fixed pool nodes and, on mugen-1 and the eigou
// discs, a grid of node pairs that is cleared.
void Game_ReleaseScorePage_C01141(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kCount = 0x40u, kArray = 0x64u, kMember = 0x98u, kStride = 0x9cu, kBlock = 0x58u;
    constexpr uint32_t kCg0 = 0x18u, kCg1 = 0x20u, kFixed = 0x24u, kFixedCount = 6u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCount = 0xc0u, kArray = 0xe8u, kMember = 0x9cu, kStride = 0xa0u, kBlock = 0xd8u;
    constexpr uint32_t kGrid = 6u, kSecond = 0x8cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 0xe0u, kArray = 0x108u, kMember = 0xb8u, kStride = 0xbcu, kBlock = 0xf8u;
    constexpr uint32_t kGrid = 8u, kSecond = 0x9cu;
#else // EIGOU_2
    constexpr uint32_t kCount = 0xc0u, kArray = 0xe8u, kMember = 0xb4u, kStride = 0xb8u, kBlock = 0xd8u;
    constexpr uint32_t kGrid = 6u, kSecond = 0x8cu;
#endif
#if !GA2_FAMILY_IS(A)
    constexpr uint32_t kCg0 = 0x1cu, kCg1 = 0x24u, kFixed = 0x34u, kFixedCount = 10u;
    ::ga2::GuestFrame frame(0x30u);
#else
    ::ga2::GuestFrame frame(0x20u);
#endif
    int32_t count = field<int32_t>(self, kCount);
    if (count > 0)
    {
        uint32_t offset = 0u;
        int32_t i = 0;
        do
        {
            const uint32_t record = offset + field<uint32_t>(self, kArray);
            const uint32_t node = at<uint32_t>(record + kMember);
            offset += kStride;
            if (node != 0u)
            {
                Common_ReleasePoolNode_C00195(sext181p(node));
                count = field<int32_t>(self, kCount);
            }
            ++i;
        } while (i < count);
    }
    for (const uint32_t member : {kArray, kBlock})
    {
        const uint32_t block = field<uint32_t>(self, member);
        if (block != 0u)
        {
            (void)C00062(gptr<void>(block));
            field<uint32_t>(self, member) = 0u;
        }
    }
    releaseCgOfPage181(self, kCg0);
    releaseCgOfPage181(self, kCg1);
    for (uint32_t i = 0; i < kFixedCount; ++i)
        releasePage181(self.addr + kFixed + 4u * i);
#if !GA2_FAMILY_IS(A)
    for (uint32_t row = 0; row < kGrid; ++row)
    {
        for (uint32_t j = 0; j < 2u; ++j)
        {
            const uint32_t first = self.addr + 0x5cu + 8u * row + 4u * j;
            const uint32_t second = self.addr + kSecond + 8u * row + 4u * j;
            releaseSet181(first);
            releaseSet181(second);
            at<uint32_t>(first) = 0u;
            at<uint32_t>(second) = 0u;
        }
    }
#endif
}

// orig zettai 0x001e5d20, mugen-1 0x001fe400, mugen-2 0x001e77c8, eigou-1 0x00208c38, eigou-2 0x001fefe0; cluster C03691
// Places the clump (word +4 of the object at +0x10) at the position self +0/+4/+8: an identity matrix built in the frame
// with that translation goes to AxlClumpUpdateFrame, whose result is returned. Leaves vf4..vf7. Frame 0x50.
int32_t Game_UpdateClumpAt_C03691(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t object = field<uint32_t>(self, 0x10);
    const uint32_t clump = field<uint32_t>(gptr<void>(object), 0x4);
    const uint32_t matrix = frame.addr();

    namespace vu = ::ga2::vu0;
    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
    const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::sqc2(matrix + 0x30u, vf4);
    vu::sqc2(matrix + 0x20u, vf5);
    vu::sqc2(matrix + 0x10u, vf6);
    vu::sqc2(matrix, vf7);

    const uint32_t z = field<uint32_t>(self, 0x8);
    const uint32_t x = field<uint32_t>(self, 0x0);
    const uint32_t y = field<uint32_t>(self, 0x4);
    at<uint32_t>(matrix + 0x30u) = x;
    at<uint32_t>(matrix + 0x34u) = y;
    at<uint32_t>(matrix + 0x38u) = z;
    return AxlClumpUpdateFrame(gptr<void>(clump), gptr<float>(matrix));
}
GA2_END_DISC_NS

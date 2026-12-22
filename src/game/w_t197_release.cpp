// t197: release of the CG slot records and of the background models of two game objects, and the normalisation of an
// object's model matrix.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

namespace
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kSlots197 = 0x68u, kGroups197 = 3u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kSlots197 = 0x70u, kGroups197 = 3u;
#else
    constexpr uint32_t kSlots197 = 0x80u, kGroups197 = 5u;
#endif

    // The xyz length of the row divides the row; w becomes 0. vf4, vf5, vf6 and Q as the original leaves them.
    void normalizeRow197(uint32_t address)
    {
        const vu::Vec vf0 = vu::reg(0);
        const vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = vu::mul<vu::XYZ>(vu::reg(5), vf4, vf4);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        const float root = vu::sqrt(vu::lane<0>(vf5));
        vf5 = vu::addq<vu::X>(vf5, vf0, root);
        const float q = vu::div(vu::lane<3>(vf0), vu::lane<0>(vf5));
        vu::Vec vf6 = vu::sub<vu::XYZW>(vu::reg(6), vf0, vf0);
        vf6 = vu::mulq<vu::XYZ>(vf6, vf4, q);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::setQ(q);
        vu::sqc2(address, vf6);
    }
}

// orig zettai 0x001d7750, mugen-1 0x001efce0, mugen-2 0x001d91f8, eigou-1 0x001f9e00, eigou-2 0x001f08c0; cluster C03423
// Releases the two records of each of the three (eigou-1: five) groups: the record's CG node from its list, its two
// panels (Game_DestroyPanel with 3), then the record to its pool; the slot is cleared. Frame 0x40: s0..s5 +0..+0x28,
// ra +0x30.
void Common_ReleaseCgSlots_C03423(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x30, w114::kRa);
    for (uint32_t group = 0; group < kGroups197; ++group)
    {
        uint32_t slot = self.addr + 8u * group + kSlots197;
        for (unsigned i = 0; i < 2u; ++i, slot += 4u)
        {
            const uint32_t record = at<uint32_t>(slot);
            if (record == 0u)
                continue;
            const uint32_t node = at<uint32_t>(record + 0x18u);
            if (node != 0u)
                Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(record + 0x4u)), gptr<void>(node));
            const uint32_t first = at<uint32_t>(record + 0x10u);
            if (first != 0u)
                Game_DestroyPanel_C03311(gptr<void>(first), 3u);
            const uint32_t second = at<uint32_t>(record + 0x14u);
            if (second != 0u)
                Game_DestroyPanel_C03311(gptr<void>(second), 3u);
            at<uint32_t>(record + 0x18u) = 0u;
            at<uint32_t>(record + 0x10u) = 0u;
            at<uint32_t>(record + 0x14u) = 0u;
            AxlFixedMemPool_Free(gptr<void>(kData_Obj_CgSlotPool_t197), gptr<void>(record));
            at<uint32_t>(slot) = 0u;
        }
    }
}

// orig zettai 0x001d42f0, mugen-1 0x001ec520, mugen-2 0x001d5d90, eigou-1 0x001f6510, eigou-2 0x001ed100; cluster C03370
// Deletes the background model pair, releases the CG nodes held at +0x90, +0x50, +0x54, +0xcc and +0xd0 from the list
// at +0x4c (clearing each), then releases the entry table. Frame 0x20: s0, s1, s2 +0..+0x10, ra +0x18.
void Game_ReleaseBgModels_C03370(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    for (unsigned i = 0; i < 3u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t object = self.addr;
    auto release = [object](uint32_t offset) {
        const uint32_t node = at<uint32_t>(object + offset);
        if (node != 0u)
        {
            Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(object + 0x4cu)), gptr<void>(node));
            at<uint32_t>(object + offset) = 0u;
        }
    };
    Game_DeleteBgModelPair_C03400(self);
    release(0x90u);
    release(0x50u);
    release(0x54u);
    release(0xccu);
    release(0xd0u);
    Game_ReleaseEntryTable_C03348();
}

// orig zettai 0x001c8108, mugen-1 0x001cc7b0, mugen-2 0x001c9ba8, eigou-1 0x001d3e30, eigou-2 0x001cd348; cluster C03051
// Sets the model's word at +0xd0 to 1 if it is 0, normalises the three rows at self+0x60/0x70/0x80 in place, copies the
// 64 byte matrix at self+0x60 to the model (+0x54 of self) at +0x90 and updates the model's motion by dt. Frame 0x10.
void Common_UpdateModelMatrix_C03051(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0, w114::kRa);
    const uint32_t object = self.addr;
    const uint32_t model = at<uint32_t>(object + 0x54u);
    if (at<uint32_t>(model + 0xd0u) == 0u)
        at<uint32_t>(model + 0xd0u) = 1u;
    normalizeRow197(object + 0x60u);
    normalizeRow197(object + 0x70u);
    normalizeRow197(object + 0x80u);
    const __m128i a = ::ga2::load128(object + 0x60u);
    const __m128i b = ::ga2::load128(object + 0x70u);
    const __m128i c = ::ga2::load128(object + 0x80u);
    const __m128i d = ::ga2::load128(object + 0x90u);
    ::ga2::store128(model + 0x90u, a);
    ::ga2::store128(model + 0xa0u, b);
    ::ga2::store128(model + 0xb0u, c);
    ::ga2::store128(model + 0xc0u, d);
    Common_UpdateModelMotion_C00398(gptr<void>(at<uint32_t>(object + 0x54u)), dt);
}
GA2_END_DISC_NS

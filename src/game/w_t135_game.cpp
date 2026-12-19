// t135, game: two fade-node updates of the model-collection resource cache (C02971, C02974), the CResourceDB destructor (C03222)
// and the owned-object release C02684. Names are descriptive except where a vtable name is cited (db/vtables.tsv); every number
// that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t135.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The vtable entry at `entry` (i16 this-adjustment at +0, function at +4) applied to `object`.
    struct Entry
    {
        uint32_t self;
        uint32_t function;
    };
    inline Entry entryOf(uint32_t object, uint32_t entry)
    {
        const int16_t adjust = field<int16_t>(gptr<void>(entry), 0);
        return Entry{object + static_cast<uint32_t>(static_cast<int32_t>(adjust)), field<uint32_t>(gptr<void>(entry), 4)};
    }

    // The tail the two fade-node updates share (`list` = manager + 0x60, `node` the finished node; links at +0x70 previous and
    // +0x74 next, the list's head word +0xC and its free-list word +8): the node leaves the chain and is pushed on the free list.
    void unlinkAndRecycle(uint32_t list, uint32_t node)
    {
        const uint32_t next = at<uint32_t>(node + 0x74u);
        if (next != 0u)
        {
            const uint32_t previous = at<uint32_t>(node + 0x70u);
            if (previous == 0u)
            {
                at<uint32_t>(list + 0xCu) = next;
                at<uint32_t>(next + 0x70u) = 0u;
            }
            else
            {
                at<uint32_t>(next + 0x70u) = previous;
                const uint32_t previousAgain = at<uint32_t>(node + 0x70u);
                const uint32_t nextAgain = at<uint32_t>(node + 0x74u);
                at<uint32_t>(previousAgain + 0x74u) = nextAgain;
            }
        }
        else
        {
            const uint32_t previous = at<uint32_t>(node + 0x70u);
            if (previous == 0u)
                at<uint32_t>(list + 0xCu) = 0u;
            else
                at<uint32_t>(previous + 0x74u) = 0u;
        }
        at<uint32_t>(node + 0x74u) = at<uint32_t>(list + 8u);
        at<uint32_t>(list + 8u) = node;
    }
}

// orig zettai 0x1bf960, mugen-1 0x1c33e8, mugen-2 0x1c1400, eigou-1 0x1ca988, eigou-2 0x1c3f80; cluster C02971
// Descriptive name (node of the model-collection resource cache, links +0x70 / +0x74): `manager` (a0) holds the lists at +0x60,
// `node` (a1) the position +0, the fade time +0x40 and the update object vtable at +0x78; dt (f12) is kept in f20. When the fade
// time is not zero the node's position moves by (table[0x180] - table[0x320]) per axis, the table being the result of
// Game_GetTableWord174 (Game_GetTableWord178 on mugen-1 and eigou-2) of the word kData_Ptr_2cca6c_t135 with index 3 (offsets 0x180 /
// 0x320; mugen-1 0x190 / 0x360, eigou-1 0x190 / 0x380, eigou-2 0x190 / 0x360). Then the update entry (vtable +0x18) is called with
// (adjusted node, f12 = dt), the words +0x44 and +0x48 become 1.0 - fade, and when 1.0 <= fade the node is unlinked and pushed on the
// manager's free list (+0x68). The original's 0x20 byte frame holds s0, s1, ra and f20.
void Game_UpdateAnchoredNode_C02971(gptr<void> manager, gptr<void> node, float dt)
{
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x18u, std::bit_cast<uint32_t>(ctx->f[20]));
    const float savedF20 = ctx->f[20];
    ctx->f[20] = dt; // mov.s f20, f12 (in the delay slot of the branch)
    const float zero = 0.0f;
    if (!(field<float>(node, 0x40) == zero))
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t table = Game_GetTableWord178(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t135)), 3);
        constexpr uint32_t kLow = 0x360u, kHigh = 0x190u;
#elif GA2_DISC_IS(EIGOU_1)
        const uint32_t table = Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t135)), 3);
        constexpr uint32_t kLow = 0x380u, kHigh = 0x190u;
#else
        const uint32_t table = Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_Ptr_2cca6c_t135)), 3);
        constexpr uint32_t kLow = 0x320u, kHigh = 0x180u;
#endif
        const uint32_t v1 = table + kLow;  // the second set
        const uint32_t v0 = table + kHigh; // the first set
        float f2 = field<float>(node, 0);
        const float f1a = at<float>(v1);
        float f0 = at<float>(v0);
        float f3 = field<float>(node, 4);
        f0 = f0 - f1a;
        float f4 = field<float>(node, 8);
        f2 = f2 + f0;
        field<float>(node, 0) = f2;
        const float f1b = at<float>(v1 + 4u);
        f0 = at<float>(v0 + 4u);
        f0 = f0 - f1b;
        f3 = f3 + f0;
        field<float>(node, 4) = f3;
        f0 = at<float>(v0 + 8u);
        const float f1c = at<float>(v1 + 8u);
        f0 = f0 - f1c;
        f4 = f4 + f0;
        field<float>(node, 8) = f4;
    }
    {
        const Entry update = entryOf(node.addr, field<uint32_t>(node, 0x78) + 0x18u);
        ::ga2::call<void(gptr<void>, float)>(update.function, gptr<void>(update.self), ctx->f[20]);
    }
    const float fade = field<float>(node, 0x40);
    const float one = std::bit_cast<float>(0x3F800000u);
    const float remaining = one - fade;
    field<float>(node, 0x48) = remaining;
    field<float>(node, 0x44) = remaining;
    if (one <= fade)
        unlinkAndRecycle(manager.addr + 0x60u, node.addr);
    ctx->f[20] = savedF20;
}

// orig mugen-1 0x1c37d0, eigou-1 0x1cad70, eigou-2 0x1c4368; cluster C02974
// Descriptive name (the sibling of C02971 for a node whose time +0x40 runs 0..11; the same lists at manager + 0x60): the dot
// product of the vectors at node +0x10 and +0x20 (vmul.xyz, vaddy.x, vaddz.x on vf4 / vf5) when above 0 clears both vectors
// (sqc2 vf0). Then the update entry (vtable +0x18) is called with the adjusted node only. The word +0x44 is 1.0, or, above 5.0,
// 1.0 - (time - 5.0) / 6.0; +0x48 = word +0x4C * word +0x44; from time 11.0 on the node is unlinked and pushed on the manager's
// free list. The frame is 0x20 bytes (s0, s1, ra).
void Game_UpdateFadingNode_C02974(gptr<void> manager, gptr<void> node)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t first = node.addr + 0x10u;
    const uint32_t second = node.addr + 0x20u;
    vu0::Vec vf4 = vu0::lqc2(first);
    const vu0::Vec vf5 = vu0::lqc2(second);
    vf4 = vu0::mul<vu0::XYZ>(vf4, vf4, vf5);
    vf4 = vu0::add<vu0::X>(vf4, vf4, vu0::bc<vu0::y>(vf4));
    vf4 = vu0::add<vu0::X>(vf4, vf4, vu0::bc<vu0::z>(vf4));
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    const float dot = vu0::lane<0>(vf4);
    if (0.0f < dot)
    {
        vu0::sqc2(first, vu0::reg(0));
        vu0::sqc2(second, vu0::reg(0));
    }
    {
        const Entry update = entryOf(node.addr, field<uint32_t>(node, 0x78) + 0x18u);
        ::ga2::call<void(gptr<void>)>(update.function, gptr<void>(update.self));
    }
    const float one = std::bit_cast<float>(0x3F800000u);
    float f2 = one;
    const float time = field<float>(node, 0x40);
    const float five = std::bit_cast<float>(0x40A00000u);
    field<float>(node, 0x44) = f2;
    if (five < time)
    {
        float f0 = time - five;
        f0 = ::ga2::fdivS(f0, std::bit_cast<float>(0x40C00000u));
        f0 = f2 - f0;
        field<float>(node, 0x44) = f0;
    }
    float f0 = field<float>(node, 0x4C);
    const float f1 = field<float>(node, 0x44);
    f0 = f0 * f1;
    field<float>(node, 0x48) = f0;
    if (std::bit_cast<float>(0x41300000u) <= time)
        unlinkAndRecycle(manager.addr + 0x60u, node.addr);
}

// orig zettai 0x1cb688, mugen-1 0x1e3190, mugen-2 0x1cd128, eigou-1 0x1ed0d0, eigou-2 0x1e3d70; cluster C03222
// AdvMode::CResourceDB::vfn_1 (vtable slot 1, the deleting destructor; RTTI name from db/vtables.tsv). The vtable word +0 is set
// to the class's vtable (kData_Vtable_CResourceDB_2d5bc8_t135) and Game_ReleaseTreeValuesAndObjects_C03223(self) runs. Unless the
// 64 bit self is -0x12C, the four 0x10 byte members at +0x12C..+0x13C are released with C03209(member, 2) from the last to the
// first; unless it is -0x14, the five 0x38 byte members at +0x14..+0xF4 with Game_DestroyElementVectorObject_C03211(member, 2) from the
// last to the first. When the word +0xC of the sub-object at +4 is not zero its chain is emptied with C06530 and its sentinel
// words reset. Then C00024(kData_Object_Heap_2b6420_t135, word +8 of the sub-object, kData_Data_Name_2e43d0_t135, 0x86) and, when
// bit 0 of flags is set, C00060(self). The result is the last callee's v0 (the listing tail-calls C00060).
uint64_t AdvMode_CResourceDB_vfn_1(int64_t self, uint64_t flags)
{
    const uint32_t object = static_cast<uint32_t>(self);
    at<uint32_t>(object) = kData_Vtable_CResourceDB_2d5bc8_t135;
    Game_ReleaseTreeValuesAndObjects_C03223(gptr<void>(object));
    // UNVERIFIED: the two sentinel receivers (-0x12C, -0x14) lie at the top of the address space; no test object can be there.
    if (self != -0x12C)
    {
        const uint32_t first = object + 0x12Cu;
        uint32_t member = object + 0x14Cu;
        if (first != member)
        {
            do
            {
                member -= 0x10u;
                C03209(gptr<void>(member), 2u);
            } while (first != member);
        }
    }
    if (self != -0x14)
    {
        const uint32_t first = object + 0x14u;
        uint32_t member = object + 0x12Cu;
        if (first != member)
        {
            do
            {
                member -= 0x38u;
                Game_DestroyElementVectorObject_C03211(gptr<void>(member), 2u);
            } while (first != member);
        }
    }
    const uint32_t chain = object + 4u;
    if (at<uint32_t>(chain + 8u) != 0u)
    {
        C06530(gptr<void>(chain), gptr<void>(at<uint32_t>(at<uint32_t>(chain + 4u) + 4u)));
        at<uint32_t>(chain + 8u) = 0u;
        at<uint32_t>(at<uint32_t>(chain + 4u) + 8u) = at<uint32_t>(chain + 4u);
        at<uint32_t>(at<uint32_t>(chain + 4u) + 4u) = 0u;
        at<uint32_t>(at<uint32_t>(chain + 4u) + 0xCu) = at<uint32_t>(chain + 4u);
    }
    const uint64_t released = C00024(gptr<void>(kData_Object_Heap_2b6420_t135), gptr<void>(at<uint32_t>(chain + 4u)),
                                     kData_Data_Name_2e43d0_t135, 0x86u);
    if ((flags & 1u) == 0u)
        return released;
    return C00060(gptr<void>(object));
}

// orig mugen-1 0x1b77c8, eigou-1 0x1bd280, eigou-2 0x1b8360; cluster C02684
// Descriptive name: Game_ReleaseRangeStorage_C01627 on the four members at +0x60, +0x84, +0xAC and +0xD8; then, for the six object
// words at +0x104, +0x108, +0xD0, +0xD4, +0xFC and +0x100 in that order, a non-zero object has its vtable (word +0x20) entry +8
// called with (adjusted object, 3) and the word is cleared; finally C00060 (the heap release) for the words +0x11C, +0x118, +0x124
// and +0x120. The original's frame is 0x20 bytes (s0..s2, ra).
void Game_ReleaseOwnedObjects_C02684(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t base = self.addr;
    Game_ReleaseRangeStorage_C01627(gptr<void>(base + 0x60u));
    Game_ReleaseRangeStorage_C01627(gptr<void>(base + 0x84u));
    Game_ReleaseRangeStorage_C01627(gptr<void>(base + 0xACu));
    Game_ReleaseRangeStorage_C01627(gptr<void>(base + 0xD8u));
    constexpr uint32_t kSlots[6] = {0x104u, 0x108u, 0xD0u, 0xD4u, 0xFCu, 0x100u};
    for (const uint32_t offset : kSlots)
    {
        const uint32_t object = at<uint32_t>(base + offset);
        if (object != 0u)
        {
            const Entry release = entryOf(object, at<uint32_t>(object + 0x20u) + 8u);
            ::ga2::call<void(gptr<void>, int32_t)>(release.function, gptr<void>(release.self), 3);
            at<uint32_t>(base + offset) = 0u;
        }
    }
    C00060(gptr<void>(at<uint32_t>(base + 0x60u + 0xBCu)));
    C00060(gptr<void>(at<uint32_t>(base + 0x60u + 0xB8u)));
    C00060(gptr<void>(at<uint32_t>(base + 0x60u + 0xC4u)));
    C00060(gptr<void>(at<uint32_t>(base + 0x60u + 0xC0u)));
}
GA2_END_DISC_NS

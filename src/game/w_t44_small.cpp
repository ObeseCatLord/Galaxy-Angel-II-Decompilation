// Wave t44, game: small routines over the entity tables of the game proper. Names are descriptive (no symbols); every number
// that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t44.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x179780, mugen-1 0x184478, mugen-2 0x17b220, eigou-1 0x188398, eigou-2 0x184f98; cluster C02046
// Collects the entities near an anchor: out[0] is the anchor (the word +0x2fc of self; +0x340 mugen-1/eigou-2, +0x360 eigou-1).
// Candidates 0, 1, ... are read through the table reader (word of the global table pointer, index) and kept when they are not the
// anchor, not null, their word +0x364 is not 0 and their word +0x1d0 is positive, the range check of self against their word +0x168
// passes, and the squared xyz distance of their position (+0x180, +0x190 on mugen-1/eigou) to the anchor's is at most the squared
// radius. Stops when count - 1 entries were kept or 0x50 (0x64 on eigou-1) candidates were tried; returns the entries stored
// including the anchor. count is a whole register.
int32_t Game_CollectNearbyEntities_C02046(gptr<void> self, gptr<uint32_t> out, int64_t count)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kAnchor = 0x2FC, kStateA = 0x364, kHealth = 0x1D0, kPosition = 0x180;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kAnchor = 0x340, kStateA = 0x3BC, kHealth = 0x204, kPosition = 0x190;
#else // EIGOU_1
    constexpr uint32_t kAnchor = 0x360, kStateA = 0x3EC, kHealth = 0x208, kPosition = 0x190;
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLimit = 0x64;
#else
    constexpr uint32_t kLimit = 0x50;
#endif
    uint32_t tried = 0;
    int32_t kept = 1;
    const uint32_t anchor = field<uint32_t>(self, kAnchor);
    field<uint32_t>(out, 0) = anchor;
    if (!(static_cast<int64_t>(kept) < count))
        return kept;
    uint32_t slot = out.addr + 4u;
    const uint32_t anchorPosition = anchor + kPosition;
    do
    {
        const uint32_t table = field<uint32_t>(gptr<void>(kData_Ptr_Table_C02046), 0);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t entity = Game_GetTableWord178(gptr<void>(table), static_cast<int32_t>(tried));
#else
        const uint32_t entity = Game_GetTableWord174(gptr<void>(table), static_cast<int32_t>(tried));
#endif
        if (anchor != entity && entity != 0u && field<uint32_t>(gptr<void>(entity), kStateA) != 0u &&
            field<int32_t>(gptr<void>(entity), kHealth) > 0)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const int32_t inRange = Game_CheckRange168Transition(self, field<int32_t>(gptr<void>(entity), 0x168));
#else
            const int32_t inRange = Game_IsSlotFlagA(self, field<int32_t>(gptr<void>(entity), 0x168));
#endif
            if (inRange != 0)
            {
                vu::Vec vf4 = vu::lqc2(anchorPosition);
                vu::Vec vf5 = vu::lqc2(entity + kPosition);
                vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
                vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
                vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<vu::y>(vf5));
                vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<vu::z>(vf5));
                vu::set(4u, vf4);
                vu::set(5u, vf5);
                const float distance = vu::lane<vu::x>(vf5);
                float radius = ::ga2::at<float>(kData_Float_Radius_C02046);
                radius = radius * radius;
                if (distance <= radius)
                {
                    field<uint32_t>(gptr<void>(slot), 0) = entity;
                    slot += 4u;
                    ++kept;
                }
            }
        }
        ++tried;
    } while (tried < kLimit && static_cast<int64_t>(kept) < count);
    return kept;
}

// orig zettai 0x1bfa98, mugen-1 0x1c3630, mugen-2 0x1c1538, eigou-1 0x1cabd0, eigou-2 0x1c41c8; cluster C02973
// Advances the timer at obj +0x40 by dt (capped at 2.0). The record of table index 3 (record +0x180 / +0x190 is a position, +0x320 /
// +0x360 / +0x380 a reference position) is the target: while the timer is 0 the position at obj +0 is saved at +0x50 and the record's
// position copied to +0x60; from 1.0 on the position at +0 becomes the lerp of +0x50 -> +0x60 by (timer - 1.0) (the whole quadword is
// stored) and the floats +0x44 / +0x48 get 1.0 - (timer - 1.0); then the object's position moves by (record position - record
// reference). When the timer reached 2.0 the object is unlinked from the doubly linked list whose first element is self +0x6c
// (links obj +0x70 previous / +0x74 next) and pushed onto the list whose head is self +0x68 through obj +0x74.
void Game_StepObjectBlend_C02973(float dt, gptr<void> self, gptr<void> obj)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPosition = 0x180, kReference = 0x320;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kPosition = 0x190, kReference = 0x360;
#else // EIGOU_1
    constexpr uint32_t kPosition = 0x190, kReference = 0x380;
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    const uint32_t record = Game_GetTableWord178(gptr<void>(field<uint32_t>(gptr<void>(kData_Ptr_Table_C02046), 0)), 3);
#else
    const uint32_t record = Game_GetTableWord174(gptr<void>(field<uint32_t>(gptr<void>(kData_Ptr_Table_C02046), 0)), 3);
#endif
    const uint32_t recordPosition = record + kPosition;
    const uint32_t objAddr = obj.addr;
    float timer = field<float>(obj, 0x40);
    if (timer == 0.0f)
    {
        ::ga2::store128(objAddr + 0x50u, ::ga2::load128(objAddr));
        ::ga2::store128(objAddr + 0x60u, ::ga2::load128(recordPosition));
        timer = field<float>(obj, 0x40);
    }
    float f0 = timer + dt;
    const float two = 2.0f; // lui at,0x4000
    field<float>(obj, 0x40) = f0;
    if (two <= f0)
        field<float>(obj, 0x40) = two;
    float f1 = field<float>(obj, 0x40);
    const float one = 1.0f; // lui at,0x3f80
    bool atEnd;
    if (one <= f1)
    {
        f0 = f1 - one;
        vu::Vec vf4 = vu::lqc2(objAddr + 0x50u);
        vu::Vec vf5 = vu::lqc2(objAddr + 0x60u);
        const vu::Vec vf6 = vu::qmtc2AfterMfc1(f0, 25);
        vf5 = vu::sub<vu::XYZ>(vf5, vf5, vf4);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vu::bc<0>(vf6));
        vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
        vu::sqc2(objAddr, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        f1 = field<float>(obj, 0x40);
        f0 = f1 - one;
        f0 = one - f0;
        field<float>(obj, 0x48) = f0;
        field<float>(obj, 0x44) = f0;
    }
    const uint32_t reference = record + kReference;
    f0 = field<float>(gptr<void>(recordPosition), 0);
    float f3 = field<float>(gptr<void>(reference), 0);
    atEnd = two <= f1;
    f1 = field<float>(obj, 0);
    f0 = f0 - f3;
    f3 = field<float>(obj, 8);
    float f2 = field<float>(obj, 4);
    f1 = f1 + f0;
    field<float>(obj, 0) = f1;
    f1 = field<float>(gptr<void>(reference), 4);
    f0 = field<float>(gptr<void>(recordPosition), 4);
    f0 = f0 - f1;
    f2 = f2 + f0;
    field<float>(obj, 4) = f2;
    f0 = field<float>(gptr<void>(recordPosition), 8);
    f1 = field<float>(gptr<void>(reference), 8);
    f0 = f0 - f1;
    f3 = f3 + f0;
    field<float>(obj, 8) = f3;
    if (!atEnd)
        return;
    // unlink obj from the list whose first element is self +0x6c, then push it on the list at self +0x68
    const uint32_t list = self.addr + 0x60u;
    uint32_t next = field<uint32_t>(obj, 0x74);
    if (next != 0u)
    {
        uint32_t prev = field<uint32_t>(obj, 0x70);
        if (prev == 0u)
        {
            field<uint32_t>(gptr<void>(list), 0xC) = next;
            field<uint32_t>(gptr<void>(next), 0x70) = 0u;
        }
        else
        {
            field<uint32_t>(gptr<void>(next), 0x70) = prev;
            prev = field<uint32_t>(obj, 0x70);
            next = field<uint32_t>(obj, 0x74);
            field<uint32_t>(gptr<void>(prev), 0x74) = next;
        }
    }
    else
    {
        const uint32_t prev = field<uint32_t>(obj, 0x70);
        if (prev == 0u)
            field<uint32_t>(gptr<void>(list), 0xC) = 0u;
        else
            field<uint32_t>(gptr<void>(prev), 0x74) = 0u;
    }
    field<uint32_t>(obj, 0x74) = field<uint32_t>(gptr<void>(list), 8);
    field<uint32_t>(gptr<void>(list), 8) = objAddr;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x1af9a0, eigou-1 0x1b5468, eigou-2 0x1b0538; cluster C02563
// Fades out the object block B = word +0 of the word +0xc of the pointer kData_Ptr_Obj_C02563 (not on zettai/mugen-2): clears the flag
// bit 1 of the game object word +0x540 (+0x5e0 eigou-1), then B[+4] = B[+4] * 0.8 - 2.0 (two single steps). When the whole-register
// argument target is not 0 and its words +0x3bc (+0x3ec eigou-1) and +0x204 (+0x208) say it is alive (the former not 0, the latter
// positive), Game_SetObjState150 starts on B with p1 = target and self +0x20 = target, +0x24 = 1. Then -B[+4] / 10 goes to the
// object at self +0x10 through Game_StoreFloatToObjectD4_C02576 and to self +0x3c, and when the float C02577 reads from that object
// is above 0.9 the fade is finished: 1.0 is stored the same way, B +0x150 is cleared, self +8 and +0xc are cleared and, when
// self +0x34 is not 0xb and the object at self +0x28 is alive, both get self +0x34. Returns 1 when finished, else 0.
uint32_t Game_StepFadeOut_C02563(gptr<void> self, uint64_t target)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlagObject = 0x5E0, kAlive = 0x3EC, kHealth = 0x208;
#else
    constexpr uint32_t kFlagObject = 0x540, kAlive = 0x3BC, kHealth = 0x204;
#endif
    const uint32_t gameObject = field<uint32_t>(gptr<void>(kData_Ptr_Game_C02563), 0);
    Game_SetFlagBit1(gptr<void>(field<uint32_t>(gptr<void>(gameObject), kFlagObject)), 0);
    const auto block = [&]() {
        const uint32_t pointer = field<uint32_t>(gptr<void>(kData_Ptr_Obj_C02563), 0);
        return field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(pointer), 0xC)), 0);
    };
    const uint32_t s2 = block();
    float f0 = field<float>(gptr<void>(s2), 4);
    f0 = f0 * ::ga2::floatFromBits(0x3F4CCCCCu); // lui at,0x3f4c; ori 0xcccc
    f0 = f0 + ::ga2::floatFromBits(0xBFFFFFFFu); // lui at,0xbfff; ori 0xffff
    field<float>(gptr<void>(s2), 4) = f0;
    if (target != 0u)
    {
        const uint32_t object = static_cast<uint32_t>(target);
        if (field<uint32_t>(gptr<void>(object), kAlive) != 0u && field<int32_t>(gptr<void>(object), kHealth) > 0)
        {
            Game_SetObjState150(gptr<void>(block()), object, 0u, 0u, 0.0f);
            field<uint32_t>(self, 0x20) = object;
            field<uint32_t>(self, 0x24) = 1u;
        }
    }
    float f20 = field<float>(gptr<void>(s2), 4);
    f20 = -f20;
    f20 = ::ga2::fdivS(f20, ::ga2::floatFromBits(0x41200000u));
    Game_StoreFloatToObjectD4_C02576(gptr<void>(field<uint32_t>(self, 0x10)), f20);
    field<float>(self, 0x3C) = f20;
    f0 = C02577(gptr<void>(field<uint32_t>(self, 0x10)));
    if (!(::ga2::floatFromBits(0x3F666666u) < f0))
        return 0u;
    f20 = ::ga2::floatFromBits(0x3F800000u);
    Game_StoreFloatToObjectD4_C02576(gptr<void>(field<uint32_t>(self, 0x10)), f20);
    field<float>(self, 0x3C) = f20;
    Game_ClearWord_C02586(gptr<void>(s2));
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0xC) = 0u;
    if (field<uint32_t>(self, 0x34) != 0xBu)
    {
        const uint32_t other = field<uint32_t>(self, 0x28);
        if (other != 0u && field<uint32_t>(gptr<void>(other), kAlive) != 0u && field<int32_t>(gptr<void>(other), kHealth) > 0)
        {
            field<uint32_t>(self, 0xC) = field<uint32_t>(self, 0x34);
            field<uint32_t>(self, 8) = field<uint32_t>(self, 0x34);
        }
    }
    return 1u;
}
#endif

// orig zettai 0x168838, mugen-1 0x173220, mugen-2 0x16a2d8, eigou-1 0x176fb8, eigou-2 0x173d40; cluster C01807
// Destroys the object: the tree container at +0x14c (head node at +4, element count at +8; nodes: parent +4, left +8, right +0xc,
// payload +0x14) is walked in order (the successor of a node is found through the right child, then the leftmost descendant, or up
// through the parents) and the payload of every node goes back to the node pool (Common_ReleasePoolNode_C00195); then the container's
// nodes are erased (C06417 with the root, when the count is not 0), the head is reset (count 0, links to itself, no root) and
// released through the heap C00024 (file name string, line 0x86). The vector at +4 / +8 of 0x14 byte records, each holding a
// vector of 0x18 byte elements (begin +8, end +0xc) is destroyed: every element
// through C01802 (flags 2), then the buffer at +8 through C00024 when it is not 0. The buffer at +4 of self is released, and with bit 0 of flags self is deleted (C00060).
void Game_DestroyTreeVectorObject_C01807(gptr<void> self, uint32_t flags)
{
    const auto word = [](uint32_t address) { return field<uint32_t>(gptr<void>(address), 0); };
    const auto put = [](uint32_t address, uint32_t value) { field<uint32_t>(gptr<void>(address), 0) = value; };
    const uint32_t tree = self.addr + 0x14Cu;
    uint32_t it = word(word(tree + 4) + 8); // sp[0]: the first node
    uint32_t head = word(tree + 4);
    if (it != head)
    {
        for (;;)
        {
            const uint32_t payload = word(it + 0x14);
            if (payload != 0u)
            {
                Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(payload))));
            }
            uint32_t right = word(it + 0xC);
            if (right != 0u)
            {
                it = right;
                while (word(it + 8) != 0u)
                    it = word(it + 8);
            }
            else
            {
                uint32_t node = it;
                uint32_t parent = word(node + 4);
                if (node != word(parent + 0xC))
                {
                    if (word(node + 0xC) != parent)
                        it = parent;
                }
                else
                {
                    it = parent;
                    node = parent;
                    parent = word(parent + 4);
                    while (node == word(parent + 0xC))
                    {
                        it = parent;
                        node = parent;
                        parent = word(parent + 4);
                    }
                    if (word(node + 0xC) != parent)
                        it = parent;
                }
            }
            head = word(tree + 4);
            if (it == head)
                break;
        }
    }
    if (word(tree + 8) != 0u)
        C06417(gptr<void>(tree), gptr<void>(word(word(tree + 4) + 4)));
    put(tree + 8, 0u);
    put(word(tree + 4) + 8, word(tree + 4));
    put(word(tree + 4) + 4, 0u);
    put(word(tree + 4) + 0xC, word(tree + 4));
    C00024(gptr<void>(kData_Heap_C01807), gptr<void>(word(tree + 4)), kData_Str_File_C01807, 0x86u);
    const uint32_t begin = word(self.addr + 4);
    const uint32_t end = word(self.addr + 8);
    if (begin != end)
    {
        uint32_t record = begin;
        do
        {
            const uint32_t buffer = record + 4u;
            const uint32_t first = word(buffer + 4);
            const uint32_t last = word(buffer + 8);
            for (uint32_t element = first; element != last;)
            {
                const uint32_t current = element;
                element += 0x18u;
                C01802(gptr<void>(current), 2u);
            }
            const uint32_t block = word(buffer + 4);
            if (block != 0u)
                C00024(gptr<void>(kData_Heap_C01807), gptr<void>(block), kData_Str_File_C01807, 0x86u);
            record += 0x14u;
        } while (record != end);
    }
    const uint32_t outer = word(self.addr + 4);
    if (outer != 0u)
        C00024(gptr<void>(kData_Heap_C01807), gptr<void>(outer), kData_Str_File_C01807, 0x86u);
    if ((flags & 1u) != 0u)
        C00060(self);
}
GA2_END_DISC_NS

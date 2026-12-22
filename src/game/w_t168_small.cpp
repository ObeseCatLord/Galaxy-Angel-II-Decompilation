// t168, game: a discarded debug format, two object destructors and the hinted insert of the 8 byte value map.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t168.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint32_t word168(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }

    // A word loaded with LW is sign-extended in its 64-bit register.
    uint64_t widen168(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x00154bb0, mugen-1 0x00158ac8, mugen-2 0x001554a8, eigou-1 0x0015aa90, eigou-2 0x00159938; cluster C01402
// descriptive name: formats into a 0x400 byte stack buffer with vsnprintf (size 0x3ff, argument list at sp + 0x458) and
// hands the text to C00300, which does nothing. a0 and a1 are only passed on to it. v0 stays vsnprintf's result.
int32_t Game_FormatDiscarded_C01402(uint64_t a0, uint64_t a1, gptr<const char> format, uint64_t a3, uint64_t a4,
                                    uint64_t a5, uint64_t a6, uint64_t a7, float f12, float f13, float f14, float f15,
                                    float f16, float f17, float f18, float f19)
{
    (void)a0;
    (void)a1;
    ::ga2::GuestFrame frame(0x480u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0x458u, a3);
    const uint64_t words[]{a4, a5, a6, a7};
    for (uint32_t i = 0; i < 4u; ++i)
        ::ga2::store<uint64_t>(sp + 0x460u + 8u * i, words[i]);
    const float floats[]{f12, f13, f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 8u; ++i)
        ::ga2::store<float>(sp + 0x438u + 4u * i, floats[i]);
    ::ga2::store<uint32_t>(sp + 0x400u, sp + 0x458u);
    const int32_t result = Libc_vsnprintf(gptr<char>(sp), 0x3ffu, format, gptr<void>(sp + 0x458u));
    ::ga2::store<uint8_t>(sp + 0x3ffu, 0u);
    ReturnImmediately_C00300();
    return result;
}

// orig zettai 0x001f4f08, mugen-1 0x0020e348, mugen-2 0x001f69c0, eigou-1 0x0021a970, eigou-2 0x0020f0a8; cluster C03918
// descriptive name: releases the 16 slots at +0x18. Each record destroys its 12 objects (+0x58; virtual slot +0xc of the
// table at object +8, with a1 = 3) and 12 animations (+0x88), then is freed (C00060) and its slot cleared.
void Game_ReleaseAnimRecords_C03918(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    uint32_t slot = self.addr + 0x18u;
    for (uint32_t index = 0u; index < 0x10u; ++index, slot += 4u)
    {
        const uint32_t record = word168(slot, 0);
        if (record == 0u)
            continue;
        uint32_t cursor = record + 0x88u;
        for (int32_t remaining = 0xb; remaining >= 0; --remaining, cursor += 4u)
        {
            const uint32_t object = word168(cursor - 0x30u, 0);
            if (object != 0u)
            {
                const uint32_t entry = word168(object, 8) + 8u;
                const int16_t delta = field<int16_t>(gptr<void>(entry), 0);
                const uint32_t target = word168(entry, 4);
                ::ga2::call<void(uint32_t, uint32_t)>(target, object + static_cast<uint32_t>(static_cast<int32_t>(delta)),
                                                      3u);
            }
            (void)AxlAnimDestroy(widen168(word168(cursor, 0)));
        }
        (void)C00060(gptr<void>(record));
        field<uint32_t>(gptr<void>(slot), 0) = 0u;
    }
}

// orig zettai 0x0018d0e0, mugen-1 0x0019a650, mugen-2 0x0018eb80, eigou-1 0x0019fdb0, eigou-2 0x0019b1d8; cluster C02329
// CEnemyUnitModel::vfn_1 (RTTI vtable slot 1), the destructor: stores the class table, queues the tree of every model
// (count and array at +0x6c / +0x70 on zettai and mugen-2, +0x70 / +0x74 elsewhere), runs vfn_3, on zettai and mugen-2
// releases the shared animation pair and pool node once, releases the buffer at +8, stores the base table and frees the
// object when bit 0 of flags is set.
void CEnemyUnitModel_vfn_1(gptr<void> self, uint32_t flags)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCount = 0x6cu, kModels = 0x70u;
#else
    constexpr uint32_t kCount = 0x70u, kModels = 0x74u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    field<uint32_t>(self, 0) = kData_Vtable_EnemyUnitModel_t168;
    int32_t count = static_cast<int32_t>(field<uint32_t>(self, kCount));
    if (count > 0)
    {
        uint32_t cursor = self.addr + kModels;
        int32_t index = 0;
        do
        {
            const uint32_t model = word168(cursor, 0);
            cursor += 4u;
            if (model != 0u)
            {
                Common_QueueTreeOfWord30_C00090(gptr<void>(model));
                count = static_cast<int32_t>(field<uint32_t>(self, kCount));
            }
            ++index;
        } while (index < count);
    }
    (void)CEnemyUnitModel_vfn_3(self);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (word168(kData_Ptr_SharedNode_t168, 0) != 0u)
    {
        (void)AxlAnimDestroy(widen168(word168(kData_Word_SharedAnimA_t168, 0)));
        (void)AxlAnimDestroy(widen168(word168(kData_Word_SharedAnimB_t168, 0)));
        Common_ReleasePoolNode_C00195(widen168(word168(kData_Ptr_SharedNode_t168, 0)));
        field<uint32_t>(gptr<void>(kData_Ptr_SharedNode_t168), 0) = 0u;
    }
#endif
    const uint32_t buffer = field<uint32_t>(self, 8);
    ::ga2::store<uint32_t>(frame.addr(), buffer);
    if (buffer != 0u)
        (void)C00024(gptr<void>(kData_Heap_EnemyModel_t168), gptr<void>(buffer), kData_Str_Repalloc_t168, 0x86u);
    field<uint32_t>(self, 0) = kData_Vtable_SLGModel_t168;
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x0028f7a8, mugen-1 0x002abcd8, mugen-2 0x002912b8, eigou-1 0x002b9d20, eigou-2 0x002acd58; cluster C06482
// descriptive name: std::map<int, V>::insert(position, value) of the 8 byte value map (SGI form, signed key; insert_unique
// C06485, node insertion C06484). Tree: header at +4 (leftmost +8, rightmost +0xc), count +8; node: colour +0, parent +4,
// left +8, right +0xc, key +0x10. The iterator written at result is the new node or the one found; result is returned.
uint64_t Game_PairMapInsertHint_C06482(uint64_t result, gptr<void> tree, gptr<void> hint, gptr<const void> key)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    const gptr<void> out(static_cast<uint32_t>(result));
    const uint32_t header = field<uint32_t>(tree, 4);
    const uint32_t position = field<uint32_t>(hint, 0);
    const auto keyWord = [&] { return static_cast<int32_t>(word168(key.addr, 0)); };
    const auto nodeKey = [](uint32_t node) { return static_cast<int32_t>(word168(node, 0x10)); };
    const auto viaUnique = [&](uint32_t temp) {
        (void)Game_PairMapInsertUnique_C06485(widen168(temp), tree, key);
        field<uint32_t>(out, 0) = word168(temp, 0);
        return result;
    };
    const auto insertAt = [&](uint32_t x, uint32_t y) {
        (void)Game_PairTreeInsert_C06484(result, tree, widen168(x), widen168(y), key);
        return result;
    };

    if (position == word168(header, 8))
    {
        if (field<uint32_t>(tree, 8) == 0u)
            return viaUnique(sp);
        if (keyWord() < nodeKey(position))
            return insertAt(position, position);
        return viaUnique(sp);
    }
    if (position == header)
    {
        const uint32_t rightmost = word168(position, 0xc);
        if (nodeKey(rightmost) < keyWord())
            return insertAt(0u, rightmost);
        return viaUnique(sp + 0x10u);
    }
    // the node before position (_Rb_tree_decrement as inlined), kept in the local at sp + 0x20
    uint32_t before = position;
    if (word168(position, 0) == 0u && word168(word168(position, 4), 4) == position)
        before = word168(position, 0xc);
    else if (word168(position, 8) != 0u)
    {
        before = word168(position, 8);
        while (word168(before, 0xc) != 0u)
            before = word168(before, 0xc);
    }
    else
    {
        uint32_t node = position;
        before = word168(node, 4);
        while (node == word168(before, 8))
        {
            node = before;
            before = word168(node, 4);
        }
    }
    ::ga2::store<uint32_t>(sp + 0x20u, before);
    if (nodeKey(before) < keyWord() && keyWord() < nodeKey(position))
    {
        if (word168(before, 0xc) == 0u)
            return insertAt(0u, before);
        return insertAt(position, position);
    }
    return viaUnique(sp + 0x30u);
}
GA2_END_DISC_NS

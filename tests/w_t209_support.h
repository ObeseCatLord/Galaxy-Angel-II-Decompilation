// t209 test support: the world the task object constructors run in (heap, handle tables, model system list, owner,
// clone pools and descriptor).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t209.h"
#include "w_t162_support.h"
#include "w_t197_support.h"

GA2_BEGIN_DISC_NS
namespace t209test
{
    using namespace t197test;

    constexpr uint32_t kSystem = 0x00610000u, kList = 0x00611000u, kSentinel = 0x00611100u, kOwner = 0x00620000u,
                       kTable = 0x00630000u, kDesc = 0x00800000u, kClump = 0x00801000u, kFrames = 0x00802000u,
                       kMaterials = 0x00803000u, kElements = 0x00804000u, kAtomics = 0x00805000u, kKeys = 0x00806000u,
                       kMotion = 0x00808000u, kState = 0x00807000u, kObjects = 0x00810000u, kAtoms = 0x00820000u,
                       kHeap = 0x00900000u, kMatrix = 0x00640000u;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kDescSlot = 0x5b4u, kPools = 0x5c0u, kWordAt = 0x448u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kDescSlot = 0x664u, kPools = 0x670u, kWordAt = 0x450u;
#else
    constexpr uint32_t kDescSlot = 0x728u, kPools = 0x734u, kWordAt = 0x4f0u;
#endif

    // lui / addiu (the low half signed), as the listings build addresses
    inline constexpr uint32_t address(uint32_t upper, int32_t lower)
    {
        return (upper << 16) + static_cast<uint32_t>(lower);
    }

    // The word the constructors keep sits at one of three offsets; all three get different values.
    inline void seedOwnerWords()
    {
        put32(kOwner + 0x448u, 0xfeed0448u);
        put32(kOwner + 0x450u, 0xfeed0450u);
        put32(kOwner + 0x4f0u, 0xfeed04f0u);
    }

    inline void seedBase()
    {
        seedHeap(kData_Heap_Default, kHeap, 0x10000u);
        constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
        const uint32_t words[][2] = {{kPool + 4u, kSlots},      {kPool + 8u, kSlots + 0x10u}, {kPool + 0x14u, kTags},
                                     {kPool + 0x18u, kTags + 0x10u}, {kPool + 0x20u, kFree},  {kPool + 0x24u, kFree},
                                     {kPool + 0x28u, kFree + 0x10u}, {kPool + 0x2cu, kFree + 0x20u}};
        for (const auto &w : words)
            put32(w[0], w[1]);
        for (uint32_t i = 0; i < 4u; ++i)
            put32(kFree + 4u * i, i);
        put32(kData_Ptr_HandleTables_t105, kPool);
        put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
        put32(kData_Ptr_ModelSystem_t209, kSystem);
        put32(kSystem + 4u, kList);
        put32(kList + 0x2cu, kSentinel);
        put32(kSentinel, kSentinel);
        put32(kSentinel + 4u, kSentinel);
        put32(kData_Word_ObjSerial_t209, 41u);
        put32(kData_Ptr_Owner_t209, kOwner);
        seedOwnerWords();
    }

    // The clone's pools and the descriptor (two atomics, frames and materials), named by the owner's table at descOffset.
    inline void seedModel(uint32_t descOffset)
    {
        put32(kOwner + kDescSlot, kTable);
        put32(kTable + descOffset, kDesc);
        put32(kData_Word_2cf7a4, 0x21u);
        put32(kData_Word_2cf78c, 0x31u);
        AxlFixedMemPool_Init(gptr<void>(kOwner + kPools), kObjects, 0x800u, 0x400u);
        AxlFixedMemPool_Init(gptr<void>(kOwner + kPools + 0x18u), kAtoms, 0x2000u, 0x800u);
        put32(kDesc + 0xcu, kClump);
        put32(kDesc + 0x1cu, kMotion);
        put32(kMotion + 0x10u, 0x5f544d41u);
        put32(kMotion + 0x14u, 1u);
        put32(kClump + 4u, kFrames);
        put32(kClump + 8u, 2u);
        put32(kClump + 0x10u, kMaterials);
        put32(kClump + 0x14u, 2u);
        put32(kClump + 0x18u, kAtomics);
        put32(kClump + 0x1cu, 2u);
        put32(kClump + 0x20u, kState);
        for (uint32_t i = 0; i < 2u; ++i)
        {
            const uint32_t frame = kFrames + 0xc0u * i, material = kMaterials + 0x80u * i, element = kElements + 0x100u * i;
            put32(frame, i + 1u);
            put32(frame + 0xcu, i == 0u ? 0u : 1u);
            put32(frame + 0x1cu, i == 0u ? 2u : 0u);
            put32(material, 0xaa01u + i);
            put32(material + 0x50u, element + 0x10u);
            put32(material + 0x54u, element + 0x10u);
            put32(material + 0x58u, 1u);
            put32(element + 0x10u, material + 0x50u);
            put32(kAtomics + 0x40u * i + 0x10u, kKeys);
            put32(kAtomics + 0x40u * i + 0x14u, kKeys + 4u);
        }
        put32(kKeys, 1u);
        put32(kKeys + 4u, 0xaa01u);
        for (uint32_t i = 0; i < 16u; ++i)
            put32(kMatrix + 4u * i, 0x40000000u + i * 0x111u);
    }

    // The callee steps of the listings, written out for the models.
    inline void vtables(uint32_t object, uint32_t update)
    {
        put32(object + 0x8u, kData_Vtbl_Obj8_t209);
        put32(object + 0x2cu, kData_Vtbl_Obj2C_t209);
        put32(object + 0x24u, kData_Vtbl_Obj24_t209);
        put32(kData_Word_ObjSerial_t209, 42u);
        put32(object + 0x50u, update);
    }
    inline uint32_t modelObject(uint32_t handler, uint32_t update)
    {
        const uint32_t object = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, handler, 0u);
        vtables(object, update);
        const uint32_t record = C00059(0x28u).addr;
        const uint32_t words[10] = {3u, 0u, 0u, 0u, 0u, 0u, 0u, kData_Vtbl_Record_t209, 0u, 0u};
        for (uint32_t i = 0; i < 10u; ++i)
            put32(record + 4u * i, words[i]);
        put32(object + 0x60u, record);
        C00422(gptr<void>(kList), record);
        return object;
    }
    inline void armModel(uint32_t object, uint32_t callback)
    {
        const uint32_t record = get32(object + 0x60u);
        put32(record + 0x10u, 1u);
        put32(record + 0x14u, 0u);
        put32(record + 0x18u, 1u);
        put32(record + 0x20u, callback);
        put32(record + 0x24u, object);
    }
    inline void cloneModel(uint32_t object)
    {
        const uint32_t clone = Common_CloneModel_C00641(gptr<void>(kOwner + kPools), gptr<void>(kDesc)).addr;
        put32(object + 0x64u, clone);
        Axl_SetFloat_4(gptr<void>(get32(clone + 4u)), 0.0f);
        Axl_SetWord_0(gptr<void>(get32(get32(object + 0x64u) + 4u)), 1u);
    }
    inline bool inHeap(uint32_t a) { return a >= kHeap && a < kHeap + 0x10000u; }
}
GA2_END_DISC_NS

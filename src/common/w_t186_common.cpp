// Wave t186, common: a light and colour matrix refresh, the construction of a tree task object and the teardown of an
// asn/st.c object. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
}

// orig zettai 0x001188c0, mugen-1 0x00120970, mugen-2 0x00119b78, eigou-1 0x00121d40, eigou-2 0x00120fa0; cluster C00440
// Builds the light matrix of the three directions at +0, +0x10, +0x20, scales its columns by the intensities +0x60..0x68,
// puts 1 - intensity in its fourth row and sends it as matrix 2; then the colour matrix of +0x30..0x50 and +0x70 as matrix
// 3. Frame 0x50 (the matrix at +0).
void Common_SendLightMatrices_C00440(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x40, w114::kS0);
    w114::save(frame, 0x48, w114::kRa);
    const uint32_t s = self.addr;
    const gptr<float> matrix(frame.addr());
    sceVu0NormalLightMatrix(matrix, gptr<float>(s), gptr<float>(s + 0x10u), gptr<float>(s + 0x20u));
    const float scale[3] = {load<float>(s + 0x60u), load<float>(s + 0x64u), load<float>(s + 0x68u)};
    for (uint32_t column = 0; column < 3u; ++column)
        for (uint32_t row = 0; row < 3u; ++row)
        {
            const uint32_t cell = frame.addr() + 0x10u * row + 4u * column;
            store<float>(cell, load<float>(cell) * scale[column]);
        }
    for (uint32_t column = 0; column < 3u; ++column)
        store<float>(frame.addr() + 0x30u + 4u * column, 1.0f - scale[column]);
    AxlAddMatrix(2u, matrix);
    sceVu0LightColorMatrix(matrix, gptr<float>(s + 0x30u), gptr<float>(s + 0x40u), gptr<float>(s + 0x50u),
                           gptr<float>(s + 0x70u));
    AxlAddMatrix(3u, matrix);
}

// orig zettai 0x00105780, mugen-1 0x001083a8, mugen-2 0x00106908, eigou-1 0x001082a0, eigou-2 0x00108510; cluster C00087
// Constructor of a tree task object: clears it, installs the base vtables (+0x8, +0x24, +0x2c) and then its own, creates the
// global handle table object on first use (0x144c bytes) and links the object into it (group 0); +0x30 is the link's
// result, which is also v0. +0x38 is left alone. Frame 0x30.
uint32_t Common_ConstructTreeTask_C00087(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t s = self.addr;
    uint32_t tables = load<uint32_t>(kData_Ptr_RaHandleTables_t186);
    const auto put = [s](uint32_t offset, uint32_t value) { store<uint32_t>(s + offset, value); };
    put(0x18u, 0u);
    put(0x08u, kData_Vtbl_HierarchyBase_t186);
    put(0x00u, 0u);
    put(0x24u, kData_Vtbl_ListItemBase_t186);
    put(0x04u, 0u);
    put(0x2cu, kData_Vtbl_SListItemBase_t186);
    put(0x20u, 0u);
    put(0x28u, 0u);
    put(0x08u, kData_Vtbl_TaskBase_t186);
    put(0x24u, kData_Vtbl_TaskListItem_t186);
    put(0x2cu, kData_Vtbl_TaskDelayItem_t186);
    for (const uint32_t offset : {0x0cu, 0x10u, 0x14u, 0x1cu, 0x30u, 0x34u, 0x3cu, 0x40u, 0x44u})
        put(offset, 0u);
    if (tables == 0u)
    {
        tables = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(tables));
        store<uint32_t>(kData_Ptr_RaHandleTables_t186, tables);
    }
    const uint32_t link = Common_LinkObjectIntoGroup_C00079(gptr<void>(tables), self, 0u, 0u);
    put(0x30u, link);
    return link;
}

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
namespace
{
    // the walk's callback (a label of the program)
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kReleaseEntry186 = 0x0023a7c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kReleaseEntry186 = 0x002474c0u;
#else
    constexpr uint32_t kReleaseEntry186 = 0x0023b830u;
#endif
}

// orig mugen-1 0x0023a018, eigou-1 0x00246d18, eigou-2 0x0023b088; cluster C04501
// descriptive name (source asn_vm.c): tears an assembler object down. Frees the block at +4 when flag 1 of +0 is set, walks
// and frees the hash table at +0x68, releases the nodes and resets the words (+0x20 to -1). Frame 0x10.
void Asn_TeardownVm_C04501(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t s = self.addr;
    if ((load<uint32_t>(s) & 1u) != 0u)
        (void)Asn_FreeBlock_C04487(gptr<void>(load<uint32_t>(s + 4u)));
    const uint32_t table = load<uint32_t>(s + 0x68u);
    if (table != 0u)
    {
        Asn_ForEachEntry_C04471(gptr<void>(table), kReleaseEntry186, 0u);
        (void)Asn_FreeHashTable_C04473(gptr<void>(load<uint32_t>(s + 0x68u)));
    }
    Asn_ReleaseAllNodes_C04520(self);
    store<uint32_t>(s + 0x04u, 0u);
    store<uint32_t>(s + 0x70u, 0u);
    store<uint32_t>(s + 0x20u, 0xffffffffu);
    for (const uint32_t offset : {0x68u, 0x74u, 0x78u, 0x00u, 0x08u, 0x1cu, 0x28u, 0x84u, 0x88u, 0x6cu})
        store<uint32_t>(s + offset, 0u);
}
#endif

// orig zettai 0x00223520, mugen-1 0x0023d110, mugen-2 0x00224fd0, eigou-1 0x00249e48, eigou-2 0x0023e160; cluster C04563
// Sets a timer object up for timer 0 or 1 (kind, the whole register; else 0): the addresses of its MODE, COUNT, COMP and
// HOLD registers at +0..0xc, +0x10 = 0, +0x18 = -1 (no handler yet), then starts it (C04565). Returns 1. Frame 0x10.
int32_t Common_SetUpTimer_C04563(::ga2::gptr<void> self, uint64_t kind, uint32_t value, int64_t enable)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    if (kind >= 2u)
        return 0;
    const uint32_t s = self.addr;
    const uint32_t base = kind == 0u ? 0x10000000u : 0x10000800u;
    store<uint32_t>(s + 0x0u, base + 0x10u);
    store<uint32_t>(s + 0x4u, base);
    store<uint32_t>(s + 0x8u, base + 0x20u);
    store<uint32_t>(s + 0xcu, base + 0x30u);
    store<uint64_t>(s + 0x10u, 0u);
    store<uint32_t>(s + 0x18u, 0xffffffffu);
    (void)Common_StartTimerInterrupt_C04565(self, value, enable, 0u);
    return 1;
}
GA2_END_DISC_NS

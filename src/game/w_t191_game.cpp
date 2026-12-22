// Wave t191, small game routines.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // jalr through the slot at table +8: {i16 this offset, i16, u32 function}; a1 = 3, a2 = `keep`
    void destroy191(uint32_t table, uint32_t base, uint32_t keep)
    {
        const uint32_t entry = table + 8u;
        const int32_t offset = load<int16_t>(entry);
        const uint32_t function = load<uint32_t>(entry + 4u);
        ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(function, base + static_cast<uint32_t>(offset), 3u, keep);
    }
}

// orig zettai 0x0016c180, mugen-1 0x00176b40, mugen-2 0x0016dc20, eigou-1 0x0017a800, eigou-2 0x00177660; cluster C01867
// Looks along the list at object +0x10 (next +0) for a node whose word +0x34 is 0x9d and sets the float of the scream
// bank under its id (+0x60). The object is tested as a whole register. Frame 0x20: s0 +0, ra +8.
void Game_SetKeyedFloatOfNode9D_C01867(uint64_t object, float value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x10u, ::ga2::g_env.ctx->f[20]);
    uint32_t node = 0u;
    if (object != 0u)
    {
        node = load<uint32_t>(static_cast<uint32_t>(object) + 0x10u);
        if (node != 0u && load<uint32_t>(node + 0x34u) != 0x9du)
        {
            do
                node = load<uint32_t>(node);
            while (node != 0u && load<uint32_t>(node + 0x34u) != 0x9du);
        }
    }
    if (node == 0u)
        return;
    const gptr<void> bank = Common_GetScreamBank_C00890();
    (void)Common_SetKeyedFloat1C(value, bank.addr, static_cast<int32_t>(load<uint32_t>(node + 0x60u)));
}

// orig zettai 0x0016c308, mugen-1 0x00176cc8, mugen-2 0x0016dda8, eigou-1 0x0017a988, eigou-2 0x001777e8; cluster C01872
// Makes `matrix` the matrix source of the scream bank (mode 0). Frame 0x10: s0 +0, ra +8.
void Game_SetScreamBankMatrixSource_C01872(gptr<void> matrix)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const gptr<void> bank = Common_GetScreamBank_C00890();
    Common_SetMatrixSourceOfGlobal(bank, matrix, 0u);
}

// orig zettai 0x001d5e88, mugen-1 0x001ee0c8, mugen-2 0x001d7930, eigou-1 0x001f8178, eigou-2 0x001eeca8; cluster C03400
// Deletes (flags 3) and clears the two background models at +0x94 and +0x98. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_DeleteBgModelPair_C03400(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10, w114::kRa);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = self.addr + 0x94u + 4u * i;
        const uint32_t model = load<uint32_t>(slot);
        if (model != 0u)
        {
            Game_DeleteBgModel_C03358(gptr<void>(model), 3u);
            store<uint32_t>(slot, 0u);
        }
    }
}

// orig zettai 0x0013dc18, mugen-1 0x0013fbc0, mugen-2 0x0013e7c8, eigou-1 0x0013f7d0, eigou-2 0x001409f0; cluster C01044
// Releases the record of the singleton pointer: destroys the object its handle names, restores the word at +0x10 of the
// record's first object, destroys the two objects at +8 and +0xc, releases the node +4 from the list +0, deletes the
// list and frees the record. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
void Game_ReleaseOmakeRecord_C01044()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t slot = kData_Word_OmakeRecord_t191;
    uint32_t record = load<uint32_t>(slot);
    if (record == 0u)
        return;
    uint32_t table = load<uint32_t>(kData_Word_HandleTable_t191);
    if (table == 0u)
    {
        table = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(kData_Word_HandleTable_t191, table);
        record = load<uint32_t>(slot);
    }
    const uint32_t found = HandleTable_GetValue(gptr<void>(table), load<uint32_t>(record + 0x10u));
    if (found != 0u)
        destroy191(load<uint32_t>(found + 0x24u), found + 0x1cu, found + 0x1cu);
    const uint32_t current = load<uint32_t>(slot);
    store<uint32_t>(current + 0x10u, load<uint32_t>(kData_Word_OmakeSaved_t191));
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t entry = load<uint32_t>(slot) + 4u * i + 8u;
        const uint32_t object = load<uint32_t>(entry);
        if (object != 0u)
        {
            destroy191(load<uint32_t>(object + 0x18u), object, object);
            store<uint32_t>(entry, 0u);
        }
    }
    uint32_t data = load<uint32_t>(slot);
    const uint32_t node = load<uint32_t>(data + 4u);
    if (node != 0u)
    {
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(data)), gptr<void>(node));
        data = load<uint32_t>(slot);
    }
    const uint32_t list = load<uint32_t>(data);
    if (list != 0u)
    {
        Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
        store<uint32_t>(data, 0u);
    }
    const uint32_t last = load<uint32_t>(slot);
    if (last != 0u)
    {
        (void)C00060(gptr<void>(last));
        store<uint32_t>(slot, 0u);
    }
}
GA2_END_DISC_NS

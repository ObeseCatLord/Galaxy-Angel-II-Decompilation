// t237: the node pool allocator and the node lookup, the object rebinding by key, the file record close of the asn
// reader, the model draw method and the movie manager's release.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t237.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int64_t sx237m(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }
    // the saves of a prologue whose frame is gone again before the tail jump
    void saveRaOnly237()
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }
}

// orig zettai 0x00120778, mugen-1 0x00120990, mugen-2 0x001207f8, eigou-1 0x00120990, eigou-2 0x00120990; cluster C00560
// Takes a record from the fixed node pool (tail call). The leaves behind it in the cluster's range are not referenced.
gptr<void> Common_AllocCgNode_C00560()
{
    saveRaOnly237();
    return AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_CgNode_t237));
}

// orig zettai 0x00120a08, mugen-1 0x00120c20, mugen-2 0x00120a88, eigou-1 0x00120c20, eigou-2 0x00120c20; cluster C00565
// Looks a node up by name (tail call). The function behind it in the cluster's range is not referenced.
gptr<void> Common_FindNodeByName_C00565(gptr<const char> name)
{
    saveRaOnly237();
    return Axl_FindNodeByName(name);
}

// orig zettai 0x001066a8, mugen-1 0x00106708, mugen-2 0x00106730, eigou-1 0x00106708, eigou-2 0x00106708; cluster C00114
// Looks `key` up in the handle table of `self`; for a live object, moves it in the task group lists at self+0x143c from
// its two words at +0x40 to the two at `source`, and copies them in. 0 when there is no object. Frame 0x30: the key at
// +0 and +4, s0 +0x10, s1 +0x18, ra +0x20.
int32_t Common_RebindTaskGroup_C00114(gptr<void> self, uint32_t key, gptr<const uint32_t> source)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(sp, key);
    store<uint32_t>(sp + 4u, key);
    const uint32_t found = HandleTable_Get(self, key).addr;
    const uint32_t object = found != 0u ? load<uint32_t>(found) : 0u;
    if (object == 0u)
        return 0;
    Common_UpdateTaskGroupMembership_C00133(gptr<void>(self.addr + 0x143cu), load<uint32_t>(sp),
                                            gptr<const uint32_t>(object + 0x40u), source);
    Common_CopyTwoWords_C00124(gptr<void>(object), source);
    return 1;
}

// orig zettai 0x0021c108, mugen-1 0x00235af0, mugen-2 0x0021dbb8, eigou-1 0x002427f0, eigou-2 0x00236b60; cluster C04481
// Frees the block of a record that owns one (bit 0 of +0xc, block at +0x10) and clears the record; +0x1c becomes -1.
// Returns 1. Frame 0x10: s0 +0, ra +8. The functions behind it in the cluster's range are not referenced.
int32_t Asn_CloseFileRecord_C04481(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t o = self.addr;
    if ((load<uint32_t>(o + 0xcu) & 1u) != 0u)
        (void)Asn_FreeBlock_C04487(gptr<void>(load<uint32_t>(o + 0x10u)));
    store<uint32_t>(o + 0xcu, 0u);
    store<uint32_t>(o + 0x10u, 0u);
    store<uint32_t>(o + 0x14u, 0u);
    store<uint32_t>(o + 0x18u, 0u);
    store<uint32_t>(o + 0x1cu, 0xffffffffu);
    return 1;
}

// orig zettai 0x001170e0, mugen-1 0x001171b8, mugen-2 0x00117160, eigou-1 0x001171b8, eigou-2 0x001171b8; cluster C00399
// CModel::vfn_2 (vtable name): for a visible model (+0xd0) with a clump, selects the light set (+0x64) and the view
// object (+0x68), clears two Z states and renders the clump. Returns 1. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t CModel_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t o = self.addr;
    if (load<uint32_t>(o + 0xd0u) == 0u)
        return 1;
    const uint32_t clump = Common_CurrentRecordWord4(self);
    if (clump != 0u)
    {
        Common_SelectLightSet_C00457(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_Global_t237) + 8u)),
                                     sx237m(load<uint32_t>(o + 0x64u)));
        Common_SelectViewObject_C00463(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_Global_t237) + 0xcu)),
                                       sx237m(load<uint32_t>(o + 0x68u)));
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 0u);
        AxlClumpRender(static_cast<uint64_t>(sx237m(clump)));
    }
    return 1;
}

// orig zettai 0x00119e90, mugen-1 0x00119fe8, mugen-2 0x00119f10, eigou-1 0x00119fe8, eigou-2 0x00119fe8; cluster C00469
// Releases what the movie request at self+4 holds. +0 in use, +4 kind: kind 1 first resets the movie state, the stream
// is shut down, then for kind 1 the sound (+0x4c, voice +0x34) and the buffer +0x18 are released; the buffer +0x10 is
// released for every kind, kind 2 lifts the file system pause. eigou-1 also clears +0x30. common/moviemngr.cpp.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Common_ReleaseMovieRequest_C00469(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t o = self.addr;
    const gptr<void> heap(kData_Heap_Default_t237);
    const uint64_t file = kData_Str_MovieFile_t237;
    if (load<uint32_t>(load<uint32_t>(o + 4u)) == 0u)
        return;
    if (load<uint32_t>(load<uint32_t>(o + 4u) + 4u) == 1u)
        (void)Common_ResetMovieState_C00479();
    Game_ShutdownMovie_C05031();
    uint32_t p = load<uint32_t>(o + 4u);
    if (load<uint32_t>(p + 4u) == 1u)
    {
        if (load<uint32_t>(p + 0x4cu) != 0u)
        {
            (void)Game_SoundStopVoice_C04230(sx237m(load<uint32_t>(p + 0x34u)));
            (void)AxlMsFileClose(static_cast<uint64_t>(sx237m(load<uint32_t>(load<uint32_t>(o + 4u) + 0x4cu))));
            p = load<uint32_t>(o + 4u);
            store<uint32_t>(p + 0x4cu, 0u);
        }
        if (load<uint32_t>(p + 0x18u) != 0u)
        {
            (void)C00024(heap, gptr<void>(load<uint32_t>(p + 0x18u)), file, 0x2f5u);
            p = load<uint32_t>(o + 4u);
            store<uint32_t>(p + 0x18u, 0u);
        }
    }
    if (load<uint32_t>(p + 0x10u) != 0u)
    {
        (void)C00024(heap, gptr<void>(load<uint32_t>(p + 0x10u)), file, 0x2fdu);
        p = load<uint32_t>(o + 4u);
        store<uint32_t>(p + 0x10u, 0u);
    }
    if (load<uint32_t>(p + 4u) == 2u)
    {
        if (C04435() != 0)
            (void)AxlMsPauseSystem(0u, 0u);
        p = load<uint32_t>(o + 4u);
    }
    store<uint32_t>(p, 0u);
    store<uint32_t>(p + 4u, 0u);
    store<uint32_t>(p + 8u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(p + 0x30u, 0u);
#endif
}
GA2_END_DISC_NS

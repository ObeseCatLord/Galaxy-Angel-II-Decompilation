// t237: the methods of the SCREAM sound service manager (stop, reset, busy wait), the destructors of the handle list
// that owns the sound bank, and the thread that stores GS images.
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
    constexpr uint32_t kSlots237 = 24u;

    uint32_t listEnd237() { return load<uint32_t>(load<uint32_t>(kData_Obj_SoundList_t237 + 4u)); }

    // Calls the delete method (table entry at +0x18: this adjustment, function) of every member of the node list at
    // +0x20 with flags 3, then destroys the pool of the scream bank.
    void releaseMembers237(uint32_t owner)
    {
        if (load<uint32_t>(owner + 4u) != 0u)
            C00912(gptr<void>(load<uint32_t>(owner + 4u)), 3u);
        const uint32_t end = owner + 0x20u;
        uint32_t node = load<uint32_t>(owner + 0x20u);
        while (node != end)
        {
            const uint32_t member = node - 4u;
            const uint32_t next = load<uint32_t>(node);
            if (member != 0u)
            {
                const uint32_t entry = load<uint32_t>(member) + 0x18u;
                const int32_t adjust = static_cast<int32_t>(::ga2::load<int16_t>(entry));
                const uint32_t function = load<uint32_t>(entry + 4u);
                ::ga2::call<void(gptr<void>, uint32_t)>(function,
                                                        gptr<void>(member + static_cast<uint32_t>(adjust)), 3u);
            }
            node = next;
        }
        Common_DestroyScreamPool_C00918();
    }
}

// orig zettai 0x00131d10, mugen-1 0x00132690, mugen-2 0x001323d0, eigou-1 0x001327f0, eigou-2 0x00132690; cluster C00888
// Destructor of the handle list object: deletes its members and the scream pool; bit 0 of the flags releases the object
// (tail call). Returns that call's value, else 0. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
uint64_t Common_DestroyHandleList_C00888(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        for (uint32_t i = 0; i < 4u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x20u, w114::kRa);
        releaseMembers237(self.addr);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x00131e48, mugen-1 0x001327c8, mugen-2 0x00132508, eigou-1 0x00132928, eigou-2 0x001327c8; cluster C00891
// Deletes the handle list object the global word holds, with its members and the scream pool, and clears the word. The
// leaf behind it in the cluster's range is not referenced. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
void Common_DeleteHandleList_C00891()
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 4u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t object = load<uint32_t>(kData_Ptr_HandleList_t237);
    if (object == 0u)
        return;
    releaseMembers237(object);
    (void)C00060(gptr<void>(object));
    store<uint32_t>(kData_Ptr_HandleList_t237, 0u);
}

// orig zettai 0x0012f0f0, mugen-1 0x0012f968, mugen-2 0x0012f7b0, eigou-1 0x0012fac8, eigou-2 0x0012f968; cluster C00820
// CScreamSoundServiceMngImp::vfn_1 (vtable name), the destructor: command 0x14, the 24 voice slots at +8 destroyed
// from the last to the first, the base class table stored; bit 0 of the flags releases the object (tail call), else
// the base table's address is left in v0. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
uint64_t CScreamSoundServiceMngImp_vfn_1(gptr<void> self, uint64_t flags)
{
    const uint32_t o = self.addr;
    {
        ::ga2::GuestFrame frame(0x30u);
        for (uint32_t i = 0; i < 4u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x20u, w114::kRa);
        store<uint32_t>(o, kData_Vtbl_ScreamMngImp_t237);
        (void)Sce_ScreamCommand14_C05422();
        if (o != 0xfffffff8u)
        {
            for (uint32_t slot = o + 8u + 4u * kSlots237; slot != o + 8u;)
            {
                slot -= 4u;
                (void)Game_DestroyVoiceSlot_C00830(gptr<void>(slot), 2u);
            }
        }
        store<uint32_t>(o, kData_Vtbl_ScreamMng_t237);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return kData_Vtbl_ScreamMng_t237;
}

// orig zettai 0x0012e688, mugen-1 0x0012ef00, mugen-2 0x0012ed48, eigou-1 0x0012f060, eigou-2 0x0012ef00; cluster C00809
// CScreamSoundServiceMngImp::vfn_3 (vtable name): releases every ready voice slot, ends all entries of the list
// (C00804 with stop) until it is empty, sends command 0x42 with 1 and acquires 24 empty entries anew; +4 is cleared.
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
void CScreamSoundServiceMngImp_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 4u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t o = self.addr;
    for (uint32_t i = 0; i < kSlots237; ++i)
    {
        const uint32_t slot = o + 8u + 4u * i;
        if (Common_IsReady(gptr<uint32_t>(slot)) != 0u)
            (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(slot));
    }
    if (load<uint32_t>(kData_Obj_SoundList_t237 + 0x18u) != 0u)
    {
        do
            Common_C00804(self, 1);
        while (load<uint32_t>(kData_Obj_SoundList_t237 + 0x18u) != 0u);
    }
    (void)Sce_ScreamCommand42_C05425(1u);
    for (uint32_t i = 0; i < kSlots237; ++i)
    {
        const uint32_t slot = o + 8u + 4u * i;
        store<uint32_t>(slot, 0u);
        (void)Common_PoolAcquireEntry(self, gptr<void>(slot), 0xffffffffu, 0x400u, 0u, 0u, 0u);
    }
    store<uint32_t>(o + 4u, 0u);
}

// orig zettai 0x0012e880, mugen-1 0x0012f0f8, mugen-2 0x0012ef40, eigou-1 0x0012f258, eigou-2 0x0012f0f8; cluster C00811
// CScreamSoundServiceMngImp::vfn_6 (vtable name): resumes every paused entry of the list (command 0x10 for bit 1) and
// clears bits 1 and 2; returns how many had one of them. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20,
// ra +0x28.
int32_t CScreamSoundServiceMngImp_vfn_6(gptr<void> self)
{
    static_cast<void>(self);
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);
    uint32_t node = load<uint32_t>(kData_Obj_SoundList_t237);
    uint32_t count = 0u;
    if (node != listEnd237())
    {
        do
        {
            const uint32_t entry = load<uint32_t>(node + 8u);
            const uint32_t next = load<uint32_t>(node);
            if ((load<uint32_t>(entry) & 6u) != 0u)
                ++count;
            if ((load<uint32_t>(entry) & 2u) != 0u)
                (void)Sce_ScreamCommand10_C05421(load<uint32_t>(entry + 4u));
            store<uint32_t>(entry, load<uint32_t>(entry) & 0xfffffff9u);
            node = next;
        } while (node != listEnd237());
    }
    return static_cast<int32_t>(count);
}

// orig zettai 0x0012e940, mugen-1 0x0012f1b8, mugen-2 0x0012f000, eigou-1 0x0012f318, eigou-2 0x0012f1b8; cluster C00812
// CScreamSoundServiceMngImp::vfn_7 (vtable name): pumps the driver until no entry of the list has bit 0 set, at most
// `limit` times. 1 when none is left, 0 when the limit is reached. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18,
// ra +0x20.
int32_t CScreamSoundServiceMngImp_vfn_7(gptr<void> self, int64_t limit)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 4u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x20u, w114::kRa);
    int64_t count = 0;
    for (;;)
    {
        bool done = true;
        uint32_t node = load<uint32_t>(kData_Obj_SoundList_t237);
        while (node != listEnd237())
        {
            const uint32_t flags = load<uint32_t>(load<uint32_t>(node + 8u));
            node = load<uint32_t>(node);
            if ((flags & 1u) != 0u)
            {
                done = false;
                break;
            }
        }
        if (done)
            return 1;
        if (!(count < limit))
            return 0;
        count = static_cast<int32_t>(static_cast<uint32_t>(count) + 1u);
        (void)Sce_ScreamPollCallbacks_C05375();
        Common_C00804(self, 0);
        (void)Game_C04835();
    }
}

// orig zettai 0x00134098, mugen-1 0x00134af0, mugen-2 0x00134758, eigou-1 0x00134c50, eigou-2 0x00134af0; cluster C00941
// The store image thread: sleeps; state 2 ends the thread, state 1 stores the image of the request (C00937 to the
// address at +0x70), calls its function (+0x74) with +0x70 and +0x78, clears the status, request and state words and
// restarts the Axl packet. Frame 0x40: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, s5 +0x28, ra +0x30.
void Common_StoreImageThread_C00941()
{
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x30u, w114::kRa);
    for (;;)
    {
        (void)SleepThread();
        if (load<uint32_t>(kData_Word_StoreState_t237) == 2u)
            ExitDeleteThread();
        if (load<uint32_t>(kData_Word_StoreState_t237) != 1u)
            continue;
        const uint32_t request = load<uint32_t>(kData_Word_StoreRequest_t237);
        (void)GsExecStoreImageSleeping_C00937(request, load<uint32_t>(request + 0x70u));
        const uint32_t again = load<uint32_t>(kData_Word_StoreRequest_t237);
        const uint32_t function = load<uint32_t>(again + 0x74u);
        if (function != 0u)
            ::ga2::call<void(uint32_t, uint32_t)>(function, load<uint32_t>(again + 0x70u),
                                                  load<uint32_t>(again + 0x78u));
        store<uint32_t>(kData_Word_StoreStatus_t237, 0u);
        store<uint32_t>(kData_Word_StoreRequest_t237, 0u);
        store<uint32_t>(kData_Word_StoreState_t237, 0u);
        Axl_PktRestart();
    }
}
GA2_END_DISC_NS

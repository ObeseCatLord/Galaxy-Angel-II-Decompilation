// t242: small functions: a list walk, the closing of the named sound files, two walks through a handle, the frame's world
// accessor, list removal with deletion, two fetches through a virtual slot and the release of the two font textures.
#include "ga2gen.h"
#include "ga2/assert_trap.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t242.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    int64_t sx242s(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }

    // The node of a handle, 0 when the handle does not resolve.
    uint32_t handleNode242(uint32_t table, uint32_t handle)
    {
        const gptr<void> slot = HandleTable_Get(gptr<void>(table), handle);
        return slot.addr != 0u ? load<uint32_t>(slot.addr) : 0u;
    }

    // C00427 / C00428: the word removed from the list at self + 0x28 and, when `object` (the whole register) is not zero,
    // the object deleted through the slot at +8 of its table at +0x1c (flags 3). Frame 0x20: key +0, s0 +0x10, ra +0x18.
    void removeAndDelete242(gptr<void> self, uint64_t object)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x10u, w114::kS0);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t o = static_cast<uint32_t>(object);
        store<uint32_t>(frame.addr(), o);
        Common_ListRemoveEqualWord_C06160(gptr<void>(self.addr + 0x28u), frame.ptr<const uint32_t>(0u));
        if (object == 0u)
            return;
        const uint32_t slot = load<uint32_t>(o + 0x1cu) + 8u;
        const int16_t adjust = load<int16_t>(slot);
        const uint32_t function = load<uint32_t>(slot + 4u);
        ::ga2::call<void(gptr<void>, int32_t)>(function, gptr<void>(o + static_cast<uint32_t>(static_cast<int32_t>(adjust))),
                                               3);
    }

    // C04513 / C04516: the virtual function at self + `offset` with (self, argument, &word on the frame, self[+0x28]);
    // a zero result (whole register) returns 3, else the frame word goes to *out and 0 is returned. Frame 0x20: the word
    // +0, s0 +0x10, ra +0x18.
    int32_t fetch242(gptr<void> self, uint32_t offset, uint64_t argument, gptr<uint32_t> out)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x10u, w114::kS0);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t function = load<uint32_t>(self.addr + offset);
        const uint64_t found = ::ga2::call<uint64_t(gptr<void>, uint64_t, uint32_t, int32_t)>(
            function, self, argument, frame.addr(), static_cast<int32_t>(load<uint32_t>(self.addr + 0x28u)));
        const uint32_t word = load<uint32_t>(frame.addr());
        if (found == 0u)
            return 3;
        store<uint32_t>(out.addr, word);
        return 0;
    }
}

// orig zettai 0x001206e8, mugen-1 0x00120900, mugen-2 0x00120768, eigou-1 0x00120900, eigou-2 0x00120900; cluster C00558
// Walks the list that begins at word +0 of self until it is back at self (or reaches 0), with no effect but its frame:
// self +0, the node +4, self +8. The function behind it in the cluster's range is not referenced.
void Common_WalkList_C00558(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    store<uint32_t>(frame.addr(), self.addr);
    uint32_t node = load<uint32_t>(self.addr);
    store<uint32_t>(frame.addr() + 8u, self.addr);
    for (;;)
    {
        store<uint32_t>(frame.addr() + 4u, node);
        if (node == self.addr || node == 0u)
            return;
        node = load<uint32_t>(node);
    }
}

// orig zettai 0x00109930, mugen-1 0x00109990, mugen-2 0x001099b0, eigou-1 0x00109990, eigou-2 0x00109990; cluster C00159
// Closes the files of the sixteen name records (0x84 bytes each) that hold a handle at +0x80: the name is emptied, the
// handle cleared, then C04423 gets the old handle. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
void Common_CloseMsNameRecords_C00159()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    uint32_t record = kData_Obj_MsNameTable_t242;
    for (int32_t left = 0xf; left >= 0; --left, record += 0x84u)
    {
        const uint32_t handle = load<uint32_t>(record + 0x80u);
        if (handle == 0u)
            continue;
        store<uint8_t>(record, 0u);
        store<uint32_t>(record + 0x80u, 0u);
        (void)AxlMsFileClose(static_cast<uint64_t>(sx242s(handle)));
    }
}

// orig zettai 0x00106278, mugen-1 0x001062d8, mugen-2 0x00106300, eigou-1 0x001062d8, eigou-2 0x001062d8; cluster C00105
// Applies `value` to the tree of the node of `handle` (C06106, the value passed by address); nothing when the handle does
// not resolve. Frame 0x30: the handle +0 and +4, the value +8, s0 +0x10, s1 +0x18, ra +0x20.
void Common_ApplyValueToHandleTree_C00105(uint64_t table, int32_t value, uint32_t handle)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    store<uint32_t>(frame.addr(), handle);
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(frame.addr() + 4u, handle);
    const uint32_t node = handleNode242(static_cast<uint32_t>(table), handle);
    if (node == 0u)
        return;
    store<uint32_t>(frame.addr() + 8u, static_cast<uint32_t>(value));
    Common_ApplyFlagToTree_C06106(table, gptr<const int32_t>(frame.addr() + 8u), gptr<void>(node));
}

// orig zettai 0x001061f8, mugen-1 0x00106258, mugen-2 0x00106280, eigou-1 0x00106258, eigou-2 0x00106258; cluster C00103
// Runs C00090 on every member of the list at word +0x10 of the node of `handle` (next at +0). Frame 0x20: the handle +0
// and +4, s0 +0x10, ra +0x18.
void Common_QueueTreesOfHandleList_C00103(gptr<void> table, uint32_t handle)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    store<uint32_t>(frame.addr(), handle);
    store<uint32_t>(frame.addr() + 4u, handle);
    const uint32_t node = handleNode242(table.addr, handle);
    if (node == 0u)
        return;
    uint32_t member = load<uint32_t>(node + 0x10u);
    if (member == 0u)
        return;
    do
    {
        Common_QueueTreeOfWord30_C00090(gptr<void>(member));
        member = load<uint32_t>(member);
    } while (member != 0u);
}

// orig zettai 0x0012cdf8, mugen-1 0x0012d670, mugen-2 0x0012d4b8, eigou-1 0x0012d7d0, eigou-2 0x0012d670; cluster C00781
// AxlFrameGetWorld (name hint): frame + 0x70; a zero frame (whole register) fails the assertion "pFrame != NULL" of
// axl_clump.h line 0x225 and the code goes on. Frame 0x10: s0 +0, ra +8.
gptr<void> Axl_FrameGetWorld_C00781(uint64_t frame)
{
    ::ga2::GuestFrame guest(0x10u);
    w114::save(guest, 0x0u, w114::kS0);
    w114::save(guest, 0x8u, w114::kRa);
    if (frame == 0u)
        trap::assertionFailed({kData_Str_AssertFormat_t242, kData_Str_AssertFile_t242, 0x225u,
                               kData_Str_FrameWorldFunc_t242, kData_Str_FrameExpr_t242},
                              kAddr_Axl_FrameGetWorld_C00781 + 0x3cu);
    return gptr<void>(static_cast<uint32_t>(frame) + 0x70u);
}

// orig zettai 0x00117f10, mugen-1 0x00118028, mugen-2 0x00117f90, eigou-1 0x00118028, eigou-2 0x00118028; cluster C00427
// Removes `object` from the list at self + 0x28 and deletes it.
void Common_RemoveAndDeleteListed_C00427(gptr<void> self, uint64_t object) { removeAndDelete242(self, object); }

// orig zettai 0x00117f60, mugen-1 0x00118078, mugen-2 0x00117fe0, eigou-1 0x00118078, eigou-2 0x00118078; cluster C00428
// The same code as C00427 at its own entry.
void Common_RemoveAndDeleteListed_C00428(gptr<void> self, uint64_t object) { removeAndDelete242(self, object); }

// orig zettai 0x00220ba8, mugen-1 0x0023a5d0, mugen-2 0x00222658, eigou-1 0x002472d0, eigou-2 0x0023b640; cluster C04513
// (asn/asn_vm.c) A word fetched through the virtual function at self + 0x88: 0 and *out written, or 3.
int32_t Common_FetchThroughSlot88_C04513(gptr<void> self, uint64_t argument, gptr<uint32_t> out)
{
    return fetch242(self, 0x88u, argument, out);
}

// orig zettai 0x00220d38, mugen-1 0x0023a760, mugen-2 0x002227e8, eigou-1 0x00247460, eigou-2 0x0023b7d0; cluster C04516
// (asn/asn_vm.c) As C04513 with the function at self + 0x90.
int32_t Common_FetchThroughSlot90_C04516(gptr<void> self, uint64_t argument, gptr<uint32_t> out)
{
    return fetch242(self, 0x90u, argument, out);
}

// orig zettai 0x00112208, mugen-1 0x00112270, mugen-2 0x00112288, eigou-1 0x00112270, eigou-2 0x00112270; cluster C00284
// Releases the two font textures and clears their words; nothing when the first word is zero. Frame 0x20: s0 +0, s1 +8,
// ra +0x10. The getter behind it in the cluster's range is not referenced.
void Common_ReleaseFontTextures_C00284()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t first = load<uint32_t>(kData_Word_FontTextureA_t242);
    if (first == 0u)
        return;
    (void)Axl_ReleaseTexture_C04692(gptr<void>(first));
    store<uint32_t>(kData_Word_FontTextureA_t242, 0u);
    (void)Axl_ReleaseTexture_C04692(gptr<void>(load<uint32_t>(kData_Word_FontTextureB_t242)));
    store<uint32_t>(kData_Word_FontTextureB_t242, 0u);
}
GA2_END_DISC_NS

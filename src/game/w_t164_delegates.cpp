// t164, game: three more CDelegateTask<..>::vfn_2 member-delegate trampolines (the body of C06281, w_t130_delegates.cpp) and the
// list-count forwarder C06435.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // Index +0x4e, `this` adjustment +0x4c, object +0x48; index < 0: the function word +0x50; index >= 0: the halfword +0x50 is
    // the offset of the object's vtable pointer and entry index - 1 (8 bytes) holds a further adjustment (low halfword) and the
    // function (high word). ra at +0 of a 0x10 byte frame around the jalr; v0 is the target's.
    uint64_t callMemberDelegate164(gptr<void> self)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
        const int32_t index = field<int16_t>(self, 0x4eu);
        const uint32_t object = field<uint32_t>(self, 0x48u);
        const int32_t adjust = field<int16_t>(self, 0x4cu);
        uint32_t target;
        int32_t offset = adjust;
        if (index < 0)
        {
            target = field<uint32_t>(self, 0x50u);
        }
        else
        {
            const uint32_t vtable = at<uint32_t>(object + static_cast<uint32_t>(static_cast<int32_t>(field<int16_t>(self, 0x50u))));
            const uint64_t entry = at<uint64_t>(vtable + (static_cast<uint32_t>(index) << 3) - 8u);
            target = static_cast<uint32_t>(entry >> 32);
            offset = static_cast<int32_t>(static_cast<int16_t>(entry & 0xffffu)) + adjust;
        }
        return ::ga2::call<uint64_t(int32_t)>(target, static_cast<int32_t>(object + static_cast<uint32_t>(offset)));
    }
}

// orig zettai 0x00285de8, mugen-1 0x002a1c48, mugen-2 0x002878a8, eigou-1 0x002ae9c8, eigou-2 0x002a2cc8; cluster C06252
// descriptive name (vtable slot 2 hint CDelegateTask<CScene_Config>::vfn_2): runs the delegate stored in the task object.
uint64_t Game_CallMemberDelegate_C06252(gptr<void> self)
{
    return callMemberDelegate164(self);
}

// orig zettai 0x002863f0, mugen-1 0x002a2250, mugen-2 0x00287eb0, eigou-1 0x002af1a0, eigou-2 0x002a32d0; cluster C06276
// descriptive name (vtable slot 2 hint CDelegateTask<CScene_Omake>::vfn_2): the same body.
uint64_t Game_CallMemberDelegate_C06276(gptr<void> self)
{
    return callMemberDelegate164(self);
}

// orig zettai 0x00295898, mugen-1 0x002b1d50, mugen-2 0x002973a8, eigou-1 0x002bfd98, eigou-2 0x002b2dd0; cluster C06611
// descriptive name (vtable slot 2 hint CDelegateTask<AdvMode::CRamblingMode>::vfn_2): the same body.
uint64_t Game_CallMemberDelegate_C06611(gptr<void> self)
{
    return callMemberDelegate164(self);
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x002aa390, eigou-1 0x002b8350, eigou-2 0x002ab410; cluster C06435
// descriptive name: the entry count (Game_GetListEntryCount, tail jump) of the list member at +0x890 (+0x998 on eigou-1).
int32_t Game_CountMemberList_C06435(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kList = 0x998u;
#else
    constexpr uint32_t kList = 0x890u;
#endif
    return Game_GetListEntryCount(gptr<void>(self.addr + kList));
}
#endif
GA2_END_DISC_NS

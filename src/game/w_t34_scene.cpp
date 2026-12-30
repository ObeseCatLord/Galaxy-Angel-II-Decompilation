// Wave t34: scene / model list walks of the game. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/data_addr_wave_t34.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::gptr;
using vu0::Vec;
using vu0::XYZW;

namespace
{
    using ::ga2::field;

    // vf4 = vf0 - vf0, w += vf0.w, then three vmr32 rotations: vf4..vf7 = (0,0,0,1) (0,0,1,0) (0,1,0,0) (1,0,0,0).
    // The sign-extended 64-bit register image of a word loaded with lw (the id the slot classifiers compare at full width).
    inline uint64_t sxId(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    inline void identityRegs(Vec &vf4, Vec &vf5, Vec &vf6, Vec &vf7)
    {
        const Vec vf0 = vu0::reg(0);
        vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
        vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
        vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
        vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
        vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
    }
}

// orig zettai 0x19f468, mugen-1 0x1ad1b8, mugen-2 0x1a0f08, eigou-1 0x1b2c38, eigou-2 0x1add40; cluster C02537
// Walks the singly linked list whose head is at +0x10 and calls Game_InitFields6C7C (+0x188 == 0) or Game_InitSceneState5 on every
// node whose Game_GetWord90 equals the full 64-bit key. The next node is read after the callee returned.
void Game_InitListNodesWithWord90_C02537(gptr<void> self, uint64_t key)
{
    uint32_t node = field<uint32_t>(self, 0x10);
    // C01679 can return directly after the walk. Keep the last lw or
    // initializer result visible to its indirect caller in guest v0.
    const uint32_t selector = field<uint32_t>(self, 0x188);
    uint64_t result = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(selector)));
    if (selector == 0u)
    {
        while (node != 0u)
        {
            const uint64_t word = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(Game_GetWord90(gptr<void>(node)))));
            result = word;
            if (word == key)
            {
                Game_InitFields6C7C(gptr<void>(node));
                result = 6u;
            }
            node = field<uint32_t>(gptr<void>(node), 0);
        }
    }
    else
    {
        while (node != 0u)
        {
            const uint64_t word = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(Game_GetWord90(gptr<void>(node)))));
            result = word;
            if (word == key)
            {
                Game_InitSceneState5(gptr<void>(node));
                result = 5u;
            }
            node = field<uint32_t>(gptr<void>(node), 0);
        }
    }
    if (::ga2::g_env.ctx)
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], result);
}

// orig mugen-1 0x19a738, eigou-1 0x19fe98, eigou-2 0x19b2c0; cluster C02330
// Resets a model list object: the float at +0xC0 (+0xD8 on Eigou-1) = 2.0 and the words +0x68 = 1, +0x64 = -1, +0x5C = +0x60 = 1;
// then for every element pointer in [+8, +0xC) (the end is re-read after each element): the element's fields are cleared
// (+0x94, +0xC0, +0x9C, +0xBC, +0xE4 = 0, +0x8C = +0x90, +0xAC = +0x98 = 1), its matrix at +0x40 is the identity (rows built
// in vf4..vf7), and when Game_GetCountOfList40 of element + 4 is positive CLODModel_vfn_5(element + 4, 0) is called.
void Game_ResetLodModelList_C02330(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kScaleOffset = 0xD8;
#else
    constexpr uint32_t kScaleOffset = 0xC0;
#endif
    field<uint32_t>(self, kScaleOffset) = 0x40000000u;
    uint32_t cursor = field<uint32_t>(self, 8);
    const uint32_t end = field<uint32_t>(self, 0xC);
    field<uint32_t>(self, 0x68) = 1u;
    field<uint32_t>(self, 0x64) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x5C) = 1u;
    field<uint32_t>(self, 0x60) = 1u;
    if (cursor == end)
        return;
    do
    {
        uint32_t element = field<uint32_t>(gptr<void>(cursor), 0);
        const uint32_t word = field<uint32_t>(gptr<void>(element), 0x90);
        const uint32_t matrix = element + 0x40u;
        field<uint32_t>(gptr<void>(element), 0x94) = 0u;
        field<uint32_t>(gptr<void>(element), 0x8C) = word;
        field<uint32_t>(gptr<void>(element), 0xC0) = 0u;
        field<uint32_t>(gptr<void>(element), 0x9C) = 0u;
        field<uint32_t>(gptr<void>(element), 0xAC) = 1u;
        field<uint32_t>(gptr<void>(element), 0xBC) = 0u;
        field<uint32_t>(gptr<void>(element), 0x98) = 1u;
        field<uint32_t>(gptr<void>(element), 0xE4) = 0u;
        Vec vf4, vf5, vf6, vf7;
        identityRegs(vf4, vf5, vf6, vf7);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::sqc2(matrix + 0x30u, vf4);
        vu0::sqc2(matrix + 0x20u, vf5);
        vu0::sqc2(matrix + 0x10u, vf6);
        vu0::sqc2(matrix, vf7);
        element += 4u;
        cursor += 4u;
        const int32_t count = Game_GetCountOfList40(gptr<void>(element));
        if (count > 0)
            CLODModel_vfn_5(gptr<void>(element), 0);
    } while (cursor != field<uint32_t>(self, 0xC));
}

namespace
{
    // The body shared by C03218 and C03219: the entry array is [list + 4, list + 8) of the object at self + listOffset.
    gptr<void> findFixString30ByKey(gptr<void> self, uint32_t listOffset, uint32_t key, uint64_t fallback)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kKeyMask = 0x3FFFu;
#else
        constexpr uint32_t kKeyMask = 0xFFFFu;
#endif
        const uint32_t beginOffset = listOffset + 4u;
        const uint32_t endOffset = listOffset + 8u;
        ::ga2::GuestFrame frame(0x70);
        const gptr<void> keyString = frame.ptr<void>(4);
        Common_FixString30_Init(keyString);
        const uint32_t begin = field<uint32_t>(self, beginOffset);
        const uint32_t end = field<uint32_t>(self, endOffset);
        field<uint32_t>(frame.ptr<void>(0), 0) = key & kKeyMask;
        field<uint32_t>(frame.ptr<void>(0), 0x30) = begin;
        field<uint8_t>(frame.ptr<void>(0), 0x34) = 0;
        uint32_t entry = Common_LowerBound44(gptr<void>(begin), gptr<void>(end), frame.ptr<int32_t>(0)).addr;
        gptr<void> result(0u);
        bool found = false;
        if (entry != field<uint32_t>(self, endOffset))
        {
            const uint32_t word = field<uint32_t>(gptr<void>(entry), 0);
            entry += 4u;
            found = word == field<uint32_t>(frame.ptr<void>(0), 0);
        }
        if (found)
        {
            result = gptr<void>(entry);
        }
        else if (fallback != 0u)
        {
            const uint32_t first = field<uint32_t>(self, beginOffset);
            const int32_t span = static_cast<int32_t>(field<uint32_t>(self, endOffset) - first) >> 2;
            if (static_cast<uint32_t>(span) * 0xBA2E8BA3u != 0u)
                result = gptr<void>(first + 4u);
        }
        C06529(keyString, 2u);
        return result;
    }
}

// orig zettai 0x1cb2f8, mugen-1 0x1e2e00, mugen-2 0x1ccd98, eigou-1 0x1ecd40, eigou-2 0x1e39e0; cluster C03218
// Looks up the key (a1 masked to 14 bits on Zettai and Mugen-2, 16 bits on the other discs) in the sorted array of 0x2c byte
// entries [+0x144, +0x148) with Common_LowerBound44 and returns the entry's string object (entry + 4): the entry found, else
// when fallback (a2, full 64 bits) is non-zero and the array is not empty the first entry's, else 0. A temporary CFixString<30>
// (Common_FixString30_Init / C06529 with flags 2) lives in the search key on the stack.
gptr<void> Game_FindFixString30ByKey_C03218(gptr<void> self, uint32_t key, uint64_t fallback)
{
    return findFixString30ByKey(self, 0x140u, key, fallback);
}

// orig zettai 0x1cb3e8, mugen-1 0x1e2ef0, mugen-2 0x1cce88, eigou-1 0x1ece30, eigou-2 0x1e3ad0; cluster C03219
// The same lookup in the entry array [+0x154, +0x158) of the second list (object + 0x150).
gptr<void> Game_FindFixString30ByKey_C03219(gptr<void> self, uint32_t key, uint64_t fallback)
{
    return findFixString30ByKey(self, 0x150u, key, fallback);
}

// orig mugen-1 0x1bde80, eigou-1 0x1c39a8, eigou-2 0x1bea18; cluster C02785
// Reads the byte at +2 of the indexed entry of the argument (Common_GetIndexedByte2, Common_GetIndexedByte2B on Eigou-1; index 0) and
// resets the game object's state for it: values below 0x27 clear the word (Game_SetWordIndexed71C) and the scaled word (object
// word +0x540, +0x5E0 on Eigou-1) of that index; 0x27 .. 0x2a pass the selector the word table gives for the value (Game_
// SetPostEffectMapAttribute_C01749) with 0; 0x2b clears C01745 slots 6 and 7, 0x2c slots 4 and 5. Finally the device flag word 0
// is set to 1 (Common_SetDeviceFlagWord). Returns 0.
uint32_t Game_ResetIndexedGameState_C02785(gptr<void> self)
{
    // the word table (PTR_caseD_5_00300d44 on Mugen-1) per disc: not a recorded data object; zettai and mugen-2 have no such function
    constexpr uint32_t table[]{0u, 0x300D44u, 0u, 0x30F2E4u, 0x302174u};
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kScaledObject = 0x5E0;
    const int32_t value = Common_GetIndexedByte2B(self, 0u);
#else
    constexpr uint32_t kScaledObject = 0x540;
    const int32_t value = Common_GetIndexedByte2(self, 0u);
#endif
    const uint32_t gamePtr = kData_GameObjPtr_2cca6c_t30;
    if (value < 0x27)
    {
        Game_SetWordIndexed71C(gptr<void>(::ga2::at<uint32_t>(gamePtr)), value, 0u);
        Game_SetScaledWordAt3D0_C01503(gptr<void>(field<uint32_t>(gptr<void>(::ga2::at<uint32_t>(gamePtr)), kScaledObject)), value, 0u);
    }
    else if (value < 0x2B)
    {
        const int32_t selector = ::ga2::at<int32_t>(table[GA2_DISC] + static_cast<uint32_t>(value) * 4u);
        Game_SetPostEffectMapAttribute_C01749(gptr<void>(::ga2::at<uint32_t>(gamePtr)), selector, 0);
    }
    else if (value == 0x2B)
    {
        ShortC3_C01745(gptr<void>(::ga2::at<uint32_t>(gamePtr)), 6, 0);
        ShortC3_C01745(gptr<void>(::ga2::at<uint32_t>(gamePtr)), 7, 0);
    }
    else if (value == 0x2C)
    {
        ShortC3_C01745(gptr<void>(::ga2::at<uint32_t>(gamePtr)), 4, 0);
        ShortC3_C01745(gptr<void>(::ga2::at<uint32_t>(gamePtr)), 5, 0);
    }
    Common_SetDeviceFlagWord(0, 1u);
    return 0u;
}

// orig zettai 0x1df030, mugen-1 0x1f74f8, mugen-2 0x1e0ad8, eigou-1 0x201948, eigou-2 0x1f80d8; cluster C03593
// Shows one of the three Cg objects at +0x58 (manager +0x54) and hides the others. The index chosen is 2 when word +0x48 has bit 1
// and bit 8 (Game_GetBit8OfWord48) or the slot classifier (ShortD3_C06697, Common_ClassifySlot on Mugen-1 and the Eigou discs, on the
// global word kData_Word_C03593 and the id word +0x84 / +0x88 / +0xB0) is not run, and otherwise 1 when the mode word (+0x88; +0x8C,
// +0xB4 on Eigou-1) is in a small range above 0xB (0xB .. 0xE; 0xD .. 0x12 on Eigou-1), else 0. The object is shown (Cg_Start
// 0.0 mode 1, unless already visible) only when word +0x4C is 3, bit 3 and (Game_GetBit6OfWord48) are clear and the classifier did
// not return 1 or 2; in every other case all three are hidden (Cg_SetVisible 0).
void Game_UpdateCgSlotVisibility_C03593(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kModeOffset = 0x8C, kIdOffset = 0x88;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModeOffset = 0xB4, kIdOffset = 0xB0;
#else
    constexpr uint32_t kModeOffset = 0x88, kIdOffset = 0x84;
#endif
    bool classified = false;
    uint32_t selected;
    bool inRange = false;
    if (Game_GetBit0OfWord48B(self) == 0u && ((static_cast<int32_t>(field<uint32_t>(self, 0x48)) >> 1) & 1) != 0)
    {
        if (Game_GetBit8OfWord48(self) == 0u)
        {
            const uint32_t id = field<uint32_t>(self, kIdOffset);
            if (id != 0u)
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                const int32_t kind = ShortD3_C06697(gptr<const void>(::ga2::at<uint32_t>(kData_Word_C03593)), sxId(id));
#else
                const int32_t kind = Common_ClassifySlot(gptr<void>(::ga2::at<uint32_t>(kData_Word_C03593)), static_cast<int64_t>(sxId(id)));
#endif
                classified = (static_cast<uint32_t>(kind) - 1u) < 2u;
            }
        }
        else
        {
            classified = true;
        }
        selected = 2u;
    }
    else
    {
        const uint32_t mode = field<uint32_t>(self, kModeOffset);
#if GA2_DISC_IS(EIGOU_1)
        inRange = (mode - 0xDu) < 6u;
#else
        inRange = (mode - 0xBu) < 4u;
#endif
        selected = inRange ? 1u : 0u;
    }
    const gptr<void> manager(field<uint32_t>(self, 0x54));
    if (field<uint32_t>(self, 0x4C) != 3u || (field<uint32_t>(self, 0x48) & 8u) != 0u || Game_GetBit6OfWord48(self) != 0u || classified)
    {
        for (uint32_t i = 0; i < 3u; ++i)
            Cg_SetVisible(manager, gptr<void>(field<uint32_t>(self, 0x58u + 4u * i)), 0);
        return;
    }
    for (uint32_t i = 0; i < 3u; ++i)
    {
        const gptr<void> object(field<uint32_t>(self, 0x58u + 4u * i));
        if (i == selected)
        {
            if (Cg_TestVisible(manager, object) == 0u)
                Cg_Start(0.0f, manager, object, 1);
        }
        else
        {
            Cg_SetVisible(manager, object, 0);
        }
    }
}

// orig zettai 0x169f30, mugen-1 0x174960, mugen-2 0x16b9d0, eigou-1 0x178620, eigou-2 0x175480; cluster C01835
// Constructor of the CSLGCamera object (vtbl_CSLGCamera at +0xC8): Common_InitViewParams(self), clears +0, +4, +8, +0x10 .. +0x18,
// +0x120 .. +0x128, +0x130 .. +0x138, +0x140, sets the identity matrix at +0xD0 (rows built in vf4..vf7), clears two global words and,
// when the use counter is zero, allocates the two shared arrays (C00061: a 0x58 byte block of 5 records of 16 bytes, the first one of
// 0x68 bytes and 6 records on Mugen-1 and the Eigou discs; a count word at +0 and the pointer to the records at +8 stored in the
// two pointer slots; every record's words +4, +8, +0xC cleared). Finally the use counter is incremented.
void Game_InitCamera_C01835(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFirstBytes = 0x58u, kFirstCount = 5u;
#else
    constexpr uint32_t kFirstBytes = 0x68u, kFirstCount = 6u;
#endif
    Common_InitViewParams(self);
    field<uint32_t>(self, 0) = 0u;
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 0xC8) = kData_Vtbl_CSLGCamera_C01835;
    const uint32_t matrix = self.addr + 0xD0u;
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x130) = 0u;
    field<uint32_t>(self, 0x134) = 0u;
    field<uint32_t>(self, 0x138) = 0u;
    field<uint32_t>(self, 0x120) = 0u;
    field<uint32_t>(self, 0x124) = 0u;
    field<uint32_t>(self, 0x128) = 0u;
    Vec vf4, vf5, vf6, vf7;
    identityRegs(vf4, vf5, vf6, vf7);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::sqc2(matrix + 0x30u, vf4);
    vu0::sqc2(matrix + 0x20u, vf5);
    vu0::sqc2(matrix + 0x10u, vf6);
    vu0::sqc2(matrix, vf7);
    field<uint32_t>(self, 0x140) = 0u;
    const uint32_t counter = ::ga2::at<uint32_t>(kData_Counter_C01835);
    ::ga2::at<uint32_t>(kData_WordA_C01835) = 0u;
    ::ga2::at<uint32_t>(kData_WordB_C01835) = 0u;
    if (counter == 0u)
    {
        const gptr<void> first = C00061(kFirstBytes);
        field<uint32_t>(first, 0) = kFirstCount;
        const uint32_t firstRecords = first.addr + 8u;
        uint32_t record = firstRecords;
        for (uint32_t i = 0; i < kFirstCount; ++i, record += 0x10u)
        {
            field<uint32_t>(gptr<void>(record), 4) = 0u;
            field<uint32_t>(gptr<void>(record), 8) = 0u;
            field<uint32_t>(gptr<void>(record), 0xC) = 0u;
        }
        ::ga2::at<uint32_t>(kData_SlotA_C01835) = firstRecords;
        const gptr<void> second = C00061(0x58u);
        field<uint32_t>(second, 0) = 5u;
        const uint32_t secondRecords = second.addr + 8u;
        record = secondRecords;
        for (uint32_t i = 0; i < 5u; ++i, record += 0x10u)
        {
            field<uint32_t>(gptr<void>(record), 4) = 0u;
            field<uint32_t>(gptr<void>(record), 8) = 0u;
            field<uint32_t>(gptr<void>(record), 0xC) = 0u;
        }
        ::ga2::at<uint32_t>(kData_SlotB_C01835) = secondRecords;
    }
    ::ga2::at<uint32_t>(kData_Counter_C01835) = ::ga2::at<uint32_t>(kData_Counter_C01835) + 1u;
}

GA2_END_DISC_NS

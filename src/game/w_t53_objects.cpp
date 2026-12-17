// Object routines of the game proper (wave t53): the destruction of the global pool node vector (C01681), the AdvMode particle
// effect constructor (C03509), the SPECIAL_PARAMS float reader (C02066) and the list span sum (C03998). Names are descriptive
// (no symbols) except where the program's strings or RTTI name something (cited in the comments).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t53.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;

    // lw into a 64-bit register: the sign-extended word
    inline uint64_t sext(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
}

// orig zettai 0x00164f60, mugen-1 0x0016f1f0, mugen-2 0x00166a00, eigou-1 0x00172250, eigou-2 0x0016fd10; cluster C01681
// The global pointer kData_Global_C01681 names a vector object (begin +4, end +8) of pool nodes. Without an object nothing
// happens. Every node of the vector goes back to the node pool (Common_ReleasePoolNode_C00195; the end word is read again after
// each call). Then Libc_memmove(begin, end, 0) runs (a copy of no bytes), the end word becomes end - (end - begin) = begin, the
// buffer at +4 is released through the heap (C00024, source file "common/repalloc.h", line 0x86) when it is not 0, the object is
// deleted (C00060) and the global is cleared. Returns nothing (v0 is the last callee's result).
void Game_DestroyNodeVectorGlobal_C01681()
{
    const uint32_t global = kData_Global_C01681;
    if (at<uint32_t>(global) == 0u)
        return;
    {
        uint32_t cursor = field<uint32_t>(gptr<void>(at<uint32_t>(global)), 4);
        if (cursor != field<uint32_t>(gptr<void>(at<uint32_t>(global)), 8))
        {
            do
            {
                const uint32_t node = field<uint32_t>(gptr<void>(cursor), 0);
                cursor += 4u;
                Common_ReleasePoolNode_C00195(sext(node));
            } while (cursor != field<uint32_t>(gptr<void>(at<uint32_t>(global)), 8));
        }
    }
    const gptr<void> vec(at<uint32_t>(global));
    const uint32_t begin = field<uint32_t>(vec, 4);
    const uint32_t end = field<uint32_t>(vec, 8);
    (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
    const uint32_t size = end - begin;
    const uint32_t newEnd = field<uint32_t>(vec, 8) - size;
    const gptr<void> object(at<uint32_t>(global));
    field<uint32_t>(vec, 8) = newEnd;
    if (object.addr != 0u) // UNVERIFIED: the global was tested above and is read again unchanged, so the false branch is not reachable
    {
        const uint32_t buffer = field<uint32_t>(object, 4);
        if (buffer != 0u)
            (void)C00024(gptr<void>(kData_Heap_C01681), gptr<void>(buffer), kData_Str_File_C01681, 0x86u);
        (void)C00060(object);
    }
    at<uint32_t>(global) = 0u;
}

// orig zettai 0x001da460, mugen-1 0x001f2b00, mugen-2 0x001dbf08, eigou-1 0x001fce38, eigou-2 0x001f36e0; cluster C03509
// Constructor of AdvMode::CParticleEffect (the vtable stored at +0x18 is the RTTI object vtbl_AdvMode__CParticleEffect). The
// position (x, y) goes to +0xc / +0x10, parent to +0, a3 to +0x14, word8 (t0) to +8, 0.0 to +4. A sorted node is allocated from the
// parent's word +0x48 (Common_AllocSortedNode(head, tag, self, 1, a3)) and kept at +0x1c, a record block is built for src from the
// 16 byte vector (x - 320.0, y - 240.0, 0.0, 1.0) on the stack (Game_BuildLinkedRecordBlock_C03522) and kept at +0x20; +0x24 and
// +0x28 are 0.0. The tag p1 (zettai 0x294278, the start of the code-like block C06575 behind the vtable-slot row
// AdvMode::CAdvEffectBase::vfn_5 in db/functions-zettai.tsv; no object of the data tables holds it) is hardcoded per disc from
// the listing's lui/addiu pair. v0 is the last callee's result and is not returned.
void Game_InitParticleEffect_C03509(float x, float y, gptr<void> self, gptr<void> parent, gptr<void> src, uint32_t key, uint32_t word8)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTag = 0x290000u + 0x4278u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTag = 0x2B0000u + 0x728u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTag = 0x290000u + 0x5D88u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTag = 0x2C0000u - 0x1890u;
#else // EIGOU_2
    constexpr uint32_t kTag = 0x2B0000u + 0x17A8u;
#endif
    ::ga2::GuestFrame frame(0x40);
    const float zero = floatFromBits(0u);
    const uint32_t head = field<uint32_t>(parent, 0x48);
    field<uint32_t>(self, 0) = parent.addr;
    field<uint32_t>(self, 0x14) = key;
    field<uint32_t>(self, 8) = word8;
    field<float>(self, 4) = zero;
    field<float>(self, 0xC) = x;
    field<float>(self, 0x10) = y;
    field<uint32_t>(self, 0x18) = kData_Vtbl_C03509;
    const gptr<void> node = Common_AllocSortedNode(gptr<void>(head), kTag, self.addr, 1u, key);
    field<uint32_t>(self, 0x1C) = node.addr;
    const float px = x - floatFromBits(0x43A00000u); // 320.0
    const float py = y - floatFromBits(0x43700000u); // 240.0
    field<float>(frame.ptr<void>(), 8) = zero;
    field<float>(frame.ptr<void>(), 0xC) = floatFromBits(0x3F800000u); // 1.0
    field<float>(frame.ptr<void>(), 0) = px;
    field<float>(frame.ptr<void>(), 4) = py;
    const gptr<void> block = Game_BuildLinkedRecordBlock_C03522(src, frame.ptr<void>());
    field<uint32_t>(self, 0x20) = block.addr;
    field<float>(self, 0x24) = zero;
    field<float>(self, 0x28) = zero;
}

// orig zettai 0x0017a010, mugen-1 0x00184d08, mugen-2 0x0017bab0, eigou-1 0x00188c28, eigou-2 0x00185828; cluster C02066
// Opens the section "SPECIAL_PARAMS" of the idx reader and reads six float keys with the default 0.0 into the globals (each store
// follows its read, before the next call): SPATTACK_START_RANGE_MAX, SPATTACK_START_RANGE_MIN, SPATTACK_MAX_TIME,
// SPATTACK_FIRE_ANGLE, SPATTACK_START_LAG and SPATTACK_FINISH_LAG (the key texts are the program's strings). Closes the section.
void Game_LoadSpecialParamsB_C02066(gptr<CIdxRead> self)
{
    const float zero = floatFromBits(0u);
    CIdxRead_OpenSection(self, gptr<const char>(kData_Str_C02066_SPECIAL_PARAMS));
    at<float>(kData_Param_C02066_SPATTACK_START_RANGE_MAX) =
        CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02066_SPATTACK_START_RANGE_MAX), zero);
    at<float>(kData_Param_C02066_SPATTACK_START_RANGE_MIN) =
        CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02066_SPATTACK_START_RANGE_MIN), zero);
    at<float>(kData_Param_C02066_SPATTACK_MAX_TIME) =
        CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02066_SPATTACK_MAX_TIME), zero);
    at<float>(kData_Param_C02066_SPATTACK_FIRE_ANGLE) =
        CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02066_SPATTACK_FIRE_ANGLE), zero);
    at<float>(kData_Param_C02066_SPATTACK_START_LAG) =
        CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02066_SPATTACK_START_LAG), zero);
    at<float>(kData_Param_C02066_SPATTACK_FINISH_LAG) =
        CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02066_SPATTACK_FINISH_LAG), zero);
    CIdxRead_CloseSection(self);
}

// orig zettai 0x001fac40, mugen-1 0x002141f0, mugen-2 0x001fc6e8, eigou-1 0x00220b68, eigou-2 0x00214f50; cluster C03998
// The list at +4 of self (count = Game_GetWord18; no nodes: 0). An index not below count - 1 (signed 64 bit; the count - 1 is a
// 32-bit sum) gives the word +0x10 of self; a negative index gives 0. Otherwise the nodes from the first (Common_ListNodeAt(list, 0))
// to the node of the index are walked (Common_ListNextOrNull) and a value per node is summed: for the halfword type at +0xa equal to 1
// the signed halfword at +0x5e (+0x6a on mugen-1 and eigou-2, +0x9e on eigou-1), for the types 2 and 3 one, else 0.
int32_t Game_SumListSpanValues_C03998(gptr<void> self, int64_t index)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffValue = 0x9E;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOffValue = 0x6A;
#else
    constexpr uint32_t kOffValue = 0x5E;
#endif
    const gptr<void> list(field<uint32_t>(self, 4));
    const uint32_t count = Game_GetWord18(list);
    if (count == 0u)
        return 0;
    const int64_t limit = static_cast<int32_t>(count - 1u);
    if (!(index < limit))
        return field<int32_t>(self, 0x10);
    if (index < 0)
        return 0;
    int32_t sum = 0;
    gptr<void> node = Common_ListNodeAt(gptr<void>(field<uint32_t>(self, 4)), 0u);
    const gptr<void> last = Common_ListNodeAt(gptr<void>(field<uint32_t>(self, 4)), static_cast<uint32_t>(index));
    for (;;)
    {
        const uint32_t type = field<uint16_t>(node, 0xA);
        int32_t value;
        if (type == 1u)
            value = field<int16_t>(node, kOffValue);
        else if (type == 0u)
            value = 0;
        else if (type < 4u)
            value = 1;
        else
            value = 0;
        sum = static_cast<int32_t>(static_cast<uint32_t>(sum) + static_cast<uint32_t>(value));
        if (node.addr == last.addr)
            break;
        node = Common_ListNextOrNull(gptr<void>(field<uint32_t>(self, 4)), gptr<gptr<void>>(node.addr));
    }
    return sum;
}
GA2_END_DISC_NS

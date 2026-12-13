// Small functions of the common library (N1): constructors, accessors and list helpers of objects whose classes are
// otherwise not decompiled yet. Class names come from the program's run-time type information (db/classes.tsv); a
// constructor is recognised by the virtual table address it stores, members are named by offset.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x00113360, mugen-1 0x00113410, mugen-2 0x001133e0, eigou-1 0x00113410, eigou-2 0x00113410; cluster 307
// The address of element idx of the array (0x50 bytes each) the pointer at +0x24 names.
gptr<void> Common_ElementAddr50(gptr<void> self, int32_t idx)
{
    return gptr<void>(field<uint32_t>(self, 0x24) + static_cast<uint32_t>(idx) * 0x50u);
}

// orig zettai 0x00113388, mugen-1 0x00113438, mugen-2 0x00113408, eigou-1 0x00113438, eigou-2 0x00113438; cluster 309
// Stores a word at +0x1c and returns the old one.
uint32_t Common_ExchangeWord1C(gptr<void> self, uint32_t value)
{
    const uint32_t old = field<uint32_t>(self, 0x1c);
    field<uint32_t>(self, 0x1c) = value;
    return old;
}

// orig zettai 0x0010fc28, mugen-1 0x0010fc90, mugen-2 0x0010fca8, eigou-1 0x0010fc90, eigou-2 0x0010fc90; cluster 250
// CIdxRead::CIdxRead: clears the reader's members and stores its virtual table at +0x10 (the class is in db/classes.tsv;
// the layout of the reader is include/ga2/types/CIdxRead.h).
void CIdxRead_CIdxRead(gptr<void> self)
{
    field<uint32_t>(self, 0xc) = 0;
    field<uint32_t>(self, 0) = 0;
    field<uint32_t>(self, 0x10) = kVtbl_CIdxRead;
    field<uint32_t>(self, 4) = 0;
    field<uint32_t>(self, 8) = 0;
}

// orig zettai 0x0011ac90, mugen-1 0x0011aea8, mugen-2 0x0011ad10, eigou-1 0x0011aea8, eigou-2 0x0011aea8; cluster 500
// Word idx + 1 of the table at +8 of the structure the pointer in *self names.
uint32_t Common_GetTableWord(gptr<uint32_t> self, int32_t idx)
{
    return ::ga2::load<uint32_t>(static_cast<uint32_t>(idx) * 4u + ::ga2::load<uint32_t>(*self + 8u) + 4u);
}

// orig zettai 0x0011ad20, mugen-1 0x0011af38, mugen-2 0x0011ada0, eigou-1 0x0011af38, eigou-2 0x0011af38; cluster 505
// The same lookup as Common_GetTableWord, returning the element as a float (lwc1; a second copy in the program).
float Common_GetTableFloat(gptr<uint32_t> self, int32_t idx)
{
    return ::ga2::load<float>(static_cast<uint32_t>(idx) * 4u + ::ga2::load<uint32_t>(*self + 8u) + 4u);
}

// orig zettai 0x0011ad48, mugen-1 0x0011af60, mugen-2 0x0011adc8, eigou-1 0x0011af60, eigou-2 0x0011af60; cluster 507
// Stores a word at +0x10 of the structure the pointer in *self names.
void Common_SetStreamWord10(gptr<uint32_t> self, uint32_t value)
{
    ::ga2::store<uint32_t>(*self + 0x10u, value);
}

// orig zettai 0x0011ad58, mugen-1 0x0011af70, mugen-2 0x0011add8, eigou-1 0x0011af70, eigou-2 0x0011af70; cluster 508
// In the structure the pointer in *self names: clears +0x10 and sets +8 to the word at +4 plus off (a read position
// moved to an offset from the start).
void Common_SeekStream(gptr<uint32_t> self, int32_t off)
{
    const uint32_t s = *self;
    ::ga2::store<uint32_t>(s + 0x10u, 0u);
    ::ga2::store<uint32_t>(s + 8u, ::ga2::load<uint32_t>(s + 4u) + static_cast<uint32_t>(off));
}

// orig zettai 0x00121430, mugen-1 0x00121648, mugen-2 0x001214b0, eigou-1 0x00121648, eigou-2 0x00121648; cluster 577
// Makes the node a one-element circular list (both links point at itself).
void Common_ListInit(gptr<void> node)
{
    field<uint32_t>(node, 0) = node.addr;
    field<uint32_t>(node, 4) = node.addr;
}

// orig zettai 0x00128d30, mugen-1 0x001295a8, mugen-2 0x001293f0, eigou-1 0x00129708, eigou-2 0x001295a8; cluster 716
// Initialises an object: +0x10 and +0 and +4 to 0, +8 to 0x80000000 and +0xc to 0.5f.
void Common_InitFade(gptr<void> self)
{
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 8) = 0x80000000u;
    field<uint32_t>(self, 0xc) = 0x3f000000u;
    field<uint32_t>(self, 0) = 0;
    field<uint32_t>(self, 4) = 0;
}

// orig zettai 0x00128e60, mugen-1 0x001296d8, mugen-2 0x00129520, eigou-1 0x00129838, eigou-2 0x001296d8; cluster 719
// 1 when the word at +4 is not zero.
uint32_t Common_HasWord4(gptr<void> self)
{
    return field<uint32_t>(self, 4) != 0u ? 1u : 0u;
}

// orig zettai 0x0010b0c8, mugen-1 0x0010b128, mugen-2 0x0010b148, eigou-1 0x0010b128, eigou-2 0x0010b128; cluster 189
// 1 when the byte is the first byte of a two-byte Shift-JIS character (0x81..0x9f or 0xe0..0xfc).
uint32_t Sjis_IsLeadByte(uint32_t c)
{
    const uint32_t b = c & 0xffu;
    return (b - 0x81u < 0x1fu || b - 0xe0u < 0x1du) ? 1u : 0u;
}

// orig zettai 0x00106660, mugen-1 0x001066c0, mugen-2 0x001066e8, eigou-1 0x001066c0, eigou-2 0x001066c0; cluster 112
// For entry idx (0xc bytes each, from +0x30): its link pointer less 0x1c (the object the link is the member of), or 0
// when the link is null.
gptr<void> Common_ObjectOfLink(gptr<void> self, int32_t idx)
{
    const uint32_t link = field<uint32_t>(self, static_cast<uint32_t>(idx) * 0xcu + 0x30u);
    return gptr<void>(link == 0u ? 0u : link - 0x1cu);
}

// orig zettai 0x00117388, mugen-1 0x00117460, mugen-2 0x00117408, eigou-1 0x00117460, eigou-2 0x00117460; cluster 405
// Follows the current entry (the array at +0x44, index at +0x50) to its table index, looks that up in the table at
// +0x24 and returns the word at +4 of the record it names; 0 when the record is null.
uint32_t Common_CurrentRecordWord4(gptr<void> self)
{
    const uint32_t selectedIndex = field<uint32_t>(self, 0x50);
    const uint32_t entries = field<uint32_t>(self, 0x44);
    const uint32_t records = field<uint32_t>(self, 0x24);
    const uint32_t selected = entries + selectedIndex * 4u;
    const uint32_t entry = ::ga2::load<uint32_t>(selected);
    const uint32_t record = ::ga2::load<uint32_t>(records + ::ga2::load<uint32_t>(entry) * 4u);
    const uint32_t result = record != 0u ? ::ga2::load<uint32_t>(record + 4u) : 0u;
    auto *const ctx = ::ga2::g_env.ctx;
    // Guest callers of the leaf retain the table traversal registers after it returns.
    if (ctx && ctx->pc == kAddr_Common_CurrentRecordWord4)
    {
        const auto putWord = [ctx](unsigned reg, uint32_t value)
        {
            ::ga2::abi::setScalarReg(ctx->r[reg], static_cast<int64_t>(static_cast<int32_t>(value)));
        };
        putWord(2, result);
        putWord(3, selected);
        putWord(4, entry);
        putWord(5, record);
        putWord(6, result);
        ctx->branch_pc = kAddr_Common_CurrentRecordWord4 + 0x34u;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->in_delay_slot = false;
    }
    return result;
}

// orig zettai 0x0012f430, mugen-1 0x0012fca8, mugen-2 0x0012faf0, eigou-1 0x0012fe08, eigou-2 0x0012fca8; cluster 828
// For the object the pointer in *self names: 0 when there is none or its kind (+8) is 0; for kind 5 whether bit 8 of its
// first word is set; for any other kind 1.
uint32_t Common_IsReady(gptr<uint32_t> self)
{
    const uint32_t o = *self;
    if (o == 0u)
        return 0u;
    const int32_t k = ::ga2::load<int32_t>(o + 8u);
    if (k == 0)
        return 0u;
    if (::ga2::load<int32_t>(o + 8u) != 5)
        return 1u;
    return (::ga2::load<uint32_t>(o) & 0x100u) != 0u ? 1u : 0u;
}

// orig zettai 0x001324c0, mugen-1 0x00132e40, mugen-2 0x00132b80, eigou-1 0x00132fa0, eigou-2 0x00132e40; cluster 904
// CSpaceSoundSourceControlImp::CSpaceSoundSourceControlImp(self, a, b, c): stores the virtual table and the members
// (a at +0x10, b != 0 as 0 or 1 at +0x14, the float c at +0x18, 1.0f at +0x1c, 0 at +0x20).
void CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(gptr<void> self, uint32_t a, int32_t b, float c)
{
    field<uint32_t>(self, 0) = kVtbl_CSpaceSoundSourceControlImp;
    field<uint32_t>(self, 0x10) = a;
    field<uint32_t>(self, 0x14) = b != 0 ? 1u : 0u;
    field<float>(self, 0x18) = c;
    field<uint32_t>(self, 0x1c) = 0x3f800000u;
    field<uint32_t>(self, 0x20) = 0;
}
GA2_END_DISC_NS

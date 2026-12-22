// Wave t166, game: small routines of the game layer (frame lookup, variant section open, resource node query, record
// map insert).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::types::CIdxRead;

namespace
{
    uint64_t sign166(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0017bcf8, eigou-1 0x0017fb58, eigou-2 0x0017c818; cluster C01933
// descriptive name: AxlClumpGetFrameByUserId (tail call) of the clump Common_CurrentRecordWord4 gives for the object at
// +0x68c (+0x76c on eigou-1). The id stays a whole register.
gptr<void> Game_GetClumpFrameByUserId_C01933(gptr<void> self, uint64_t id)
{
    uint32_t clump = 0u;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t record = ::ga2::load<uint32_t>(self.addr + 0x76cu);
#else
        const uint32_t record = ::ga2::load<uint32_t>(self.addr + 0x68cu);
#endif
        clump = Common_CurrentRecordWord4(gptr<void>(record));
    }
    return AxlClumpGetFrameByUserId(sign166(clump), id);
}

// orig mugen-1 0x00162ff8, eigou-1 0x00165040, eigou-2 0x00163a70; cluster C01625
// descriptive name: formats "%02d%02d00" and "%02d%02d00s" from a1, a2; when flag is nonzero opens the "s" section first;
// falls back to the plain one when that gives 0. Returns OpenSection's value.
int32_t Game_OpenVariantSection_C01625(gptr<CIdxRead> idx, uint64_t a1, uint64_t a2, int32_t flag)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x48, w114::kS3);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint32_t>(sp, static_cast<uint32_t>(flag));
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x58, w114::kRa);
    (void)Libc_sprintf_C05663(gptr<char>(sp + 0x10u), gptr<const char>(kData_Str_VariantSection_C01625_t166), a1, a2, 0u,
                              0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    (void)Libc_sprintf_C05663(gptr<char>(sp + 0x20u), gptr<const char>(kData_Str_VariantSectionS_C01625_t166), a1, a2, 0u,
                              0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    int32_t result = 0;
    if (::ga2::load<uint32_t>(sp) != 0u)
        result = CIdxRead_OpenSection(idx, gptr<const char>(sp + 0x20u));
    if (result != 0)
        return result;
    return CIdxRead_OpenSection(idx, gptr<const char>(sp + 0x10u));
}
#endif

// orig zettai 0x00207558, mugen-1 0x00220d50, mugen-2 0x00209008, eigou-1 0x0022da50, eigou-2 0x00221dc0; cluster C04209
// descriptive name: 0 when bit 0 of +0x48 is clear; 1 when +0x60 is 0. Else by the kind word of the descriptor at +0x58:
// 1 or 3 (also 9 on eigou-1) name the resource DB entry "%s%s" of (DB name, element of index +8), 8 copies the text at +8;
// any other kind gives 1. The named node is looked up in the object Game_GetIndexedWord_C03252(table, 1) and the result is
// whether its state is 1.
int32_t Game_IsAdvNodeStateOne_C04209(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x90, w114::kS2);
    w114::save(frame, 0x80, w114::kS0);
    w114::save(frame, 0x88, w114::kS1);
    w114::save(frame, 0x98, w114::kRa);
    const uint32_t sp = frame.addr();
    if ((::ga2::load<uint32_t>(self.addr + 0x48u) & 1u) == 0u)
        return 0;
    if (::ga2::load<uint32_t>(self.addr + 0x60u) == 0u)
        return 1;
    const uint32_t descriptor = ::ga2::load<uint32_t>(self.addr + 0x58u);
    const uint32_t kind = ::ga2::load<uint32_t>(descriptor);
#if GA2_DISC_IS(EIGOU_1)
    const bool formatted = kind == 1u || kind == 3u || kind == 9u;
#else
    const bool formatted = kind == 1u || kind == 3u;
#endif
    if (formatted)
    {
        uint32_t database = ::ga2::load<uint32_t>(kData_Ptr_ResourceDb_C04209_t166);
        if (database == 0u)
        {
            const uint32_t created = C00059(0x154u).addr;
            Game_InitAdvModeResourceDB_C03221(gptr<void>(created));
            ::ga2::store<uint32_t>(kData_Ptr_ResourceDb_C04209_t166, created);
            database = created;
        }
        const gptr<void> records = Game_AddressOf14(gptr<void>(database));
        const uint64_t name = Game_ReturnArg0(sign166(records.addr));
        const uint32_t index = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(self.addr + 0x58u) + 8u);
        const gptr<void> element = Game_ElementAddr28(records, static_cast<int32_t>(index));
        (void)Libc_sprintf_C05663(gptr<char>(sp), gptr<const char>(kData_Str_PairFmt_C04209_t166), name,
                                  sign166(element.addr), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    else if (kind == 8u)
        (void)Libc_strcpy(gptr<char>(sp), gptr<const char>(descriptor + 8u));
    else
        return 1;
    const uint32_t table = ::ga2::load<uint32_t>(kData_Ptr_NodeTable_C04209_t166);
    const uint32_t object = Game_GetIndexedWord_C03252(gptr<void>(table), 1);
    const uint32_t state = Common_GetNamedNodeState90_C00740(gptr<void>(object), gptr<const char>(sp));
    return state == 1u ? 1 : 0;
}

// orig zettai 0x001f0a60, mugen-1 0x00209e88, mugen-2 0x001f2518, eigou-1 0x002164b0, eigou-2 0x0020abe8; cluster C03883
// descriptive name: inserts (key | variant << 16, the 0x104 bytes at record) into the record map with
// Game_RecordMapInsertUnique_C06600; the pair is built at sp + 0x20, the insert result goes to sp + 0x10.
void Game_InsertKeyedRecord_C03883(gptr<void> tree, uint32_t key, uint32_t variant, gptr<const void> record)
{
    ::ga2::GuestFrame frame(0x250u);
    w114::save(frame, 0x240, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t combined = key | (variant << 16);
    ::ga2::store<uint32_t>(sp, combined);
    ::ga2::store<uint32_t>(sp + 0x130u, combined);
    for (uint32_t i = 0u; i < 0x104u; ++i)
        ::ga2::store<uint8_t>(sp + 0x134u + i, ::ga2::load<uint8_t>(record.addr + i));
    ::ga2::store<uint32_t>(sp + 0x20u, ::ga2::load<uint32_t>(sp + 0x130u));
    for (uint32_t i = 0u; i < 0x104u; ++i)
        ::ga2::store<uint8_t>(sp + 0x24u + i, ::ga2::load<uint8_t>(sp + 0x134u + i));
    (void)Game_RecordMapInsertUnique_C06600(sp + 0x10u, tree, gptr<const void>(sp + 0x20u));
}
GA2_END_DISC_NS

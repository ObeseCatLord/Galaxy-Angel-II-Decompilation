// Wave t161, axl: the clump copy callbacks of the multi-texture plugin (C04970, plg_multitex/plg_multitex_clump.c) and of the
// skin plugin (C04991, plg_skin/plg_skin_clump.c); file strings. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx161c(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    void print161c(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, a3, a4, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }

    // `break` at `address`; the code goes on behind it
    void break161c(uint32_t address)
    {
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
            ctx->pc = address;
            ctx->in_delay_slot = false;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->pc = savedPc;
        }
    }

    // The inline inverse of a rigid matrix: lq the three rotation rows and lqc2 the translation from `source`, transpose the
    // rows (pextlw / pextuw / pcpyld / pcpyud with a fourth row (0, 0, 0, t.w)), translation = -(Rt * t), and store to `dest`.
    void invertRigid161(uint32_t dest, uint32_t source)
    {
        namespace vu = ::ga2::vu0;
        const __m128i row0 = ::ga2::load128(source);
        const __m128i row1 = ::ga2::load128(source + 0x10u);
        const __m128i row2 = ::ga2::load128(source + 0x20u);
        vu::Vec moved = vu::lqc2(source + 0x30u);
        const vu::Vec translation = vu::move<vu::XYZW>(vu::reg(5), moved);
        vu::set(5, translation);
        moved = vu::sub<vu::XYZ>(moved, moved, moved);
        const vu::Vec kept = vu::move<vu::XYZW>(vu::reg(9), moved);
        vu::set(9, kept);
        const __m128i row3 = vu::qmfc2(moved);
        const __m128i low01 = _mm_unpacklo_epi32(row0, row1);
        const __m128i high01 = _mm_unpackhi_epi32(row0, row1);
        const __m128i low23 = _mm_unpacklo_epi32(row2, row3);
        const __m128i high23 = _mm_unpackhi_epi32(row2, row3);
        const __m128i column0 = _mm_unpacklo_epi64(low01, low23);
        const __m128i column1 = _mm_unpackhi_epi64(low01, low23);
        const __m128i column2 = _mm_unpacklo_epi64(high01, high23);
        const vu::Vec a = vu::qmtc2(column0), b = vu::qmtc2(column1), c = vu::qmtc2(column2);
        vu::set(6, a);
        vu::set(7, b);
        vu::set(8, c);
        vu::Vec acc = vu::mula<vu::XYZ>(vu::acc(), a, vu::bc<vu::x>(translation));
        acc = vu::madda<vu::XYZ>(acc, b, vu::bc<vu::y>(translation));
        vu::setAcc(acc);
        moved = vu::madd<vu::XYZ>(moved, acc, c, vu::bc<vu::z>(translation));
        moved = vu::sub<vu::XYZ>(moved, kept, moved);
        vu::set(4, moved);
        ::ga2::store128(dest, column0);
        ::ga2::store128(dest + 0x10u, column1);
        ::ga2::store128(dest + 0x20u, column2);
        vu::sqc2(dest + 0x30u, moved);
    }
}

// orig zettai 0x00240cc0, mugen-1 0x0025a8d0, mugen-2 0x00242770, eigou-1 0x002675d0, eigou-2 0x0025b940; cluster C04970
// Descriptive name. The plugin's record of src (at the global offset) is +0 array, +4 count; an empty one clears self's record.
// Else count records (global size) are allocated through heap record `heap` (+0 heap, +4 function), copied, and each record is
// appended (its +4 node) to the list in slot *record of the clump's material texture table (self +0x10, +0x14 slots of 0x80
// bytes), with the inlined AxlClumpGetMatTex asserts of axl_clump.h (which print, `break` and go on). `self` is tested as a
// whole register. v0 = 1. Frame 0x50: s0 .. s7 at +0 .. +0x38, fp +0x40, ra +0x48.
int32_t Axl_CopyClumpMatTex_C04970(uint64_t self, gptr<void> src, gptr<void> heap)
{
    constexpr uint32_t kBreak1 = 0xfcu, kBreak2 = 0x128u, kBreak3 = 0x17cu; // the same offsets on every disc
    constexpr uint32_t kGlobals = kData_Obj_ClumpPlg_t161;
    constexpr uint32_t kRecordSize = kGlobals + 0x48u, kRecordOffset = kGlobals + 0x4cu;
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned n = 0u; n < 8u; ++n)
        w114::save(frame, 8u * n, 16u + n);
    w114::save(frame, 0x40, 30u);
    w114::save(frame, 0x48, w114::kRa);
    const uint32_t clump = static_cast<uint32_t>(self);
    const uint32_t offset = load<uint32_t>(kRecordOffset);
    const uint32_t from = src.addr + offset;
    const uint32_t to = clump + offset;
    if (load<uint32_t>(from) == 0u)
    {
        store<uint32_t>(to + 4u, 0u);
        store<uint32_t>(to, 0u);
        return 1;
    }
    {
        const uint32_t count = load<uint32_t>(from + 4u);
        const uint32_t owner = load<uint32_t>(heap.addr);
        store<uint32_t>(to + 4u, count);
        const uint32_t allocate = load<uint32_t>(heap.addr + 4u);
        const uint32_t size = load<uint32_t>(kRecordSize);
        const uint64_t block = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
            allocate, sx161c(owner), sx161c(count * size), 0x10u, kData_Str_MtexName_t161, kData_Str_MtexFile_t161, 0x155u);
        const uint32_t now = load<uint32_t>(to + 4u);
        const uint32_t sizeNow = load<uint32_t>(kRecordSize);
        store<uint32_t>(to, static_cast<uint32_t>(block));
        (void)Libc_memcpy(gptr<void>(static_cast<uint32_t>(block)), gptr<const void>(load<uint32_t>(from)), now * sizeNow);
    }
    if (load<uint32_t>(to + 4u) == 0u)
        return 1;
    uint32_t record = load<uint32_t>(to);
    uint32_t done = 0u;
    do
    {
        const uint32_t slot = load<uint32_t>(record);
        if (self == 0u)
        {
            print161c(kData_Str_MtexAssertFmt_t161, kData_Str_ClumpHeader_t161, 0x1d4u, kData_Str_GetMatTex_t161,
                      kData_Str_ExprClump_t161);
            break161c(kAddr_Axl_CopyClumpMatTex_C04970 + kBreak1);
        }
        if (load<uint32_t>(clump + 0x10u) == 0u)
        {
            print161c(kData_Str_MtexAssertFmt_t161, kData_Str_ClumpHeader_t161, 0x1d5u, kData_Str_GetMatTex_t161,
                      kData_Str_ExprMatTexTop_t161);
            break161c(kAddr_Axl_CopyClumpMatTex_C04970 + kBreak2);
        }
        if (!(slot < load<uint32_t>(clump + 0x14u)))
        {
            print161c(kData_Str_MtexAssertFmt2_t161, kData_Str_ClumpHeader_t161, 0x1d6u, kData_Str_GetMatTex_t161,
                      kData_Str_ExprIdx_t161);
            const uint32_t slots = load<uint32_t>(clump + 0x14u);
            print161c(kData_Str_IdxMsg_t161, sx161c(slot), sx161c(slots));
            print161c(kData_Str_Newline_t161);
            break161c(kAddr_Axl_CopyClumpMatTex_C04970 + kBreak3);
        }
        const uint32_t table = load<uint32_t>(clump + 0x10u);
        ++done;
        Axl_ListAppend(gptr<void>(table + (slot << 7)), gptr<void>(record + 4u));
        const uint32_t count = load<uint32_t>(to + 4u);
        record += load<uint32_t>(kRecordSize);
        if (!(done < count))
            break;
    } while (true);
    return 1;
}

// orig zettai 0x00242020, mugen-1 0x0025bc20, mugen-2 0x00243ad0, eigou-1 0x00268920, eigou-2 0x0025cc90; cluster C04991
// Descriptive name. Finds the plugin's chunk (global tag) in `src`; without it self's record (global offset: +0 array, +4
// count) is cleared. Else count entries (global size) are allocated through heap record `heap`, and from the chunk's 8 byte
// items (frame id, parent) each entry (stride 0x90) gets its item word, the frame found by id (warning when missing), its
// matrix +0x10 (the identity or the inverse of the frame's matrix, times the frame's transform +0x70; a frame given by the
// item word uses whatever the scratch matrix at the frame base holds) and the identity at +0x50. Then the entries are linked
// (+8, while the next one has a non-zero first word; a count of 0 makes that limit -1 as in the original) and every chain's
// entries get the chain's length at +0xc. v0 = 1, 0 without the chunk. Frame 0x90: scratch matrix +0, s0 .. s7 +0x40 .. +0x78, fp +0x80, ra +0x88.
int32_t Axl_BuildClumpSkinEntries_C04991(gptr<void> self, gptr<void> src, gptr<void> heap)
{
    constexpr uint32_t kGlobals = kData_Obj_SkinPlg_t161;
    ::ga2::GuestFrame frame(0x90u);
    for (unsigned n = 0u; n < 8u; ++n)
        w114::save(frame, 0x40u + 8u * n, 16u + n);
    w114::save(frame, 0x80, 30u);
    w114::save(frame, 0x88, w114::kRa);
    const uint32_t scratch = frame.addr();
    const uint32_t offset = load<uint32_t>(kGlobals + 0x4cu);
    const uint32_t tag = load<uint32_t>(kGlobals + 0x44u);
    const uint32_t record = self.addr + offset;
    const gptr<void> chunk = Axl_FindChunk(src, tag);
    if (chunk.addr == 0u)
    {
        store<uint32_t>(record, 0u);
        store<uint32_t>(record + 4u, 0u);
        return 0; // Axl_FindChunk's result, left in v0
    }
    uint32_t array;
    {
        const uint32_t count = load<uint32_t>(chunk.addr + 8u);
        const uint32_t owner = load<uint32_t>(heap.addr);
        store<uint32_t>(record + 4u, count);
        const uint32_t allocate = load<uint32_t>(heap.addr + 4u);
        const uint32_t size = load<uint32_t>(kGlobals + 0x48u);
        array = static_cast<uint32_t>(::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
            allocate, sx161c(owner), sx161c(count * size), 0x10u, kData_Str_SkinName_t161, kData_Str_SkinFile_t161, 0x44u));
    }
    uint32_t count = load<uint32_t>(record + 4u);
    store<uint32_t>(record, array);
    if (count != 0u)
    {
        uint32_t entry = array;           // s1
        uint32_t item = chunk.addr + 0x10u; // s2
        uint32_t index = 0u;              // s4
        do
        {
            const uint32_t matrix = entry + 0x10u; // s0
            (void)Libc_memset(gptr<void>(entry), 0, 0x90u);
            store<uint32_t>(entry, load<uint32_t>(item + 4u));
            const gptr<void> found = Axl_FindClumpEntry_C04854(self, sx161c(load<uint32_t>(item)));
            store<uint32_t>(entry + 4u, found.addr);
            if (found.addr == 0u)
            {
                print161c(kData_Str_WarnFmt_t161, kData_Str_SkinCtor_t161);
                print161c(kData_Str_InvalidFrame_t161, sx161c(load<uint32_t>(item)));
            }
            uint32_t transform;
            if (load<uint32_t>(entry) == 0u)
            {
                const uint32_t node = load<uint32_t>(load<uint32_t>(entry + 4u) + 0x10u);
                if (node != 0u)
                    invertRigid161(scratch, node + 0x70u);
                else
                    sceVu0UnitMatrix(gptr<float>(scratch));
            }
            transform = load<uint32_t>(entry + 4u);
            if (transform != 0u)
            {
                sceVu0MulMatrix(gptr<float>(matrix), gptr<float>(scratch), gptr<float>(transform + 0x70u));
                invertRigid161(matrix, matrix);
            }
            else
                sceVu0UnitMatrix(gptr<float>(matrix));
            sceVu0UnitMatrix(gptr<float>(entry + 0x50u));
            entry += 0x90u;
            count = load<uint32_t>(record + 4u);
            ++index;
            store<uint32_t>(matrix - 8u, 0u);
            item += 8u;
        } while (index < count);
    }
    const uint64_t limit = sx161c(count - 1u);
    const uint32_t first = load<uint32_t>(record);
    uint64_t linked = 0u; // a3
    if (limit != 0u)
    {
        uint32_t node = first;
        do
        {
            const uint32_t next = node + 0x90u;
            linked = sx161c(static_cast<uint32_t>(linked) + 1u);
            const uint32_t word = load<uint32_t>(next);
            store<uint32_t>(node + 8u, word != 0u ? next : 0u);
            node = next;
        } while (linked < limit);
    }
    store<uint32_t>(((static_cast<uint32_t>(linked) * 9u) << 4) + first + 8u, 0u);
    uint32_t head = first;
    uint64_t seen = 0u; // a3, running across the chains
    while (head != 0u)
    {
        uint32_t nextHead = 0u; // v0
        uint32_t node = head;
        uint32_t length = 0u;
        do
        {
            const uint32_t link = load<uint32_t>(node + 8u);
            seen = sx161c(static_cast<uint32_t>(seen) + 1u);
            ++length;
            if (link == 0u)
                nextHead = seen < sx161c(load<uint32_t>(record + 4u)) ? node + 0x90u : 0u;
            node = link;
        } while (node != 0u);
        node = head;
        store<uint32_t>(node + 0xcu, length);
        for (node = load<uint32_t>(node + 8u); node != 0u; node = load<uint32_t>(node + 8u))
            store<uint32_t>(node + 0xcu, length);
        head = nextHead;
    }
    return 1;
}

GA2_END_DISC_NS

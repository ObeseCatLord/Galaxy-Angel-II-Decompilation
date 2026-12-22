// t173: l_CloneClump (name from the program's assertion): copies a clump's frame and material data into an existing one.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;

namespace
{
    uint64_t sign173c(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // (value + 15) / 16 * 16 as the listing computes it (signed: rounds toward zero)
    uint32_t round16(uint32_t value)
    {
        uint32_t biased = value + 0xfu;
        if (static_cast<int32_t>(biased) < 0)
            biased = value + 0x1eu;
        return static_cast<uint32_t>(static_cast<int32_t>(biased) >> 4) << 4;
    }

    // `blocks` of 32 bytes: four doublewords loaded, then stored (both addresses 8 byte aligned)
    void copyBlocks(uint32_t to, uint32_t from, uint32_t bytes)
    {
        for (uint32_t offset = 0; offset < bytes; offset += 0x20u)
        {
            const uint64_t a = at<uint64_t>(from + offset), b = at<uint64_t>(from + offset + 8u);
            const uint64_t c = at<uint64_t>(from + offset + 0x10u), d = at<uint64_t>(from + offset + 0x18u);
            at<uint64_t>(to + offset) = a;
            at<uint64_t>(to + offset + 8u) = b;
            at<uint64_t>(to + offset + 0x10u) = c;
            at<uint64_t>(to + offset + 0x18u) = d;
        }
    }

    // out (4 rows) = the matrix at `parent` applied row by row to the matrix at `local`; VU0 registers as the original
    void transformRows(uint32_t parent, uint32_t local, uint32_t out)
    {
        using vu0::Vec;
        constexpr unsigned XYZW = 0xfu;
        const Vec vf4 = vu0::lqc2(parent), vf5 = vu0::lqc2(parent + 0x10u), vf6 = vu0::lqc2(parent + 0x20u),
                  vf7 = vu0::lqc2(parent + 0x30u);
        Vec acc = vu0::acc();
        Vec vf8 = vu0::reg(8), vf9 = vu0::reg(9);
        for (uint32_t row = 0; row < 4u; ++row)
        {
            vf8 = vu0::lqc2(local + 0x10u * row);
            acc = vu0::mula<XYZW>(acc, vf4, vu0::bc<vu0::x>(vf8));
            acc = vu0::madda<XYZW>(acc, vf5, vu0::bc<vu0::y>(vf8));
            acc = vu0::madda<XYZW>(acc, vf6, vu0::bc<vu0::z>(vf8));
            vf9 = vu0::madd<XYZW>(vf9, acc, vf7, vu0::bc<vu0::w>(vf8));
            vu0::sqc2(out + 0x10u * row, vf9);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
    }

    void addListReferences(uint32_t list)
    {
        const gptr<void> holder(list);
        const uint32_t count = Axl_GetWord_58(holder);
        if (count == 0u)
            return;
        uint32_t i = 0u;
        do
        {
            const uint32_t element = Axl_GetListElementWord0(holder, i);
            ++i;
            if (element != 0u)
                Axl_AddRef(gptr<void>(element));
        } while (i < count);
    }
}

// orig zettai 0x00124120, mugen-1 0x001243b8, mugen-2 0x001241a0, eigou-1 0x001243b8, eigou-2 0x001243b8; cluster C00639
// l_CloneClump: fills the destination's header at dst+0x50 from the source clump, copies the source's frame records
// (0xc0 bytes each, src+4) and material records (0x80 bytes each, src+0x10) into the destination's node list (dst+8, next
// at +0x18), restructures the frames (l_FrameRestruct), builds their world matrices from a unit matrix, appends each
// node's material list, takes a reference on every material element, copies the atomics, points each atomic copy at the
// node frame and material it used, copies 0x28 bytes of src+0x20 and returns the header. zettai and mugen-2 take the
// material references from the source records, with the accessor's three assertions; the others from the copies.
// Frame 0xa0: the unit matrix at +0.
gptr<void> l_CloneClump(gptr<void> src, gptr<void> dst)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kLineSrc = 0x270u, kLineNode1 = 0x2a9u, kLineNode2 = 0x2c0u, kLineNode3 = 0x302u;
    constexpr uint32_t kBreakSrc = 0x64u, kBreakDst = 0x9cu, kBreakFrames = 0xdcu, kBreakNode1 = 0x1dcu, kBreakNode2 = 0x36cu,
                       kBreakNode3 = 0x5ccu;
#else
    constexpr uint32_t kLineSrc = 0x271u, kLineNode1 = 0x2aau, kLineNode2 = 0x2c1u, kLineNode3 = 0x305u;
    constexpr uint32_t kBreakSrc = 0x64u, kBreakDst = 0x98u, kBreakFrames = 0xd0u, kBreakNode1 = 0x1c4u, kBreakNode2 = 0x34cu,
                       kBreakNode3 = 0x50cu;
#endif
    ::ga2::GuestFrame frame(0xa0u);
    const auto failed = [](uint32_t line, uint32_t expression, uint32_t breakOffset) {
        trap::assertionFailed({kData_Str_CloneAssertFmt_t173, kData_Str_CloneFile_t173, line, kData_Str_CloneFunc_t173, expression},
                              kAddr_l_CloneClump + breakOffset);
    };
    if (src.addr == 0u)
        failed(kLineSrc, kData_Str_CloneExprSrc_t173, kBreakSrc);
    if (dst.addr == 0u)
        failed(kLineSrc + 1u, kData_Str_CloneExprDst_t173, kBreakDst);
    if (field<uint32_t>(dst, 0x8) == 0u)
        failed(kLineSrc + 2u, kData_Str_CloneExprDstFrame_t173, kBreakFrames);

    const uint32_t memory = field<uint32_t>(dst, 0x8);
    const uint32_t atomics = field<uint32_t>(src, 0x1c);
    const uint32_t materials = field<uint32_t>(src, 0x14);
    const uint32_t frames = field<uint32_t>(src, 0x8);
    const gptr<void> header(dst.addr + 0x50u);
    const uint32_t stateAt = dst.addr + round16(Axl_GetWord_2cf7a4()) + 0x70u;
    const uint32_t record = round16(Axl_GetWord_2cf78c());
    const uint32_t frameData = memory + record + 0x20u;
    field<uint32_t>(header, 0x18) = memory + 0x20u;
    field<uint32_t>(header, 0x8) = frames;
    field<uint32_t>(header, 0xc) = 0u;
    field<uint32_t>(header, 0x4) = frameData;
    field<uint32_t>(header, 0x14) = materials;
    field<uint32_t>(header, 0x10) = materials != 0u ? frameData + 0xc0u : 0u;
    uint32_t node = field<uint32_t>(dst, 0x8);
    field<uint32_t>(header, 0x1c) = atomics;
    field<uint32_t>(header, 0x24) = 0u;
    field<uint32_t>(header, 0x20) = stateAt;

    if (frames != 0u)
    {
        uint32_t i = 0u, offset = 0u;
        do
        {
            if (node == 0u)
                failed(kLineNode1, kData_Str_CloneExprNode_t173, kBreakNode1);
            const uint32_t size = round16(Axl_GetWord_2cf78c());
            const uint32_t from = offset + field<uint32_t>(src, 0x4);
            const uint32_t to = node + size + 0x20u;
            copyBlocks(to, from, 0xc0u);
            ++i;
            field<uint32_t>(gptr<void>(node), 0x4) = to;
            offset += 0xc0u;
            node = field<uint32_t>(gptr<void>(node), 0x18);
        } while (i < frames);
    }

    const uint32_t top = field<uint32_t>(dst, 0x8);
    field<uint32_t>(header, 0xc) = static_cast<uint32_t>(l_FrameRestruct(sign173c(top), sign173c(frames)));
    sceVu0UnitMatrix(frame.ptr<float>());
    uint32_t current = field<uint32_t>(header, 0xc);
    for (;;)
    {
        const uint32_t world = current + 0x70u;
        transformRows(frame.addr(), current + 0x30u, world);
        const uint32_t child = field<uint32_t>(gptr<void>(current), 0x20);
        if (child != 0u)
            Common_ConcatNodeMatrices(gptr<void>(child), gptr<float>(world));
        const uint32_t next = field<uint32_t>(gptr<void>(current), 0x18);
        if (next == 0u)
            break;
        current = next;
    }

    node = field<uint32_t>(dst, 0x8);
    if (materials != 0u)
    {
        uint32_t i = 0u;
        do
        {
            if (node == 0u)
                failed(kLineNode2, kData_Str_CloneExprNode_t173, kBreakNode2);
            const uint32_t size = round16(Axl_GetWord_2cf78c());
            const uint32_t from = (i << 7) + field<uint32_t>(src, 0x10);
            const uint32_t to = node + size + 0xe0u;
            copyBlocks(to, from, 0x80u);
            ++i;
            field<uint32_t>(gptr<void>(node), 0x8) = to;
            node = field<uint32_t>(gptr<void>(node), 0x18);
        } while (i < materials);
    }

    node = field<uint32_t>(dst, 0x8);
    if (materials != 0u)
    {
        uint32_t i = 0u;
        do
        {
            ++i;
            const uint32_t base = node + round16(Axl_GetWord_2cf78c());
            const uint32_t list = base + 0xe0u;
            field<uint32_t>(gptr<void>(list), 0x54) = base + 0x130u;
            field<uint32_t>(gptr<void>(list), 0x50) = base + 0x130u;
            field<uint32_t>(gptr<void>(list), 0x58) = 0u;
            Axl_ListAppend(gptr<void>(list), gptr<void>(base + 0x13cu));
            node = field<uint32_t>(gptr<void>(node), 0x18);
        } while (i < materials);
    }

#if GA2_FAMILY_IS(A)
    // the source's material records, through the accessor inlined with its assertions
    if (field<uint32_t>(src, 0x14) != 0u)
    {
        const auto accessorFailed = [](uint32_t line, uint32_t expression, uint32_t breakOffset) {
            trap::assertionFailed({kData_Str_CloneAssertFmt_t173, kData_Str_MatFile_t173, line, kData_Str_MatFunc_t173,
                                   expression}, kAddr_l_CloneClump + breakOffset);
        };
        uint32_t i = 0u;
        do
        {
            if (src.addr == 0u)
                accessorFailed(0x1d4u, kData_Str_MatExprClump_t173, 0x494u);
            if (field<uint32_t>(src, 0x10) == 0u)
                accessorFailed(0x1d5u, kData_Str_MatExprList_t173, 0x4c4u);
            if (i >= field<uint32_t>(src, 0x14))
            {
                (void)Libc_printf(gptr<const char>(kData_Str_MatIndexFmt_t173), sign173c(kData_Str_MatFile_t173), 0x1d6u,
                                  sign173c(kData_Str_MatFunc_t173), sign173c(kData_Str_MatExprIndex_t173), 0u, 0u, 0u, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                (void)Libc_printf(gptr<const char>(kData_Str_MatIndexValuesFmt_t173), i,
                                  sign173c(field<uint32_t>(src, 0x14)), 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f);
                (void)Libc_printf(gptr<const char>(kData_Str_MatIndexEndFmt_t173), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                trap::breakAt(kAddr_l_CloneClump + 0x51cu);
            }
            addListReferences(field<uint32_t>(src, 0x10) + (i << 7));
            ++i;
        } while (i < field<uint32_t>(src, 0x14));
    }
#else
    node = field<uint32_t>(dst, 0x8);
    if (field<uint32_t>(header, 0x14) != 0u)
    {
        uint32_t i = 0u;
        do
        {
            addListReferences(node + round16(Axl_GetWord_2cf78c()) + 0xe0u);
            ++i;
            if (!(i < field<uint32_t>(header, 0x14)))
                break;
            node = field<uint32_t>(gptr<void>(node), 0x18);
        } while (true);
    }
#endif

    node = field<uint32_t>(dst, 0x8);
    if (atomics != 0u)
    {
        uint32_t i = 0u;
        do
        {
            if (node == 0u)
                failed(kLineNode3, kData_Str_CloneExprNode_t173, kBreakNode3);
            const gptr<void> atomic = AxlClumpGetAtomic(sign173c(src.addr), i);
            ++i;
            const uint32_t bytes = Axl_GetWord_2cf78c();
            (void)Libc_memcpy(gptr<void>(node + 0x20u), gptr<const void>(atomic.addr), bytes);
            node = field<uint32_t>(gptr<void>(node), 0x18);
        } while (i < atomics);
    }

    node = field<uint32_t>(dst, 0x8);
    if (atomics != 0u)
    {
        uint32_t i = 0u;
        for (;;)
        {
            const uint32_t copy = node + 0x20u;
            const uint32_t first = field<uint32_t>(dst, 0x8);
            const uint32_t wantedFrame = at<uint32_t>(field<uint32_t>(gptr<void>(copy), 0x10));
            const uint32_t wantedMaterial = at<uint32_t>(field<uint32_t>(gptr<void>(copy), 0x14));
            at<uint32_t>(node) = copy;
            field<uint32_t>(gptr<void>(copy), 0x10) = 0u;
            uint32_t candidate = first;
            for (uint32_t k = 0u; k < field<uint32_t>(header, 0x8); ++k)
            {
                const uint32_t data = candidate + round16(Axl_GetWord_2cf78c()) + 0x20u;
                if (at<uint32_t>(data) == wantedFrame)
                {
                    field<uint32_t>(gptr<void>(copy), 0x10) = data;
                    break;
                }
                candidate = field<uint32_t>(gptr<void>(candidate), 0x18);
            }
            field<uint32_t>(gptr<void>(copy), 0x14) = 0u;
            candidate = field<uint32_t>(dst, 0x8);
            for (uint32_t k = 0u; k < field<uint32_t>(header, 0x14); ++k)
            {
                const uint32_t data = candidate + round16(Axl_GetWord_2cf78c()) + 0xe0u;
                if (at<uint32_t>(data) == wantedMaterial)
                {
                    field<uint32_t>(gptr<void>(copy), 0x14) = data;
                    break;
                }
                candidate = field<uint32_t>(gptr<void>(candidate), 0x18);
            }
            if (!(++i < atomics))
                break;
            node = field<uint32_t>(gptr<void>(node), 0x18);
        }
    }

    if (stateAt != 0u)
    {
        const uint32_t from = field<uint32_t>(src, 0x20);
        const uint32_t to = field<uint32_t>(header, 0x20);
        uint8_t first[0x20];
        std::memcpy(first, &at<uint8_t>(from), sizeof first); // unaligned doublewords: all four loaded, then stored
        std::memcpy(&at<uint8_t>(to), first, sizeof first);
        uint64_t last;
        std::memcpy(&last, &at<uint8_t>(from + 0x20u), sizeof last);
        std::memcpy(&at<uint8_t>(to + 0x20u), &last, sizeof last);
    }
    return header;
}
GA2_END_DISC_NS

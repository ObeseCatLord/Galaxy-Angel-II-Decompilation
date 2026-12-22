// t172: the copy of a clump (axl_clump.c).
#include "ga2gen.h"

#include "../common/w_t115_vcall.h"
#include "w_t172_clump.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using t172::sext;

namespace
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kNullClumpLine = 0x2f3u, kAllocLine = 0x304u;
#else
    constexpr uint32_t kNullClumpLine = 0x2f6u, kAllocLine = 0x307u;
#endif
}

// orig zettai 0x00238798, mugen-1 0x00252218, mugen-2 0x0023a248, eigou-1 0x0025ef18, eigou-2 0x00253288; cluster C04846
// AxlClumpClone (assert string of the program): a copy of `clump` (asserted nonzero) in one block from `allocator` (heap,
// allocate function): the 0x30-byte header, the plug-in data (size at kData_Word_ClumpExtra), the frames (0xc0 bytes each),
// the atomics (the atomic stride each), the material textures (0x80 bytes each) and a 0x28-byte trailer. The frames are
// copied, re-linked and concatenated; the textures are copied and given empty lists; the plug-ins' copy slot (+0x5c) runs;
// the textures' elements gain a reference; each copied atomic is pointed at the new frame and texture with the ids the
// copied one named, and the copy callbacks run. Returns the block, 0 (reported) when the allocation fails.
gptr<void> AxlClumpClone(uint64_t clump, gptr<void> allocator)
{
    ::ga2::GuestFrame frame(0xb0u); // locals: the matrix at sp + 0, the plug-in table pointer at sp + 0x40
    for (unsigned reg = 16u; reg <= 23u; ++reg)
        t115::spill(frame, 0x60u + 8u * (reg - 16u), reg);
    t115::spill(frame, 0xa0u, 30u);
    t115::spill(frame, 0xa8u, 31u);
    const uint32_t sp = frame.addr();
    const uint32_t src = static_cast<uint32_t>(clump);
    if (clump == 0u)
        trap::assertionFailed({kData_Str_ClumpAssertFormat_t172, kData_Str_ClumpFile_t172, kNullClumpLine,
                               kData_Str_ClumpCloneName_t172, kData_Str_ClumpCloneExpression_t172},
                              kAddr_AxlClumpClone + 0x64u);
    const uint32_t atomics = at<uint32_t>(src + 0x1cu);
    uint32_t stride = at<uint32_t>(kData_Word_AtomicStride_t172);
    const uint32_t frames = at<uint32_t>(src + 8u);
    int32_t extra = at<int32_t>(kData_Word_ClumpExtra_t172);
    const uint32_t textures = at<uint32_t>(src + 0x14u);
    const uint32_t frameBytes = frames * 0xc0u;
    const uint32_t textureBytes = textures << 7;
    const auto extraRounded = [](int32_t v) { return static_cast<uint32_t>(v + 0xf < 0 ? v + 0x1e : v + 0xf); };
    const uint32_t size = ((static_cast<uint32_t>(static_cast<int32_t>(extraRounded(extra)) >> 4) + (textureBytes >> 4) +
                            (((stride * atomics + 0xfu) >> 4) + (frameBytes >> 4)))
                           << 4) +
                          0x30u;
    const uint32_t alloc = allocator.addr;
    const uint32_t heap = at<uint32_t>(alloc);
    const uint32_t function = at<uint32_t>(alloc + 4u);
    const uint64_t result = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        function, sext(heap), sext(size), 0x10u, sext(kData_Str_ClumpAllocName_t172), sext(kData_Str_ClumpFile_t172),
        sext(kAllocLine));
    if (result == 0u)
    {
        t172::print(kData_Str_ClumpErrorFormat_t172, sext(kData_Str_ClumpCloneName_t172));
        t172::print(kData_Str_ClumpNoMemoryMessage_t172);
        return gptr<void>(0u);
    }
    const uint32_t dst = static_cast<uint32_t>(result);
    stride = at<uint32_t>(kData_Word_AtomicStride_t172);
    extra = at<int32_t>(kData_Word_ClumpExtra_t172);
    const uint32_t framesAt = static_cast<uint32_t>(static_cast<int32_t>(extraRounded(extra)) >> 4) << 4;
    const uint32_t atomicBytes = ((stride * atomics + 0xfu) >> 4) << 4;
    const uint32_t frameArray = dst + framesAt;
    const uint32_t atomicsAt = framesAt + ((frameBytes >> 4) << 4);
    uint32_t end = atomicsAt + atomicBytes;
    uint32_t textureArray = 0u;
    if (textures != 0u)
    {
        textureArray = dst + end;
        end += (textureBytes >> 4) << 4;
    }
    const uint32_t trailer = dst + end;
    at<uint32_t>(dst + 4u) = frameArray;
    at<uint32_t>(dst + 0xcu) = 0u;
    at<uint32_t>(dst + 0x18u) = dst + atomicsAt;
    at<uint32_t>(dst + 8u) = frames;
    const uint32_t srcFrames = at<uint32_t>(src + 4u);
    at<uint32_t>(dst + 0x14u) = textures;
    at<uint32_t>(dst + 0x10u) = textureArray;
    at<uint32_t>(dst + 0x20u) = trailer;
    at<uint32_t>(dst + 0x1cu) = atomics;
    at<uint32_t>(dst + 0x24u) = alloc;
    (void)Libc_memcpy(gptr<void>(frameArray), gptr<const void>(srcFrames), frameBytes);
    at<uint32_t>(dst + 0xcu) = AxlFrameRestruct(sext(frameArray), sext(frames)).addr;
    sceVu0UnitMatrix(gptr<float>(sp));
    t172::concatFrames(at<uint32_t>(dst + 0xcu), sp);

    (void)Libc_memcpy(gptr<void>(at<uint32_t>(dst + 0x10u)), gptr<const void>(at<uint32_t>(src + 0x10u)), textureBytes);
    if (textures != 0u)
    {
        uint32_t texture = textureArray;
        uint32_t i = 0u;
        do
        {
            const uint32_t list = texture + 0x50u;
            at<uint32_t>(list) = list;
            at<uint32_t>(texture + 0x54u) = list;
            at<uint32_t>(texture + 0x58u) = 0u;
            Axl_ListAppend(gptr<void>(texture), gptr<void>(texture + 0x5cu));
            ++i;
            texture += 0x80u;
        } while (i < textures);
    }

    int32_t plugins = AxlPlgGetPlugInTable(gptr<uint32_t>(sp + 0x40u));
    if (plugins > 0)
    {
        do
        {
            uint32_t entry = at<uint32_t>(sp + 0x40u);
            const uint32_t copy = at<uint32_t>(at<uint32_t>(entry) + 0x5cu);
            if (copy != 0u)
            {
                ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(copy, sext(dst), clump, sext(alloc));
                entry = at<uint32_t>(sp + 0x40u);
            }
            at<uint32_t>(sp + 0x40u) = entry + 4u;
        } while (--plugins != 0);
    }

    if (at<uint32_t>(dst + 0x14u) != 0u)
    {
        uint32_t i = 0u;
        do
        {
            t172::checkMatTex(dst, i, kAddr_AxlClumpClone + 0x374u, kAddr_AxlClumpClone + 0x3a4u, kAddr_AxlClumpClone + 0x3fcu);
            t172::addTextureRefs(at<uint32_t>(dst + 0x10u) + (i << 7));
            ++i;
        } while (i < at<uint32_t>(dst + 0x14u));
    }

    {
        const uint32_t currentStride = at<uint32_t>(kData_Word_AtomicStride_t172);
        (void)Libc_memcpy(gptr<void>(at<uint32_t>(dst + 0x18u)), gptr<const void>(at<uint32_t>(src + 0x18u)), currentStride * atomics);
    }
    if (atomics != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint32_t atomic = AxlClumpGetAtomic(sext(dst), sext(i)).addr;
            const uint32_t source = AxlClumpGetAtomic(clump, sext(i)).addr;
            const uint32_t textureRef = at<uint32_t>(atomic + 0x14u);
            const uint32_t frameRef = at<uint32_t>(atomic + 0x10u);
            const uint32_t frameCount = at<uint32_t>(dst + 8u);
            const uint32_t textureId = at<uint32_t>(textureRef);
            const uint32_t frameId = at<uint32_t>(frameRef);
            at<uint32_t>(atomic + 0x10u) = 0u;
            if (frameCount != 0u)
            {
                const uint32_t base = at<uint32_t>(dst + 4u);
                if (at<uint32_t>(base) == frameId)
                    at<uint32_t>(atomic + 0x10u) = base;
                else
                {
                    for (uint32_t k = 1u; k < frameCount; ++k)
                    {
                        const uint32_t candidate = base + k * 0xc0u;
                        if (at<uint32_t>(candidate) == frameId)
                        {
                            at<uint32_t>(atomic + 0x10u) = candidate;
                            break;
                        }
                    }
                }
            }
            const uint32_t textureCount = at<uint32_t>(dst + 0x14u);
            at<uint32_t>(atomic + 0x14u) = 0u;
            if (textureCount != 0u)
            {
                uint32_t k = 0u;
                uint32_t count;
                do
                {
                    t172::checkMatTex(dst, k, kAddr_AxlClumpClone + 0x55cu, kAddr_AxlClumpClone + 0x58cu,
                                      kAddr_AxlClumpClone + 0x5e4u);
                    const uint32_t offset = k << 7;
                    if (at<uint32_t>(at<uint32_t>(dst + 0x10u) + offset) == textureId)
                    {
                        t172::checkMatTex(dst, k, kAddr_AxlClumpClone + 0x624u, kAddr_AxlClumpClone + 0x650u,
                                          kAddr_AxlClumpClone + 0x6a4u);
                        count = at<uint32_t>(dst + 0x14u);
                        at<uint32_t>(atomic + 0x14u) = at<uint32_t>(dst + 0x10u) + offset;
                    }
                    else
                        count = at<uint32_t>(dst + 0x14u);
                    ++k;
                } while (k < count);
            }
            const uint32_t owner = at<uint32_t>(atomic + 0xcu);
            if (owner != 0u)
            {
                const uint32_t copy = at<uint32_t>(owner + 0x6cu);
                if (copy != 0u)
                    ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(copy, sext(atomic), sext(source), sext(dst),
                                                                                      clump, sext(alloc));
            }
            ++i;
        } while (i < atomics);
    }

    if (trailer != 0u)
    {
        const uint32_t to = at<uint32_t>(dst + 0x20u);
        const uint32_t from = at<uint32_t>(src + 0x20u);
        uint64_t words[4];
        std::memcpy(words, gptr<void>(from).get(), 32u);
        std::memcpy(gptr<void>(to).get(), words, 32u);
        std::memcpy(words, gptr<void>(from + 0x20u).get(), 8u);
        std::memcpy(gptr<void>(to + 0x20u).get(), words, 8u);
    }
    {
        const uint32_t copy = at<uint32_t>(kData_Word_ClumpCopy_t172);
        if (copy != 0u)
            ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t)>(copy, sext(dst), clump,
                                                                      sext(at<uint32_t>(kData_Word_ClumpBase_t172)),
                                                                      sext(at<uint32_t>(kData_Word_ClumpSize_t172)));
    }
    if (at<uint32_t>(kData_Word_AtomicCopy_t172) != 0u && at<uint32_t>(dst + 0x1cu) != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint32_t atomic = AxlClumpGetAtomic(sext(dst), sext(i)).addr;
            const uint32_t source = AxlClumpGetAtomic(clump, sext(i)).addr;
            ++i;
            const uint32_t copy = at<uint32_t>(kData_Word_AtomicCopy_t172);
            const uint32_t base = at<uint32_t>(kData_Word_AtomicBase_t172);
            const uint32_t bytes = at<uint32_t>(kData_Word_AtomicSize_t172);
            ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t)>(copy, sext(atomic), sext(source), sext(base), sext(bytes));
        } while (i < at<uint32_t>(dst + 0x1cu));
    }
    return gptr<void>(dst);
}
GA2_END_DISC_NS

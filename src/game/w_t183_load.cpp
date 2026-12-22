// Wave t183, game: the image loading job step (one texture per call) and its release.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "common/w_t183_sx.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using t183::sx;

namespace
{
    gptr<const char> chars(uint32_t address) { return gptr<const char>(address); }

    // the name ends in ".agi" and is at least five characters long
    bool isAgiName(uint32_t name)
    {
        const int32_t length = static_cast<int32_t>(Libc_strlen(chars(name)));
        if (length < 5)
            return false;
        return Libc_strcmp(chars(name + static_cast<uint32_t>(length) - 4u), chars(kData_Str_Agi_t183)) == 0;
    }

    int32_t splitName(uint32_t name, uint32_t out)
    {
        return Axl_SplitPathParts(chars(name), gptr<char>(0u), gptr<char>(0u), gptr<char>(out), gptr<char>(0u),
                                  gptr<char>(0u), 0x80);
    }

    void releaseDecodeBuffer(uint32_t buffer, uint32_t line)
    {
        (void)C00024(gptr<void>(kData_Heap_Default_t183), gptr<void>(buffer), sx(kData_Str_C04129File_t183), line);
    }

    // states 0, 2, 3, 4: drop the references the job's images hold, free its buffer, unlink and free the job
    void releaseJob(uint32_t job, uint32_t pool, uint32_t name)
    {
        if (static_cast<int32_t>(at<uint32_t>(job + 0x20u)) > 0)
        {
            int32_t i = 0;
            do
            {
                const uint32_t path = at<uint32_t>(at<uint32_t>(job + 0x3cu) + 16u * static_cast<uint32_t>(i));
                if (isAgiName(path) && splitName(path, name) != 0)
                {
                    const uint32_t node = Axl_FindNodeByName(chars(name)).addr;
                    if (node != 0u)
                        Common_ReleasePoolNode_C00195(sx(node));
                }
                ++i;
            } while (i < static_cast<int32_t>(at<uint32_t>(job + 0x20u)));
        }
        const uint32_t buffer = at<uint32_t>(job + 0x24u);
        if (buffer != 0u)
            releaseDecodeBuffer(buffer, 0x70u);
        at<uint32_t>(job + 0x18u) = 0u;
        at<uint32_t>(job + 0x20u) = 0xffffffffu;
        at<uint32_t>(job + 0x1cu) = 0u;
        at<uint32_t>(job + 0x24u) = 0u;
        at<uint32_t>(job + 0x28u) = 0u;
        at<uint32_t>(job + 0x2cu) = 0u;
        at<uint32_t>(job + 0x30u) = 0u;
        (void)Libc_strcpy(gptr<char>(job + 8u), chars(kData_Str_Empty_t183));
        const uint32_t previousLink = at<uint32_t>(job + 4u);
        at<uint32_t>(previousLink) = at<uint32_t>(job);
        const uint32_t next = at<uint32_t>(job);
        at<uint32_t>(next + 4u) = at<uint32_t>(job + 4u);
        Game_FreePoolBlockD4(gptr<void>(pool), gptr<void>(job));
    }

    // decodes (when packed) and creates the texture of one table entry
    void createImageTexture(uint32_t job, uint32_t entry, uint32_t name, uint32_t sp)
    {
        const uint32_t packed = at<uint32_t>(entry + 0xcu);
        if (packed == 0u)
        {
            const uint32_t image = at<uint32_t>(job + 0x34u) + at<uint32_t>(entry + 4u);
            (void)AxlTexCreateFromAGI(gptr<void>(image), sx(name), 1u, 0u);
            return;
        }
        uint32_t size = at<uint32_t>(job + 0x28u);
        uint32_t needed = at<uint32_t>(entry + 8u);
        if (size < needed)
        {
            const uint32_t old = at<uint32_t>(job + 0x24u);
            if (old != 0u)
            {
                releaseDecodeBuffer(old, 0x1a0u);
                needed = at<uint32_t>(entry + 8u);
            }
            const uint32_t buffer = C00023(gptr<void>(kData_Heap_Default_t183), sx(needed), 0x10u,
                                           chars(kData_Str_TmpBuf_t183), chars(kData_Str_C04129File_t183), 0x1a1u)
                                        .addr;
            size = at<uint32_t>(entry + 8u);
            at<uint32_t>(job + 0x24u) = buffer;
            at<uint32_t>(job + 0x28u) = size;
        }
        const uint32_t source = at<uint32_t>(job + 0x34u) + at<uint32_t>(entry + 4u);
        const uint32_t sourceSize = at<uint32_t>(entry + 0xcu);
        const uint32_t target = at<uint32_t>(job + 0x24u);
        ::ga2::store<uint32_t>(sp + 4u, size);
        (void)Arz_Decompress(gptr<uint8_t>(target), gptr<int32_t>(sp + 4u), chars(source), static_cast<int32_t>(sourceSize));
        (void)AxlTexCreateFromAGI(gptr<void>(at<uint32_t>(job + 0x24u)), sx(name), 1u, 0u);
    }
}

// orig zettai 0x00202140, mugen-1 0x0021b830, mugen-2 0x00203be8, eigou-1 0x002284e8, eigou-2 0x0021c8a0; cluster C04129
// Descriptive name: one step of an image loading job. State 1: creates the next texture of the image table (1 while some
// remain, 0 when done). States 0, 2, 3, 4: releases the job and returns it to the pool (0). Other states: 0. a0 is not read.
int32_t Game_StepImageLoadJob_C04129(uint64_t unused, gptr<void> source, uint64_t state, gptr<void> pool, gptr<void> job)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x1d0u);
    const uint32_t sp = frame.addr();
    for (unsigned r = 16u; r <= 22u; ++r)
        t115::spill(frame, 0x190u + 8u * (r - 16u), r);
    t115::spill(frame, 0x1c8u, 31);
    if (!(state < 5u))
        return 0;
    const uint32_t self = job.addr;
    if (state != 1u)
    {
        releaseJob(self, pool.addr, sp + (state == 2u ? 0x90u : 0x110u));
        return 0;
    }

    if (at<uint32_t>(self + 0x1cu) != 0u)
        return 0;
    uint32_t index = at<uint32_t>(self + 0x20u);
    if (static_cast<int32_t>(index) < 0)
    {
        const gptr<void> image = Common_GetWordPair80(source, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 4u));
        (void)Common_RelocateImageTable(gptr<void>(self + 0x34u), image);
        at<uint32_t>(self + 0x20u) = 0u;
        at<uint32_t>(self + 0x18u) = source.addr;
        index = 0u;
    }
    uint32_t count = at<uint32_t>(self + 0x38u);
    if (index < count)
    {
        const uint32_t name = sp + 0x10u;
        do
        {
            const uint32_t entry = at<uint32_t>(self + 0x3cu) + 16u * index;
            const uint32_t path = at<uint32_t>(entry);
            if (isAgiName(path))
            {
                at<uint32_t>(self + 0x20u) = index;
                if (splitName(path, name) != 0)
                {
                    const uint32_t node = Axl_FindNodeByName(chars(name)).addr;
                    if (node != 0u)
                    {
                        Axl_AddRef(gptr<void>(node));
                        at<uint32_t>(self + 0x2cu) = at<uint32_t>(self + 0x2cu) + at<uint32_t>(entry + 8u);
                    }
                    else
                    {
                        createImageTexture(self, entry, name, sp);
                        const uint32_t bytes = at<uint32_t>(entry + 8u);
                        const uint32_t total = at<uint32_t>(self + 0x2cu);
                        const uint32_t done = at<uint32_t>(self + 0x20u);
                        count = at<uint32_t>(self + 0x38u);
                        at<uint32_t>(self + 0x2cu) = total + bytes;
                        at<uint32_t>(self + 0x20u) = done + 1u;
                        break;
                    }
                }
            }
            count = at<uint32_t>(self + 0x38u);
            ++index;
        } while (index < count);
    }
    if (index == count)
        at<uint32_t>(self + 0x20u) = count;
    if (at<uint32_t>(self + 0x20u) != count)
        return 1;
    const uint32_t buffer = at<uint32_t>(self + 0x24u);
    if (buffer != 0u)
    {
        releaseDecodeBuffer(buffer, 0x1bdu);
        at<uint32_t>(self + 0x24u) = 0u;
        at<uint32_t>(self + 0x28u) = 0u;
    }
    at<uint32_t>(self + 0x1cu) = 1u;
    return 0;
}
GA2_END_DISC_NS

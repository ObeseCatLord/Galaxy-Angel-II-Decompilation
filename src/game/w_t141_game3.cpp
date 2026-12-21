// Wave t141, game (part 3): C04165, the final step of the thumbnail maker (AdvMode::CThumbnailMaker virtual slot 2): quantises the
// image at +0x54 to a 0x100 colour palette, builds a thumbnail block from it and calls the completion callback.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t141.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00203bf8, mugen-1 0x0021d328, mugen-2 0x002056a0, eigou-1 0x00229fe0, eigou-2 0x0021e398; cluster C04165
// RTTI virtual slot 2 of AdvMode::CThumbnailMaker (db/vtables.tsv, name hint AdvMode::CThumbnailMaker::vfn_2; source file string
// game/adv/thumbnail.cpp). Acts only when the state word +0x48 is 3 (the listing's signed tests: negative, below 3, not 3 all leave).
// Then: bytes = Axl_ImageBytes(0x13, 0xa0, 0x78); block = C00023(default heap, bytes + 0x400, 0x10, name, file, 0xd0); the image at
// +0x54 is quantised into a 0x100 colour palette on the frame (C00979(frame + 0x10, image, 1, 0x4b00, 0x100, 0)); source / target
// image descriptors (0x10 bytes each at frame + 0x410 / + 0x420: data pointer, then 1 / 0x13 and 0xa0, 0x78 words) go to
// C00981 (palette frame + 0x10, offsets 0, width 0xa0, height 0x78 in a stack slot); C00984(block + bytes, palette);
// C04164(word +0x58, block, block + bytes, 0x13, 0xa0, 0x78); C00024(default heap, block, file, 0xd6); the completion callback
// (word +0x60, argument word +0x64) is called through a jalr when set; the state word +0x48 := 0 in both cases. Void.
// Frame 0x470: C00981 stack slot +0, palette +0x10 (0x400 bytes), descriptors +0x410 .. +0x42f, s0 +0x430 .. s5 +0x458, s6 +0x460,
// ra +0x468.
void AdvMode_CThumbnailMaker_vfn_2(gptr<void> self)
{
    const int32_t state = static_cast<int32_t>(field<uint32_t>(self, 0x48));
    if (state < 0)
        return;
    if (state < 3)
        return;
    if (state != 3)
        return;
    ::ga2::GuestFrame frame(0x470u);
    w114::save(frame, 0x430, w114::kS0);
    w114::save(frame, 0x438, w114::kS1);
    w114::save(frame, 0x440, w114::kS2);
    w114::save(frame, 0x448, w114::kS3);
    w114::save(frame, 0x450, w114::kS4);
    w114::save(frame, 0x458, w114::kS5);
    w114::save(frame, 0x460, 22u);
    w114::save(frame, 0x468, w114::kRa);
    const uint32_t base = frame.addr();
    const int32_t bytes = Axl_ImageBytes(0x13u, 0xA0, 0x78);
    const uint32_t block = C00023(gptr<void>(kData_Heap_Default), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(bytes) + 0x400u))), 0x10u,
                                  gptr<const char>(kData_Str_C04165_Name_t141), gptr<const char>(kData_Str_C04165_File_t141), 0xD0u).addr;
    const uint32_t image = field<uint32_t>(self, 0x54);
    (void)Common_QuantizeColours_C00979(gptr<void>(base + 0x10u), gptr<const void>(image), 1, 0x4B00, 0x100, 0u);
    const uint32_t end = block + static_cast<uint32_t>(bytes);
    at<uint32_t>(base + 0x410u) = image;
    at<uint32_t>(base + 0x414u) = 1u;
    at<uint32_t>(base + 0x424u) = 0x13u;
    at<uint32_t>(base + 0x428u) = 0xA0u;
    at<uint32_t>(base + 0x0u) = 0x78u;
    at<uint32_t>(base + 0x418u) = 0xA0u;
    at<uint32_t>(base + 0x41Cu) = 0x78u;
    at<uint32_t>(base + 0x420u) = block;
    at<uint32_t>(base + 0x42Cu) = 0x78u;
    Common_QuantizeImageToPalette_C00981(gptr<void>(base + 0x420u), gptr<void>(base + 0x410u), gptr<const void>(base + 0x10u), 0, 0, 0, 0,
                                         0xA0, 0x78);
    Common_C00984(gptr<void>(end), gptr<const uint32_t>(base + 0x10u));
    (void)Game_BuildThumbnailBlock_C04164(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(field<uint32_t>(self, 0x58)))),
                                          gptr<const void>(block), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(end))), 0x13,
                                          0xA0, 0x78);
    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(block), kData_Str_C04165_File_t141, 0xD6u);
    const uint32_t callback = field<uint32_t>(self, 0x60);
    if (callback != 0u)
    {
        const uint32_t argument = field<uint32_t>(self, 0x64);
        (void)::ga2::call<uint64_t(uint64_t)>(callback, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(argument))));
    }
    field<uint32_t>(self, 0x48) = 0u;
}

GA2_END_DISC_NS

// t143, game: the faded node recycler C02990 (gap file slg_sys_modelcol_to_rescache_19). Names are descriptive.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "../common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x1c0ca8, mugen-1 0x1c52d0, mugen-2 0x1c2748, eigou-1 0x1cc870, eigou-2 0x1c5e68; cluster C02990
// descriptive name: `node` (second argument) is an element of the doubly linked list (prev +0x70, next +0x74) headed by the word
// +0x6c of `list` (first argument; its free list head is the word +0x68). The node's vtable (word +0x78) entry at +0x18 (i16
// this-adjustment, function +0x1c) is called first (the result is ignored). The fade value +0x44 is stored as
// 1.0 - (float +0x40) / 0.29999998 (div.s, the constant is 0x3E999999). When 0.29999998 <= (float +0x40) the node is unlinked
// from the active list and pushed on the free list (its next word +0x74 = the old free head, the head word +0x68 = node).
// Frame 0x20: s0, s1, ra at +0, +8, +0x10.
void Game_RecycleFadedNode_C02990(gptr<void> list, gptr<void> node)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t s0 = list.addr + 0x60u;
    const uint32_t entry = field<uint32_t>(node, 0x78) + 0x18u;
    const int16_t adjust = at<int16_t>(entry);
    const uint32_t handler = at<uint32_t>(entry + 4u);
    (void)::ga2::call<uint64_t(gptr<void>)>(handler, gptr<void>(node.addr + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
    const float f3 = ::ga2::floatFromBits(field<uint32_t>(node, 0x40));
    const float f1 = ::ga2::floatFromBits(0x3E999999u);
    const float f2 = ::ga2::fdivS(f3, f1);
    const float f0 = ::ga2::floatFromBits(0x3F800000u) - f2;
    field<uint32_t>(node, 0x44) = ::ga2::bitsOfFloat(f0);
    if (!(f1 <= f3))
        return;
    const uint32_t next = field<uint32_t>(node, 0x74);
    if (next == 0u)
    {
        const uint32_t prev = field<uint32_t>(node, 0x70);
        if (prev == 0u)
            at<uint32_t>(s0 + 0xCu) = 0u;
        else
            at<uint32_t>(prev + 0x74u) = 0u;
    }
    else
    {
        const uint32_t prev = field<uint32_t>(node, 0x70);
        if (prev == 0u)
        {
            at<uint32_t>(s0 + 0xCu) = next;
            at<uint32_t>(next + 0x70u) = 0u;
        }
        else
        {
            at<uint32_t>(next + 0x70u) = prev;
            const uint32_t nextAgain = field<uint32_t>(node, 0x74);
            const uint32_t prevAgain = field<uint32_t>(node, 0x70);
            at<uint32_t>(prevAgain + 0x74u) = nextAgain;
        }
    }
    const uint32_t freeHead = at<uint32_t>(s0 + 8u);
    field<uint32_t>(node, 0x74) = freeHead;
    at<uint32_t>(s0 + 8u) = node.addr;
}

// orig zettai 0x203eb0, mugen-1 0x21d5e0, mugen-2 0x205958, eigou-1 0x22a298, eigou-2 0x21e650; cluster C04168 (source file game/adv/thumbnail.cpp)
// descriptive name: converts the image `src` (format = the low word of `mode`, which is also the whole-register mode of the
// quantiser) of width x height pixels into the 256 colour index image `dst` (format 0x13). The palette is built in the frame
// (+0x10, 0x400 bytes) by Common_QuantizeColours_C00979(palette, src, mode, low32(width * height), 0x100, 0), the images are described
// by two 16 byte records in the frame (source at +0x410: src, mode, width, height; destination at +0x420: dst, 0x13, width,
// height; the height is also the stack argument at +0), the pixels are mapped with Common_QuantizeImageToPalette_C00981 and the
// palette is written to `paletteOut` permuted by Common_C00984. `mode` and `width` are whole registers (they go to the callees
// untruncated); `height` is a word. Frame 0x470: s0..s5 at +0x430..+0x458, ra at +0x460.
void Game_BuildThumbnailIndexImage_C04168(gptr<void> dst, gptr<void> paletteOut, gptr<void> src, int64_t mode, int64_t width,
                                          int32_t height)
{
    ::ga2::GuestFrame frame(0x470u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x430, w114::kS0);
    w114::save(frame, 0x438, w114::kS1);
    w114::save(frame, 0x440, w114::kS2);
    w114::save(frame, 0x448, w114::kS3);
    w114::save(frame, 0x450, w114::kS4);
    w114::save(frame, 0x458, w114::kS5);
    w114::save(frame, 0x460, w114::kRa);
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(width) * static_cast<uint32_t>(height));
    (void)Common_QuantizeColours_C00979(gptr<void>(sp + 0x10u), gptr<const void>(src.addr), mode, count, 0x100, 0u);
    at<uint32_t>(sp + 0x410u) = src.addr;
    at<uint32_t>(sp + 0x414u) = static_cast<uint32_t>(mode);
    at<uint32_t>(sp + 0x420u) = dst.addr;
    at<uint32_t>(sp + 0x0u) = static_cast<uint32_t>(height);
    at<uint32_t>(sp + 0x418u) = static_cast<uint32_t>(width);
    at<uint32_t>(sp + 0x41Cu) = static_cast<uint32_t>(height);
    at<uint32_t>(sp + 0x428u) = static_cast<uint32_t>(width);
    at<uint32_t>(sp + 0x42Cu) = static_cast<uint32_t>(height);
    at<uint32_t>(sp + 0x424u) = 0x13u;
    Common_QuantizeImageToPalette_C00981(gptr<void>(sp + 0x420u), gptr<void>(sp + 0x410u), gptr<const void>(sp + 0x10u), 0, 0, 0, 0,
                                         width, height);
    Common_C00984(paletteOut, gptr<const uint32_t>(sp + 0x10u));
}

GA2_END_DISC_NS

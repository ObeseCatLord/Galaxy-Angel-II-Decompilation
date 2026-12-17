// t60, game: recursive copy of a red-black tree of 0x14 byte nodes (cluster C06118).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x0027ff40, mugen-1 0x0029baa0, mugen-2 0x00281a00, eigou-1 0x002a8820, eigou-2 0x0029cb20; cluster C06118
// descriptive name (allocation tag string "RA:CTaskGroup" at the word kData_Label_TaskGroupTag, common/repalloc.h): the node
// copy of a std::set/map (_Rb_tree::_M_copy shape): clones the node `src` (0x14 bytes from C00022: default heap, align 0x10,
// line 0x7b; +0 and the word at +0x10 copied, +4 = parent, +8 = left = 0, +0xc = right), recurses into the right subtree
// (parent = the clone), then walks the left spine in a loop (each clone becomes the left child of the previous one, its right
// subtree is copied by recursion). Returns the clone of src. a0 is never read: it only travels into the recursive calls (the
// listing's s4, a whole register). The word at +0x10 is stored only when clone + 0x10 is not 0 (the original tests it).
::ga2::gptr<void> Game_CopyTaskGroupTree_C06118(uint64_t a0, ::ga2::gptr<void> src, ::ga2::gptr<void> parent)
{
    using ::ga2::field;
    using ::ga2::gptr;
    auto allocate = [&]() {
        return C00022(gptr<void>(kData_Heap_Default), 0x14u, 0x10u, gptr<const char>(::ga2::at<uint32_t>(kData_Label_TaskGroupTag)),
                      gptr<const char>(kData_File_Repalloc_2d8610), 0x7bu)
            .addr;
    };
    uint32_t s1 = src.addr;
    const uint32_t top = allocate();
    if (top + 0x10u != 0u)
        field<uint32_t>(gptr<void>(top), 0x10u) = field<uint32_t>(gptr<void>(s1), 0x10u);
    field<uint32_t>(gptr<void>(top), 4u) = parent.addr;
    field<uint32_t>(gptr<void>(top), 8u) = 0u;
    field<uint32_t>(gptr<void>(top), 0xCu) = 0u;
    {
        const uint32_t color = field<uint32_t>(gptr<void>(s1), 0u);
        const uint32_t right = field<uint32_t>(gptr<void>(s1), 0xCu);
        field<uint32_t>(gptr<void>(top), 0u) = color;
        if (right != 0u)
            field<uint32_t>(gptr<void>(top), 0xCu) = Game_CopyTaskGroupTree_C06118(a0, gptr<void>(right), gptr<void>(top)).addr;
    }
    s1 = field<uint32_t>(gptr<void>(s1), 8u);
    uint32_t s2 = top;
    while (s1 != 0u)
    {
        const uint32_t clone = allocate();
        if (clone + 0x10u != 0u)
            field<uint32_t>(gptr<void>(clone), 0x10u) = field<uint32_t>(gptr<void>(s1), 0x10u);
        field<uint32_t>(gptr<void>(clone), 8u) = 0u;
        field<uint32_t>(gptr<void>(clone), 0xCu) = 0u;
        field<uint32_t>(gptr<void>(s2), 8u) = clone;
        field<uint32_t>(gptr<void>(clone), 4u) = s2;
        s2 = clone;
        const uint32_t color = field<uint32_t>(gptr<void>(s1), 0u);
        const uint32_t right = field<uint32_t>(gptr<void>(s1), 0xCu);
        field<uint32_t>(gptr<void>(clone), 0u) = color;
        if (right != 0u)
            field<uint32_t>(gptr<void>(clone), 0xCu) = Game_CopyTaskGroupTree_C06118(a0, gptr<void>(right), gptr<void>(clone)).addr;
        s1 = field<uint32_t>(gptr<void>(s1), 8u);
    }
    return gptr<void>(top);
}
GA2_END_DISC_NS

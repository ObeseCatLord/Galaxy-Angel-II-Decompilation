// t73, common: the key comparison of two records (C00985) and the removal of the nodes with a given value from a
// circular list with a sentinel (C06160).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x139d30, mugen-1 0x13a8a8, mugen-2 0x13a558, eigou-1 0x13aa08, eigou-2 0x13b5c0; cluster C00985
// descriptive name (gap range qcol_to_scene_omake, neighbour of Common_GetImagePixel_C00982): compares two records by the signed
// word at +4 and then by the signed word at +8; returns -1 when the first record is smaller, 1 when it is larger and 0 when
// both words are equal. The listing shows only this entry routine of the gap range (the epilogue after the last visible
// MOVN is the plain JR RA).
int32_t Common_CompareRecordWords_C00985(gptr<void> a, gptr<void> b)
{
    const int32_t a4 = field<int32_t>(a, 4);
    const int32_t b4 = field<int32_t>(b, 4);
    const bool b4Below = b4 < a4;
    const bool a4Below = a4 < b4;
    if (a4Below)
        return -1;
    if (b4Below)
        return 1;
    const int32_t a8 = field<int32_t>(a, 8);
    const int32_t b8 = field<int32_t>(b, 8);
    const int32_t larger = b8 < a8 ? 1 : 0;
    const bool smaller = a8 < b8;
    return smaller ? -1 : larger;
}

// orig zettai 0x281b70, mugen-1 0x29d6d0, mugen-2 0x283630, eigou-1 0x2aa450, eigou-2 0x29e750; cluster C06160
// descriptive name (alloc tag string common/repalloc.h, line 0x86): removes from the circular list `list` (the sentinel node is the
// word at +4; a node has next at +0, previous at +4 and its value at +8) every node whose value equals the word at *key. Each
// such node is unlinked (previous->next = next, next->previous = previous) and released through C00024 on the default heap
// (file common/repalloc.h, line 0x86). The next node is read before the release.
void Common_ListRemoveEqualWord_C06160(gptr<void> list, gptr<const uint32_t> key)
{
    const uint32_t sentinel = field<uint32_t>(list, 4);
    uint32_t current = field<uint32_t>(gptr<void>(sentinel), 0);
    while (current != sentinel)
    {
        const uint32_t next = field<uint32_t>(gptr<void>(current), 0);
        const uint32_t wanted = *key;
        if (field<uint32_t>(gptr<void>(current), 8) == wanted)
        {
            const uint32_t following = field<uint32_t>(gptr<void>(current), 0);
            const uint32_t previous = field<uint32_t>(gptr<void>(current), 4);
            field<uint32_t>(gptr<void>(previous), 0) = following;
            field<uint32_t>(gptr<void>(following), 4) = previous;
            C00024(gptr<void>(kData_Heap_Default), gptr<void>(current), kData_File_Repalloc_2d9ed0, 0x86u);
        }
        current = next;
    }
}
GA2_END_DISC_NS

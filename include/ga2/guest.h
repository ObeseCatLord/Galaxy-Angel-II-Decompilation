#pragma once
// Guest memory as the decompiled source sees it: typed 32-bit pointers into the 32 MB image, with the PS2 layout.
//
//   ga2::gptr<T> p;            p->field                 RAM only (one add; checked in debug builds)
//   ga2::load<T>(address)      ga2::store<T>(address, v) any address, scratchpad and hardware through the slow path
//
// Structures keep the original layout: every documented offset gets a GA2_ASSERT_OFFSET, the total a GA2_ASSERT_SIZE.
// Fields are the original widths (int32_t, uint32_t, float; guest pointers are gptr<T>, 4 bytes). The compile flags
// (cmake/attach.cmake) are the ones the layout and the float behaviour depend on: -fno-strict-aliasing -fwrapv
// -ffp-contract=off -fno-fast-math -fsigned-char.
#include "runtime/ga2_abi.h"

#include <cstddef>

#define GA2_ASSERT_OFFSET(Type, member, offset) \
    static_assert(offsetof(Type, member) == (offset), #Type "::" #member " is not at " #offset)
#define GA2_ASSERT_SIZE(Type, size) static_assert(sizeof(Type) == (size), "sizeof(" #Type ") is not " #size)

// A comment on every function names where it came from:  // orig zettai 0x00123dc0, eigou-1 0x0012a4f0; cluster 1234

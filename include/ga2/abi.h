#pragma once
// The calling-convention vocabulary of the decompiled source. The mechanism (call-in thunks, call-out stubs, the
// registry) is host code in runtime/ga2_abi.h; this header is what game source writes.
//
// The types of a signature (db/names.tsv) are exactly these, because they are the ones whose passing rule was measured
// on the recompiled program: integers up to 64 bits, f32, and typed 32-bit guest pointers. There is no bool (the
// original passes it as an integer of unknown width: write u8 and test it), no f64, no 128-bit type and no structure
// by value; thunkgen rejects them.
//
//   a0-a3, t0-t3      integer and pointer arguments, in order (the first eight)
//   f12-f19           f32 arguments, in order (the first eight); counted separately from the integers
//   entry sp + 0, ... the rest, one 8-byte slot each, in argument order
//   v0 / f0           result (32-bit values sign-extended to 64 bits)
//
// Calling into code that is still recompiled needs no special syntax: the generated header declares every named
// function, and for the ones that are not decompiled yet its body is a call-out stub. Calling through an address
// (a vtable slot, a stored function pointer) is ga2::call<Signature>(address, args...).
#include "ga2/guest.h"

namespace ga2
{
    using i8 = int8_t;
    using u8 = uint8_t;
    using i16 = int16_t;
    using u16 = uint16_t;
    using i32 = int32_t;
    using u32 = uint32_t;
    using i64 = int64_t;
    using u64 = uint64_t;
    using f32 = float;
}

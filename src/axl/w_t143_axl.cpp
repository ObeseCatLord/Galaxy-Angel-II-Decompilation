// t143, axl: the hash bucket entry taker C04469 and the view row builder C04744. Names are descriptive.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t143.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"
#include "../common/w_t114_frame.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t sext(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
    void saveFloat(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }
}

// orig zettai 0x21b710, mugen-1 0x2351d0, mugen-2 0x21d1c0, eigou-1 0x241ed0, eigou-2 0x236240; cluster C04469
// descriptive name: finds the entry of a chained hash table `table` (word +0: object whose vtable word +0 is the equality function
// (a, b) and +4 the hash function; +4: bucket count, +8: used count, +0xC: bucket array) for the key word *keyPtr. The bucket is
// hash(*keyPtr) % bucket count (unsigned 32 bit); entries are chained through +0xC with the key at +4 and the value at +8. Entries
// whose key equals `marker` (the whole register against the sign-extended key) are skipped; a key equal to *keyPtr (word compare)
// or that the equality function accepts (result 0) is taken: the used count is decremented, *keyPtr = the entry's key, *outValue
// (when outValue is not zero) = the entry's value, and the entry's key and value are set to `marker`; returns 1. Otherwise 0 (an
// empty bucket also clears *outValue when non-zero). A zero bucket count takes the original's `break 7` (UNVERIFIED: not tested).
// Frame 0x30: s0..s4 at +0..+0x20, ra at +0x28.
int32_t Axl_HashTakeEntry_C04469(gptr<void> table, gptr<int32_t> keyPtr, uint64_t outValue, uint64_t marker)
{
    constexpr uint32_t kTrapBranch = 0x44; // BEQL at 0x21b754 (entry 0x21b710)
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kRa);
    const uint32_t vtable = field<uint32_t>(table, 0);
    const uint32_t hashFn = at<uint32_t>(vtable + 4u);
    const uint64_t hashed = ::ga2::call<uint64_t(int32_t)>(hashFn, at<int32_t>(keyPtr.addr));
    const uint32_t dividend = static_cast<uint32_t>(hashed);
    const uint32_t buckets = field<uint32_t>(table, 4);
    uint32_t remainder;
    if (buckets == 0u)
    {
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            // UNVERIFIED: the zero bucket count has not been exercised by the tests (they run without a trap).
            ctx->lo = sext(-1);
            ctx->hi = sext(static_cast<int32_t>(dividend));
            const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
            ctx->branch_pc = kAddr_Axl_HashTakeEntry_C04469 + kTrapBranch;
            ctx->pc = kAddr_Axl_HashTakeEntry_C04469 + kTrapBranch + 4u;
            ctx->in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->in_delay_slot = false;
            ctx->pc = savedPc;
        }
        remainder = dividend; // divu by zero: HI = the dividend
    }
    else
        remainder = dividend % buckets;
    const uint32_t array = field<uint32_t>(table, 0xC);
    uint32_t entry = at<uint32_t>((remainder << 2) + array);
    if (entry == 0u)
    {
        if (outValue != 0u)
            at<uint32_t>(static_cast<uint32_t>(outValue)) = 0u;
        return 0;
    }
    int32_t key = at<int32_t>(entry + 4u);
    for (;;)
    {
        bool take;
        if (sext(key) == marker)
            take = false;
        else
        {
            const int32_t wanted = at<int32_t>(keyPtr.addr);
            if (key == wanted)
                take = true;
            else
            {
                const uint32_t equalFn = at<uint32_t>(field<uint32_t>(table, 0));
                const uint64_t answer = ::ga2::call<uint64_t(int32_t, int32_t)>(equalFn, key, wanted);
                take = answer == 0u;
            }
        }
        if (take)
        {
            field<int32_t>(table, 8) = field<int32_t>(table, 8) - 1;
            at<int32_t>(keyPtr.addr) = at<int32_t>(entry + 4u);
            if (outValue != 0u)
                at<uint32_t>(static_cast<uint32_t>(outValue)) = at<uint32_t>(entry + 8u);
            at<uint32_t>(entry + 4u) = static_cast<uint32_t>(marker);
            at<uint32_t>(entry + 8u) = static_cast<uint32_t>(marker);
            return 1;
        }
        entry = at<uint32_t>(entry + 0xCu);
        if (entry == 0u)
            return 0;
        key = at<int32_t>(entry + 4u);
    }
}

// orig zettai 0x230490, mugen-1 0x249ef0, mugen-2 0x231f40, eigou-1 0x256bf0, eigou-2 0x24af60; cluster C04744
// descriptive name: builds the two view row sets of the object `src` from the angles a, b (f12, f13) over the distance c (f14)
// with the remaining floats d, e (f15, f16): with r1 = atan2(a * 0.5, c), r2 = atan2(b * 0.5, c) it calls
// Axl_BuildViewRows6_C04749(rows, src, r1, r2, d, e) and with r3 = atan2(a, c), r4 = atan2(b, c) it tail-jumps to
// Axl_BuildViewRows5_C04750(rows + 0x60, src, r3, r4, d) (f15 is passed along unread). `rows` is the object at kData_Obj_C04744_Rows_t143.
// Frame 0x50: s0, s1, ra at +0, +8, +0x10 and the caller's f20..f26 at +0x18..+0x48; it is popped before the tail jump.
void Axl_BuildViewRowsFromAngles_C04744(gptr<void> src, float a, float b, float c, float d, float e)
{
    float r1, r2, r3, r4;
    {
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        saveFloat(frame, 0x18, 20);
        saveFloat(frame, 0x20, 21);
        saveFloat(frame, 0x28, 22);
        saveFloat(frame, 0x30, 23);
        saveFloat(frame, 0x38, 24);
        saveFloat(frame, 0x40, 25);
        saveFloat(frame, 0x48, 26);
        const float half = ::ga2::floatFromBits(0x3F000000u);
        r1 = Libc_Atan2fWrapper_C05484(a * half, c);
        r2 = Libc_Atan2fWrapper_C05484(b * half, c);
        Axl_BuildViewRows6_C04749(gptr<void>(kData_Obj_C04744_Rows_t143), src, r1, r2, d, e);
        r3 = Libc_Atan2fWrapper_C05484(a, c);
        r4 = Libc_Atan2fWrapper_C05484(b, c);
    }
    Axl_BuildViewRows5_C04750(gptr<void>(kData_Obj_C04744_Rows_t143 + 0x60u), src, r3, r4, d);
}

GA2_END_DISC_NS

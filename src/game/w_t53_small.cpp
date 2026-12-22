// Small functions of the game proper (wave t53): a record picked by index from a vector of 0x18 byte records, the four-entry
// reference refresh around a rotating index, a stream seek by a ratio, and the idx integer list reader. Names are descriptive
// (no symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t53.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;

    // lw into a 64-bit register: the sign-extended word
    inline uint64_t sext(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // `div` of the listing: the code tests the divisor (`beql a0, zero` with `break 0, 7` in the slot) and goes on after the trap
    // with the R5900 result of a division by zero (LO = 1 for a negative dividend, else -1); the quotient of the most negative
    // dividend by -1 is the dividend.
    int32_t divideOrTrap(int32_t dividend, int32_t divisor, uint32_t trapBranch)
    {
        if (divisor == 0)
        {
            if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
            {
                // UNVERIFIED: the zero divisor has not been exercised by the tests (they run without a runtime). The break comes
                // before the `div` in the listing (the delay slot of the divisor test), so the handler sees the old LO and HI.
                const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
                ctx->branch_pc = trapBranch;
                ctx->pc = trapBranch + 4u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->pc = savedPc;
                ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
                ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
            }
            return dividend < 0 ? 1 : -1;
        }
        if (divisor == -1 && dividend == INT32_MIN)
            return dividend;
        return dividend / divisor;
    }
#endif
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x00169888, mugen-1 0x001742b8, mugen-2 0x0016b328, eigou-2 0x00174dd8; cluster C06829
// The vector at +4 (begin +8, end +0xc) holds 0x18 byte records; the count is (end - begin) >> 3 times 0xAAAAAAAB (the exact
// division by three). A negative index or one not below the count (signed, 64 bit) gives 0; else Game_PickWeightedRecord6826 is
// tail called on the record index (begin + 0x18 * index) with sel, out and ring unchanged.
gptr<void> Game_PickWeightedRecordByIndex_C06829(gptr<void> self, int64_t index, uint64_t sel, gptr<uint32_t> out, uint64_t ring)
{
    const uint32_t begin = field<uint32_t>(self, 8);
    const uint32_t end = field<uint32_t>(self, 0xC);
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3) * 0xAAAAAAABu);
    if (index < 0)
        return gptr<void>(0u);
    if (!(index < static_cast<int64_t>(count)))
        return gptr<void>(0u);
    const uint32_t i = static_cast<uint32_t>(index);
    const uint32_t rec = begin + ((((i << 1) + i)) << 3);
    return Game_PickWeightedRecord6826(gptr<void>(rec), sel, out, ring);
}
#endif

// orig zettai 0x001580e8, mugen-1 0x0015e538, mugen-2 0x00159b80, eigou-1 0x00160598, eigou-2 0x0015ef68; cluster C01510
// The word +0x74 is a rotating index (0..3) that steps to the next higher (flag non-zero) or lower (flag zero) value modulo four
// (C remainder of the signed sum) until the bit of the mask word +0x70 it names is set, at most four steps; every step stores
// the index. Then for each of the four objects at +0x54 + 4 k (non-null ones) Common_ReplaceReference_C00617(word +0x48, object,
// value) is called with the word +0x68 for k equal to the index and the word +0x64 for the others. Returns 0 (the v0 of the
// last compare).
int32_t Game_RotateIndexAndReplaceRefs_C01510(gptr<void> self, uint64_t flag)
{
    int32_t tries = 0;
    for (;;)
    {
        const uint32_t cur = field<uint32_t>(self, 0x74);
        const uint32_t mask = field<uint32_t>(self, 0x70);
        uint32_t next, wide;
        if (flag == 0)
        {
            next = cur + 3u;
            wide = cur + 6u;
        }
        else
        {
            next = cur + 1u;
            wide = cur + 4u;
        }
        const uint32_t pick = static_cast<int32_t>(next) < 0 ? wide : next;
        const uint32_t rounded = static_cast<uint32_t>(static_cast<int32_t>(pick) >> 2) << 2;
        const uint32_t index = next - rounded;
        const uint32_t bit = 1u << (index & 31u);
        field<uint32_t>(self, 0x74) = index;
        if ((bit & mask) != 0u)
            break;
        ++tries;
        if (!(tries < 4))
            break;
    }
    for (int32_t k = 0; k < 4; ++k)
    {
        const uint32_t obj = field<uint32_t>(self, 0x54u + 4u * static_cast<uint32_t>(k));
        if (obj != 0u)
        {
            const uint32_t a0 = field<uint32_t>(self, 0x48);
            const uint32_t value = field<int32_t>(self, 0x74) == k ? field<uint32_t>(self, 0x68) : field<uint32_t>(self, 0x64);
            (void)Common_ReplaceReference_C00617(sext(a0), sext(obj), sext(value));
        }
    }
    return 0;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bfcc0, eigou-2 0x001c0858; cluster C07309
// The bytes b0 = Common_GetIndexedByte2(self, 0) and b1 = (self, 1). The entry is the holder's table word (Game_GetTableWord178)
// of b0, or of the word +0x554 when b0 is negative (none when that is not positive). With the words +0x3bc non-zero and +0x204
// positive, the ratio 100 * word +0x21c / word +0x218 (signed 32-bit, divisor zero traps) that is not below b1 (signed) makes
// the function seek self to its table word 0 (Common_SeekStream(self, Common_GetTableWord(self, 0))). Returns 0.
uint32_t Game_SeekStreamIfPercentAtLeastByte_C07309(gptr<void> self)
{
    constexpr uint32_t kTrapBranch = 0x98; // the beql of the divisor test, from the function start
    const int32_t b0 = Common_GetIndexedByte2(self, 0u);
    const int32_t b1 = Common_GetIndexedByte2(self, 1u);
    const gptr<void> holder(at<uint32_t>(kData_GameHolder_t53));
    int32_t idx = b0;
    if (b0 < 0)
    {
        idx = field<int32_t>(holder, 0x554);
        if (idx <= 0)
            return 0u;
    }
    const uint32_t entry = Game_GetTableWord178(holder, idx);
    if (entry == 0u)
        return 0u;
    const gptr<void> e(entry);
    if (field<int32_t>(e, 0x3BC) == 0)
        return 0u;
    if (field<int32_t>(e, 0x204) <= 0)
        return 0u;
    const uint32_t v1 = field<uint32_t>(e, 0x21C);
    const int32_t divisor = field<int32_t>(e, 0x218);
    const uint32_t scaled = (((v1 << 1) + v1) << 3);
    const int32_t dividend = static_cast<int32_t>((scaled + v1) << 2);
    const int32_t quotient = divideOrTrap(dividend, divisor, kAddr_Game_SeekStreamIfPercentAtLeastByte_C07309 + kTrapBranch);
    if (quotient < b1)
        return 0u;
    const gptr<uint32_t> s(self.addr);
    Common_SeekStream(s, static_cast<int32_t>(Common_GetTableWord(s, 0)));
    return 0u;
}
#endif

// orig zettai 0x0013c370, mugen-1 0x0013d458, mugen-2 0x0013cf08, eigou-1 0x0013d128, eigou-2 0x0013e2e0; cluster C01015
// Reads the ints of the keys 0 .. count - 1 of the selected section (CIdxRead_GetIntFromIdx with the default 0) into a new
// buffer (C00061, 4 bytes per key) and keeps the non-negative ones in order; *outCount is the number kept and the buffer is
// returned. With none kept the buffer is released (C00062, unless the allocation gave 0), the count is stored as 0 and 0 is
// returned; with no keys (count <= 0) *outCount = count and 0 is returned.
gptr<int32_t> Game_ReadIdxNonNegativeInts_C01015(gptr<CIdxRead> self, gptr<int32_t> outCount)
{
    const int32_t keyCount = CIdxRead_GetKeyCount(self);
    if (keyCount <= 0)
    {
        field<int32_t>(outCount, 0) = keyCount;
        return gptr<int32_t>(0u);
    }
    const uint32_t bytes = static_cast<uint32_t>(keyCount) << 2;
    const gptr<int32_t> buffer(C00061(sext(bytes)).addr);
    uint32_t cursor = buffer.addr;
    int32_t index = 0;
    int32_t kept = 0;
    do
    {
        const int32_t id = index;
        index = index + 1;
        const int32_t value = CIdxRead_GetIntFromIdx(self, id, 0);
        if (value >= 0)
        {
            field<int32_t>(gptr<void>(cursor), 0) = value;
            cursor += 4u;
            kept = kept + 1;
        }
    } while (index < keyCount);
    if (kept != 0)
    {
        field<int32_t>(outCount, 0) = kept;
        return buffer;
    }
    if (buffer.addr != 0u) // UNVERIFIED: the allocation giving 0 is not exercised by the tests
        (void)C00062(gptr<void>(buffer.addr));
    field<int32_t>(outCount, 0) = 0;
    return gptr<int32_t>(0u);
}
GA2_END_DISC_NS

// t100, common: the constructor of the table object that holds three vectors of 0x1000 words (names "RA:HandleUSER",
// "RA:HandleMAGIC", "RA:HandleFREE"; file string "common/repalloc.h"), C00077. The name is descriptive (no symbols); the program's
// strings give the allocation names; every per-disc number comes from the disc's listing (only the data addresses and the call targets differ).
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include "ga2/data_addr_wave_t100b.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // sltiu v0, (sra of a 32 bit difference), 0x1000: the immediate is compared unsigned against the sign extended word.
    inline bool belowWordLimit(uint32_t difference)
    {
        const int32_t words = static_cast<int32_t>(difference) >> 2;
        return static_cast<uint64_t>(static_cast<int64_t>(words)) < 0x1000u;
    }
}

// orig zettai 0x00104ae0, mugen-1 0x00104b40, mugen-2 0x00104b68, eigou-1 0x00104b40, eigou-2 0x00104b40; cluster C00077
// descriptive name (strings "RA:HandleUSER" / "RA:HandleMAGIC" / "RA:HandleFREE" and "common/repalloc.h", read from the pointer words
// and the file operand of the allocation calls): three vectors (begin +4 / end +8 / capacity +0xC at +0, +0x10 and +0x20 of self) are
// cleared; the first gets a 0x4000 byte buffer from the default heap (Libc_memmove(buffer, 0, 0) then a release of the word +4 that the
// clearing just emptied), the second and third reallocate theirs when fewer than 0x1000 words are held, copying the old words and
// releasing the old buffer. Then 256 records of 12 bytes from +0x30 are cleared, the three words +0x1430 are cleared, the
// Common_ClearWordsC4And8 and Game_ResizeTaskGroupVector_C00131(.., 0x40) run on +0x143C and 256 words from +0xC30 are cleared and 256
// words from +0x1030 are set to 1.0f. The listing leaves v0 as a scratch pointer; the result is void.
// UNVERIFIED: the two release calls of the first vector and the branch past the reallocation of the second and third (the words they
// test have just been cleared by the function, so the harness never takes them).
void Common_InitRaHandleTables_C00077(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x90u);
    for (unsigned i=0; i<8; ++i)
        w114::save(frame,0x40u+8u*i,16u+i);
    w114::save(frame,0x80u,30u);
    w114::save(frame,0x88u,31u);
    const uint32_t s4 = self.addr;
    const uint32_t s2 = s4 + 0x10u;
    const uint32_t s5 = s4 + 0x20u;
    const gptr<void> heap(kData_Heap_C00077);
    const gptr<const char> file(kData_Str_File_C00077);
    const uint32_t fileWord = kData_Str_File_C00077;
    constexpr uint32_t kFp = 0x4000u;

    at<uint32_t>(s2 + 4u) = 0u;
    at<uint32_t>(s2 + 8u) = 0u;
    at<uint32_t>(s2 + 0xCu) = 0u;
    uint32_t name = at<uint32_t>(kData_Words_RaNames_C00077);
    at<uint32_t>(s4 + 4u) = 0u;
    at<uint32_t>(s4 + 8u) = 0u;
    at<uint32_t>(s4 + 0xCu) = 0u;
    at<uint32_t>(s5 + 4u) = 0u;
    at<uint32_t>(s5 + 8u) = 0u;
    at<uint32_t>(s5 + 0xCu) = 0u; // the delay slot of the call
    uint32_t s0 = C00022(heap, kFp, 0x10u, gptr<const char>(name), file, 0x7Bu).addr;
    at<uint32_t>(frame.addr()+0x30u) = s0;
    (void)Libc_memmove(gptr<void>(s0), gptr<const void>(0u), 0u);
    uint32_t a1 = at<uint32_t>(s4 + 4u);
    at<uint32_t>(frame.addr()+0x30u) = a1;
    if (a1 != 0u)
        (void)C00024(heap, gptr<void>(a1), fileWord, 0x86u);
    uint32_t s3 = at<uint32_t>(s2 + 4u);
    uint32_t v0 = at<uint32_t>(s2 + 0xCu);
    at<uint32_t>(s4 + 0xCu) = s0 + kFp;
    v0 = v0 - s3;
    at<uint32_t>(s4 + 4u) = s0;
    at<uint32_t>(s4 + 8u) = s0; // the delay slot of the branch
    if (belowWordLimit(v0))
    {
        s0 = at<uint32_t>(s2 + 8u);
        name = at<uint32_t>(kData_Words_RaNames_C00077 + 4u);
        uint32_t s1 = C00022(heap, kFp, 0x10u, gptr<const char>(name), file, 0x7Bu).addr;
        const uint32_t bytes = s0 - s3;
        at<uint32_t>(frame.addr()+0x34u) = s1;
        (void)Libc_memmove(gptr<void>(s1), gptr<const void>(s3), bytes);
        const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(bytes) >> 2);
        a1 = at<uint32_t>(s2 + 4u);
        at<uint32_t>(frame.addr()+0x34u) = a1;
        if (a1 != 0u)
            (void)C00024(heap, gptr<void>(a1), fileWord, 0x86u);
        at<uint32_t>(s2 + 0xCu) = s1 + kFp;
        at<uint32_t>(s2 + 8u) = s1 + (count << 2);
        at<uint32_t>(s2 + 4u) = s1;
    }
    s3 = at<uint32_t>(s5 + 4u); // the original keeps it in s2
    v0 = at<uint32_t>(s5 + 0xCu) - s3;
    if (belowWordLimit(v0))
    {
        name = at<uint32_t>(kData_Words_RaNames_C00077 + 8u);
        s0 = at<uint32_t>(s5 + 8u);
        uint32_t s1 = C00022(heap, kFp, 0x10u, gptr<const char>(name), file, 0x7Bu).addr;
        const uint32_t bytes = s0 - s3;
        at<uint32_t>(frame.addr()+0x34u) = s1;
        (void)Libc_memmove(gptr<void>(s1), gptr<const void>(s3), bytes);
        const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(bytes) >> 2);
        a1 = at<uint32_t>(s5 + 4u);
        at<uint32_t>(frame.addr()+0x34u) = a1;
        if (a1 != 0u)
            (void)C00024(heap, gptr<void>(a1), fileWord, 0x86u);
        at<uint32_t>(s5 + 0xCu) = s1 + kFp;
        at<uint32_t>(s5 + 8u) = s1 + (count << 2);
        at<uint32_t>(s5 + 4u) = s1;
    }
    for (uint32_t record = 0; record < 256u; ++record)
    {
        const uint32_t p = s4 + 0x30u + 0xCu * record;
        at<uint32_t>(p) = 0u;
        at<uint32_t>(p + 4u) = 0u;
        at<uint32_t>(p + 8u) = 0u;
    }
    at<uint32_t>(s4 + 0x1430u + 8u) = 0u;
    at<uint32_t>(s4 + 0x1430u) = 0u;
    at<uint32_t>(s4 + 0x1430u + 4u) = 0u; // the delay slot of the call
    Common_ClearWordsC4And8(gptr<void>(s4 + 0x143Cu));
    // The resize and its heap calls spill the constructor's live registers.
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t live[] = {s4+0x143cu, at<uint32_t>(s5+4u), s3, heap.addr, s4, s5, fileWord, fileWord};
    for (unsigned i=0; i<8; ++i)
        ::ga2::abi::setScalarReg(ctx->r[16u+i],live[i]);
    ::ga2::abi::setScalarReg(ctx->r[30],kFp);
    ::ga2::abi::setScalarReg(ctx->r[31],kAddr_Common_InitRaHandleTables_C00077+0x25cu);
    Game_ResizeTaskGroupVector_C00131(gptr<void>(s4 + 0x143Cu), 0x40u);
    for (unsigned i=0; i<8; ++i)
        ::ga2::abi::setScalarReg(ctx->r[16u+i],at<uint64_t>(frame.addr()+0x40u+8u*i));
    ::ga2::abi::setScalarReg(ctx->r[30],at<uint64_t>(frame.addr()+0x80u));
    ::ga2::abi::setScalarReg(ctx->r[31],at<uint64_t>(frame.addr()+0x88u));
    for (uint32_t k = 0; k < 256u; ++k)
    {
        at<uint32_t>(s4 + 0xC30u + 4u * k) = 0u;
        at<uint32_t>(s4 + 0x1030u + 4u * k) = 0x3F800000u; // 1.0f
    }
}
GA2_END_DISC_NS

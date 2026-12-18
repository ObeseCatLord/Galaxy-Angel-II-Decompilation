// SDK-area functions of wave t88: the libcdvd interrupt callback C05198 and cdvd_exit C05201 (state words and the four semaphores of
// the cdvd layer), the libmpeg image clamp _copyRefImage C05310 and the state clearing C06029. SDK names are symbol database matches
// where the dossiers give one; the others are descriptive. Per-disc data addresses are the t88 data header's (checked against each
// listing).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t88.h"
#include "ga2/field.h"
#include "ps2_runtime_macros.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // LQ / SQ ignore the low four bits of the address.
    __m128i loadQuad(uint32_t address)
    {
        __m128i value;
        std::memcpy(&value, &at<uint8_t>(address & ~0xFu), 16);
        return value;
    }
    void storeQuad(uint32_t address, __m128i value)
    {
        std::memcpy(&at<uint8_t>(address & ~0xFu), &value, 16);
    }
}

// orig zettai 0x0027acf8, mugen-1 0x002968f8, mugen-2 0x0027c7b8, eigou-1 0x002a3678, eigou-2 0x00297978; cluster C06029
// Clears the two words kData_Word_2d3590_t88 / kData_Word_2d3594_t88 (in that order) and ends with a tail jump to Libc_memset that
// clears the 0x200 bytes at kData_Buf_836508_t88; the result is memset's (the destination). (The dossier's size of 164 bytes and
// its DIntr / EIntr callees belong to the function that follows at +0x28; the listing here is nine instructions.) Descriptive name.
gptr<void> Sce_ClearStateWordsAndBuffer_C06029()
{
    at<uint32_t>(kData_Word_2d3590_t88) = 0u;
    at<uint32_t>(kData_Word_2d3594_t88) = 0u;
    return Libc_memset(gptr<void>(kData_Buf_836508_t88), 0, 0x200u);
}

// orig zettai 0x0024b8b8, mugen-1 0x002654b8, mugen-2 0x0024d368, eigou-1 0x00272230, eigou-2 0x00266528; cluster C05198
// A libcdvd callback that runs in interrupt context (it signals semaphores with iSignalSema); it sits beside cdvd_exit C05201 and
// uses the same words. The word at *event goes to kData_Word_2cfde0_t88 and to kData_Word_2cfde4_t88. When it is 0xb the flag word
// kData_Word_2cfdb4_t88 is cleared; otherwise the semaphore of kData_Word_2cfda8_t88 is signaled and, when both enable words
// (kData_Word_2cfd94_t88 and kData_Word_825a40_t88) are nonzero, the semaphore of kData_Word_2cfda0_t88 as well, else the flag is
// cleared. The state word ends 0. The semaphore ids are LW results (sign-extended). Descriptive name.
void Sce_CdvdIntrCallback_C05198(gptr<const void> event)
{
    const uint32_t code = field<uint32_t>(event, 0);
    at<uint32_t>(kData_Word_2cfde0_t88) = code;
    at<uint32_t>(kData_Word_2cfde4_t88) = at<uint32_t>(kData_Word_2cfde0_t88);
    if (at<uint32_t>(kData_Word_2cfde0_t88) == 0xBu)
    {
        at<uint32_t>(kData_Word_2cfde0_t88) = 0u;
        at<uint32_t>(kData_Word_2cfdb4_t88) = 0u;
        return;
    }
    (void)iSignalSema(widen(at<uint32_t>(kData_Word_2cfda8_t88)));
    if (at<uint32_t>(kData_Word_2cfd94_t88) != 0u && at<uint32_t>(kData_Word_825a40_t88) != 0u)
        (void)iSignalSema(widen(at<uint32_t>(kData_Word_2cfda0_t88)));
    else
        at<uint32_t>(kData_Word_2cfdb4_t88) = 0u;
    at<uint32_t>(kData_Word_2cfde0_t88) = 0u;
}

// orig zettai 0x0024bc68, mugen-1 0x00265868, mugen-2 0x0024d718, eigou-1 0x002725e0, eigou-2 0x002668d8; cluster C05201
// cdvd_exit (SDK symbol database match): with the enable word kData_Word_2cfd94_t88 nonzero, the state word kData_Word_2cfde0_t88
// becomes -1 and the semaphore of kData_Word_2cfda0_t88 is signaled; then the semaphores of kData_Word_2cfda8_t88,
// kData_Word_2cfdac_t88, kData_Word_2cfdb0_t88 and kData_Word_2cfda0_t88 are deleted (ids re-read, LW sign-extended). With
// interrupts disabled around it (DIntr's result is kept), Common_C05855 (sceSifRemoveCmdHandler) is called with 0xffffffff80000012,
// and EIntr runs when DIntr reported them enabled (the original ends with a tail jump to it).
void Sce_cdvd_exit_C05201()
{
    if (at<uint32_t>(kData_Word_2cfd94_t88) != 0u)
    {
        at<uint32_t>(kData_Word_2cfde0_t88) = 0xFFFFFFFFu;
        (void)SignalSema(widen(at<uint32_t>(kData_Word_2cfda0_t88)));
    }
    (void)DeleteSema(widen(at<uint32_t>(kData_Word_2cfda8_t88)));
    (void)DeleteSema(widen(at<uint32_t>(kData_Word_2cfdac_t88)));
    (void)DeleteSema(widen(at<uint32_t>(kData_Word_2cfdb0_t88)));
    (void)DeleteSema(widen(at<uint32_t>(kData_Word_2cfda0_t88)));
    const int32_t enabled = DIntr();
    Common_C05855(static_cast<int32_t>(0x80000012u));
    if (enabled != 0)
        (void)EIntr();
}

// orig zettai 0x002561d8, mugen-1 0x0026fdd8, mugen-2 0x00257c88, eigou-1 0x0027cb58, eigou-2 0x00270e48; cluster C05310
// _copyRefImage (SDK symbol database match, libmpeg): clamps 6 x 64 halfwords of src (signed halfwords, 0x80 bytes per turn, read with
// LQ) to 0..255 (pminh against the 16 byte mask at entry + 0xa8, which holds 0x00ff in every halfword, then pmaxh against zero) and
// packs their low bytes (ppacb, the odd register of a pair in the upper half) into 0x40 bytes of dst per turn (SQ). All eight source
// quadwords are read before the four stores of a turn. Returns 0 (the loop counter). The mask is read from the guest memory, as
// the original does (the address is a per-disc code offset).
int32_t Sce_copyRefImage_C05310(gptr<void> dst, gptr<const void> src)
{
    const __m128i limit = loadQuad(kAddr_Sce_copyRefImage_C05310 + 0xA8u);
    const __m128i zero = _mm_setzero_si128();
    uint32_t out = dst.addr;
    uint32_t in = src.addr;
    int32_t counter = 0x18;
    do
    {
        __m128i t0 = loadQuad(in);
        counter = counter - 4;
        const uint32_t base = in;
        in = in + 0x80u;
        __m128i t1 = loadQuad(base + 0x10u);
        __m128i t2 = loadQuad(base + 0x20u);
        __m128i t3 = loadQuad(base + 0x30u);
        __m128i t4 = loadQuad(base + 0x40u);
        __m128i t5 = loadQuad(base + 0x50u);
        __m128i t6 = loadQuad(base + 0x60u);
        __m128i t7 = loadQuad(base + 0x70u);
        t0 = PS2_PMAXH(PS2_PMINH(t0, limit), zero);
        t1 = PS2_PMAXH(PS2_PMINH(t1, limit), zero);
        t1 = PS2_PPACB(t1, t0);
        t2 = PS2_PMAXH(PS2_PMINH(t2, limit), zero);
        t3 = PS2_PMAXH(PS2_PMINH(t3, limit), zero);
        t3 = PS2_PPACB(t3, t2);
        t4 = PS2_PMAXH(PS2_PMINH(t4, limit), zero);
        t5 = PS2_PMAXH(PS2_PMINH(t5, limit), zero);
        t5 = PS2_PPACB(t5, t4);
        t6 = PS2_PMAXH(PS2_PMINH(t6, limit), zero);
        t7 = PS2_PMAXH(PS2_PMINH(t7, limit), zero);
        t7 = PS2_PPACB(t7, t6);
        storeQuad(out, t1);
        storeQuad(out + 0x10u, t3);
        storeQuad(out + 0x20u, t5);
        storeQuad(out + 0x30u, t7);
        out = out + 0x40u;
    } while (counter != 0);
    return 0;
}
GA2_END_DISC_NS

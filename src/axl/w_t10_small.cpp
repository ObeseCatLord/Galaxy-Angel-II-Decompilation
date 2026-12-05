// Small Axl library functions of wave t10: an arithmetic leaf, two accessors of the 0x2cf7xx records, a constant, the
// seeding of the global random state, the screen-size words and the stores of cluster 4933. Per-disc data addresses come
// from data_addr_wave_t10.h (and the t6 / n5_c headers for objects they already name), checked against every listing.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t10.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0022e878, mugen-1 0x002482d0, mugen-2 0x00230328, eigou-1 0x00254fd0, eigou-2 0x00249340; cluster 4698
// a * 0xb8 + b * 0x80 in wrapping 32 bit arithmetic (a is a0, b is a3; a1 and a2 are not read).
int32_t Axl_ScaledSum_B8_80(int32_t a, uint32_t /*unused1*/, uint32_t /*unused2*/, int32_t b)
{
    const uint32_t ua = static_cast<uint32_t>(a);
    const uint32_t ub = static_cast<uint32_t>(b);
    // the original builds a * 0xb8 as (a*3 << 5) + (a << 6) + (a*3 << 3)
    const uint32_t a3x = (ua << 1) + ua;
    const uint32_t r = (a3x << 5) + (ua << 6) + (a3x << 3);
    return static_cast<int32_t>(r + (ub << 7));
}

// orig zettai 0x002377c0, mugen-1 0x00251220, mugen-2 0x00239270, eigou-1 0x0025df20, eigou-2 0x00252290; cluster 4837
// Stores value in the word at zettai 0x2cf774.
void Axl_SetWord_2cf774(uint32_t value)
{
    at<uint32_t>(kData_Word_2cf774) = value;
}

// orig zettai 0x002377f0, mugen-1 0x00251250, mugen-2 0x002392a0, eigou-1 0x0025df50, eigou-2 0x002522c0; cluster 4838
// Returns the constant 0x3030.
int32_t Axl_Const_3030()
{
    return 0x3030;
}

// orig zettai 0x00234f38, mugen-1 0x0024e998, mugen-2 0x002369e8, eigou-1 0x0025b698, eigou-2 0x0024fa08; cluster 4816
// Seeds the global random generator state (zettai 0x7fd890, the state Axl_NextRandomFromGlobalState uses) with seed.
void Axl_SeedGlobalRandomState(uint32_t seed)
{
    Rng_Init(gptr<uint32_t>(kData_RngState_7fd890), seed);
}

// orig zettai 0x00231da8, mugen-1 0x0024b808, mugen-2 0x00233858, eigou-1 0x00258508, eigou-2 0x0024c878; cluster 4772
// Stores a screen size (w, h) in the words at zettai 0x2cf360 / 0x2cf364 and the offsets (0x800 - w/2) * 16 and
// (0x800 - h/2) * 16 in the words at 0x2cf368 / 0x2cf36c (all four are word stores, the t6 names call the last two Half_).
void Axl_SetScreenSizeWords_2cf360(uint32_t w, uint32_t h)
{
    const uint32_t offX = (0x800u - (w >> 1)) << 4;
    const uint32_t offY = (0x800u - (h >> 1)) << 4;
    at<uint32_t>(kData_Half_2cf368) = offX;
    at<uint32_t>(kData_Half_2cf36c) = offY;
    at<uint32_t>(kData_Word_2cf360) = w;
    at<uint32_t>(kData_Word_2cf364) = h;
}

// orig zettai 0x0023ef50, mugen-1 0x00258b68, mugen-2 0x00240a00, eigou-1 0x00265868, eigou-2 0x00259bd8; cluster 4933
// Fills three static objects with constants (a = zettai 0x7fe0d0, b = a + 0x10, c = a + 0x90): word +0xc of each is
// 0x6c030027 / 0x6c060020 / 0x6c030020, word +0 is 0x10000003 / 0x10000006 / 0x10000003, word +8 is 0x10000000 and word
// +4 is 0; returns 1.
uint32_t Axl_InitWords_7fe0d0()
{
    const uint32_t a = kData_Obj_7fe0d0;
    const uint32_t b = kData_Obj_7fe0e0;
    const uint32_t c = kData_Obj_7fe160;
    at<uint32_t>(a + 0xc) = 0x6c030027u;
    at<uint32_t>(b + 0xc) = 0x6c060020u;
    at<uint32_t>(c + 0xc) = 0x6c030020u;
    at<uint32_t>(b + 0x0) = 0x10000006u;
    at<uint32_t>(c + 0x0) = 0x10000003u;
    at<uint32_t>(c + 0x8) = 0x10000000u;
    at<uint32_t>(a + 0x0) = 0x10000003u;
    at<uint32_t>(a + 0x4) = 0u;
    at<uint32_t>(a + 0x8) = 0x10000000u;
    at<uint32_t>(b + 0x4) = 0u;
    at<uint32_t>(b + 0x8) = 0x10000000u;
    at<uint32_t>(c + 0x4) = 0u;
    return 1u;
}

// orig zettai 0x002379e0, mugen-1 0x00251440, mugen-2 0x00239490, eigou-1 0x0025e140, eigou-2 0x002524b0; cluster 4841
// Claims the single 0x20 byte record `self` (the word at zettai 0x2cf780 holds it once taken): when the word is 0, clears the
// record, stores the word the object Axl_GetObjectPtr names in +0 and that pointer in +4, records self in the word, clears
// the word at zettai 0x7fb7c8 and returns self + 0x20; otherwise returns 0 and changes nothing.
gptr<void> Axl_InitRecord_2cf780(gptr<void> self)
{
    uint32_t &owner = at<uint32_t>(kData_Word_2cf780);
    if (owner != 0u)
        return gptr<void>(0u);
    Libc_memset(self, 0, 0x20u);
    const gptr<void> obj1 = Axl_GetObjectPtr();
    const uint32_t v1 = field<uint32_t>(obj1, 0);
    field<uint32_t>(self, 0) = v1;
    const gptr<void> obj2 = Axl_GetObjectPtr();
    field<uint32_t>(self, 4) = obj2.addr;
    owner = self.addr;
    Axl_ClearWord_7fb7c8();
    return gptr<void>(self.addr + 0x20u);
}
GA2_END_DISC_NS

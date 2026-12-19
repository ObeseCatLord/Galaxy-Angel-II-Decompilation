// t124, game (a): C03348 (release of a table of 0xa0 byte entries) and C02724 (random offset around a model position).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t124.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::bc;
    using vu0::lqc2;
    using vu0::sqc2;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x001d3498, mugen-1 0x001eb6c8, mugen-2 0x001d4f38, eigou-1 0x001f56b8, eigou-2 0x001ec2a8; cluster C03348
// descriptive name (gap range rescache_to_bgmodel, owner game): when the entry count word is nonzero, runs
// Common_RemoveTreeEntryByObjectWrapper_C00431 for every 0xa0 byte entry of the table (tree = word +4 of the owner object
// that the global pointer names, a1 = the entry's word +0x90, both read again for every entry) and clears that word; then
// releases the table and the second block (C00062, each only when its pointer is nonzero) and clears the second pointer, the
// count and one more word. The original never reaches its second "count is zero" test with a zero count (dead branch).
void Game_ReleaseEntryTable_C03348()
{
    const gptr<void> countWord(kData_Word_C03348_Count_t124);
    const gptr<void> tableWord(kData_Ptr_C03348_Table_t124);
    const gptr<void> blockWord(kData_Ptr_C03348_Block_t124);
    if (field<uint32_t>(countWord, 0) != 0u)
    {
        uint32_t index = 0u;
        uint32_t offset = 0u;
        do
        {
            const uint32_t table = field<uint32_t>(tableWord, 0);
            const uint32_t owner = field<uint32_t>(gptr<void>(kData_Ptr_C03348_Owner_t124), 0);
            const uint32_t tree = field<uint32_t>(gptr<void>(owner), 4);
            const uint32_t object = field<uint32_t>(gptr<void>(table + offset), 0x90);
            ++index;
            Common_RemoveTreeEntryByObjectWrapper_C00431(
                gptr<void>(tree), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object))));
            field<uint32_t>(gptr<void>(field<uint32_t>(tableWord, 0) + offset), 0x90) = 0u;
            offset += 0xa0u;
        } while (index < field<uint32_t>(countWord, 0));
        const uint32_t table = field<uint32_t>(tableWord, 0);
        if (table != 0u)
            (void)C00062(gptr<void>(table));
        const uint32_t block = field<uint32_t>(blockWord, 0);
        if (block != 0u)
            (void)C00062(gptr<void>(block));
        field<uint32_t>(blockWord, 0) = 0u;
        field<uint32_t>(countWord, 0) = 0u;
        field<uint32_t>(gptr<void>(kData_Word_C03348_Clear_t124), 0) = 0u;
    }
}

// orig mugen-1 0x001bab28, eigou-1 0x001c0590, eigou-2 0x001bb6c0; cluster C02724
// descriptive name (gap range slg_sys_modelcol_to_rescache, owner game): takes the position of the object that the global
// pointer names (+0x190, a vector) and writes to out (a0) the position plus a random offset: the scale is the float at
// +0x30 of the object's model (word +0x684, +0x764 on eigou-1) when the state word +0x16c is 10 (0x14 on eigou-1), else
// the float at +0x24 of the word +0x20 of the result of the model's virtual function (vtable +0xa8: halfword adjustment,
// word function; jalr through ga2::call); the offset is a row of the four 3 float rows at the table (index = the low two
// bits of Common_RandomNext31) with x and y multiplied by the scale and then by 0.25 and z by the scale only, w = 0,
// transformed by the 4x4 matrix at +0x780 (+0x870 on eigou-1) and added to the position. out + 0x190 is set to 1
// (-1 and the result 0 when the global pointer is null). Returns 1. The original keeps s0 +0x20, s1 +0x28, ra +0x30 and
// f20 +0x38 of a 0x40 byte frame (the vector temporaries are at +0 .. +0x1f).
int32_t Game_RandomOffsetAroundModel_C02724(gptr<void> out)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14u, kModelWord = 0x764u, kMatrix = 0x870u;
#else
    constexpr uint32_t kState = 0xau, kModelWord = 0x684u, kMatrix = 0x780u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0x20u, gpr(16));
    ::ga2::store<uint64_t>(sp + 0x28u, gpr(17));
    ::ga2::store<uint64_t>(sp + 0x30u, gpr(31));
    ::ga2::store<uint32_t>(sp + 0x38u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint32_t object = field<uint32_t>(gptr<void>(kData_Ptr_C02724_Object_t124), 0);
    if (object == 0u)
    {
        field<uint32_t>(out, 0x190) = 0xffffffffu;
        return 0;
    }
    float scale;
    const uint32_t model = field<uint32_t>(gptr<void>(object), kModelWord);
    if (field<uint32_t>(gptr<void>(object), 0x16c) == kState)
        scale = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(model), 0x30));
    else
    {
        const uint32_t slot = field<uint32_t>(gptr<void>(model), 0) + 0xa8u;
        const int32_t adjust = field<int16_t>(gptr<void>(slot), 0);
        const uint32_t function = field<uint32_t>(gptr<void>(slot), 4);
        const uint32_t argument = model + static_cast<uint32_t>(adjust);
        const uint64_t result = ::ga2::call<uint64_t(uint64_t)>(
            function, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(argument))));
        const uint32_t data = field<uint32_t>(gptr<void>(static_cast<uint32_t>(result)), 0x20);
        scale = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(data), 0x24));
    }
    ::ga2::g_env.ctx->f[20] = scale;
    field<uint32_t>(out, 0x190) = 1u;
    const uint32_t random = Common_RandomNext31();
    const uint32_t row = (random & 3u) * 12u;
    field<uint32_t>(gptr<void>(sp), 0x1c) = 0u;
    const float quarter = ::ga2::floatFromBits(0x3e800000u);
    const uint32_t table = kData_Table_C02724_Offsets_t124 + row;
    float x = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(table), 0));
    float y = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(table), 4));
    float z = ::ga2::floatFromBits(field<uint32_t>(gptr<void>(table), 8));
    x = scale * x;
    y = scale * y;
    z = scale * z;
    x = x * quarter;
    y = y * quarter;
    field<float>(gptr<void>(sp), 0x18) = z;
    field<float>(gptr<void>(sp), 0x10) = x;
    field<float>(gptr<void>(sp), 0x14) = y;
    const uint64_t high = ::ga2::load<uint64_t>(sp + 0x18u);
    const uint64_t low = ::ga2::load<uint64_t>(sp + 0x10u);
    ::ga2::store<uint64_t>(sp + 8u, high);
    ::ga2::store<uint64_t>(sp + 0u, low);
    const uint32_t matrix = object + kMatrix;
    Vec vf4 = lqc2(matrix);
    Vec vf5 = lqc2(matrix + 0x10u);
    const Vec vf6 = lqc2(matrix + 0x20u);
    const Vec vf7 = lqc2(matrix + 0x30u);
    const Vec vf8 = lqc2(sp);
    Vec acc = vu0::acc();
    Vec vf9 = vu0::reg(9);
    acc = vu0::mula<vu0::XYZW>(acc, vf4, bc<vu0::x>(vf8));
    acc = vu0::madda<vu0::XYZW>(acc, vf5, bc<vu0::y>(vf8));
    acc = vu0::madda<vu0::XYZW>(acc, vf6, bc<vu0::z>(vf8));
    vf9 = vu0::madd<vu0::XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
    sqc2(sp, vf9);
    vf4 = lqc2(sp);
    vf5 = lqc2(object + 0x190u);
    vf4 = vu0::add<vu0::XYZW>(vf4, vf4, vf5);
    sqc2(out.addr, vf4);
    // the VU0 registers the original leaves: vf4 the sum, vf5 the position, vf6 / vf7 the matrix rows, vf8 the offset, vf9 the
    // transformed offset, ACC after the third step; the FPU registers f0 .. f3 hold z, y, x (scaled) and 0.25.
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);
    ::ga2::g_env.ctx->f[0] = z;
    ::ga2::g_env.ctx->f[1] = y;
    ::ga2::g_env.ctx->f[2] = x;
    ::ga2::g_env.ctx->f[3] = quarter;
    ::ga2::g_env.ctx->f[20] = ::ga2::floatFromBits(::ga2::load<uint32_t>(sp + 0x38u));
    return 1;
}

GA2_END_DISC_NS

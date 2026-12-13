// Library functions of the program (wave t22; owner "unknown" in the clustering, placed by the SDK symbol database and the
// RTTI names): the constructors of the two RTTI base classes __class_type_info and __user_type_info (the compiler's
// run-time type information, names from the rtti rule of the clustering and the SDK symbol __rtti_class) and the init
// of a stdio file record (SDK symbol database match `std`, the C library's static file initialiser).
#include "ga2gen.h"
#include "w_stdio_addresses.h"

#include "ga2/data_addr_wave_t22.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // The four routines stored in the file record (+0x20, +0x24, +0x28, +0x2c: clusters C05664, C05665, C05666, C05667).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFile20 = 0x00268868u, kFile24 = 0x002688d0u, kFile2c = 0x002689b8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFile20 = 0x00284470u, kFile24 = 0x002844d8u, kFile2c = 0x002845c0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFile20 = 0x0026a318u, kFile24 = 0x0026a380u, kFile2c = 0x0026a468u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFile20 = 0x002911f0u, kFile24 = 0x00291258u, kFile2c = 0x00291340u;
#else // EIGOU_2
    constexpr uint32_t kFile20 = 0x002854e0u, kFile24 = 0x00285548u, kFile2c = 0x00285630u;
#endif
}

// orig zettai 0x00262f08, mugen-1 0x0027eb10, mugen-2 0x002649b8, eigou-1 0x0028b890, eigou-2 0x0027fb80; cluster C05572
// Constructor of __class_type_info: when self is not 0 (a whole register), stores the three arguments at +0, +8 and +0xc and
// the virtual table kData_VtblClassTypeInfo_2d6680 at +4. v0 is not meaningful.
void __class_type_info___class_type_info(uint64_t self, uint32_t a, uint32_t b, uint32_t c)
{
    if (self == 0u)
        return;
    const gptr<void> p(static_cast<uint32_t>(self));
    field<uint32_t>(p, 0xc) = c;
    field<uint32_t>(p, 0) = a;
    field<uint32_t>(p, 4) = kData_VtblClassTypeInfo_2d6680;
    field<uint32_t>(p, 8) = b;
}

// orig zettai 0x00262f50, mugen-1 0x0027eb58, mugen-2 0x00264a00, eigou-1 0x0028b8d8, eigou-2 0x0027fbc8; cluster C05574
// Constructor of __user_type_info: when self is not 0 (a whole register), stores the argument at +0 and the virtual table
// kData_VtblUserTypeInfo_2d66e0 at +4. v0 is not meaningful.
void __user_type_info___user_type_info(uint64_t self, uint32_t a)
{
    if (self == 0u)
        return;
    const gptr<void> p(static_cast<uint32_t>(self));
    field<uint32_t>(p, 0) = a;
    field<uint32_t>(p, 4) = kData_VtblUserTypeInfo_2d66e0;
}

// orig zettai 0x00265640, mugen-1 0x00281248, mugen-2 0x002670f0, eigou-1 0x0028dfc8, eigou-2 0x002822b8; cluster C05620
// std of the C library (SDK symbol database match `std`; the file record of newlib's stdio): the word at +0x54 = data, the
// halfwords at +0xc and +0xe = flags and file (low 16 bits), the four routines C05664..C05667 at +0x20..+0x2c, the words
// at +0, +4, +8, +0x10, +0x14 and +0x18 cleared and the word at +0x1c = the record's own address. v0 is not meaningful.
void Libc_std(gptr<void> fp, int32_t flags, int32_t file, uint32_t data)
{
    field<uint32_t>(fp, 0x54) = data;
    field<uint16_t>(fp, 0xc) = static_cast<uint16_t>(flags);
    field<uint16_t>(fp, 0xe) = static_cast<uint16_t>(file);
    field<uint32_t>(fp, 0x20) = kFile20;
    field<uint32_t>(fp, 0x24) = kFile24;
    field<uint32_t>(fp, 0x28) = kStdioSeek;
    field<uint32_t>(fp, 0x2c) = kFile2c;
    field<uint32_t>(fp, 0x0) = 0u;
    field<uint32_t>(fp, 0x4) = 0u;
    field<uint32_t>(fp, 0x8) = 0u;
    field<uint32_t>(fp, 0x10) = 0u;
    field<uint32_t>(fp, 0x14) = 0u;
    field<uint32_t>(fp, 0x18) = 0u;
    field<uint32_t>(fp, 0x1c) = fp.addr;
}
// C05620 entered from a self-timed caller with the guest arguments in place.
void Libc_StdGuestEffects()
{
    auto &ctx = *::ga2::g_env.ctx;
    const auto word = [&](unsigned reg) { return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[reg])); };
    ::ga2::abi::setScalarReg(ctx.r[2], kFile20);
    ::ga2::abi::setScalarReg(ctx.r[3], kFile24);
    ::ga2::abi::setScalarReg(ctx.r[8], kStdioSeek);
    ::ga2::abi::setScalarReg(ctx.r[9], kFile2c);
    Libc_std(gptr<void>(word(4)), static_cast<int32_t>(word(5)), static_cast<int32_t>(word(6)), word(7));
    ctx.branch_pc = kAddr_Libc_std + 0x54u;
    ctx.in_delay_slot = false;
    ctx.pc = word(31);
}

GA2_END_DISC_NS

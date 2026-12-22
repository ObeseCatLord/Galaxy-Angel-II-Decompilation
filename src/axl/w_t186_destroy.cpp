// Wave t186, axl: AxlClumpDestroy (assert string of the program).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t186.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    uint64_t sext186d(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLineNull186 = 0x40eu, kLineFree186 = 0x454u;
#else
    constexpr uint32_t kLineNull186 = 0x411u, kLineFree186 = 0x457u;
#endif
}

// orig zettai 0x00238fd0, mugen-1 0x00252a50, mugen-2 0x0023aa80, eigou-1 0x0025f750, eigou-2 0x00253ac0; cluster C04847
// Destroys a clump: releases every texture of the materials (+0x10, count +0x14, 0x80 byte records), runs the geometry
// callback (+0x68 of atomic +0xc) of every atomic, the clump callback +0x58 of every plug-in, the global per-atomic and
// per-clump callbacks and frees the clump through its allocator (+0x24: {context, _, free}). v0 is the free function's.
// Frame 0x60 (the plug-in table pointer at +0).
uint64_t AxlClumpDestroy(::ga2::gptr<void> clump)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x28, w114::kS3);
    w114::save(frame, 0x30, w114::kS4);
    w114::save(frame, 0x38, w114::kS5);
    w114::save(frame, 0x40, 22u);
    w114::save(frame, 0x48, 23u);
    w114::save(frame, 0x50, 30u);
    w114::save(frame, 0x58, w114::kRa);
    const uint32_t c = clump.addr, sp = frame.addr();
    const auto print = [](uint32_t format, uint64_t a1, uint64_t a2) {
        (void)Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    };
    if (c == 0u)
        trap::assertionFailed({kData_Str_ClumpFormat_t186, kData_Str_ClumpFileA_t186, kLineNull186,
                               kData_Str_ClumpFunction_t186, kData_Str_ClumpExpr_t186}, kAddr_AxlClumpDestroy + 0x5cu);
    uint32_t material = 0u;
    const bool any = load<uint32_t>(c + 0x14u) != 0u;
    const uint32_t allocator = load<uint32_t>(c + 0x24u);
    if (any)
        do
        {
            if (c == 0u)
                trap::assertionFailed({kData_Str_ClumpFormat_t186, kData_Str_ClumpFile_t186, 0x1d4u,
                                       kData_Str_ClumpMatTexFunction_t186, kData_Str_ClumpExpr_t186},
                                      kAddr_AxlClumpDestroy + 0xa4u);
            if (load<uint32_t>(c + 0x10u) == 0u)
                trap::assertionFailed({kData_Str_ClumpFormat_t186, kData_Str_ClumpFile_t186, 0x1d5u,
                                       kData_Str_ClumpMatTexFunction_t186, kData_Str_ClumpMatTexExpr_t186},
                                      kAddr_AxlClumpDestroy + 0xd4u);
            if (!(material < load<uint32_t>(c + 0x14u)))
            {
                (void)Libc_printf(gptr<const char>(kData_Str_ClumpRangeFormat_t186), sext186d(kData_Str_ClumpFile_t186),
                                  0x1d6u, sext186d(kData_Str_ClumpMatTexFunction_t186),
                                  sext186d(kData_Str_ClumpRangeExpr_t186), 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                  0.0f, 0.0f);
                print(kData_Str_ClumpRangeFmt2_t186, sext186d(material), sext186d(load<uint32_t>(c + 0x14u)));
                print(kData_Str_ClumpRangeEnd_t186, 0u, 0u);
                trap::breakAt(kAddr_AxlClumpDestroy + 0x12cu);
            }
            const uint32_t record = load<uint32_t>(c + 0x10u) + (material << 7u);
            const uint32_t count = Axl_GetWord_58(gptr<void>(record));
            if (count != 0u)
            {
                uint32_t n = 0u;
                do
                {
                    const uint32_t texture = Axl_GetListElementWord0(gptr<void>(record), n);
                    ++n;
                    if (texture != 0u)
                        (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                } while (n < count);
            }
            ++material;
        } while (material < load<uint32_t>(c + 0x14u));

    const auto atomicOf = [c](uint32_t index) {
        return AxlClumpGetAtomic(sext186d(c), sext186d(index)).addr;
    };
    if (load<uint32_t>(c + 0x1cu) != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint32_t atomic = atomicOf(i);
            ++i;
            const uint32_t geometry = load<uint32_t>(atomic + 0xcu);
            if (geometry != 0u)
            {
                const uint32_t destroy = load<uint32_t>(geometry + 0x68u);
                if (destroy != 0u)
                    ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(destroy, sext186d(atomic), sext186d(c),
                                                                    sext186d(allocator));
            }
        } while (i < load<uint32_t>(c + 0x1cu));
    }
    for (int32_t left = AxlPlgGetPlugInTable(gptr<uint32_t>(sp)); left > 0; --left)
    {
        const uint32_t destroy = load<uint32_t>(load<uint32_t>(load<uint32_t>(sp)) + 0x58u);
        if (destroy != 0u)
            ::ga2::call<void(uint64_t, uint64_t)>(destroy, sext186d(c), sext186d(allocator));
        store<uint32_t>(sp, load<uint32_t>(sp) + 4u);
    }
    if (load<uint32_t>(kData_Word_ClumpAtomicFn_t186) != 0u && load<uint32_t>(c + 0x1cu) != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint32_t atomic = atomicOf(i);
            ++i;
            const uint32_t callback = load<uint32_t>(kData_Word_ClumpAtomicFn_t186);
            const uint32_t a1 = load<uint32_t>(kData_Word_ClumpAtomicArg1_t186);
            const uint32_t a2 = load<uint32_t>(kData_Word_ClumpAtomicArg2_t186);
            ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(callback, sext186d(atomic), sext186d(a1), sext186d(a2));
        } while (i < load<uint32_t>(c + 0x1cu));
    }
    const uint32_t callback = load<uint32_t>(kData_Word_ClumpFn_t186);
    if (callback != 0u)
    {
        const uint32_t a1 = load<uint32_t>(kData_Word_ClumpArg1_t186);
        const uint32_t a2 = load<uint32_t>(kData_Word_ClumpArg2_t186);
        ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(callback, sext186d(c), sext186d(a1), sext186d(a2));
    }
    const uint32_t context = load<uint32_t>(allocator);
    const uint32_t release = load<uint32_t>(allocator + 8u);
    return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t)>(release, sext186d(context), sext186d(c),
                                                                         sext186d(kData_Str_ClumpFileA_t186), kLineFree186);
}
GA2_END_DISC_NS

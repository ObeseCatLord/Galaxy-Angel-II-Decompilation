#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kSectionFormat = 0x002dec08u;
constexpr uint32_t kKeyGlobal = 0x002bcf90u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kSectionFormat = 0x002fb928u;
constexpr uint32_t kKeyGlobal = 0x002d94a8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kSectionFormat = 0x002e08b0u;
constexpr uint32_t kKeyGlobal = 0x002beaacu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kSectionFormat = 0x00309cd8u;
constexpr uint32_t kKeyGlobal = 0x002e7548u;
#else
constexpr uint32_t kSectionFormat = 0x002fcd40u;
constexpr uint32_t kKeyGlobal = 0x002da54cu;
#endif
}

// orig zettai 0x1575a8, mugen-1 0x15d640, mugen-2 0x159040, eigou-1 0x15f6a0, eigou-2 0x15e070; cluster C01482
// Opens the formatted CHAR section and returns its four indexed resources plus the keyed resource.
gptr<void> C01482(gptr<CIdxRead> reader, uint64_t suffix, uint64_t charNumber, uint64_t variation,
                  uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7,
                  float f12, float f13, float f14, float f15, float f16, float f17, float f18, float f19)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20u, 16u);
    w114::save(frame, 0x28u, 17u);
    w114::save(frame, 0x30u, 18u);
    w114::save(frame, 0x38u, 19u);
    w114::save(frame, 0x40u, 20u);
    w114::save(frame, 0x48u, 31u);

    (void)Libc_sprintf_C05663(frame.ptr<char>(0u), gptr<const char>(kSectionFormat),
                              charNumber, variation, a4, a5, a6, a7,
                              f12, f13, f14, f15, f16, f17, f18, f19);
    if (CIdxRead_OpenSection(reader, gptr<const char>(frame.addr())) == 0)
        return gptr<void>(0u);

    const gptr<void> result = C00059(0x14u);
    for (int32_t id = 0; id < 4; ++id)
    {
        const gptr<const char> path = CIdxRead_GetStrPtrFromIdx(reader, id, gptr<const char>(0u));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        field<uint32_t>(result, static_cast<uint32_t>(id) * 4u) =
            path.addr == 0u ? 0u : C00191(path, suffix).addr;
#else
        field<uint32_t>(result, static_cast<uint32_t>(id) * 4u) = C00191(path, suffix).addr;
#endif
    }

    const gptr<const char> key = gptr<const char>(field<uint32_t>(gptr<void>(kKeyGlobal), 0u));
    const gptr<const char> path = CIdxRead_GetStrPtrFromKey(reader, key, gptr<const char>(0u));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    field<uint32_t>(result, 0x10u) = path.addr == 0u ? 0u : C00191(path, suffix).addr;
#else
    field<uint32_t>(result, 0x10u) = C00191(path, suffix).addr;
#endif
    return result;
}
GA2_END_DISC_NS
#endif

#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kSectionName = 0x2dd5e0u;
constexpr uint32_t kKeyName = 0x2dd590u;
constexpr uint32_t kEntry = 0x13ed68u;
#else
constexpr uint32_t kSectionName = 0x2df1e0u;
constexpr uint32_t kKeyName = 0x2df190u;
constexpr uint32_t kEntry = 0x13f918u;
#endif

// orig zettai 0x13ed68, mugen-2 0x13f918; cluster C06731
// Read the two indexed model paths, create the common object, close the section, and cache its first five parts.
void C06731(gptr<void> self, gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);

    (void)CIdxRead_OpenSection(reader, gptr<const char>(kSectionName));
    const gptr<const char> first = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kKeyName), gptr<const char>(0u));
    const gptr<const char> second = CIdxRead_GetStrPtrFromIdx(reader, 0, gptr<const char>(0u));
    const uint32_t manager = load<uint32_t>(self.addr + 0x20u);
    const gptr<void> object = C00581(gptr<void>(manager), second, first, 1u, 0u);
    store<uint32_t>(self.addr + 0x24u, object.addr);
    CIdxRead_CloseSection(reader);
    for (uint32_t i = 0u; i < 5u; ++i)
        store<uint32_t>(self.addr + 0x28u + i * 4u,
                        Cg_FindPart(gptr<void>(manager), object, static_cast<int32_t>(i)).addr);
}
GA2_END_DISC_NS
#endif

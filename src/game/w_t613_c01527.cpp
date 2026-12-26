// orig zettai 0x1589d0, mugen-1 0x15ee28, mugen-2 0x15a468, eigou-1 0x160e88, eigou-2 0x15f858; cluster C01527
// Load an indexed dialogue table when its requested language changes, then release the reader.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t kCacheOffset[5] = {0x1ecu, 0x1f0u, 0x1ecu, 0x250u, 0x1f0u};
constexpr uint32_t kArrayOffset[5] = {0x124u, 0x128u, 0x124u, 0x158u, 0x128u};
constexpr uint32_t kFile[5] = {0x2deca0u, 0x2fb9b8u, 0x2e0948u, 0x309d68u, 0x2fcdd0u};
constexpr uint32_t kSectionSlot[5] = {0x2bcfa4u, 0x2d94bcu, 0x2beac0u, 0x2e755cu, 0x2da560u};
constexpr uint32_t kKeySlot[5] = {0x2bcfa8u, 0x2d94c0u, 0x2beac4u, 0x2e7560u, 0x2da564u};
constexpr uint32_t kMessageFormat[5] = {0x2decb8u, 0x2fb9d0u, 0x2e0960u, 0x309d80u, 0x2fcde8u};
constexpr uint32_t kLoopCount[5] = {48u, 48u, 48u, 60u, 48u};
uint64_t sx(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
}

void C01527(gptr<void> self, uint64_t language)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame,0x40u,w114::kS0); w114::save(frame,0x48u,w114::kS1);
    w114::save(frame,0x50u,w114::kS2); w114::save(frame,0x58u,w114::kS3);
    w114::save(frame,0x60u,w114::kS4); w114::save(frame,0x68u,w114::kS5);
    w114::save(frame,0x70u,w114::kRa);
    const gptr<void> reader(frame.addr());
    CIdxRead_CIdxRead(reader);
    const uint32_t cached = load<uint32_t>(self.addr + kCacheOffset[GA2_DISC]);
    if (sx(cached) == language) {
        CIdxRead_Delete_C00251(reader,2u);
        return;
    }
    if (static_cast<int32_t>(cached) >= 0)
        Game_ReleaseNodeTable_C01535(self);
    (void)C00234(reader,gptr<const char>(kFile[GA2_DISC]),0u);
    (void)CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(reader.addr),gptr<const char>(load<uint32_t>(kSectionSlot[GA2_DISC])));
    const gptr<const char> base = CIdxRead_GetStrPtrFromKey(gptr<::ga2::types::CIdxRead>(reader.addr),
        gptr<const char>(load<uint32_t>(kKeySlot[GA2_DISC])),gptr<const char>(0u));
    CIdxRead_CloseSection(gptr<::ga2::types::CIdxRead>(reader.addr));
    (void)Libc_sprintf_C05663(gptr<char>(frame.addr()+0x20u),gptr<const char>(kMessageFormat[GA2_DISC]),
        language,0u,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(reader.addr),gptr<const char>(frame.addr()+0x20u));
    const uint32_t out = self.addr + kArrayOffset[GA2_DISC];
    for (uint32_t i=0;i<kLoopCount[GA2_DISC];++i) {
        const gptr<const char> value=CIdxRead_GetStrPtrFromIdx(gptr<::ga2::types::CIdxRead>(reader.addr),
            static_cast<int32_t>(i),gptr<const char>(0u));
        if (!value.addr || load<uint8_t>(value.addr)==0u)
            store<uint32_t>(out+4u*i,0u);
        else
            store<uint32_t>(out+4u*i,C00581(gptr<void>(load<uint32_t>(self.addr+0x48u)),value,base,0u,0u).addr);
    }
    store<uint32_t>(self.addr+kCacheOffset[GA2_DISC],static_cast<uint32_t>(language));
    CIdxRead_Delete_C00251(reader,2u);
}
GA2_END_DISC_NS

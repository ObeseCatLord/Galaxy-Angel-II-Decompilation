#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
using ::ga2::gptr;
using ::ga2::types::CIdxRead;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t lookupKeyAddress461=0x2dff68u, lookupOffset461=0x3f4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t lookupKeyAddress461=0x2fd1d0u, lookupOffset461=0x3fcu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t lookupKeyAddress461=0x2e1c08u, lookupOffset461=0x3f4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t lookupKeyAddress461=0x30b7b0u, lookupOffset461=0x49cu;
#else
constexpr uint32_t lookupKeyAddress461=0x2fe600u, lookupOffset461=0x3fcu;
#endif
inline uint64_t signedPath461(uint32_t p)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(p)));
}
}

// orig zettai 0x00165ba8, mugen-1 0x001701a8, mugen-2 0x00167648, eigou-1 0x00173e78, eigou-2 0x00170cc8; cluster C01739
// Select the supplied IDX section, resolve its fixed key, then load the matching lookup through the reloaded self subobject.
::ga2::gptr<void> Game_LoadIdxForSection_C01739(::ga2::gptr<void> self, ::ga2::gptr<::ga2::types::CIdxRead> reader,
                                                ::ga2::gptr<const char> sectionName)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,31u);
    (void)CIdxRead_OpenSection(reader,sectionName);
    const auto path=CIdxRead_GetStrPtrFromKey(reader,::ga2::gptr<const char>(lookupKeyAddress461),
                                               ::ga2::gptr<const char>(0u));
    if (path.addr==0u)
        return ::ga2::gptr<void>(0u);
    return Game_LoadIdxLookupByKey_C06323(::ga2::gptr<void>(self.addr+lookupOffset461),signedPath461(path.addr));
}
#endif
GA2_END_DISC_NS

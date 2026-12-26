#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
struct C03909Config {
    uint32_t scratch, scratchSize, groupLimit;
    uint32_t sectionFormat, baseKey, textureKey, labelsSection, labelsKey;
    uint32_t pathFormat, loadHeap, axoOwner;
    uint32_t rows, labels, paths, alternatePaths;
};
#if GA2_DISC_IS(ZETTAI)
constexpr C03909Config kC03909{0x839108u,0x240u,6u,0x2cdb34u,0x2cdb30u,0x2cdb28u,0x2e5a80u,0x2e5a60u,0x2e5a88u,0x2b6420u,0x2b6640u,0x839108u,0x839378u,0x8390d8u,0x839348u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr C03909Config kC03909{0x556c68u,0x2a0u,7u,0x2ea164u,0x2ea160u,0x2ea158u,0x303180u,0x303160u,0x303188u,0x2d2920u,0x2d2b40u,0x556c68u,0x556f38u,0x556c38u,0x556f08u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C03909Config kC03909{0x83ad98u,0x240u,6u,0x2cf654u,0x2cf650u,0x2cf648u,0x2e7720u,0x2e7700u,0x2e7728u,0x2b7f20u,0x2b8140u,0x83ad98u,0x83b008u,0x83ad68u,0x83afd8u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr C03909Config kC03909{0x565508u,0x2a0u,7u,0x2f8264u,0x2f8260u,0x2f8258u,0x3119c0u,0x3119a0u,0x3119c8u,0x2e09a0u,0x2e0bc0u,0x565508u,0x5657d8u,0x5654d8u,0x5657a8u};
#else
constexpr C03909Config kC03909{0x5580e8u,0x2a0u,7u,0x2eb214u,0x2eb210u,0x2eb208u,0x304600u,0x3045e0u,0x304608u,0x2d39a0u,0x2d3bc0u,0x5580e8u,0x5583b8u,0x5580b8u,0x558388u};
#endif
uint64_t sx03909(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
void fmt03909(uint32_t dst,uint32_t fmt,uint64_t a,uint64_t b=0u,uint64_t c=0u)
{
    (void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(fmt),a,b,c,0u,0u,0u,
                              0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
}
void dimensions03909(gptr<void> texture)
{
    const uint32_t width=Axl_GetU16_54(texture);
    const uint32_t height=Axl_GetU16_54(texture);
    Axl_SetU64_10(texture,(static_cast<uint64_t>(width-1u)<<14u) |
                          (static_cast<uint64_t>(height-1u)<<34u) | 10u);
}
}

// orig zettai 0x1f3618, mugen-1 0x20ca40, mugen-2 0x1f50d0, eigou-1 0x219068, eigou-2 0x20d7a0; cluster C03909
// Load character texture aliases and the two character resource path tables from the index reader.
void C03909(gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x100u);
    const uint32_t sp=frame.addr();
    w114::save(frame,0xb0u,16u); w114::save(frame,0xb8u,17u);
    w114::save(frame,0xc0u,18u); w114::save(frame,0xc8u,19u);
    w114::save(frame,0xd0u,20u); w114::save(frame,0xd8u,21u);
    w114::save(frame,0xe0u,22u); w114::save(frame,0xe8u,23u);
    w114::save(frame,0xf0u,30u); w114::save(frame,0xf8u,31u);
    (void)Libc_memset(gptr<void>(kC03909.scratch),0, kC03909.scratchSize);

    for(uint32_t group=0;group<kC03909.groupLimit;++group) {
        for(uint32_t kind=0;kind<2u;++kind) {
            fmt03909(sp,load<uint32_t>(kC03909.sectionFormat),sx03909(group),kind);
            if(!CIdxRead_OpenSection(reader,gptr<const char>(sp))) continue;
            const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(load<uint32_t>(kC03909.baseKey)),gptr<const char>(0u));
            for(uint32_t i=0;i<6u;++i) {
                const uint32_t slot=kC03909.rows+((2u*group+kind)*6u+i)*8u;
                for(uint32_t alternate=0;alternate<2u;++alternate) {
                    const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i+alternate*100u),gptr<const char>(0u));
                    const auto texture=C00191(path,sx03909(base.addr));
                    store<uint32_t>(slot+4u*alternate,texture.addr);
                    dimensions03909(gptr<void>(texture.addr));
                }
            }
            CIdxRead_CloseSection(reader);
        }
    }

    (void)CIdxRead_OpenSection(reader,gptr<const char>(kC03909.labelsSection));
    const auto labelBase=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kC03909.labelsKey),gptr<const char>(0u));
    for(uint32_t i=0;i<6u;++i) {
        const auto item=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));
        store<uint32_t>(kC03909.labels+4u*i,C00191(item,sx03909(labelBase.addr)).addr);
    }
    (void)CIdxRead_OpenSection(reader,gptr<const char>(load<uint32_t>(kC03909.textureKey)));
    const auto textureBase=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(load<uint32_t>(kC03909.baseKey)),gptr<const char>(0u));
    for(uint32_t i=0;i<12u;++i) {
        const auto item=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));
        const auto second=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i+100u),gptr<const char>(0u));
        fmt03909(sp+0x20u,kC03909.pathFormat,sx03909(textureBase.addr),sx03909(item.addr));
        const uint32_t owner=load<uint32_t>(kC03909.axoOwner);
        const auto axo=Common_LoadAxoByKeyTail_C00430(gptr<void>(load<uint32_t>(owner+4u)),sx03909(sp+0x20u));
        store<uint32_t>(kC03909.paths+4u*i,axo.addr);
        fmt03909(sp+0x20u,kC03909.pathFormat,sx03909(textureBase.addr),sx03909(second.addr));
        store<uint32_t>(kC03909.alternatePaths+4u*i,C00190(gptr<const char>(sp+0x20u),0u,gptr<void>(kC03909.loadHeap)).addr);
    }
    CIdxRead_CloseSection(reader);
}
GA2_END_DISC_NS

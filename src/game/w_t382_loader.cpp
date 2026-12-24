// Index-backed resource list loader for t382.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(EIGOU_1)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
uint64_t word382(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
constexpr uint32_t sectionFmt382[]{0x2dd788,0x2fa1f8,0x2df338,0,0x2fb4e8};
constexpr uint32_t labels382[]{0x2dd790,0x2fa200,0x2df340,0,0x2fb4f0};
constexpr uint32_t primary382[]{0x2dd798,0x2fa208,0x2df348,0,0x2fb4f8};
constexpr uint32_t alternate382[]{0x2dd7a8,0x2fa218,0x2df358,0,0x2fb508};
constexpr uint32_t key382[]{0x2dd6d8,0x2fa148,0x2df2d8,0,0x2fb478};
constexpr uint32_t pathFmt382[]{0x2dd768,0x2fa1d8,0x2df318,0,0x2fb4c8};
constexpr uint32_t heap382[]{0x2b6420,0x2d2920,0x2b7f20,0,0x2d39a0};
constexpr uint32_t allocName382[]{0x2dd7c0,0x2fa230,0x2df370,0,0x2fb520};
constexpr uint32_t sourceName382[]{0x2dd770,0x2fa1e0,0x2df320,0,0x2fb4d0};
constexpr uint32_t defaultPath382[]{0x2dd7d0,0x2fa240,0x2df380,0,0x2fb530};
constexpr uint32_t defaultFmt382[]{0x2dd7e8,0x2fa258,0x2df398,0,0x2fb548};
constexpr uint32_t sourceLine382[]{0x3a3,0x3f5,0x3c6,0,0x41d};
void format382(uint32_t dst, uint32_t format, uint64_t a, uint64_t b)
{
    (void)Libc_sprintf_C05663(gptr<char>(dst), gptr<const char>(format), a, b, 0, 0, 0, 0,
                              0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
}
}
// orig zettai 0x140190, mugen-1 0x142498, mugen-2 0x140bc8, eigou-2 0x1430f8; cluster C06736
// Load six index sections, resolve names and allocate their resource storage.
void C06736(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x160);
    for (unsigned i=0; i<8; ++i) w114::save(frame, 0x110+8*i, 16+i);
    w114::save(frame, 0x150, 30); w114::save(frame, 0x158, 31);
    const uint32_t sp=frame.addr();
    const gptr<void> rawReader(sp);
    const gptr<::ga2::types::CIdxRead> reader(sp);
    store<uint32_t>(sp+0xf4, self.addr);
    CIdxRead_CIdxRead(rawReader);
    (void)C00234(rawReader, path, 1);
    store<uint32_t>(sp+0x108, self.addr+8);
    for (int32_t group=0; group<6; ++group) {
        format382(sp+0x20, sectionFmt382[GA2_DISC], static_cast<uint64_t>(group), 0);
        (void)CIdxRead_OpenSection(reader, gptr<const char>(sp+0x20));
        int32_t count=0;
        while (CIdxRead_GetStrPtrFromIdx(reader, count, gptr<const char>(0)).addr) ++count;
        const uint32_t section=self.addr+8u+static_cast<uint32_t>(group)*0x10u;
        const uint32_t old=load<uint32_t>(section+0xc);
        if (old) (void)C00062(gptr<void>(old));
        store<uint32_t>(section+0xc,0);
        store<int32_t>(section,count);
        if (count>0) store<uint32_t>(section+0xc,C00061(word382(static_cast<uint32_t>(count)*300u)).addr);
        for (int32_t i=0; i<load<int32_t>(section); ++i) {
            const int32_t n=CIdxRead_GetIntsFromIdx(reader,i,gptr<int32_t>(sp+0x40),9);
            const uint32_t row=load<uint32_t>(section+0xc)+static_cast<uint32_t>(i)*300u;
            const int16_t keys=static_cast<int16_t>(n-1);
            store<int16_t>(row+4,keys);
            for (int32_t j=0; j<keys; ++j)
                store<uint32_t>(row+8+4u*static_cast<uint32_t>(j),load<uint32_t>(sp+0x44+4u*static_cast<uint32_t>(j)));
            const uint32_t firstWord=load<uint32_t>(sp+0x40);
            store<uint32_t>(row+0x128,0);
            store<uint32_t>(row,firstWord);
        }
        CIdxRead_CloseSection(reader);
    }
    (void)CIdxRead_OpenSection(reader,gptr<const char>(labels382[GA2_DISC]));
    const auto labelFormat=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(key382[GA2_DISC]),gptr<const char>(0));
    (void)Libc_strcpy(gptr<char>(self.addr+0x68),labelFormat);
    store<uint32_t>(sp+0xf8,5);
    for (uint32_t group=0; group<6; ++group) {
        const uint32_t section=self.addr+8+group*0x10u;
        if (load<int32_t>(section)>0) store<uint32_t>(sp+0xfc,section);
        for (int32_t i=0; i<load<int32_t>(section); ++i) {
            const uint32_t row=load<uint32_t>(section+0xc)+static_cast<uint32_t>(i)*300u;
            if (load<uint32_t>(row)==1) continue;
            for (int32_t j=0; j<load<int16_t>(row+4); ++j) {
                const auto label=CIdxRead_GetStrPtrFromIdx(reader,load<int32_t>(row+8+4u*static_cast<uint32_t>(j)),gptr<const char>(0));
                const uint32_t target=row+0x28+0x20u*static_cast<uint32_t>(j);
                (void)Libc_memset(gptr<void>(target),0,0x20);
                (void)Libc_strncpy(gptr<char>(target),label,0x1f);
            }
        }
        store<uint32_t>(sp+0xf8,4u-group);
    }
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(primary382[GA2_DISC]));
#if GA2_FAMILY_IS(A)
    store<uint32_t>(sp+0x100,5);
#endif
    const int32_t maxPrimary=CIdxRead_GetMaxId(reader);
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(key382[GA2_DISC]),gptr<const char>(0));
    int32_t fileSize=-1;
#if GA2_FAMILY_IS(A)
    const auto first=CIdxRead_GetStrPtrFromIdx(reader,1,gptr<const char>(0));
    format382(sp+0x70,pathFmt382[GA2_DISC],word382(base.addr),word382(first.addr));
    fileSize=C00153(gptr<const char>(sp+0x70));
#else
    for (int32_t i=0; i!=maxPrimary+1; ++i) {
        const auto first=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0));
        if (first.addr) {
            format382(sp+0x70,pathFmt382[GA2_DISC],word382(base.addr),word382(first.addr));
            fileSize=C00153(gptr<const char>(sp+0x70));
            break;
        }
    }
#endif
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(alternate382[GA2_DISC]));
#if GA2_FAMILY_IS(B)
    store<uint32_t>(sp+0x100,5);
#endif
    const int32_t maxAlternate=CIdxRead_GetMaxId(reader);
    CIdxRead_CloseSection(reader);
    uint32_t rounded=static_cast<uint32_t>(fileSize)+63u;
    if (static_cast<int32_t>(rounded)<0) rounded=static_cast<uint32_t>(fileSize)+126u;
    const uint32_t total=static_cast<uint32_t>(static_cast<int32_t>(rounded)>>6)*
                         (static_cast<uint32_t>(maxPrimary)+static_cast<uint32_t>(maxAlternate)+18u)*64u;
    store<uint32_t>(self.addr+0x8c,total);
    const auto allocation=C00022(gptr<void>(heap382[GA2_DISC]),word382(total),64,
        gptr<const char>(allocName382[GA2_DISC]),gptr<const char>(sourceName382[GA2_DISC]),sourceLine382[GA2_DISC]);
    store<uint32_t>(self.addr+0x88,allocation.addr);
    store<uint32_t>(sp+0xf0,allocation.addr);
    for (unsigned pass=0; pass<2; ++pass) {
        (void)CIdxRead_OpenSection(reader,gptr<const char>(pass ? alternate382[GA2_DISC] : primary382[GA2_DISC]));
        if (pass) store<uint32_t>(sp+0x104,5);
        for (uint32_t group=0; group<6; ++group) {
            const auto format=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(key382[GA2_DISC]),gptr<const char>(0));
            const uint32_t section=self.addr+8+group*0x10u;
            for (int32_t i=0; i<load<int32_t>(section); ++i) {
                const uint32_t row=load<uint32_t>(section+0xc)+static_cast<uint32_t>(i)*300u;
                if ((load<uint32_t>(row)==1)!=(pass!=0)) continue;
                const auto value=CIdxRead_GetStrPtrFromIdx(reader,load<int32_t>(row+8),gptr<const char>(0));
                const bool present=value.addr && load<uint8_t>(value.addr);
                const auto result=C01114(present ? value : gptr<const char>(defaultPath382[GA2_DISC]),
                    present ? format : gptr<const char>(defaultFmt382[GA2_DISC]),gptr<uint32_t>(sp+0xf0));
                store<uint32_t>(row+0x128,result.addr);
            }
            store<uint32_t>(sp+(pass ? 0x104 : 0x100),4u-group);
        }
        CIdxRead_CloseSection(reader);
    }
    C06737(self);
    CIdxRead_Delete_C00251(rawReader,2);
}
#endif
GA2_END_DISC_NS

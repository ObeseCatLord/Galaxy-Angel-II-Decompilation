// t311: movie scene and stream seek.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t122.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    void frame311(const ::ga2::GuestFrame &f)
    {
        w114::save(f,0,16); w114::save(f,8,17);
        w114::save(f,0x10,18); w114::save(f,0x18,31);
    }
    constexpr uint32_t movie311[]{0x2d3d84,0x2f0384,0x2d5884,0x2fe484,0x2f1444};
    constexpr uint32_t bank311[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t root311[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
}

// orig zettai 0x154128, mugen-1 0x158040, mugen-2 0x154a20, eigou-1 0x15a008, eigou-2 0x158eb0; cluster C01391
// Advance the movie scene through the manager's virtual methods.
void CScene_Movie_vfn_2(gptr<void> self)
{
    (void)self;
    ::ga2::GuestFrame f(0x20); frame311(f);
    auto ensure=[](uint32_t slot,bool movie) {
        uint32_t p=load<uint32_t>(slot);
        if(!p) { p=C00059(movie?0xc:0xc8).addr; if(movie) Common_InitMovieManager(gptr<void>(p)); else CFramework_Init_C00296(gptr<void>(p)); store<uint32_t>(slot,p); }
        return p;
    };
    const uint32_t movie=ensure(movie311[GA2_DISC],true);
    if(Common_GetWord30OfWord4(gptr<void>(movie))==1)
    {
        const uint32_t bank=ensure(bank311[GA2_DISC],false);
        const auto child=Common_ElementAddr50(gptr<void>(bank),0);
        if(!Common_DispatchKeyToObjects_C00361(child,10)) return;
    }
    Common_ReleaseMovieRequest_C00469(gptr<void>(ensure(movie311[GA2_DISC],true)));
    auto invoke=[&](uint32_t offset,uint64_t arg) {
        const uint32_t owner=load<uint32_t>(load<uint32_t>(kData_Ptr_2b6640_t122));
        const uint32_t entry=load<uint32_t>(owner+0x34)+offset;
        const int16_t adjust=load<int16_t>(entry);
        return ::ga2::call<uint64_t(gptr<void>,uint64_t)>(load<uint32_t>(entry+4),
                  gptr<void>(owner+static_cast<int32_t>(adjust)),arg);
    };
    if(invoke(0x38,1)) (void)invoke(0x28,0);
}

// orig zettai 0x1bba30, mugen-1 0x1bdb70, mugen-2 0x1bd4d0, eigou-1 0x1c3698, eigou-2 0x1be708; cluster C02782
// Seek to the first stream word when the current list has a matching key.
uint32_t Game_SeekStreamIfListKey_C02782(gptr<uint32_t> self)
{
    ::ga2::GuestFrame f(0x20); frame311(f);
    const uint32_t slot=bank311[GA2_DISC];
    uint32_t bank=load<uint32_t>(slot);
    if(!bank) { bank=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(bank)); store<uint32_t>(slot,bank); }
    const auto child=Common_ElementAddr50(gptr<void>(bank),0);
#if GA2_FAMILY_IS(A)
    const bool accepted=child.addr && Common_AnyChildVfn10_C00347(child,0x800u);
#else
    const bool accepted=child.addr && Common_DispatchKeyToObjects_C00361(child,0x26);
#endif
    if(accepted)
    {
        Common_SeekStream(self,static_cast<int32_t>(Common_GetTableWord(self,0)));
        return 0;
    }
    const uint32_t root=load<uint32_t>(root311[GA2_DISC]);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off=0xc6c;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t off=0xb00;
#else
    constexpr uint32_t off=0x660;
#endif
    const uint32_t found=Game_AnyListNodeKeyInTable(gptr<void>(load<uint32_t>(root+off)));
    if(found) Common_SetStreamWord10(self,0);
    return found?1u:0u;
}
GA2_END_DISC_NS

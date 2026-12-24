// t310: section path loaders and staff roll text.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
namespace {
constexpr uint32_t initFormat[] = {0x2dda70u,0x2fa520u,0x2df620u,0x3088d0u,0x2fb818u};
constexpr uint32_t texFormat[] = {0x2ddaf8u,0x2fa5a8u,0x2df6a8u,0x308958u,0x2fb8a0u};
constexpr uint32_t initSlot[] = {0x2bcf00u,0x2d9400u,0x2bea00u,0x2e7480u,0x2da4a8u};
constexpr uint32_t texSlot[] = {0x2bcf10u,0x2d9410u,0x2bea10u,0x2e7490u,0x2da4b8u};
void section310(::ga2::GuestFrame &f, uint64_t a0, uint64_t a1, uint32_t fmt, uint32_t slot)
{
    (void)Libc_sprintf_C05663(gptr<char>(f.addr()),gptr<const char>(fmt),a0,a1,0u,0u,0u,0u,
        0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)Common_SetCachedPath_C00227(gptr<uint32_t>(slot),gptr<const char>(f.addr()),gptr<void>(0u),1u,1u);
}
}
// orig zettai 0x1488e8, mugen-1 0x14b780, mugen-2 0x149150, eigou-1 0x14cac8, eigou-2 0x14c308; cluster C01243
void Game_LoadInitSection_C01243(uint64_t a0, uint64_t a1)
{
    ::ga2::GuestFrame f(0x110u);
    w114::save(f,0x100u,31u);
    section310(f,a0,a1,initFormat[GA2_DISC],initSlot[GA2_DISC]);
}
// orig zettai 0x148a08, mugen-1 0x14b8a0, mugen-2 0x149270, eigou-1 0x14cbe8, eigou-2 0x14c428; cluster C01249
void Game_LoadTextureSection_C01249(uint64_t a0, uint64_t a1)
{
    ::ga2::GuestFrame f(0x110u);
    w114::save(f,0x100u,31u);
    section310(f,a0,a1,texFormat[GA2_DISC],texSlot[GA2_DISC]);
}

// orig zettai 0x205f30, mugen-1 0x21f660, mugen-2 0x2079d8, eigou-1 0x22c318, eigou-2 0x2206d0; cluster C04198
void Game_LoadRollText_C04198(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame f(0x40u);
    for (unsigned i=0;i<6;++i) w114::save(f,8u*i,16u+i);
    w114::save(f,0x30u,31u);
    constexpr uint32_t heaps[] = {0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t files[] = {0x2e65c0u,0x303d50u,0x2e8260u,0x3125b0u,0x3051e0u};
    const uint32_t heap=heaps[GA2_DISC], file=files[GA2_DISC];
    const int32_t size=C00153(path);
    uint32_t n=static_cast<uint32_t>(size)+0x40u;
    if (static_cast<int32_t>(n)<0) n=static_cast<uint32_t>(size)+0x7fu;
    n=static_cast<uint32_t>(static_cast<int32_t>(n)>>6)<<6;
    const auto wide=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n)));
    const uint32_t data=C00023(gptr<void>(heap),wide,0x40u,gptr<const char>(file-0x10u),gptr<const char>(file),0x1bau).addr;
    (void)Common_ReadPath_C00151(path,gptr<void>(data),static_cast<int64_t>(size));
    ::ga2::store<uint8_t>(data+static_cast<uint32_t>(size),0u);
    Game_ParseRollTextSections_C04190(self,gptr<char>(data));
    (void)C00024(gptr<void>(heap),gptr<void>(data),file,0x1c0u);
}
GA2_END_DISC_NS

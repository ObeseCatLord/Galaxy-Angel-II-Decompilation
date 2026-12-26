#include "ga2gen.h"
#include "ga2/data_addr_wave_t198.h"
#include "w_t213_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests {
namespace {
using namespace t213test;
using ::ga2::gptr;
constexpr uint32_t kSelf442=0x00900000u, kPanel442=0x00901000u, kScene442=0x00902000u;
constexpr uint32_t kRows442=0x00903000u, kSceneObject442=0x00904000u, kBits442=kSceneObject442+8u;
constexpr uint32_t kNumberTexture442=0x00906000u;
constexpr int32_t kBase442=2, kInput442=3;
constexpr uint32_t kSelected442=kBase442+kInput442-1u, kRecord442=kRows442+kSelected442*0x48u;
constexpr float kX442=101.25f, kY442=70.5f;

void seedC01135(bool found,uint8_t alpha)
{
    put32(0x2fe2e8u,kScene442);
    put32(kScene442+0x1cu,kSceneObject442);
    put32(kBits442+0x98u,found?(1u<<17):0u);
    put32(kSelf442+0x4cu,kBase442);
    put32(kSelf442+0x58u,kRows442);
    put32(kRecord442,17u);
    std::memcpy(mem(kRecord442+4u),"Galaxy",7u);
    std::memcpy(mem(0x3086a8u),"Unavailable",12u);
    std::memcpy(mem(0x3086c8u),"Gallery",8u);
    texture(kNumberTexture442,64u,32u);
    put32(kData_Ptr_NumberTexture_t198,kNumberTexture442);
    for(uint32_t entry=0;entry<26u;++entry) {
        const uint32_t at=kData_Tab_NumberGlyphs_t198+entry*12u;
        put32(at,3u*entry); put32(at+4u,5u+entry);
        put32(at+8u,entry==17u?11u:4u+entry%5u);
    }
    mem(kPanel442+0x13u)[0]=alpha;
    putF(kPanel442+0x14u,kX442);
    putF(kPanel442+0x18u,kY442);
}

uint32_t expectedResult442()
{
    return floatBitsOf(9.0f*(20.0f/18.0f));
}

void oneC01135(bool found,uint8_t alpha)
{
    float nativeResult=0.0f, modelResult=0.0f;
    same(
        [&] { seedC01135(found,alpha); },
        [&](Env &env) {
            (void)invoke<&C01135>(env,true,kAddr_C01135,gptr<void>(kSelf442),uint64_t{0x1111222233334444ull},
                                         uint64_t{0x5555666677778888ull},kInput442,gptr<void>(kPanel442));
            nativeResult=env.ctx.f[0];
        },
        [&] {
            const uint32_t colour=((static_cast<uint32_t>(alpha)<<7)/0xffu<<24)|0x00808080u;
            const uint32_t firstText=found?kRecord442+4u:0x3086a8u;
            (void)Common_DrawSjisTextNoOutline_C00288(0u,0x14,colour,gptr<const uint8_t>(firstText),kX442+44.0f,kY442-2.0f);
            (void)Common_DrawSjisTextNoOutline_C00288(0u,0x14,colour,gptr<const uint8_t>(0x3086c8u),kX442+32.0f,kY442-2.0f);
            modelResult=Common_DrawNumber_C00281(0u,0x14,colour,5u,0,static_cast<int32_t>(kSelected442+1u),
                                                 kX442+30.0f,kY442-2.0f);
        });
    GA2T_CHECK(floatBitsOf(nativeResult)==floatBitsOf(modelResult));
    GA2T_CHECK(floatBitsOf(nativeResult)==expectedResult442());

    // Exercise the C++ direct-entry path as well as the guest call-in used above.
    t181test::Fixture f;
    if(!f.env.ok) return;
    GA2T_CHECK(f.env.scope.runtime.registerFunction(t197test::kRoom,&t197test::roomHandler));
    seedDraw();
    seedC01135(found,alpha);
    f.env.prepare();
    const float direct=C01135(gptr<void>(kSelf442),uint64_t{0x1111222233334444ull},
                                       uint64_t{0x5555666677778888ull},kInput442,gptr<void>(kPanel442));
    GA2T_CHECK(floatBitsOf(direct)==expectedResult442());
    GA2T_CHECK(f.env.preserved());
}
}
int runW442C01135()
{
    const auto savedEnvironment=::ga2::g_env;
    const int before=::ga2test::counters().failures;
    oneC01135(true,0x7fu);
    oneC01135(false,0xffu);
    ::ga2::g_env=savedEnvironment;
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW442C01135);
}
#endif
GA2_END_DISC_NS

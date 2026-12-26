#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t rootSlot505[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t str505[][7]={
    {0x2dd2f0u,0x2dd2f8u,0x2dd300u,0x2dd308u,0x2dd310u,0x2dd318u,0x2dd320u},
    {0x2f9b50u,0x2f9b58u,0x2f9b60u,0x2f9b68u,0x2f9b70u,0x2f9b78u,0x2f9b80u},
    {0x2deeb8u,0x2deec0u,0x2deec8u,0x2deed0u,0x2deed8u,0x2deee0u,0x2deee8u},
    {0x307dc8u,0x307dd0u,0x307dd8u,0x307de0u,0x307de8u,0x307df0u,0x307df8u},
    {0x2fae80u,0x2fae88u,0x2fae90u,0x2fae98u,0x2faea0u,0x2faea8u,0x2faeb0u}
};
}

// orig zettai 0x13a830, mugen-1 0x13b410, mugen-2 0x13b078, eigou-1 0x13b570, eigou-2 0x13c128; cluster C01003
// Load the two indexed model paths and configure camera position, rotation, and field of view from the selected IDX section.
void C01003(gptr<void> self, gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x110u);
    w114::save(frame,0xb0u,16u); w114::save(frame,0xb8u,17u); w114::save(frame,0xc0u,18u);
    w114::save(frame,0xc8u,19u); w114::save(frame,0xd0u,20u); w114::save(frame,0xd8u,21u);
    w114::save(frame,0xe0u,22u); w114::save(frame,0xe8u,23u); w114::save(frame,0xf0u,30u);
    w114::save(frame,0xf8u,31u);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x100u,ctx->f[20]); store<float>(frame.addr()+0x108u,ctx->f[21]);
    store<uint32_t>(self.addr+0x3cu,0u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(str505[GA2_DISC][0]));
    store<uint32_t>(frame.addr()+0xa0u,self.addr+4u);
    const gptr<const char> base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(str505[GA2_DISC][1]),gptr<const char>(0));
    const uint32_t fields=load<uint32_t>(frame.addr()+0xa0u);
    for(int32_t id=0;id<2;++id) {
        const gptr<const char> item=CIdxRead_GetStrPtrFromIdx(reader,id,gptr<const char>(0));
        (void)Libc_sprintf_C05663(frame.ptr<char>(0),gptr<const char>(str505[GA2_DISC][2]),
            static_cast<uint64_t>(base.addr),static_cast<uint64_t>(item.addr),0,0,0,0,
            0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        const uint32_t root=load<uint32_t>(rootSlot505[GA2_DISC]);
        const uint32_t model=Common_LoadAxoByKeyTail_C00430(gptr<void>(load<uint32_t>(root+4u)),
            static_cast<uint64_t>(frame.addr())).addr;
        store<uint32_t>(fields+0x20u+static_cast<uint32_t>(id)*4u,model);
    }
    const float radians=::ga2::floatFromBits(0x3c8efa34u);
    ctx->f[20]=0.f;
    ctx->f[21]=radians;
    for(int32_t index=0;index<2;++index) {
        (void)Libc_sprintf_C05663(frame.ptr<char>(0x80u),gptr<const char>(str505[GA2_DISC][3]),
            static_cast<uint64_t>(index),0,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        const float degrees=CIdxRead_GetFloatFromKey_C00267(reader,frame.ptr<const char>(0x80u),0.f);
        store<float>(self.addr+0x2cu+static_cast<uint32_t>(index)*4u,degrees*radians);
        store<float>(load<uint32_t>(frame.addr()+0xa0u)+0x30u+static_cast<uint32_t>(index)*4u,ctx->f[20]);
    }
    (void)CIdxRead_GetFloatsFromKey_C00266(reader,gptr<const char>(str505[GA2_DISC][4]),gptr<float>(self.addr),3);
    store<float>(self.addr+0x0cu,::ga2::floatFromBits(0x3f800000u));
    (void)CIdxRead_GetFloatsFromKey_C00266(reader,gptr<const char>(str505[GA2_DISC][5]),gptr<float>(self.addr+0x10u),3);
    for(uint32_t i=0;i<3u;++i)
        store<float>(self.addr+0x10u+i*4u,load<float>(self.addr+0x10u+i*4u)*radians);
    store<float>(self.addr+0x1cu,::ga2::floatFromBits(0x3f800000u));
    const float fov=CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(str505[GA2_DISC][6]),
        ::ga2::floatFromBits(0x42960000u));
    store<float>(self.addr+0x20u,fov*radians);
    const gptr<void> view=C00059(0xd0u);
    Common_InitViewParams(view);
    const uint32_t root=load<uint32_t>(rootSlot505[GA2_DISC]);
    Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(root+0xcu)),0,view);
    CIdxRead_CloseSection(reader);
    ctx->f[20]=load<float>(frame.addr()+0x100u);
    ctx->f[21]=load<float>(frame.addr()+0x108u);
}
GA2_END_DISC_NS

#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/abi.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
struct RestoreC01135 {
    uint32_t sp;
    ~RestoreC01135() {
        auto *ctx=::ga2::g_env.ctx;
        for(unsigned i=0;i<5;++i)
            ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(sp+8u*i));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+0x28u));
        ctx->f[20]=load<float>(sp+0x30u);
    }
};
}

// orig eigou-1 0x146978; cluster C01135
// Draw the selected galaxy row text, its fixed label, and the row number.
float C01135(gptr<void> self,uint64_t unk_a1,uint64_t unk_a2,int32_t index,gptr<void> panel)
{
    (void)unk_a1; (void)unk_a2;
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp=frame.addr();
    auto *ctx=::ga2::g_env.ctx;
    for(unsigned i=0;i<5;++i) w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x28u,31u);
    store<float>(sp+0x30u,ctx->f[20]);
    RestoreC01135 restore{sp};

    const uint32_t s=self.addr, p=panel.addr;
    ::ga2::abi::setScalarReg(ctx->r[17],static_cast<int64_t>(static_cast<int32_t>(p)));
    ::ga2::abi::setScalarReg(ctx->r[18],static_cast<int64_t>(static_cast<int32_t>(s)));

    constexpr uint32_t sceneSlot=0x2fe2e8u;
    uint32_t scene=load<uint32_t>(sceneSlot);
    ::ga2::abi::setScalarReg(ctx->r[16],static_cast<int64_t>(static_cast<int32_t>(scene)));
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        ::ga2::abi::setScalarReg(ctx->r[16],static_cast<int64_t>(static_cast<int32_t>(scene)));
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }

    const uint32_t row=load<uint32_t>(s+0x4cu)+static_cast<uint32_t>(index);
    const uint32_t selected=row-1u;
    ::ga2::abi::setScalarReg(ctx->r[19],static_cast<int64_t>(static_cast<int32_t>(selected)));
    const uint32_t offset=(selected*9u)<<3;
    ::ga2::abi::setScalarReg(ctx->r[20],static_cast<int64_t>(static_cast<int32_t>(offset)));
    const uint32_t record=load<uint32_t>(s+0x58u)+offset;
    const int64_t bitIndex=static_cast<int64_t>(load<int32_t>(record));
    const uint32_t sceneBits=load<uint32_t>(scene+0x1cu)+8u;
    const uint32_t hasRecord=Game_C01578(gptr<void>(sceneBits),bitIndex);
    const uint32_t alpha=(static_cast<uint32_t>(load<uint8_t>(p+0x13u))<<7)/0xffu;
    const uint32_t colour=(alpha<<24)|0x00808080u;
    const float x=load<float>(p+0x14u), y=load<float>(p+0x18u);
    const float firstX=x+44.0f, firstY=y-2.0f;
    if(hasRecord!=0u)
        (void)Common_DrawSjisTextNoOutline_C00288(0u,0x14,colour,gptr<const uint8_t>(record+4u),firstX,firstY);
    else
        (void)Common_DrawSjisTextNoOutline_C00288(0u,0x14,colour,gptr<const uint8_t>(0x3086a8u),firstX,firstY);

    const float labelX=x+32.0f;
    ctx->f[20]=2.0f;
    (void)Common_DrawSjisTextNoOutline_C00288(0u,0x14,colour,gptr<const uint8_t>(0x3086c8u),labelX,y-ctx->f[20]);
    return Common_DrawNumber_C00281(0u,0x14,colour,5u,0,static_cast<int32_t>(selected+1u),x+30.0f,y-ctx->f[20]);
}
#endif
GA2_END_DISC_NS

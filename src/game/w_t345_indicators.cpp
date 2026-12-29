// CG layout and status indicators for the model selection panel.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t stateSlot345[] = {0u,0x2e8fbcu,0u,0x2f7070u,0x2ea06cu};
    constexpr uint32_t ownerSlot345[] = {0u,0x2d2b40u,0u,0x2e0bc0u,0x2d3bc0u};
    gptr<void> ptr345(uint32_t p) { return gptr<void>(p); }
    void packedColor345(gptr<void> manager,gptr<void> object,uint32_t color)
    {
        (void)Cg_SetColor(manager,object,(color>>16)&255u,(color>>8)&255u,color&255u,color>>24);
    }
}

// orig mugen-1 0x1e0838, eigou-1 0x1ea760, eigou-2 0x1e13d0; cluster C03190
// Position the two groups of indicators and update their colors and progress.
void Game_UpdateSelectionIndicators_C03190(gptr<void> self,int32_t group,int32_t index,int32_t x,int32_t y)
{
    ::ga2::GuestFrame frame(0x90u);
    for (unsigned i=0;i<8;++i) w114::save(frame,0x30u+8u*i,16u+i);
    w114::save(frame,0x70u,30u);
    w114::save(frame,0x78u,31u);
    store<uint32_t>(frame.addr()+0x80u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    store<uint32_t>(frame.addr()+0x88u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    const uint32_t base=static_cast<uint32_t>(group)*39u;
    const uint32_t n=base+static_cast<uint32_t>(index);
    const uint32_t tableIndex=load<uint32_t>(self.addr+0x1408u+4u*n);
    const uint32_t node=load<uint32_t>(self.addr+0x78u+32u*(base+tableIndex));
    const uint32_t last=load<uint32_t>(self.addr+0x7cu+32u*n);
    const uint32_t state=load<uint32_t>(stateSlot345[GA2_DISC]);
    #if GA2_DISC_IS(EIGOU_1)
    const uint32_t color=load<uint32_t>(state+0x504u);
    constexpr uint32_t selectionOffset=0x5fcu, selectedOffset=0x4f0u, relatedOffset=0x5c4u;
#else
    const uint32_t color=load<uint32_t>(state+0x464u);
    constexpr uint32_t selectionOffset=0x554u, selectedOffset=0x450u, relatedOffset=0x524u;
#endif
    const auto manager=ptr345(load<uint32_t>(self.addr+0x48u));
    Game_SetThreeCgListsVisible(ptr345(node),1);
    Game_SetCgListPositionsFromInts_C02206(ptr345(node),x,y);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t flags=0x17cu,mask=0x10u;
    constexpr uint32_t totals[]={0x200u,0x218u,0x224u};
    constexpr uint32_t parts[]={0x208u,0x21cu,0x228u};
    constexpr uint32_t enabled[]={0x214u,0x220u,0x22cu};
#else
    constexpr uint32_t flags=0x178u,mask=GA2_DISC_IS(EIGOU_2)?0x10u:2u;
    constexpr uint32_t totals[]={0x200u,0x20cu,0x218u};
    constexpr uint32_t parts[]={0x204u,0x210u,0x21cu};
    constexpr uint32_t enabled[]={0x208u,0x214u,0x220u};
#endif
    const int32_t shiftedX=static_cast<int32_t>(static_cast<uint32_t>(x)-6u);
    const int32_t shiftedY=static_cast<int32_t>(static_cast<uint32_t>(y)-6u);
    bool showSelection=load<uint32_t>(node+0x168u)==load<uint32_t>(state+selectionOffset);
#if GA2_DISC_IS(EIGOU_2)
    if(showSelection) {
        constexpr uint32_t sceneSlot=0x2f12a8u;
        uint32_t scene=load<uint32_t>(sceneSlot);
        if(!scene) {
            scene=C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(ptr345(scene));
            store<uint32_t>(sceneSlot,scene);
        }
        const uint32_t child=load<uint32_t>(scene+0x1cu);
        showSelection=load<uint32_t>(child+0x9d98u)!=0x30003u;
    }
#endif
    if(showSelection)
    {
        (void)Cg_SetVisible(manager,ptr345(last),1);
        (void)Cg_SetColor(manager,ptr345(last),255u,255u,255u,255u);
        (void)Common_SetFloatPairIfState0Or2(manager.addr,ptr345(last),shiftedX,shiftedY);
    }
    if(load<uint32_t>(node+flags)&mask)
    {
        (void)Cg_SetVisible(manager,ptr345(last),1);
        (void)Cg_SetColor(manager,ptr345(last),255u,255u,0u,255u);
        (void)Common_SetFloatPairIfState0Or2(manager.addr,ptr345(last),shiftedX,shiftedY);
    }
    for(uint32_t i=0;i<3u;++i)
    {
        if(!load<uint32_t>(node+enabled[i])) continue;
        const auto a=ptr345(load<uint32_t>(self.addr+0x8cu+32u*n+4u*i));
        const auto b=ptr345(load<uint32_t>(self.addr+0x80u+32u*n+4u*i));
        const int32_t px=static_cast<int32_t>(static_cast<uint32_t>(x)+42u);
        const int32_t py=static_cast<int32_t>(static_cast<uint32_t>(y)+4u+12u*i);
        (void)Cg_SetVisible(manager,a,1);
        (void)Cg_SetVisible(manager,b,1);
        (void)Common_SetFloatPairIfState0Or2(manager.addr,a,px,py);
        (void)Common_SetFloatPairIfState0Or2(manager.addr,b,px,py);
        const int32_t total=load<int32_t>(node+totals[i]);
        const int32_t part=load<int32_t>(node+parts[i]);
        if(i<2u)
        {
            const int32_t percent=static_cast<int32_t>(static_cast<uint32_t>(part)*100u)/total;
            if(percent<11) packedColor345(manager,a,color);
            else if(i==0u) (void)Cg_SetColor(manager,a,255u,208u,98u,255u);
            else (void)Cg_SetColor(manager,a,32u,208u,255u,255u);
        }
        else
            (void)Cg_SetColor(manager,a,64u,240u,112u,255u);
        float totalFloat=static_cast<float>(total),partFloat=static_cast<float>(part);
        if(partFloat<0.0f) partFloat=0.0f;
        else if(totalFloat<partFloat) partFloat=totalFloat;
        (void)Common_SetFloatPairIfState0Or1_C00606(manager.addr,a,0,0);
        (void)Cg_SetFloats60(::ga2::fdivS(partFloat,totalFloat),1.0f,manager,a);
    }
    const uint32_t owner=load<uint32_t>(ownerSlot345[GA2_DISC]);
    const uint32_t selected=load<uint32_t>(load<uint32_t>(owner+0xcu)+4u*load<uint32_t>(state+selectedOffset));
    if(Game_GetWord_C02734(ptr345(selected))==0 && load<uint32_t>(load<uint32_t>(state+relatedOffset)+0x28u)==node)
    {
        const auto object=ptr345(load<uint32_t>(self.addr+0x70u));
        (void)Cg_SetVisible(manager,object,1);
        (void)Common_SetFloatPairIfState0Or2(manager.addr,object,
            static_cast<int32_t>(static_cast<uint32_t>(x)-20u),static_cast<int32_t>(static_cast<uint32_t>(y)+8u));
    }
}
GA2_END_DISC_NS

#endif

// Scene record selection and paired record updates.
#include "ga2gen.h"
#include <bit>
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace {
constexpr uint32_t gameSlots368[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t indexOffsets368[]{0x620,0x680,0x620,0x760,0x680};
int64_t signed368(uint32_t word) { return static_cast<int32_t>(word); }
uint32_t table368(uint32_t game,int32_t index) {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    return Game_GetTableWord178(gptr<void>(game),index);
#else
    return Game_GetTableWord174(gptr<void>(game),index);
#endif
}
void pair368(uint32_t game,uint32_t first,uint64_t value,uint32_t second,uint64_t key) {
#if GA2_FAMILY_IS(A)
    C06813(gptr<void>(game),signed368(first),value,signed368(second),key);
#else
    C01723(gptr<void>(game),signed368(first),value,signed368(second),key);
#endif
}
}

// orig zettai 0x1709b0, mugen-1 0x17afe8, mugen-2 0x172450, eigou-1 0x17ed50, eigou-2 0x17bb08; cluster C01924
// Choose the order of the two record values from the next random bit.
void C01924(gptr<void> self,int32_t lookupIndex) {
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t off=indexOffsets368[GA2_DISC];
    const uint32_t index=load<uint32_t>(self.addr+off);
    if(static_cast<int32_t>(index)<0) return;
    const uint32_t game=load<uint32_t>(gameSlots368[GA2_DISC]);
    const uint32_t record=table368(game,lookupIndex);
    const uint32_t other=load<uint32_t>(record+off);
    if(Common_RandomNext31()&1u) pair368(game,index,0x15,other,0x16);
    else pair368(game,other,0x16,index,0x15);
}

// orig zettai 0x171780, mugen-1 0x17c120, mugen-2 0x173220, eigou-1 0x17ff80, eigou-2 0x17cc40; cluster C01943
// Apply the selected record against table entry three.
void C01943(gptr<void> self) {
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const uint32_t off=indexOffsets368[GA2_DISC];
    const uint32_t index=load<uint32_t>(self.addr+off);
    if(static_cast<int32_t>(index)<0) return;
    const uint32_t game=load<uint32_t>(gameSlots368[GA2_DISC]);
    const uint32_t record=table368(game,3);
    pair368(game,index,0x20,load<uint32_t>(record+off),0);
}
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
using ::ga2::store;
namespace {
constexpr uint32_t framework368[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t bgm368[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t cg368[]{0x2b6640,0x2d2b40,0x2c8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t scene368[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t setting368[]{0x8b44,0x9d8d,0x8b4c,0xaea0,0x9d91};
struct Float368 {
    ::ga2::GuestFrame &frame;
    uint32_t offset;
    ~Float368() { ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(frame.addr()+offset)); }
};
void fade368() {
    const gptr<void> bg(load<uint32_t>(bgm368[GA2_DISC]));
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(bg,0.5f);
#else
    Common_BgmMgrStop_C00705(bg,0.5f);
#endif
}
void blend368() {
    Common_C00842(6);
    Common_SetBlendDefault(gptr<void>(load<uint32_t>(bgm368[GA2_DISC]+4)),2,0);
}
}

// orig zettai 0x13bc18, mugen-1 0x13cbd8, mugen-2 0x13c700, eigou-1 0x13cce0, eigou-2 0x13dac0; cluster C01013
// Advance the spinning scene and handle its selection and fade states.
void C01013(float step,gptr<void> self) {
    ::ga2::GuestFrame frame(0x30);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t foff=0x20;
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
#else
    constexpr uint32_t foff=0x28;
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,31);
#endif
    store<uint32_t>(frame.addr()+foff,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    Float368 saved{frame,foff};
    ::ga2::g_env.ctx->f[20]=step;
    const uint32_t p=self.addr;
    uint32_t framework=load<uint32_t>(framework368[GA2_DISC]);
    if(!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(framework368[GA2_DISC],framework);
    }
    const auto element=Common_ElementAddr50(gptr<void>(framework),0);
    constexpr uint32_t spin[]{0x98,0xd4,0x98,0xbc,0xd4};
    constexpr uint32_t state[]{0x6c,0xa4,0x6c,0x8c,0xa4};
    constexpr uint32_t index[]{0x44,0x80,0x48,0x68,0x80};
    constexpr uint32_t selected[]{0x58,0x94,0x5c,0x7c,0x94};
    constexpr uint32_t counts[]{0x5c,0x98,0x60,0x80,0x98};
    constexpr uint32_t clock[]{0x4c,0x88,0x50,0x70,0x88};
    constexpr uint32_t limit[]{0x50,0x8c,0x54,0x74,0x8c};
    constexpr uint32_t active[]{0x74,0xb0,0x74,0x98,0xb0};
    constexpr uint32_t listPtr[]{0x78,0xb4,0x78,0x9c,0xb4};
    constexpr uint32_t managerObj[]{0x1c,0x18,0x10,0x18,0x18};
    constexpr uint32_t secondObj[]{0,0x20,0x20,0,0x20};
    Game_UpdateTwoSpinningClumps_C01001(gptr<void>(load<uint32_t>(p+spin[GA2_DISC])),step);
    const int32_t mode=load<int32_t>(p+state[GA2_DISC]);
    const uint32_t group=load<uint32_t>(p+index[GA2_DISC]);
    const uint32_t mgr=load<uint32_t>(p+0xc);
    if(mode==0) {
        const uint32_t obj=load<uint32_t>(p+(GA2_DISC_IS(MUGEN_2)?0x18:0x10)+4*group);
        if(!Cg_TestFlag4(gptr<void>(mgr),gptr<void>(obj))) return;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(EIGOU_1)
        (void)Cg_SetVisible(gptr<void>(mgr),gptr<void>(obj),0);
#endif
        (void)Cg_Start(0.f,gptr<void>(mgr),gptr<void>(load<uint32_t>(p+managerObj[GA2_DISC]+4*group)),1);
        if(secondObj[GA2_DISC])
            (void)Cg_Start(0.f,gptr<void>(mgr),gptr<void>(load<uint32_t>(p+secondObj[GA2_DISC]+4*group)),1);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        (void)Cg_SetBit30(gptr<void>(mgr),gptr<void>(load<uint32_t>(p+0x44)),0);
#endif
        store<uint32_t>(p+state[GA2_DISC],1);
        return;
    }
    if(mode==2) {
        #if GA2_DISC_IS(ZETTAI)
        if(Common_GetNotSignBit7840_C06707(gptr<void>(load<uint32_t>(bgm368[GA2_DISC])))) return;
#else
        if(Common_WordTailNonNegative(gptr<void>(load<uint32_t>(bgm368[GA2_DISC])))) return;
#endif
        uint32_t scene=load<uint32_t>(scene368[GA2_DISC]);
        if(!scene) {
            scene=C00059(0x20).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(scene368[GA2_DISC],scene);
        }
        uint32_t choice=load<uint8_t>(load<uint32_t>(scene+0x1c)+setting368[GA2_DISC]);
        if(static_cast<int32_t>(choice)>=load<int32_t>(p+active[GA2_DISC])) choice=0;
        const uint32_t manager=load<uint32_t>(load<uint32_t>(cg368[GA2_DISC]));
        const uint32_t slot=load<uint32_t>(manager+0x34)+0x20;
        const int16_t adjustment=load<int16_t>(slot);
        ::ga2::call<void(gptr<void>,int32_t,uint32_t)>(load<uint32_t>(slot+4),
            gptr<void>(manager+adjustment),8,load<uint32_t>(load<uint32_t>(p+listPtr[GA2_DISC])+4*choice));
        store<uint32_t>(p+8,0);
        store<uint32_t>(p+clock[GA2_DISC],0);
        return;
    }
    if(mode!=1) return;
    const int32_t previous=load<int32_t>(p+selected[GA2_DISC]);
    int32_t current=previous;
    const bool confirm=Common_DispatchKeyToObjects_C00361(element,5) ||
                       Common_AnyChildVfn10_C00347(element,0x800);
    if(!confirm) {
        const int32_t count=load<int32_t>(p+counts[GA2_DISC]+4*group);
        if(Common_AnyChildVfn20ByIndex_C00363(element,1)) {
#if GA2_DISC_IS(EIGOU_2)
            current=current>0?current-1:count-1;
#else
            current=(current+count-1)%count;
#if !GA2_DISC_IS(MUGEN_1)
            if(current<0) current+=count;
#endif
#endif
            store<int32_t>(p+selected[GA2_DISC],current);
        } else if(Common_AnyChildVfn20ByIndex_C00363(element,2)) {
            current=(current+1)%count;
            store<int32_t>(p+selected[GA2_DISC],current);
        }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        else if(Common_AnyChildVfn20ByIndex_C00363(element,4)) {
            if(current!=count-1) current=(current+1)%count;
            store<int32_t>(p+selected[GA2_DISC],current);
        } else if(Common_AnyChildVfn20ByIndex_C00363(element,3)) {
            current=current==count-1?count-2:count-1;
            store<int32_t>(p+selected[GA2_DISC],current);
        }
#endif
    }
    bool exit=false,withFade=false;
    if(confirm) {
#if GA2_DISC_IS(ZETTAI)
        exit=current>=0 && current<=3;
        withFade=current!=2;
#else
        constexpr uint32_t map[]{0,0x2f9b20,0x2dee90,0x307da0,0x2fae50};
        constexpr uint32_t jumps[]{0,0x2f9c70,0x2defd0,0x307ee0,0x2fafa0};
        constexpr uint32_t first[]{0,0x13cd98,0x13c8a8,0x13ce40,0x13dc80};
        constexpr uint32_t second[]{0,0x13cdc0,0x13c8e8,0x13ce68,0x13dca8};
        const uint32_t command=load<uint32_t>(map[GA2_DISC]+4*(group*(GA2_DISC_IS(MUGEN_2)||GA2_DISC_IS(EIGOU_1)?5u:6u)+static_cast<uint32_t>(current)));
        if(command<(GA2_DISC_IS(MUGEN_1)?6u:5u)) {
            const uint32_t dest=load<uint32_t>(jumps[GA2_DISC]+4*command);
            exit=dest==first[GA2_DISC] || dest==second[GA2_DISC];
            withFade=dest==(GA2_DISC_IS(MUGEN_2)?first[GA2_DISC]:second[GA2_DISC]);
        }
#endif
    }
    if(exit) {
        blend368();
        if(withFade) fade368();
        store<uint32_t>(p+0x68+(GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_2)?0x38:GA2_DISC_IS(EIGOU_1)?0x20:0),GA2_DISC_IS(MUGEN_2)?6u:5u);
        return;
    }
    if(previous!=current) {
        Common_C00842(0);
        const int32_t count=load<int32_t>(p+counts[GA2_DISC]+4*group);
        for(int32_t i=0;i<count;++i) {
#if GA2_DISC_IS(ZETTAI)
            const uint32_t obj=load<uint32_t>(p+0x28+4*i);
            const uint32_t value=load<uint32_t>(p+(i==current?0x3c:0x40));
#else
            constexpr uint32_t rows[]{0,0x2f9b20,0x2dee90,0x307da0,0x2fae50};
            const uint32_t n=load<uint32_t>(rows[GA2_DISC]+4*(group*(GA2_DISC_IS(MUGEN_2)?5u:GA2_DISC_IS(EIGOU_1)?3u:6u)+static_cast<uint32_t>(i)));
            const uint32_t obj=load<uint32_t>(p+0x28+4*n);
            const uint32_t value=load<uint32_t>(p+(i==current?
                (GA2_DISC_IS(MUGEN_2)?0x40:GA2_DISC_IS(EIGOU_1)?0x60:0x78):(GA2_DISC_IS(MUGEN_2)?0x44:GA2_DISC_IS(EIGOU_1)?0x64:0x7c)));
#endif
            (void)Common_ReplaceReference_C00617(mgr,obj,value);
        }
    }
    if(load<int32_t>(p+active[GA2_DISC])<1) return;
    const float elapsed=load<float>(p+clock[GA2_DISC])+step;
    store<float>(p+clock[GA2_DISC],elapsed);
    if(elapsed>=load<float>(p+limit[GA2_DISC])) {
        store<uint32_t>(p+state[GA2_DISC],2);
        fade368();
    }
}
GA2_END_DISC_NS

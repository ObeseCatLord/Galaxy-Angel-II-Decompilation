// Scene model lookup and scene condition and word updates.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t35_vu.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots353[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t scene353() {
    const uint32_t slot=sceneSlots353[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
uint64_t signed353(uint32_t word) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}
}

// orig zettai 0x167d38, mugen-1 0x172720, mugen-2 0x1697d8, eigou-1 0x1763f0, eigou-2 0x173240; cluster C01796
// Resolve the model collision record in the current game and store the result.
void Game_FindCurrentModelCol_C01796(gptr<uint32_t> out,gptr<const char> path) {
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    const uint32_t game=load<uint32_t>(games[GA2_DISC]);
    const uint32_t offset=GA2_DISC_IS(EIGOU_1)?0x4d8u:GA2_FAMILY_IS(A)?0x430u:0x438u;
    const auto record=Game_GetModelColByKey_C06369(gptr<void>(game+offset),path);
    store<uint32_t>(out.addr,record.addr);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1475b8, eigou-1 0x148410, eigou-2 0x1480f0; cluster C01144
// Refresh selection flags and the two scene words for each record, then replace the selected reference.
void Game_RefreshSceneSelection_C01144(gptr<void> self) {
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    constexpr uint32_t selected=GA2_DISC_IS(EIGOU_1)?0xdcu:0xbcu;
    constexpr uint32_t count=GA2_DISC_IS(EIGOU_1)?0xe0u:0xc0u;
    constexpr uint32_t output=GA2_DISC_IS(EIGOU_1)?0xf8u:0xd8u;
    constexpr uint32_t entries=GA2_DISC_IS(EIGOU_1)?0x108u:0xe8u;
    constexpr uint32_t stride=GA2_DISC_IS(EIGOU_1)?0xbcu:GA2_DISC_IS(MUGEN_1)?0xa0u:0xb8u;
    constexpr uint32_t keyOffset=GA2_DISC_IS(EIGOU_1)?0x18u:0x14u;
    constexpr uint32_t refOffset=GA2_DISC_IS(EIGOU_1)?0xb8u:GA2_DISC_IS(MUGEN_1)?0x9cu:0xb4u;
    constexpr uint32_t indexSlots[]{0,0x2d93b4,0,0x2e7434,0x2da45c};
    constexpr uint32_t sceneOffsets[]{0,0x14,0,0xc,0x18};
    constexpr uint32_t upper=GA2_DISC_IS(EIGOU_1)?0x1830u:0x14f0u;
    constexpr uint32_t lower=GA2_DISC_IS(EIGOU_1)?0x1530u:0x11f0u;
    constexpr uint32_t firstA=GA2_DISC_IS(EIGOU_1)?0x16b0u:0x1370u;
    constexpr uint32_t firstB=GA2_DISC_IS(EIGOU_1)?0x1770u:0x1430u;
    constexpr uint32_t secondA=GA2_DISC_IS(EIGOU_1)?0x19b0u:0x1670u;
    constexpr uint32_t secondB=GA2_DISC_IS(EIGOU_1)?0x1a70u:0x1730u;
    const uint32_t selection=load<uint32_t>(self.addr+selected);
    const uint32_t out=load<uint32_t>(self.addr+output);
    const uint32_t records=load<uint32_t>(self.addr+entries);
    constexpr uint32_t outputStride=0x8cu;
    for(int32_t i=0;i<load<int32_t>(self.addr+count);++i)
        store<uint32_t>(out+static_cast<uint32_t>(i)*outputStride,selection==static_cast<uint32_t>(i));
    const uint32_t scene=scene353();
    const uint32_t data=scene+sceneOffsets[GA2_DISC];
    const auto referenceIndex=[&](uint32_t index,uint32_t aOffset,uint32_t bOffset,uint32_t record) {
        if constexpr (GA2_DISC_IS(EIGOU_1)) {
            const uint32_t mode=load<uint32_t>(record+0x10);
            if(mode==2 || mode==3) return (mode+4)*2;
        }
        const int32_t a=load<int16_t>(data+aOffset+index*2);
        const int32_t b=load<int16_t>(data+bOffset+index*2);
        return static_cast<uint32_t>((a-1)*2+b);
    };
    for(int32_t i=0;i<load<int32_t>(self.addr+count);++i) {
        const uint32_t record=records+static_cast<uint32_t>(i)*stride;
        const uint32_t dest=out+static_cast<uint32_t>(i)*outputStride;
        const uint32_t key=load<uint32_t>(record+keyOffset);
        const uint32_t bank=load<uint32_t>(indexSlots[GA2_DISC]);
        const uint32_t index=bank*32+key;
        store<uint32_t>(dest+0x64,0);
        const uint32_t low=load<uint32_t>(data+lower+index*4);
        store<uint32_t>(dest+4,low);
        if(low) {
            const uint32_t ref=referenceIndex(index,firstA,firstB,record);
            store<uint32_t>(dest+0x64,load<uint32_t>(self.addr+0xc+(GA2_DISC_IS(EIGOU_1)?0x90u:0x80u)+ref*4));
        }
        const uint32_t second=load<uint32_t>(indexSlots[GA2_DISC])*32+key;
        store<uint32_t>(dest+0x60,0);
        if(load<uint32_t>(data+upper+second*4)!=0xffffffffu) {
            const uint32_t ref=referenceIndex(second,secondA,secondB,record);
            store<uint32_t>(dest+0x60,load<uint32_t>(self.addr+0xc+0x50+ref*4));
        }
    }
    const uint32_t selectedRecord=load<uint32_t>(self.addr+entries)+selection*stride;
    (void)Common_ReplaceReference_C00617(signed353(load<uint32_t>(self.addr+4)),
        signed353(load<uint32_t>(self.addr+0x20)),signed353(load<uint32_t>(selectedRecord+refOffset)));
    Game_UpdateSceneWordPairTotal_C01145(self);
}
#endif

// orig zettai 0x201270, mugen-1 0x21a990, mugen-2 0x202d18, eigou-1 0x2275d8, eigou-2 0x21ba00; cluster C04107
// Evaluate the scene conditions for the requested entry and return their flag mask.
uint32_t Game_EvaluateSceneFlags_C04107(gptr<void> self,int64_t index) {
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19); w114::save(frame,0x20,31);
    if(index<static_cast<int64_t>(load<int32_t>(self.addr+4)) ||
       index>static_cast<int64_t>(load<int32_t>(self.addr+8))) return 0;
    constexpr uint32_t first=GA2_FAMILY_IS(A)?0x50u:0x5cu;
    constexpr uint32_t second=GA2_FAMILY_IS(A)?0x80u:0x8cu;
    constexpr uint32_t half1=GA2_FAMILY_IS(A)?0x74u:0x80u;
    constexpr uint32_t half2=GA2_FAMILY_IS(A)?0xa4u:0xb0u;
    constexpr uint32_t third=GA2_FAMILY_IS(A)?0xd8u:GA2_DISC_IS(EIGOU_1)?0xe8u:0xe4u;
    constexpr uint32_t half3=GA2_FAMILY_IS(A)?0xccu:GA2_DISC_IS(EIGOU_1)?0xdcu:0xd8u;
    const auto condition=[&](uint32_t off) {
        const uint32_t ptr=load<uint32_t>(self.addr+off);
        return !ptr || C04106(gptr<void>(ptr))!=0;
    };
    const auto bitSet=[&](uint32_t offset) {
        const auto words=Game_AddressOf5C54(gptr<void>(scene353()));
        return Game_TestBit100(words,load<int32_t>(self.addr+offset))!=0;
    };
    uint32_t flags=0;
    if(load<int16_t>(self.addr+0x14)>=0 && condition(first)) flags|=1;
    if(load<uint16_t>(self.addr+half1) && !bitSet(half1+8) && condition(second)) flags|=2;
    if(load<uint16_t>(self.addr+half2) &&
       (flags&1u)!=0) flags|=4;
    if(load<uint16_t>(self.addr+half3) && !bitSet(half3+8) && condition(third)) flags|=8;
    return flags;
}

// orig zettai 0x1f4a38, mugen-1 0x20de78, mugen-2 0x1f64f0, eigou-1 0x21a4a0, eigou-2 0x20ebd8; cluster C03917
// Prepare the view, order the models in four depth lists and draw each enabled group.
void Game_RenderSceneGroups_C03917(gptr<void> self) {
    ::ga2::GuestFrame frame(0x180);
    w114::save(frame,0x130,16); w114::save(frame,0x138,17);
    w114::save(frame,0x140,18); w114::save(frame,0x148,19);
    w114::save(frame,0x150,20); w114::save(frame,0x158,21);
    w114::save(frame,0x160,22); w114::save(frame,0x168,23);
    w114::save(frame,0x170,31);
    auto &f20=::ga2::g_env.ctx->f[20];
    const float saved20=f20;
    store<float>(frame.addr()+0x178,saved20);
    const uint32_t sp=frame.addr();
    constexpr uint32_t roots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t matrices[]{0x2e5c00,0x303300,0x2e78a0,0x311b40,0x304780};
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t counters[]{0x2cdb18,0x2ea148,0x2cf638,0x2f8248,0x2eb1f8};
    const uint32_t root=load<uint32_t>(roots[GA2_DISC]);
    const uint32_t views=load<uint32_t>(root+0xc);
    Common_SelectViewObject_C00463(gptr<void>(views),signed353(load<uint32_t>(self.addr+0x14)));
    for(uint32_t i=0;i<0x70;i+=4)
        store<uint32_t>(sp+0x30+i,load<uint32_t>(matrices[GA2_DISC]+i));
    const uint32_t view=load<uint32_t>(views+load<uint32_t>(self.addr+0x14)*4);
    const gptr<void> lights(load<uint32_t>(root+8));
    for(uint32_t i=0;i<3;++i)
        Common_SetRowPairOfElement(lights,0,i,gptr<const void>(sp+0x30+16*i),
                                   gptr<const void>(sp+0x60+16*i),1.f);
    Common_CopyFloatsToRecord90(lights,0,gptr<const void>(sp+0x90));
    Common_SelectLightSet_C00457(lights,0);
    for(uint32_t i=0;i<4;++i) {
        const uint32_t head=sp+8*i;
        store<uint32_t>(head,head); store<uint32_t>(head+4,head);
    }
    const int32_t thresholds=load<int32_t>(self.addr);
    for(int32_t i=0;i<thresholds;++i) {
        const float value=Game_GetFloat4_C03693(gptr<void>(load<uint32_t>(self.addr+4+4*i)));
        store<float>(sp+0x20+4*i,value);
    }
    const uint32_t matrix=view+0x20;
    for(uint32_t group=0;group<16;++group) {
        const uint32_t model=load<uint32_t>(self.addr+0x18+4*group);
        if(!model) continue;
        const float limit=load<float>(model+0x34);
        t35vu::multiplyRows(model+0x30,matrix,sp+0xa0,1);
        const float depth=load<float>(sp+0xa8);
        store<float>(model+0x120,depth);
        for(int32_t j=thresholds-1;j>=0;--j) {
            if(!(limit<=load<float>(sp+0x20+4*j))) continue;
            const uint32_t head=sp+8*j;
            uint32_t next=load<uint32_t>(head);
            while(next!=head && !(load<float>(next-0x48+0x120)<depth))
                next=load<uint32_t>(next);
            const uint32_t link=model+0x48;
            const uint32_t prev=load<uint32_t>(next+4);
            store<uint32_t>(link,next); store<uint32_t>(link+4,prev);
            store<uint32_t>(prev,link); store<uint32_t>(next+4,link);
            break;
        }
    }
    const auto transform=Common_AddressOfA0(gptr<void>(view));
    const uint32_t slot=frameworks[GA2_DISC];
    uint32_t framework=load<uint32_t>(slot);
    if(!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework)); store<uint32_t>(slot,framework);
    }
    const uint32_t first=GA2_FAMILY_IS(A)?0xb4u:0xb8u;
    f20=::ga2::fdivS(static_cast<float>(load<int32_t>(framework+first)),load<float>(view+0xc0));
    framework=load<uint32_t>(slot);
    const float second=::ga2::fdivS(static_cast<float>(load<int32_t>(framework+first+4)),load<float>(view+0xc4));
    Common_BuildSixRowsMulTransposed(gptr<float>(sp+0xb0),gptr<const float>(matrix),f20,second,
        load<float>(view+0xbc),load<float>(transform.addr+0xc),load<float>(transform.addr+0x10));
    store<uint32_t>(counters[GA2_DISC],0); store<uint32_t>(counters[GA2_DISC]+4,0);
    for(int32_t i=0;i<load<int32_t>(self.addr);++i) {
        const uint32_t event=load<uint32_t>(self.addr+4+4*i);
        if(!event) continue;
        const auto masks=gptr<void>(load<uint32_t>(self.addr+0x58));
        const uint32_t maskA=Game_KeyMaskOfSlotsWithFlag2Or4_C03903(masks,i);
        const uint32_t maskB=Game_KeyMaskOfSlotsWithFlag8_C03904(masks,i);
        if(!Game_DrawEventAtomics_C03687(gptr<void>(event),gptr<void>(view),sp+0xb0,maskA,maskB,0)) continue;
        const uint32_t head=sp+8*i;
        uint32_t link=load<uint32_t>(head);
        if(link!=head) {
            (void)Gs_SetZStateContext(0,0,2,0);
            (void)Gs_SetFrameMask(0,0xff000000u);
            (void)Gs_SetAlphaPreset(0,0);
            while(link!=head) {
                Game_TransformAndRenderModel_C03914(gptr<void>(link-0x48),gptr<void>(matrix));
                link=load<uint32_t>(link);
            }
        }
        // The empty-list branch also lands on the frame mask reset.
        (void)Gs_SetFrameMask(0,0);
    }
    Game_InitRecordWithDataPointers(gptr<void>(sp+0x110));
    Game_DrawLayeredImage_C01618(gptr<void>(sp+0x110));
    f20=saved20;
}
GA2_END_DISC_NS

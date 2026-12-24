// Scene transitions and post effect script selection.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t scene341[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t sceneObject341() {
    const uint32_t slot=scene341[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
int64_t signed341(uint32_t v) { return static_cast<int32_t>(v); }
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x16ec70, eigou-1 0x171aa8, eigou-2 0x16f790; cluster C01674
// Resolve the indexed scene word and classify its result.
uint32_t Game_ClassifySceneWord_C01674(gptr<void> unused,int32_t index)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    int32_t result=2;
    if(static_cast<uint32_t>(index)-1u<6u) {
        const auto words=Game_AddressOf5C54(gptr<void>(sceneObject341()));
        constexpr uint32_t keys[]{0,0x2fd1a8,0,0x30b788,0x2fe5d8};
        result=static_cast<int32_t>(Game_GetIndexedWord(words,static_cast<int32_t>(
            load<uint32_t>(keys[GA2_DISC]+static_cast<uint32_t>(index)*4u))));
    }
    if(result<=0) return 2;
    return result>=4 ? 1 : 0;
}

#endif

// orig zettai 0x13b4e8, mugen-1 0x13c288, mugen-2 0x13bf48, eigou-1 0x13c3a8, eigou-2 0x13d120; cluster C01009
// Advance the visible part, or finish the transition when the count is reached.
void Game_AdvanceVisiblePart_C01009(gptr<void> self)
{
    {
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t indexOff=0x88, countOff=0x7c, listOff=0x80, fixedOff=0x84;
    constexpr uint32_t clearOff=0x4c, otherOff=0x6c, blend=0x2b68f4;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t indexOff=0x88, countOff=0x7c, listOff=0x80, fixedOff=0x84;
    constexpr uint32_t clearOff=0x50, otherOff=0x6c, blend=0x2b83f4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t indexOff=0xac, countOff=0xa0, listOff=0xa4, fixedOff=0xa8;
    constexpr uint32_t clearOff=0x70, otherOff=0x8c, blend=0x2e0e74;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t indexOff=0xc4, countOff=0xb8, listOff=0xbc, fixedOff=0xc0;
    constexpr uint32_t clearOff=0x88, otherOff=0xa4, blend=0x2d3e74;
#else
    constexpr uint32_t indexOff=0xc4, countOff=0xb8, listOff=0xbc, fixedOff=0xc0;
    constexpr uint32_t clearOff=0x88, otherOff=0xa4, blend=0x2d2df4;
#endif
    const auto manager=gptr<void>(load<uint32_t>(self.addr+0xc));
    int32_t index=load<int32_t>(self.addr+indexOff);
    if(index>=0) {
        const uint32_t list=load<uint32_t>(self.addr+listOff);
        (void)Cg_SetVisible(manager,gptr<void>(load<uint32_t>(list+static_cast<uint32_t>(index)*4)),0);
        index=load<int32_t>(self.addr+indexOff);
        if(index>=0) store<uint32_t>(self.addr+indexOff,static_cast<uint32_t>(index)+1u);
        else store<uint32_t>(self.addr+indexOff,0);
    } else store<uint32_t>(self.addr+indexOff,0);
    index=load<int32_t>(self.addr+indexOff);
    if(index==load<int32_t>(self.addr+countOff)) {
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0xc)),
            gptr<void>(load<uint32_t>(self.addr+fixedOff)),0);
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t gate=GA2_DISC_IS(EIGOU_1)?0x2e7594:0x2da59c;
        constexpr uint32_t callbackSlot=GA2_DISC_IS(EIGOU_1)?0x2e0bc0:0x2d3bc0;
        if(!load<uint32_t>(gate)) {
            const uint32_t object=load<uint32_t>(load<uint32_t>(callbackSlot));
            const uint32_t descriptor=load<uint32_t>(object+0x34)+0x10;
            const int16_t adjust=load<int16_t>(descriptor);
            ::ga2::call<void(gptr<void>,int32_t,int32_t,gptr<void>)>(load<uint32_t>(descriptor+4),
                gptr<void>(object+static_cast<uint32_t>(adjust)),2,1,gptr<void>(object));
            return;
        }
#endif
        // The original completion path tail calls C01012 after restoring its frame.
    } else {
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0xc)),
        gptr<void>(load<uint32_t>(self.addr+fixedOff)),1);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0xc)),
        gptr<void>(load<uint32_t>(load<uint32_t>(self.addr+listOff)+static_cast<uint32_t>(index)*4)),1);
    index=load<int32_t>(self.addr+indexOff);
    Common_SetBlend(gptr<void>(load<uint32_t>(blend)),1,index==0?0x80000000u:0x80e3e3e3u,1,0.5f);
    store<uint32_t>(self.addr+clearOff,0);
    store<uint32_t>(self.addr+otherOff,0);
    return;
    }
    }
    C01012(self);
}

// orig zettai 0x1fd548, mugen-1 0x216bb0, mugen-2 0x1feff0, eigou-1 0x2235e8, eigou-2 0x2179e0; cluster C04044
// Resolve successive script records, then update the post effect selection.
uint32_t Game_SelectPostEffect_C04044(gptr<void> self,int64_t kind,int64_t key,int64_t index)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22); w114::save(frame,0x38,23); w114::save(frame,0x40,30); w114::save(frame,0x48,31);
    constexpr uint32_t dbSlots[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    uint32_t record;
    for(;;) {
        const auto words=Game_AddressOf5C54(gptr<void>(sceneObject341()));
        const uint32_t selector=Game_GetIndexedWord(words,GA2_FAMILY_IS(A)?0x14:0x18);
        const uint32_t slot=dbSlots[GA2_DISC];
        uint32_t db=load<uint32_t>(slot);
        if(!db) {
            db=C00059(0x154).addr;
            Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
            store<uint32_t>(slot,db);
        }
        const int32_t root=Game_GetWord_C03237(gptr<void>(db));
        record=Game_FindScriptElement_C03259(gptr<void>(static_cast<uint32_t>(root)),kind,key,
            signed341(selector),index).addr;
        if(!record) return 0;
        if(load<int32_t>(record)!=3) break;
        kind=0;
        key=static_cast<int32_t>(static_cast<uint32_t>(key)+1u);
        index=0;
    }
    if(kind==0) {
        const uint32_t next=static_cast<uint32_t>(index)+1u;
        constexpr uint32_t offset=GA2_DISC_IS(EIGOU_1)?0x1b3c:GA2_FAMILY_IS(A)?
            (GA2_DISC_IS(ZETTAI)?0x134:0x13c):(GA2_DISC_IS(MUGEN_1)?0x1804:0x1808);
        Game_SetHalves5C40And5C42(gptr<void>(sceneObject341()+offset),
            static_cast<uint16_t>(key),static_cast<uint16_t>(next));
#if GA2_DISC_IS(EIGOU_1)
        if(key!=0 && key!=13)
#elif GA2_DISC_IS(EIGOU_2)
        if(key!=3)
#endif
            (void)Game_CopyPostEffectRecord_C01583(gptr<void>(sceneObject341()+offset),
                static_cast<uint32_t>(key),static_cast<uint32_t>(index));
    }
    const int32_t state=load<int32_t>(record);
    if(state==1 || state==2) {
        store<uint32_t>(self.addr+0x54,state==1?3:4);
        store<uint32_t>(self.addr+0x58,load<uint32_t>(record+4));
        store<uint8_t>(self.addr+0x5c,0);
    } else if(state==0) {
        store<uint32_t>(self.addr+0x54,1);
        store<uint32_t>(self.addr+0x58,0);
        if(record+4u) {
            (void)Libc_strncpy(gptr<char>(self.addr+0x5c),gptr<const char>(record+4),0x3f);
            store<uint8_t>(self.addr+0x9b,0);
        } else store<uint8_t>(self.addr+0x5c,0);
    }
    return 1;
}
GA2_END_DISC_NS

// Wave 86: scene index loading, unit initialization and texture selection.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_FAMILY_IS(A)
// orig zettai 0x17d938, mugen-2 0x17f3d8; cluster C06883
void C06883(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    CUnit_Construct_C06839(self);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t table=0x2d5730, auxiliary=0x2d5770, descriptor=0x2d5788;
#else
    constexpr uint32_t table=0x2d7278, auxiliary=0x2d72b8, descriptor=0x2d72d0;
#endif
    store<uint32_t>(self.addr+0x2c,auxiliary);
    store<uint32_t>(self.addr+8,table);
    store<uint32_t>(self.addr+0x24,descriptor);
    for(uint32_t i=0;i<8;++i)
        ::ga2::vu0::sqc2(self.addr+0x980+16*i,::ga2::vu0::reg(0));
    ::ga2::vu0::sqc2(self.addr+0xa80,::ga2::vu0::reg(0));
    store<uint32_t>(self.addr+0x970,0);
    store<uint32_t>(self.addr+0x974,0);
}

// orig zettai 0x1dd930, mugen-2 0x1df3d8; cluster C07210
uint32_t C07210(gptr<void> self,int32_t group,int32_t index)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x00,16); w114::save(frame,0x08,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22); w114::save(frame,0x38,23);
    w114::save(frame,0x40,31);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t database=0x2d4820, cache=0x2cd9a8;
#else
    constexpr uint32_t database=0x2d6320, cache=0x2cf4c8;
#endif
    int32_t lookupGroup=group, lookupIndex=index;
    if(Game_GetGlobalWord_2cda28()) { lookupGroup=900; lookupIndex=index%100; }
    auto ensureDatabase=[]() {
        uint32_t db=load<uint32_t>(database);
        if(!db) {
            db=C00059(0x154).addr;
            Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
            store<uint32_t>(database,db);
        }
        return db;
    };
    const uint32_t db=ensureDatabase();
    const uint32_t row=Game_FindIntMapValue3236(gptr<void>(db),lookupGroup);
    gptr<void> name(0);
    if(row) name=Game_FindFixString30ByKey_C03219(gptr<void>(row),static_cast<uint32_t>(lookupIndex),1);
    if(name.addr && !load<uint8_t>(name.addr)) name=gptr<void>(0);
    if(static_cast<uint32_t>(group)==load<uint32_t>(self.addr+0x58) &&
       static_cast<uint32_t>(index)==load<uint32_t>(self.addr+0x5c)) return 1;
    if(!name.addr) return 0;
    (void)Game_FindIntMapValue3236(gptr<void>(ensureDatabase()),group);
    const auto suffix=Game_AddressOfData3232();
    const auto texture=Game_LoadCachedTexture_C03239(gptr<void>(load<uint32_t>(cache)),0,
        gptr<const char>(name.addr),suffix.addr,0);
    if(!texture.addr) return 0;
    const uint32_t previous=load<uint32_t>(self.addr+0x54);
    store<uint32_t>(self.addr+0x58,static_cast<uint32_t>(group));
    store<uint32_t>(self.addr+0x5c,static_cast<uint32_t>(index));
    if(previous) (void)Axl_ReleaseTexture_C04692(gptr<void>(previous));
    store<uint32_t>(self.addr+0x54,texture.addr);
    const uint32_t owner=load<uint32_t>(self.addr+0x48), reference=load<uint32_t>(self.addr+0x50);
    (void)Common_ReplaceReference_C00617(owner,reference,texture.addr);
    (void)Cg_SetBit30(gptr<void>(owner),gptr<void>(reference),1);
    return 1;
}
#else
// orig mugen-1 0x17c0e8, eigou-1 0x17ff48, eigou-2 0x17cc08; cluster C01942
void C01942(gptr<void> self,uint64_t value)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,31);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled=0x21c, selection=0x760;
#else
    constexpr uint32_t enabled=0x210, selection=0x680;
#endif
    if(load<int32_t>(self.addr+enabled)<=0) return;
    const int32_t index=load<int32_t>(self.addr+selection);
    if(index<0) return;
    constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    Game_ClaimPostEffectSceneRecord_C01722(gptr<void>(load<uint32_t>(games[GA2_DISC])),index,value);
}
#endif

// orig zettai 0x148568, mugen-1 0x14b3c0, mugen-2 0x148dd0, eigou-1 0x14c698, eigou-2 0x14bf48; cluster C01238
// Load the formatted index and submit the selected section's entries in order.
uint32_t C01238(uint64_t formatArg,uint64_t sectionArg)
{
    constexpr uint32_t tables[]{0x2bcf10,0x2d9410,0x2bea10,0x2e7490,0x2da4b8};
    constexpr uint32_t formats[]{0x2ddb10,0x2fa5c0,0x2df6c0,0x308970,0x2fb8b8};
    constexpr uint32_t first[]{0x2ddb38,0x2fa5e8,0x2df6e8,0x308998,0x2fb8e0};
    constexpr uint32_t second[]{0x2ddb40,0x2fa5f0,0x2df6f0,0x3089a0,0x2fb8e8};
    constexpr uint32_t special[]{0x2ddb50,0x2fa600,0x2df700,0x3089b0,0x2fb8f8};
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x160);
#else
    ::ga2::GuestFrame frame(0x150);
#endif
    w114::save(frame,0x120,16); w114::save(frame,0x128,17);
    w114::save(frame,0x130,18); w114::save(frame,0x138,19);
#if GA2_FAMILY_IS(B)
    w114::save(frame,0x140,20);
#endif
#if GA2_DISC_IS(EIGOU_1)
    w114::save(frame,0x148,21); w114::save(frame,0x150,31);
#elif GA2_FAMILY_IS(A)
    w114::save(frame,0x140,31);
#else
    w114::save(frame,0x148,31);
#endif
    if(!Common_NamedTableHasWord24OfWord0(gptr<int32_t>(tables[GA2_DISC]))) return Game_IsWord2CCA74SetFlag()!=0;
    const uint32_t sp=frame.addr();
    const gptr<::ga2::types::CIdxRead> reader(sp);
    CIdxRead_CIdxRead(gptr<void>(sp));
    (void)Libc_sprintf_C05663(gptr<char>(sp+0x20),gptr<const char>(formats[GA2_DISC]),
        formatArg,sectionArg,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)C00234(gptr<void>(sp),gptr<const char>(sp+0x20),1);
    Game_C01753();
    if(CIdxRead_OpenSection(reader,gptr<const char>(first[GA2_DISC]))) {
#if GA2_DISC_IS(EIGOU_1)
        int32_t index=0;
        for(;;) {
            const auto path=CIdxRead_GetStrPtrFromIdx(reader,index,gptr<const char>(0));
            if(path.addr) C01755(path);
            const int32_t last=CIdxRead_GetMaxId(reader);
            ++index;
            if(last<index) break;
        }
#else
        for(int32_t i=0;;++i) {
            const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0));
            if(!path.addr) break;
            C01755(path);
        }
#endif
    }
    if(CIdxRead_OpenSection(reader,gptr<const char>(second[GA2_DISC]))) {
        auto sceneType=[](int32_t index) {
            uint32_t scene=load<uint32_t>(scenes[GA2_DISC]);
            if(!scene) {
                scene=C00059(0x20).addr;
                Game_InitGalaxyScene_C00986(gptr<void>(scene));
                store<uint32_t>(scenes[GA2_DISC],scene);
            }
            const auto object=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1c)));
            return Game_GetIndexedWord(object,index);
        };
#if GA2_FAMILY_IS(A)
        uint32_t start=sceneType(0x15)*100u;
        const uint32_t type=sceneType(0x15);
        if(type==2 && CIdxRead_GetIntFromKey(reader,gptr<const char>(special[GA2_DISC]),0)) start=600;
#else
        const uint32_t setting=sceneType(0x25);
        const int32_t alternate=CIdxRead_GetIntFromKey(reader,gptr<const char>(special[GA2_DISC]),setting==0);
        uint32_t start=sceneType(0x19)*100u;
        const uint32_t type=sceneType(0x19);
        if(type==2 && alternate) start=600;
#if GA2_DISC_IS(EIGOU_1)
        else if(sceneType(0x19)==6) start=700;
#endif
#endif
        for(uint32_t i=start;;++i) {
            const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0));
            if(!path.addr) break;
            C01755(path);
        }
    }
    C00235(gptr<void>(sp));
    Common_ReleaseStoredIndex_C00229(gptr<uint32_t>(tables[GA2_DISC]));
    CIdxRead_Delete_C00251(gptr<void>(sp),2);
    return 1;
}
GA2_END_DISC_NS

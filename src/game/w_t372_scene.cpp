// Scene save/load initialization, particle settings and audio commands.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/vu0.h"
#include "ga2/fpu.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
constexpr uint32_t sceneSlots372[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t scene372()
{
    const uint32_t slot=sceneSlots372[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
uint64_t signed372(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
int32_t scaled372(uint32_t value,int32_t divisor)
{
    return std::bit_cast<int32_t>((value<<14)-value)/divisor;
}
}

// orig zettai 0x1dba50, mugen-1 0x1f40f0, mugen-2 0x1dd4f8, eigou-1 0x1fe428, eigou-2 0x1f4cd0; cluster C03524
// Read the particle parameters and convert the angular values when enabled.
void C03524(gptr<CIdxRead> reader,gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const uint32_t savedFloat=std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]);
    store<uint32_t>(frame.addr()+0x18,savedFloat);
    struct RestoreFloat {
        uint32_t address;
        ~RestoreFloat() { ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(address)); }
    } restore{frame.addr()+0x18};
    constexpr uint32_t keys[]{0x2e4f70,0x302640,0x2e6c10,0x310db8,0x303a70};
    const uint32_t key=keys[GA2_DISC], p=self.addr;
    Game_LoadParticleParameters_C03523(reader,self);
    auto integer=[&](uint32_t offset,uint32_t keyOffset) {
        store<uint32_t>(p+offset,static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(key+keyOffset),0)));
    };
    auto scalar=[&](uint32_t offset,uint32_t keyOffset) {
        store<float>(p+offset,CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(key+keyOffset),0.f));
    };
    integer(0xc0,0);
    ::ga2::g_env.ctx->f[20]=0.f;
    scalar(0xc4,8); scalar(0xc8,0x10);
    integer(0xcc,0x20); integer(0xd0,0x30);
    scalar(0xd4,0x40); integer(0xd8,0x50);
    (void)CIdxRead_GetFloatsFromKey_C00266(reader,gptr<const char>(key+0x60),gptr<float>(p+0xdc),9);
    ::ga2::vu0::sqc2(p+0xb0,::ga2::vu0::reg(0));
    (void)CIdxRead_GetFloatsFromKey_C00266(reader,gptr<const char>(key+0x70),gptr<float>(p+0xb0),3);
    if (load<uint32_t>(p+0xd8)==1) {
        const float radians=std::bit_cast<float>(0x3c8efa34u);
        store<float>(p+0xe8,load<float>(p+0xe8)*radians);
        store<float>(p+0xec,load<float>(p+0xec)*radians);
    }
}

// orig zettai 0x150780, mugen-1 0x1541e0, mugen-2 0x150fe8, eigou-1 0x155eb0, eigou-2 0x154df0; cluster C01341
// Initialize the save/load scene and select its initial state.
void C01341(gptr<void> self,uint64_t mode)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x20);
    for (unsigned i=0;i<3;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x18,31);
    constexpr uint32_t start=0xce4, state=0xcf4, byteA=0xd34, byteB=0xe34, clear=0xf38;
    constexpr uint32_t fourA=0xd10, fourB=0xd14, minusC=0xd18, minusD=0xd1c, minusE=0;
#elif GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x40);
    for (unsigned i=0;i<6;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x30,31);
    constexpr uint32_t start=0x108c, state=0x109c, byteA=0x10e0, byteB=0x11e0, clear=0x12e4;
    constexpr uint32_t fourA=0x10bc, fourB=0x10c0, minusC=0x10c4, minusD=0x10c8, minusE=0x10d8;
#else
    ::ga2::GuestFrame frame(0x40);
    for (unsigned i=0;i<6;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x30,31);
    constexpr uint32_t start=GA2_DISC_IS(MUGEN_1)?0xe20:0xe24;
    constexpr uint32_t state=start+0x10, byteA=start+0x50, byteB=start+0x150, clear=start+0x254;
    constexpr uint32_t fourA=start+0x2c, fourB=start+0x30, minusC=start+0x34, minusD=start+0x38, minusE=start+0x48;
#endif
    const uint32_t p=self.addr;
#if GA2_FAMILY_IS(A)
    store<uint32_t>(p+0xcec,1);
    (void)Common_RefFontTexture_C00275();
    store<uint32_t>(p+0xcf0,0);
    store<uint32_t>(p+0xcf4,static_cast<uint32_t>(mode));
    store<uint32_t>(p+0xcf8,0xffffffffu); store<uint32_t>(p+0xcfc,0);
    store<uint32_t>(p+0xd00,0xffffffffu); store<uint32_t>(p+0xd04,0); store<uint32_t>(p+0xd08,0);
    store<uint32_t>(p+0xd2c,0xffffffffu);
    store<uint32_t>(p+fourA,4); store<uint32_t>(p+fourB,4);
    store<uint32_t>(p+minusC,0xffffffffu); store<uint32_t>(p+minusD,0xffffffffu);
    store<uint8_t>(p+byteA,0); store<uint8_t>(p+byteB,0);
    store<uint32_t>(p+clear,0); store<uint32_t>(p+start,0);
#else
    store<uint32_t>(p+start+8,1);
    (void)Common_RefFontTexture_C00275();
    store<uint32_t>(p+start+0xc,0); store<uint32_t>(p+state,static_cast<uint32_t>(mode));
    store<uint32_t>(p+state+4,0xffffffffu);
    const uint32_t flags=load<uint32_t>(scene372()+0x1c);
    constexpr uint32_t indexOffset=GA2_DISC_IS(EIGOU_1)?0xaea4u:GA2_DISC_IS(MUGEN_1)?0x9d90u:0x9d94u;
    store<uint32_t>(p+state+8,load<uint32_t>(flags+indexOffset));
    store<uint32_t>(p+state+0xc,0xffffffffu);
    store<uint32_t>(p+state+0x10,0); store<uint32_t>(p+state+0x14,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(p+state+0x18,0);
#endif
    store<uint32_t>(p+fourA,4); store<uint32_t>(p+fourB,4);
    store<uint32_t>(p+minusC,0xffffffffu); store<uint32_t>(p+minusD,0xffffffffu);
    store<uint32_t>(p+minusE,0xffffffffu);
    store<uint8_t>(p+byteA,0); store<uint8_t>(p+byteB,0);
    store<uint32_t>(p+clear,0); store<uint32_t>(p+start,0);
#endif
    if (mode<2) {
        const auto manager=gptr<void>(load<uint32_t>(p));
        const auto object=gptr<void>(load<uint32_t>(p+4));
#if GA2_FAMILY_IS(A)
        constexpr int32_t first=0x24, second=0x23;
#else
        constexpr int32_t first=0x59, second=0x58;
#endif
        auto part=Cg_FindPart(manager,object,first);
        (void)Cg_SetBit30(manager,part,mode==1?1:0);
        part=Cg_FindPart(manager,object,second);
        (void)Cg_SetBit30(manager,part,mode==0?1:0);
        (void)Cg_SetVisible(manager,object,1);
    }
    const uint32_t stateValue=load<uint32_t>(p+state);
    if (stateValue==2) {
#if GA2_DISC_IS(MUGEN_2)
        const uint32_t flags=load<uint32_t>(scene372()+0x1c);
        if (load<uint32_t>(flags+4)) (void)Common_InitStateWordsAndClearEntries();
        else (void)Common_ResetSettingsState();
#else
        (void)Common_ResetSettingsState();
#endif
    } else if (stateValue==0) (void)Common_ClearFlagAndResetRecordTables_C00959();
    else if (stateValue==1) (void)Common_SetFlagAndResetRecordTables_C00960();
    else if (stateValue==3 || stateValue==4 || (GA2_DISC_IS(EIGOU_2) && stateValue==5)) {
#if GA2_DISC_IS(EIGOU_2)
        if (stateValue==3) (void)Common_InitStateWordsAndClearEntries();
        else {
            Game_UpdateSceneFlags_C01344(self);
            (void)Common_InitStateWordsAndClearEntries_C00949();
        }
#elif GA2_DISC_IS(MUGEN_2)
        Game_UpdateSceneFlags_C01344(self);
        (void)Common_InitStateWordsAndClearEntries_C00949();
#else
        Game_UpdateSceneFlags_C01344(self);
        (void)Common_InitStateWordsAndClearEntries_C00949();
#endif
    }
    Game_UpdateEntryObjects_C01346(self,1);
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x1eb4c8, mugen-1 0x203e58, mugen-2 0x1ecf70, eigou-2 0x204ac0; cluster C07218
// Play a sound command when its scene conditions allow it, then track its handle.
uint32_t C07218(gptr<void> self,uint64_t unused,int64_t poll,uint64_t count,gptr<uint32_t> args)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x50);
    for (unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x40,31);
    if (static_cast<uint32_t>(count)-2u>=3u) return 4;
    if (Game_DispatchEventKey_C03721(self)) return 2;
    const uint32_t p=self.addr;
    uint32_t sound=load<uint32_t>(args.addr);
    const uint32_t key=load<uint32_t>(args.addr+4);
    int32_t volume=100;
    uint32_t once=1;
    if (count>=3) {
        const int32_t requested=load<int32_t>(args.addr+8);
        volume=requested<0?0:requested>100?100:requested;
    }
    if (count>=4) once=load<uint32_t>(args.addr+12)!=0?1u:0u;
    if (static_cast<int32_t>(sound)>=0) sound &= 0xffffu;
    const uint32_t handleSlot=0xe8, timerSlot=0xec;
    constexpr uint32_t soundSlots[]{0x2b68e0,0x2d2de0,0x2b83e0,0,0x2d3e60};
    const auto manager=gptr<void>(load<uint32_t>(soundSlots[GA2_DISC]));
    if (!poll) {
        const uint32_t flags=load<uint32_t>(scene372()+0x1c);
        bool allowed=static_cast<int32_t>(key)>=0;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t flagBase=GA2_DISC_IS(ZETTAI)?0x8b3c:0x8b44;
        allowed=allowed && load<uint8_t>(flags+flagBase+4) &&
                (sound!=0 || load<uint8_t>(flags+flagBase+3));
#else
        constexpr uint32_t flagBase=GA2_DISC_IS(MUGEN_1)?0x9d85:0x9d89;
        if (allowed) allowed=Game_TestBytes4And3(gptr<void>(flags+flagBase),signed372(sound))!=0;
#endif
        if (!allowed) {
            store<uint32_t>(p+handleSlot,0);
            return 0;
        }
        const uint32_t handle=Common_PlaySoundOnFreeStream_C00652(manager,static_cast<int64_t>(static_cast<int32_t>(key)),
                                                                  scaled372(static_cast<uint32_t>(volume),100),0,0);
        store<uint32_t>(p+handleSlot,handle);
        if (once) {
            store<uint32_t>(p+timerSlot,0);
            return 1;
        }
        return 0;
    }
    if (Common_IsSlotFlagSet(manager,signed372(load<uint32_t>(p+handleSlot)))) return 1;
    return 1.f<load<float>(p+timerSlot)?0u:1u;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x203d08, eigou-2 0x204970; cluster C07315
// Switch the BGM entry and mark its scene flag.
uint32_t C07315(uint64_t unused0,uint64_t unused1,uint64_t poll,int64_t count,gptr<uint32_t> args)
{
    (void)unused0; (void)unused1;
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    if (!count || count>=6) return 4;
    if (poll) return 0;
    const uint32_t index=load<uint32_t>(args.addr);
    const float fadeOut=count>=2?static_cast<float>(load<int32_t>(args.addr+4))/1000.f:0.5f;
    const float fadeIn=count>=3?static_cast<float>(load<int32_t>(args.addr+8))/1000.f:0.f;
    const uint32_t level=count>=4?static_cast<uint32_t>(scaled372(load<uint32_t>(args.addr+12),200)):0x1fffu;
    const uint64_t once=count>=5?(load<uint32_t>(args.addr+16)!=0?1u:0u):1u;
    constexpr uint32_t bgm=GA2_DISC_IS(MUGEN_1)?0x2d2df0:0x2d3e70;
    (void)Game_SwitchBgmEntry_C00696(gptr<void>(load<uint32_t>(bgm)),signed372(index),level,level,once,fadeOut,fadeIn);
    const uint32_t flags=load<uint32_t>(scene372()+0x1c);
    (void)Game_SetBitInFlagArray(gptr<void>(flags+(GA2_DISC_IS(EIGOU_2)?0xcu:8u)),signed372(index),1);
    return 0;
}
#endif
GA2_END_DISC_NS

// t337: scene sound selection, text slots and background effects.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlot[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t sceneFlag[]{0x8b40,0x9d89,0x8b48,0xae9c,0x9d8d};
constexpr uint32_t flagBase[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
constexpr uint32_t soundSlot[]{0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
constexpr uint32_t resourceSlot[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t textureSlot[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
uint64_t signedAddress(uint32_t address)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address)));
}
uint32_t scene()
{
    const uint32_t slot=sceneSlot[GA2_DISC];
    uint32_t value=load<uint32_t>(slot);
    if(!value) {
        value=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(value));
        store<uint32_t>(slot,value);
    }
    return value;
}
uint32_t play(int64_t sound,int32_t volume)
{
    return Common_PlaySoundOnFreeStream_C00652(gptr<void>(load<uint32_t>(soundSlot[GA2_DISC])),
                                               sound,volume,0,0);
}
int32_t volumeScale(int32_t volume,int32_t divisor)
{
    const uint32_t scaled=(static_cast<uint32_t>(volume)<<14)-static_cast<uint32_t>(volume);
    return static_cast<int32_t>(scaled)/divisor;
}
}
 
// orig zettai 0x14c4d0, mugen-1 0x14fa18, mugen-2 0x14cd38, eigou-1 0x151288, eigou-2 0x150630; cluster C01284
// Select a sound from the scene's indexed table and store the stream handle.
void C01284(gptr<void> self,int32_t index)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0x0,16); w114::save(frame,0x8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19); w114::save(frame,0x20,31);
    const uint32_t current=scene();
    int32_t sound=-1;
    if(load<uint8_t>(load<uint32_t>(current+0x1c)+sceneFlag[GA2_DISC])) {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t stateBase=0x100, modeBase=0x140, randomBase=0x130, table=0x654;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t stateBase=0xf0, modeBase=0x130, randomBase=0x120, table=0xb50;
#else
        constexpr uint32_t stateBase=0xe0, modeBase=0x120, randomBase=0x110, table=0xb20;
#endif
        const uint32_t offset=static_cast<uint32_t>(index)<<2;
        const uint32_t group=load<uint32_t>(self.addr+stateBase+offset)-1u;
        // Row and mode use the indexed pointer biased by eight bytes.
        const uint32_t entry=self.addr+offset+8u;
        const uint32_t row=load<uint32_t>(entry+stateBase+0x10u);
        const int32_t mode=load<int32_t>(entry+modeBase);
        if(mode>0) {
            const int32_t column=static_cast<int32_t>(static_cast<uint32_t>(mode)+8u);
            if(column<16)
                sound=load<int32_t>(self.addr+table+4u*((group*2u+row)*16u+static_cast<uint32_t>(column)));
        } else {
            const int32_t level=load<int32_t>(self.addr+randomBase+offset);
            const uint32_t column=level<1?0u:level<4?3u:6u;
            const int32_t random=static_cast<int32_t>(Axl_NextRandomFromGlobalState());
            const uint32_t cell=(group*2u+row)*16u+static_cast<uint32_t>(random%3)+column;
            sound=load<int32_t>(self.addr+table+4u*cell);
        }
    }
    uint32_t handle=0;
    if(sound>=0)
        handle=Common_PlaySoundOnFreeStream_C00652(gptr<void>(load<uint32_t>(soundSlot[GA2_DISC])),
                                                  sound,GA2_DISC_IS(EIGOU_1)?0x1fff:0x3fff,0,0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr+0x1bc,handle);
#elif GA2_FAMILY_IS(B)
    store<uint32_t>(self.addr+0x1ac,handle);
#else
    store<uint32_t>(self.addr+0x184,handle);
#endif
}

// orig zettai 0x1d50a8, mugen-1 0x1ed2e0, mugen-2 0x1d6b50, eigou-1 0x1f7390, eigou-2 0x1edec0; cluster C03377
// Replace the effect node using the indexed resource, or release it for a negative index.
void C03377(gptr<void> self,int64_t index)
{
    if(index<0) {
        Game_ReleaseEffectNode_C03396(self);
        return;
    }
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0x0,16); w114::save(frame,0x8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,31);
    uint32_t db=load<uint32_t>(resourceSlot[GA2_DISC]);
    if(!db) {
        db=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(resourceSlot[GA2_DISC],db);
    }
    const auto record=Game_AddressOf14(gptr<void>(db));
    const uint64_t suffix=Game_ReturnArg0(signedAddress(record.addr));
    const auto path=Game_ElementAddr28(record,static_cast<int32_t>(index));
    const uint32_t old=load<uint32_t>(self.addr+0x90);
    if(old) {
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(self.addr+0x4c)),gptr<void>(old));
        store<uint32_t>(self.addr+0x90,0);
    }
    const auto texture=Game_LoadCachedTexture_C03239(gptr<void>(load<uint32_t>(textureSlot[GA2_DISC])),
        1,gptr<const char>(path.addr),suffix,0);
    gptr<void> node(0);
    if(texture.addr) {
        node=OpenGObj(gptr<void>(load<uint32_t>(self.addr+0x4c)),gptr<const char>(path.addr),texture,0,0x6d6);
        Common_ReleasePoolNode_C00195(signedAddress(texture.addr));
    }
    store<uint32_t>(self.addr+0x90,node.addr);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x4c)),node,1);
    store<uint32_t>(self.addr+0xa8,static_cast<uint32_t>(index));
}

// orig zettai 0x1dce20, mugen-1 0x1f54c0, mugen-2 0x1de8c8, eigou-2 0x1f60a0; cluster C07208
// Set up a text slot and optionally replace its sound handle.
#if !GA2_DISC_IS(EIGOU_1)
void C07208(float first,float second,gptr<void> self,uint64_t slot,int32_t kind,
            gptr<const char> text,uint32_t color,uint32_t reset,int64_t flag,
            int64_t sound,int32_t volume,uint32_t value)
{
    if(slot>=4) return;
    ::ga2::GuestFrame frame(0x60);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,19);
    w114::save(frame,0x30,20); w114::save(frame,0x38,21);
    w114::save(frame,0x40,22); w114::save(frame,0x48,23);
    w114::save(frame,0x50,30); w114::save(frame,0x58,31);
    const uint32_t index=static_cast<uint32_t>(slot)*0xa0u;
    const uint32_t record=self.addr+index;
    store<float>(record+0x54,first);
    store<float>(record+0x58,second);
    store<uint32_t>(record+0x64,value);
    store<uint32_t>(record+0x68,static_cast<uint32_t>(kind));
    store<uint32_t>(record+0x60,0);
    store<uint32_t>(record+0x6c,color);
    const uint32_t current=scene();
#if GA2_FAMILY_IS(A)
    const uint32_t flags=load<uint32_t>(current+0x1c)+flagBase[GA2_DISC];
    if(!load<uint8_t>(flags+4) || (!flag && !load<uint8_t>(flags+3))) sound=-1;
#else
    if(!Game_TestBytes4And3(gptr<void>(load<uint32_t>(current+0x1c)+flagBase[GA2_DISC]+4u),flag))
        sound=-1;
#endif
    const uint32_t timing=kind==1?1u:kind==2?2u:0u;
    (void)Libc_strncpy(gptr<char>(record+0x70),text,0x80);
    store<uint8_t>(record+0xef,0);
    const uint32_t block=load<uint32_t>(record+0x50);
    Game_SetupTextEntries(gptr<void>(block),gptr<const uint8_t>(record+0x70),0x12,color,1,timing);
    if(!reset) Game_ResetTextEntries(gptr<void>(block));
    const uint32_t old=load<uint32_t>(record+0x5c);
    if(old) {
        Common_ActivateSlot(gptr<void>(load<uint32_t>(soundSlot[GA2_DISC])),static_cast<int32_t>(old));
        store<uint32_t>(record+0x5c,0);
    }
    if(sound>=0) {
        const uint32_t handle=play(sound,volumeScale(volume,100));
        store<uint32_t>(record+0x5c,handle);
    }
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x1ff838; cluster C03556
// Set up a timed text slot; derive its rate from the parsed entry count when enabled.
void C03556(float first,float second,float duration,gptr<void> self,uint64_t slot,int32_t kind,
            gptr<const char> text,uint32_t color,uint32_t reset,int64_t flag,int64_t sound,
            int32_t volume,uint32_t value)
{
    if(slot>=4) return;
    ::ga2::GuestFrame frame(0x70);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,19);
    w114::save(frame,0x30,20); w114::save(frame,0x38,21);
    w114::save(frame,0x40,22); w114::save(frame,0x48,23);
    w114::save(frame,0x50,30); w114::save(frame,0x58,31);
    uint32_t bits;
    const float saved=::ga2::g_env.ctx->f[20];
    std::memcpy(&bits,&saved,4);
    store<uint32_t>(frame.addr()+0x60,bits);
    // The original keeps duration in f20 across calls. Preserve its exact bits.
    struct SavedFloat {
        uint32_t bits;
        ~SavedFloat() { std::memcpy(&::ga2::g_env.ctx->f[20],&bits,4); }
    } restore{bits};
    ::ga2::g_env.ctx->f[20]=duration;
    const uint32_t record=self.addr+static_cast<uint32_t>(slot)*0xa0u;
    store<float>(record+0x54,first);
    store<uint32_t>(record+0x64,value);
    store<float>(record+0x58,second);
    store<uint32_t>(record+0x68,static_cast<uint32_t>(kind));
    store<uint32_t>(record+0x60,0);
    store<uint32_t>(record+0x6c,color);
    const uint32_t current=scene();
    if(!Game_TestBytes4And3(gptr<void>(load<uint32_t>(current+0x1c)+0xae98),flag))
        sound=-1;
    const uint32_t timing=kind==1?1u:kind==2?2u:0u;
    (void)Libc_strncpy(gptr<char>(record+0x70),text,0x80);
    store<uint8_t>(record+0xef,0);
    const uint32_t mode=load<uint8_t>(load<uint32_t>(current+0x1c)+0xae98);
    const int32_t length=Game_ParseTextToScratch(gptr<const uint8_t>(record+0x70));
    const uint32_t block=load<uint32_t>(record+0x50);
    float rate;
    if(duration>0.f && mode!=2 && length>0)
        rate=::ga2::fdivS(duration,static_cast<float>(length));
    else
        rate=load<float>(0x310368+4u*mode);
    Game_SetFloat1C18IfNotNegative(gptr<void>(block),rate);
    Game_SetupTextEntries(gptr<void>(block),gptr<const uint8_t>(record+0x70),0x12,color,1,timing);
    if(!reset) Game_ResetTextEntries(gptr<void>(block));
    const uint32_t old=load<uint32_t>(record+0x5c);
    if(old) {
        Common_ActivateSlot(gptr<void>(load<uint32_t>(soundSlot[GA2_DISC])),static_cast<int32_t>(old));
        store<uint32_t>(record+0x5c,0);
    }
    if(sound>=0) {
        // The original uses volume * 16384 - volume, divided by 200.
        const uint32_t handle=play(sound,volumeScale(volume,200));
        store<uint32_t>(record+0x5c,handle);
    }
}
#endif
GA2_END_DISC_NS

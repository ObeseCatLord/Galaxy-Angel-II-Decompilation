#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t gameSlots409[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t galaxy409[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t gateBytes409[]{0x8b40,0x9d89,0x8b48,0xae9c,0x9d8d};
#if GA2_FAMILY_IS(A)
constexpr uint32_t displayOffset409=0x660, enabledOffset409=0x6f4, soundOffset409=0x6f8, textOffset409=0x828;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t displayOffset409=0xc6c, enabledOffset409=0xd84, soundOffset409=0xd88, textOffset409=0xecc;
#else
constexpr uint32_t displayOffset409=0xb00, enabledOffset409=0xb98, soundOffset409=0xb9c, textOffset409=0xce0;
#endif
uint32_t galaxyScene409()
{
    const uint32_t slot=galaxy409[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) { scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene)); store<uint32_t>(slot,scene); }
    return scene;
}
}
// orig zettai 0x164c90, mugen-1 0x16ef40, mugen-2 0x166730, eigou-1 0x171fa0, eigou-2 0x16fa60; cluster C01679
// Create or clear the displayed scene entry and its associated text.
void C01679(uint64_t unused,int64_t mode,uint64_t key,int32_t number,uint64_t unused2,uint32_t style,uint64_t texture,uint64_t text)
{
    (void)unused; (void)unused2;
    // The callback wrapper forwards guest v0 even though this handler is void.
    const auto leaveWord = [](uint32_t word) {
        if (auto *ctx = ::ga2::g_env.ctx)
            ::ga2::abi::setScalarReg(ctx->r[2], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))));
    };
    bool tailApply=false, tailHide=false;
    uint32_t tailObject=0;
    {
        ::ga2::GuestFrame frame(0x40);
        for(unsigned i=0;i<6;++i) w114::save(frame,8*i,16+i);
        w114::save(frame,0x30,31);
        if(mode==0) {
            uint32_t game=load<uint32_t>(gameSlots409[GA2_DISC]);
            (void)C02530(gptr<void>(load<uint32_t>(game+displayOffset409)),key,texture,style,
                         static_cast<uint64_t>(static_cast<int64_t>(number%100)));
            const uint32_t scene=galaxyScene409(), data=load<uint32_t>(scene+0x1c);
            game=load<uint32_t>(gameSlots409[GA2_DISC]);
            const uint32_t sceneFlag=load<uint8_t>(data+gateBytes409[GA2_DISC]);
            if(load<uint32_t>(game+soundOffset409) && sceneFlag) {
#if GA2_FAMILY_IS(A)
                Game_UpdateModelVoice_C06833(gptr<void>(0x37),0);
#else
                Game_UpdateVoiceReference_C01873(gptr<void>(0x37),0);
#endif
            }
            if(text) {
                game=load<uint32_t>(gameSlots409[GA2_DISC]);
                Game_SetupTextEntriesOfWord164(gptr<void>(load<uint32_t>(game+textOffset409)),gptr<const uint8_t>(static_cast<uint32_t>(text)));
            }
            game=load<uint32_t>(gameSlots409[GA2_DISC]);
            tailObject=load<uint32_t>(game+textOffset409); tailApply=true;
        } else if(mode==2 || mode==3) {
            uint32_t game=load<uint32_t>(gameSlots409[GA2_DISC]);
            if(load<uint32_t>(game+enabledOffset409)) {
                Game_InitListNodesWithWord90_C02537(gptr<void>(load<uint32_t>(game+displayOffset409)),key);
                if(text) {
                    game=load<uint32_t>(gameSlots409[GA2_DISC]);
                    const auto object=gptr<void>(load<uint32_t>(game+textOffset409));
                    if(mode==2) { tailObject=object.addr; tailHide=true; }
                    else {
#if GA2_FAMILY_IS(A)
                        Game_C06836(object,static_cast<int64_t>(key),0);
#else
                        leaveWord(Game_SetCgVisibleIfModeMatches(object,static_cast<int64_t>(key),0));
#endif
                    }
                }
            } else {
                leaveWord(0u);
            }
        } else {
            leaveWord(mode < 2 ? 1u : 3u);
        }
    }
    if(tailApply) {
#if GA2_FAMILY_IS(A)
        leaveWord(Game_ApplySavedCg_C06835(gptr<void>(tailObject),static_cast<uint32_t>(key)));
#else
        leaveWord(Game_ApplySavedCg_C01889(gptr<void>(tailObject),key));
#endif
    } else if(tailHide) {
#if GA2_FAMILY_IS(A)
        Game_C06836(gptr<void>(tailObject),static_cast<int64_t>(key),0);
#else
        leaveWord(Game_SetCgVisibleIfModeMatches(gptr<void>(tailObject),static_cast<int64_t>(key),0));
#endif
    }
}
GA2_END_DISC_NS

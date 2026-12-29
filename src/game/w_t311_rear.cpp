// t311: rear view manager state changes.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t122.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t rearSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
}

// orig zettai 0x1a48c8, mugen-1 0x1b2188, mugen-2 0x1a6368, eigou-1 0x1b7d00, eigou-2 0x1b2d20; cluster C02622
// Update rear view handlers using the current game's selected entries.
void CSLGRearViewManager_vfn_4(gptr<void> self)
{
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,31);
    constexpr uint32_t roots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    auto root=[&] { return load<uint32_t>(roots[GA2_DISC]); };
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t flag=0x5e0;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t flag=0x540;
#else
    constexpr uint32_t flag=0x530;
#endif
    Game_SetFlagBit1(gptr<void>(load<uint32_t>(root()+flag)),0);
    if(load<uint32_t>(self.addr+4)) return;
    const uint32_t slot=rearSlots[GA2_DISC];
    uint32_t bank=load<uint32_t>(slot);
    if(!bank) { bank=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(bank)); store<uint32_t>(slot,bank); }
    const auto children=Common_ElementAddr50(gptr<void>(bank),0);
#if GA2_FAMILY_IS(B)
    const uint32_t node=Game_GetTableWord178(gptr<void>(root()),static_cast<int32_t>(load<uint32_t>(root()+0x554)));
#elif GA2_FAMILY_IS(C)
    const uint32_t node=Game_GetTableWord174(gptr<void>(root()),static_cast<int32_t>(load<uint32_t>(root()+0x5fc)));
#else
    const uint32_t node=Game_GetTableWord174(gptr<void>(root()),static_cast<int32_t>(load<uint32_t>(root()+0x544)));
#endif
    auto dispatch=[&](int32_t n) { return Common_DispatchKeyToObjects_C00361(children,Game_GetIndexIfWord71C(gptr<void>(root()),n)); };
    auto ask=[&](int32_t n) { return Common_AnyChildVfn08ByIndex_C00360(children,Game_GetIndexIfWord71C(gptr<void>(root()),n)); };
#if GA2_FAMILY_IS(A)
    if(dispatch(0x16) && load<uint32_t>(root()+0x7c8))
    {
        Game_UpdateModelVoice_C06833(gptr<void>(0x39),0);
        Game_SetWordMember_C01697(gptr<void>(root()),0);
    }
    const int32_t index=Game_GetIndexIfWord71C(gptr<void>(root()),0x19);
    store<uint32_t>(node+0xac4,Common_AnyChildVfn08ByIndex_C00360(children,index));
    if(dispatch(7)) {
        if(load<uint32_t>(root()+0x5f8)) (void)Game_SetFlag4AndRunHandlers_C01711(gptr<void>(root()));
        else (void)Game_ClearFlag4AndRunHandlers_C01712(gptr<void>(root()));
    }
#else
#if GA2_FAMILY_IS(C)
    constexpr uint32_t active=0xe6c, pending=0xda0, state=0x720, mode=0xb50, timer=0x21c, final=0xb90;
#else
    constexpr uint32_t active=0xc80, pending=0xca0, state=0x648, mode=0xa50, timer=0x210, final=0xa84;
#endif
    if(load<uint32_t>(root()+active) && !load<uint32_t>(node+pending))
    {
        if(dispatch(0x16)) {
            Game_UpdateVoiceReference_C01873(gptr<void>(0x39),0);
            Game_SetWordMember_C01697(gptr<void>(root()),0);
        }
#if GA2_FAMILY_IS(B)
        else {
            uint32_t value=0;
            if(dispatch(5)) value=1;
            else if(dispatch(0x22)) value=2;
            if(value) {
                if(load<uint32_t>(node+0x378))
                    Game_StopVoiceIfEmpty_C02571(gptr<void>(load<uint32_t>(root()+0x524)));
                else {
                    const uint32_t p=load<uint32_t>(root()+0x524);
                    store<uint32_t>(p+0x34,value); store<uint32_t>(p+0x38,8);
                    (void)Game_SetFlag8AndRunHandlers_C01709(gptr<void>(root()));
                    Game_SetWordMember_C01697(gptr<void>(root()),0);
                    Game_UpdateVoiceReference_C01873(gptr<void>(0x3d),0);
                }
            }
        }
#endif
    }
#if GA2_FAMILY_IS(C)
    constexpr uint32_t phase=0x720;
#else
    constexpr uint32_t phase=0x648;
#endif
    if(static_cast<int32_t>(load<uint32_t>(node+phase))<6 && load<uint32_t>(node+mode)!=2 &&
       static_cast<int32_t>(load<uint32_t>(node+timer))>0)
    {
        if(ask(0x19) || ask(0x1a)) {
#if GA2_FAMILY_IS(C)
            store<uint32_t>(node+0xd88,1);
#else
            store<uint32_t>(node+0xc88,1);
#endif
        }
    }
    if(dispatch(7)) {
        if(load<uint32_t>(root()+final)) (void)Game_SetFlag4AndRunHandlers_C01711(gptr<void>(root()));
        else (void)Game_ClearFlag4AndRunHandlers_C01712(gptr<void>(root()));
    }
#endif
}
GA2_END_DISC_NS

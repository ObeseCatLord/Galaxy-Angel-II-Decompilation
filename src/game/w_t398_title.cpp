// Title scene state and transition dispatch.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
// orig zettai 0x13b328, mugen-1 0x13c030, mugen-2 0x13bbb8, eigou-1 0x13c158, eigou-2 0x13cd68; cluster C01008
void CScene_Title_vfn_2(::ga2::gptr<void> self,float dt)
{
    using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
    constexpr uint32_t managerSlots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t waitSlots[]{0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
    constexpr uint32_t tables[]{0,0x2f9b20,0x2dee90,0x307da0,0x2fae50};
    constexpr uint32_t flagOffsets[]{0,0x9d94,0,0xaea8,0x9d98};
    constexpr bool compact=GA2_FAMILY_IS(A);
    constexpr uint32_t stateOff=GA2_DISC_IS(EIGOU_1)?0x88u:compact?0x68u:0xa0u;
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,31);
#else
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
#endif
    auto *ctx=::ga2::g_env.ctx;
    const uint32_t floatSlot=compact?0x10:0x20;
    store<float>(frame.addr()+floatSlot,ctx->f[20]);
    struct Restore { uint32_t p; R5900Context *ctx; ~Restore() { ctx->f[20]=load<float>(p); } } restore{frame.addr()+floatSlot,ctx};
    ctx->f[20]=dt;
    const uint32_t s=self.addr;
    if(!load<uint32_t>(s+8)) return;
    const uint32_t state=load<uint32_t>(s+stateOff);
    const uint32_t first=GA2_DISC_IS(MUGEN_2)?2u:1u;
    if(state==first) C01011(self,dt);
#if GA2_DISC_IS(EIGOU_1)
    else if(state==first+1) Common_C01023();
    else if(state==first+2) ReturnImmediately_C01024();
#else
    else if(state==first+1) C06722(self,dt);
    else if(state==first+2) C06724(self,dt);
#endif
    else if(state==first+3) C01013(dt,self);
    else if(state==first+4) {
        if(!Common_HasWord4(gptr<void>(load<uint32_t>(waitSlots[GA2_DISC]))))
            store<uint32_t>(s+stateOff,GA2_DISC_IS(MUGEN_2)?7u:6u);
    } else if(GA2_DISC_IS(EIGOU_2) && state==7) {
        if(!Common_HasWord4(gptr<void>(load<uint32_t>(waitSlots[GA2_DISC])))) {
            store<uint32_t>(s+8,0);
            const uint32_t object=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC]));
            const uint32_t entry=load<uint32_t>(object+0x34)+0x20;
            const uint32_t adjusted=object+static_cast<int32_t>(load<int16_t>(entry));
            ::ga2::call<void(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(entry+4),gptr<void>(adjusted),12,0);
        }
    } else if(state==(GA2_DISC_IS(MUGEN_2)?7u:6u)) {
        uint32_t action=0,argument=0,slot=0;
        if(GA2_DISC_IS(ZETTAI)) {
            const int32_t selected=load<int32_t>(s+0x58);
            if(selected==0) { action=2; argument=1; slot=0x10; }
            else if(selected==1) { store<uint32_t>(s+8,0); action=9; argument=1; slot=0x20; }
            else if(selected==2) { store<uint32_t>(s+8,0); action=5; slot=0x20; }
            else if(selected==3) { action=10; slot=0x10; }
        } else {
            const uint32_t row=load<uint32_t>(s+(GA2_DISC_IS(MUGEN_2)?0x48:GA2_DISC_IS(EIGOU_1)?0x68:0x80));
            const uint32_t column=load<uint32_t>(s+(GA2_DISC_IS(MUGEN_2)?0x5c:GA2_DISC_IS(EIGOU_1)?0x7c:0x94));
            const uint32_t index=load<uint32_t>(tables[GA2_DISC]+4u*(row*(GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_2)?6u:5u)+column));
            switch(index) {
            case 0: action=2; argument=GA2_DISC_IS(EIGOU_2)?2:1; slot=0x10; break;
            case 1: store<uint32_t>(s+8,0); action=9; argument=1; slot=0x20; break;
            case 2: store<uint32_t>(s+8,0); action=5; slot=0x20; break;
            case 3: action=10; slot=0x10; break;
            case 4:
#if GA2_DISC_IS(MUGEN_2)
                store<uint32_t>(s+8,0); action=12; argument=1; slot=0x20;
#elif !GA2_DISC_IS(ZETTAI)
                {
                    uint32_t scene=load<uint32_t>(sceneSlots[GA2_DISC]);
                    if(!scene) { scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene)); store<uint32_t>(sceneSlots[GA2_DISC],scene); }
                    store<uint32_t>(load<uint32_t>(scene+0x1c)+flagOffsets[GA2_DISC],0x10001);
                    action=13; slot=0x10;
                }
#endif
                break;
            case 5: if(GA2_DISC_IS(MUGEN_1)) { store<uint32_t>(s+8,0); action=12; slot=0x20; } break;
            default: break;
            }
        }
        if(action) {
            const uint32_t object=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC]));
            const uint32_t entry=load<uint32_t>(object+0x34)+slot;
            const uint32_t adjusted=object+static_cast<int32_t>(load<int16_t>(entry));
            ::ga2::call<void(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(entry+4),gptr<void>(adjusted),action,argument);
        }
    }
    Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(s+0xc)));
}
GA2_END_DISC_NS

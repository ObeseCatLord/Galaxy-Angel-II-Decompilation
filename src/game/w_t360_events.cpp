// Event mode commands for resource selection, effect transitions and interface motion.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t eventSlots[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t interfaceSlots[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t listedSlots[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
uint32_t handles360()
{
    const uint32_t slot=handleSlots[GA2_DISC];
    uint32_t table=load<uint32_t>(slot);
    if (!table) {
        table=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slot,table);
    }
    return table;
}
struct SavedFloat360 {
    ::ga2::GuestFrame &frame;
    uint32_t bits;
    explicit SavedFloat360(::ga2::GuestFrame &f):frame(f),
        bits(std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20])) {
        store<uint32_t>(frame.addr()+0x30u,bits);
    }
    ~SavedFloat360() {
        ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(frame.addr()+0x30u));
    }
};
}

#if GA2_DISC_IS(EIGOU_1)
// orig zettai -, mugen-1 -, mugen-2 -, eigou-1 0x1f8ce0, eigou-2 -; cluster C03412
// Replace the effect immediately or retain the previous effect for a transition.
void C03412(gptr<void> self,uint64_t key,int64_t force)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const auto previous=[&]() {
        return static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr+0x0c)));
    };
    if (force) {
        const uint32_t pending=load<uint32_t>(self.addr+0x14);
        if (pending) {
            Game_DestroyPanel_C03311(gptr<void>(pending),3);
            store<uint32_t>(self.addr+0x14,0);
        }
        if (previous()==key) return;
        const uint32_t current=load<uint32_t>(self.addr+0x10);
        store<uint32_t>(self.addr+0x0c,static_cast<uint32_t>(key));
        if (current) Game_DestroyPanel_C03311(gptr<void>(current),3);
        const auto effect=Game_CreateAdvEffect_C03407(load<uint32_t>(self.addr+8),key);
        store<uint32_t>(self.addr+0x10,effect.addr);
        store<uint32_t>(self.addr+0x34,(key&0x2000000u)?0x3f333333u:0x3f800000u);
        return;
    }
    if (previous()==key) return;
    const uint32_t pending=load<uint32_t>(self.addr+0x14);
    if (pending) Game_DestroyPanel_C03311(gptr<void>(pending),3);
    const uint32_t current=load<uint32_t>(self.addr+0x10);
    store<uint32_t>(self.addr+0x0c,static_cast<uint32_t>(key));
    store<uint32_t>(self.addr+0x14,current);
    const auto effect=Game_CreateAdvEffect_C03407(load<uint32_t>(self.addr+8),key);
    store<uint32_t>(self.addr+0x3c,0);
    const uint32_t oldRate=load<uint32_t>(self.addr+0x34);
    store<uint32_t>(self.addr+0x10,effect.addr);
    store<uint32_t>(self.addr+0x50,0x3f199999u);
    store<uint32_t>(self.addr+0x38,oldRate);
    store<uint32_t>(self.addr+0x34,(key&0x2000000u)?0x3f333333u:0x3f800000u);
    if (current) Game_SetBit0ClearWordA0(gptr<void>(current),0);
}
#endif

// orig zettai 0x1eadb0, mugen-1 0x2035f0, mugen-2 0x1ec858, eigou-1 0x20edc8, eigou-2 0x204258; cluster C03756
// Request a resource or poll the two listed objects and update the CG visibility.
uint32_t C03756(gptr<void> self,uint64_t unused,uint64_t flag,uint64_t count,gptr<int32_t> args)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x28,31);
    if (count!=1) return 4;
    const uint32_t table=handles360();
    const uint32_t entry=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(self.addr+0x14));
    const int32_t key=load<int32_t>(args.addr);
    const auto listed=[]() { return gptr<void>(load<uint32_t>(listedSlots[GA2_DISC])); };
    if (!flag) {
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)|4u);
        Game_ClearListedKeyOfTwo(listed());
        Game_RequestAdvEventResource_C03374(gptr<void>(entry),key,1);
        Game_ClearListedMask2OfTwo(listed());
    }
    if (Game_AllListedNodesStateOnePair(listed(),1)) {
        C03377(gptr<void>(entry),key);
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)&~4u);
        Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34)),
                      gptr<void>(load<uint32_t>(self.addr+0x38)),0);
        return 0;
    }
    if (Game_GetBit0Of16_6(self))
        Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x34)),
                      gptr<void>(load<uint32_t>(self.addr+0x38)),1);
    return 1;
}

// orig zettai 0x1eefe0, mugen-1 0x2080b0, mugen-2 0x1f0a98, eigou-1 0x214610, eigou-2 0x208e10; cluster C03830
// Set the rate of an event entry and dispatch its pending key.
uint64_t C03830(uint64_t self,uint64_t unused1,uint64_t unused2,uint64_t count,
                gptr<uint32_t> args)
{
    (void)unused1; (void)unused2;
    {
        ::ga2::GuestFrame frame(0x40u);
        for (unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
        w114::save(frame,0x28,31);
        SavedFloat360 saved(frame);
        if (count!=2) return 4;
        const float rate=::ga2::fdivS(static_cast<float>(load<int32_t>(args.addr+4)),1000.0f);
        ::ga2::g_env.ctx->f[20]=rate;
        const uint32_t table=handles360();
        const uint64_t index=static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(args.addr)));
        const uint32_t slot=eventSlots[GA2_DISC];
        uint32_t event=load<uint32_t>(slot);
        if (!event) {
            constexpr uint32_t size=GA2_DISC_IS(EIGOU_1)?0x138u:GA2_FAMILY_IS(A)?0xf8u:0x100u;
            event=C00059(size).addr;
            AdvMode_CEventMode_CEventMode(gptr<void>(event));
            store<uint32_t>(slot,event);
        }
        const uint32_t handle=Game_GetTableWord14(gptr<void>(event),5);
        const uint32_t entry=HandleTable_GetValue(gptr<void>(table),handle);
        ::ga2::g_env.ctx->f[12]=rate;
        Game_C03563(gptr<void>(entry),index);
    }
    return Game_DispatchAndClearEventKey_C03722(gptr<void>(static_cast<uint32_t>(self)),0);
}

// orig zettai 0x1e7cf8, mugen-1 0x2003d8, mugen-2 0x1e97a0, eigou-1 0x20ad80, eigou-2 0x200fd8; cluster C03718
// Start a motion only when the linked player has no active word at +0x30.
void C03718(gptr<void> self,gptr<const char> name,uint64_t motionName,uint64_t flag)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i=0;i<7;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x38,31);
    const uint32_t player=load<uint32_t>(self.addr+8);
    if (Common_GetWord30(gptr<void>(player))) return;
    const uint32_t bits=load<uint32_t>(self.addr+4);
    store<uint32_t>(self.addr+4,flag?(bits|1u):(bits&~1u));
    const uint32_t table=handles360();
    const uint32_t slot=interfaceSlots[GA2_DISC];
    uint32_t manager=load<uint32_t>(slot);
    if (!manager) {
        manager=C00059(GA2_DISC_IS(EIGOU_1)?0x4cu:0x48u).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(slot,manager);
    }
    const uint32_t handle=Game_GetTableWord4OrDefault(gptr<void>(manager),0);
    const uint32_t entry=HandleTable_GetValue(gptr<void>(table),handle);
    Game_SetBit0OfWord48_C03626(gptr<void>(entry),static_cast<int64_t>(flag));
    (void)C04504(gptr<void>(load<uint32_t>(self.addr+8)),name,motionName,0,gptr<void>(0));
}
GA2_END_DISC_NS

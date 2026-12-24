// t311: interface event mode state transitions.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t banks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t tables[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t caches[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    constexpr uint32_t vtables[]{0x2d6150,0x2f2968,0x2d7c98,0x300ba8,0x2f3a28};
    constexpr uint32_t words[]{0x2e53f8,0x302ad0,0x2e7098,0x311250,0x303f00};
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t stateOff=0x48, movieSlot=0x2fe484, cacheSize=0x4c;
#else
    constexpr uint32_t stateOff=0x44, cacheSize=0x48;
#endif
    uint32_t bank311()
    {
        uint32_t p=load<uint32_t>(banks[GA2_DISC]);
        if(!p) {
            p=C00059(0xc8).addr;
            CFramework_Init_C00296(gptr<void>(p));
            store<uint32_t>(banks[GA2_DISC],p);
        }
        return p;
    }
    uint64_t interfaceCall(uint32_t state, uint32_t method, const ::ga2::GuestFrame &frame)
    {
        uint32_t table=load<uint32_t>(tables[GA2_DISC]);
        if(!table) {
            table=C00059(0x144c).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(tables[GA2_DISC],table);
        }
        uint32_t cache=load<uint32_t>(caches[GA2_DISC]);
        if(!cache) {
            cache=C00059(cacheSize).addr;
            store<uint32_t>(cache,vtables[GA2_DISC]);
            for(uint32_t off=4; off<=(GA2_DISC_IS(EIGOU_1)?0x44u:0x40u); off+=4)
                store<uint32_t>(cache+off,0);
            store<uint32_t>(caches[GA2_DISC],cache);
        }
        const uint32_t key=load<uint32_t>(frame.addr()+state*4u);
        const uint32_t handle=Game_GetTableWord4OrDefault(gptr<void>(cache),key);
        const uint32_t object=HandleTable_GetValue(gptr<void>(table),handle);
        const uint32_t entry=load<uint32_t>(object+8)+method;
        const int16_t adjust=load<int16_t>(entry);
        return ::ga2::call<uint64_t(gptr<void>)>(load<uint32_t>(entry+4),
                   gptr<void>(object+static_cast<uint32_t>(static_cast<int32_t>(adjust))));
    }
    void resetInterface(gptr<void> self)
    {
        store<uint32_t>(self.addr+stateOff,0xffffffffu);
        const auto child=Common_ElementAddr50(gptr<void>(bank311()),0);
        store<uint32_t>(child.addr+0x40,0);
    }
}

// orig zettai 0x1e61a0, mugen-1 0x1fe880, mugen-2 0x1e7c48, eigou-1 0x209110, eigou-2 0x1ff480; cluster C03699
void Game_UpdateInterfaceEventMode_C03699(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<7;++i) w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x48,31);
    store<uint64_t>(frame.addr(),load<uint64_t>(words[GA2_DISC]));
    const uint32_t bank=bank311();
    const auto child=Common_ElementAddr50(gptr<void>(bank),1);
    const bool active=Common_AnyChildVfn10_C00347(child,0x400)!=0;
    const uint32_t old=load<uint32_t>(self.addr+stateOff);
    if(!active) {
        if(static_cast<int32_t>(old)<0) return;
        if(interfaceCall(old,0x30,frame)!=0) return;
        resetInterface(self);
        return;
    }
    const uint32_t next=old+1u;
    store<uint32_t>(self.addr+stateOff,next);
    if(next<2u) {
#if GA2_DISC_IS(EIGOU_1)
        uint32_t movie=load<uint32_t>(movieSlot);
        if(!movie) {
            movie=C00059(0xc).addr;
            Common_InitMovieManager(gptr<void>(movie));
            store<uint32_t>(movieSlot,movie);
        }
        if(Common_GetWord30OfWord4(gptr<void>(movie))==1) {
            if(static_cast<int32_t>(old)>=0) (void)interfaceCall(old,0x28,frame);
            resetInterface(self);
            return;
        }
#endif
        store<uint32_t>(Common_ElementAddr50(gptr<void>(bank311()),0).addr+0x40,1);
        // The negative old state takes the path that reloads the incremented word.
        (void)interfaceCall(static_cast<int32_t>(old)<0?next:old,0x20,frame);
    } else if(static_cast<int32_t>(old)>=0) {
        (void)interfaceCall(old,0x28,frame);
    }
    resetInterface(self);
}
GA2_END_DISC_NS

// Indexed names and event panel initialization.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <algorithm>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

// Read a section's display name and its indexed name vector.
// orig zettai 0x1caac8, mugen-1 0x1e2598, mugen-2 0x1cc568, eigou-1 0x1ec4d8, eigou-2 0x1e3178; cluster C03212
uint32_t C03212(gptr<void> dest,gptr<const char> prefix,gptr<const char> path,uint64_t section)
{
    constexpr uint32_t keys[]{0x2cd97c,0x2e9fa0,0x2cf49c,0x2f8090,0x2eb050};
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x20,16); w114::save(frame,0x28,17);
    w114::save(frame,0x30,18); w114::save(frame,0x38,19);
    w114::save(frame,0x40,31);
    const uint32_t sp=frame.addr();
    const auto reader=gptr<CIdxRead>(sp);
    CIdxRead_CIdxRead(gptr<void>(sp));
    if(!C00252(gptr<void>(sp),prefix,path,1)) {
        CIdxRead_Delete_C00251(gptr<void>(sp),2);
        return 0;
    }
    if(!CIdxRead_OpenSection(reader,gptr<const char>(static_cast<uint32_t>(section)))) {
        CIdxRead_CloseSection(reader);
        CIdxRead_Delete_C00251(gptr<void>(sp),2);
        return 0;
    }
    const auto name=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(load<uint32_t>(keys[GA2_DISC])),gptr<const char>(0));
    if(name.addr) {
        const uint32_t length=std::min(Libc_strlen(name),30u);
        store<uint16_t>(dest.addr+0x20,static_cast<uint16_t>(length));
        (void)Libc_memcpy(dest,gptr<const void>(name.addr),length);
        store<uint8_t>(dest.addr+length,0);
    } else {
        store<uint8_t>(dest.addr,0);
        store<uint16_t>(dest.addr+0x20,0);
    }
    (void)Game_LoadNameVecFromIdx_C03213(reader,gptr<void>(dest.addr+0x28));
    CIdxRead_CloseSection(reader);
    CIdxRead_Delete_C00251(gptr<void>(sp),2);
    return 1;
}

// Initialize the event panel task and its record pool.
// orig zettai 0x202998, mugen-1 0x21c088, mugen-2 0x204440, eigou-1 0x228d40, eigou-2 0x21d0f8; cluster C04134
void C04134(gptr<void> self,uint64_t value)
{
    constexpr uint32_t first[]{0x2d6520,0x2f2d38,0x2d8068,0x300f78,0x2f3df8};
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
        (void)Common_ConstructTaskBase_C00086(self,0x17,0);
        store<uint32_t>(self.addr+0x48,static_cast<uint32_t>(value));
        store<uint32_t>(self.addr+8,first[GA2_DISC]);
        store<uint32_t>(self.addr+0x24,first[GA2_DISC]+0x40);
        store<uint32_t>(self.addr+0x2c,first[GA2_DISC]+0x28);
    }
    Game_InitEventPanelPool_C04126(self);
}

// Start the default half-second transition for the supplied rectangle.
// orig zettai 0x1d5cd0, mugen-1 0x1edf10, mugen-2 0x1d7778, eigou-1 0x1f7fc0, eigou-2 0x1eeaf0; cluster C03393
void C03393(gptr<void> self,uint64_t rectangle)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,31);
    C03376(0.5f,0.f,self,-1,rectangle,0);
}

#if GA2_DISC_IS(EIGOU_1)
// Replace the current effect when the key changes, then initialize its transition parameters.
// orig zettai -, mugen-1 -, mugen-2 -, eigou-1 0x1f8bb0, eigou-2 -; cluster C03411
void C03411(gptr<void> self,int64_t flags,int64_t key)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t p=self.addr;
    const auto signedKey=static_cast<int64_t>(load<int32_t>(p+0xc));
    if(signedKey!=key) {
        const uint32_t pending=load<uint32_t>(p+0x14);
        if(pending) Game_DestroyPanel_C03311(gptr<void>(pending),3);
        const uint32_t current=load<uint32_t>(p+0x10);
        const int64_t resource=load<int32_t>(p+8);
        store<uint32_t>(p+0xc,static_cast<uint32_t>(key));
        store<uint32_t>(p+0x14,current);
        const auto effect=Game_CreateAdvEffect_C03407(static_cast<uint64_t>(resource),static_cast<uint64_t>(key));
        const uint32_t previous=load<uint32_t>(p+0x14);
        store<uint32_t>(p+0x10,effect.addr);
        store<uint32_t>(p+0x3c,0);
        if(previous) Game_SetBit0ClearWordA0(gptr<void>(previous),0);
    }
    store<uint32_t>(p+0x34,(static_cast<uint64_t>(key)&0x2000000u)?0x3f333333u:0x3f800000u);
    const uint32_t rate=load<uint32_t>(0x2f80f8u+static_cast<uint32_t>(flags)*4u);
    store<uint32_t>(p+0x44,6); store<uint32_t>(p+0x40,2);
    store<uint32_t>(p,load<uint32_t>(p)|2u);
    store<uint32_t>(p+0x2c,rate); store<uint32_t>(p+0x30,0x43f00000u);
    store<uint32_t>(p+0x54,load<uint32_t>(p+0x1c));
    store<uint32_t>(p+0x58,load<uint32_t>(p+0x20));
    store<uint32_t>(p+0x48,0x3f000000u); store<uint32_t>(p+0x4c,0x3e999999u);
    store<uint32_t>(p+0x50,0x3f199999u); store<uint32_t>(p+0x5c,0);
}
#endif
GA2_END_DISC_NS

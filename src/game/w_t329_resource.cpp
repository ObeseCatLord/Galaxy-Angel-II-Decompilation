// t329: camera model state and adventure resource requests.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t38.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t90.h"
#include "ga2/data_addr_wave_t329.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t sx329(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
uint32_t db329() {
    uint32_t db=load<uint32_t>(kData_Ptr_2d4820);
    if(!db) {
        db=C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kData_Ptr_2d4820,db);
    }
    return db;
}
void format329(uint32_t dst,uint32_t fmt,uint64_t a2,uint32_t a3) {
    (void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(fmt),a2,sx329(a3),
        0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
}
}
// orig zettai 0x16b4f8, mugen-1 0x175f18, mugen-2 0x16cf98, eigou-1 0x179bd8, eigou-2 0x176a38; cluster C01844
// Reset the camera model pair when the game state differs from the cached word.
void CSLGCamera_vfn_2(gptr<void> self) {
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,31u);
    const uint32_t game=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t state=Game_GetWord448(gptr<void>(game));
    if(load<uint32_t>(self.addr+0x140u)==state) return;
    const uint32_t next=Game_GetWord448(gptr<void>(load<uint32_t>(kData_GamePtr_2cca6c)));
    store<uint32_t>(self.addr+0x140u,next);
    Game_ResetModelPair_C01846(self);
#else
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,31u);
    const uint32_t game=load<uint32_t>(kData_GamePtr_2cca6c);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off=0x4f0u;
#else
    constexpr uint32_t off=0x450u;
#endif
    const uint32_t cached=load<uint32_t>(self.addr+0x140u);
    const uint32_t state=load<uint32_t>(game+off);
    if(cached==state) return;
    store<uint32_t>(self.addr+0x140u,state);
    Game_ResetModelPair_C01846(self);
#endif
}
// orig zettai 0x1d6ff0, mugen-1 0x1ef638, mugen-2 0x1d8a98, eigou-1 0x1f9700, eigou-2 0x1f0218; cluster C03419
// Change a matching slot and request its resource string when present.
void Game_SetAdvResourceSlot_C03419(gptr<void> self,int64_t key,int64_t value,uint64_t user) {
    ::ga2::GuestFrame f(0xb0u);
    w114::save(f,0x80u,16u); w114::save(f,0x88u,17u); w114::save(f,0x90u,18u);
    w114::save(f,0x98u,19u); w114::save(f,0xa0u,20u); w114::save(f,0xa8u,31u);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t start=0x80u, count=3u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t start=0xb0u, count=6u;
#else
    constexpr uint32_t start=0x90u, count=4u;
#endif
    uint32_t i=0u;
    for(;i<count;++i)
        if(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(self.addr+start+8u*i)))==key) break;
    if(i==count) return;
    const uint32_t slot=self.addr+start+8u*i+4u;
    if(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(slot)))==value) return;
    store<uint32_t>(slot,static_cast<uint32_t>(value));
    const int32_t lookup=key<0 ? 0 : static_cast<int32_t>(key);
    const uint32_t node=Game_FindIntMapValue3236(gptr<void>(db329()),lookup);
    const auto base=Game_AddressOfData3232();
    const auto str=Game_FindFixString30ByKey_C03218(gptr<void>(node),static_cast<uint32_t>(value),1u);
    if(str.addr) {
        format329(f.addr(),kData_FmtChange329,sx329(base.addr),str.addr);
        (void)Game_RequestFileCacheEntry_C03247(gptr<void>(load<uint32_t>(kData_Word_2cd9a8_t90)),0,f.ptr<const char>(0u),user);
    }
}
// orig zettai 0x1d4860, mugen-1 0x1eca90, mugen-2 0x1d6300, eigou-1 0x1f6b40, eigou-2 0x1ed670; cluster C03374
// Request the indexed resource, then reset the event associated with handle-table slot 1.
void Game_RequestAdvEventResource_C03374(gptr<void> self,int32_t key,uint64_t user) {
    (void)self; // the original obtains the database from the global
    ::ga2::GuestFrame f(0xb0u);
    w114::save(f,0x80u,16u); w114::save(f,0x88u,17u); w114::save(f,0x90u,18u);
    w114::save(f,0x98u,19u); w114::save(f,0xa0u,31u);
    const auto base=Game_AddressOf14(gptr<void>(db329()));
    const uint64_t arg=Game_ReturnArg0(sx329(base.addr));
    const auto str=Game_ElementAddr28(base,key);
    if(str.addr) {
        format329(f.addr(),kData_FmtStart329,arg,str.addr);
        (void)Game_RequestFileCacheEntry_C03247(gptr<void>(load<uint32_t>(kData_Word_2cd9a8_t90)),1,f.ptr<const char>(0u),user);
    }
    uint32_t handles=load<uint32_t>(kData_Ptr_HandleTable_t104);
    if(!handles) {
        handles=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(kData_Ptr_HandleTable_t104,handles);
    }
    uint32_t event=load<uint32_t>(kData_Ptr_EventMode_t104);
    if(!event) {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t size=0xf8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t size=0x138u;
#else
        constexpr uint32_t size=0x100u;
#endif
        event=C00059(size).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(kData_Ptr_EventMode_t104,event);
    }
    const uint32_t handle=Game_GetTableWord14(gptr<void>(event),1u);
    const uint32_t entry=HandleTable_GetValue(gptr<void>(handles),handle);
    Game_ResetEntryPairs(gptr<void>(entry));
}
GA2_END_DISC_NS

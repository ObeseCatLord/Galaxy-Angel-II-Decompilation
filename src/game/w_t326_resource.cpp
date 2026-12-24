// t326: staff roll resource requests and interface Cg state.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
    uint64_t sx326(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    constexpr uint32_t db326[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    constexpr uint32_t fmt326[]{0x2e6870,0x304000,0x2e8510,0x312868,0x305490};
    constexpr uint32_t cache326[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
    constexpr uint32_t root326[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t handles326[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t iface326[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
}

// orig zettai 0x206a98, mugen-1 0x220260, mugen-2 0x208548, eigou-1 0x22cf38, eigou-2 0x2212d0; cluster C04204
// Request a resource by index, formatting its name only for a nonempty element.
uint32_t Game_RequestStaffRollResource_C04204(gptr<void> unused,int32_t index,uint64_t user)
{
    (void)unused;
    ::ga2::GuestFrame frame(0xb0);
    w114::save(frame,0x80,16); w114::save(frame,0x88,17);
    w114::save(frame,0x90,18); w114::save(frame,0x98,19);
    w114::save(frame,0xa0,31);
    uint32_t db=load<uint32_t>(db326[GA2_DISC]);
    if(!db) {
        db=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(db326[GA2_DISC],db);
    }
    const auto record=Game_AddressOf14(gptr<void>(db));
    const uint64_t name=Game_ReturnArg0(sx326(record.addr));
    const auto element=Game_ElementAddr28(record,index);
    if(!element.addr) return 0;
    (void)Libc_sprintf_C05663(frame.ptr<char>(0),gptr<const char>(fmt326[GA2_DISC]),
        name,sx326(element.addr),0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)Game_RequestFileCacheEntry_C03247(gptr<void>(load<uint32_t>(cache326[GA2_DISC])),1,frame.ptr<const char>(0),user);
    return 1;
}

// orig zettai 0x1f6b08, mugen-1 0x20fff8, mugen-2 0x1f85c0, eigou-1 0x21c620, eigou-2 0x210d58; cluster C03937
// Update the interface Cg pair from the hit record and its range.
void Game_UpdateAdvCgFromHit_C03937(gptr<void> self)
{
    uint32_t object=0;
    int32_t hit=-1;
    bool tail=false, tailRun=false;
    {
        ::ga2::GuestFrame frame(0x30);
        w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
        w114::save(frame,0x18,19); w114::save(frame,0x20,20);
        w114::save(frame,0x28,31);
        const uint32_t first=load<uint32_t>(load<uint32_t>(load<uint32_t>(root326[GA2_DISC])+0xc));
        if(static_cast<int8_t>(load<uint8_t>(self.addr+4))>=0)
            hit=Game_FindHitRecordOfHandle_C03969(self);
        if(hit>=0 && !Game_RaHandleNodeNearFloat_C03867(gptr<void>(first))) hit=-1;
        Game_SetWordsByQuotient_C03923(gptr<void>(load<uint32_t>(self.addr+0x10)),hit);
        uint32_t table=load<uint32_t>(handles326[GA2_DISC]);
        if(!table) {
            table=C00059(0x144c).addr; Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(handles326[GA2_DISC],table);
        }
        uint32_t iface=load<uint32_t>(iface326[GA2_DISC]);
        if(!iface) {
            iface=C00059(GA2_DISC_IS(EIGOU_1)?0x4c:0x48).addr;
            AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(iface));
            store<uint32_t>(iface326[GA2_DISC],iface);
        }
        const uint32_t handle=Game_GetTableWord4OrDefault(gptr<void>(iface),1);
        object=HandleTable_GetValue(gptr<void>(table),handle);
        if(!object) return;
        if(!Game_GetBit1OfWord4(self) && hit>=0) {
            const int32_t index=Game_LookupGroupedEntry_C03890(gptr<void>(load<uint32_t>(self.addr+0x14)),
                hit,load<int32_t>(self.addr+0x74));
            if(index>=0) {
                Game_ChangeAdvResource_C03338(gptr<void>(object),index);
                tail=true;
            } else tailRun=true;
        }
        if(!tail && !tailRun) Game_RunCgStateAt70(gptr<void>(object));
    }
    if(tailRun) Game_RunCgStateAt70(gptr<void>(object));
    if(tail) Game_SwitchCgPair_C03339(gptr<void>(object),0);
}
GA2_END_DISC_NS

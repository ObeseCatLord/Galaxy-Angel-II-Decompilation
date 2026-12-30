// t325: adventure interface and resource slot changes.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t handles325[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t interface325[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t db325[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t cache325[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
constexpr uint32_t format325[]{0x2e4d48,0x302418,0x2e69e8,0x310b90,0x303848};
uint64_t sx325(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
}
// orig zettai 0x1d43a8, mugen-1 0x1ec5d8, mugen-2 0x1d5e48, eigou-1 0x1f65c8, eigou-2 0x1ed1b8; cluster C03371
// Resolve the interface manager's handle and switch its CG state.
void Game_UpdateInterfaceCg_C03371(gptr<void> self)
{
    ::ga2::GuestFrame f(0x30);
    for(unsigned i=0;i<4;++i) w114::save(f,8*i,16+i);
    w114::save(f,0x20,31);
    const uint32_t hs=handles325[GA2_DISC], is=interface325[GA2_DISC];
    uint32_t table=load<uint32_t>(hs);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(hs,table);
    }
    uint32_t mgr=load<uint32_t>(is);
    if(!mgr) {
        mgr=C00059(GA2_DISC_IS(EIGOU_1)?0x4c:0x48).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(mgr));
        store<uint32_t>(is,mgr);
    }
    const uint32_t handle=Game_GetTableWord4OrDefault(gptr<void>(mgr),1);
    const uint32_t obj=HandleTable_GetValue(gptr<void>(table),handle);
    if((load<uint32_t>(self.addr+0x48)&6)==2 && !Game_TestFirstTwoCandidates_C03385(self)) {
        Game_ChangeAdvResource_C03338(gptr<void>(obj),static_cast<int32_t>(load<uint32_t>(self.addr+0xa0)));
        Game_SwitchCgPair_C03339(gptr<void>(obj),1);
    } else {
        Game_RunCgStateAt70(gptr<void>(obj));
    }
}
// orig zettai 0x1d6d40, mugen-1 0x1ef350, mugen-2 0x1d87e8, eigou-1 0x1f9418, eigou-2 0x1eff30; cluster C03418
// Request a formatted resource for a slot and update the two word entries.
void Game_SetAdvResourceSlot_C03418(gptr<void> self,int32_t slot,uint32_t key,uint32_t word,uint64_t suffix)
{
    ::ga2::GuestFrame f(GA2_FAMILY_IS(A)?0x1d0:0x1e0);
    const uint32_t save=GA2_FAMILY_IS(A)?0x180:0x190;
    for(unsigned i=0;i<8;++i) w114::save(f,save+8*i,16+i);
    w114::save(f,save+0x40,30); w114::save(f,save+0x48,31);
    const uint32_t base=GA2_DISC_IS(EIGOU_1)?0xb0:GA2_FAMILY_IS(A)?0x80:0x90;
    const int32_t old=Game_FindWordInStride8Table(self,static_cast<int32_t>(key));
    const uint32_t dest=self.addr+base+static_cast<uint32_t>(slot)*8;
    if(old==slot && load<uint32_t>(dest+4u)==word) return;
    if(old==slot) store<uint32_t>(dest+4u,word);
    auto moveSlot=[&] {
        const uint32_t prev=self.addr+base+static_cast<uint32_t>(old)*8;
        store<uint32_t>(prev,0xffffffff); store<uint32_t>(prev+4,0);
        store<uint32_t>(dest,key); store<uint32_t>(dest+4,word);
    };
    // A move can reuse the resource already loaded in the source slot.
    if(old>=0 && old!=slot && load<uint32_t>(self.addr+base+static_cast<uint32_t>(old)*8+4)==word) {
        moveSlot();
        return;
    }
    if(old<0) { store<uint32_t>(dest,key); store<uint32_t>(dest+4,word); }
    uint32_t db=load<uint32_t>(db325[GA2_DISC]);
    if(!db) {
        db=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(db325[GA2_DISC],db);
    }
    const int32_t lookup=GA2_FAMILY_IS(A)?static_cast<int32_t>(key):
        (static_cast<int32_t>(key)<0?0:static_cast<int32_t>(key));
    const uint32_t value=Game_FindIntMapValue3236(gptr<void>(db),lookup);
    // The three branches use separate buffers for update, move and insertion.
    // A missing name skips the request but still commits the slot change.
    if(GA2_FAMILY_IS(A) || value) {
        const auto data=Game_AddressOfData3232();
        const auto str=Game_FindFixString30ByKey_C03218(gptr<void>(value),word,1);
        if(str.addr) {
            const uint32_t buf=f.addr()+(old<0?0x100u:old==slot?0u:0x80u);
            (void)Libc_sprintf_C05663(gptr<char>(buf),gptr<const char>(format325[GA2_DISC]),
                sx325(data.addr),sx325(str.addr),0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            (void)Game_RequestFileCacheEntry_C03247(gptr<void>(load<uint32_t>(cache325[GA2_DISC])),
                0,gptr<const char>(buf),GA2_FAMILY_IS(A)?suffix:sx325(static_cast<uint32_t>(suffix)));
        }
    }
    if(old>=0 && old!=slot) {
        moveSlot();
    }
}
GA2_END_DISC_NS

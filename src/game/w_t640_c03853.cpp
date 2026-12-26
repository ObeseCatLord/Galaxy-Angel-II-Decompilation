#include "ga2gen.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace { constexpr uint32_t kDbSlot640[5]={0x002d4820u,0x002f0e70u,0x002d6320u,0x002ff000u,0x002f1f30u}; constexpr uint32_t kDbRoot640[5]={0x007eb970u,0x00509490u,0x007ed600u,0x00517d20u,0x0050a910u}; constexpr uint32_t kSection640[5]={0x002e5878u,0x00302f78u,0x002e7518u,0x003117b8u,0x003043f8u}; inline void setRa640(uint64_t v){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],v);} }
// orig zettai 0x1ef9f0, mugen-1 0x208e18, mugen-2 0x1f14a8, eigou-1 0x215440, eigou-2 0x209b78; cluster C03853
// Initializes the resource task, opens its indexed asset, and stores the resolved object.
void C03853(gptr<void> self,uint32_t value,gptr<void> resources)
{
    ::ga2::GuestFrame frame(0x30u);w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);w114::save(frame,0x10u,w114::kS2);w114::save(frame,0x18u,w114::kS3);w114::save(frame,0x20u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);const uint32_t dbSlot=kDbSlot640[GA2_DISC];
    constexpr uint32_t vtables[]={0x2d61d8,0x2f29f0,0x2d7d20,0x300c30,0x2f3ab0};
    constexpr uint32_t entries[]={0x1ef9f0,0x208e18,0x1f14a8,0x215440,0x209b78};
    constexpr uint32_t entry=entries[GA2_DISC], vt=vtables[GA2_DISC];
    setRa640(entry+0x30u);
    Common_ConstructTaskBase_C00086(self,0x1eu,0u);
    const auto put=[&](uint32_t offset,uint32_t word){store<uint32_t>(self.addr+offset,word);};
    put(8,vt+0x58); put(0x24,vt+0x98); put(0x2c,vt+0x80);
    put(0x50,0); put(0x54,0); put(0x58,0); put(0x5c,0x3f800000u);
    put(0x60,0); put(0x24,vt+0x40); put(8,vt); put(0x2c,vt+0x28);
    put(0x70,value); put(0x74,0x41f00000u); put(0x78,1); put(0x7c,0xffffffffu);
    put(0x80,resources.addr); put(0x84,0);
    uint32_t db=load<uint32_t>(dbSlot);
    put(0x88,load<uint32_t>(kDbRoot640[GA2_DISC]));
    if(!db){
        setRa640(entry+0xd4u);
        db=C00059(0x154u).addr;
        setRa640(entry+0xe0u);
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(dbSlot,db);
    }
    setRa640(entry+0xecu);
    const auto idx=gptr<CIdxRead>(Game_GetWord150(gptr<void>(db)));
    setRa640(entry+0x100u);
    (void)CIdxRead_OpenSection(idx,gptr<const char>(kSection640[GA2_DISC]));
    setRa640(entry+0x110u);
    const auto asset=CIdxRead_GetStrPtrFromIdx(idx,0,gptr<const char>(0));
    setRa640(entry+0x11cu);
    CIdxRead_CloseSection(idx);
    setRa640(entry+0x130u);
    put(0x84,C00546(resources,asset,1u,0u).addr);
    setRa640(callerRa);
}
GA2_END_DISC_NS

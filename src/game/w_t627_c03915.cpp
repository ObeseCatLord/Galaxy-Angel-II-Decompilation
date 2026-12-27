#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/bits.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
struct C03915Config { uint32_t dbSlot, dbSection, floorPointerSlot, basePointerSlot, format; };
#if GA2_DISC_IS(ZETTAI)
constexpr C03915Config kCfg{0x2d4820u,0x2e5bf0u,0x2cdb2cu,0x2cdb30u,0x2e5a88u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr C03915Config kCfg{0x2f0e70u,0x3032f0u,0x2ea15cu,0x2ea160u,0x303188u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C03915Config kCfg{0x2d6320u,0x2e7890u,0x2cf64cu,0x2cf650u,0x2e7728u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr C03915Config kCfg{0x2ff000u,0x311b30u,0x2f825cu,0x2f8260u,0x3119c8u};
#else
constexpr C03915Config kCfg{0x2f1f30u,0x304770u,0x2eb20cu,0x2eb210u,0x304608u};
#endif
uint64_t sx03915(uint32_t x){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));}
void format03915(uint32_t dst,uint32_t format,uint32_t base,uint32_t path){
    (void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(format),sx03915(base),sx03915(path),0u,0u,0u,0u,
                              0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
}
void saveRegs03915(const ::ga2::GuestFrame &f){
    w114::save(f,0xb0u,16u);w114::save(f,0xb8u,17u);w114::save(f,0xc0u,18u);w114::save(f,0xc8u,19u);
    w114::save(f,0xd0u,20u);w114::save(f,0xd8u,21u);w114::save(f,0xe0u,22u);w114::save(f,0xe8u,23u);
    w114::save(f,0xf0u,30u);w114::save(f,0xf8u,31u);store<float>(f.addr()+0x100u,::ga2::g_env.ctx->f[20]);
}
}
// orig zettai 0x1f4698, mugen-1 0x20dad8, mugen-2 0x1f6150, eigou-1 0x21a100, eigou-2 0x20e838; cluster C03915
// Build four floor records, link their neighboring records, then load the shared texture and clear the transient words.
void Game_LoadRamblingRenderFloorRecords_C03915(gptr<void> self,uint32_t mode)
{
    ::ga2::GuestFrame frame(0x110u); saveRegs03915(frame); const uint32_t sp=frame.addr();
    store<uint32_t>(self.addr+0x58u,mode); store<uint32_t>(self.addr+0x14u,0u);
    const gptr<void> readerObject(sp); const gptr<CIdxRead> reader(sp); CIdxRead_CIdxRead(readerObject);
    uint32_t db=load<uint32_t>(kCfg.dbSlot);
    if(db==0u){db=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(db));store<uint32_t>(kCfg.dbSlot,db);}
    const uint32_t dbReader=Game_GetWord150(gptr<void>(db));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(dbReader),gptr<const char>(kCfg.dbSection));
    const auto indexPath=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(dbReader),0,gptr<const char>(0u));
    (void)C00234(readerObject,indexPath,0u); CIdxRead_CloseSection(gptr<CIdxRead>(dbReader));
    store<uint32_t>(self.addr,4u); for(uint32_t i=0;i<4u;++i)store<uint32_t>(self.addr+4u+4u*i,0u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(load<uint32_t>(kCfg.floorPointerSlot)));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(load<uint32_t>(kCfg.basePointerSlot)),gptr<const char>(0u));
    (void)Libc_memset(gptr<void>(sp+0x20u),0,0x10u);store<uint32_t>(sp+0x2cu,0x3f800000u);
    if (load<int32_t>(self.addr)>0) ::ga2::g_env.ctx->f[20] = -20.0f;
    for(uint32_t i=0;static_cast<int32_t>(i)<static_cast<int32_t>(load<uint32_t>(self.addr));++i){
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));
        format03915(sp+0x30u,kCfg.format,base.addr,path.addr);
        const uint32_t record=C00059(0x330u).addr;Game_InitRecord_1e5c28(gptr<void>(record));
        store<uint32_t>(self.addr+4u+4u*i,record);(void)C03685(gptr<void>(record),sx03915(sp+0x30u));
        store<float>(sp+0x24u,static_cast<float>(static_cast<int32_t>(i))*::ga2::g_env.ctx->f[20]);
        Game_CopyQuadword(gptr<void>(load<uint32_t>(self.addr+4u+4u*i)),gptr<void>(sp+0x20u));
    }
    for(uint32_t i=0;i<3u;++i)Game_SetWord324(gptr<void>(load<uint32_t>(self.addr+4u+4u*i)),load<uint32_t>(self.addr+8u+4u*i));
    CIdxRead_CloseSection(reader);C03909(reader);
    for(uint32_t i=0;i<16u;++i)store<uint32_t>(self.addr+0x18u+4u*i,0u);
    CIdxRead_Delete_C00251(readerObject,2u);
    ::ga2::g_env.ctx->f[20]=load<float>(sp+0x100u);
}
GA2_END_DISC_NS

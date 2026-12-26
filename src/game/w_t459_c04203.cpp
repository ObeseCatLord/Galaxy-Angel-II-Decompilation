#include "ga2gen.h"
#include "ga2/data_addr_wave_t64.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sceneSlot=0x2d3be8u, resourceSlot=0x2d4820u, bitBaseAdjust=0u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sceneSlot=0x2f01e8u, resourceSlot=0x2f0e70u, bitBaseAdjust=8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sceneSlot=0x2d56e8u, resourceSlot=0x2d6320u, bitBaseAdjust=8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sceneSlot=0x2fe2e8u, resourceSlot=0x2ff000u, bitBaseAdjust=8u;
#else
constexpr uint32_t sceneSlot=0x2f12a8u, resourceSlot=0x2f1f30u, bitBaseAdjust=0xcu;
#endif

struct SavedFprs {
    uint32_t address;
    unsigned count;
    SavedFprs(uint32_t sp, unsigned n, float x, float y, float z, float scale, float u, float v)
        : address(sp), count(n) {
        auto &f=::ga2::g_env.ctx->f;
        for(unsigned i=0;i<count;++i) store<float>(address+0x48u+i*8u,f[20u+i]);
        f[20]=x; f[21]=y; f[22]=z; f[23]=scale;
        if(count==6u) { f[24]=u; f[25]=v; }
    }
    ~SavedFprs() {
        auto &f=::ga2::g_env.ctx->f;
        for(unsigned i=0;i<count;++i) f[20u+i]=load<float>(address+0x48u+i*8u);
    }
};

uint32_t ensureScene()
{
    uint32_t scene=load<uint32_t>(sceneSlot);
    if(!scene) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    return scene;
}
uint32_t ensureResourceDb()
{
    uint32_t db=load<uint32_t>(resourceSlot);
    if(!db) {
        db=C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(resourceSlot,db);
    }
    return db;
}
}

// orig zettai 0x2068e8, mugen-1 0x220088, mugen-2 0x208390, eigou-1 0x22cd60, eigou-2 0x2210f8; cluster C04203
// Resolve the indexed staff-roll resource, probe its enable bit, and update the cached texture and state words.
void C04203(gptr<void> self, int32_t index, uint32_t tag,
            float x, float y, float z, float scale, float u, float v)
{
    constexpr bool compact=GA2_FAMILY_IS(A);
    ::ga2::GuestFrame frame(compact?0x70u:0x80u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u); w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,20u); w114::save(frame,0x28u,21u);
    w114::save(frame,0x30u,22u); w114::save(frame,0x38u,23u);
    w114::save(frame,0x40u,31u);
    SavedFprs saved(frame.addr(),compact?4u:6u,x,y,z,scale,u,v);

    const uint32_t scene=ensureScene();
    const uint32_t bitWords=load<uint32_t>(scene+0x1cu)+bitBaseAdjust;
    uint32_t db=ensureResourceDb();
    const gptr<void> record=Game_AddressOf14(gptr<void>(db));
    const uint64_t suffix=Game_ReturnArg0(static_cast<uint64_t>(record.addr));
    const gptr<void> path=Game_ElementAddr28(record,index);

    // Reload the global slot at the second lookup site, as the listing does.
    db=ensureResourceDb();
    const gptr<void> pairs=Game_GetPairAddr12C(gptr<void>(db),0u);
    const int32_t pairIndex=Game_FindPairValue(pairs,index,-1);
    uint32_t enabled=0u;
    if(pairIndex<0 || (enabled=Game_TestIndexedBit_C01572(gptr<void>(bitWords),static_cast<uint64_t>(pairIndex)))!=0u) {
        Game_ReplaceCachedTexture_C04217(self,gptr<const char>(path.addr),suffix,tag,x,y,z,scale,u,v);
        if(pairIndex>=0) {
            const bool active=Game_TestIndexedBit_C01572(gptr<void>(bitWords),static_cast<uint64_t>(pairIndex))!=0u;
            store<uint32_t>(self.addr+0x84u,active ? 0x80808080u : load<uint32_t>(self.addr+(compact ? 0xacu : 0xbcu)));
        }
    }
}

GA2_END_DISC_NS

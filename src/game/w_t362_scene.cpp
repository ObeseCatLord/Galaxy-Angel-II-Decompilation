// Scene target updates, material selection and timed event dispatch.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
struct SavedFloat20 {
    uint32_t address;
    R5900Context *ctx;
    SavedFloat20(uint32_t slot) : address(slot), ctx(::ga2::g_env.ctx) {
        store<float>(address,ctx->f[20]);
    }
    ~SavedFloat20() { ctx->f[20]=load<float>(address); }
};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sceneSlot362=0x2d3be8, materialSlot362=0x2cdb80, handleSlot362=0x2b64c0;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sceneSlot362=0x2f01e8, materialSlot362=0x2ea1b0, handleSlot362=0x2d29c0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sceneSlot362=0x2d56e8, materialSlot362=0x2cf6a0, handleSlot362=0x2b7fc0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sceneSlot362=0x2fe2e8, materialSlot362=0x2f82b0, handleSlot362=0x2e0a40;
#else
constexpr uint32_t sceneSlot362=0x2f12a8, materialSlot362=0x2eb260, handleSlot362=0x2d3a40;
#endif
uint32_t sceneWords362() {
    uint32_t scene=load<uint32_t>(sceneSlot362);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot362,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
}

// orig zettai 0x179ec8, mugen-1 0x184bc0, mugen-2 0x17b968, eigou-1 0x188ae0, eigou-2 0x1856e0; cluster C02062
// Apply the supplied time to both target pointers in the object.
void C02062(float time,gptr<void> self,gptr<void> target) {
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    SavedFloat20 saved(frame.addr()+0x20);
    ::ga2::g_env.ctx->f[20]=time;
    constexpr uint32_t offset=GA2_FAMILY_IS(A)?0x9b0u:GA2_DISC_IS(EIGOU_1)?0xba0u:0xaa0u;
    C03045(time,gptr<void>(load<uint32_t>(self.addr+offset)),target);
    C03045(time,gptr<void>(load<uint32_t>(self.addr+offset+4)),target);
}

// orig zettai 0x1ec948, mugen-1 0x2059c0, mugen-2 0x1ee3f8, eigou-1 0x211b98, eigou-2 0x206628; cluster C03777
// Mark the selected scene bit and reset the material selection.
int32_t C03777(uint64_t unused0,uint64_t unused1,uint64_t skip) {
    (void)unused0; (void)unused1;
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    if(skip) return 3;
    const uint32_t words=sceneWords362();
    constexpr int32_t index=GA2_FAMILY_IS(A)?20:24;
    const uint32_t bit=Game_GetIndexedWord(gptr<void>(Game_AddressOf5C54(gptr<void>(words)).addr),index)-1u;
    constexpr uint32_t limit=GA2_FAMILY_IS(A)?5u:6u;
    if(bit<limit) {
        const uint32_t current=sceneWords362();
        constexpr uint32_t offset=GA2_DISC_IS(ZETTAI)?4u:GA2_DISC_IS(EIGOU_2)?0x10u:0xcu;
        store<uint32_t>(current+offset,load<uint32_t>(current+offset)|(1u<<(bit&31)));
    }
    (void)Game_SetMaterialName_C04057(gptr<void>(load<uint32_t>(materialSlot362)),8,0,0);
    return 3;
}

// orig zettai 0x1ef628, mugen-1 0x2086f8, mugen-2 0x1f10e0, eigou-1 0x214d20, eigou-2 0x209458; cluster C03842
// Compare elapsed milliseconds with the handle's time and dispatch when due.
int32_t C03842(gptr<void> self,uint64_t unused1,uint64_t unused2,uint64_t mode,gptr<int32_t> time) {
    (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,31);
    SavedFloat20 saved(frame.addr()+0x28);
    if(mode!=1) return 4;
    const float elapsed=::ga2::fdivS(static_cast<float>(load<int32_t>(time.addr)),1000.f);
    ::ga2::g_env.ctx->f[20]=elapsed;
    uint32_t handles=load<uint32_t>(handleSlot362);
    if(!handles) {
        handles=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(handleSlot362,handles);
    }
    const uint32_t object=HandleTable_GetValue(gptr<void>(handles),load<uint32_t>(self.addr+0x2c));
    if(elapsed<=load<float>(object+0x70)) return 0;
    return Game_DispatchEventKey_C03721(self)?2:1;
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x1d6768, mugen-2 0x1d8210; cluster C07197
// Replace the selected effect, retiring pending and current effects as listed.
void C07197(gptr<void> self,int64_t value,uint64_t apply) {
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const uint32_t p=self.addr;
    if(apply) {
        const uint32_t pending=load<uint32_t>(p+0x14);
        if(pending) {
            Game_DestroyPanel_C03311(gptr<void>(pending),3);
            store<uint32_t>(p+0x14,0);
        }
        if(static_cast<int64_t>(load<int32_t>(p+0xc))==value) return;
        const uint32_t current=load<uint32_t>(p+0x10);
        store<uint32_t>(p+0xc,static_cast<uint32_t>(value));
        if(current) Game_DestroyPanel_C03311(gptr<void>(current),3);
        const auto effect=Game_CreateModelEffect_C07194(load<uint32_t>(p+8),static_cast<uint64_t>(value));
        store<uint32_t>(p+0x10,effect.addr);
        return;
    }
    if(static_cast<int64_t>(load<int32_t>(p+0xc))==value) return;
    const uint32_t pending=load<uint32_t>(p+0x14);
    if(pending) Game_DestroyPanel_C03311(gptr<void>(pending),3);
    const uint32_t current=load<uint32_t>(p+0x10);
    store<uint32_t>(p+0xc,static_cast<uint32_t>(value));
    store<uint32_t>(p+0x14,current);
    const auto effect=Game_CreateModelEffect_C07194(load<uint32_t>(p+8),static_cast<uint64_t>(value));
    store<uint32_t>(p+0x10,effect.addr);
    store<uint32_t>(p+0x38,0);
    store<uint32_t>(p+0x4c,0x3f199999u);
    const uint32_t retired=load<uint32_t>(p+0x14);
    if(retired) Game_SetBit0ClearWordA0(gptr<void>(retired),0);
}
#endif
GA2_END_DISC_NS

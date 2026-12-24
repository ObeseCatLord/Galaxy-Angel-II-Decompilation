// Scene selection, byte queries and event mode flags.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots361[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t resourceSlots361[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
uint32_t scene361()
{
    const uint32_t slot=sceneSlots361[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
uint64_t signedWord361(uint32_t word)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}

}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x16fd18, eigou-1 0x1739e8, eigou-2 0x170838; cluster C01723
// Claim both selected records, then retain their supplied words in the scene object.
void C01723(gptr<void> self, int64_t first, uint64_t firstValue, int64_t second, uint64_t secondValue)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21); w114::save(frame,0x30,22);
    w114::save(frame,0x38,31);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled=0xd80, gate=0xae9c, values=0xc70, owner=0x2f7074;
#else
    constexpr uint32_t enabled=0xb94, values=0xb04;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t gate=0x9d89, owner=0x2e8fc0;
#else
    constexpr uint32_t gate=0x9d8d, owner=0x2ea070;
#endif
#endif
    if(!load<uint32_t>(self.addr+enabled) || first<0 || second<0) return;
    if(!load<uint8_t>(scene361()+gate)) return;
    const uint32_t firstSelection=C01675(self,static_cast<uint64_t>(first));
    const uint32_t secondSelection=C01675(self,static_cast<uint64_t>(second));
    (void)Game_ClaimPickedRecordByKey_C01811(signedWord361(load<uint32_t>(owner)),
        static_cast<uint64_t>(first),signedWord361(firstSelection),static_cast<int64_t>(firstValue),
        static_cast<uint64_t>(second),signedWord361(secondSelection),secondValue);
    store<uint32_t>(self.addr+values+4*static_cast<uint32_t>(first),static_cast<uint32_t>(firstValue));
    store<uint32_t>(self.addr+values+4*static_cast<uint32_t>(second),static_cast<uint32_t>(secondValue));
}
#endif

// orig zettai 0x1eece8, mugen-1 0x207db8, mugen-2 0x1f07a0, eigou-1 0x214318, eigou-2 0x208b18; cluster C03827
// Read one of the nine scene bytes into the caller's output word.
int32_t C03827(uint64_t unused0,uint64_t unused1,uint64_t unused2,int64_t mode,gptr<uint32_t> selector,gptr<uint32_t> out)
{
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,31);
    if(mode!=1) return 4;
    const uint32_t object=scene361();
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t bytes=0x8b3c;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t bytes=0x8b44;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t bytes=0x9d85;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t bytes=0xae98;
#else
    constexpr uint32_t bytes=0x9d89;
#endif
    const uint32_t index=load<uint32_t>(selector.addr);
    const uint32_t value=index<9 ? load<uint8_t>(object+bytes+index) : 0;
    store<uint32_t>(out.addr,value);
    return 0;
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x2087c8, eigou-1 0x214df0, eigou-2 0x209528; cluster C03843
// Set BGM levels from the supplied percentage and mark the scene flag.
int32_t C03843(uint64_t unused0,uint64_t unused1,uint64_t unused2,int64_t mode,gptr<uint32_t> args)
{
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t lowMode=static_cast<uint32_t>(mode);
    if(lowMode-1u>=3u) return 4;
    const uint32_t index=load<uint32_t>(args.addr);
    uint32_t level=0x1fff, once=1;
    if(mode>=2) {
        const uint32_t percentage=load<uint32_t>(args.addr+4);
        const int32_t scaled=std::bit_cast<int32_t>((percentage<<14)-percentage);
        level=static_cast<uint32_t>(scaled/200);
    }
    if(mode>=3) once=load<uint32_t>(args.addr+8)!=0 ? 1u : 0u;
    constexpr uint32_t bgm[]{0,0x2d2df0,0,0x2e0e70,0x2d3e70};
    (void)Game_PlayBgmEntryOnce_C00697(gptr<void>(load<uint32_t>(bgm[GA2_DISC])),
        static_cast<int32_t>(index),level,level,once);
#if GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t flagOffset=0xc;
#else
    constexpr uint32_t flagOffset=8;
#endif
    (void)Game_SetBitInFlagArray(gptr<void>(scene361()+flagOffset),signedWord361(index),1);
    return 0;
}
#endif

// orig zettai 0x1ef828, mugen-1 0x208958, mugen-2 0x1f12e0, eigou-1 0x214f80, eigou-2 0x2096b8; cluster C03846
// Resolve the resource key and update its scene flag when found.
int32_t C03846(uint64_t unused0,uint64_t unused1,uint64_t unused2,int64_t mode,gptr<uint32_t> args)
{
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,31);
    if(mode!=2) return 4;
    const uint32_t key=load<uint32_t>(args.addr);
    const uint32_t enabled=load<uint32_t>(args.addr+4)!=0 ? 1u : 0u;
    const uint32_t slot=resourceSlots361[GA2_DISC];
    uint32_t resource=load<uint32_t>(slot);
    if(!resource) {
        resource=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(resource));
        store<uint32_t>(slot,resource);
    }
    const auto pairs=Game_GetPairAddr12C(gptr<void>(resource),0);
    const int32_t index=Game_FindPairValue(pairs,static_cast<int32_t>(key),-1);
    if(index>=0) {
        const uint32_t object=scene361();
#if GA2_FAMILY_IS(A)
        Game_SetSceneSaveFlag_C06788(gptr<void>(object+(GA2_DISC_IS(ZETTAI)?0u:8u)),static_cast<uint32_t>(index),enabled);
#else
#if GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t flags=0xc;
#else
        constexpr uint32_t flags=8;
#endif
        (void)Game_SetBitInMap8(gptr<void>(object+flags),static_cast<uint64_t>(index),enabled);
#endif
    }
    return 0;
}
GA2_END_DISC_NS

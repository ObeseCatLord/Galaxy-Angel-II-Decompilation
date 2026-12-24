// t313: model queues, adventure resource commands, palette settings and rambling render setup.
#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace
{
    namespace vu = ::ga2::vu0;
    constexpr uint32_t sys313[]={0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t table313[]={0x2ccb30,0x2e9080,0x2ce650,0x2f7130,0x2ea130};
    constexpr uint32_t pending313[]={0x2ccb18,0x2e9068,0x2ce638,0x2f7118,0x2ea118};
    constexpr uint32_t limits313[]={0x2ccf80,0x2e9500,0x2ceaa0,0x2f75b0,0x2ea5b0};
    constexpr uint32_t models313[]={0x4e6598,0x504120,0x4e8218,0x5129a0,0x5055a0};
    constexpr uint32_t db313[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    constexpr uint32_t section313[]={0x2e5030,0x302700,0x2e6cd0,0x310e78,0x303b30};
    constexpr uint32_t banks313[]={0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
    constexpr uint32_t path313[]={0x2e5320,0x3029f8,0x2e6fc0,0x311178,0x303e28};
    constexpr uint32_t sectionPal313[]={0x2e5338,0x302a10,0x2e6fd8,0x311190,0x303e40};
    constexpr uint32_t palette313[]={0x2cda50,0x2ea080,0x2cf570,0x2f8180,0x2eb130};
    constexpr uint32_t vectors313[]={0x2e5bb0,0x3032b0,0x2e7850,0x311af0,0x304730};
    constexpr uint32_t clumps313[]={0x8390d8,0x556c38,0x83ad68,0x5654d8,0x5580b8};
    constexpr uint32_t motions313[]={0x839348,0x556f08,0x83afd8,0x5657a8,0x558388};
    uint64_t sx313(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    struct Float20
    {
        uint32_t bits;
        Float20(const ::ga2::GuestFrame &f,uint32_t off) {
            std::memcpy(&bits,&::ga2::g_env.ctx->f[20],4);
            store<uint32_t>(f.addr()+off,bits);
        }
        ~Float20() { std::memcpy(&::ga2::g_env.ctx->f[20],&bits,4); }
    };
    void identity313(uint32_t p)
    {
        auto v=vu::reg(0);
        vu::set(4,vu::sub<vu::XYZW>(vu::reg(4),v,v));
        vu::set(4,vu::add<vu::W>(vu::reg(4),vu::reg(4),v));
        vu::set(5,vu::mr32<vu::XYZW>(vu::reg(5),vu::reg(4)));
        vu::set(6,vu::mr32<vu::XYZW>(vu::reg(6),vu::reg(5)));
        vu::set(7,vu::mr32<vu::XYZW>(vu::reg(7),vu::reg(6)));
        vu::sqc2(p+0x30,vu::reg(4)); vu::sqc2(p+0x20,vu::reg(5));
        vu::sqc2(p+0x10,vu::reg(6)); vu::sqc2(p,vu::reg(7));
    }
    float distance313(uint32_t a,uint32_t b,uint32_t scratch)
    {
        vu::set(4,vu::lqc2(a)); vu::set(5,vu::lqc2(b));
        vu::set(4,vu::sub<vu::XYZ>(vu::reg(4),vu::reg(4),vu::reg(5)));
        vu::sqc2(scratch,vu::reg(4));
        vu::set(4,vu::lqc2(scratch));
        vu::set(4,vu::mul<vu::XYZ>(vu::reg(4),vu::reg(4),vu::reg(4)));
        vu::set(4,vu::add<vu::X>(vu::reg(4),vu::reg(4),vu::bc<vu::y>(vu::reg(4))));
        vu::set(4,vu::add<vu::X>(vu::reg(4),vu::reg(4),vu::bc<vu::z>(vu::reg(4))));
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(4))));
        return vu::q();
    }
    float first313(uint32_t index,uint32_t stride,uint32_t offset,uint32_t shift,uint32_t inv)
    {
        const uint32_t record=load<uint32_t>(models313[GA2_DISC])+index*16u;
        const uint32_t begin=load<uint32_t>(record+4u), end=load<uint32_t>(record+8u);
        const uint32_t count=static_cast<uint32_t>(static_cast<int32_t>(end-begin)>>shift)*inv;
        (void)stride;
        return count ? load<float>(begin+offset) : 0.0f;
    }
}

// orig zettai 0x16a380, mugen-1 0x174db0, mugen-2 0x16be20, eigou-1 0x178a70, eigou-2 0x1758d0; cluster C01837
// Queue the two model entries if their priorities and distance limits allow it.
void Game_QueueModelPair_C01837(gptr<void> self,int32_t group,uint64_t target)
{
    ::ga2::GuestFrame f(0x60);
    w114::save(f,0x10,16); w114::save(f,0x18,17); w114::save(f,0x20,18); w114::save(f,0x28,19); w114::save(f,0x30,20); w114::save(f,0x38,21); w114::save(f,0x40,22); w114::save(f,0x48,23); w114::save(f,0x50,31); Float20 saved(f,0x58);
    uint32_t state;
#if GA2_FAMILY_IS(A)
    state=Game_GetWord448(gptr<void>(load<uint32_t>(sys313[GA2_DISC])));
    const uint32_t first=load<uint32_t>(table313[GA2_DISC]+(static_cast<uint32_t>(group)*6u+state)*8u);
    state=Game_GetWord448(gptr<void>(load<uint32_t>(sys313[GA2_DISC])));
#else
#if GA2_DISC_IS(EIGOU_1)
    state=load<uint32_t>(load<uint32_t>(sys313[GA2_DISC])+0x4f0);
#else
    state=load<uint32_t>(load<uint32_t>(sys313[GA2_DISC])+0x450);
#endif
    const uint32_t first=load<uint32_t>(table313[GA2_DISC]+(static_cast<uint32_t>(group)*6u+state)*8u);
#endif
    const uint32_t second=load<uint32_t>(table313[GA2_DISC]+(static_cast<uint32_t>(group)*6u+state)*8u+4u);
    if(!(first|second)) return;
    uint32_t old=load<uint32_t>(pending313[GA2_DISC]);
    if(old) {
        const int32_t idx=Game_GetWord_C01857(gptr<void>(old));
        if(load<int32_t>(limits313[GA2_DISC]+static_cast<uint32_t>(idx)*4u) >
           load<int32_t>(limits313[GA2_DISC]+first*4u)) return;
    }
    old=load<uint32_t>(pending313[GA2_DISC]+4);
    if(old) {
        const int32_t idx=Game_GetWord_C01864(gptr<void>(old));
        if(load<int32_t>(limits313[GA2_DISC]+0x18u+static_cast<uint32_t>(idx)*4u) >
           load<int32_t>(limits313[GA2_DISC]+0x18u+second*4u)) return;
    }
    const float distance=target ? distance313(self.addr+0x90,static_cast<uint32_t>(target),f.addr()) : 0.0f;
    ::ga2::g_env.ctx->f[20]=distance;
    old=load<uint32_t>(pending313[GA2_DISC]);
    if(old) Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(sx313(old)));
    if(first) {
        const float limit=first313(first,0x38,0xc,3,0xb6db6db7u);
        if(!target || distance<limit) {
            store<uint32_t>(pending313[GA2_DISC],Game_CreateAnimTask_C01853(static_cast<int32_t>(first)).addr);
            store<uint32_t>(self.addr+0x130,load<uint32_t>(self.addr+0x60));
            store<uint32_t>(self.addr+0x128,load<uint32_t>(self.addr+0x78));
            store<uint32_t>(self.addr+0x134,load<uint32_t>(self.addr+0x64));
            store<uint32_t>(self.addr+0x138,load<uint32_t>(self.addr+0x68));
            store<uint32_t>(self.addr+0x120,load<uint32_t>(self.addr+0x70));
            store<uint32_t>(self.addr+0x124,load<uint32_t>(self.addr+0x74));
        }
    }
    old=load<uint32_t>(pending313[GA2_DISC]+4);
    if(old) {
#if GA2_FAMILY_IS(A)
        Game_QueueVibrationTableEntry_C06832(static_cast<int64_t>(sx313(old)));
#else
        Game_QueuePadTableEntry_C01861(static_cast<int64_t>(sx313(old)));
#endif
    }
    if(second) {
        const float limit=first313(second,0x14,8,2,0xcccccccdu);
        if(!target || distance<limit) {
#if GA2_FAMILY_IS(A)
            const uint32_t task=Game_NewSlgModel_C06831(static_cast<int32_t>(second));
#else
            const uint32_t task=Game_NewSlgModel_C01860(static_cast<int32_t>(second));
#endif
            store<uint32_t>(pending313[GA2_DISC]+4,task);
        }
    }
}

// orig zettai 0x16b5b0, mugen-1 0x175fa0, mugen-2 0x16d050, eigou-1 0x179c60, eigou-2 0x176ac0; cluster C01846
// Reset the matrix and queue both pending entries.
void Game_ResetModelPair_C01846(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10); w114::save(f,0,16); w114::save(f,8,31);
    identity313(self.addr+0xd0);
    uint32_t p=load<uint32_t>(pending313[GA2_DISC]);
    if(p) { Game_QueueTableEntryIfGlobalWord_C01856(static_cast<int64_t>(sx313(p))); store<uint32_t>(pending313[GA2_DISC],0); }
    p=load<uint32_t>(pending313[GA2_DISC]+4);
    if(p) {
#if GA2_FAMILY_IS(A)
        Game_QueueVibrationTableEntry_C06832(static_cast<int64_t>(sx313(p)));
#else
        Game_QueuePadTableEntry_C01861(static_cast<int64_t>(sx313(p)));
#endif
        store<uint32_t>(pending313[GA2_DISC]+4,0);
    }
}

// orig zettai 0x1dc8e8, mugen-1 0x1f4f88, mugen-2 0x1de390, eigou-1 0x1ff2f8, eigou-2 0x1f5b68; cluster C03545
// Request the resource named by the section entry and store the command word on a hit.
void Game_RequestAdvResource_C03545(gptr<void> self,int64_t id)
{
    ::ga2::GuestFrame f(0x30); w114::save(f,0x0,16); w114::save(f,0x8,17); w114::save(f,0x10,18); w114::save(f,0x18,19); w114::save(f,0x20,31);
#if GA2_DISC_IS(EIGOU_1)
    if(id<0) return;
#endif
    uint32_t db=load<uint32_t>(db313[GA2_DISC]);
    if(!db) { db=C00059(0x154).addr; Game_InitAdvModeResourceDB_C03221(gptr<void>(db)); store<uint32_t>(db313[GA2_DISC],db); }
    const gptr<CIdxRead> reader(Game_GetWord150(gptr<void>(db)));
    (void)CIdxRead_OpenSection(reader,gptr<const char>(section313[GA2_DISC]));
    const auto name=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(id),gptr<const char>(0));
    CIdxRead_CloseSection(reader);
    if(name) {
#if GA2_DISC_IS(EIGOU_1)
        constexpr int32_t slot=2;
#else
        constexpr int32_t slot=1;
#endif
        (void)C00799(gptr<void>(load<uint32_t>(banks313[GA2_DISC])),slot,name,0,0);
        store<uint32_t>(self.addr+0x228,static_cast<uint32_t>(id));
    }
}

// orig zettai 0x1e5198, mugen-1 0x1fd878, mugen-2 0x1e6c40, eigou-1 0x2080b0, eigou-2 0x1fe458; cluster C03684
// Read six triples of integers into the three blocks of the palette.
void Game_LoadPaletteTriples_C03684(gptr<void> supplied)
{
    ::ga2::GuestFrame f(0x80);
    w114::save(f,0x30,16); w114::save(f,0x38,17); w114::save(f,0x40,18); w114::save(f,0x48,19); w114::save(f,0x50,20); w114::save(f,0x58,21); w114::save(f,0x60,22); w114::save(f,0x68,31); Float20 saved(f,0x70);
    CIdxRead_CIdxRead(gptr<void>(f.addr()));
    uint32_t reader=supplied.addr;
    if(!reader) {
        (void)C00234(gptr<void>(f.addr()),gptr<const char>(path313[GA2_DISC]),0);
        reader=f.addr();
    }
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(sectionPal313[GA2_DISC]));
    const float scale=::ga2::floatFromBits(0x3b808080u);
    ::ga2::g_env.ctx->f[20]=scale;
    for(uint32_t block=0;block<3;++block) {
        uint32_t id=block*10u;
        for(uint32_t pair=0;pair<2;++pair) {
            const uint32_t out=palette313[GA2_DISC]+block*0x40u+pair*0x20u;
            (void)CIdxRead_GetIntsFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(id),gptr<int32_t>(f.addr()+0x20),3);
            for(uint32_t j=0;j<3;++j) store<float>(out+4*j,static_cast<float>(load<int32_t>(f.addr()+0x20+4*j))*scale);
            (void)CIdxRead_GetIntsFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(id+1),gptr<int32_t>(f.addr()+0x20),3);
            for(uint32_t j=0;j<3;++j) store<float>(out+0x10+4*j,static_cast<float>(load<int32_t>(f.addr()+0x20+4*j))*scale);
            id+=2;
        }
    }
    CIdxRead_CloseSection(gptr<CIdxRead>(reader));
    CIdxRead_Delete_C00251(gptr<void>(f.addr()),2);
}

// orig zettai 0x1f3cb0, mugen-1 0x20d0d8, mugen-2 0x1f5768, eigou-1 0x219700, eigou-2 0x20de38; cluster C03912
// Initialize the matrix and the twelve clump/animation pairs, then resolve their material entries.
void Game_InitRamblingRender_C03912(gptr<void> self,uint32_t arg1,uint32_t arg2)
{
    ::ga2::GuestFrame f(0x80); w114::save(f,0x20,16); w114::save(f,0x28,17); w114::save(f,0x30,18); w114::save(f,0x38,19); w114::save(f,0x40,20); w114::save(f,0x48,21); w114::save(f,0x50,22); w114::save(f,0x58,23); w114::save(f,0x60,30); w114::save(f,0x68,31); Float20 saved(f,0x70);
    const uint32_t p=self.addr;
    store<uint32_t>(p+0x40,arg1); store<uint32_t>(p+0x44,arg2);
    store<uint32_t>(p+0x124,0);
    store<uint32_t>(p+0x12c,0xffffffffu);
    store<uint32_t>(f.addr(),arg2);
    const uint64_t lo=load<uint64_t>(vectors313[GA2_DISC]), hi=load<uint64_t>(vectors313[GA2_DISC]+8);
    store<uint64_t>(f.addr()+0x10,lo); store<uint64_t>(f.addr()+0x18,hi);
    identity313(p);
    sceVu0TransMatrix(gptr<float>(p),gptr<float>(p),gptr<float>(f.addr()+0x10));
    store<uint32_t>(p+0x50,0);
    store<uint32_t>(p+0x54,0xffffffffu);
    ::ga2::g_env.ctx->f[20]=0.0f;
    for(uint32_t i=0;i<12;++i) {
        const uint32_t axo=C00059(0xcu).addr;
        CAxo_CAxo(gptr<void>(axo));
        store<uint32_t>(p+0x58+4*i,axo);
        C00514(gptr<void>(load<uint32_t>(clumps313[GA2_DISC]+4*i)),gptr<void>(axo));
        constexpr uint32_t frameworks[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
        uint32_t framework=load<uint32_t>(frameworks[GA2_DISC]);
        if(!framework) {
            framework=C00059(0xc8).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(frameworks[GA2_DISC],framework);
        }
        const auto anim=AxlAnimCreate(gptr<void>(load<uint32_t>(axo+4)),sx313(framework+0x2c));
        store<uint32_t>(p+0x88+4*i,anim.addr);
        AxlAnimSetMotionData(anim,gptr<void>(load<uint32_t>(motions313[GA2_DISC]+4*i)));
        Axl_SetFloat_4(anim,0.0f); Axl_SetWord_0(anim,3);
        AxlAnimUpdate(anim,0.0f); Axl_SetWord_0(anim,0);
        store<uint32_t>(p+0xb8+4*i,0); store<uint32_t>(p+0xe8+4*i,0xffffffffu);
        Game_FindTextureMaterialByName_C03911(sx313(load<uint32_t>(axo+4)),gptr<const char>(vectors313[GA2_DISC]+0x10),
                                             gptr<uint32_t>(p+0xb8+4*i),gptr<uint32_t>(p+0xe8+4*i));
    }
    const uint32_t axo=load<uint32_t>(p+0x84);
    Game_FindTextureMaterialByName_C03911(sx313(load<uint32_t>(axo+4)),gptr<const char>(vectors313[GA2_DISC]+0x20),
                                         gptr<uint32_t>(p+0x118),gptr<uint32_t>(p+0x11c));
    Axl_SetWord_0(gptr<void>(load<uint32_t>(p+0x88+4*load<uint32_t>(p+0x50))),3);
}
GA2_END_DISC_NS

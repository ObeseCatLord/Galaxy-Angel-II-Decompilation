// C03929 with a parsed floor index, a preloaded AXO tree and cold or ready framework state.
#include "ga2gen.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t172.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t9.h"
#include "w_t157_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t170_support.h"
#include "w_t734_scoped_callbacks.h"
#include "w_t194_support.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t88.h"
#include "ga2/data_addr_wave_t81.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t22.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t190.h"
#include <cstdio>
#include "w_t183_support.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_n4_c.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t167.h"
#include "ga2/data_addr_wave_t169.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t226.h"
#include <cstring>
#include <string>
#include <vector>

namespace ps2_stubs { bool readIopSifRegister(uint32_t, uint32_t &); bool writeIopSifRegister(uint32_t, uint32_t); }


#include "ga2/data_addr_wave_t314.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t103.h"
GA2_BEGIN_DISC_NS
namespace tests { namespace floorfixture {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t ownerSlot[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t dbsection[]{0x2e5bf0u,0x3032f0u,0x2e7890u,0x311b30u,0x304770u};
constexpr uint32_t floorSlot[]{0x2cdb2cu,0x2ea15cu,0x2cf64cu,0x2f825cu,0x2eb20cu};
constexpr uint32_t baseSlot[]{0x2cdb30u,0x2ea160u,0x2cf650u,0x2f8260u,0x2eb210u};
constexpr uint32_t labelsSection[]{0x2e5a80u,0x303180u,0x2e7720u,0x3119c0u,0x304600u};
constexpr uint32_t labelsKey[]{0x2e5a60u,0x303160u,0x2e7700u,0x3119a0u,0x3045e0u};
constexpr uint32_t format[]{0x2e5a88u,0x303188u,0x2e7728u,0x3119c8u,0x304608u};
constexpr uint32_t sectionFormat[]{0x2cdb34u,0x2ea164u,0x2cf654u,0x2f8264u,0x2eb214u};
constexpr uint32_t textureKey[]{0x2cdb28u,0x2ea158u,0x2cf648u,0x2f8258u,0x2eb208u};
constexpr uint32_t sections=0x00d01000u, owner=0x00d02000u,
 manager=0x00d03000u, head=0x00d03100u, nodes=0x00d04000u,
 axos=0x00d05000u, clumps=0x00d06000u, texture=0x00d07000u,
 header=0x00d08000u, named=0x00d08100u, name=0x00d08200u, data=0x00d10000u;
void literal(uint32_t p,const std::string &s) { std::memcpy(mem(p),s.c_str(),s.size()+1u); }

template<class E> void seedFloor(E &e,bool fiber)
{
    if(!fiber) clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    seedHeap(kData_Heap_Default,0x01000000u,fiber ? 0x400000u : 0x40000u);
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    literal(format[GA2_DISC],"%s%s");
    constexpr uint32_t fmtText=0x00d09100u, primaryText=0x00d09120u;
    literal(fmtText,"T%d_%d"); literal(primaryText,"PRIMARY");
    put32(sectionFormat[GA2_DISC],fmtText); put32(textureKey[GA2_DISC],primaryText);
    literal(dbsection[GA2_DISC],"DB");
    literal(labelsSection[GA2_DISC],"LABELS");
    literal(labelsKey[GA2_DISC],"BASE");
    constexpr uint32_t floorText=0x00d09000u, baseText=0x00d09020u;
    literal(floorText,"FLOOR"); literal(baseText,"BASE");
    put32(floorSlot[GA2_DISC],floorText); put32(baseSlot[GA2_DISC],baseText);

    std::string index="[FLOOR]\nBASE=floor/\n#0=north\n#1=east\n#2=south\n#3=west\n"
                      "[LABELS]\nBASE=texture\n";
    for(unsigned i=0;i<6u;++i) index+="#"+std::to_string(i)+"=texture\n";
    index+="[PRIMARY]\nBASE=floor/\n";
    for(unsigned i=0;i<12u;++i) index+="#"+std::to_string(i)+"=north\n";
    for(unsigned i=100;i<112u;++i) index+="#"+std::to_string(i)+"=absent\n";
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,named);
    put32(kData_NamedTables+0xcu,data); put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u); put32(named,name); put32(named+4u,0u);
    put32(named+8u,static_cast<uint32_t>(index.size())); put32(named+12u,0u);
    literal(name,"index"); literal(data,index);
    put32(kData_Word_TextFd_t205,0xffffffffu);
}

constexpr const char *keys[]{"floor/north","floor/east","floor/south","floor/west"};

void seedAxoCache()
{
    // The fiber uses World RAM. Reset the fixture objects locally, including null links.
    std::memset(mem(owner),0,0x10u);
    std::memset(mem(manager),0,0x10u);
    std::memset(mem(head),0,0x60u);
    std::memset(mem(nodes),0,0x400u);
    std::memset(mem(axos),0,0x400u);
    std::memset(mem(clumps),0,0x400u);
    std::memset(mem(texture),0,0x100u);
    put32(ownerSlot[GA2_DISC],owner); put32(owner+4u,manager);
    put32(manager+8u,head); put32(manager+0xcu,4u);
    auto node=[](uint32_t i){return nodes+i*0x100u;};
    // North root, east left, south right, west right of south.
    put32(head+4u,node(0)); put32(head+8u,node(1)); put32(head+0xcu,node(3));
    for(uint32_t i=0;i<4u;++i) {
        uint32_t n=node(i);
        put32(n,i==3u?0u:1u); // red=0, black=1
        put32(n+4u,i==0u?head:i==3u?node(2):node(0));
        put32(n+8u,i==0u?node(1):0u);
        put32(n+0xcu,i==0u?node(2):i==2u?node(3):0u);
        literal(n+0x10u,keys[i]); mem(n)[0x51u]=static_cast<uint8_t>(std::strlen(keys[i]));
        put32(n+0x58u,axos+i*0x100u);
        put32(axos+i*0x100u+4u,clumps+i*0x100u);
        put32(clumps+i*0x100u+0x1cu,0u);
    }
    put32(kData_NodeList_7fb700,texture+0x1cu);
    put32(texture+0x1cu,kData_NodeList_7fb700);
    put32(texture+0x18u,1u); put16(texture+0x54u,16u); put16(texture+0x56u,8u);
    literal(texture+0x34u,"texture");
}

} namespace {
using namespace ::t115test; using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
constexpr uint32_t kEntry[5]={0x1f56c8u,0x20eb08u,0x1f7180u,0x21b130u,0x20f868u};
constexpr uint32_t kDb=0x00960000u,kSelf=0x00961000u,kList=0x00962000u,kSlotOwner=0x00963000u;
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kMainSection[5]={0x2e5c70u,0x303370u,0x2e7910u,0x311bb0u,0x3047f0u};
constexpr uint32_t kMainKey[5]={0x2e5c80u,0x303380u,0x2e7920u,0x311bc0u,0x304800u};
constexpr uint32_t kSecondSection[5]={0x2e5c98u,0x303398u,0x2e7938u,0x311bd8u,0x304818u};
constexpr uint32_t kFrameworkSlot[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};


constexpr uint32_t kC00546Manager[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
void seedHandles()
{
    // C00086 initializes and links into the real handle table. The interface
    // entries used by C03936 must resolve to objects with writable CG fields.
    constexpr uint32_t mgr=0x00d22000u, obj7=0x00d23000u, obj8=0x00d23400u;
    constexpr uint32_t mgrSlot[]{0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
    put32(kData_Ptr_HandleTables_t105,0u);
    put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
    std::memset(mem(mgr),0,0x100u);
    std::memset(mem(obj7),0,0x400u);
    std::memset(mem(obj8),0,0x400u);
    AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(mgr));
    const uint32_t h7=Common_ConstructTaskBase_C00086(gptr<void>(obj7),7u,0u);
    const uint32_t h8=Common_ConstructTaskBase_C00086(gptr<void>(obj8),8u,0u);
    put32(mgr+0x20u,h7); put32(mgr+0x24u,h8);
    put32(mgrSlot[GA2_DISC],mgr);
    for(uint32_t i=0;i<5u;++i) put32(kData_Tbl_2e5d50_t103+4u*i,i);
}

constexpr uint32_t kFramework=0x00d20000u,kResources=0x00d21000u;
constexpr uint32_t taskSection[]{0x2e5878u,0x302f78u,0x2e7518u,0x3117b8u,0x3043f8u};
constexpr uint32_t routeName0=0x00d08300u,routeName1=0x00d08320u;
using ::t115test::invoke;

// The cold path must run on an EE fiber: C00625 waits for IOP replies.
struct FiberView
{
    R5900Context &ctx;
    void prepare()
    {
        for(unsigned reg=1;reg<32u;++reg) set(ctx,reg,pattern(reg));
        set(ctx,29u,t170::kSp); set(ctx,31u,kReturn);
        constexpr uint32_t gp[]{0x004ee3f0u,0x0050bf70u,0x004f0070u,0x0051a7f0u,0x0050d3f0u};
        set(ctx,28u,gp[GA2_DISC]);
        for(unsigned f=0;f<32u;++f) ctx.f[f]=floatOf(0x3f000000u+f);
        ::ga2::g_env.ctx=&ctx;
    }
    bool preserved()
    {
        constexpr uint32_t gp[]{0x004ee3f0u,0x0050bf70u,0x004f0070u,0x0051a7f0u,0x0050d3f0u};
        bool ok=true;
        for(unsigned reg : {16u,17u,18u,19u,20u,21u,22u,23u,28u,29u,30u,31u}) {
            const uint64_t expected=reg==28u?gp[GA2_DISC]:reg==29u?t170::kSp:reg==31u?kReturn:pattern(reg);
            ok=ok && get(ctx,reg)==expected;
        }
        for(unsigned f : {20u,21u,22u}) ok=ok && floatBitsOf(ctx.f[f])==0x3f000000u+f;
        return ok;
    }
};

template<auto Fn,class... A>
uint64_t invoke(FiberView &e,bool guest,uint32_t entry,A... args)
{
    if(guest) {
        unsigned ints=4u,floats=12u;
        (pushArg(e.ctx,ints,floats,args),...);
        e.ctx.pc=entry;
        ::ga2::abi::callin<Fn,0u>(::ga2::g_arena,&e.ctx,::ga2::g_env.runtime);
        return get(e.ctx,2u);
    }
    e.ctx.pc=t170::kReturnTo;
    return ::ga2::abi::toRaw(Fn(args...));
}

// C00296 passes these descriptor locations to C04728.
constexpr uint32_t pluginEntries[]{0x2cede0u,0x2eb3e0u,0x2d08e0u,0x2f94e0u,0x2ec4a0u};
constexpr uint32_t firstPlugin=pluginEntries[GA2_DISC];
constexpr uint32_t gifChannel=0x00601000u, vifChannel=0x00601100u;
constexpr uint32_t padInitWord=kData_SlotTableA_2cf970-0x10u;
constexpr uint32_t sdkPadReady=kData_Word_PadVersion_t188-0xcu;
constexpr uint32_t padVersion=0x0402u;
constexpr uint32_t padIopBase=0x00048000u;
static_assert(kData_SceTable10==kData_Obj_DmaChannelTable_t169);
static_assert(kData_Sif_ClientScreamA_t203==kData_Sif_ClientQueue_t186);
static_assert(kData_Obj_GsKick_t192==kData_Obj_VideoIntrState_t175);

struct BootChecks {
    unsigned gif=0, vif=0, padBinds=0, padQueries=0, padInits=0, padOpens=0;
    unsigned soundBinds=0, flushes=0, screamBinds=0, screamInit=0, screamBatch=0, screamAreas=0;
    unsigned clocks=0;
};
BootChecks *boot=nullptr;

constexpr uint32_t renderData=0x00601200u;
constexpr uint32_t fixtureCallbacks=0x002bfe10u;

void seedGraphicsData()
{
    // t208 display diagnostics and ten distinct GS NOP writes.
    floorfixture::literal(kData_StrDisplayInterlace_t208,"i ");
    floorfixture::literal(kData_StrDisplay_t208,"p ");
    floorfixture::literal(kData_Str_DisplayErrorPrefix_t196,"E: ");
    floorfixture::literal(kData_Str_DisplayErrorDrawWidth_t196,"draw\n");
    std::memset(mem(kData_Obj_DisplayState_t196),0x77,0xa8u);
    put64(kData_DisplayTimeA_t208,0x1122u);
    put64(kData_DisplayTimeB_t208,0x3344u);
    for(uint32_t i=0;i<10u;++i) {
        const uint32_t reg=kData_DisplayRegisters_t208+16u*i;
        put64(reg,0x1111u*(i+1u));
        put64(reg+8u,0x7fu);
        put32(kData_Obj_DmaResetFlags_t169+4u*i,1u);
    }
    // C04723 copies 0x40 bytes for parameter 7 (t171).
    for(uint32_t i=0;i<0x40u;++i) mem(renderData)[i]=static_cast<uint8_t>(i+3u);
    put32(kData_RenderParam_t208,renderData);

    // t183 texture pair, including separate pixel storage behind each header.
    std::memset(mem(kData_Image_TexPairA_t183),0,0x400u+128u*64u);
    std::memset(mem(kData_Image_TexPairB_t183),0,0x400u+64u*32u);
    t183test::image(kData_Image_TexPairA_t183,0x400u,0x13u,128u,64u);
    t183test::image(kData_Image_TexPairB_t183,0x400u,0x13u,64u,32u);
    floorfixture::literal(kData_Name_TexPairA_t183,"first");
    floorfixture::literal(kData_Name_TexPairB_t183,"second");

    // C04722 uses the translated built-in callbacks. The extra descriptors
    // use distinct test addresses for the four fixture callbacks below.
    std::memset(mem(kData_ClumpDesc_t167),0,0x80u);
    std::memset(mem(firstPlugin),0,0x100u);
    put32(kData_ClumpDesc_t167,1u);
    put32(kData_ClumpDesc_t167+0x14u,kAddr_Axl_InitWords_7fe0d0);
    put32(kData_ClumpDesc_t167+0x18u,kAddr_Axl_InitGlobalBlock_2cf7c0);
    put32(firstPlugin,0x2000u);
    put32(firstPlugin+0x80u,0x1000u);
    for(uint32_t i=0;i<2u;++i) {
        const uint32_t entry=firstPlugin+0x80u*i;
        put32(entry+0x14u,fixtureCallbacks+0x20u*i);
        put32(entry+0x18u,fixtureCallbacks+0x20u*i+0x10u);
    }
    GA2T_CHECK(get32(kData_ClumpDesc_t167)==1u &&
               get32(kData_ClumpDesc_t167+0x14u)==kAddr_Axl_InitWords_7fe0d0 &&
               get32(kData_ClumpDesc_t167+0x18u)==kAddr_Axl_InitGlobalBlock_2cf7c0);
    GA2T_CHECK(get32(firstPlugin)==0x2000u && get32(firstPlugin+0x80u)==0x1000u &&
               get32(firstPlugin+0x14u)==fixtureCallbacks && get32(firstPlugin+0x18u)==fixtureCallbacks+0x10u &&
               get32(firstPlugin+0x94u)==fixtureCallbacks+0x20u && get32(firstPlugin+0x98u)==fixtureCallbacks+0x30u);
    GA2T_CHECK(get32(kData_RenderParam_t208)==renderData && *mem(renderData)==3u && mem(renderData)[63]==66u);
    for(uint32_t image : {kData_Image_TexPairA_t183,kData_Image_TexPairB_t183}) {
        const bool first=image==kData_Image_TexPairA_t183;
        GA2T_CHECK(get32(image+4u)==1u && get32(image+8u)==0x400u && *mem(image+14u)==0x13u &&
                   get16(image+0x18u)==(first?128u:64u) && get16(image+0x1au)==(first?64u:32u));
    }
}

// These test callbacks supply the packet and descriptor writes for the two
// extra entries. Their addresses are outside the translated function ranges.
template<uint32_t offset,bool select>
void pluginFixture(uint8_t *,R5900Context *ctx,PS2Runtime *)
{
    if(select) {
        const uint32_t entry=firstPlugin+offset;
        put32(entry+0x10u,offset==0u ? 1u : 0u);
        put32(entry+4u,0u);
        put32(entry+0xcu,0u);
    } else {
        const uint32_t packet=kData_SubmitBlock_7f8c20+offset;
        put32(packet,0x10000004u);
        put32(packet+4u,0u);
        put32(packet+8u,0x10000000u);
        put32(packet+0xcu,0x6c040025u);
    }
    set(*ctx,2u,1u);
    ctx->pc=static_cast<uint32_t>(get(*ctx,31u));
}

void seedDisplay(PS2Runtime &rt,t734test::ScopedCallbacks &callbacks)
{
    const auto install=[&](uint32_t pc,PS2Runtime::RecompiledFunction fn) {
        GA2T_CHECK(callbacks.install(pc,fn));
    };
    install(kAddr_Axl_InitWords_7fe0d0,&::ga2::abi::callin<&Axl_InitWords_7fe0d0,0u>);
    install(kAddr_Axl_InitGlobalBlock_2cf7c0,&::ga2::abi::callin<&Axl_InitGlobalBlock_2cf7c0,0u>);
    install(kAddr_Common_StoreImageThread_C00941,&::ga2::abi::callin<&Common_StoreImageThread_C00941,0u>);
    install(kAddr_Game_SoundRpcThread_C04372,&::ga2::abi::callin<&Game_SoundRpcThread_C04372,0u>);
    install(kAddr_Game_UnpackFrameBlockTail_C04389,&::ga2::abi::callin<&Game_UnpackFrameBlockTail_C04389,0u>);
    install(kAddr_C00025,&::ga2::abi::callin<&C00025,0u>);
    constexpr uint32_t bases[]{0x10008000u,vifChannel,gifChannel,0x1000b000u,0x1000b400u,
                               0x1000c000u,0x1000c400u,0x1000c800u,0x1000d000u,0x1000d400u};
    for(uint32_t i=0;i<10u;++i) put32(kData_SceTable10+4u*i,bases[i]);
    std::memset(mem(gifChannel),0,0x200u);
    rt.memory().writeIORegister(0x1000e000u,0u);
    put32(kData_DisplayFlag_t208,0xffffffffu);
    put32(kData_DisplaySema_t208,0xffffffffu);
    put32(kData_DisplayCount_t208,0x55u);
    put32(kData_Word_TexPair_t183,0u);
    put32(kData_Word_TexPair_t183+4u,0u);
    ::ga2::g_env.ctx->vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);

    install(get32(firstPlugin+0x14u),&pluginFixture<0u,false>);
    install(get32(firstPlugin+0x18u),&pluginFixture<0u,true>);
    install(get32(firstPlugin+0x94u),&pluginFixture<0x80u,false>);
    install(get32(firstPlugin+0x98u),&pluginFixture<0x80u,true>);
}

// C04642 changes the field for the next send before waiting for the previous
// one. C05128 observes the first fifteen completions. The last STR can still
// be set when the first VIF1 list is kicked.
void completeDisplay(PS2Runtime &rt)
{
    const uint32_t gif=get32(gifChannel);
    if(gif&0x100u) {
        const uint32_t field=get32(kData_GsSetupBlock_t191+0x10u)&0x1ffu;
        const uint32_t expected=boot->gif<15u ? (boot->gif+1u)*0x20u : 0x1e0u;
        GA2T_CHECK(boot->gif<16u && gif==0x101u && field==expected &&
                   get32(gifChannel+0x10u)==kData_GsSetupBlock_t191 &&
                   get32(gifChannel+0x20u)==0xfu);
        put32(gifChannel+0x20u,0u);
        put32(gifChannel,gif&~0x100u);
        ++boot->gif;
    }
    const uint32_t vif=get32(vifChannel);
    if(!(vif&0x100u)) return;
    const uint32_t state=kData_Obj_GsKick_t192, index=get32(state+0x34u);
    if(index>1u) { GA2T_CHECK(false); return; }
    const uint32_t slot=state+0xcu+16u*index, tag=get32(vifChannel+0x30u);
    if(get32(slot)!=3u || (vif&0x10du)!=0x105u || !tag ||
       tag!=(get32(slot+4u)&0x0fffffffu) || get32(vifChannel+0x20u)!=0u) {
        GA2T_CHECK(false);
        return;
    }
    // C04575 ends this first list with END(2), DIRECT(2) and FINISH.
    // Check the actual submitted chain before delivering its interrupt.
    uint32_t end=tag;
    if(tag!=get32(state+4u) || get32(slot+8u)!=0x180000u || tag>0x02000000u-0x180000u) {
        GA2T_CHECK(false);
        return;
    }
    const uint32_t limit=tag+0x180000u;
    while(end<limit && (get32(end)&0x70000000u)==0x10000000u)
        end+=16u*(1u+(get32(end)&0xffffu));
    if(end>limit-0x30u || get32(end)!=0x70000002u || get32(end+0xcu)!=0x50000002u ||
       get32(end+0x28u)!=0x61u) {
        GA2T_CHECK(false);
        return;
    }
    GA2T_CHECK(boot->gif==16u && get32(state+0x3cu)==0u && get32(state+0x48u)==0u);
    // C04573 reads the physical CHCR. Present a stopped END tag there
    // and let the translated handler retire the active list.
    const uint32_t stopped=(vif&~0x100u)|(get32(end)<<16);
    put32(vifChannel,stopped);
    rt.memory().writeIORegister(0x10009000u,stopped);
    rt.memory().writeIORegister(0x10009030u,end+0x10u);
    GA2T_CHECK(load<uint32_t>(0x10009000u)==stopped);
    (void)Common_Vif1TagInterrupt_C04573(1u);
    GA2T_CHECK(get32(slot)==0u && get32(state+0x88u)==boot->vif+1u);
    ++boot->vif;
}

// The same client serves SCREAM A and the queue. C05448 and C05451
// use mode 1, so the writer cannot rely on a semaphore for these replies.
bool activePacket(uint32_t client,uint32_t packet)
{
    return packet && get32(packet+0x1cu)==client && get32(packet+0x14u)==packet &&
           get32(packet+0x18u)==get32(client+4u) && (get32(packet+0x10u)&1u);
}

void completeScream()
{
    const uint32_t client=kData_Sif_ClientQueue_t186, packet=get32(client);
    if(!boot || get32(client+8u)!=0xffffffffu || !activePacket(client,packet)) return;
    const uint32_t fn=get32(packet+0x20u), receive=get32(packet+0x28u);
    if(get32(packet+8u)!=0x8000000au || get32(packet+0x34u)!=get32(client+0x24u) ||
       get32(packet+0x30u)!=0u) {
        GA2T_CHECK(false);
        return;
    }
    if(fn==0x32u) {
        const uint32_t side=(get32(kData_Word_QueueIndex_t186)^1u)*4u;
        const uint32_t send=get32(kData_Ptr_QueueSend_t186+side);
        const uint32_t count=get32(send);
        if(receive!=get32(kData_Ptr_QueueReceive_t186+side) || count!=1u ||
           get32(packet+0x2cu)!=12u || get32(packet+0x24u)!=16u ||
           get32(send+4u)!=0x00080046u || get32(send+8u)!=0x3fu || get32(send+12u)!=0u) {
            GA2T_CHECK(false);
            return;
        }
        ++boot->screamBatch;
    } else {
        const uint32_t send=kData_Buf_ScreamRpcSend_t195;
        if(receive!=kData_Obj_ScreamRpcReceive_t195 || get32(packet+0x24u)!=8u ||
           get32(packet+0x2cu)!=12u) { GA2T_CHECK(false); return; }
        if(fn==0u) {
            GA2T_CHECK(get32(send)==kData_Buf_ScreamInit_t203 && get32(send+4u)==0u);
            ++boot->screamInit;
        } else if(fn==0x2du) {
            const bool first=boot->screamAreas==0u;
            GA2T_CHECK(boot->screamAreas<2u && get32(send)==(first?0x5010u:0x1c0000u) &&
                       get32(send+4u)==(first?0x20180u:0x40000u));
            ++boot->screamAreas;
        } else { GA2T_CHECK(false); return; }
    }
    put32(receive,0xffffffffu);
    put32(receive+4u,1u);
    put32(receive+8u,0xffffffffu);
    put32(packet+0x10u,get32(packet+0x10u)&~1u);
}

decltype(::ga2::abi::g_checkpointService) realCheckpoint=nullptr;
bool rebootCheckpoint(PS2Runtime &rt,R5900Context *ctx)
{
    completeDisplay(rt);
    completeScream();
    // Inspect the IOP flag without disturbing the interrupted EE register state.
    uint32_t flags=0u;
    (void)ps2_stubs::readIopSifRegister(4u,flags);
    if(get32(kData_Word_SifRpcInitialized_t187)==0u ||
       (flags&0x40000u)==0u) {
        (void)ps2_stubs::writeIopSifRegister(4u,0x60000u);
        put32(kData_Word_SifCmdInitialised_t176,1u);
        put32(kData_Obj_SifRpcPacketData_t187-0x80u,1u);
    }
    // A native back edge can have no dispatchable PC. Keep its one due
    // wake until the scheduler actually consumes it. Never grow the event
    // queue on every spin when the scheduler cannot serve that PC.
    if(!realCheckpoint || !ctx || !rt.hasFunction(ctx->pc)) return true;
    if(!realCheckpoint(rt,ctx)) return false;
    rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake,0u,0u},1u);
    return true;
}

void seedIop(PS2Runtime &rt)
{
    using namespace t194test;
    using floorfixture::literal;
    seedPrinter(rt); seedPackets(16u);
    put32(kData_Word_SifRpcInitialized_t187,1u);
    for(uint32_t client : {kData_Obj_CdInitClient_t194,kData_Sif_ClientLf_t190,
            kData_Sif_ClientCdScmd_t190,kData_Sif_ClientIopHeap_t206,kData_Obj_CdSCmdClient_t173})
        std::memset(mem(client),0,0x30u);
    const uint32_t scmd=kData_Sif_ClientCdScmd_t190;
    put32(scmd+0x28u,0x22u); put32(scmd+0x2cu,4u); put32(scmd+0x30u,4u);
    for(uint32_t word : {kData_Word_CdNcmdSema_t107,kData_Word_CdScmdSema_t107,
            kData_Word_CdRcmdSema_t107,kData_Word_CdScmdBound_t190,kData_Word_LfBound_t190})
        put32(word,0xffffffffu);
    put32(kData_Word_CdDebugLevel_t194,0u); put32(kData_Word_CdDebug_t190,0u);
    put32(kData_Word_2cfd94_t88,1u); put32(kData_Word_2cfde0_t88,0u);
    put32(kData_Word_2d2518,0u); put32(kData_Word_IopHeapReady_t206,9u);
    put32(kData_Word_RpcPending_t159,0u); put32(kData_Word_RpcIndex_t159,0u);
    put32(kData_Word_RpcQuiet_t159,0u); put32(kData_Word_ScreamLoadPending_t190,0u);
    put32(kData_Word_ScreamBatchDone_t190,0u); put32(kData_Word_ScreamHold_t190,0u);
    put32(kData_Word_QueueIndex_t186,0u);
    // Both pad libraries start cold. The EE library version is a different
    // field from the module version returned by command 0x12.
    put32(padInitWord,0u);
    put32(sdkPadReady,0u);
    std::memset(mem(kData_PadClient_t188),0,0x50u);
    std::memset(mem(kData_PadPorts_t188),0,0x1d0u);
    std::memset(mem(kData_PadBuffer_t188),0,0x80u);
    std::memset(mem(kData_SlotFlags_7fea00-0x800u),0,0x840u);
    put32(kData_Word_PadVersion_t188,0x00040002u);
    for(uint32_t client : {kData_Obj_SndRpcClient_t185,kData_Sif_ClientScreamA_t203,
                           kData_Sif_ClientScreamB_t203})
        std::memset(mem(client),0,0x28u);
    put32(kData_Word_SoundLockOwner_t165,0xffffffffu);
    *mem(kData_Byte_SoundLockCount_t165)=0u;
    put32(kData_Word_SndCmd_t185,0xffffffffu);
    put32(kData_Word_SndCmdCount_t185,0u);
    put32(kData_Word_SndCmdOffset_t185,0u);
    put32(kData_Word_SndCmdSerial_t185,0u);
    *mem(kData_Byte_SndCmdBusy_t185)=0u;
    put16(kData_Half_SndCmdFull_t185,0u);
    put32(kData_Word_SndRpcSent_t185,0u);
    put32(kData_Word_SndRpcState_t185,0u);
    std::memset(mem(kData_Buf_SndCmd_t185),0,0x800u);
    std::memset(mem(kData_Buf_SndCmdData_t185),0,0x800u);
    std::memset(mem(kData_Buf_SndRpcReceive_t185),0,0x800u);
    std::memset(mem(kData_Buf_SndRpcSend_t185),0,0x800u);
    std::memset(mem(kData_Obj_FastLoadQueue_t226),0,0x18u);
    std::memset(mem(kData_Obj_MsSystem_t215),0,0x1d4u);
    put32(kData_Word_QueueFree_t186,0u);
    put32(kData_Word_QueueFree_t186+4u,0u);
    std::memset(mem(kData_Obj_ScreamRpcReceive_t195),0,0xcu);
    put32(kData_Word_CdErrorFlag_t203,0u);
    constexpr uint32_t modules=0x006a0000u,handlers=0x006b0000u;
    for(uint32_t w=0;w<2u;++w) {
        const uint32_t first=modules+0x40u*w, image=modules+0xc00u+0x40u*w;
        literal(first,w?"first1":"first0"); literal(image,w?"img1":"img0");
        put32(kData_Table_IopFirstModule_t216+4u*w,first);
        put32(kData_Table_IopImage_t216+4u*w,image);
    }
    for(uint32_t row=0;row<9u;++row) {
        const uint32_t entry=kData_Table_IopModules_t216+0x10u*row;
        for(uint32_t w=0;w<2u;++w) {
            const uint32_t name=modules+0x100u+0x40u*(2u*row+w);
            literal(name,"m"+std::to_string(row)+"."+std::to_string(w));
            put32(entry+4u*w,name);
        }
        const uint32_t args=row?modules+0x800u+0x20u*row:0u;
        put32(entry+8u,row); put32(entry+0xcu,args);
        for(uint32_t i=0;i<row;++i) *mem(args+i)=static_cast<uint8_t>(0x30u+row+i);
    }
    literal(kData_Str_IopRebootPrefix_t194,"rom0:UDNL ");
    put32(kData_SifCmdTableSys_t81,handlers); std::memset(mem(handlers),0,0x200u);
    put32(kData_Table_C06031,0u); put32(kData_Ptr_C06031+4u,0u);
    std::memset(mem(kData_SifResetPacket_t160),0,0x68u);
    (void)sceSifSetReg(0xffffffff80000000ull,kServer);
}

void replyPad(uint32_t packet)
{
    const uint32_t b=kData_PadBuffer_t188;
    if(get32(packet+0x20u)!=1u || get32(packet+0x28u)!=b ||
       get32(packet+0x24u)!=0x80u || get32(packet+0x2cu)!=0x80u) {
        GA2T_CHECK(false);
        return;
    }
    switch(get32(b)) {
    case 0x12u:
        GA2T_CHECK(boot->padBinds==2u && !boot->padQueries);
        put32(b+0xcu,padVersion);
        ++boot->padQueries;
        break;
    case 0x10u:
        GA2T_CHECK(boot->padQueries==1u && !boot->padInits &&
                   get32(b+0x14u)==get32(kData_Word_PadVersion_t188));
        put32(b+0xcu,1u);
        ++boot->padInits;
        break;
    case 1u: {
        const uint32_t port=get32(b+4u);
        if(port>1u || get32(b+8u)!=0u || port!=boot->padOpens ||
           get32(b+0x10u)!=kData_SlotFlags_7fea00-0x800u+port*0x400u) {
            GA2T_CHECK(false);
            return;
        }
        GA2T_CHECK(boot->padInits==1u && get32(sdkPadReady)==1u);
        put32(b+0xcu,1u);
        put32(b+0x14u,padIopBase+port*0x100u);
        ++boot->padOpens;
        break;
    }
    default: GA2T_CHECK(false);
    }
}

bool replySound(uint32_t packet)
{
    const uint32_t client=kData_Obj_SndRpcClient_t185;
    if(get32(packet+0x20u)!=0u || get32(packet+0x28u)!=kData_Buf_SndRpcReceive_t185 ||
       get32(packet+0x24u)!=0x800u || get32(packet+0x2cu)!=0x800u ||
       get32(packet+0x30u)!=1u || get32(packet+0x34u)!=get32(client+0x24u) ||
       get32(client+0x1cu)!=kAddr_Game_UnpackFrameBlockTail_C04389 ||
       get32(kData_Word_SndRpcSent_t185)!=1u) return false;
    GA2T_CHECK(boot->soundBinds==1u && boot->vif==1u &&
               t194test::half(kData_Buf_SndRpcSend_t185)==0x48u &&
               t194test::half(kData_Buf_SndRpcSend_t185+2u)!=0u);
    // Empty frame with a fresh serial. C04389 -> C04239 owns the sent word.
    const uint32_t reply=kData_Buf_SndRpcReceive_t185;
    std::memset(mem(reply),0,0x800u);
    put32(reply+4u,++boot->flushes);
    put32(packet+0x10u,get32(packet+0x10u)&~1u);
    ::ga2::call<void(uint32_t)>(get32(client+0x1cu),get32(client+0x20u));
    GA2T_CHECK(get32(kData_Word_SndRpcSent_t185)==0u);
    return true;
}

void verifyFramework(uint32_t self,PS2Runtime &rt)
{
    constexpr uint32_t tables[]{0x2d3d68u,0x2f0368u,0x2d5868u,0x2fe468u,0x2f1428u};
    constexpr uint32_t dims=GA2_FAMILY_IS(A)?0xb4u:0xb8u;
    GA2T_CHECK(get32(self)==tables[GA2_DISC] && get32(self+0x18u)==0u &&
               get32(self+0x1cu)==(GA2_FAMILY_IS(A)?4u:6u) && get32(self+0x20u)==1u);
    GA2T_CHECK(get32(self+dims)==0x280u && get32(self+dims+4u)==0x1e0u &&
               get32(self+dims+8u)==0x280u && get32(self+dims+12u)==0x1c0u);
    const uint32_t records=get32(self+0x24u), controllers=get32(self+0x28u);
    GA2T_CHECK(records>=0x01000008u && records<=0x01400000u-0x140u && get32(records-8u)==4u);
    GA2T_CHECK(controllers>=0x01000000u && controllers<=0x01400000u-0x10u &&
               get32(controllers)!=0u && get32(controllers)==get32(controllers+8u) &&
               get32(controllers+4u)==0u && get32(controllers+12u)==1u);
    GA2T_CHECK(get32(self+(GA2_FAMILY_IS(A)?0xb0u:0xb4u))!=0u &&
               static_cast<int32_t>(get32(kData_Word_ThreadId_C00942))>0);
    const uint32_t state=kData_Obj_GsKick_t192;
    const uint32_t buffer=GA2_FAMILY_IS(A)?(GA2_DISC_IS(ZETTAI)?0x4e92c0u:0x4eaf40u):get32(self+0x38u);
    GA2T_CHECK(buffer!=0u && get32(state+4u)==buffer && get32(state+8u)==0x300000u &&
               get32(state+0x20u)==buffer+0x180000u && get32(state+0x3cu)==0u);
    GA2T_CHECK(get32(state+0xcu)==0u && get32(state+0x1cu)==0u &&
               get32(state+0x88u)==1u && get32(state+0x90u)==1u &&
               !(get32(gifChannel)&0x100u) && !(get32(vifChannel)&0x100u));
    GA2T_CHECK(static_cast<int32_t>(get32(kData_DisplayFlag_t208))>=0 &&
               rt.eeScheduler().semaphore(static_cast<int32_t>(get32(kData_DisplaySema_t208))) &&
               static_cast<int32_t>(get32(state+0x80u))>=0 && static_cast<int32_t>(get32(state+0x84u))>=0);
    const uint32_t table=kData_EntryTable_7fb780;
    GA2T_CHECK(get32(table)==kData_ClumpDesc_t167 && get32(table+4u)==3u &&
               get32(table+8u)==kData_ClumpDesc_t167 &&
               get32(table+12u)==firstPlugin && get32(table+16u)==firstPlugin+0x80u);
    for(uint32_t offset : {0u,0x80u}) {
        const uint32_t p=kData_SubmitBlock_7f8c20+offset;
        GA2T_CHECK(get32(p)==0x10000004u && get32(p+4u)==0u &&
                   get32(p+8u)==0x10000000u && get32(p+12u)==0x6c040025u);
    }
    GA2T_CHECK(get32(kData_Word_TexPair_t183) && get32(kData_Word_TexPair_t183+4u) &&
               get32(kData_Word_TexPair_t183)!=get32(kData_Word_TexPair_t183+4u));
    GA2T_CHECK(get32(padInitWord)==1u && get32(sdkPadReady)==1u);
    for(uint32_t port=0;port<2u;++port) {
        const uint32_t p=kData_PadPorts_t188+port*0x70u;
        GA2T_CHECK(get32(kData_SlotFlags_7fea00+port*0x10u)==1u &&
                   get32(kData_SlotTable_2cf990+port*0x10u)==1u &&
                   get32(kData_DeviceControllerWordBuffer+port*4u)==0xffffffffu);
        GA2T_CHECK(get32(p)==kData_SlotFlags_7fea00-0x800u+port*0x400u &&
                   get32(p+8u)==padIopBase+port*0x100u && get32(p+0x10u)==1u);
    }
    const uint32_t ms=kData_Obj_MsSystem_t215, entries=get32(ms+0x1a8u);
    GA2T_CHECK(get32(ms+0x1acu)==0x20u && get32(ms+0x14u)==6u &&
               get32(ms+0x1b4u)==0u && get32(ms+0x1b8u)==0x19000u);
    GA2T_CHECK(entries>=0x01000000u && entries<=0x01400000u-0x1700u &&
               get32(entries+0x84u)==0x10000u && get32(entries+31u*0xb8u+0x84u)==0x1001fu);
    GA2T_CHECK(get32(kData_Word_SndRpcSent_t185)==0u && get32(kData_Word_SoundLockOwner_t165)==0xffffffffu &&
               get32(kData_Word_SndCmd_t185)==0xffffffffu && get32(kData_Word_SndCmdOffset_t185)==0u);
    GA2T_CHECK(get32(kData_Word_IopHeapReady_t206)==0u && get32(kData_Word_RpcPending_t159)==0u &&
               !activePacket(kData_Sif_ClientQueue_t186,get32(kData_Sif_ClientQueue_t186)));
}

template<class E> void checkBody(E &e,bool guest,bool frameworkReady,t734test::ScopedCallbacks *callbacks)
{
    const bool fiber=callbacks!=nullptr;
    floorfixture::seedFloor(e,fiber);
    if(fiber) seedGraphicsData();
    seedHandles();
    using floorfixture::literal;
    // The caller, floor and resource task share one DB reader.
    literal(kMainSection[GA2_DISC],"MAIN"); literal(kMainKey[GA2_DISC],"BASE");
    literal(kSecondSection[GA2_DISC],"ROUTES"); literal(taskSection[GA2_DISC],"TASK");
    const std::vector<t44idx::Section> table{
        {"DB",{{"#0","index"}}},
        {"MAIN",{{"BASE",""},{"#0","unknown-one.zzz"},{"#1","unknown-two.zzz"}}},
        {"ROUTES",{{"#0","route-a"},{"#1","route-b"}}},
        {"TASK",{{"#0","unknown-task.zzz"}}}
    };
    t44idx::buildTable(table);
    // t44idx::kSections aliases t194test::kPackets. Move the live section records
    // before seedPackets clears the packet pool. Text and keys have separate bases.
    std::memcpy(mem(floorfixture::sections),mem(t44idx::kSections),
                table.size()*sizeof(::ga2::types::IdxSection));
    put32(t44idx::kData+8u,floorfixture::sections);
    const uint32_t routeFmt=kData_Idx389-0x88u;
    const char *routeStrings[]{"ROOT","X","Y","B%d_%d","PAIR","VAL","S%d","X%d","Y%d","Z%d","T%d","A%d","B%d","C%d","D%d"};
    constexpr uint32_t offsets[]{0,8,0x10,0x18,0x28,0x38,0x40,0x48,0x50,0x58,0x60,0x68,0x70,0x78,0x80};
    for(uint32_t i=0;i<15u;++i) literal(routeFmt+offsets[i],routeStrings[i]);
    literal(kData_Idx389,"G%d"); literal(kData_Idx389+8u,"MAX"); literal(kData_Idx389+0x10u,"MIN");
    literal(kData_Idx389+0x18u,"X%d"); literal(kData_Idx389+0x20u,"Y%d");
    literal(kData_Idx389+0x28u,"K%d"); literal(kData_Idx389+0x38u,"V%d"); literal(kData_Idx389+0x48u,"L%d");
    // The route loaders parse these synthetic named records in guest RAM.
    const std::string empty="[EMPTY]\n#0=0\n";
    literal(routeName0,"route-a"); literal(routeName1,"route-b");
    put32(floorfixture::header+4u,3u);
    for(uint32_t i=1;i<3u;++i) {
        const uint32_t n=floorfixture::named+16u*i;
        put32(n,i==1u?routeName0:routeName1); put32(n+4u,0x8300u);
        put32(n+8u,static_cast<uint32_t>(empty.size())); put32(n+12u,0u);
    }
    // Keep the index entry's data base fixed; place the route bytes relative to it.
    literal(floorfixture::data+0x8300u,empty);
    put32(kDb+0x150u,t44idx::kReader); put32(kDbSlot[GA2_DISC],kDb);
    std::memset(mem(kSelf),0,0x200u); std::memset(mem(kList),0,0x100u);
    std::memset(mem(kSlotOwner),0,0x100u);
    put32(kC00546Manager[GA2_DISC],1u);
    put32(kFrameworkSlot[GA2_DISC],0u);
    if(frameworkReady) {
        put32(kFrameworkSlot[GA2_DISC],kFramework);
        put32(kFramework+0x24u,kResources);
    }
    if(fiber) {
        seedIop(*::ga2::g_env.runtime);
        seedDisplay(*::ga2::g_env.runtime,*callbacks);
    }
    floorfixture::seedAxoCache();
    // The replacement slot must be empty; a nonzero value is destroyed first.
    put32(floorfixture::owner+0xcu,kSlotOwner);

    // Check the live DB mapping and AXO tree after all setup writes.
    GA2T_CHECK(get32(kDbSlot[GA2_DISC])==kDb && get32(kDb+0x150u)==t44idx::kReader);
    GA2T_CHECK(get32(t44idx::kReader+0xcu)==t44idx::kData &&
               get32(t44idx::kData+8u)==floorfixture::sections &&
               get32(t44idx::kData+0x10u)==table.size());
    GA2T_CHECK(get32(floorfixture::sections)==t44idx::hashOf("DB") &&
               get32(floorfixture::sections+4u)==t44idx::kText &&
               std::memcmp(mem(t44idx::kText),"DB",sizeof("DB"))==0 &&
               get32(floorfixture::sections+8u)==0u &&
               get32(floorfixture::sections+sizeof(::ga2::types::IdxSection)+8u)==1u);
    const uint32_t indexPath=get32(t44idx::kKeys+12u);
    GA2T_CHECK(get32(t44idx::kData+0xcu)==t44idx::kKeys && get32(t44idx::kKeys+4u)==0u &&
               indexPath>=t44idx::kText && indexPath<=t44idx::kSections-sizeof("index") &&
               std::memcmp(mem(indexPath),"index",sizeof("index"))==0);
    GA2T_CHECK(get32(floorfixture::ownerSlot[GA2_DISC])==floorfixture::owner &&
               get32(floorfixture::owner+4u)==floorfixture::manager &&
               get32(floorfixture::manager+8u)==floorfixture::head &&
               get32(floorfixture::head+4u)==floorfixture::nodes);
    for(uint32_t i=0;i<4u;++i) {
        const uint32_t node=floorfixture::nodes+i*0x100u;
        GA2T_CHECK(std::memcmp(mem(node+0x10u),floorfixture::keys[i],
                               std::strlen(floorfixture::keys[i])+1u)==0 &&
                   get32(node+0x58u)==floorfixture::axos+i*0x100u);
    }
    constexpr uint32_t value=0x00965000u;
    Common_ListInit(gptr<void>(value));
    Common_ListInit(gptr<void>(kList));
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),0x00d30000u,0x4000u,0x80u);
    const uint32_t sp=get(e.ctx,29u);
    const uint32_t result=invoke<&C03929>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),value,gptr<void>(kList));
    GA2T_CHECK(result==1u && get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
    const uint32_t framework=load<uint32_t>(kFrameworkSlot[GA2_DISC]);
    if(fiber && framework) {
        completeScream();
        verifyFramework(framework,*::ga2::g_env.runtime);
    }
    GA2T_CHECK(framework!=0u && (!frameworkReady || framework==kFramework));
    if(framework) GA2T_CHECK(load<uint32_t>(framework+0x24u)!=0u);
    GA2T_CHECK(load<uint32_t>(kSelf+8u)==kList && load<uint32_t>(kSelf+0xcu)==value);
    GA2T_CHECK(load<uint32_t>(kSelf+0x74u)==0xffffffffu && load<uint32_t>(kSelf+0x1cu)!=0u && load<uint32_t>(kSelf+0x20u)!=0u);
    const uint32_t floor=load<uint32_t>(kSelf+0x10u);
    GA2T_CHECK(floor!=0u && load<uint32_t>(kSelf+0x14u)!=0u && load<uint32_t>(kSelf+0x18u)!=0u);
    if(floor) {
        GA2T_CHECK(load<uint32_t>(floor)==4u && load<uint32_t>(floor+0x58u)==load<uint32_t>(kSelf+0x14u));
        constexpr uint32_t expectedAxo[]{0u,1u,2u,3u};
        for(uint32_t i=0;i<4u;++i) {
            const uint32_t r=load<uint32_t>(floor+4u+4u*i);
            GA2T_CHECK(r!=0u);
            if(!r) continue;
            GA2T_CHECK(load<uint32_t>(r+0x10u)==floorfixture::axos+expectedAxo[i]*0x100u);
            GA2T_CHECK(load<uint32_t>(r+0x324u)==(i<3u?load<uint32_t>(floor+8u+4u*i):0u));
            GA2T_CHECK(load<uint32_t>(r+0x0cu)==0x3f800000u);
            GA2T_CHECK(load<float>(r+4u)==static_cast<float>(i)*-20.0f);
        }
        for(uint32_t i=0;i<16u;++i) GA2T_CHECK(load<uint32_t>(floor+0x18u+4u*i)==0u);
    }
    GA2T_CHECK(load<uint32_t>(kSlotOwner)!=0u && load<uint32_t>(kSlotOwner+0x18u)==0xffffffffu);
    const uint32_t camera=load<uint32_t>(kSlotOwner);
    if(camera)
        GA2T_CHECK(load<uint32_t>(camera+0x120u)==load<uint32_t>(kSelf+0x24u));
}

void check(bool guest,bool frameworkReady)
{
    if(frameworkReady) {
        Env e; GA2T_CHECK(e.ok); if(e.ok) checkBody(e,guest,true,nullptr);
        return;
    }
    t170::World world;
    if(!world.ram) { GA2T_CHECK(false); return; }
    unsigned modules=0,binds=0,cdInits=0,modes=0,heaps=0;
    const uint32_t cd=kData_Obj_CdInitClient_t194,lf=kData_Sif_ClientLf_t190,
                   scmd=kData_Sif_ClientCdScmd_t190,heap=kData_Sif_ClientIopHeap_t206;
    t734test::ScopedCallbacks callbacks(world.runtime);
    BootChecks checks;
    bool returned=false;
    world.run([&](R5900Context &c,PS2Runtime &) {
        const auto old=::ga2::abi::g_checkpointService;
        boot=&checks;
        realCheckpoint=old;
        ::ga2::abi::g_checkpointService=&rebootCheckpoint;
        ::ga2::g_env.runtime->eeScheduler().postEventAfterCycles({EeEventType::ExternalWake,0u,0u},1u);
        struct Restore {
            decltype(::ga2::abi::g_checkpointService) old;
            ~Restore() { ::ga2::abi::g_checkpointService=old; realCheckpoint=nullptr; boot=nullptr; }
        } restore{old};
        FiberView e{c};
        checkBody(e,guest,false,&callbacks);
        returned=true;
    },[&](R5900Context &c,PS2Runtime &rt) {
        // Match the blocked client's actual packet and semaphore, as in init293.
        for(unsigned turn=0;turn<200u;++turn) {
            completeScream();
            uint32_t which=0u;
            for(uint32_t client : {cd,lf,scmd,heap,kData_Obj_SndRpcClient_t185,
                                   kData_Sif_ClientScreamA_t203,kData_Sif_ClientScreamB_t203,
                                   kData_PadClient_t188,kData_PadClient_t188+0x28u}) {
                const int id=static_cast<int32_t>(get32(client+8u));
                if(id<=0 || !rt.eeScheduler().semaphore(id) || world.waiters(id)!=1u ||
                   !activePacket(client,get32(client))) continue;
                GA2T_CHECK(which==0u);
                which=client;
            }
            if(!which) return;
            const uint32_t packet=get32(which), function=get32(packet+0x20u);
            const uint32_t sema=get32(which+8u);
            ::ga2::g_env.ctx=&c;
            const bool pad=which==kData_PadClient_t188 || which==kData_PadClient_t188+0x28u;
            const bool scream=which==kData_Sif_ClientScreamA_t203 || which==kData_Sif_ClientScreamB_t203;
            const bool sound=which==kData_Obj_SndRpcClient_t185;
            const uint32_t sid=pad ? 0x80000100u+(which!=kData_PadClient_t188) :
                scream ? 0x123456u+(which!=kData_Sif_ClientScreamA_t203) :
                sound ? 0x12345u : which==cd ? 0x80000592u : which==lf ? 0x80000006u :
                which==scmd ? 0x80000593u : 0x80000003u;
            if(function==sid && get32(packet+8u)==0x80000009u) {
                if(pad) ++checks.padBinds;
                else if(scream) ++checks.screamBinds;
                else if(sound) ++checks.soundBinds;
                else { ++binds; if(which==heap) ++heaps; }
                // Keep the command buffer, the server record and the server's
                // send area distinct. Each bind fills only its own client.
                const uint32_t server=0x00060000u+(binds+checks.padBinds+checks.screamBinds+checks.soundBinds)*0x1000u;
                put32(which+0x14u,server);
                put32(which+0x24u,server+0x800u);
            } else if(get32(packet+8u)!=0x8000000au) {
                GA2T_CHECK(false);
                return;
            } else if(which==cd && function==0u) {
                ++cdInits;
                put32(kData_Buf_CdInitReceive_t194+0xcu,0xffu);
            } else if(which==scmd && function==0x22u) {
                ++modes;
                put32(kData_Buf_CdMmodeReceive_t203,1u);
            } else if(which==scmd && function==1u && get32(packet+0x28u)==kData_CdReply_t199 &&
                      get32(packet+0x2cu)==0x10u) {
                ++checks.clocks;
                put32(kData_CdReply_t199,1u);
                put32(kData_CdReply_t199+4u,0x31122400u);
                put32(kData_CdReply_t199+8u,0u);
                put32(kData_CdReply_t199+12u,0u);
            } else if(which==lf && (function==0xffu || function==0u)) {
                const uint32_t buf=kData_Buf_LfReceive_t190;
                if(function==0xffu) put32(buf,0u);
                else { ++modules; put32(buf,0x10u); put32(buf+4u,0u); }
            } else if(which==kData_PadClient_t188) {
                replyPad(packet);
            } else if(sound && replySound(packet)) {
                // The end callback has already consumed this packet.
            } else {
                GA2T_CHECK(false);
                return;
            }
            if(!sound || function==sid) put32(packet+0x10u,get32(packet+0x10u)&~1u);
            (void)SignalSema(static_cast<uint64_t>(sema));
        }
    },2);
    GA2T_CHECK(returned);
    GA2T_CHECK(modules==9u && binds==5u && heaps==1u);
    GA2T_CHECK(cdInits==2u && modes==1u && checks.clocks==1u);
    GA2T_CHECK(checks.gif==16u && checks.vif==1u);
    GA2T_CHECK(checks.padBinds==2u && checks.padQueries==1u &&
               checks.padInits==1u && checks.padOpens==2u);
    GA2T_CHECK(checks.soundBinds==1u && checks.flushes==2u &&
               checks.screamBinds==2u && checks.screamInit==1u &&
               checks.screamBatch==1u && checks.screamAreas==2u);
}
}}

namespace tests {
int runW686C03929() {
    const int before=::ga2test::counters().failures;
    check(false,false); check(true,false); check(false,true); check(true,true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW686C03929);
}
GA2_END_DISC_NS

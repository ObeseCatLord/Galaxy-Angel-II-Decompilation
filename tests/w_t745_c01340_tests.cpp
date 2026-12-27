#include "ga2gen.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t157_support.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t234.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t kEntry[5]={0x14fbe8u,0x1535d8u,0x150450u,0x1552b8u,0x1541f0u};
constexpr uint32_t kFrameworkSlot[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kFrameSize[5]={0x390u,0x390u,0x390u,0x3a0u,0x390u};
constexpr uint32_t kSaveBase[5]={0x340u,0x340u,0x340u,0x350u,0x340u};
constexpr uint32_t kSelf=0x00a00000u,kFramework=0x00a10000u,kElements=0x00a11000u;
constexpr uint32_t kSceneOffset[5]={0x148u,0x1e4u,0x148u,0x1b0u,0x1e8u};
constexpr uint32_t kResetOffset[5]={0xcecu,0xe28u,0xcecu,0x1094u,0xe2cu};
constexpr uint32_t kFirstCleared[5]={0x08u,0x20u,0x08u,0x20u,0x20u};
constexpr uint32_t kLanguageCacheOffset[5]={0x1ecu,0x1f0u,0x1ecu,0x250u,0x1f0u};
constexpr uint32_t kCommonPath[5]={0x2ddff0u,0x2fab40u,0x2dfba0u,0x308f30u,0x2fbe50u};
constexpr uint32_t kSavePath[5]={0x2de000u,0x2fab50u,0x2dfbb0u,0x308f40u,0x2fbe60u};
constexpr uint32_t kPartsPath[5]={0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
constexpr uint32_t kPartsStrings[5]={0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
constexpr uint32_t kNamedHeader=0x00a12000u,kNamedEntries=0x00a12100u,kNamedData=0x00a12300u;
constexpr uint32_t kNamedNames=0x00a13000u;
constexpr uint32_t kManager=0x00a14000u;

std::string guestString(uint32_t address)
{
    std::string s;
    for(uint32_t i=0;i<0x100u;++i) {
        const char c=static_cast<char>(load<uint8_t>(address+i));
        if(c=='\0') break;
        s.push_back(c);
    }
    return s;
}

void installNamedInputs()
{
    struct File { std::string path, bytes; };
    const auto text=[](uint32_t at,const char *v){std::strcpy(reinterpret_cast<char*>(mem(at)),v);};
    const uint32_t section=kPartsStrings[GA2_DISC];
    constexpr uint32_t labels=0xa15000u;
    put32(section,labels);put32(section+4u,labels+16u);put32(section+8u,labels+32u);
    text(labels,"BASE");text(labels+16u,"BASEDIR");text(labels+32u,"PARTS");
    text(kCommonPath[GA2_DISC],"common.idx");
    text(kSavePath[GA2_DISC],"save.idx");
    text(kPartsPath[GA2_DISC],"scene.idx");
    text(kPartsPath[GA2_DISC]+24u,"MSG%d");
    constexpr uint32_t sections[]={0x2de088u,0x2fabd8u,0x2dfc38u,0x308fc8u,0x2fbee8u};
    const auto base=sections[GA2_DISC];
    text(base,"SAVE");
    for(unsigned i=0;i<5;i++)text(base+0x10u+i*8u,("KEY"+std::to_string(i)).c_str());
    text(base+0x40u,"ROWS");text(base+0x50u,"R%d");text(base+0x60u,"COUNT");
    text(base+0x68u,"A%d");text(base+0x78u,"B%d");text(base+0x88u,"C");
    text(base+0x98u,"LIST");text(base+0xa8u,"OPTIONS");text(base+0xb8u,"FLAGS");
    const std::string parts="[BASE]\nBASEDIR=base\n[PARTS]\n#0=one\n#1=two\n";
    const std::string cfg="[SAVE]\nKEY0=test\nKEY1=icon.bin\nKEY2=slot\nKEY3=system\nKEY4=data\nROWS=4\nCOUNT=1\n[LIST]\n#0=first\n[OPTIONS]\nFLAGS=173\n";
    std::vector<File> files{
        {guestString(kCommonPath[GA2_DISC]),"[common]\n#0=0\n"},
        {guestString(kSavePath[GA2_DISC]),cfg},
        {guestString(kPartsPath[GA2_DISC]),parts},
        {"icon.bin",std::string(64u,'x')}
    };
    std::sort(files.begin(),files.end(),[](const File &a,const File &b){return a.path<b.path;});
    std::memset(mem(kData_NamedTables),0,8u*0x28u);
    std::memset(mem(kNamedHeader),0,0x20u);
    put32(kData_NamedTables+4u,kNamedHeader);
    put32(kData_NamedTables+8u,kNamedEntries);
    put32(kData_NamedTables+0xcu,kNamedData);
    put32(kData_NamedTables+0x24u,1u);
    put32(kNamedHeader+4u,static_cast<uint32_t>(files.size()));
    uint32_t offset=0u;
    for(uint32_t i=0;i<files.size();++i) {
        const uint32_t name=kNamedNames+i*0x100u;
        std::memcpy(mem(name),files[i].path.c_str(),files[i].path.size()+1u);
        const uint32_t entry=kNamedEntries+i*0x10u;
        put32(entry,name); put32(entry+4u,offset);
        put32(entry+8u,static_cast<uint32_t>(files[i].bytes.size())); put32(entry+0xcu,0u);
        std::memcpy(mem(kNamedData+offset),files[i].bytes.data(),files[i].bytes.size());
        offset+=static_cast<uint32_t>(files[i].bytes.size());
    }
}
void seed()
{
    t44idx::setupLibc();
    // Six save rows and two auxiliary buffers alone need 0x45200 bytes.
    seedHeap(kData_Heap_t181,t181test::kHeapBlock,0x100000u);
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    constexpr uint32_t hooks[]{0x2b64d0u,0x2d29d0u,0x2b7fd0u,0x2e0a50u,0x2d3a50u};
    put32(hooks[GA2_DISC],0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    constexpr uint32_t second=0xa16000u,pool=0xa17000u;
    put32(kData_NodeList_7fb700,second+0x1cu);
    put32(second+0x1cu,second+0x11cu);
    put32(second+0x11cu,kData_NodeList_7fb700);
    std::memcpy(mem(second+0x34u),"one",4u);
    std::memcpy(mem(second+0x134u),"two",4u);
    put32(second+0x18u,4u);put32(second+0x118u,7u);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),pool,0x400,0x118);
    put32(kData_Word_FontRefs_t173,1u);
    std::memset(mem(kSelf),0,0x1200u);
    std::memset(mem(kFramework),0,0x100u);
    std::memset(mem(kElements),0,0x100u);
    put32(kFramework+0x24u,kElements);
    put32(kFrameworkSlot[GA2_DISC],kFramework);
    // The active galaxy scene owns the system settings read by the save dialog.
    put32(kFrameworkSlot[GA2_DISC]+4u,0x00a18000u);
    put32(0x00a1801cu,0x00a19000u);
    std::memset(mem(0x00a19000u),0,0x400u);
    // C00234 resolves every resource path through the real NamedTables index.
    installNamedInputs();
    // C01525 receives this manager through scene+0x48 and inserts its node into
    // the manager's circular list. Keep the empty list sentinel valid.
    put32(kManager,kManager); put32(kManager+4u,kManager);
    put32(kSelf,kManager);
#if GA2_DISC_IS(ZETTAI)
    // A store using the larger Eigou-1 layout would reach the next allocation.
    put32(kSelf+0x1088u,0xa5a5a5a5u);
    put32(kSelf+0xe04u,0x12345678u);
    put32(kSelf+0xe10u,0x87654321u);
    put32(0xa19000u,0x10203040u);
    put32(0xa19130u,0x55667788u);
    put32(0xa19134u,0xffffffffu);
#elif GA2_DISC_IS(EIGOU_1)
    put32(0xa19008u,0x10203040u);
    put32(0xa1ab38u,0x55667788u);
#endif
}
void run(bool guest,uint32_t mode)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); seed();
    const uint32_t sp=get(e.ctx,29u);
    (void)invoke<&C01340>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),mode);
    GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
    const uint32_t frame=sp-kFrameSize[GA2_DISC];
    for(uint32_t i=0;i<8u;++i)
        GA2T_CHECK(get64(frame+kSaveBase[GA2_DISC]+8u*i)==pattern(16u+i));
    GA2T_CHECK(get64(frame+kSaveBase[GA2_DISC]+0x40u)==pattern(30u));
    GA2T_CHECK(get64(frame+kSaveBase[GA2_DISC]+0x48u)==kReturn);
#if GA2_DISC_IS(ZETTAI)
    GA2T_CHECK(get32(kSelf+0xe04u)==0x12345678u);
    GA2T_CHECK(get32(kSelf+0xe10u)==0x87654321u);
    const uint32_t systemBuffer=get32(kSelf+0xa58u);
    GA2T_CHECK(get32(systemBuffer)==0x10203040u);
    GA2T_CHECK(get32(systemBuffer+0x130u)==0x55667788u);
    GA2T_CHECK(get32(systemBuffer+0x138u)==0u);
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1d4u)==0x138u);
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1d8u)==0x8a18u);
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1ecu)==kSelf+0xa6cu);
    GA2T_CHECK(get32(kSelf+0x1088u)==0xa5a5a5a5u);
#elif GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(get32(kSelf+0xe00u))==0x10203040u);
    GA2T_CHECK(get32(get32(kSelf+0xe00u)+0x1b30u)==0x55667788u);
    GA2T_CHECK(get32(get32(kSelf+0xe08u)+0x937cu)==0u);
#endif
    constexpr uint32_t listOffsets[]{0xbbcu,0xcf8u,0xbbcu,0xf64u,0xcfcu};
    constexpr uint32_t saveOffsets[]{0xa54u,0xb90u,0xa54u,0xdfcu,0xb94u};
    const uint32_t list=kSelf+listOffsets[GA2_DISC];
    const uint32_t save=kSelf+saveOffsets[GA2_DISC];
    GA2T_CHECK(guestString(kData_Block_2bcca0+0x60u)=="test");
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1f0u)==get32(list+8u*0x24u));
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1f4u)==list);
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1e0u)==get32(save+4u));
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1e4u)==get32(save));
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1e8u)==get32(save+0x10u));
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1bcu)==get32(save-8u));
    GA2T_CHECK(get32(kData_Block_2bcca0+0x1c0u)==get32(save-4u));
    GA2T_CHECK(get32(list+8u*0x24u+4u)==173u);
    GA2T_CHECK(load<uint32_t>(kSelf+kResetOffset[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kSelf+kSceneOffset[GA2_DISC])!=0u);
    for(uint32_t i=0;i<5u;++i)
        GA2T_CHECK(load<uint32_t>(kSelf+kFirstCleared[GA2_DISC]+4u*i)==0u);
#if GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(ZETTAI)
    for(uint32_t i=0;i<=6u;++i) {
        const uint32_t row=kSelf+0xa80u+0x30u*i;
        const uint32_t buffer=get32(row+0xcu);
        GA2T_CHECK((buffer!=0u)==(i<6u));
        for(uint32_t j=0;j<i;++j)
            GA2T_CHECK(buffer!=get32(kSelf+0xa8cu+0x30u*j));
        GA2T_CHECK(get32(row+0x10u)==0xffffffffu);
        GA2T_CHECK(get32(row+0x14u)==0u && get32(row+0x18u)==0u);
    }
#endif
    const uint32_t scene=load<uint32_t>(kSelf+kSceneOffset[GA2_DISC]);
#if GA2_DISC_IS(EIGOU_2)
    GA2T_CHECK(load<uint32_t>(scene+kLanguageCacheOffset[GA2_DISC])==(mode<=1u?3u:(mode<4u?4u:5u)));
#else
    GA2T_CHECK(load<uint32_t>(scene+kLanguageCacheOffset[GA2_DISC])==(mode<=1u?3u:(mode==2u?4u:5u)));
#endif
    GA2T_CHECK(load<uint32_t>(scene+0x48u)==kManager);
    GA2T_CHECK(load<uint32_t>(scene+8u)==kData_Vtbl_SysDialogA_t234);
    GA2T_CHECK(load<uint32_t>(kNamedHeader+4u)==4u);
    GA2T_CHECK(load<uint32_t>(kFrameworkSlot[GA2_DISC])==kFramework);
}
}}
namespace tests {
int runW745C01340()
{
    const int before=::ga2test::counters().failures;
    run(false,2u); run(true,2u);
    run(false,3u); run(true,3u);
#if GA2_DISC_IS(EIGOU_2)
    run(false,4u); run(true,4u);
#endif
    run(false,5u); run(true,5u);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW745C01340);
}
GA2_END_DISC_NS

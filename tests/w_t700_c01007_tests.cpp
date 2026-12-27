#include "ga2/data_addr_n5_b.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t197_support.h"
#include "w_t705_display.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t115test;
using namespace t181test;
using namespace t197test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t self=0x00950000u;
constexpr uint32_t voice=0x00970000u;
constexpr uint32_t entries[5]={0x0013ad28u,0x0013b920u,0x0013b588u,0x0013bae8u,0x0013c638u};
constexpr uint32_t data[5][15]={
    {0x2dd328,0x2dd330,0x2dd348,0x2dd2f8,0x2dd350,0x2dd358,0x2dd360,0x2dd370,0x2dd378,0x2dd380,0x2dd390,0x2dd398,0x2dd3a0,0x2dd3b0,0x2dd3b8},
    {0x2f9b88,0x2f9b90,0x2f9ba8,0x2f9b58,0x2f9bb0,0x2f9bb8,0x2f9bc0,0x2f9bd0,0x2f9be0,0x2f9be8,0x2f9bf8,0x2f9c00,0x2f9c08,0x2f9c18,0x2f9c20},
    {0x2deef0,0x2deef8,0x2def10,0x2deec0,0x2def18,0x2def20,0x2def28,0x2def38,0x2def40,0x2def48,0x2def58,0x2def60,0x2def68,0x2def78,0x2def80},
    {0x307e00,0x307e08,0x307e20,0x307dd0,0x307e28,0x307e30,0x307e38,0x307e48,0x307e58,0x307e60,0x307e70,0x307e78,0x307e80,0x307e90,0x307e98},
    {0x2faeb8,0x2faec0,0x2faed8,0x2fae88,0x2faee0,0x2faee8,0x2faef0,0x2faf00,0x2faf10,0x2faf18,0x2faf28,0x2faf30,0x2faf38,0x2faf48,0x2faf50}
};
constexpr uint32_t voiceSlots[5]={0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
constexpr uint32_t axoManagerSlots[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t axoManager=0x00972000u;
constexpr uint32_t rootSlots[5]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t negOffsets[5]={0x44u,0x80u,0x48u,0x68u,0x80u};
constexpr uint32_t floatOffsets[5]={0x50u,0x8cu,0x54u,0x74u,0x8cu};
constexpr uint32_t intOffsets[5]={0x70u,0xa8u,0x70u,0x90u,0xa8u};
constexpr uint32_t countOffsets[5]={0x74u,0xb0u,0x74u,0x98u,0xb0u};
constexpr uint32_t scalarOffsets[5]={0x5cu,0x98u,0x60u,0x80u,0x98u};
constexpr uint32_t scalarCounts[5]={3u,2u,2u,2u,2u};
constexpr uint32_t laneOffsets[5][3]={{0x10u,0x1cu,0u},{0x10u,0x18u,0x20u},{0x10u,0x18u,0x20u},{0x10u,0x18u,0x20u},{0x10u,0x18u,0x20u}};
constexpr uint32_t laneCounts[5]={2u,3u,3u,2u,3u};
constexpr uint32_t modelSections[5]={0x2dd2f0u,0x2f9b50u,0x2deeb8u,0x307dc8u,0x2fae80u};

std::string textAt(uint32_t address) {
    std::string result;
    for(uint32_t i=0;i<128u;++i) {
        const char c=static_cast<char>(load<uint8_t>(address+i));
        if(c==0) break;
        result.push_back(c);
    }
    return result;
}
void run(bool guest,bool withDisplayEntry,int32_t mode) {
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kData_Word_TextFd_t205,0xffffffffu);
    put32(kData_Hook_PathLoad_t216,0u);
    if(!GA2_FAMILY_IS(A)) {
        put32(kData_Word_SoundLockOwner_t165,0xffffffffu);
        put32(kData_Word_SndCmd_t185,0xffffffffu);
    }
    t44idx::setupLibc();
    seedDefaultHeap();
    strtodenv::seedDivisionTables();t157test::seedStdio();
    const auto putText=[](uint32_t at,const std::string& x){std::memcpy(mem(at),x.c_str(),x.size()+1u);};
    constexpr const char *labels[]={"cache","title","LANES","BASEDIR","SCALAR","VALUE","FLOAT","INT","NAME0","NAME1","PICKS","DISPLAY","TRIPLES","VOICE","PATH"};
    for(unsigned i=0;i<15;++i)putText(data[GA2_DISC][i],labels[i]);
    constexpr uint32_t volumeKeys[]={0u,0x2f9bd8u,0u,0x307e50u,0x2faf08u};
    if(volumeKeys[GA2_DISC]) putText(volumeKeys[GA2_DISC],"VOLUME");
    constexpr const char *keys[]{"BGMODEL","BASEDIR","%s%s","ROT%d","CAMPOS","CAMROT","FOVV"};
    for(unsigned i=0;i<7;++i)putText(modelSections[GA2_DISC]+8u*i,keys[i]);

    constexpr uint32_t framework[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    put32(framework[GA2_DISC],0x9e0000u);

    // C00546 checks the per-disc AXO manager global before it parses the
    // resource suffix. This test uses an unsupported suffix, so the manager
    // is only required to be present; no AXO operations are dispatched.
    std::memset(mem(axoManager),0,0x100u);
    put32(axoManagerSlots[GA2_DISC],axoManager);

    std::vector<t44idx::Section> fixture;
    const auto add=[&](uint32_t sec,std::vector<t44idx::Entry> rows={}) {
        fixture.push_back({textAt(sec),std::move(rows)});
    };
    add(data[GA2_DISC][2],{{textAt(data[GA2_DISC][3]),"base"},{"#0","left0.zzz"},{"#1","right0.zzz"},{"#2","left1.zzz"},{"#3","right1.zzz"},{"#4","left2.zzz"},{"#5","right2.zzz"}});
    // On these discs the first scalar is also C01012's part count.
    // Keep it within the initialized part array, even when resources are absent.

    add(data[GA2_DISC][4],{{"#0","2"},{"#1","12"},{"#2","13"}});
    add(data[GA2_DISC][5],{{textAt(data[GA2_DISC][6]),"1.25"},{textAt(data[GA2_DISC][7]),"7"},
        {textAt(data[GA2_DISC][8]),""},{textAt(data[GA2_DISC][9]),""}});
    if(volumeKeys[GA2_DISC] && withDisplayEntry) fixture.back().entries.push_back({"VOLUME","177"});
    add(data[GA2_DISC][10],withDisplayEntry?std::vector<t44idx::Entry>{{"#0","-1"}}:std::vector<t44idx::Entry>{{"#0","2"},{"#1","-1"},{"#2","4"}});
    add(data[GA2_DISC][11],withDisplayEntry?std::vector<t44idx::Entry>{{"#0","unsupported.not-supported"}}:std::vector<t44idx::Entry>{});
    add(data[GA2_DISC][12],{});
    add(data[GA2_DISC][13],{{textAt(data[GA2_DISC][14]),""}});
    add(modelSections[GA2_DISC],{{textAt(data[GA2_DISC][3]),"synthetic/"},{"#0","model0"},{"#1","model1"}});
    std::string text;
    for(const auto &section:fixture){
        text+="["+section.name+"]\n";
        for(const auto &entry:section.entries)text+=entry.key+"="+entry.value+"\n";
    }
    constexpr uint32_t header=0xc30000u,entriesBase=0xc31000u,bytes=0xc32000u;
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header);put32(kData_NamedTables+8u,entriesBase);
    put32(kData_NamedTables+0xcu,bytes);put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,2u);
    put32(entriesBase,data[GA2_DISC][0]);put32(entriesBase+4u,0u);put32(entriesBase+8u,5u);
    put32(entriesBase+16u,data[GA2_DISC][1]);put32(entriesBase+20u,0x100u);put32(entriesBase+24u,text.size());
    putText(bytes,"cache");putText(bytes+0x100u,text);

    stubs().reset();
    prepareSceneDisplay(env);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),0xac0000u,0x4000u,0x100u);
    // Keep the menu lookup deterministic with or without the original data image.
    constexpr uint32_t tables[]={0u,0x2f9b20u,0x2dee90u,0x307da0u,0x2fae50u};
    if(tables[GA2_DISC]) {
        put32(tables[GA2_DISC],0u);
        put32(tables[GA2_DISC]+4u,1u);
    }
    constexpr uint32_t fallback[]={0x2bcfb0u,0x2d94f4u,0x2beaccu,0x2e7594u,0x2da59cu};
    put32(fallback[GA2_DISC],0u);
    constexpr uint32_t displayBuffer=0xc10000u;

    std::memset(mem(self),0,0x240u);
    for(uint32_t lane=0;lane<laneCounts[GA2_DISC];++lane)
        for(uint32_t i=0;i<(GA2_DISC_IS(ZETTAI)?3u:2u);++i)
            put32(self+laneOffsets[GA2_DISC][lane]+4u*i,0xccccccccu);
    // Seed the words cleared after reader deletion, including the loop ranges.
    constexpr uint32_t clearLow[]={0x28u,0x28u,0x28u,0x20u,0x28u};
    constexpr uint32_t clearHigh[]={0x40u,0x44u,0x44u,0x34u,0x44u};
    constexpr uint32_t extra[][2]={{0x58u,0x4cu},{0x94u,0x88u},{0x5cu,0x50u},{0x7cu,0x70u},{0x94u,0x88u}};
    for(uint32_t off=clearLow[GA2_DISC];off<=clearHigh[GA2_DISC];off+=4u)
        put32(self+off,0xccccccccu);
    for(uint32_t off:extra[GA2_DISC]) put32(self+off,0xccccccccu);
    if(volumeKeys[GA2_DISC]) {
        put32(self+negOffsets[GA2_DISC]-8u,0xccccccccu);
        put32(self+negOffsets[GA2_DISC]-4u,0xccccccccu);
    }
    std::memset(mem(voice),0,0x100u);
    put32(voiceSlots[GA2_DISC],voice);
    put32(voice+0xa4u,1u);
    constexpr uint32_t bgmSlots[]={0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
    constexpr uint32_t bgm=0xa10000u, fade=0xa00000u;
    std::memset(mem(bgm),0,0x10000u);
    std::memset(mem(fade),0,0x20u);
    put32(bgmSlots[GA2_DISC],bgm);
    put32(bgmSlots[GA2_DISC]+4u,fade);
    constexpr uint32_t sceneRoot=0x00980000u, cgManager=0x00990000u;
    constexpr uint32_t axoTree=0x009a0000u, axoHeader=0x009a0100u;
    constexpr uint32_t axoLeft=0x009a0200u, axoRight=0x009a0300u;
    constexpr uint32_t axoLeftValue=0x009a1000u, axoRightValue=0x009a2000u;
    put32(rootSlots[GA2_DISC],sceneRoot);
    put32(sceneRoot+4u,cgManager); put32(sceneRoot+0xcu,0x9d0000u);
    // C01003 formats its two IDX entries with the literal "%s%s". Seed the
    // AXO manager's std::map tree with both resulting keys, following the
    // verified C03909/C06161 cache fixture so neither lookup enters the file
    // loader with a null buffer.
    put32(cgManager+4u,axoTree); put32(cgManager+8u,axoHeader); put32(cgManager+0xcu,2u);
    put32(axoTree+4u,axoHeader);
    put32(axoHeader+4u,axoLeft); put32(axoHeader+8u,axoLeft); put32(axoHeader+0xcu,axoRight);
    put32(axoLeft,1u);put32(axoLeft+4u,axoHeader); put32(axoLeft+0xcu,axoRight); put32(axoLeft+0x58u,axoLeftValue);
    std::memcpy(mem(axoLeft+0x10u),"synthetic/model0",17u);*mem(axoLeft+0x51u)=16u;
    put32(axoRight+4u,axoLeft); put32(axoRight+0x58u,axoRightValue);
    std::memcpy(mem(axoRight+0x10u),"synthetic/model1",17u);*mem(axoRight+0x51u)=16u;
    constexpr uint32_t sceneSlots[]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
    constexpr uint32_t offsets[]={0x9da8u,0x9da4u,0x9da8u,0xaeb8u,0x9da8u};
    constexpr uint32_t scene=0xb50000u,sub=0xb60000u,field=sub+offsets[GA2_DISC];
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1cu,sub);
    put32(field,11u); put32(field-4u,12u); put32(field+4u,13u);
    const uint32_t stack=get(env.ctx,29u);
    invoke<&CScene_Title_vfn_1>(env,guest,entries[GA2_DISC],gptr<void>(self),mode);
    GA2T_CHECK(get32(self+0x0cu)!=0u);
    constexpr uint32_t configOffsets[5]={0x98u,0xd4u,0x98u,0xbcu,0xd4u};
    const uint32_t config=get32(self+configOffsets[GA2_DISC]);
    GA2T_CHECK(config!=0u);
    if(config!=0u) {
        GA2T_CHECK(get32(config+0x24u)==axoLeftValue);
        GA2T_CHECK(get32(config+0x28u)==axoRightValue);
    }
    constexpr uint32_t objectCountOffsets[5]={0x7cu,0xb8u,0x7cu,0xa0u,0xb8u};
    constexpr uint32_t objectListOffsets[5]={0x80u,0xbcu,0x80u,0xa4u,0xbcu};
    constexpr uint32_t overlayOffsets[5]={0x84u,0xc0u,0x84u,0xa8u,0xc0u};
    GA2T_CHECK(get32(self+objectCountOffsets[GA2_DISC])==(withDisplayEntry?1u:0u));
    const uint32_t objectList=get32(self+objectListOffsets[GA2_DISC]);
    const uint32_t overlay=get32(self+overlayOffsets[GA2_DISC]);
    if(withDisplayEntry){
        GA2T_CHECK(objectList!=0u&&get32(objectList)==0u);
        GA2T_CHECK(overlay!=0u&&get32(self+0x0cu)!=0u);
        if(overlay!=0u){
            const uint32_t head=get32(self+0x0cu);
            GA2T_CHECK(get32(head)==overlay&&get32(head+4u)==overlay);
            GA2T_CHECK(get32(overlay)==head&&get32(overlay+4u)==head);
            GA2T_CHECK(get32(overlay+0x28u)==displayBuffer);
        }
    }else GA2T_CHECK(objectList==0u&&overlay==0u);
    // With no pending fade, C01012 resolves the initial -1 from the scene flags.
    GA2T_CHECK(get32(self+negOffsets[GA2_DISC])==0u);
    GA2T_CHECK(get32(self+countOffsets[GA2_DISC])==(withDisplayEntry?0u:2u));
    constexpr uint32_t selectedListOffsets[5]={0x78u,0xb4u,0x78u,0x9cu,0xb4u};
    const uint32_t selected=get32(self+selectedListOffsets[GA2_DISC]);
    if(withDisplayEntry) GA2T_CHECK(selected==0u);
    else GA2T_CHECK(selected!=0u&&get32(selected)==2u&&get32(selected+4u)==4u);
    for(uint32_t i=0;i<scalarCounts[GA2_DISC];++i) {
        const uint32_t off=scalarOffsets[GA2_DISC]+4u*i;
        GA2T_CHECK(get32(self+off)==(i==0u?2u:11u+i));
    }
    if(volumeKeys[GA2_DISC]) GA2T_CHECK(get32(self+intOffsets[GA2_DISC]+4u)==(withDisplayEntry?177u:200u));
    GA2T_CHECK(load<float>(self+floatOffsets[GA2_DISC])==1.25f);
    GA2T_CHECK(get32(self+intOffsets[GA2_DISC])==7u);
    constexpr uint32_t modeOffsets[5]={0x54u,0x90u,0x58u,0x78u,0x90u};
    const uint32_t expectedMode=mode==1?3u:
        ((GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_1)||GA2_DISC_IS(EIGOU_2))&&mode==2?4u:0xffffffffu);
    for(uint32_t off=clearLow[GA2_DISC];off<=clearHigh[GA2_DISC];off+=4u)
        GA2T_CHECK(get32(self+off)==0u);
    if(volumeKeys[GA2_DISC]) {
        GA2T_CHECK(get32(self+negOffsets[GA2_DISC]-8u)==0u);
        GA2T_CHECK(get32(self+negOffsets[GA2_DISC]-4u)==0u);
    }
    // C01012 copies the nonnegative target directly on the two A discs.
    const uint32_t chosen=(GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2)) && mode==1 ? 3u:0u;
    GA2T_CHECK(get32(self+extra[GA2_DISC][0])==chosen);
    GA2T_CHECK(get32(self+extra[GA2_DISC][1])==0u);
    GA2T_CHECK(get32(self+modeOffsets[GA2_DISC])==expectedMode);
    for(uint32_t lane=0;lane<laneCounts[GA2_DISC];++lane)
        for(uint32_t i=0;i<(GA2_DISC_IS(ZETTAI)?3u:2u);++i)
            GA2T_CHECK(get32(self+laneOffsets[GA2_DISC][lane]+4u*i)==0u);
    GA2T_CHECK(get(env.ctx,29u)==stack && get(env.ctx,31u)==kReturn);
    const bool reset=GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_1)||GA2_DISC_IS(EIGOU_2);
    GA2T_CHECK(get32(field)==(reset?0u:11u) && get32(field-4u)==(reset?0u:12u));
    GA2T_CHECK(get32(field+4u)==13u);
    GA2T_CHECK(env.preserved());
}
}
int runW700C01007() {
    const int before=::ga2test::counters().failures;
    constexpr int32_t modes[3]={0,1,2};
    for(int32_t mode:modes){
        run(false,false,mode);
        run(true,false,mode);
    }
    run(false,true,0);
    run(true,true,0);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW700C01007);
}
GA2_END_DISC_NS

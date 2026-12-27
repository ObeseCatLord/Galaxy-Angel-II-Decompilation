#include "ga2gen.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;using ::ga2::load;using ::ga2::store;using ::ga2::types::CIdxRead;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
constexpr uint32_t kReaderSlot658[5]={0u,0x005093f4u,0u,0x00517c84u,0x0050a874u};
constexpr uint32_t kFirstSection658[5]={0u,0x00301948u,0u,0x0030ffb8u,0x00302d78u};
constexpr uint32_t kFirstKey658[5]={0u,0x00301950u,0u,0x0030ffc0u,0x00302d80u};
constexpr uint32_t kGroupSection658[5]={0u,0x003018c8u,0u,0x0030ff38u,0x00302cf8u};
constexpr uint32_t kChildKeyA658[5]={0u,0x00301960u,0u,0x0030ffd0u,0x00302d90u};
constexpr uint32_t kChildKeyB658[5]={0u,0x00301978u,0u,0x0030ffe8u,0x00302da8u};
constexpr uint32_t kCallRa658[5][9]={{},{0x001e06e8u,0x001e0700u,0x001e0718u,0x001e074cu,0x001e0768u,0x001e077cu,0x001e07b0u,0x001e07c4u,0x001e07e0u},{},{0x001ea610u,0x001ea628u,0x001ea640u,0x001ea674u,0x001ea690u,0x001ea6a4u,0x001ea6d8u,0x001ea6ecu,0x001ea708u},{0x001e1280u,0x001e1298u,0x001e12b0u,0x001e12e4u,0x001e1300u,0x001e1314u,0x001e1348u,0x001e135cu,0x001e1378u}};
inline void setRa658(uint64_t v){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],v);}
}
// orig mugen-1 0x1e0658, eigou-1 0x1ea548, eigou-2 0x1e11f0; cluster C03189
// Loads the indexed model resource group and its three paired child groups, then advances that index's count.
void C03189(gptr<void> self,gptr<void> source,int32_t requested)
{
    ::ga2::GuestFrame frame(0x60u);w114::save(frame,0x10u,w114::kS0);w114::save(frame,0x18u,w114::kS1);w114::save(frame,0x20u,w114::kS2);w114::save(frame,0x28u,w114::kS3);w114::save(frame,0x30u,w114::kS4);w114::save(frame,0x38u,w114::kS5);w114::save(frame,0x40u,22u);w114::save(frame,0x48u,23u);w114::save(frame,0x50u,30u);w114::save(frame,0x58u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);int32_t index=requested;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t state=load<uint32_t>(source.addr+0x178u);index=state==1u?1:(state==0u?0:(state==2u?3:2));
#endif
    if(index==-1){setRa658(callerRa);return;}
    const uint32_t countSlot=self.addr+8u+static_cast<uint32_t>(index)*4u+0x13f0u;const uint32_t count=load<uint32_t>(countSlot);const uint32_t record=static_cast<uint32_t>(index)*0x27u+count;const uint32_t firstRecord=self.addr+8u+record*0x20u;store<uint32_t>(firstRecord+0x70u,source.addr);
    const auto reader=gptr<CIdxRead>(load<uint32_t>(kReaderSlot658[GA2_DISC]));
    setRa658(kCallRa658[GA2_DISC][0]);(void)CIdxRead_OpenSection(reader,gptr<const char>(kFirstSection658[GA2_DISC]));
    setRa658(kCallRa658[GA2_DISC][1]);const auto path=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kFirstKey658[GA2_DISC]),gptr<const char>(0u));
    setRa658(kCallRa658[GA2_DISC][2]);const uint32_t opened=C00546(gptr<void>(load<uint32_t>(self.addr+0x48u)),path,0u,0xcu).addr;store<uint32_t>(firstRecord+0x74u,opened);
    setRa658(kCallRa658[GA2_DISC][3]);(void)CIdxRead_OpenSection(reader,gptr<const char>(kGroupSection658[GA2_DISC]));
    // Each pair uses the same two keys. Only the destination changes.
    for(uint32_t i=0;i<3u;++i){
        setRa658(kCallRa658[GA2_DISC][4]);const auto childAPath=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kChildKeyA658[GA2_DISC]),gptr<const char>(0u));
        setRa658(kCallRa658[GA2_DISC][5]);const uint32_t childA=C00546(gptr<void>(load<uint32_t>(self.addr+0x48u)),childAPath,0u,0xcu).addr;store<uint32_t>(self.addr+0x80u+(record*8u+i)*4u,childA);
        setRa658(kCallRa658[GA2_DISC][6]);const auto childBPath=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kChildKeyB658[GA2_DISC]),gptr<const char>(0u));
        setRa658(kCallRa658[GA2_DISC][7]);const uint32_t childB=C00546(gptr<void>(load<uint32_t>(self.addr+0x48u)),childBPath,0u,0xcu).addr;store<uint32_t>(self.addr+0x8cu+(record*8u+i)*4u,childB);
    }
    store<uint32_t>(countSlot,count+1u);setRa658(callerRa);
}
#endif
GA2_END_DISC_NS

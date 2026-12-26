// Event text setup and completion polling.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t events[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t sizes[]{0xf8,0x100,0xf8,0x138,0x100};
uint64_t signWord(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
uint32_t textTarget386()
{
    uint32_t table=load<uint32_t>(handles[GA2_DISC]);
    if (!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(handles[GA2_DISC],table);
    }
    uint32_t event=load<uint32_t>(events[GA2_DISC]);
    if (!event) {
        event=C00059(sizes[GA2_DISC]).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(events[GA2_DISC],event);
    }
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord14(gptr<void>(event),5));
}
void saveRegs386(const ::ga2::GuestFrame &f)
{
    for (unsigned i=0;i<5;++i) w114::save(f,0x10+8*i,16+i);
    w114::save(f,0x38,31);
}
}
#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x1eca20, mugen-1 0x205aa0, mugen-2 0x1ee4d8, eigou-2 0x206708; cluster C07220
void C07220(gptr<void> self,uint64_t mode,gptr<const char> text)
{
    ::ga2::GuestFrame frame(0x40); saveRegs386(frame);
    const uint32_t panel=textTarget386();
    uint64_t pending=1;
    if (!mode) {
        C07208(load<float>(self.addr+0xcc),load<float>(self.addr+0xd0),gptr<void>(panel),
            signWord(load<uint32_t>(self.addr+0xc8)),load<int32_t>(self.addr+0xd4),text,
            0x80808080u,1,load<int32_t>(self.addr+0xd8),load<int32_t>(self.addr+0xdc),
            load<int32_t>(self.addr+0xe0),load<uint32_t>(self.addr+0xe4));
    } else if (Game_IsSlotReady(gptr<void>(panel),load<int32_t>(self.addr+0xc8))) {
        store<uint32_t>(self.addr+0xc8,0xffffffffu); pending=0;
    }
    const uint64_t result=Game_DispatchAndClearEventKey_C03722(self,pending);
    // The event command dispatcher tail-calls this handler and consumes v0.
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2],result);
    if (result==2)
        store<uint32_t>(self.addr+0xc8,0xffffffffu);
}
#else
// orig eigou-1 0x211c78; cluster C03778
void C03778(gptr<void> self,uint64_t mode,gptr<const char> text)
{
    ::ga2::GuestFrame frame(0x50); saveRegs386(frame);
    const float saved=::ga2::g_env.ctx->f[20];
    store<float>(frame.addr()+0x40,saved);
    struct Restore { uint32_t sp; ~Restore(){ ::ga2::g_env.ctx->f[20]=load<float>(sp+0x40); } } restore{frame.addr()};
    float duration=0.0f;
    if (!mode) {
        duration=load<float>(self.addr+0x120);
        ::ga2::g_env.ctx->f[20]=duration;
        store<uint32_t>(self.addr+0x120,0);
    }
    const uint32_t panel=textTarget386();
    uint64_t pending=1;
    if (!mode) {
        C03556(load<float>(self.addr+0xf0),load<float>(self.addr+0xf4),duration,gptr<void>(panel),
            signWord(load<uint32_t>(self.addr+0xec)),load<int32_t>(self.addr+0xf8),text,
            0x80808080u,1,load<int32_t>(self.addr+0xfc),load<int32_t>(self.addr+0x100),
            load<int32_t>(self.addr+0x104),load<uint32_t>(self.addr+0x108));
    } else if (Game_IsSlotReady(gptr<void>(panel),load<int32_t>(self.addr+0xec))) {
        store<uint32_t>(self.addr+0xec,0xffffffffu); pending=0;
    }
    if (Game_DispatchAndClearEventKey_C03722(self,pending)==2)
        store<uint32_t>(self.addr+0xec,0xffffffffu);
}
#endif
GA2_END_DISC_NS

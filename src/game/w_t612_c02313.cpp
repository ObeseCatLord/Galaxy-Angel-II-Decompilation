#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t1.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
namespace {
constexpr uint32_t kTable612[5]={0x002cd2b0u,0x002e97e8u,0x002cedd0u,0x002f7898u,0x002ea898u};
constexpr uint32_t kOpenGame612[5]={0u,0x002e8fbcu,0u,0x002f7070u,0x002ea06cu};
constexpr uint32_t kListOffset612[5]={0u,0x460u,0u,0x500u,0x460u};
}
// orig zettai 0x18b8d8, mugen-1 0x198e58, mugen-2 0x18d378, eigou-1 0x19e5b8, eigou-2 0x1999e0; cluster C02313
// Open the overlay, update matching live CG part pairs for the 46 table entries, then append it to the object's list.
void C02313(gptr<void> self,gptr<const char> path)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);w114::save(frame,0x10u,w114::kS2);w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kS4);w114::save(frame,0x28u,w114::kS5);w114::save(frame,0x30u,22u);w114::save(frame,0x38u,23u);w114::save(frame,0x40u,w114::kRa);
#else
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);w114::save(frame,0x10u,w114::kS2);w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kS4);w114::save(frame,0x28u,w114::kS5);w114::save(frame,0x30u,22u);w114::save(frame,0x38u,w114::kRa);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t holder=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t manager=Game_GetWord458(gptr<void>(holder));
#else
    const uint32_t game=load<uint32_t>(kOpenGame612[GA2_DISC]);
    const uint32_t manager=load<uint32_t>(game+kListOffset612[GA2_DISC]);
#endif
    const gptr<void> opened=C00546(gptr<void>(manager),path,0u,0x17acu);
    uint32_t cell=kTable612[GA2_DISC];
    for(int32_t index=0;index<46;++index,cell+=4u)
    {
        if(load<uint32_t>(cell)!=0u)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const uint32_t currentHolder=load<uint32_t>(kData_GamePtr_2cca6c);
            const uint32_t currentManager=Game_GetWord458(gptr<void>(currentHolder));
#else
            const uint32_t currentGame=load<uint32_t>(kOpenGame612[GA2_DISC]);
            const uint32_t currentManager=load<uint32_t>(currentGame+kListOffset612[GA2_DISC]);
#endif
            const gptr<void> part=Cg_FindPart(gptr<void>(currentManager),opened,index);
            if(part)
            {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                const uint32_t pairHolder=load<uint32_t>(kData_GamePtr_2cca6c);
                const uint32_t pairManager=Game_GetWord458(gptr<void>(pairHolder));
#else
                const uint32_t pairGame=load<uint32_t>(kOpenGame612[GA2_DISC]);
                const uint32_t pairManager=load<uint32_t>(pairGame+kListOffset612[GA2_DISC]);
#endif
                Cg_SetPair(gptr<void>(pairManager),part,load<uint32_t>(cell),self.addr);
            }
        }
    }
    Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr+0x60u),opened.addr);
}
GA2_END_DISC_NS

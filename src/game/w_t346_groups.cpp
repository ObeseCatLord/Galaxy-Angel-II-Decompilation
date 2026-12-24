// Apply the current post effect group parameters to the scene group table.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x16d688, eigou-1 0x1704a0, eigou-2 0x16e1a8; cluster C01660
// Update each group through the last requested index, then start the CG if needed.
void C01660(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60);
    for (unsigned i = 0; i < 7; ++i) w114::save(frame, i * 8, 16 + i);
    w114::save(frame, 0x38, 31);
    uint32_t saved[3];
    for (unsigned i = 0; i < 3; ++i) {
        std::memcpy(&saved[i], &::ga2::g_env.ctx->f[20+i], 4);
        store<uint32_t>(frame.addr()+0x40+8*i, saved[i]);
    }
    auto restore = [&] {
        for (unsigned i = 0; i < 3; ++i)
            std::memcpy(&::ga2::g_env.ctx->f[20+i], &saved[i], 4);
    };
    constexpr uint32_t enabled = GA2_DISC_IS(EIGOU_1) ? 0x5e0u : 0x540u;
    constexpr uint32_t last = GA2_DISC_IS(EIGOU_1) ? 0x308u : 0x2b8u;
    constexpr uint32_t type = GA2_DISC_IS(EIGOU_1) ? 0x178u : 0x16cu;
    constexpr uint32_t root[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    constexpr uint32_t defaultWord[]{0,0x2fd158,0,0x30b738,0x2fe588};
    const uint32_t group = load<uint32_t>(self.addr+enabled);
    if (!group) { restore(); return; }
    const float full = load<float>(defaultWord[GA2_DISC]);
    ::ga2::g_env.ctx->f[22] = full;
    int32_t index = 0;
    if (load<int32_t>(self.addr+last) >= 0) {
        do {
            const uint32_t entry = load<uint32_t>(load<uint32_t>(root[GA2_DISC])+0x178+4u*static_cast<uint32_t>(index));
            if (!entry || !load<uint32_t>(entry+(GA2_DISC_IS(EIGOU_1)?0x3ecu:0x3bcu)) || load<int32_t>(entry+(GA2_DISC_IS(EIGOU_1)?0x208u:0x204u))<=0) {
                const float a = entry && !load<uint32_t>(entry+(GA2_DISC_IS(EIGOU_1)?0x214u:0x208u)) ? full : 0.f;
                const float b = entry && !load<uint32_t>(entry+(GA2_DISC_IS(EIGOU_1)?0x220u:0x214u)) ? full : 0.f;
                const float c = entry && !load<uint32_t>(entry+(GA2_DISC_IS(EIGOU_1)?0x22cu:0x220u)) ? full : 0.f;
                ::ga2::g_env.ctx->f[20]=b; ::ga2::g_env.ctx->f[21]=c;
                Game_SetGroupFloatCC_C01492(gptr<void>(group), index, a);
                Game_SetGroupFloatF4_C01493(gptr<void>(group), index, b);
                Game_SetGroupFloat11C_C01494(gptr<void>(group), index, c);
                Game_SetGroupBitByKey_C01489(gptr<void>(group), index, 0);
            } else if (load<uint32_t>(entry+type) <= 1u) {
                const uint32_t numerators[]{GA2_DISC_IS(EIGOU_1)?0x208u:0x204u,GA2_DISC_IS(EIGOU_1)?0x21cu:0x210u,GA2_DISC_IS(EIGOU_1)?0x228u:0x21cu};
                const uint32_t present[]{GA2_DISC_IS(EIGOU_1)?0x214u:0x208u,GA2_DISC_IS(EIGOU_1)?0x220u:0x214u,GA2_DISC_IS(EIGOU_1)?0x22cu:0x220u};
                const uint32_t denominators[]{0x200,GA2_DISC_IS(EIGOU_1)?0x218u:0x20cu,GA2_DISC_IS(EIGOU_1)?0x224u:0x218u};
                float values[3];
                for (unsigned i=0;i<3;++i) {
                    float value = !load<uint32_t>(entry+present[i]) ? full :
                        ::ga2::cvtWS(load<int32_t>(entry+numerators[i]));
                    const float denominator = ::ga2::cvtWS(load<int32_t>(entry+denominators[i]));
                    if (value!=0.f && denominator!=0.f && value!=full)
                        value=::ga2::fdivS(value,denominator);
                    values[i]=value;
                }
                ::ga2::g_env.ctx->f[20]=values[1]; ::ga2::g_env.ctx->f[21]=values[2];
                Game_SetGroupFloatCC_C01492(gptr<void>(group), index, values[0]);
                Game_SetGroupFloatF4_C01493(gptr<void>(group), index, values[1]);
                Game_SetGroupFloat11C_C01494(gptr<void>(group), index, values[2]);
                const uint32_t mode=Game_ClassifySceneWord_C01674(self,load<int32_t>(entry+0x170));
                Game_SetGroupValue_C01490(gptr<void>(group),index,static_cast<int32_t>(mode));
                Game_SetGroupBitByKey_C01489(gptr<void>(group),index,1);
            }
            ++index;
        } while (load<int32_t>(self.addr+last)>=index);
    }
    if (!Game_GetBit1OfWordA8(gptr<void>(group)) && Game_GetFlagBit0(gptr<void>(group)))
        (void)Game_StartCgAndClearFlag_C01486(group);
    restore();
}
#endif
GA2_END_DISC_NS

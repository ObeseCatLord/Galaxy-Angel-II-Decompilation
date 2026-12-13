#include "ga2gen.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0013c4c8; cluster C06725
// Initialize the title scene and clear its three consecutive words.
void Game_InitSceneTitle(gptr<void> self)
{
    field<uint32_t>(self, 0xcu) = 0u;
    field<uint32_t>(self, 4u) = kData_SceneTitleVtable_t30;
    field<uint32_t>(self, 8u) = 1u;
    uint32_t cursor = self.addr + 0x10u, index = 0;
#if GA2_DISC_IS(ZETTAI)
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != kAddr_Game_InitSceneTitle)
        ctx = nullptr;
#endif
    for (;;)
    {
        ++index;
        field<uint32_t>(gptr<void>(cursor), 0) = 0u;
        cursor += 4;
#if GA2_DISC_IS(ZETTAI)
        if (ctx)
        {
            ::ga2::abi::setScalarReg(ctx->r[2], index < 3u);
            ::ga2::abi::setScalarReg(ctx->r[3], static_cast<int32_t>(index));
            ::ga2::abi::setScalarReg(ctx->r[5], static_cast<int32_t>(cursor));
            ctx->branch_pc = kAddr_Game_InitSceneTitle + 0x34u;
            ctx->in_delay_slot = false;
            if (index < 3u)
            {
                ctx->pc = kAddr_Game_InitSceneTitle + 0x20u;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
                index = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[3]));
                cursor = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[5]));
                continue;
            }
        }
#endif
        if (index >= 3u)
            break;
    }
}

GA2_END_DISC_NS

// t130, game: AdvMode::CAdvEffectMgr vtable slot 2 (C03486), the per-frame update of the sixteen effect objects.
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "ga2/data_addr_wave_t130.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x001d9480, mugen-1 0x001f1b20, mugen-2 0x001daf28, eigou-1 0x001fbe58, eigou-2 0x001f2700; cluster C03486
// AdvMode::CAdvEffectMgr vtable slot 2 (RTTI, db/vtables.tsv). For each of the sixteen effect pointers at +0x4c (null ones
// skipped, the word re-read after the first call): the update slot (vtable word +0x18 of the effect, slot at +0x20: adjusted this
// halfword, function word at +4) is called with dt in f12; when its whole v0 is zero the destroy slot (+0x8) is called with the
// flag 3 in a1 and the pointer word is cleared. After the loop Common_EndChildren_C00462(word +0xc of the object named by
// kData_Ptr_2b6640_t130, 1, dt) runs. The original keeps dt in f20 (the caller's f20 is saved at +0x18 of its 0x20 byte frame,
// with s0 at 0, s1 at 8, ra at 0x10); v0 is not meaningful.
void AdvMode_CAdvEffectMgr_vfn_2(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 31u);
    t115::spillFloat(frame, 0x18u, 20u);
    auto *ctx = t115::context();
    const float savedF20 = ctx->f[20];
    ctx->f[20] = dt;
    const uint32_t list = self.addr + 0x4cu;
    for (uint32_t index = 0u; index < 0x10u; ++index)
    {
        const uint32_t word = list + index * 4u;
        const uint32_t effect = ::ga2::at<uint32_t>(word);
        if (effect != 0u)
        {
            const t115::Slot update = t115::slotIn(effect, ::ga2::at<uint32_t>(effect + 0x18u) + 0x20u);
            if (::ga2::call<uint64_t(gptr<void>, float)>(update.function, gptr<void>(update.self), dt) != 0u)
                continue;
            const uint32_t again = ::ga2::at<uint32_t>(word);
            if (again != 0u)
            {
                const t115::Slot destroy = t115::slotIn(again, ::ga2::at<uint32_t>(again + 0x18u) + 0x8u);
                ::ga2::call<uint64_t(gptr<void>, uint64_t)>(destroy.function, gptr<void>(destroy.self), 3u);
            }
            ::ga2::at<uint32_t>(word) = 0u;
        }
    }
    const uint32_t manager = ::ga2::at<uint32_t>(kData_Ptr_2b6640_t130);
    Common_EndChildren_C00462(gptr<void>(::ga2::at<uint32_t>(manager + 0xcu)), 1, dt);
    ctx->f[20] = savedF20;
}
GA2_END_DISC_NS

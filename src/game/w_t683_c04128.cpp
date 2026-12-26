#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x201f98, mugen-1 0x21b688, mugen-2 0x203a40, eigou-1 0x228340, eigou-2 0x21c6f8; cluster C04128
// Update one of eight material slots and start its display transition.
void C04128(gptr<void> self, uint64_t index, uint32_t materialKey, uint32_t force, uint32_t x, uint32_t y)
{
    ::ga2::GuestFrame frame(0x70);
    for(unsigned i=0;i<8;++i)w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x50,30);
    w114::save(frame,0x58,31);
    store<float>(frame.addr()+0x60,::ga2::g_env.ctx->f[20]);
    store<uint32_t>(frame.addr(),force);
    if (index >= 8u)
        return;

    const uint32_t slotOffset = static_cast<uint32_t>(index) * 0x10u + 0x40u;
    const uint32_t keyAddress = self.addr + 0x10u + slotOffset;
    const uint32_t objectAddress = self.addr + 0x18u + slotOffset;
    uint32_t object = load<uint32_t>(objectAddress);
    if (load<uint32_t>(keyAddress) == materialKey)
    {
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr + 0x48u)), gptr<void>(object), 0);
    }
    else
    {
        object = Game_FindOrOpenAdvMatResource_C04127(self, materialKey).addr;
        Game_ReleaseThumbnailEntry_C04140(self, index);
        if (object == 0u)
            return;
        store<uint32_t>(keyAddress, materialKey);
        store<uint32_t>(objectAddress, object);
    }

    const uint32_t record = self.addr + slotOffset;
    store<uint16_t>(record + 0x16u, static_cast<uint16_t>(y));
    store<uint16_t>(record + 0x14u, static_cast<uint16_t>(x));
    const uint32_t manager = load<uint32_t>(self.addr + 0x48u);
    const float duration = Cg_GetDuration(gptr<void>(manager), gptr<void>(object));
    ::ga2::g_env.ctx->f[20]=duration;
    const float endTime = Cg_GetEndTime(gptr<void>(manager), gptr<void>(object));
    store<uint32_t>(self.addr + 0x0cu + slotOffset, duration <= endTime ? 1u : 0u);
    if (force != 0u)
    {
        const uint32_t flagsAddress = self.addr + 0x0cu + slotOffset;
        store<uint32_t>(flagsAddress, load<uint32_t>(flagsAddress) | 4u);
    }
    (void)Cg_SetFloatPair(static_cast<float>(static_cast<int16_t>(x)), static_cast<float>(static_cast<int16_t>(y)),
                          gptr<void>(manager), gptr<void>(object));
    (void)Cg_Start(0.0f, gptr<void>(manager), gptr<void>(object), 1);
    ::ga2::g_env.ctx->f[20]=load<float>(frame.addr()+0x60);
}
GA2_END_DISC_NS

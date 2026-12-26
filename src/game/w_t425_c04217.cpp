#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t90.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x207a60, mugen-1 0x221250, mugen-2 0x209510, eigou-1 0x22df50, eigou-2 0x2222c0; cluster C04217
// Retain the current slot as the previous image before looking up the next texture.
void Game_ReplaceCachedTexture_C04217(gptr<void> self, gptr<const char> path, uint64_t suffix,
                                      uint32_t tag, float x, float y, float z, float scale, float u, float v)
{
    constexpr bool compact = GA2_FAMILY_IS(A);
    constexpr unsigned saved = compact ? 4u : 6u;
    ::ga2::GuestFrame frame(compact ? 0x60u : 0x70u);
    for (unsigned i = 0; i < 6; ++i)
        w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x30u, 31u);
    auto &ctx = *::ga2::g_env.ctx;
    const float args[]{scale, x, compact ? y : u, compact ? z : v, y, z};
    for (unsigned i = 0; i < saved; ++i)
    {
        store<float>(frame.addr() + 0x38u + i * 8u, ctx.f[20u + i]);
        ctx.f[20u + i] = args[i];
    }
    const uint32_t slot = self.addr + 0x74u;
    const uint32_t prior = self.addr + (compact ? 0x88u : 0x90u);
    Game_ReleasePoolNodeInSlot_C04219(self, gptr<void>(prior));
    for (unsigned off = 0; off < prior - slot; off += 4u)
        store<uint32_t>(prior + off, load<uint32_t>(slot + off));
    ctx.f[20] = scale + scale;
    const auto texture = Game_LoadCachedTexture_C03239(gptr<void>(load<uint32_t>(kData_Word_2cd9a8_t90)),
                                                        1, path, suffix, 0u);
    const uint32_t timer = self.addr + (compact ? 0x9cu : 0xacu);
    store<float>(slot + 4u, x);
    store<uint32_t>(timer + 8u, tag);
    store<float>(slot + 8u, y);
    store<float>(slot + 12u, z);
    if (!compact)
    {
        store<float>(slot + 0x14u, u);
        store<float>(slot + 0x18u, v);
    }
    store<float>(timer + 4u, ctx.f[20]);
    store<uint32_t>(slot, texture.addr);
    store<uint32_t>(slot + 0x10u, 0x80808080u);
    store<uint32_t>(timer, 0u);
    for (unsigned i = 0; i < saved; ++i)
        ctx.f[20u + i] = load<float>(frame.addr() + 0x38u + i * 8u);
}
GA2_END_DISC_NS

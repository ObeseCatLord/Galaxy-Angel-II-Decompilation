// t333: slot probe and thumbnail record insertion.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x16f4b8, eigou-1 0x173180, eigou-2 0x16ffd8; cluster C01693
// Search the second argument for an intersection only when the probe has no hit.
void Game_ProbeThenIntersect_C01693(gptr<void> self, gptr<void> probe)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0u, 16u);
    w114::save(f, 8u, 17u);
    w114::save(f, 0x10u, 31u);
    // The registered C++ entry is void. Its guest callers consume the slot
    // address left in v0 by the successful probe or the fallback search.
    uint32_t hit = Game_FindSlotHitByProbe_C01652(self, probe);
    if (!hit)
        hit = Game_FindIntersectedSlot_C01653(self, probe).addr;
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], hit);
}

#endif

// orig zettai 0x202b48, mugen-1 0x21c238, mugen-2 0x2045f0, eigou-1 0x228ef0, eigou-2 0x21d2a8; cluster C04138
// Format a thumbnail name, link a pool record and request the cache entry.
void Game_RequestThumbnail_C04138(gptr<void> self, uint64_t unused, uint64_t nameArg, uint64_t user)
{
    (void)unused;
    ::ga2::GuestFrame f(0x40u);
    w114::save(f, 0x18u, 17u);
    w114::save(f, 0x20u, 18u);
    w114::save(f, 0x10u, 16u);
    w114::save(f, 0x28u, 19u);
    w114::save(f, 0x30u, 31u);
    const gptr<void> pool(self.addr + 0xd4u);
    if (Axl_GetWord_0C(pool) == 0u)
        return;
    constexpr uint32_t formats[]={0x2e6428u,0x303bb8u,0x2e80c8u,0x312418u,0x305048u};
    constexpr uint32_t heaps[]={0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
    constexpr uint32_t callbacks[]={0x202140u,0x21b830u,0x203be8u,0x2284e8u,0x21c8a0u};
    (void)Libc_sprintf_C05663(gptr<char>(f.addr()),gptr<const char>(formats[GA2_DISC]),nameArg,0u,
                              0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    const uint32_t p=AxlFixedMemPool_Alloc(pool).addr;
    store<uint32_t>(p+0x20u,0xffffffffu);
    store<uint32_t>(p+0x18u,0u);
    store<uint32_t>(p+0x1cu,0u);
    store<uint32_t>(p+0x24u,0u);
    store<uint32_t>(p+0x28u,0u);
    store<uint32_t>(p+0x2cu,0u);
    store<uint32_t>(p+0x30u,0u);
    (void)Libc_strcpy(gptr<char>(p+8u),gptr<const char>(f.addr()));
    const uint32_t prev=load<uint32_t>(self.addr+0xd0u);
    store<uint32_t>(p+4u,prev);
    store<uint32_t>(p,self.addr+0xccu);
    store<uint32_t>(prev,p);
    store<uint32_t>(self.addr+0xd0u,p);
    (void)Game_RequestCacheEntry_C03248(gptr<uint32_t>(load<uint32_t>(heaps[GA2_DISC])),0,gptr<const char>(f.addr()),
                                      user,callbacks[GA2_DISC],self.addr,p);
}
GA2_END_DISC_NS

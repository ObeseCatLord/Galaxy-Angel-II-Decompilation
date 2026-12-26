#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t managerSlot443[] = {0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u};
constexpr uint32_t sceneSlot443[] = {0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u};
constexpr uint32_t c01321Return443[] = {0x0014f4d0u, 0x00152fe8u, 0x0014fd38u, 0x001549ccu, 0x00153c00u};
constexpr uint32_t c00986Return443[] = {0x0014f548u, 0x00153060u, 0x0014fdb0u, 0x00154a28u, 0x00153c78u};
constexpr uint32_t sceneEntryCount443 = GA2_FAMILY_IS(A) ? 5u : 6u;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t selectorOffset443 = 0xb0u;
constexpr uint32_t sideOffset443 = 0xb4u;
constexpr int32_t zeroIndex443 = 0x14;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t branchOffset443 = 0x134u;
constexpr uint32_t sideOffset443 = 0x138u;
constexpr uint32_t valueOffset443 = 0x13cu;
constexpr int32_t zeroIndex443 = 0x18;
#else
constexpr uint32_t selectorOffset443 = 0x100u;
constexpr uint32_t sideOffset443 = 0x104u;
constexpr int32_t zeroIndex443 = 0x18;
#endif

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sceneValueOffset443 = 0x8b48u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sceneValueOffset443 = 0x9d94u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sceneValueOffset443 = 0x8b50u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sceneValueOffset443 = 0xaea8u;
#else
constexpr uint32_t sceneValueOffset443 = 0x9d98u;
#endif

class LinkScope443
{
public:
    explicit LinkScope443(uint32_t afterCall)
        : ctx_(::ga2::g_env.ctx), saved_(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx_->r[31])))
    {
        ::ga2::abi::setScalarReg(ctx_->r[31], afterCall);
    }
    ~LinkScope443() { ::ga2::abi::setScalarReg(ctx_->r[31], saved_); }
private:
    decltype(::ga2::g_env.ctx) ctx_;
    uint64_t saved_;
};

void dispatch443(int32_t key, uint64_t side)
{
    const uint32_t root = load<uint32_t>(managerSlot443[GA2_DISC]);
    const uint32_t object = load<uint32_t>(root);
    const uint32_t entry = load<uint32_t>(object + 0x34u) + 0x10u;
    const int32_t adjust = load<int16_t>(entry);
    const uint32_t target = load<uint32_t>(entry + 4u);
    (void)::ga2::call<void(gptr<void>, int32_t, uint64_t)>(target,
        gptr<void>(object + static_cast<uint32_t>(adjust)), key, side);
}
}

// orig zettai 0x14f4a8, mugen-1 0x152fc0, mugen-2 0x14fd10, eigou-1 0x1549a0, eigou-2 0x153bd8; cluster C01324
// Update the result scene, initialize its indexed result data when needed, and dispatch the selected scene callback.
void CScene_Result_vfn_2(gptr<void> self, float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x30u, 31u);
#else
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 5u; ++i)
        w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x28u, 31u);
#endif

    const uint32_t state = load<uint32_t>(self.addr + 8u);
    {
        LinkScope443 link(c01321Return443[GA2_DISC]);
        C01321(gptr<void>(state), dt);
    }
    if (load<uint32_t>(state) != 0u)
        return;

#if GA2_DISC_IS(EIGOU_1)
    const int32_t branchValue = load<int32_t>(state + branchOffset443);
    const uint32_t selector = load<uint32_t>(state + valueOffset443);
    const uint32_t side = load<uint32_t>(state + sideOffset443);
#else
    const int32_t branchValue = load<int32_t>(state + selectorOffset443);
    const uint32_t selector = static_cast<uint32_t>(branchValue);
    const uint32_t side = load<uint32_t>(state + sideOffset443);
#endif
    if (branchValue < 0)
    {
        dispatch443(10, 2u);
        return;
    }

    uint32_t scene = load<uint32_t>(sceneSlot443[GA2_DISC]);
    if (scene == 0u)
    {
        {
            LinkScope443 link(c00986Return443[GA2_DISC]);
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
        }
        store<uint32_t>(sceneSlot443[GA2_DISC], scene);
    }
    const uint32_t sceneChild = load<uint32_t>(scene + 0x1cu);
    const uint32_t words = Game_AddressOf5C54(gptr<void>(sceneChild)).addr;
    for (uint32_t i = 0; i < sceneEntryCount443; ++i)
        Game_SetWordAt(gptr<void>(words), static_cast<int32_t>(i), side);
    Game_SetWordAt(gptr<void>(words), zeroIndex443, 0u);
#if GA2_DISC_IS(EIGOU_1)
    Game_SetWordAt(gptr<void>(words), 0x31, selector);
#endif

    const uint32_t secondChild = load<uint32_t>(scene + 0x1cu);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(secondChild + sceneValueOffset443, branchValue);
    if (selector < 2u)
    {
        dispatch443(4, 0u);
        return;
    }
    Game_SetWordAt(gptr<void>(words), 0x19, 0u);
    dispatch443(0x0b, 0u);
#else
    store<uint32_t>(secondChild + sceneValueOffset443, selector);
    dispatch443(4, 0u);
#endif
}
GA2_END_DISC_NS

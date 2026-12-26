#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
constexpr uint32_t kGameSlot621[5] = {
    0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset621[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kCallbackTable621[5] = {
    0x002ccfb0u, 0x002e9530u, 0x002cead0u, 0x002f75e0u, 0x002ea5e0u};
constexpr uint32_t kAfterGetFirst621[5] = {
    0x0016ca6cu, 0u, 0x0016e50cu, 0u, 0u};
constexpr uint32_t kAfterOpen621[5] = {
    0x0016ca80u, 0x001772b0u, 0x0016e520u, 0x0017af78u, 0x00177dd0u};
constexpr uint32_t kAfterGetFind621[5] = {
    0x0016caa4u, 0u, 0x0016e544u, 0u, 0u};
constexpr uint32_t kAfterFind621[5] = {
    0x0016cab4u, 0x001772dcu, 0x0016e554u, 0x0017afa4u, 0x00177dfcu};
constexpr uint32_t kAfterGetPair621[5] = {
    0x0016cac0u, 0u, 0x0016e560u, 0u, 0u};
constexpr uint32_t kAfterPair621[5] = {
    0x0016cad4u, 0x001772f4u, 0x0016e574u, 0x0017afbcu, 0x00177e14u};

inline void setRa621(uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], value);
}

inline uint32_t manager621(uint32_t game)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return Game_GetWord458(gptr<void>(game));
#else
    return load<uint32_t>(game + kManagerOffset621[GA2_DISC]);
#endif
}
}

// orig zettai 0x16ca30, mugen-1 0x177270, mugen-2 0x16e4d0, eigou-1 0x17af38, eigou-2 0x177d90; cluster C01883
// Open the resource in +0x160 and attach each configured callback to its matching part.
void C01883(gptr<void> self, gptr<const char> path)
{
    constexpr unsigned d = GA2_DISC;
    const uint64_t callerRa = w114::reg(w114::kRa);
    {
        ::ga2::GuestFrame frame(0x30u);
#if GA2_FAMILY_IS(A)
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kRa);
#else
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
#endif

        const uint32_t firstGame = load<uint32_t>(kGameSlot621[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        setRa621(kAfterGetFirst621[d]);
        const uint32_t firstManager = manager621(firstGame);
#else
        const uint32_t firstManager = manager621(firstGame);
#endif
        setRa621(kAfterOpen621[d]);
        const uint32_t opened = C00546(gptr<void>(firstManager), path, 0u, 0x17e3u).addr;
        ::ga2::store<uint32_t>(self.addr + 0x160u, opened);

        for (int32_t index = 0; index < 5; ++index)
        {
            const uint32_t tableSlot = kCallbackTable621[d] + static_cast<uint32_t>(index) * 4u;
            if (load<uint32_t>(tableSlot) == 0u)
                continue;

            const uint32_t findGame = load<uint32_t>(kGameSlot621[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            setRa621(kAfterGetFind621[d]);
            const uint32_t findManager = manager621(findGame);
#else
            const uint32_t findManager = manager621(findGame);
#endif
            setRa621(kAfterFind621[d]);
            const uint32_t currentObject = load<uint32_t>(self.addr + 0x160u);
            const auto part = Cg_FindPart(gptr<void>(findManager), gptr<void>(currentObject), index);

            const uint32_t pairGame = load<uint32_t>(kGameSlot621[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            setRa621(kAfterGetPair621[d]);
            const uint32_t pairManager = manager621(pairGame);
#else
            const uint32_t pairManager = manager621(pairGame);
#endif
            const uint32_t callback = load<uint32_t>(tableSlot);
            setRa621(kAfterPair621[d]);
            Cg_SetPair(gptr<void>(pairManager), part, callback, self.addr);
        }
    }
    setRa621(callerRa);
}
GA2_END_DISC_NS

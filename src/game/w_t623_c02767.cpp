#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
constexpr uint32_t kGameSlot623[5] = {
    0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset623[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kCallbackTable623[5] = {
    0x002cd600u, 0x002e9af8u, 0x002cf120u, 0x002f7ba8u, 0x002eaba8u};
constexpr uint32_t kAfterGetFirst623[5] = {
    0x001bb6f8u,0x001bd20cu,0x001bd198u,0x001c2d34u,0x001bdda4u};
constexpr uint32_t kAfterOpen623[5] = {
    0x001bb70cu, 0x001bd20cu, 0x001bd1acu, 0x001c2d34u, 0x001bdda4u};
constexpr uint32_t kAfterGetFind623[5] = {
    0x001bb72cu, 0x001bd224u, 0x001bd1c4u, 0x001c2d4cu, 0x001bddbcu};
constexpr uint32_t kAfterFind623[5] = {
    0x001bb73cu, 0x001bd234u, 0x001bd1dcu, 0x001c2d5cu, 0x001bddccu};
constexpr uint32_t kAfterGetPair623[5] = {
    0x001bb748u, 0u, 0x001bd1e8u, 0u, 0u};
constexpr uint32_t kAfterPair623[5] = {
    0x001bb75cu, 0x001bd24cu, 0x001bd1fcu, 0x001c2d74u, 0x001bdde4u};
constexpr uint32_t kAfterAppend623[5] = {
    0x001bb76cu, 0x001bd25cu, 0x001bd20cu, 0x001c2d84u, 0x001bddf4u};

inline void setRa623(uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], value);
}

inline uint32_t manager623(uint32_t game)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return Game_GetWord458(gptr<void>(game));
#else
    return load<uint32_t>(game + kManagerOffset623[GA2_DISC]);
#endif
}
}

// orig zettai 0x1bb6b0, mugen-1 0x1bd1c0, mugen-2 0x1bd150, eigou-1 0x1c2ce8, eigou-2 0x1bdd58; cluster C02767
// Open the resource and attach each configured callback to its matching part, then append it to the embedded list.
void C02767(gptr<void> self, gptr<const char> path)
{
    constexpr unsigned d = GA2_DISC;
    const uint64_t callerRa = w114::reg(w114::kRa);
    {
        ::ga2::GuestFrame frame(0x40u);
#if GA2_FAMILY_IS(A)
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kS5);
        w114::save(frame, 0x30u, 22u);
        w114::save(frame, 0x38u, w114::kRa);
#else
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kS5);
        w114::save(frame, 0x30u, w114::kRa);
#endif

        const uint32_t firstGame = load<uint32_t>(kGameSlot623[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        setRa623(kAfterGetFirst623[d]);
        const uint32_t firstManager = manager623(firstGame);
#else
        const uint32_t firstManager = manager623(firstGame);
#endif
        setRa623(kAfterOpen623[d]);
        const uint32_t opened = C00546(gptr<void>(firstManager), path, 0u, 0x17acu).addr;
        for (int32_t index = 0; index < ((GA2_DISC == 1u || GA2_DISC == 3u || GA2_DISC == 4u) ? 19 : 18); ++index)
        {
            const uint32_t tableSlot = kCallbackTable623[d] + static_cast<uint32_t>(index) * 4u;
            if (load<uint32_t>(tableSlot) == 0u)
                continue;

            const uint32_t findGame = load<uint32_t>(kGameSlot623[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            setRa623(kAfterGetFind623[d]);
            const uint32_t findManager = manager623(findGame);
#else
            const uint32_t findManager = manager623(findGame);
#endif
            setRa623(kAfterFind623[d]);
            const auto part = Cg_FindPart(gptr<void>(findManager), gptr<void>(opened), index);

            const uint32_t pairGame = load<uint32_t>(kGameSlot623[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            setRa623(kAfterGetPair623[d]);
            const uint32_t pairManager = manager623(pairGame);
#else
            const uint32_t pairManager = manager623(pairGame);
#endif
            const uint32_t callback = load<uint32_t>(tableSlot);
            setRa623(kAfterPair623[d]);
            Cg_SetPair(gptr<void>(pairManager), part, callback, self.addr);
        }
        setRa623(kAfterAppend623[d]);
        Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr + 0x60u), opened);
    }
    setRa623(callerRa);
}
GA2_END_DISC_NS

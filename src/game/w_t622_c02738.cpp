#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
constexpr uint32_t kGameSlot622[5] = {
    0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset622[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kFirstCallback622[5] = {
    0x002cd5e4u, 0x002e9ae4u, 0x002cf104u, 0x002f7b94u, 0x002eab94u};
constexpr uint32_t kAfterGetFirst622[5] = {
    0x001ac160u, 0u, 0x001adc00u, 0u, 0u};
constexpr uint32_t kAfterOpen622[5] = {
    0x001ac174u, 0x001bb8bcu, 0x001adc14u, 0x001c1324u, 0x001bc454u};
constexpr uint32_t kAfterGetFind622[5] = {
    0x001ac19cu, 0u, 0x001adc3cu, 0u, 0u};
constexpr uint32_t kAfterFind622[5] = {
    0x001ac1acu, 0x001bb8ecu, 0x001adc4cu, 0x001c1354u, 0x001bc484u};
constexpr uint32_t kAfterGetPair622[5] = {
    0x001ac1b8u, 0u, 0x001adc58u, 0u, 0u};
constexpr uint32_t kAfterPair622[5] = {
    0x001ac1ccu, 0x001bb904u, 0x001adc6cu, 0x001c136cu, 0x001bc49cu};
constexpr uint32_t kAfterAppend622[5] = {
    0x001ac1e8u, 0x001bb920u, 0x001adc88u, 0x001c1388u, 0x001bc4b8u};

inline void setRa622(uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], value);
}

inline uint32_t manager622(uint32_t game)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return Game_GetWord458(gptr<void>(game));
#else
    return load<uint32_t>(game + kManagerOffset622[GA2_DISC]);
#endif
}
}

// orig zettai 0x1ac118, mugen-1 0x1bb870, mugen-2 0x1adbb8, eigou-1 0x1c12d8, eigou-2 0x1bc408; cluster C02738
// Open the resource, pair callbacks for configured parts one and two, and append it to the embedded Cg list.
void C02738(gptr<void> self, gptr<const char> path)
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

        const uint32_t firstGame = load<uint32_t>(kGameSlot622[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        setRa622(kAfterGetFirst622[d]);
        const uint32_t firstManager = manager622(firstGame);
#else
        const uint32_t firstManager = manager622(firstGame);
#endif
        setRa622(kAfterOpen622[d]);
        const uint32_t object = C00546(gptr<void>(firstManager), path, 0u, 0x17acu).addr;

        for (int32_t index = 1; index < 3; ++index)
        {
            // Part IDs start at one. The table address already points to the first callback.
            const uint32_t tableSlot = kFirstCallback622[d] + static_cast<uint32_t>(index - 1) * 4u;
            if (load<uint32_t>(tableSlot) == 0u)
                continue;

            const uint32_t findGame = load<uint32_t>(kGameSlot622[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            setRa622(kAfterGetFind622[d]);
            const uint32_t findManager = manager622(findGame);
#else
            const uint32_t findManager = manager622(findGame);
#endif
            setRa622(kAfterFind622[d]);
            const auto part = Cg_FindPart(gptr<void>(findManager), gptr<void>(object), index);

            const uint32_t pairGame = load<uint32_t>(kGameSlot622[d]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            setRa622(kAfterGetPair622[d]);
            const uint32_t pairManager = manager622(pairGame);
#else
            const uint32_t pairManager = manager622(pairGame);
#endif
            const uint32_t callback = load<uint32_t>(tableSlot);
            setRa622(kAfterPair622[d]);
            Cg_SetPair(gptr<void>(pairManager), part, callback, self.addr);
        }

        setRa622(kAfterAppend622[d]);
        Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr + 0x60u), object);
    }
    setRa622(callerRa);
}
GA2_END_DISC_NS

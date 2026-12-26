#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kGameSlot644[5] = {0u,0x002e8fbcu,0u,0x002f7070u,0x002ea06cu};
constexpr uint32_t kManagerOffset644[5] = {0u,0x460u,0u,0x500u,0x460u};
constexpr uint32_t kCallbackTable644[5] = {0u,0x002e9b48u,0u,0x002f7bf8u,0x002eabf8u};
constexpr uint32_t kScene644[5] = {0u,0x002f01e8u,0u,0x002fe2e8u,0x002f12a8u};
constexpr uint32_t kIndex644[5] = {0u,0x005092e4u,0u,0x00517b6cu,0x0050a764u};
constexpr uint32_t kFirstIndexOffset644[5] = {0u,0x9d96u,0u,0xaeaau,0x9d9au};
constexpr uint32_t kSecondIndexOffset644[5] = {0u,0x9d94u,0u,0xaea8u,0x9d98u};
constexpr uint32_t kModeOffset644[5] = {0u,0x9d9cu,0u,0xaeb0u,0x9da0u};
constexpr uint32_t kAfterOpen644[5] = {0u,0x001bd880u,0u,0x001c33a8u,0x001be418u};
constexpr uint32_t kAfterFind644[5] = {0u,0x001bd8acu,0u,0x001c33d4u,0x001be444u};
constexpr uint32_t kAfterPair644[5] = {0u,0x001bd8c4u,0u,0x001c33ecu,0x001be45cu};
constexpr uint32_t kAfterAppend644[5] = {0u,0x001bd8e0u,0u,0x001c3408u,0x001be478u};
constexpr uint32_t kAfterSceneAllocA644[5] = {0u,0x001bd8fcu,0u,0x001c3424u,0x001be494u};
constexpr uint32_t kAfterSceneInitA644[5] = {0u,0x001bd908u,0u,0x001c3430u,0x001be4a0u};
constexpr uint32_t kAfterSceneAllocB644[5] = {0u,0x001bd92cu,0u,0x001c3454u,0x001be4c4u};
constexpr uint32_t kAfterSceneInitB644[5] = {0u,0x001bd938u,0u,0x001c3460u,0x001be4d0u};
constexpr uint32_t kAfterSnprintf644[5] = {0u,0x001bd95cu,0u,0x001c3484u,0x001be4f4u};
constexpr uint32_t kAfterIndexAlloc644[5] = {0u,0x001bd970u,0u,0x001c3498u,0x001be504u};
constexpr uint32_t kAfterCtor644[5] = {0u,0x001bd97cu,0u,0x001c34a4u,0x001be514u};
constexpr uint32_t kAfterRead644[5] = {0u,0x001bd990u,0u,0x001c34b8u,0x001be528u};
constexpr uint32_t kAfterOpenSection644[5] = {0u,0x001bd9d4u,0u,0x001c34fcu,0x001be56cu};
inline void setRa644(uint32_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], value); }
}

// orig mugen-1 0x1bd828, eigou-1 0x1c3350, eigou-2 0x1be3c0; cluster C02776
// Opens and appends the configured model, then constructs an index reader and opens its selected variant section.
void C02776(gptr<void> self, gptr<const char> path, gptr<const char> sectionName)
{
    constexpr unsigned d = GA2_DISC;
    const uint64_t callerRa = w114::reg(w114::kRa);
    {
        ::ga2::GuestFrame frame(0x140u);
        w114::save(frame,0x100u,w114::kS0); w114::save(frame,0x108u,w114::kS1);
        w114::save(frame,0x110u,w114::kS2); w114::save(frame,0x118u,w114::kS3);
        w114::save(frame,0x120u,w114::kS4); w114::save(frame,0x128u,w114::kS5);
        w114::save(frame,0x130u,22u); w114::save(frame,0x138u,w114::kRa);

        const uint32_t game = load<uint32_t>(kGameSlot644[d]);
        const uint32_t manager = load<uint32_t>(game + kManagerOffset644[d]);
        store<uint32_t>(self.addr + 0x84u, 0u);
        setRa644(kAfterOpen644[d]);
        const uint32_t object = C00546(gptr<void>(manager), path, 0u, 0x17acu).addr;
        for (int32_t i = 0; i < 7; ++i)
        {
            const uint32_t slot = kCallbackTable644[d] + static_cast<uint32_t>(i) * 4u;
            if (load<uint32_t>(slot) == 0u)
                continue;
            const uint32_t root = load<uint32_t>(kGameSlot644[d]);
            const uint32_t currentManager = load<uint32_t>(root + kManagerOffset644[d]);
            setRa644(kAfterFind644[d]);
            const auto part = Cg_FindPart(gptr<void>(currentManager), gptr<void>(object), i);
            const uint32_t pairRoot = load<uint32_t>(kGameSlot644[d]);
            const uint32_t pairManager = load<uint32_t>(pairRoot + kManagerOffset644[d]);
            const uint32_t callback = load<uint32_t>(slot);
            setRa644(kAfterPair644[d]);
            Cg_SetPair(gptr<void>(pairManager), part, callback, self.addr);
        }
        setRa644(kAfterAppend644[d]);
        Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr + 0x60u), object);

        uint32_t scene = load<uint32_t>(kScene644[d]);
        if (scene == 0u)
        {
            setRa644(kAfterSceneAllocA644[d]);
            scene = C00059(0x20u).addr;
            setRa644(kAfterSceneInitA644[d]);
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(kScene644[d], scene);
        }
        const uint32_t sceneData = load<uint32_t>(scene + 0x1cu);
        const uint16_t first = load<uint16_t>(sceneData + kFirstIndexOffset644[d]);

        scene = load<uint32_t>(kScene644[d]);
        if (scene == 0u)
        {
            setRa644(kAfterSceneAllocB644[d]);
            scene = C00059(0x20u).addr;
            setRa644(kAfterSceneInitB644[d]);
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(kScene644[d], scene);
        }
        const uint32_t sceneData2 = load<uint32_t>(scene + 0x1cu);
        const uint16_t second = load<uint16_t>(sceneData2 + kSecondIndexOffset644[d]);

        const uint32_t scratch = frame.addr();
        setRa644(kAfterSnprintf644[d]);
        (void)Libc_snprintf(gptr<void>(scratch), 0xffu, sectionName, 0u,0u,0u,0u,0u,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f);
        store<uint32_t>(kIndex644[d], 0u);
        setRa644(kAfterIndexAlloc644[d]);
        const uint32_t index = C00059(0x14u).addr;
        setRa644(kAfterCtor644[d]);
        CIdxRead_CIdxRead(gptr<void>(index));
        store<uint32_t>(kIndex644[d], index);
        setRa644(kAfterRead644[d]);
        (void)C00234(gptr<void>(index), gptr<const char>(scratch), 1u);
        scene = load<uint32_t>(kScene644[d]);
        const uint32_t sceneData3 = load<uint32_t>(scene + 0x1cu);
        setRa644(kAfterOpenSection644[d]);
        (void)Game_OpenVariantSection_C01625(gptr<::ga2::types::CIdxRead>(index), first, second,
                                             static_cast<int32_t>(load<uint32_t>(sceneData3 + kModeOffset644[d])));
    }
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], callerRa);
}
GA2_END_DISC_NS
#endif

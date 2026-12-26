// orig zettai 0x153968, mugen-1 0x1578e0, mugen-2 0x154258, eigou-1 0x159890, eigou-2 0x158750; cluster C01368
// Merge saved scene records when the two scene-version words match.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t9.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t sourceOffsets[]{0xa54u,0xb90u,0xa54u,0xdfcu,0xb94u};
constexpr uint32_t destinationBias[]{0u,8u,8u,8u,0xcu};
}

void C01368(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x18u,w114::kRa);

    const uint32_t same=Common_WordsEqual_2bcabc_2bce74();
    // The beqz delay slot loads the global slot's high half on both branches.
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2],static_cast<int32_t>((sceneSlots[GA2_DISC]+0x8000u)&0xffff0000u));
    if (same==0u)
        return;

    uint32_t root=load<uint32_t>(sceneSlots[GA2_DISC]);
    if (root==0u) {
        root=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(root));
        store<uint32_t>(sceneSlots[GA2_DISC],root);
    }
    uint32_t destination=load<uint32_t>(root+0x1cu);
    destination+=destinationBias[GA2_DISC];
    const uint32_t source=load<uint32_t>(self.addr+sourceOffsets[GA2_DISC]);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_MergeSceneRecordFlags(gptr<uint32_t>(destination),gptr<const uint32_t>(source));
#else
    Game_MergeSceneSaveLoadRecords(gptr<uint32_t>(destination),gptr<const uint32_t>(source));
#endif
}
GA2_END_DISC_NS

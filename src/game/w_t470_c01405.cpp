#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t314.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

constexpr uint32_t kFrameworkSlot[5] = {0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u};
constexpr uint32_t kMatName[5] = {0x002de948u, 0x002fb4a8u, 0x002e04f8u, 0x00309898u, 0x002fc8c8u};
constexpr unsigned kDisc = GA2_DISC;
}

// orig zettai 0x154f80, mugen-1 0x158e98, mugen-2 0x155878, eigou-1 0x15ae60, eigou-2 0x159d08; cluster C01405
// Initialize the material-test scene's text reader and publish it with the framework exchange value.
void CScene_MatTest_vfn_1(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 20u);
    w114::save(frame, 0x28u, 31u);

    (void)Common_RefFontTexture_C00275();
    const uint32_t reader = C00059(0x48u).addr;
    const uint32_t stream = reader + 8u;
    Common_ClearWords_8_0_4_C00271(gptr<void>(stream));
    const uint32_t node = C00059(8u).addr;
    Common_ListInit(gptr<void>(node));
    store<uint32_t>(reader, node);
    store<uint32_t>(reader + 0x24u, 1u);
    store<uint32_t>(reader + 4u, 0u);
    store<uint32_t>(reader + 0x18u, 0u);
    store<uint32_t>(reader + 0x1cu, 0u);
    store<uint32_t>(reader + 0x14u, 0xffffffffu);
    store<uint32_t>(reader + 0x20u, 0u);
    store<uint64_t>(reader + 0x28u, load<uint64_t>(kMatName[kDisc]));
    store<uint16_t>(reader + 0x30u, load<uint16_t>(kMatName[kDisc] + 8u));

    const uint32_t oldNode = load<uint32_t>(reader + 4u);
    if (oldNode != 0u)
        Common_ReleaseCgNode_C00549(gptr<void>(node), gptr<void>(oldNode));
    store<uint32_t>(reader + 4u, 0u);
    store<uint32_t>(reader + 0x14u, 0xffffffffu);
    store<uint32_t>(reader + 0x18u, 0u);
    store<uint32_t>(reader + 0x1cu, 0u);
    Common_StrReadRelease_C00273(gptr<void>(stream));
    (void)C00270(gptr<void>(stream), gptr<const char>(kData_Path01407));
    store<uint32_t>(self.addr + 8u, reader);

    uint32_t framework = load<uint32_t>(kFrameworkSlot[kDisc]);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlot[kDisc], framework);
    }
    const uint32_t previous = Common_ExchangeWord1C(gptr<void>(framework), 1u);
    store<uint32_t>(self.addr + 0xcu, previous);
}
GA2_END_DISC_NS

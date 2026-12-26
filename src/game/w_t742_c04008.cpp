#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kFrameworkSlot04008 = 0x2d3be4u;
constexpr uint32_t kCursor04008 = 0x2cdb7cu;
constexpr uint32_t kTextCompareA04008 = 0x2b6610u;
constexpr uint32_t kTextCompareB04008 = 0x2b6614u;
constexpr uint32_t kFormatSelf04008 = 0x2b6590u;
constexpr uint32_t kFormatString04008 = 0x2e6038u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kFrameworkSlot04008 = 0x2f01e4u;
constexpr uint32_t kCursor04008 = 0x2ea1acu;
constexpr uint32_t kTextCompareA04008 = 0x2d2b10u;
constexpr uint32_t kTextCompareB04008 = 0x2d2b14u;
constexpr uint32_t kFormatSelf04008 = 0x2d2a90u;
constexpr uint32_t kFormatString04008 = 0x3037c8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kFrameworkSlot04008 = 0x2d56e4u;
constexpr uint32_t kCursor04008 = 0x2cf69cu;
constexpr uint32_t kTextCompareA04008 = 0x2b8110u;
constexpr uint32_t kTextCompareB04008 = 0x2b8114u;
constexpr uint32_t kFormatSelf04008 = 0x2b8090u;
constexpr uint32_t kFormatString04008 = 0x2e7cd8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kFrameworkSlot04008 = 0x2fe2e4u;
constexpr uint32_t kCursor04008 = 0x2f82acu;
constexpr uint32_t kTextCompareA04008 = 0x2e0b90u;
constexpr uint32_t kTextCompareB04008 = 0x2e0b94u;
constexpr uint32_t kFormatSelf04008 = 0x2e0b10u;
constexpr uint32_t kFormatString04008 = 0x312008u;
#else
constexpr uint32_t kFrameworkSlot04008 = 0x2f12a4u;
constexpr uint32_t kCursor04008 = 0x2eb25cu;
constexpr uint32_t kTextCompareA04008 = 0x2d3b90u;
constexpr uint32_t kTextCompareB04008 = 0x2d3b94u;
constexpr uint32_t kFormatSelf04008 = 0x2d3b10u;
constexpr uint32_t kFormatString04008 = 0x304c48u;
#endif

namespace
{
int32_t cursorValue04008()
{
    return static_cast<int32_t>(load<uint32_t>(kCursor04008));
}
}

namespace
{
void processNode04008(gptr<void> self, gptr<void> list, int32_t index)
{
    if (index < 0)
        return;
    const gptr<void> node = Common_ListNodeAt(list, static_cast<uint32_t>(index));
    if (!node)
        return;

    const uint16_t type = load<uint16_t>(node.addr + 0x0au);
    if (type == 2u)
        C04034(self.addr, node, 1u, 1);
    else if (type < 3u && type == 1u)
        C04033(self.addr, node, 1u, 1);
    else if (type == 3u)
        C04036(self.addr, node, 1u, 1);
    else
        C04038(self.addr, static_cast<int64_t>(type), node, 1u, 1);

    if (Game_HasFlag2At8_C04537(node) != 0u)
    {
        const uint32_t head = node.addr + 0x10u;
        for (uint32_t child = load<uint32_t>(head); child != head; child = load<uint32_t>(child))
            C04028(self.addr, gptr<void>(child), 1u, 1);
    }
    if (load<uint32_t>(self.addr + 0x0cu) == 0u)
        store<uint32_t>(self.addr + 0x0cu, 1u);
}
}

// orig zettai 0x1fbcc8, mugen-1 0x215278, mugen-2 0x1fd770, eigou-1 0x221bf0, eigou-2 0x215fd8; cluster C04008
// Routes the selected list node and its linked children through the matching event handlers.
uint32_t C04008(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, w114::kRa);

    uint32_t framework = load<uint32_t>(kFrameworkSlot04008);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlot04008, framework);
    }
    const gptr<void> input = Common_ElementAddr50(gptr<void>(framework), 0);
    if (Common_AnyChildSlot8_C00346(input, 2u) == 0u)
    {
        if (load<uint32_t>(self.addr + 0x0cu) != 0u)
            C04002(self, static_cast<int64_t>(cursorValue04008()));
        return 0u;
    }

    const gptr<void> list(load<uint32_t>(self.addr + 4u));
    const int32_t count = static_cast<int32_t>(Game_GetWord18(list));
    const int32_t last = static_cast<int32_t>(static_cast<uint32_t>(count) - 1u);
    if (load<uint32_t>(self.addr + 0x0cu) == 0u)
        store<uint32_t>(kCursor04008, static_cast<uint32_t>(last));

    if (count > 0)
    {
        if (Common_AnyChildVfn20ByIndex_C00363(input, 2) != 0)
        {
            const int32_t current = static_cast<int32_t>(load<uint32_t>(kCursor04008));
            if (current < last)
            {
                const int32_t next = current + 1;
                store<uint32_t>(kCursor04008, static_cast<uint32_t>(next));
                processNode04008(self, list, next);
            }
        }
        else if (Common_AnyChildVfn20ByIndex_C00363(input, 1) != 0)
        {
            const int32_t current = static_cast<int32_t>(load<uint32_t>(kCursor04008));
            if (current > 0)
            {
                const int32_t previous = current - 1;
                store<uint32_t>(kCursor04008, static_cast<uint32_t>(previous));
                processNode04008(self, list, previous);
            }
        }
    }

    if (Common_AnyChildVfn10_C00347(input, 0x40u) != 0)
        C04003(self, 1);
    if (load<uint32_t>(kTextCompareA04008) == load<uint32_t>(kTextCompareB04008))
        Common_AppendFormattedText_C00291(gptr<void>(kFormatSelf04008), gptr<const char>(kFormatString04008),
                                          static_cast<uint64_t>(static_cast<int64_t>(cursorValue04008())),
                                          static_cast<uint64_t>(static_cast<int64_t>(count)),
                                          0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f, 0.0f);
    return 1u;
}
GA2_END_DISC_NS

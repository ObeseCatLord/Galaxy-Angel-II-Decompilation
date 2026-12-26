#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x221030, mugen-1 0x23aa88, mugen-2 0x222ae0, eigou-1 0x247788, eigou-2 0x23baf8; cluster C04521
// Rewind one ASN record, resolving an uncached name through the owner's list.
int32_t C04521(gptr<void> self, gptr<const void> input)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, 16u);
    w114::save(frame, 8u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 31u);
    const uint32_t s = self.addr;
    const uint32_t base = load<uint32_t>(s + 4u);
    uint32_t current = load<uint32_t>(s + 0x1cu);
    store<uint32_t>(s + 0x24u, load<uint32_t>(input.addr));
    if (current == base)
    {
        store<uint32_t>(s + 0x30u, 0u);
        return 0;
    }
    auto report = [](bool missing) {
        constexpr uint32_t text[]{0x2e9420u, 0x306bc0u, 0x2eb0c0u, 0x315430u, 0x308050u};
        constexpr uint32_t file[]{0x2e93e8u, 0x306b20u, 0x2eb088u, 0x315390u, 0x307fb0u};
        auto &ctx = *::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx.r[4], text[GA2_DISC] + (missing ? 0x28u : 0u));
        ::ga2::abi::setScalarReg(ctx.r[5], file[GA2_DISC]);
        ::ga2::abi::setScalarReg(ctx.r[6], missing ? 0x5cfu : 0x5bdu);
        Common_C04477();
    };
    const uint32_t cursor = current - 4u * static_cast<uint32_t>(load<int16_t>(current + 0x28u));
    store<uint32_t>(s + 0xcu, cursor);
    if (cursor < base)
    {
        report(false);
        current = load<uint32_t>(s + 0x1cu);
    }
    const uint32_t previous = current - load<uint32_t>(current);
    const uint32_t cached = load<uint32_t>(previous + 0x24u);
    store<uint32_t>(s + 0x20u, load<uint32_t>(current + 0x2cu));
    store<uint32_t>(s + 0x1cu, previous);
    if (!cached)
    {
        const uint32_t only = (load<uint32_t>(s) >> 1u) & 1u;
        const auto node = C04489(self, gptr<const char>(previous + 4u), only);
        if (!node.addr)
        {
            if (only) return 15;
            report(true);
        }
        store<uint32_t>(load<uint32_t>(s + 0x1cu) + 0x24u, load<uint32_t>(node.addr + 8u));
    }
    return 0;
}
GA2_END_DISC_NS

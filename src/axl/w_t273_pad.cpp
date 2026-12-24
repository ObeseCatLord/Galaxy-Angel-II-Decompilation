// t273: controller slot callers. SDK calls remain typed so the pad host routing is retained.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    bool valid273(uint64_t port, uint64_t slot) { return port < 2u && slot < 4u; }
    uint32_t index273(uint64_t port, uint64_t slot) { return uint32_t(port * 4u + slot); }
    uint32_t bytes273(uint64_t port, uint64_t slot)
    {
        return kData_SlotBytes_7fea75 - 5u + index273(port, slot) * 6u;
    }
    constexpr uint32_t initWord273[]{0x2cf960u, 0x2ebf60u, 0x2d1460u, 0x2fa060u, 0x2ed020u};
    constexpr uint32_t openMsg273[]{0x2eda68u, 0x30b208u, 0x2ff708u, 0x319a78u, 0x30c698u};
    constexpr uint32_t closeMsg273[]{0x2edaa0u, 0x30b240u, 0x2ff740u, 0x319ab0u, 0x30c6d0u};
    constexpr uint32_t initMsg273[]{0x2edad8u, 0x30b278u, 0x2ff778u, 0x319ae8u, 0x30c708u};
    void print273(uint32_t message, uint64_t port = 0u, uint64_t slot = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(message), port, slot, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x242990, mugen-1 0x25c590, mugen-2 0x244440, eigou-1 0x269290, eigou-2 0x25d600; cluster C05001
// Read into the slot's 32-byte area when its flag is set.
uint32_t Axl_PadReadSlot_C05001(uint64_t port, uint64_t slot)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, w114::kRa);
    if (!valid273(port, slot)) return 0u;
    const uint32_t i = index273(port, slot);
    if (load<uint32_t>(kData_SlotFlags_7fea00 + i * 4u) == 0u) return 0u;
    return scePadRead(int32_t(port), int32_t(slot), gptr<void>(kData_SlotFlags_7fea00 + 0xa0u + i * 0x20u)) != 0 ? 1u : 0u;
}

// orig zettai 0x242b50, mugen-1 0x25c750, mugen-2 0x244600, eigou-1 0x269450, eigou-2 0x25d7c0; cluster C05003
// Fill six alignment bytes according to the positive slot value and send them.
int32_t Axl_PadAlignSlot_C05003(uint64_t port, uint64_t slot)
{
    uint32_t b;
    {
        ::ga2::GuestFrame f(0x20u);
        w114::save(f, 0u, w114::kS0);
        w114::save(f, 8u, w114::kS1);
        w114::save(f, 0x10u, w114::kRa);
        if (!Axl_TestSlotValuePositive(uint32_t(port), uint32_t(slot))) return 0;
        // The alignment table starts 0x30 bytes before the direct command table.
        b = kData_SlotBytes_7fea75 - 0x35u + index273(port, slot) * 6u;
        const int32_t count = int32_t(load<uint32_t>(kData_SlotValues_2cf9d0 + index273(port, slot) * 4u));
        for (int32_t n = 0; n < 6; ++n)
            store<uint8_t>(b + uint32_t(n), n < count ? uint8_t(n) : uint8_t(0xffu));
    }
    // The original restores its frame before the SDK tail jump.
    return scePadSetActAlign(uint32_t(port), uint32_t(slot), gptr<const uint8_t>(b));
}

// orig zettai 0x242c30, mugen-1 0x25c830, mugen-2 0x2446e0, eigou-1 0x269530, eigou-2 0x25d8a0; cluster C05004
// Set one byte of the slot's six-byte command and send the command.
uint32_t Axl_PadSetByte_C05004(uint64_t port, uint64_t slot, uint32_t offset, uint32_t value)
{
    uint32_t b;
    {
        ::ga2::GuestFrame f(0x30u);
        w114::save(f, 0u, w114::kS0);
        w114::save(f, 8u, w114::kS1);
        w114::save(f, 0x10u, w114::kS2);
        w114::save(f, 0x18u, 19u);
        w114::save(f, 0x20u, w114::kRa);
        const uint32_t i = uint32_t(port * 4u + slot);
        if (port >= 2u) return i;
        if (load<uint32_t>(kData_SlotFlags_7fea00 + i * 4u) == 0u) return i * 4u;
        if (!Axl_TestSlotValuePositive(uint32_t(port), uint32_t(slot))) return 0u;
        b = bytes273(port, slot);
        store<uint8_t>(b + offset, uint8_t(value));
    }
    return scePadSetActDirect(uint32_t(port), uint32_t(slot), gptr<const uint8_t>(b));
}

// orig zettai 0x242d08, mugen-1 0x25c908, mugen-2 0x2447b8, eigou-1 0x269608, eigou-2 0x25d978; cluster C05005
// Copy six command bytes to the slot and send them.
uint32_t Axl_PadSetBytes_C05005(uint64_t port, uint64_t slot, gptr<const uint8_t> src)
{
    uint32_t b;
    {
        ::ga2::GuestFrame f(0x20u);
        w114::save(f, 0u, w114::kS0);
        w114::save(f, 8u, w114::kS1);
        w114::save(f, 0x10u, w114::kS2);
        w114::save(f, 0x18u, w114::kRa);
        if (port >= 2u) return 0u;
        if (slot >= 4u) return 1u;
        const uint32_t i = index273(port, slot);
        if (load<uint32_t>(kData_SlotFlags_7fea00 + i * 4u) == 0u) return i * 4u;
        if (!Axl_TestSlotValuePositive(uint32_t(port), uint32_t(slot))) return 0u;
        b = bytes273(port, slot);
        // The original loads both source pieces before writing the destination.
        uint8_t data[6];
        for (uint32_t n = 0; n < 6u; ++n) data[n] = load<uint8_t>(src.addr + n);
        for (uint32_t n = 0; n < 6u; ++n) store<uint8_t>(b + n, data[n]);
    }
    return scePadSetActDirect(uint32_t(port), uint32_t(slot), gptr<const uint8_t>(b));
}

// orig zettai 0x2433f8, mugen-1 0x25cff8, mugen-2 0x244ea8, eigou-1 0x269cf8, eigou-2 0x25e068; cluster C05008
// Open a slot using its 256-byte DMA area; record the SDK's success word.
int32_t Axl_PadOpenSlot_C05008(uint64_t port, uint64_t slot)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kS1);
    w114::save(f, 0x10u, w114::kS2);
    w114::save(f, 0x18u, w114::kRa);
    if (!valid273(port, slot)) return 0;
    const uint32_t i = index273(port, slot), flag = kData_SlotFlags_7fea00 + i * 4u;
    if (load<uint32_t>(flag) != 0u) return 0;
    const int32_t result = scePadPortOpen(int32_t(port), int32_t(slot), gptr<void>(kData_SlotFlags_7fea00 - 0x800u + i * 0x100u));
    if (result != 1)
    {
        print273(openMsg273[GA2_DISC], port, slot);
        return 0;
    }
    store<uint32_t>(flag, uint32_t(result));
    return result;
}

// orig zettai 0x2434b8, mugen-1 0x25d0b8, mugen-2 0x244f68, eigou-1 0x269db8, eigou-2 0x25e128; cluster C05009
// Clear the slot flag before closing the SDK port.
int32_t Axl_PadCloseSlot_C05009(uint64_t port, uint64_t slot)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kS1);
    w114::save(f, 0x10u, w114::kRa);
    if (!valid273(port, slot)) return 0;
    const uint32_t flag = kData_SlotFlags_7fea00 + index273(port, slot) * 4u;
    store<uint32_t>(flag, 0u);
    const int32_t result = scePadPortClose(int32_t(port), int32_t(slot));
    if (result == 1) return 1;
    print273(closeMsg273[GA2_DISC], port, slot);
    return 0;
}

// orig zettai 0x243540, mugen-1 0x25d140, mugen-2 0x244ff0, eigou-1 0x269e40, eigou-2 0x25e1b0; cluster C05010
// Initialise the SDK and clear the slot state on the first successful initialisation.
int32_t Axl_PadInitSlots_C05010()
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kS1);
    w114::save(f, 0x10u, w114::kRa);
    const uint32_t ready = initWord273[GA2_DISC];
    if (load<uint32_t>(ready) != 0u) return 1;
    const int32_t result = scePadInit(0u);
    if (result != 1)
    {
        print273(initMsg273[GA2_DISC]);
        return -1;
    }
    for (uint32_t n = 0; n < 8u; ++n)
    {
        store<uint32_t>(kData_SlotFlags_7fea00 + n * 4u, 0u);
        store<uint32_t>(kData_SlotFlags_7fea00 + 0x20u + n * 4u, 0u);
    }
    for (uint32_t port = 0; port < 2u; ++port)
        for (uint32_t slot = 0; slot < 4u; ++slot)
            Axl_ClearSlotEntry(port, slot);
    store<uint32_t>(ready, uint32_t(result));
    return 0;
}
GA2_END_DISC_NS

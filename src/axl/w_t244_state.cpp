// t244: Axl packet selectors and the memory pool interrupt setup.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    constexpr uint32_t pick244(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
    {
        const uint32_t values[5] = {z, m1, m2, e1, e2};
        return values[GA2_DISC];
    }

    // Addresses formed by the lui/addiu pairs in each disc's listing.
    constexpr uint32_t kMultiState = pick244(0x2cf840u, 0x2ebe40u, 0x2d1340u, 0x2f9f40u, 0x2ecf00u);
    constexpr uint32_t kMultiTable = pick244(0x2ecef0u, 0x30a690u, 0x2eeb90u, 0x318f00u, 0x30bb20u);
    constexpr uint32_t kMultiFlags = pick244(0x2cef90u, 0x2eb590u, 0x2d0a90u, 0x2f9690u, 0x2ec650u);
    constexpr uint32_t kSkinState = pick244(0x2cf8c0u, 0x2ebec0u, 0x2d13c0u, 0x2f9fc0u, 0x2ecf80u);
    constexpr uint32_t kSkinTable = pick244(0x2ed5c0u, 0x30ad60u, 0x2ef260u, 0x3195d0u, 0x30c1f0u);
    constexpr uint32_t kSkinCompare = pick244(0x2cf7ccu, 0x2ebdccu, 0x2d12ccu, 0x2f9eccu, 0x2ece8cu);

    constexpr uint32_t kPoolHandler = pick244(0x2cf778u, 0x2ebd78u, 0x2d1278u, 0x2f9e78u, 0x2ece38u);
    constexpr uint32_t kPoolA = pick244(0x7fe0b8u, 0x51bbf8u, 0x7ffd38u, 0x52a478u, 0x51d078u);
    constexpr uint32_t kPoolB = pick244(0x7fe0c0u, 0x51bc00u, 0x7ffd40u, 0x52a480u, 0x51d080u);
}

// orig zettai 0x00237638, mugen-1 0x00251098, mugen-2 0x002390e8, eigou-1 0x0025dd98, eigou-2 0x00252108; cluster C04832
// Creates the semaphore and installs the pool interrupt handler when its word is negative.
void Axl_InitPoolInterrupt_C04832()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kRa);
    if (static_cast<int32_t>(::ga2::load<uint32_t>(kPoolHandler)) >= 0)
        return;

    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(kPoolA, 0u);
    ::ga2::store<uint32_t>(sp + 4u, 1u);
    ::ga2::store<uint64_t>(kPoolB, 0u);
    ::ga2::store<uint32_t>(kPoolHandler - 8u, 0u);
    ::ga2::store<uint32_t>(sp + 8u, 0u);
    ::ga2::store<uint32_t>(sp + 0x14u, 0u);
    const int32_t sema = CreateSema(sp);
    ::ga2::store<uint32_t>(kPoolHandler + 4u, static_cast<uint32_t>(sema));
    const int32_t handler = AddIntcHandler(2u, kAddr_Axl_InitPoolInterrupt_C04832 + 0x1c0u, 0u);
    ::ga2::store<uint32_t>(kPoolHandler, static_cast<uint32_t>(handler));
    (void)EnableIntc(2u);
}

// orig zettai 0x00240278, mugen-1 0x00259ee0, mugen-2 0x00241d28, eigou-1 0x00266be0, eigou-2 0x0025af50; cluster C04955
// Selects a word from the three-word table on the frame. On change, submits the call and clears the specified flags.
int32_t Axl_SelectMultiTexPacket_C04955()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp, ::ga2::load<uint64_t>(kMultiTable));
    ::ga2::store<uint32_t>(sp + 8u, ::ga2::load<uint32_t>(kMultiTable + 8u));
    const uint32_t row = ::ga2::load<uint32_t>(kMultiState + 8u);
    const uint32_t packet = ::ga2::load<uint32_t>(sp + (row << 2));
    if (packet == 0u || ::ga2::load<uint32_t>(kMultiState + 0xcu) == packet)
        return 1;

    (void)Axl_SubmitCallPacket(gptr<void>(0u), 0, packet);
    ::ga2::store<uint32_t>(kMultiState + 0xcu, packet);
    Axl_ClearWord_7fb7c8();
    Axl_ResetPair();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t keep = ~0xcu;
#else
    constexpr uint32_t keep = ~0x1cu;
#endif
    ::ga2::store<uint32_t>(kMultiFlags, ::ga2::load<uint32_t>(kMultiFlags) & keep);
    return 1;
}

// orig zettai 0x00241c28, mugen-1 0x0025b828, mugen-2 0x002436d8, eigou-1 0x00268528, eigou-2 0x0025c898; cluster C04979
// Selects from the two words copied to the frame. The comparison word is separate from the word written on submission.
int32_t Axl_SelectSkinPacket_C04979()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp, ::ga2::load<uint64_t>(kSkinTable));
    const uint32_t row = ::ga2::load<uint32_t>(kSkinState + 8u);
    const uint32_t packet = ::ga2::load<uint32_t>(sp + (row << 2));
    if (packet == 0u || ::ga2::load<uint32_t>(kSkinCompare) == packet)
        return 1;

    (void)Axl_SubmitCallPacket(gptr<void>(0u), 0, packet);
    ::ga2::store<uint32_t>(kSkinState + 0xcu, packet);
    Axl_ClearWord_7fb7c8();
    Axl_ResetPair();
    return 1;
}
GA2_END_DISC_NS

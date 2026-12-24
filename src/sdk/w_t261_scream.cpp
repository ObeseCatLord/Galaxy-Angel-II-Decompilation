// t261: Scream command wrappers and frame registration.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x25afb8, mugen-1 0x274bb8, mugen-2 0x25ca68, eigou-1 0x281938, eigou-2 0x275c28; cluster C05378
// Send command 0x26 with the supplied callback.
int32_t Sce_ScreamCommand26_C05378(uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x26u, 0, gptr<const uint8_t>(0u), callback, userData);
}

// orig zettai 0x25bc20, mugen-1 0x275820, mugen-2 0x25d6d0, eigou-1 0x2825a0, eigou-2 0x276890; cluster C05398
// Send command 0x9 with the supplied callback.
int32_t Sce_ScreamCommand9_C05398(uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x9u, 0, gptr<const uint8_t>(0u), callback, userData);
}

// orig zettai 0x25bcf0, mugen-1 0x2758f0, mugen-2 0x25d7a0, eigou-1 0x282670, eigou-2 0x276960; cluster C05402
// Send 1 word(s) and wait for command 0x16.
int32_t Sce_ScreamWait16_C05402(uint64_t a0, uint64_t a1)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr() + 0u, static_cast<uint32_t>(a0));
    store<uint32_t>(frame.addr() + 4u, static_cast<uint32_t>(a1));
    return Sce_ScreamSendAndWait_C05448(0x16u, 8, gptr<const void>(frame.addr()));
}

// orig zettai 0x25c400, mugen-1 0x276000, mugen-2 0x25deb0, eigou-1 0x282d80, eigou-2 0x277070; cluster C05429
// Send 2 word(s) and wait for command 0x18.
int32_t Sce_ScreamWait18_C05429(uint64_t a0, uint64_t a1)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr() + 0u, static_cast<uint32_t>(a0));
    store<uint32_t>(frame.addr() + 4u, static_cast<uint32_t>(a1));
    return Sce_ScreamSendAndWait_C05448(0x18u, 8, gptr<const void>(frame.addr()));
}

// orig zettai 0x25c768, mugen-1 0x276368, mugen-2 0x25e218, eigou-1 0x2830e8, eigou-2 0x2773d8; cluster C05445
// Send command 0x22 with the supplied callback.
int32_t Sce_ScreamCommand22_C05445(uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x22u, 0, gptr<const uint8_t>(0u), callback, userData);
}

// orig zettai 0x25cf48, mugen-1 0x276b48, mugen-2 0x25e9f8, eigou-1 0x2838c8, eigou-2 0x277bb8; cluster C05459
// Send 2 word(s) and wait for command 0x29.
int32_t Sce_ScreamWait29_C05459(uint64_t a0, uint64_t a1)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr() + 0u, static_cast<uint32_t>(a0));
    store<uint32_t>(frame.addr() + 4u, static_cast<uint32_t>(a1));
    return Sce_ScreamSendAndWait_C05448(0x29u, 8, gptr<const void>(frame.addr()));
}

// orig zettai 0x25cfa8, mugen-1 0x276ba8, mugen-2 0x25ea58, eigou-1 0x283928, eigou-2 0x277c18; cluster C05461
// Send command 0x2b with no payload or callback.
int32_t Sce_ScreamCommand2B_C05461()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x2bu, 0, gptr<const uint8_t>(0u), 0u, 0u);
}

// orig zettai 0x25d0c8, mugen-1 0x276cc8, mugen-2 0x25eb78, eigou-1 0x283a48, eigou-2 0x277d38; cluster C05467
// Send command 0x2f with the supplied callback.
int32_t Sce_ScreamCommand2F_C05467(uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x2fu, 0, gptr<const uint8_t>(0u), callback, userData);
}

// orig zettai 0x25d120, mugen-1 0x276d20, mugen-2 0x25ebd0, eigou-1 0x283aa0, eigou-2 0x277d90; cluster C05469
// Send command 0x30 with the supplied callback.
int32_t Sce_ScreamCommand30_C05469(uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x30u, 0, gptr<const uint8_t>(0u), callback, userData);
}

// orig zettai 0x25bae8, mugen-1 0x2756e8, mugen-2 0x25d598, eigou-1 0x282468, eigou-2 0x276758; cluster C05393
// Send 1 word(s) and wait for command 0x7.
int32_t Sce_ScreamWait7_C05393(uint64_t a0)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr() + 0u, static_cast<uint32_t>(a0));
    return Sce_ScreamSendAndWait_C05448(0x7u, 4, gptr<const void>(frame.addr()));
}

// orig zettai 0x25c368, mugen-1 0x275f68, mugen-2 0x25de18, eigou-1 0x282ce8, eigou-2 0x276fd8; cluster C05426
// Send 1 word(s) and wait for command 0x15.
int32_t Sce_ScreamWait15_C05426(uint64_t a0)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr() + 0u, static_cast<uint32_t>(a0));
    return Sce_ScreamSendAndWait_C05448(0x15u, 4, gptr<const void>(frame.addr()));
}

// orig zettai 0x25c468, mugen-1 0x276068, mugen-2 0x25df18, eigou-1 0x282de8, eigou-2 0x2770d8; cluster C05431
// Send 1 word(s) and wait for command 0x19.
int32_t Sce_ScreamWait19_C05431(uint64_t a0)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr() + 0u, static_cast<uint32_t>(a0));
    return Sce_ScreamSendAndWait_C05448(0x19u, 4, gptr<const void>(frame.addr()));
}

// orig zettai 0x25c798, mugen-1 0x276398, mugen-2 0x25e248, eigou-1 0x283118, eigou-2 0x277408; cluster C05446
// Send 1 word(s) and wait for command 0x27.
int32_t Sce_ScreamWait27_C05446(uint64_t a0)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr() + 0u, static_cast<uint32_t>(a0));
    return Sce_ScreamSendAndWait_C05448(0x27u, 4, gptr<const void>(frame.addr()));
}

GA2_END_DISC_NS

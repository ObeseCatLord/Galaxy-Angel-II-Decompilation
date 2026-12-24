#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x25d010, mugen-1 0x276c10, mugen-2 0x25eac0, eigou-1 0x283990, eigou-2 0x277c80; cluster C05463
// Send command 0x2c and wait; payload size 4 bytes.
int32_t Sce_ScreamWait2C_C05463(uint64_t a0)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr(), static_cast<uint32_t>(a0));
    return Sce_ScreamSendAndWait_C05448(0x2cu, 4, ::ga2::gptr<const void>(frame.addr()));
}

// orig zettai 0x25af68, mugen-1 0x274b68, mugen-2 0x25ca18, eigou-1 0x2818e8, eigou-2 0x275bd8; cluster C05376
// Send command 0x1 and wait; payload size 0 bytes.
int32_t Sce_ScreamWait1_C05376()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x1u, 0, ::ga2::gptr<const void>(0u));
}

// orig zettai 0x25af90, mugen-1 0x274b90, mugen-2 0x25ca40, eigou-1 0x281910, eigou-2 0x275c00; cluster C05377
// Send command 0x26 and wait; payload size 0 bytes.
int32_t Sce_ScreamWait26_C05377()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x26u, 0, ::ga2::gptr<const void>(0u));
}

// orig zettai 0x25bbf8, mugen-1 0x2757f8, mugen-2 0x25d6a8, eigou-1 0x282578, eigou-2 0x276868; cluster C05397
// Send command 0x9 and wait; payload size 0 bytes.
int32_t Sce_ScreamWait9_C05397()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x9u, 0, ::ga2::gptr<const void>(0u));
}

// orig zettai 0x25bf60, mugen-1 0x275b60, mugen-2 0x25da10, eigou-1 0x2828e0, eigou-2 0x276bd0; cluster C05410
// Send command 0x3d and wait; payload size 48 bytes.
int32_t Sce_ScreamWait3D_C05410(::ga2::gptr<const void> source)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x3du, 48, source);
}

// orig zettai 0x25c740, mugen-1 0x276340, mugen-2 0x25e1f0, eigou-1 0x2830c0, eigou-2 0x2773b0; cluster C05444
// Send command 0x22 and wait; payload size 0 bytes.
int32_t Sce_ScreamWait22_C05444()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x22u, 0, ::ga2::gptr<const void>(0u));
}

// orig zettai 0x25cf20, mugen-1 0x276b20, mugen-2 0x25e9d0, eigou-1 0x2838a0, eigou-2 0x277b90; cluster C05458
// Send command 0x28 and wait; payload size 0 bytes.
int32_t Sce_ScreamWait28_C05458()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x28u, 0, ::ga2::gptr<const void>(0u));
}

// orig zettai 0x25d0a0, mugen-1 0x276ca0, mugen-2 0x25eb50, eigou-1 0x283a20, eigou-2 0x277d10; cluster C05466
// Send command 0x2f and wait; payload size 0 bytes.
int32_t Sce_ScreamWait2F_C05466()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x2fu, 0, ::ga2::gptr<const void>(0u));
}

// orig zettai 0x25d0f8, mugen-1 0x276cf8, mugen-2 0x25eba8, eigou-1 0x283a78, eigou-2 0x277d68; cluster C05468
// Send command 0x30 and wait; payload size 0 bytes.
int32_t Sce_ScreamWait30_C05468()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamSendAndWait_C05448(0x30u, 0, ::ga2::gptr<const void>(0u));
}

GA2_END_DISC_NS

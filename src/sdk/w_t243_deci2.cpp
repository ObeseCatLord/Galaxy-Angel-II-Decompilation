// t243: libdeci2's wrappers around the Deci2Call kernel call. Each builds the parameter block in its frame and passes the
// function number and the block's address. Names are SDK symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    int32_t deci243(uint32_t number, uint32_t block)
    {
        return Deci2Call(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(number))),
                         static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(block))));
    }
    // frame 0x20: the one parameter word at +0, ra at +0x10
    int32_t deciOneWord243(uint32_t number, uint32_t word)
    {
        ::ga2::GuestFrame frame(0x20u);
        ::ga2::store<uint32_t>(frame.addr(), word);
        w114::save(frame, 0x10u, w114::kRa);
        return deci243(number, frame.addr());
    }
}

// orig zettai 0x0027afa0, mugen-1 0x00296ba0, mugen-2 0x0027ca60, eigou-1 0x002a3920, eigou-2 0x00297c20; cluster C06033
// sceDeci2Close: function 2 with the socket.
int32_t sceDeci2Close(uint32_t socket) { return deciOneWord243(2u, socket); }

// orig zettai 0x0027b020, mugen-1 0x00296c20, mugen-2 0x0027cae0, eigou-1 0x002a39a0, eigou-2 0x00297ca0; cluster C06036
// sceDeci2GrpOpen: function 0x20 with three words, the first cut to a byte. Frame 0x30: words at +0, +4, +8, ra at +0x20.
int32_t sceDeci2GrpOpen(uint32_t unk_a0, uint32_t unk_a1, uint32_t unk_a2)
{
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint32_t>(frame.addr() + 4u, unk_a1);
    ::ga2::store<uint32_t>(frame.addr(), unk_a0 & 0xffu);
    w114::save(frame, 0x20u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 8u, unk_a2);
    return deci243(0x20u, frame.addr());
}

// orig zettai 0x0027b050, mugen-1 0x00296c50, mugen-2 0x0027cb10, eigou-1 0x002a39d0, eigou-2 0x00297cd0; cluster C06037
// sceDeci2GrpClose: function 0x21.
int32_t sceDeci2GrpClose(uint32_t unk_a0) { return deciOneWord243(0x21u, unk_a0); }

// orig zettai 0x0027b118, mugen-1 0x00296d18, mugen-2 0x0027cbd8, eigou-1 0x002a3a98, eigou-2 0x00297d98; cluster C06040
// sceDeci2ExLock: function -8 (the interrupt-safe form of 8).
int32_t sceDeci2ExLock(uint32_t unk_a0) { return deciOneWord243(0xfffffff8u, unk_a0); }

// orig zettai 0x0027b140, mugen-1 0x00296d40, mugen-2 0x0027cc00, eigou-1 0x002a3ac0, eigou-2 0x00297dc0; cluster C06041
// sceDeci2ExUnLock: function -9.
int32_t sceDeci2ExUnLock(uint32_t unk_a0) { return deciOneWord243(0xfffffff7u, unk_a0); }
GA2_END_DISC_NS

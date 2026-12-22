// t171 test support: the packet buffer, pools and words the t171 natives work on, all synthetic.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t171.h"
#include "w_t162_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace t171test
{
    using namespace t162test;
    using ::ga2::gptr;

    constexpr uint32_t kPacket = 0x00600000u, kMem = 0x00620000u, kObj = 0x00640000u, kOther = 0x00660000u;

    // The packet buffer is set and no packet is open (the flip then keeps the buffer).
    inline void openPacket(uint32_t buffer = kPacket) { put32(kData_PacketState_t171 + 4u, buffer); }
    inline uint32_t packetBase() { return get32(kData_PacketState_t171 + 4u); }
    inline bool quad(uint32_t address, uint64_t high, uint64_t low) { return get64(address) == low && get64(address + 8u) == high; }
    inline void putFloat(uint32_t address, float f) { put32(address, floatBitsOf(f)); }
    inline bool isFloat(uint32_t address, float f) { return get32(address) == floatBitsOf(f); }
    inline bool printed(const World &w, const char *s) { return w.out().find(s) != std::string::npos; }
}
GA2_END_DISC_NS

// t219 test support: an open packet, the primitive list and a renderer whose every slot is a stub. The current renderer
// starts as another object, so that AxlPlgSetPlugInID(1) has to switch to the plug-in (and calls its +0x18).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t197_support.h"

#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t219test
{
    using namespace t197test;

    constexpr uint32_t kPlug219 = 0x006a0000u, kOtherPlug219 = 0x006a0800u, kChunk219 = 0x006b0000u;
    // stubs: 0 the plug-in's +0x18, 1 an atomic's render function, 2 every other renderer slot, 3 an object's vtable
    inline void seedRenderer219()
    {
        openPacket();
        put32(kData_PacketState_t171 + 4u, kPacket);
        put32(kData_Obj_Chunks_C04762, kChunk219 + 0x2000u);
        put32(kData_Obj_Chunks_C04762 + 4u, kChunk219);
        put32(kData_Obj_Chunks_C04762 + 8u, 100u);
        put32(kChunk219 + 8u, kChunk219 + 0x1000u);
        put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
        for (const uint32_t object : {kPlug219, kOtherPlug219})
        {
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(object + o, stubAddress(2));
            put32(object + 0x18u, stubAddress(0));
            put32(object + 0x20u, kRoom);
            put32(object + 0x70u, stubAddress(1));
        }
        put32(kPlug219, 1u);
        put32(kOtherPlug219, 0u);
        put32(kData_PlugInTable_t159, kOtherPlug219);
        put32(kData_PlugInTable_t159 + 4u, 1u);
        put32(kData_PlugInTable_t159 + 8u, kPlug219);
        put32(kData_PlugInTable_t159 + 0x4cu, 0u);
    }

    using Calls219 = std::vector<std::pair<unsigned, uint32_t>>;
    inline Calls219 calls219()
    {
        Calls219 out;
        for (const Seen &s : stubs().seen)
            out.emplace_back(s.stub, static_cast<uint32_t>(s.a0));
        return out;
    }
    // the a0 of every call of one stub
    inline std::vector<uint32_t> callsOf219(unsigned stub)
    {
        std::vector<uint32_t> out;
        for (const Seen &s : stubs().seen)
            if (s.stub == stub)
                out.push_back(static_cast<uint32_t>(s.a0));
        return out;
    }
}
GA2_END_DISC_NS

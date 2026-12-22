// t198: what the effect object constructors share (w_t198_effects*.cpp).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t198.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w198fx
{
    namespace vu = ::ga2::vu0;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    inline void copyQuads198(uint32_t to, uint32_t from, uint32_t quads)
    {
        __m128i held[4];
        for (uint32_t i = 0; i < quads; ++i)
            held[i] = ::ga2::load128(from + 0x10u * i);
        for (uint32_t i = 0; i < quads; ++i)
            ::ga2::store128(to + 0x10u * i, held[i]);
    }

    // The object (group 0x82, `handler`), its vtables, the serial counter and `tick` at +0x50, then its draw record
    // (kind 3, everything else zero), kept at +0x60 and added to the list owner. Returns the object.
    inline uint32_t newEffect198(uint32_t handler, uint32_t tick)
    {
        const gptr<void> made = C00059(0x160u);
        const uint32_t obj = made.addr;
        (void)Common_ConstructObjBase_C01461(made, 0x82u, handler, 0u);
        const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t198);
        store<uint32_t>(obj + 8u, kData_Vt_SlgObj8_t198);
        store<uint32_t>(obj + 0x2cu, kData_Vt_SlgObj2c_t198);
        store<uint32_t>(obj + 0x24u, kData_Vt_SlgObj24_t198);
        store<uint32_t>(kData_Word_ObjSerial_t198, serial + 1u);
        store<uint32_t>(obj + 0x50u, tick);
        const uint32_t record = C00059(0x28u).addr;
        store<uint32_t>(record, 3u);
        store<uint32_t>(record + 8u, 0u);
        store<uint32_t>(record + 4u, 0u);
        store<uint32_t>(record + 0xcu, 0u);
        store<uint32_t>(record + 0x1cu, kData_Vt_SlgDrawRec_t198);
        store<uint32_t>(obj + 0x60u, record);
        for (const uint32_t offset : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
            store<uint32_t>(record + offset, 0u);
        const uint32_t owner = load<uint32_t>(kData_Ptr_SlgListOwner_t198);
        C00422(gptr<void>(load<uint32_t>(owner + 4u)), record);
        return obj;
    }

    // the identity matrix at `to`: (0,0,0,1) from vf0 and three rotations of it, rows stored last to first
    inline void identity198(uint32_t to)
    {
        const vu::Vec zero = vu::sub<vu::XYZW>(vu::reg(4), vu::reg(0), vu::reg(0));
        const vu::Vec w = vu::add<vu::W>(zero, zero, vu::reg(0));
        const vu::Vec z = vu::mr32<vu::XYZW>(vu::reg(5), w);
        const vu::Vec y = vu::mr32<vu::XYZW>(vu::reg(6), z);
        const vu::Vec x = vu::mr32<vu::XYZW>(vu::reg(7), y);
        vu::set(4, w);
        vu::set(5, z);
        vu::set(6, y);
        vu::set(7, x);
        vu::sqc2(to + 0x30u, w);
        vu::sqc2(to + 0x20u, z);
        vu::sqc2(to + 0x10u, y);
        vu::sqc2(to, x);
    }
}
GA2_END_DISC_NS

// t208: what the functions of this slice share: per-disc choice, guest words, the register saves of their frames, the task
// object with its draw record, and the model clones.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t208.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace w208
{
    // the value of this disc: zettai, mugen-1, mugen-2, eigou-1, eigou-2 (0 where the function is absent)
    constexpr uint32_t pick(uint32_t zettai, uint32_t mugen1, uint32_t mugen2, uint32_t eigou1, uint32_t eigou2)
    {
        const uint32_t values[5] = {zettai, mugen1, mugen2, eigou1, eigou2};
        return values[GA2_DISC];
    }

    inline uint32_t lw(uint32_t at) { return ::ga2::load<uint32_t>(at); }
    inline void sw(uint32_t at, uint32_t value) { ::ga2::store<uint32_t>(at, value); }
    inline float lf(uint32_t at) { return ::ga2::load<float>(at); }
    inline void sf(uint32_t at, float value) { ::ga2::store<float>(at, value); }
    inline uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    inline ::ga2::gptr<void> ptr(uint32_t address) { return ::ga2::gptr<void>(address); }

    // the unsigned word to float conversion of the original (cvt.s.w, halved and doubled when bit 31 is set)
    inline float toFloat(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value >> 1u) | (value & 1u)));
        return half + half;
    }

    inline float floatOf(uint32_t bits)
    {
        float value;
        std::memcpy(&value, &bits, 4);
        return value;
    }

    // sd $reg, offset($sp) for one guest register, with its value at the call's entry
    inline void saveRegister(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])));
    }
    // s0..s(count-1) (s0..s7, then fp) from `base` on, 8 bytes apart, and ra at `raOffset`
    inline void saveRegisters(const ::ga2::GuestFrame &frame, unsigned count, uint32_t raOffset, uint32_t base = 0u)
    {
        for (unsigned i = 0; i < count; ++i)
            saveRegister(frame, base + 8u * i, i < 8u ? 16u + i : 30u);
        saveRegister(frame, raOffset, 31u);
    }
    // swc1 f20.., 8 bytes apart, from `base` on
    inline void saveFloats(const ::ga2::GuestFrame &frame, unsigned count, uint32_t base)
    {
        for (unsigned i = 0; i < count; ++i)
            sf(frame.addr() + base + 8u * i, ::ga2::g_env.ctx->f[20u + i]);
    }

    // The task object: 0x160 bytes, constructed with its handler, counted, with the three vtables and the destroy
    // callback at +0x50.
    inline uint32_t newObject(uint32_t group, uint32_t handler, uint32_t destroy)
    {
        const uint32_t object = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(ptr(object), group, sx(handler), 0u);
        const uint32_t count = lw(kData_ObjCounter_t208) + 1u;
        sw(object + 8u, kData_ObjVtbl8_t208);
        sw(object + 0x2cu, kData_ObjVtbl2C_t208);
        sw(object + 0x24u, kData_ObjVtbl24_t208);
        sw(kData_ObjCounter_t208, count);
        sw(object + 0x50u, destroy);
        return object;
    }

    // The draw record (0x28 bytes, kind 3), stored at the object's +0x60 and appended to the draw list. Returns it, read
    // again from the object.
    inline uint32_t newRecord(uint32_t object)
    {
        const uint32_t record = C00059(0x28u).addr;
        sw(record, 3u);
        sw(record + 8u, 0u);
        sw(record + 4u, 0u);
        sw(record + 0xcu, 0u);
        sw(record + 0x1cu, kData_RecordVtbl_t208);
        for (const uint32_t at : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
            sw(record + at, 0u);
        sw(object + 0x60u, record);
        C00422(ptr(lw(lw(kData_ListOwner_t208) + 4u)), record);
        return lw(object + 0x60u);
    }
    // the record's callback, its object and the two "on" words
    inline void armRecord(uint32_t record, uint32_t object, uint32_t callback)
    {
        sw(record + 0x18u, 1u);
        sw(record + 0x20u, callback);
        sw(record + 0x10u, 1u);
        sw(record + 0x14u, 0u);
        sw(record + 0x24u, object);
    }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModelTable = 0x728u, kModelPools = 0x734u, kShipSlot = 0x764u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kModelTable = 0x664u, kModelPools = 0x670u, kShipSlot = 0x684u;
#else
    constexpr uint32_t kModelTable = 0x5b4u, kModelPools = 0x5c0u, kShipSlot = 0x624u;
#endif
    // the clone of the model at `entry` of the game's model table
    inline uint32_t cloneModel(uint32_t entry)
    {
        const uint32_t game = lw(kData_GamePtr_t208);
        const uint32_t model = lw(lw(game + kModelTable) + entry);
        return Common_CloneModel_C00641(ptr(game + kModelPools), ptr(model)).addr;
    }
    // the clone at *slot: its animation record (+4) gets time 0 and state 1
    inline void startModel(uint32_t slot)
    {
        Axl_SetFloat_4(ptr(lw(lw(slot) + 4u)), 0.0f);
        Axl_SetWord_0(ptr(lw(lw(slot) + 4u)), 1u);
    }
    // the unit matrix built in vf4..vf7 (vsub, vadd.w, three vmr32): vf4 = the last row
    inline void buildUnitMatrix()
    {
        namespace vu = ::ga2::vu0;
        vu::set(4u, vu::sub<vu::XYZW>(vu::reg(4u), vu::reg(0u), vu::reg(0u)));
        vu::set(4u, vu::add<vu::W>(vu::reg(4u), vu::reg(4u), vu::reg(0u)));
        vu::set(5u, vu::mr32<vu::XYZW>(vu::reg(5u), vu::reg(4u)));
        vu::set(6u, vu::mr32<vu::XYZW>(vu::reg(6u), vu::reg(5u)));
        vu::set(7u, vu::mr32<vu::XYZW>(vu::reg(7u), vu::reg(6u)));
    }
    // sqc2 of the four rows to `at`, vf4 last in memory
    inline void storeUnitMatrix(uint32_t at)
    {
        namespace vu = ::ga2::vu0;
        vu::sqc2(at + 0x30u, vu::reg(4u));
        vu::sqc2(at + 0x20u, vu::reg(5u));
        vu::sqc2(at + 0x10u, vu::reg(6u));
        vu::sqc2(at, vu::reg(7u));
    }
    // four quadwords loaded, then stored
    inline void copyMatrix(uint32_t to, uint32_t from)
    {
        const __m128i a = ::ga2::load128(from), b = ::ga2::load128(from + 0x10u);
        const __m128i c = ::ga2::load128(from + 0x20u), d = ::ga2::load128(from + 0x30u);
        ::ga2::store128(to, a);
        ::ga2::store128(to + 0x10u, b);
        ::ga2::store128(to + 0x20u, c);
        ::ga2::store128(to + 0x30u, d);
    }
} // namespace w208
GA2_END_DISC_NS

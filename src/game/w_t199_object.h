// t199: what the task constructors of this slice share: the register saves of their frames, the object every one of
// them builds first, the draw record linked into the draw list and the model clones.
#pragma once
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace w199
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

    // sd $reg, offset($sp) for one guest register, with its value at the call's entry
    inline void saveRegister(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])));
    }
    // s0..s(count-1) (at most s0..s7, then fp) from `base` on, 8 bytes apart, and ra at `raOffset`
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
        const uint32_t count = lw(kData_ObjCounter_t199) + 1u;
        sw(object + 8u, kData_SlgObjVtbl8_t199);
        sw(object + 0x2cu, kData_SlgObjVtbl2C_t199);
        sw(object + 0x24u, kData_SlgObjVtbl24_t199);
        sw(kData_ObjCounter_t199, count);
        sw(object + 0x50u, destroy);
        return object;
    }

    // The draw record (0x28 bytes, kind 3), stored at the object's +0x60 and appended to the draw list. Returns it.
    inline uint32_t newRecord(uint32_t object)
    {
        const uint32_t record = C00059(0x28u).addr;
        sw(record, 3u);
        sw(record + 8u, 0u);
        sw(record + 4u, 0u);
        sw(record + 0xcu, 0u);
        sw(record + 0x1cu, kData_RecordVtbl_t199);
        sw(object + 0x60u, record);
        for (const uint32_t at : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
            sw(record + at, 0u);
        C00422(ptr(lw(lw(kData_ListOwner_t199) + 4u)), record);
        return lw(object + 0x60u);
    }
    // the record's callback, its object and the two "on" words
    inline void armRecord(uint32_t record, uint32_t object, uint32_t callback)
    {
        sw(record + 0x18u, 1u);
        sw(record + 0x24u, object);
        sw(record + 0x20u, callback);
        sw(record + 0x10u, 1u);
        sw(record + 0x14u, 0u);
    }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModelTable = 0x728u, kModelPools = 0x734u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kModelTable = 0x664u, kModelPools = 0x670u;
#else
    constexpr uint32_t kModelTable = 0x5b4u, kModelPools = 0x5c0u;
#endif
    // the clone of the model at `entry` of the game's model table
    inline uint32_t cloneModel(uint32_t entry)
    {
        const uint32_t game = lw(kData_GamePtr_t199);
        const uint32_t model = lw(lw(game + kModelTable) + entry);
        return Common_CloneModel_C00641(ptr(game + kModelPools), ptr(model)).addr;
    }
    // the clone at *slot: its animation record (+4) gets time 0 and state 1
    inline void startModel(uint32_t slot)
    {
        Axl_SetFloat_4(ptr(lw(lw(slot) + 4u)), 0.0f);
        Axl_SetWord_0(ptr(lw(lw(slot) + 4u)), 1u);
    }

    inline float floatOf(uint32_t bits)
    {
        float value;
        std::memcpy(&value, &bits, 4);
        return value;
    }
    inline void copyQuad(uint32_t to, uint32_t from) { ::ga2::store128(to, ::ga2::load128(from)); }
    // HI of `div value, divisor`; a zero divisor leaves the value and runs into the `break 7`
    inline uint32_t remainder(int32_t value, int32_t divisor, uint32_t breakPc, uint32_t branchPc)
    {
        if (divisor == 0)
        {
            trap::breakAt(breakPc, branchPc);
            return static_cast<uint32_t>(value);
        }
        return divisor == -1 ? 0u : static_cast<uint32_t>(value % divisor);
    }
    // the word at `count` less the truncated product of the record's integer and the owner's rate; returns what is left
    inline int32_t countDown(uint32_t count, uint32_t amount, uint32_t rate)
    {
        const float scaled = static_cast<float>(static_cast<int32_t>(lw(amount))) * lf(rate);
        const uint32_t left = lw(count) - static_cast<uint32_t>(::ga2::cvtWS(scaled));
        sw(count, left);
        return static_cast<int32_t>(left);
    }

    // owner offsets of the mugen and eigou discs
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBusy = 0x398u, kReady = 0x228u, kCount = 0x21cu, kRate = 0x2e0u, kGameValue = 0x4f0u;
#else
    constexpr uint32_t kBusy = 0x378u, kReady = 0x21cu, kCount = 0x210u, kRate = 0x2ccu, kGameValue = 0x450u;
#endif
} // namespace w199
GA2_END_DISC_NS

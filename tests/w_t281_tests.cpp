// t281: synthetic indexed float setters.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t34.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
        using namespace ::t115test;
        constexpr uint32_t self281 = 0x00900000u;
        template <auto Fn>
        void setter281(uint32_t address, uint32_t offset)
        {
            for (bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok) return;
                env.prepare();
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                std::memset(mem(self281), 0, 0x1000u);
                put32(self281 + 0x50u, 3u);
                put32(self281 + 0x54u, 5u);
                put32(self281 + 0x58u, 0xffffffffu);
                put32(self281 + 0x5cu, 5u);
                put32(self281 + offset, 0x11223344u);
                put32(self281 + offset + 4u, 0x55667788u);
                // No active flags: reference update sets the selected index to -1.
                invoke<Fn>(env, guest, address, ::ga2::gptr<void>(self281), 0xffffffffffffffffull, -2.0f);
                GA2T_CHECK(get32(self281 + offset) == 0x11223344u);
                GA2T_CHECK(get32(self281 + offset + 4u) == 0u);
                invoke<Fn>(env, guest, address, ::ga2::gptr<void>(self281), 5u, 3.5f);
                GA2T_CHECK(get32(self281 + offset) == 0x40600000u);
                GA2T_CHECK(get32(self281 + offset + 8u) == 0u);
                invoke<Fn>(env, guest, address, ::ga2::gptr<void>(self281), 0x100000005ull, 8.0f);
                GA2T_CHECK(get32(self281 + offset) == 0x40600000u);
                put32(self281 + 0x50u, 0xffffffffu);
                invoke<Fn>(env, guest, address, ::ga2::gptr<void>(self281), 5u, 7.0f);
                GA2T_CHECK(get32(self281 + offset) == 0x40600000u);
            }
        }
    }
#endif
    namespace
    {
        using ::ga2::gptr;
        constexpr uint32_t root = 0x00920000u, sentinel = 0x0092f000u,
                           system = 0x00800000u, source = 0x00900000u, owner = 0x00901000u,
                           matrix = 0x00902000u, value = 0x00904000u, bank = 0x00906000u;
        void seed281(Env &env)
        {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            t181test::seedDefaultHeap();
            // The task base uses the shared handle table. Give it spare slots and
            // generation words; an empty group vector avoids unrelated tree inserts.
            constexpr uint32_t handles = 0x00930000u, slots = 0x00932000u,
                               tags = 0x00932400u, freeSlots = 0x00932800u;
            std::memset(mem(handles), 0, 0x3000u);
            put32(handles + 4u, slots); put32(handles + 8u, slots);
            put32(handles + 0xcu, slots + 0x400u);
            put32(handles + 0x14u, tags); put32(handles + 0x18u, tags);
            put32(handles + 0x1cu, tags + 0x400u);
            put32(handles + 0x24u, freeSlots); put32(handles + 0x28u, freeSlots);
            put32(handles + 0x2cu, freeSlots + 0x400u);
            put32(kData_Ptr_HandleTables_t105, handles);
            put32(kData_Word_C00090_HandleTable_t131, handles);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            put32(kData_Ptr_DrawRoot_t196, root);
            put32(root + 4u, root + 0x40u); put32(root + 0x6cu, sentinel);
            put32(sentinel, sentinel); put32(sentinel + 4u, sentinel);
            put32(kData_Ptr_GameSystem_t196, system);
            put32(kData_Word_SlgObjCount_t196, 5u);
#if GA2_DISC_IS(MUGEN_1)
            put32(0x2e952cu, bank);
#elif GA2_DISC_IS(EIGOU_1)
            put32(0x2f75dcu, bank);
#elif GA2_DISC_IS(EIGOU_2)
            put32(0x2ea5dcu, bank);
#endif
            put32(kData_Ptr_SceneHolder_t195, root + 0x100u);
            put32(kData_Word_C01905, root + 0x100u);
            put32(root + 0x104u, root + 0x200u);
            put32(root + 0x22cu, sentinel);
            env.prepare();
#if GA2_FAMILY_IS(A)
            // Queueing a task calls the third virtual method through its guest table.
            GA2T_CHECK(env.scope.runtime.registerFunction(kAddr_CTaskBase_vfn_3,
                &::ga2::abi::callin<&CTaskBase_vfn_3,0u>));
            put32(kData_Vtbl_SlgObjA_t196+0x18u,0u);
            put32(kData_Vtbl_SlgObjA_t196+0x1cu,kAddr_CTaskBase_vfn_3);
#endif
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        }
        void checkBase281(uint32_t object, uint32_t group)
        {
            GA2T_CHECK(object >= t181test::kHeapBlock && object < t181test::kHeapBlock + t181test::kHeapSize);
            GA2T_CHECK(get32(object + 0x34u) == group);
            GA2T_CHECK(get32(object + 8u) == kData_Vtbl_SlgObjA_t196);
            const uint32_t record = get32(object + 0x60u);
            GA2T_CHECK(get32(record) == 3u && get32(record + 0x10u) == 1u);
            GA2T_CHECK(get32(record + 0x18u) == 1u && get32(record + 0x24u) == object);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void model281(Env &env)
        {
            constexpr uint32_t desc = 0x00810000u, clump = 0x00811000u, frames = 0x00812000u,
                materials = 0x00813000u, elements = 0x00814000u, atomics = 0x00815000u,
                keys = 0x00816000u, motion = 0x00817000u, objects = 0x00820000u, atoms = 0x00830000u;
            for (bool guest : {false, true})
                for (bool available : {false, true})
                {
                    seed281(env);
                    put32(source + 0x168u, 1u);
                    if (available)
                    {
                        put32(system + 0x5b4u, bank); put32(bank, desc);
                        put32(kData_Word_2cf7a4, 0x21u); put32(kData_Word_2cf78c, 0x31u);
                        AxlFixedMemPool_Init(gptr<void>(system + 0x5c0u), objects, 0x800u, 0x400u);
                        AxlFixedMemPool_Init(gptr<void>(system + 0x5d8u), atoms, 0x2000u, 0x800u);
                        put32(desc + 0xcu, clump); put32(desc + 0x1cu, motion);
                        put32(motion + 0x10u, 0x5f544d41u); put32(motion + 0x14u, 1u);
                        put32(clump + 4u, frames); put32(clump + 8u, 1u);
                        put32(clump + 0x10u, materials); put32(clump + 0x14u, 1u);
                        put32(clump + 0x18u, atomics); put32(clump + 0x1cu, 1u);
                        put32(frames, 1u); put32(frames + 0x1cu, 2u);
                        put32(materials, 0xaa01u); put32(materials + 0x50u, elements + 0x10u);
                        put32(materials + 0x54u, elements + 0x10u); put32(materials + 0x58u, 1u);
                        put32(elements + 0x10u, materials + 0x50u);
                        put32(keys, 1u); put32(keys + 4u, 0xaa01u);
                        put32(atomics + 0x10u, keys); put32(atomics + 0x14u, keys + 4u);
                    }
                    const uint32_t savedF20 = floatBitsOf(env.ctx.f[20]);
                    const uint32_t object = static_cast<uint32_t>(invoke<&Game_CreateModelTask_C06990>(
                        env, guest, kAddr_Game_CreateModelTask_C06990, gptr<void>(source)));
                    GA2T_CHECK(get32(object + 0x34u) == 0x82u);
                    const uint32_t record = get32(object + 0x60u);
                    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == savedF20);
                    GA2T_CHECK((get32(object + 0x64u) != 0u) == available);
                    GA2T_CHECK(get32(record + 4u) == 0u);
                    if (available) {
                        GA2T_CHECK(get32(object + 0x68u) == source && get32(object + 0x6cu) == 6u);
                        checkBase281(object, 0x82u);
                    }
                    GA2T_CHECK(!guest || env.preserved());
                }
        }
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void group281(Env &env)
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t table = 0x2ffd48u, off = 0x780u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t table = 0x30e2a8u, off = 0x870u;
#else
            constexpr uint32_t table = 0x301178u, off = 0x780u;
#endif
            for (bool guest : {false, true})
                for (uint64_t flag : {0ull, 1ull})
                {
                    seed281(env);
                    put32(table, flag ? 1u : 0u);
                    put32(value + 0x16cu,
#if GA2_DISC_IS(EIGOU_1)
                          0x14u
#else
                          0xau
#endif
                    );
                    put32(value + 0x6e0u, floatBitsOf(2.0f));
                    put32(value + 0x7c0u, floatBitsOf(2.0f));
                    put32(owner + 0x20u, floatBitsOf(3.0f));
                    for (uint32_t i = 0; i < 16u; ++i) put32(source + off + i * 4u, 0x3f800000u + i);
                    const uint32_t object = static_cast<uint32_t>(invoke<&Game_CreateGroupEffect_C02373>(
                        env, guest, kAddr_Game_CreateGroupEffect_C02373, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f,
                        gptr<void>(owner), gptr<void>(source), value, flag));
                    checkBase281(object, 0x8fu);
                    GA2T_CHECK(get32(object + 0x64u) == owner && get32(object + 0xf0u) == source);
                    GA2T_CHECK(get32(object + 0x70u) == floatBitsOf(1.f) && get32(object + 0xd8u) == floatBitsOf(6.f));
                    GA2T_CHECK(get32(object + 0xe8u) == floatBitsOf(3.f));
                    for (uint32_t i = 0; i < 12u; ++i) GA2T_CHECK(get32(object + 0x80u + 4u * i) == 0x3f800000u + i);
                    for (uint32_t i = 0; i < 4u; ++i)
                        GA2T_CHECK(get32(object + 0xb0u + 4u * i) == floatBitsOf(i == 3u ? 1.f : float(i + 1u)));
                    GA2T_CHECK((get32(object + 0x110u) != 0u) == (flag != 0u));
                    if (flag) for (uint32_t i = 0; i < 3u; ++i) GA2T_CHECK(get32(object + 0x104u + 4u * i) == 0u);
                    GA2T_CHECK(!guest || env.preserved());
                }
        }
        void effect281(Env &env)
        {
            for (bool guest : {false, true})
              for (int32_t flag : {0, 1})
            {
                seed281(env);
                put32(source + 8u, matrix);
                put32(source + 0x2cu, 4u); put32(source + 0xbcu, 3u);
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t ownerWord = 0x21cu, ownerScale = 0x2e0u;
#else
                constexpr uint32_t ownerWord = 0x210u, ownerScale = 0x2ccu;
#endif
                put32(owner + ownerWord, 20u);
                put32(owner + ownerScale, floatBitsOf(2.f));
                put32(source + 0x58u, 0x48u);
                put32(source + 0x5cu, owner);
                for (uint32_t i = 0; i < 16u; ++i) put32(matrix + 4u * i, 0x3f800000u + i);
                const uint32_t object = static_cast<uint32_t>(invoke<&Game_CreateEffectTask_C03088>(
                    env, guest, kAddr_Game_CreateEffectTask_C03088, gptr<void>(owner), 17u, gptr<void>(source),
                    gptr<void>(matrix), gptr<void>(0x1234u), flag));
                checkBase281(object, 0x8du);
                const uint32_t effect = get32(object + 0xb4u);
                GA2T_CHECK(effect != 0u && get32(object + 0xb0u) != 0u);
                GA2T_CHECK(get32(effect + 0x30u) == source);
                GA2T_CHECK(get32(effect + 0x2cu) == 17u);
                GA2T_CHECK(get32(effect + 0x58u) == static_cast<uint32_t>(flag));
                GA2T_CHECK(get32(owner + ownerWord) == (flag ? 17u : 12u));
                for (uint32_t i = 0; i < 16u; ++i) GA2T_CHECK(get32(object + 0x70u + 4u * i) == 0x3f800000u + i);
                GA2T_CHECK(!guest || env.preserved());
            }
        }
#endif
#if GA2_DISC_IS(EIGOU_1)
        void step281(Env &env)
        {
            for (bool guest : {false, true})
            {
                seed281(env);
                put32(source + 0xb84u, 0x00000101u);
                put32(source + 0xb88u, floatBitsOf(0.25f));
                invoke<&Game_StepGroupEffect_C01684>(env, guest, kAddr_Game_StepGroupEffect_C01684, 0.25f, gptr<void>(source));
                GA2T_CHECK(get32(source + 0xb88u) == floatBitsOf(0.25f)); // no unit
                put32(system + 0x178u + 4u, owner); put32(owner + 0x170u, 0x3du);
                invoke<&Game_StepGroupEffect_C01684>(env, guest, kAddr_Game_StepGroupEffect_C01684, 0.25f, gptr<void>(source));
                GA2T_CHECK(get32(source + 0xb88u) == floatBitsOf(0.5f));
                put32(source + 0xd90u, 4u);
                invoke<&Game_StepGroupEffect_C01684>(env, guest, kAddr_Game_StepGroupEffect_C01684, 0.25f, gptr<void>(source));
                GA2T_CHECK(get32(source + 0xb88u) == floatBitsOf(0.5f));
                GA2T_CHECK(!guest || env.preserved());
            }
        }
#endif
    }
    int runW281()
    {
        const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        setter281<&Game_SetGroupFloatCC_C01492>(kAddr_Game_SetGroupFloatCC_C01492, 0xccu);
        setter281<&Game_SetGroupFloatF4_C01493>(kAddr_Game_SetGroupFloatF4_C01493, 0xf4u);
        setter281<&Game_SetGroupFloat11C_C01494>(kAddr_Game_SetGroupFloat11C_C01494, 0x11cu);
#endif
        Env env;
        GA2T_CHECK(env.ok);
        if (env.ok) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            model281(env);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            group281(env);
            effect281(env);
#endif
#if GA2_DISC_IS(EIGOU_1)
            step281(env);
#endif
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW281);
}
GA2_END_DISC_NS

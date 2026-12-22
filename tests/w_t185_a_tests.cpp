// t185: the task base class (C00086 / C00088), C00578, C00890, C00646, C00287, C00448, C02036 and C03358.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/vu0.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t185test;

    namespace
    {
        constexpr uint32_t kObj = 0x00600000u, kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u,
                           kFree = 0x00702200u, kBigHeap = 0x00a00000u;
        constexpr uint32_t kList3 = kPool + 0x30u + 3u * 12u;

        void seedHandleTables()
        {
            std::memset(mem(kPool), 0, 0x4000u);
            put32(kPool + 4u, kSlots);
            put32(kPool + 8u, kSlots + 0x10u);
            put32(kPool + 0x14u, kTags);
            put32(kPool + 0x18u, kTags + 0x10u);
            put32(kPool + 0x20u, kFree);
            put32(kPool + 0x24u, kFree);
            put32(kPool + 0x28u, kFree + 0x10u);
            put32(kPool + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
        }

        void checkConstructed(uint32_t self, uint32_t group)
        {
            GA2T_CHECK(get32(self + 8u) == kData_Vtbl_TaskBase_t185);
            GA2T_CHECK(get32(self + 0x24u) == kData_Vtbl_TaskBaseSecond_t185);
            GA2T_CHECK(get32(self + 0x2cu) == kData_Vtbl_TaskBaseThird_t185);
            for (const uint32_t o : {0x0u, 0x4u, 0xcu, 0x10u, 0x14u, 0x18u, 0x28u, 0x3cu, 0x40u, 0x44u}) // +0x1c / +0x20: list links
                GA2T_CHECK(get32(self + o) == 0u);
            GA2T_CHECK(get32(self + 0x34u) == group);
            GA2T_CHECK(allBytes(self + 0x38u, 4u, 0xc3u) && allBytes(self + 0x48u, 8u, 0xc3u));
        }
    }

    int runW185TaskBase()
    {
        const int before = counters().failures;
        EnvGuard guard;
        { // construct two into an existing table, then destroy them
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            seedHandleTables();
            const uint32_t a = kObj, b = kObj + 0x100u;
            std::memset(mem(a), 0xc3, 0x200u);
            const uint32_t ha = Common_ConstructTaskBase_C00086(gptr<void>(a), 3u, 0u);
            checkConstructed(a, 3u);
            GA2T_CHECK(get32(a + 0x30u) == ha && ha != 0x0badc0deu);
            const uint32_t hb = Common_ConstructTaskBase_C00086(gptr<void>(b), 3u, 0x100000000ull); // whole register: front
            GA2T_CHECK(get32(b + 0x30u) == hb && hb != ha);
            GA2T_CHECK(get32(kList3) == b + 0x1cu && get32(kList3 + 4u) == a + 0x1cu && get32(kList3 + 8u) == 2u);
            GA2T_CHECK(env.preserved());

            const uint64_t got = CTaskBase_vfn_1(gptr<void>(a), 2u); // bit 0 clear: not released
            GA2T_CHECK(got == sext32(kData_Vtbl_TaskBaseRoot_t185));
            GA2T_CHECK(get32(a + 8u) == kData_Vtbl_TaskBaseRoot_t185 && get32(a + 0x24u) == kData_Vtbl_TaskBaseSecond_t185);
            GA2T_CHECK(get32(kList3) == b + 0x1cu && get32(kList3 + 4u) == b + 0x1cu && get32(kList3 + 8u) == 1u);
        }

        { // the table is made on first use
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            seedHeap(kData_Heap_C00077, kBigHeap, 0x40000u);
            seedHeap(kData_Heap_t181, kBigHeap, 0x40000u);
            put32(kData_Ptr_HandleTables_t105, 0u);
            std::memset(mem(kObj), 0xc3, 0x100u);
            const uint32_t h = Common_ConstructTaskBase_C00086(gptr<void>(kObj), 2u, 1u);
            const uint32_t tables = get32(kData_Ptr_HandleTables_t105);
            GA2T_CHECK(tables >= kBigHeap && tables < kBigHeap + 0x40000u);
            GA2T_CHECK(get32(kObj + 0x30u) == h && h != get32(kData_Word_NoSlotHandle_t175));
            GA2T_CHECK(get32(tables + 0x30u + 2u * 12u) == kObj + 0x1cu);
            // destroyed with the word cleared again: a new table is made, the old handle names nothing in it
            put32(kData_Ptr_HandleTables_t105, 0u);
            CTaskBase_vfn_1(gptr<void>(kObj), 0u);
            const uint32_t second = get32(kData_Ptr_HandleTables_t105);
            GA2T_CHECK(second != 0u && second != tables);
            GA2T_CHECK(get32(tables + 0x30u + 2u * 12u) == kObj + 0x1cu);
        }

        // children, parent and release; no handle
        for (unsigned position = 0; position < 3u; ++position)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            seedHandleTables();
            put32(kData_Ptr_HandleTables_t105, 0u);
            seedHeap(kData_Heap_t181, kBigHeap, 0x1000u);
            const uint32_t usedBefore = get32(kData_Heap_t181 + 0x34u);
            const uint32_t self = t181test::heapTake(0x50u), parent = kObj + 0x1000u;
            const uint32_t c0 = kObj + 0x100u, c1 = kObj + 0x200u, c2 = kObj + 0x300u, x = kObj + 0x400u, y = kObj + 0x500u;
            const uint32_t usedWith = get32(kData_Heap_t181 + 0x34u);
            GA2T_CHECK(usedWith != usedBefore);
            const auto chain = [](uint32_t list, std::initializer_list<uint32_t> nodes) {
                std::vector<uint32_t> v(nodes);
                put32(list, v.empty() ? 0u : v.front());
                put32(list + 4u, v.empty() ? 0u : v.back());
                put32(list + 8u, static_cast<uint32_t>(v.size()));
                for (size_t i = 0; i < v.size(); ++i)
                {
                    put32(v[i], i + 1u < v.size() ? v[i + 1u] : 0u);
                    put32(v[i] + 4u, i > 0u ? v[i - 1u] : 0u);
                }
            };
            std::memset(mem(self), 0, 0x50u);
            chain(self + 0x10u, {c0, c1, c2});
            put32(c0 + 0xcu, self);
            put32(c1 + 0xcu, 0x123u); // another owner: stays
            put32(c2 + 0xcu, self);
            if (position == 0u)
                chain(parent + 0x10u, {self, x, y});
            else if (position == 1u)
                chain(parent + 0x10u, {x, self, y});
            else
                chain(parent + 0x10u, {x, y, self});
            put32(self + 0xcu, parent);
            put32(self + 0x30u, 0x0badc0deu);
            CTaskBase_vfn_1(gptr<void>(self), position == 2u ? 0u : 1u);
            GA2T_CHECK(get32(c0 + 0xcu) == 0u && get32(c2 + 0xcu) == 0u && get32(c1 + 0xcu) == 0x123u);
            GA2T_CHECK(get32(c0) == 0u && get32(c0 + 4u) == 0u && get32(c2) == 0u && get32(c2 + 4u) == 0u);
            GA2T_CHECK(get32(c1) == 0u && get32(c1 + 4u) == 0u);
            GA2T_CHECK(get32(parent + 0x10u) == x && get32(parent + 0x14u) == y && get32(parent + 0x18u) == 2u);
            GA2T_CHECK(get32(x) == y && get32(x + 4u) == 0u && get32(y) == 0u && get32(y + 4u) == x);
            GA2T_CHECK(get32(kData_Ptr_HandleTables_t105) == 0u); // no handle: no table
            GA2T_CHECK(get32(kData_Heap_t181 + 0x34u) == (position == 2u ? usedWith : usedBefore));
            if (position == 2u)
            {
                GA2T_CHECK(get32(self + 0xcu) == 0u && get32(self) == 0u && get32(self + 4u) == 0u);
                GA2T_CHECK(get32(self + 0x10u) == c1 && get32(self + 0x14u) == c1 && get32(self + 0x18u) == 1u);
            }
            GA2T_CHECK(env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185TaskBase);

    int runW185SmallCommon()
    {
        const int before = counters().failures;
        EnvGuard guard;
        // C00578: the unflagged CG node goes back to its pool, the object to the heap only with bit 0
        for (uint32_t flags : {0u, 1u, 3u, 2u})
        {
            t181test::Fixture f;
            GA2T_CHECK(f.env.ok);
            const uint32_t used = t181test::heapUsed();
            const uint32_t list = t181test::heapTake(0x20u);
            const uint32_t with = t181test::heapUsed();
            const uint32_t node = t181test::cgNode(1u);
            put32(list, node);
            put32(list + 4u, node);
            put32(node, list);
            put32(node + 4u, list);
            put32(node + 0x10u, 0u);
            Common_DeleteCgNodeList_C00578(gptr<void>(list), flags);
            GA2T_CHECK(t181test::freedCg() == std::vector<uint32_t>{node});
            GA2T_CHECK(t181test::heapUsed() == ((flags & 1u) != 0u ? used : with));
        }
        // C00890
        for (const bool held : {false, true})
        {
            t181test::Fixture f;
            GA2T_CHECK(f.env.ok);
            put32(kData_Ptr_2badf0_t119, held ? 0x00654320u : 0u);
            std::memset(mem(kData_Mat_Identity_C00851), 0x55, 0x40u);
            const uint32_t used = t181test::heapUsed();
            const uint32_t got = Common_GetScreamBank_C00890().addr;
            if (held)
            {
                GA2T_CHECK(got == 0x00654320u && t181test::heapUsed() == used);
                GA2T_CHECK(get32(kData_Mat_Identity_C00851) == 0x55555555u);
            }
            else
            {
                GA2T_CHECK(got != 0u && get32(kData_Ptr_2badf0_t119) == got && t181test::heapUsed() > used + 0x1830u);
                GA2T_CHECK(get32(got + 0x10u) == 0xffu && get32(got + 0x14u) == 0xffffffe0u);
                GA2T_CHECK(get32(got + 0x18u) == 0xfffffffcu && get32(got + 0x1cu) == 0xffffffffu);
                GA2T_CHECK(get32(got + 0x182cu) == 0x200u && get32(got + 0xcu) == 0x43a50000u);
            }
            GA2T_CHECK(f.env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185SmallCommon);

    int runW185ClumpParts()
    {
        const int before = counters().failures;
        EnvGuard guard;
        constexpr uint32_t kSelf = 0x00610000u, kRecordMemory = 0x00620000u, kClumpMemory = 0x00630000u,
                           kElements = 0x00640000u, kTextures = 0x00650000u, kHeader = 0x00660000u;
        for (const int32_t size : {0x20, 0x21, -0x20})
            for (const uint32_t parts : {0u, 2u})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return 1;
                env.prepare();
                AxlFixedMemPool_Init(gptr<void>(kSelf), kClumpMemory, 0x100, 0x40);
                AxlFixedMemPool_Init(gptr<void>(kSelf + 0x18u), kRecordMemory, 0x800, 0x400);
                const uint32_t clump = AxlFixedMemPool_Alloc(gptr<void>(kSelf)).addr;
                const uint32_t first = AxlFixedMemPool_Alloc(gptr<void>(kSelf + 0x18u)).addr;
                const uint32_t second = AxlFixedMemPool_Alloc(gptr<void>(kSelf + 0x18u)).addr;
                put32(clump, kHeader);
                put32(clump + 8u, first);
                put32(kHeader + 0x14u, parts);
                put32(kData_Word_2cf78c, static_cast<uint32_t>(size));
                put32(first + 0x18u, second);
                put32(second + 0x18u, 0u);
                // the list of a record: at record + 16 * ((size + 15) / 16) + 0xe0
                const uint32_t offset = size == 0x20 ? 0x100u : size == 0x21 ? 0x110u : 0xd0u;
                const uint32_t lists[2]{first + offset, second + offset};
                for (uint32_t r = 0; r < 2u; ++r)
                {
                    const uint32_t head = lists[r] + 0x50u;
                    const uint32_t a = kElements + 0x40u * (2u * r), b = a + 0x40u;
                    put32(head, a + 0x10u);
                    put32(a + 0x10u, b + 0x10u);
                    put32(b + 0x10u, head);
                    put32(lists[r] + 0x58u, 2u);
                    put32(a, kTextures + 0x40u * r);
                    put32(b, 0u); // no texture
                    put32(kTextures + 0x40u * r + 0x18u, 3u);
                }
                const uint32_t clumpFree = get32(kSelf + 0xcu), recordFree = get32(kSelf + 0x24u);
                Common_ReleaseClumpParts_C00646(gptr<void>(kSelf), gptr<void>(clump));
                for (uint32_t r = 0; r < 2u; ++r)
                    GA2T_CHECK(get32(kTextures + 0x40u * r + 0x18u) == (parts != 0u ? 2u : 3u));
                GA2T_CHECK(get32(kSelf + 0x24u) == recordFree + 2u && get32(kSelf + 0x28u) == second);
                GA2T_CHECK(get32(second) == first);
                GA2T_CHECK(get32(kSelf + 0xcu) == clumpFree + 1u && get32(kSelf + 0x10u) == clump);
                GA2T_CHECK(env.preserved());
                Common_ReleaseClumpParts_C00646(gptr<void>(kSelf), gptr<void>(0u));
                GA2T_CHECK(get32(kSelf + 0xcu) == clumpFree + 1u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185ClumpParts);

    int runW185Wrappers()
    {
        const int before = counters().failures;
        EnvGuard guard;
        // C00287
        for (const uint32_t refs : {2u, 1u})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            constexpr uint32_t kTexture = 0x00650000u;
            put32(kData_Word_FontRefs_t173, refs);
            put32(kData_Word_FontTexture_t173, kTexture);
            put32(kData_Word_FontBlock_t173, 0x1fu);
            put32(kTexture + 0x18u, 3u);
            const uint32_t table = kData_BlockTable_7f96e8;
            put16x(table + 0x2004u, 0u);
            put16x(table + 0x2008u, 1u);
            put32(table + 4u, 4u);
            put16x(table + 0xau, 1u);
            const int32_t got = Common_ReleaseFontTexture_C00287();
            const bool last = refs == 1u;
            GA2T_CHECK(got == (last ? -1 : 1));
            GA2T_CHECK(get32(kData_Word_FontRefs_t173) == refs - 1u);
            GA2T_CHECK(get32(kTexture + 0x18u) == (last ? 2u : 3u));
            GA2T_CHECK(get32(table + 4u) == (last ? 0u : 4u) && get16x(table + 0x2008u) == (last ? 0u : 1u));
            GA2T_CHECK(get32(kData_Word_FontBlock_t173) == (last ? 0xffffffffu : 0x1fu));
            GA2T_CHECK(env.preserved());
        }
        // C02036: the same motion as C02037 called with the unit vector made here
        {
            constexpr uint32_t kShip = 0x00600000u, kTarget = 0x00600400u, kUnit = 0x00600500u;
            const auto seed = [] {
                std::memset(mem(kShip), 0, 0x200u);
                putF(kShip + 0xa0u, 1.0f);
                putF(kShip + 0xa4u, 2.0f);
                putF(kShip + 0xa8u, 3.0f);
                putF(kShip + 0xc4u, 1.0f); // direction (0, 1, 0)
                putF(kShip + 0xf0u, 1.0f);
                putF(kTarget, 4.0f); // difference (3, 4, 0)
                putF(kTarget + 4u, 6.0f);
                putF(kTarget + 8u, 3.0f);
                putF(kTarget + 0xcu, 77.0f);
                const float q = 1.0f / 5.0f;
                putF(kUnit, 3.0f * q);
                putF(kUnit + 4u, 4.0f * q);
                putF(kUnit + 8u, 0.0f * q);
                putF(kUnit + 0xcu, 0.0f);
            };
            std::vector<uint8_t> expected;
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return 1;
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                seed();
                Game_SteerAndAdvance_C02037(gptr<void>(kShip), gptr<float>(kUnit), 0.5f, 10.0f, 20.0f, 2.0f, 0.9f, 0.1f, 1.0f);
                expected.assign(mem(kShip), mem(kShip) + 0x200u);
            }
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            seed();
            Game_SteerToPoint_C02036(gptr<void>(kShip), gptr<float>(kTarget), 0.5f, 10.0f, 20.0f, 2.0f, 0.9f, 0.1f, 1.0f);
            GA2T_CHECK(std::memcmp(mem(kShip), expected.data(), expected.size()) == 0);
            GA2T_CHECK(getF(kShip + 0xf0u) == 2.0f && getF(kShip + 0xa0u) != 1.0f);
            GA2T_CHECK(env.preserved());
        }
        // C03358
        for (const uint32_t flags : {0u, 1u, 3u})
        {
            t181test::Fixture f;
            GA2T_CHECK(f.env.ok);
            const uint32_t used = t181test::heapUsed();
            const uint32_t self = t181test::heapTake(0x70u);
            const uint32_t with = t181test::heapUsed();
            std::memset(mem(self), 0, 0x70u);
            put32(self + 0x5cu, 0x11u);
            put32(self + 0x64u, 0x22u);
            Game_DeleteBgModel_C03358(gptr<void>(self), flags);
            GA2T_CHECK(t181test::heapUsed() == ((flags & 1u) != 0u ? used : with));
            if (flags == 0u)
                GA2T_CHECK(get32(self + 0x5cu) == 0u && get32(self + 0x64u) == 0u);
            GA2T_CHECK(f.env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185Wrappers);

    int runW185ApplyViewObject()
    {
        const int before = counters().failures;
        EnvGuard guard;
        constexpr uint32_t kView = 0x00600000u, kTable = 0x00600400u;
        for (const int32_t adjust : {0, -0x20, 0x30})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            std::memset(mem(kView), 0, 0x200u);
            for (uint32_t o = 0xa4u; o <= 0xc4u; o += 4u)
                putF(kView + o, 1.0f + static_cast<float>(o));
            put32(kView + 0xc8u, kTable);
            put16x(kTable + 0x18u, static_cast<uint32_t>(adjust));
            put32(kTable + 0x1cu, stubAddress(0));
            // the virtual function writes the matrix: it has to be read afterwards
            stubs().effect = [](unsigned, R5900Context *) {
                for (uint32_t i = 0; i < 16u; ++i)
                    putF(kView + 0x20u + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
                putF(kView + 0x50u, 1.0f);
                putF(kView + 0x54u, 2.0f);
                putF(kView + 0x58u, 3.0f);
            };
            Common_ApplyViewObject_C00448(gptr<void>(kView));
            GA2T_CHECK(stubs().seen.size() == 1u &&
                       static_cast<uint32_t>(stubs().seen[0].a0) == kView + static_cast<uint32_t>(adjust));
            const uint32_t state = kData_Obj_MatrixState_t180;
            GA2T_CHECK(std::memcmp(mem(state + 0x50u), mem(kView + 0x20u), 0x40u) == 0);
            GA2T_CHECK(getF(state + 0x230u) == -1.0f && getF(state + 0x234u) == -2.0f && getF(state + 0x238u) == -3.0f &&
                       getF(state + 0x23cu) == 1.0f);
            GA2T_CHECK(env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185ApplyViewObject);
} // namespace tests
GA2_END_DISC_NS

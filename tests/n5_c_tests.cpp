// Art-free tests of the N5 group C natives (compiled once per disc). Every function runs on synthetic guest memory and is compared
// with hand-computed effects or an independently written model (a string model for the text parser and the path builder, a
// vector model for the VIF packets, double arithmetic for the float conversion, a plain bit formula for the texture entry). The
// real check against the original code is the lockstep harness.
// Game_IsSlotNotKind4WithBit8 (C04144) calls Cg_TestKind4Bit8 (group B, n5b_misc.cpp, cluster C00596): its test runs when
// GA2_N5C_C00596_NATIVE is defined.
#define GA2_N5C_C00596_NATIVE 1 // Cg_TestKind4Bit8 (group B, n5b_misc.cpp) is native
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/fpu.h"
#include "test_support.h"

#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using namespace ::ga2test;

        constexpr uint32_t kA = 0x00800000u;
        constexpr uint32_t kB = 0x00900000u;
        constexpr uint32_t kC = 0x00a00000u;
        constexpr uint32_t kD = 0x00b00000u;

        uint32_t rd32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        void wr32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
        uint16_t rd16(uint32_t a) { return ::ga2::load<uint16_t>(a); }
        uint8_t rd8(uint32_t a) { return ::ga2::load<uint8_t>(a); }
        void wr8(uint32_t a, uint8_t v) { ::ga2::store<uint8_t>(a, v); }
        float rdf(uint32_t a) { return ::ga2::load<float>(a); }
        void wrf(uint32_t a, float v) { ::ga2::store<float>(a, v); }
        uint64_t rd64(uint32_t a)
        {
            uint64_t v;
            std::memcpy(&v, mem(a), 8);
            return v;
        }
        void wr64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        gptr<void> gp(uint32_t a) { return gptr<void>(a); }
        uint32_t bits(float f)
        {
            uint32_t u;
            std::memcpy(&u, &f, 4);
            return u;
        }
        float fromBits(uint32_t u)
        {
            float f;
            std::memcpy(&f, &u, 4);
            return f;
        }

        // ------------------------------------------------------------------------------------------------ accessors

        void testAccessors()
        {
            const uint32_t s = kA;
            std::memset(mem(s), 0, 0x2000);

            // CLODModel / CEnemyUnitModel vtable slot 13
            wr32(s + 4, 0x00123400u);
            GA2T_CHECK(CLODModel_GetAddrD4(gp(s)).addr == 0x001234d4u);
            wr32(s + 0x14, kC);
            wr32(kC + 8, 0x00456000u);
            GA2T_CHECK(CEnemyUnitModel_GetAddrD4(gp(s)).addr == 0x004560d4u);

            // Game_IsBit4ClearOrWord4CZero: 0 only when bit 4 of +0x48 is set and +0x4c is not zero
            for (uint32_t bit4 = 0; bit4 < 2; ++bit4)
                for (uint32_t w4c = 0; w4c < 3; ++w4c)
                {
                    wr32(s + 0x48, 0xffffffefu | (bit4 << 4));
                    wr32(s + 0x4c, w4c == 2 ? 0x80000000u : w4c);
                    GA2T_CHECK(Game_IsBit4ClearOrWord4CZero(gp(s)) == ((bit4 == 1 && w4c != 0) ? 0u : 1u));
                }
            wr32(s + 0x48, 0x10u);
            wr32(s + 0x4c, 0);
            GA2T_CHECK(Game_IsBit4ClearOrWord4CZero(gp(s)) == 1u);
            wr32(s + 0x48, 0u);
            wr32(s + 0x4c, 5);
            GA2T_CHECK(Game_IsBit4ClearOrWord4CZero(gp(s)) == 1u);

            for (uint32_t bit = 0; bit < 32; ++bit)
            {
                wr32(s + 0x48, 1u << bit);
                GA2T_CHECK(Game_GetBit8OfWord48(gp(s)) == (bit == 8 ? 1u : 0u));
            }
            wr32(s + 0x48, 0xfffffeffu);
            GA2T_CHECK(Game_GetBit8OfWord48(gp(s)) == 0u);
            wr32(s + 0x48, 0x80000100u);
            GA2T_CHECK(Game_GetBit8OfWord48(gp(s)) == 1u);

            // Game_LastEntryHighByteIs80
            wr32(s + 0x1c08, 0);
            GA2T_CHECK(Game_LastEntryHighByteIs80(gp(s)) == 1u);
            wr32(s + 0x1c08, 0xfffffff0u);
            GA2T_CHECK(Game_LastEntryHighByteIs80(gp(s)) == 1u);
            wr32(s + 0x1c08, 1);
            wr32(s + 4, 0x80123456u);
            GA2T_CHECK(Game_LastEntryHighByteIs80(gp(s)) == 1u);
            wr32(s + 4, 0x81123456u);
            GA2T_CHECK(Game_LastEntryHighByteIs80(gp(s)) == 0u);
            wr32(s + 4, 0x00ffffffu);
            GA2T_CHECK(Game_LastEntryHighByteIs80(gp(s)) == 0u);
            wr32(s + 4, 0xc0000000u);
            GA2T_CHECK(Game_LastEntryHighByteIs80(gp(s)) == 0u);
            wr32(s + 0x1c08, 3);
            wr32(s + 4, 0x80000000u); // not the last entry any more
            wr32(s + 0x14, 0x80ffffffu);
            GA2T_CHECK(Game_LastEntryHighByteIs80(gp(s)) == 1u);
            wr32(s + 0x14, 0x7f000000u);
            GA2T_CHECK(Game_LastEntryHighByteIs80(gp(s)) == 0u);

            // plain word getters
            wr32(s + 0x8c, 0x8c8c8c8cu);
            wr32(s + 0x164, 0x16416416u);
            wr32(s + 0x170, 0xf1701701u);
            wr32(s + 0x90, 0x90909090u);
            GA2T_CHECK(Game_GetWord8C(gp(s)) == 0x8c8c8c8cu);
            GA2T_CHECK(Game_GetWord164(gp(s)) == 0x16416416u);
            GA2T_CHECK(Game_GetWord170(gp(s)) == 0xf1701701u);
            GA2T_CHECK(Game_GetWord90(gp(s)) == 0x90909090u);

            // float setters and getters
            Game_SetFloat6CToOne(gp(s));
            GA2T_CHECK(rd32(s + 0x6c) == 0x3f800000u);
            Game_SetFloat70FromInt(gp(s), 7);
            GA2T_CHECK(rdf(s + 0x70) == 7.0f);
            Game_SetFloat70FromInt(gp(s), -123456);
            GA2T_CHECK(rdf(s + 0x70) == -123456.0f);
            Game_SetFloat70FromInt(gp(s), 0x01000001);
            GA2T_CHECK(rdf(s + 0x70) == static_cast<float>(0x01000001));
            Game_SetFloat68(gp(s), 3.25f);
            GA2T_CHECK(rd32(s + 0x68) == bits(3.25f));
            GA2T_CHECK(Game_GetFloat68(gp(s)) == 3.25f);
            wr32(s + 0x68, 0x7fc00001u);
            GA2T_CHECK(bits(Game_GetFloat68(gp(s))) == 0x7fc00001u);

            Game_SetWord84(gp(s), 0xcafef00du);
            GA2T_CHECK(rd32(s + 0x84) == 0xcafef00du);
            Game_SetWord94(gp(s), 0x12345678u);
            GA2T_CHECK(rd32(s + 0x94) == 0x12345678u);
            wr32(s + 0x88, 0);
            wr32(s + 0x8c, 0);
            wr32(s + 0x90, 0x55555555u);
            Game_SetFloats88And8C(gp(s), 1.5f, -2.5f);
            GA2T_CHECK(rdf(s + 0x88) == 1.5f && rdf(s + 0x8c) == -2.5f && rd32(s + 0x90) == 0x55555555u);

            // Game_SetFloat1C18IfNotNegative
            wr32(s + 0x1c18, 0x11111111u);
            Game_SetFloat1C18IfNotNegative(gp(s), -1.0f);
            GA2T_CHECK(rd32(s + 0x1c18) == 0x11111111u);
            Game_SetFloat1C18IfNotNegative(gp(s), 4.5f);
            GA2T_CHECK(rdf(s + 0x1c18) == 4.5f);
            Game_SetFloat1C18IfNotNegative(gp(s), -0.0f);
            GA2T_CHECK(rd32(s + 0x1c18) == 0x80000000u);
            Game_SetFloat1C18IfNotNegative(gp(s), -3.0f);
            GA2T_CHECK(rd32(s + 0x1c18) == 0x80000000u);
            Game_SetFloat1C18IfNotNegative(gp(s), fromBits(0x7fc00000u));
            GA2T_CHECK(rd32(s + 0x1c18) == 0x7fc00000u);
            Game_SetFloat1C18IfNotNegative(gp(s), 0.0f);
            GA2T_CHECK(rd32(s + 0x1c18) == 0u);

            // Game_Word0CSetAndFloat18Below14
            wr32(s + 0xc, 0);
            wrf(s + 0x14, 5.0f);
            wrf(s + 0x18, 1.0f);
            GA2T_CHECK(Game_Word0CSetAndFloat18Below14(gp(s)) == 0u);
            wr32(s + 0xc, 0x80000000u);
            GA2T_CHECK(Game_Word0CSetAndFloat18Below14(gp(s)) == 1u);
            wrf(s + 0x18, 5.0f);
            GA2T_CHECK(Game_Word0CSetAndFloat18Below14(gp(s)) == 0u);
            wrf(s + 0x18, 6.0f);
            GA2T_CHECK(Game_Word0CSetAndFloat18Below14(gp(s)) == 0u);
            wr32(s + 0x18, 0x7fc00000u);
            GA2T_CHECK(Game_Word0CSetAndFloat18Below14(gp(s)) == 0u);
            wrf(s + 0x18, -1.0f);
            wrf(s + 0x14, -0.5f);
            GA2T_CHECK(Game_Word0CSetAndFloat18Below14(gp(s)) == 1u);

            // Game_ClearWords0And4, Game_IsWord1C08Zero
            wr32(s + 0, 0xffffffffu);
            wr32(s + 4, 0xffffffffu);
            wr32(s + 8, 0xffffffffu);
            Game_ClearWords0And4(gp(s));
            GA2T_CHECK(rd32(s) == 0 && rd32(s + 4) == 0 && rd32(s + 8) == 0xffffffffu);
            wr32(s + 0x1c08, 0);
            GA2T_CHECK(Game_IsWord1C08Zero(gp(s)) == 1u);
            wr32(s + 0x1c08, 0x80000000u);
            GA2T_CHECK(Game_IsWord1C08Zero(gp(s)) == 0u);
            wr32(s + 0x1c08, 1);
            GA2T_CHECK(Game_IsWord1C08Zero(gp(s)) == 0u);
        }

        // ------------------------------------------------------------------------------------------------ constructors and initialisers

        void testInit()
        {
            std::memset(mem(kA), 0xaa, 0x100);
            CLODModel_CLODModel(gp(kA));
            GA2T_CHECK(rd32(kA + 0) == kData_CLODModelVtable);
            GA2T_CHECK(rd32(kA + 4) == 0 && rd32(kA + 0x18) == 0 && rd32(kA + 0x1c) == 0);
            for (uint32_t o = 8; o <= 0x14; o += 4)
                GA2T_CHECK(rd32(kA + o) == 0xbf800000u);
            GA2T_CHECK(rd32(kA + 0x20) == 0xaaaaaaaau && rd32(kA + 4 - 4) == kData_CLODModelVtable);

            std::memset(mem(kA), 0xaa, 0x100);
            CHGObjAnime_CHGObjAnime(gp(kA));
            GA2T_CHECK(rd32(kA + 0x20) == kData_CHGObjAnimeVtable && rd32(kA + 0x1c) == 1u && rd32(kA + 0x10) == 0xffffffffu);
            GA2T_CHECK(rd32(kA + 4) == 0 && rd32(kA + 8) == 0 && rd32(kA + 0xc) == 0 && rd32(kA + 0x14) == 0 && rd32(kA + 0x18) == 0);
            GA2T_CHECK(rd32(kA + 0) == 0xaaaaaaaau && rd32(kA + 0x24) == 0xaaaaaaaau);

            std::memset(mem(kA), 0xaa, 0x100);
            Game_InitRecordWithDataPointers(gp(kA));
            GA2T_CHECK(rd32(kA + 0) == 1u && rd32(kA + 4) == 0x100u && rd32(kA + 8) == 0x100u && rd32(kA + 0x10) == 6u &&
                       rd32(kA + 0x1c) == 2u);
            GA2T_CHECK(rd32(kA + 0xc) == kData_InitRecordSrcA && rd32(kA + 0x14) == kData_InitRecordSrcB &&
                       rd32(kA + 0x18) == kData_InitRecordSrcC && rd32(kA + 0x20) == 0xaaaaaaaau);

            // Axl_InitGlobalBlock_2cf7c0
            const uint32_t blk = kData_GlobalBlock_2cf7c0;
            for (uint32_t o = 0; o < 0x14; o += 4)
                wr32(blk + o, 0x77777777u);
            GA2T_CHECK(Axl_InitGlobalBlock_2cf7c0() == 1u);
            GA2T_CHECK(rd32(blk + 0x10) == 1u && rd32(blk + 4) == 0u && rd32(blk + 0xc) == 0u);
            GA2T_CHECK(rd32(blk + 0) == 0x77777777u && rd32(blk + 8) == 0x77777777u);

            // the 0x20 byte record
            std::memset(mem(kA), 0xaa, 0x40);
            Axl_ClearRecordFields(gp(kA));
            for (uint32_t o = 0; o < 0x20; ++o)
                GA2T_CHECK(rd8(kA + o) == 0);
            GA2T_CHECK(rd8(kA + 0x20) == 0xaa);
            std::memset(mem(kA), 0xaa, 0x40);
            Axl_SetRecordHalf8(gp(kA), 0x12345678u);
            GA2T_CHECK(rd16(kA + 8) == 0x5678u && rd16(kA + 6) == 0xaaaau && rd16(kA + 0xa) == 0xaaaau);
            Axl_SetRecordHalfA(gp(kA), 0xfedcba98u);
            GA2T_CHECK(rd16(kA + 0xa) == 0xba98u && rd16(kA + 8) == 0x5678u && rd16(kA + 0xc) == 0xaaaau);
            Axl_SetRecordWord14(gp(kA), 0x01020304u);
            Axl_SetRecordWord18(gp(kA), 0xa0b0c0d0u);
            GA2T_CHECK(rd32(kA + 0x14) == 0x01020304u && rd32(kA + 0x18) == 0xa0b0c0d0u && rd32(kA + 0x1c) == 0xaaaaaaaau &&
                       rd32(kA + 0x10) == 0xaaaaaaaau);

            // Axl_SetOrClearBit34
            wr64(kA, 0x0123456789abcdefull);
            Axl_SetOrClearBit34(gp(kA), 1);
            GA2T_CHECK(rd64(kA) == (0x0123456789abcdefull | (1ull << 34)));
            Axl_SetOrClearBit34(gp(kA), 0);
            GA2T_CHECK(rd64(kA) == (0x0123456789abcdefull & ~(1ull << 34)));
            wr64(kA, 0xffffffffffffffffull);
            Axl_SetOrClearBit34(gp(kA), 0);
            GA2T_CHECK(rd64(kA) == 0xfffffffbffffffffull);
            Axl_SetOrClearBit34(gp(kA), -5);
            GA2T_CHECK(rd64(kA) == 0xffffffffffffffffull);
            wr64(kA, 0);
            Axl_SetOrClearBit34(gp(kA), 0);
            GA2T_CHECK(rd64(kA) == 0u);
            Axl_SetOrClearBit34(gp(kA), 2);
            GA2T_CHECK(rd64(kA) == 0x400000000ull);
        }

        // ------------------------------------------------------------------------------------------------ lists and tables

        void testTables()
        {
            // Game_FindEntryWord4ByKey: entries of 56 bytes from +0x10, key at +0xc, value at +4
            const uint32_t t = kA;
            std::memset(mem(t), 0, 0x400);
            for (uint32_t i = 0; i < 3; ++i)
            {
                wr32(t + 0x10 + 56 * i + 0xc, 0x100u + i);
                wr32(t + 0x10 + 56 * i + 4, 0xa0u + i);
            }
            for (uint32_t i = 0; i < 3; ++i)
            {
                GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), 0x100u + i) == 0xa0u + i);
                GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), 0x200u + i) == 0u);     // same index, other key
                GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), 0xabcd0100u + i) == 0u); // the high bits take part in the compare
                GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), i) == 0u);
            }
            GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), 0x103u) == 0u); // index 3 does not exist
            wr32(t + 0x10 + 56 * 3 + 0xc, 0x103u);
            wr32(t + 0x10 + 56 * 3 + 4, 0xbeefu);
            GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), 0x103u) == 0u);
            // a zero value is a miss
            wr32(t + 0x10 + 4, 0);
            GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), 0x100u) == 0u);
            // a negative key compares as a 32 bit value
            wr32(t + 0x10 + 56 * 2 + 0xc, 0xffffff02u);
            wr32(t + 0x10 + 56 * 2 + 4, 0x77u);
            GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), 0xffffff02u) == 0x77u);
            GA2T_CHECK(Game_FindEntryWord4ByKey(gp(t), 0x00ffff02u) == 0u);

            // Game_AnyListNodeKeyInTable: global word kData_FindTablePtr -> table
            std::memset(mem(t), 0, 0x400);
            for (uint32_t i = 0; i < 3; ++i)
            {
                wr32(t + 0x10 + 56 * i + 0xc, 0x100u + i);
                wr32(t + 0x10 + 56 * i + 4, i == 1 ? 0u : 0xa0u + i);
            }
            wr32(kData_FindTablePtr, t);
            const uint32_t self = kB, n1 = kB + 0x100, n2 = kB + 0x200, n3 = kB + 0x300;
            std::memset(mem(kB), 0, 0x400);
            GA2T_CHECK(Game_AnyListNodeKeyInTable(gp(self)) == 0u); // empty list
            wr32(self + 0x10, n1);
            wr32(n1 + 0, n2);
            wr32(n2 + 0, n3);
            wr32(n3 + 0, 0);
            wr32(n1 + 0x90, 0x105u); // index 5: no entry
            wr32(n2 + 0x90, 0x101u); // entry 1 has value 0
            wr32(n3 + 0x90, 0x102u); // entry 2 has a value
            GA2T_CHECK(Game_AnyListNodeKeyInTable(gp(self)) == 1u);
            wr32(n3 + 0x90, 0x202u); // key does not match entry 2
            GA2T_CHECK(Game_AnyListNodeKeyInTable(gp(self)) == 0u);
            wr32(n1 + 0x90, 0x100u);
            GA2T_CHECK(Game_AnyListNodeKeyInTable(gp(self)) == 1u);
            wr32(n1 + 0, 0); // the list ends after the first node
            wr32(n1 + 0x90, 0x105u);
            GA2T_CHECK(Game_AnyListNodeKeyInTable(gp(self)) == 0u);
            wr32(self + 0x10, 0);
            GA2T_CHECK(Game_AnyListNodeKeyInTable(gp(self)) == 0u);

            // Axl_FindEntryByFirstWord
            const uint32_t tb = kData_EntryTable_7fb780;
            const uint32_t e0 = kC, e1 = kC + 0x40, e2 = kC + 0x80;
            std::memset(mem(kC), 0, 0x100);
            wr32(tb + 4, 0);
            wr32(tb + 8, e0);
            wr32(e0, 5);
            GA2T_CHECK(Axl_FindEntryByFirstWord(5).addr == 0u);
            wr32(tb + 4, 0xffffffffu);
            GA2T_CHECK(Axl_FindEntryByFirstWord(5).addr == 0u);
            wr32(tb + 4, 3);
            wr32(tb + 8, e0);
            wr32(tb + 12, e1);
            wr32(tb + 16, e2);
            wr32(e0, 5);
            wr32(e1, 0xfffffff0u);
            wr32(e2, 5);
            GA2T_CHECK(Axl_FindEntryByFirstWord(5).addr == e0);
            GA2T_CHECK(Axl_FindEntryByFirstWord(-16).addr == e1);
            GA2T_CHECK(Axl_FindEntryByFirstWord(6).addr == 0u);
            wr32(e0, 9);
            GA2T_CHECK(Axl_FindEntryByFirstWord(5).addr == e2);
            wr32(tb + 4, 2); // the third entry is beyond the count
            GA2T_CHECK(Axl_FindEntryByFirstWord(5).addr == 0u);
            wr32(tb + 4, 1);
            GA2T_CHECK(Axl_FindEntryByFirstWord(9).addr == e0);

            // Game_Copy6WordsViaLink0
            std::memset(mem(kD), 0, 0x200);
            const uint32_t obj = kD, link = kD + 0x40, src = kD + 0x80, dst = kD + 0x100;
            wr32(obj + 0, link);
            wr32(link + 4, src);
            for (uint32_t i = 0; i < 8; ++i)
                wr32(src + 4 * i, 0x11110000u + i);
            wr32(dst + 0x18, 0x99999999u);
            Game_Copy6WordsViaLink0(gp(obj), gp(dst));
            for (uint32_t i = 0; i < 6; ++i)
                GA2T_CHECK(rd32(dst + 4 * i) == 0x11110000u + i);
            GA2T_CHECK(rd32(dst + 0x18) == 0x99999999u);

            // Game_SeekStreamToTableWord0: *self = stream S; table T = word S+8; first element = word T+4; S+8 := word S+4 + that
            std::memset(mem(kD), 0, 0x200);
            const uint32_t ptr = kD, S = kD + 0x40, T = kD + 0x80;
            wr32(ptr, S);
            wr32(S + 4, 0x00100000u);
            wr32(S + 8, T);
            wr32(S + 0x10, 0x1234u);
            wr32(T + 4, 0x20u);
            GA2T_CHECK(Game_SeekStreamToTableWord0(gptr<uint32_t>(ptr)) == 0u);
            GA2T_CHECK(rd32(S + 8) == 0x00100020u && rd32(S + 0x10) == 0u && rd32(ptr) == S);
            wr32(S + 8, T);
            wr32(T + 4, 0xfffffff0u);
            GA2T_CHECK(Game_SeekStreamToTableWord0(gptr<uint32_t>(ptr)) == 0u);
            GA2T_CHECK(rd32(S + 8) == 0x00100000u - 0x10u);
        }

        // ------------------------------------------------------------------------------------------------ Cg users

        void testCg()
        {
            const uint32_t self = kA;
            const uint32_t mgr = kB;
            std::memset(mem(kA), 0, 0x400);
            std::memset(mem(kB), 0, 0x400);
            std::memset(mem(kC), 0, 0x400);
            const uint32_t o4c = kC, o50 = kC + 0x100, o54 = kC + 0x200;
            wr32(self + 0x48, mgr);
            wr32(self + 0x4c, o4c);
            wr32(self + 0x50, o50);
            wr32(self + 0x54, o54);
            // kind 1 objects: Cg_Start (mode 1) sets bit 0 and 29 and clears bit 1, Cg_SetVisible(0) clears bit 29
            wr32(o4c + 8, 1);
            wr32(o50 + 8, 1);
            wr32(o54 + 8, 1);
            wr32(o4c + 0x10, 0x00000006u);
            wr32(o50 + 0x10, 0x20000007u);
            wr32(o54 + 0x10, 0xe0000000u);
            GA2T_CHECK(Game_StartCgAndHideParts(gp(self)) == 1u);
            GA2T_CHECK(rd32(self + 0x58) == 1u);
            GA2T_CHECK(rd32(o4c + 0x10) == 0x20000005u);
            GA2T_CHECK(rd32(o50 + 0x10) == 0x00000007u);
            GA2T_CHECK(rd32(o54 + 0x10) == 0xc0000000u);
            // the second call only returns the flag word
            wr32(o4c + 0x10, 0x11111111u);
            wr32(self + 0x58, 0x80000007u);
            GA2T_CHECK(Game_StartCgAndHideParts(gp(self)) == 0x80000007u);
            GA2T_CHECK(rd32(o4c + 0x10) == 0x11111111u && rd32(self + 0x58) == 0x80000007u);
            // a null last object: Cg_SetVisible returns 0
            wr32(self + 0x58, 0);
            wr32(self + 0x54, 0);
            wr32(o4c + 0x10, 0);
            GA2T_CHECK(Game_StartCgAndHideParts(gp(self)) == 0u);
            GA2T_CHECK(rd32(self + 0x58) == 1u && rd32(o4c + 0x10) == 0x20000001u);

            // Game_TestVisibleOfSlot: records of 16 bytes from +0x40; word +0x10 of the record gates, +0x18 is the object
            std::memset(mem(kA), 0, 0x400);
            wr32(self + 0x48, mgr);
            for (uint32_t i = 0; i < 8; ++i)
            {
                const uint32_t rec = self + 0x40 + 16 * i;
                const uint32_t obj = kC + 0x100 * i;
                std::memset(mem(obj), 0, 0x40);
                wr32(rec + 0x10, i == 5 ? 0x80000000u : i);
                wr32(rec + 0x18, i == 6 ? 0u : obj);
                wr32(obj + 0x10, (i & 1) ? 0x20000000u : 0x1fffffffu | 0xc0000000u);
            }
            const uint32_t expectV[8] = {0, 1, 0, 1, 0, 0 /* negative record word */, 0 /* null object */, 1};
            for (uint32_t i = 0; i < 8; ++i)
                GA2T_CHECK(Game_TestVisibleOfSlot(gp(self), i) == expectV[i]);
            GA2T_CHECK(Game_TestVisibleOfSlot(gp(self), 8) == 0u);
            GA2T_CHECK(Game_TestVisibleOfSlot(gp(self), 0xffffffffu) == 0u);
            GA2T_CHECK(Game_TestVisibleOfSlot(gp(self), 0x40000001u) == 0u);

#ifdef GA2_N5C_C00596_NATIVE
            // Game_IsSlotNotKind4WithBit8: 1 unless the object is of kind 4 with bit 8 of its flags set
            for (uint32_t i = 0; i < 8; ++i)
            {
                const uint32_t obj = kC + 0x100 * i;
                wr32(obj + 8, (i & 2) ? 4u : 3u);
                wr32(obj + 0x10, (i & 4) ? 0x100u : 0u);
            }
            for (uint32_t i = 0; i < 8; ++i)
            {
                const bool kind4Bit8 = (i & 2) && (i & 4);
                uint32_t expect = kind4Bit8 ? 0u : 1u;
                if (i == 5)
                    expect = 0u; // negative record word
                if (i == 6)
                    expect = 1u; // null object: the predicate is 0
                GA2T_CHECK(Game_IsSlotNotKind4WithBit8(gp(self), i) == expect);
            }
            GA2T_CHECK(Game_IsSlotNotKind4WithBit8(gp(self), 8) == 0u);
            GA2T_CHECK(Game_IsSlotNotKind4WithBit8(gp(self), 0x80000000u) == 0u);
#endif
        }

        // ------------------------------------------------------------------------------------------------ text parser

        struct GlyphModel
        {
            uint8_t b1;
            uint16_t ch;
            uint32_t col;
            uint16_t speed;
        };

        bool modelLead(uint32_t c) { return (c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc); }

        // An independent model of the parser: the string as a byte vector (an implicit zero past the end).
        int modelText(const std::vector<uint8_t> &s, int maxCount, uint32_t attr, uint32_t color, std::vector<GlyphModel> &out)
        {
            auto at = [&](size_t i) -> uint32_t { return i < s.size() ? s[i] : 0u; };
            uint32_t a = attr & 0xff;
            uint32_t col = color;
            uint16_t speed = 100;
            size_t pos = 0;
            auto emit = [&](uint32_t ch) {
                GlyphModel g;
                g.b1 = static_cast<uint8_t>(a);
                g.ch = static_cast<uint16_t>(ch);
                g.col = col & 0xffffffu;
                g.speed = speed;
                out.push_back(g);
            };
            auto digit = [](uint32_t c, int base) -> int {
                if (c >= '0' && c <= '9')
                    return static_cast<int>(c - '0');
                if (base == 16 && c >= 'a' && c <= 'f')
                    return static_cast<int>(c - 'a' + 10);
                if (base == 16 && c >= 'A' && c <= 'F')
                    return static_cast<int>(c - 'A' + 10);
                return -1;
            };
            while (static_cast<int>(out.size()) < maxCount)
            {
                const uint32_t c = at(pos);
                if (modelLead(c))
                {
                    if (at(pos + 1) == 0)
                        break;
                    emit(c | (at(pos + 1) << 8));
                    pos += 2;
                    continue;
                }
                if (c == 0)
                    break;
                if (c != '\\')
                {
                    emit(c);
                    pos += 1;
                    continue;
                }
                const uint32_t n = at(pos + 1);
                if (n == 's')
                {
                    pos += 2;
                    uint32_t v = 0;
                    for (int k = 0; k < 2 && digit(at(pos), 10) >= 0; ++k, ++pos)
                        v = v * 10 + static_cast<uint32_t>(digit(at(pos), 10));
                    a = v & 0xff;
                }
                else if (n == 'c')
                {
                    pos += 2;
                    uint32_t v = 0;
                    for (int k = 0; k < 8 && digit(at(pos), 16) >= 0; ++k, ++pos)
                        v = (v << 4) | static_cast<uint32_t>(digit(at(pos), 16));
                    col = 0;
                    for (int b = 0; b < 4; ++b)
                        col |= ((((v >> (8 * b)) & 0xff) + 1) >> 1) << (8 * b);
                }
                else if (n == 'v')
                {
                    pos += 2;
                    uint32_t v = 0;
                    for (int k = 0; k < 3 && digit(at(pos), 10) >= 0; ++k, ++pos)
                        v = v * 10 + static_cast<uint32_t>(digit(at(pos), 10));
                    speed = static_cast<uint16_t>(v == 0 ? 1 : (v > 1000 ? 1000 : v));
                }
                else
                {
                    emit('\\');
                    pos += 1;
                }
            }
            return static_cast<int>(out.size());
        }

        void checkText(const std::vector<uint8_t> &s, int maxCount, uint32_t attr, uint32_t color, bool withSpeeds, int line)
        {
            std::memset(mem(kA), 0xee, 0x1000);
            std::memset(mem(kD), 0xdd, 0x400);
            std::memset(mem(kC), 0, 0x400);
            for (size_t i = 0; i < s.size(); ++i)
                wr8(kC + static_cast<uint32_t>(i), s[i]);
            wr8(kC + static_cast<uint32_t>(s.size()), 0);
            const int got = Game_ParseTextToGlyphEntries(gp(kA), gptr<const uint8_t>(kC), maxCount, attr, color,
                                                          gptr<uint16_t>(withSpeeds ? kD : 0u));
            std::vector<GlyphModel> m;
            const int want = modelText(s, maxCount, attr, color, m);
            ::ga2test::check(got == want, "text parser: entry count", GA2_DISC_NAME, line);
            bool ok = true;
            for (int i = 0; i < want; ++i)
            {
                const uint32_t e = kA + 8u * static_cast<uint32_t>(i);
                ok = ok && rd8(e) == 0 && rd8(e + 1) == m[i].b1 && rd16(e + 2) == m[i].ch && rd32(e + 4) == m[i].col;
                if (withSpeeds)
                    ok = ok && rd16(kD + 2u * static_cast<uint32_t>(i)) == m[i].speed;
            }
            ::ga2test::check(ok, "text parser: entries", GA2_DISC_NAME, line);
            // nothing past the produced entries / speeds is touched
            bool clean = rd32(kA + 8u * static_cast<uint32_t>(want)) == 0xeeeeeeeeu && rd32(kA + 8u * static_cast<uint32_t>(want) + 4) == 0xeeeeeeeeu;
            clean = clean && rd16(kD + 2u * static_cast<uint32_t>(want)) == 0xdddd;
            if (!withSpeeds)
                clean = clean && rd16(kD) == 0xdddd;
            ::ga2test::check(clean, "text parser: no stray writes", GA2_DISC_NAME, line);
        }

        std::vector<uint8_t> str(const char *s)
        {
            std::vector<uint8_t> v;
            while (*s)
                v.push_back(static_cast<uint8_t>(*s++));
            return v;
        }

        void testText()
        {
            checkText(str("Hello"), 32, 0, 0x00123456u, true, __LINE__);
            checkText(str("Hello"), 3, 0x1ff, 0xffffffffu, true, __LINE__);
            checkText(str(""), 8, 0, 0, true, __LINE__);
            checkText(str("abc"), 0, 0, 0, true, __LINE__);
            checkText(str("abc"), -4, 0, 0, true, __LINE__);
            checkText(str("a\nb"), 8, 3, 7, false, __LINE__);
            checkText(str("\\s7ab"), 8, 0, 0, true, __LINE__);
            checkText(str("\\s12ab"), 8, 0, 0, true, __LINE__);
            checkText(str("\\s123ab"), 8, 0, 0, true, __LINE__);
            checkText(str("\\sxab"), 8, 5, 0, true, __LINE__);
            checkText(str("\\s"), 8, 5, 0, true, __LINE__);
            checkText(str("\\c80a0ff00x"), 8, 0, 0, true, __LINE__);
            checkText(str("\\cFFFFFFFFx"), 8, 0, 0, true, __LINE__);
            checkText(str("\\cABCDEF012345y"), 8, 0, 0, true, __LINE__);
            checkText(str("\\c12gx"), 8, 0, 0x0f0f0fu, true, __LINE__);
            checkText(str("\\cgx"), 8, 0, 0x0f0f0fu, true, __LINE__);
            checkText(str("\\c"), 8, 0, 0x0f0f0fu, true, __LINE__);
            checkText(str("\\v250ab\\v0c\\v1d"), 8, 0, 0, true, __LINE__);
            checkText(str("\\v999a\\v1000b"), 8, 0, 0, true, __LINE__);
            checkText(str("\\vq"), 8, 0, 0, true, __LINE__);
            checkText(str("a\\qb\\"), 8, 0, 0, true, __LINE__);
            checkText(str("\\\\a"), 8, 0, 0, true, __LINE__);
            checkText(str("\\s3\\c010203\\v77Z\\s0Z\\cZ"), 16, 0x45, 0x333333u, true, __LINE__);
            // Shift-JIS: 0x82 0xa0 is one entry, a lone lead byte before the end stops the parse, a plain 0xa0 is a character
            std::vector<uint8_t> sj = {'a', 0x82, 0xa0, 'b', 0xe0, 0x40, 0xa0, 0xfc, 0xfd, 0};
            checkText(sj, 16, 1, 2, true, __LINE__);
            checkText(sj, 3, 1, 2, true, __LINE__);
            std::vector<uint8_t> lone = {'a', 0x9f, 0};
            checkText(lone, 16, 1, 2, true, __LINE__);
            std::vector<uint8_t> lone2 = {0x81};
            checkText(lone2, 16, 1, 2, false, __LINE__);
            std::vector<uint8_t> hi = {0x80, 0xff, 0xfe, 0xfd, 'z'};
            checkText(hi, 16, 1, 2, true, __LINE__);
            // a long text hitting the count limit exactly
            std::string longs;
            for (int i = 0; i < 40; ++i)
                longs += static_cast<char>('A' + (i % 26));
            checkText(str(longs.c_str()), 40, 0, 0, true, __LINE__);
            checkText(str(longs.c_str()), 39, 0, 0, true, __LINE__);
            checkText(str(longs.c_str()), 41, 0, 0, true, __LINE__);
        }

        // ------------------------------------------------------------------------------------------------ path builder

        // The model: returns the expected result string and the success flag; capacity size.
        bool modelPath(const std::string &src, int32_t size, std::string &out)
        {
            // drop a device prefix ("xxx:") when its colon comes before any slash, backslash or the end
            size_t start = 0;
            for (size_t i = 0; i < src.size(); ++i)
            {
                if (src[i] == '/' || src[i] == '\\')
                    break;
                if (src[i] == ':')
                {
                    start = i + 1;
                    break;
                }
            }
            if (static_cast<uint32_t>(size) < 9u)
                return false;
            std::string path = src.substr(start);
            std::string r = "cdrom0:";
            if (path.empty() || (path[0] != '/' && path[0] != '\\'))
            {
                if (!(8 < size))
                    return false;
                r += '\\';
            }
            for (char &c : path)
                if (c == '/')
                    c = '\\';
            r += path;
            if (static_cast<int32_t>(r.size()) >= size) // the terminating zero must fit
                return false;
            for (size_t i = 7; i < r.size(); ++i)
                if (r[i] >= 'a' && r[i] <= 'z')
                    r[i] = static_cast<char>(r[i] - 0x20);
            const bool has = r.size() >= 2 && r[r.size() - 2] == ';' && r[r.size() - 1] == '1';
            if (!has)
            {
                if (!(static_cast<int32_t>(r.size()) + 2 < size))
                    return false;
                r += ";1";
            }
            out = r;
            return true;
        }

        void checkPath(const char *src, int32_t size, int line)
        {
            std::memset(mem(kA), 0xaa, 0x100);
            std::memset(mem(kC), 0, 0x100);
            const size_t n = std::strlen(src);
            std::memcpy(mem(kC), src, n + 1);
            std::string want;
            const bool ok = modelPath(src, size, want);
            const uint32_t got = Axl_BuildDiscPath(gptr<char>(kA), gptr<const char>(kC), size);
            ::ga2test::check(got == (ok ? 1u : 0u), "path: result", GA2_DISC_NAME, line);
            if (ok)
            {
                bool same = true;
                for (size_t i = 0; i <= want.size(); ++i)
                    same = same && rd8(kA + static_cast<uint32_t>(i)) == static_cast<uint8_t>(i < want.size() ? want[i] : 0);
                ::ga2test::check(same, "path: text", GA2_DISC_NAME, line);
                ::ga2test::check(rd8(kA + static_cast<uint32_t>(want.size()) + 1) == 0xaa || want.size() + 1 <= want.size(), "path: no overrun",
                                 GA2_DISC_NAME, line);
            }
            if (static_cast<uint32_t>(size) < 9u)
                ::ga2test::check(rd8(kA) == 0xaa, "path: untouched below capacity 9", GA2_DISC_NAME, line);
            ::ga2test::check(std::memcmp(mem(kC), src, n + 1) == 0, "path: source unchanged", GA2_DISC_NAME, line);
        }

        void testPath()
        {
            std::memset(mem(kData_CdromPrefix), 0, 8);
            std::memcpy(mem(kData_CdromPrefix), "cdrom0:", 8);
            checkPath("data/menu/title.pac", 64, __LINE__);
            checkPath("\\data\\MENU\\title.pac", 64, __LINE__);
            checkPath("/DATA/x.bin;1", 64, __LINE__);
            checkPath("DATA/x.bin;1", 64, __LINE__);
            checkPath("DATA/x;1y", 64, __LINE__);
            checkPath("cdrom0:/data/a.txt", 64, __LINE__);
            checkPath("cdrom0:data/a.txt", 64, __LINE__);
            checkPath("host0:a.b", 64, __LINE__);
            checkPath(":abc", 64, __LINE__);
            checkPath("a/b:c", 64, __LINE__);
            checkPath("a\\b:c", 64, __LINE__);
            checkPath("", 64, __LINE__);
            checkPath("/", 64, __LINE__);
            checkPath("x", 64, __LINE__);
            checkPath("abcXYZ09_-.", 64, __LINE__);
            checkPath("a;1", 64, __LINE__);
            checkPath("a;2", 64, __LINE__);
            // capacities: below 9, exactly at the limits
            for (int32_t size = 0; size <= 20; ++size)
            {
                checkPath("ab", size, __LINE__);
                checkPath("/ab", size, __LINE__);
                checkPath("/ab;1", size, __LINE__);
                checkPath("", size, __LINE__);
            }
            checkPath("abc", -1, __LINE__);
            checkPath("abc", static_cast<int32_t>(0x80000000u), __LINE__);
        }

        // ------------------------------------------------------------------------------------------------ texture entry

        // The exponent of the next power of two for 3..1024 (1 below), 0 above 1024.
        uint32_t modelLog(uint32_t v)
        {
            for (uint32_t e = 1; e <= 10; ++e)
                if (v <= (1u << e))
                    return e;
            return 0;
        }

        struct TexModel
        {
            uint64_t q0, q1, q2;
        };

        TexModel modelTex(uint32_t flagsWord, uint32_t w, uint32_t h, uint32_t unk24, uint32_t s6word, uint32_t byte59)
        {
            (void)flagsWord;
            TexModel m;
            m.q0 = static_cast<uint64_t>(unk24 << 5) | (static_cast<uint64_t>(modelLog(w)) << 26) | (1ull << 34) |
                   (static_cast<uint64_t>((w + 0x3f) >> 6) << 14) | (static_cast<uint64_t>(s6word) << 20) |
                   (static_cast<uint64_t>(modelLog(h)) << 30) | (1ull << 61);
            m.q1 = (static_cast<uint64_t>(byte59) << 5) | (static_cast<uint64_t>(byte59) << 6);
            m.q2 = (static_cast<uint64_t>(w - 1) << 14) | (static_cast<uint64_t>(h - 1) << 34) | 0xa;
            return m;
        }

        void testTexture()
        {
            const uint32_t S = kData_AxlBss - 0x2460u;
            const uint32_t pool = kData_TexPool;
            const uint32_t head = kData_TexList;
            const uint32_t blocks[3] = {kB, kB + 0x100, kB + 0x200};
            const uint32_t sizes[][2] = {{256, 128}, {1, 1}, {2, 3}, {3, 5}, {100, 60}, {512, 512}, {513, 1024}, {1025, 33}, {1024, 2048}};
            int n = 0;
            for (int kind = 1; kind <= 2; ++kind)
                for (const auto &wh : sizes)
                    for (uint32_t flag = 0; flag < 2; ++flag)
                    {
                        ++n;
                        std::memset(mem(kB), 0xaa, 0x400);
                        std::memset(mem(S), 0, 0x40);
                        const uint32_t w = wh[0], h = wh[1];
                        const uint32_t unk24 = 0x20u + n, s6 = 0x00123405u + n;
                        wr32(S + 0, flag ? 0x10u : 0u);
                        if (kind == 1)
                        {
                            wr32(S + 4, s6);
                            wr32(S + 8, w);
                            wr32(S + 0xc, h);
                            wr32(S + 0x24, unk24);
                            wr32(S + 0x14, 0xdead0001u);
                            wr32(S + 0x18, 7);
                            wr32(S + 0x1c, 7);
                            wr32(S + 0x20, 7);
                        }
                        else
                        {
                            wr32(S + 0x14, s6);
                            wr32(S + 0x18, w);
                            wr32(S + 0x1c, h);
                            wr32(S + 0x20, unk24);
                            wr32(S + 4, 0xdead0001u);
                            wr32(S + 8, 7);
                            wr32(S + 0xc, 7);
                            wr32(S + 0x24, 7);
                        }
                        wr32(pool + 0xc, 2);
                        wr32(pool + 0x10, blocks[0]);
                        wr32(blocks[0], blocks[1]);
                        wr32(blocks[1], 0);
                        wr32(head, head);
                        wr32(head + 4, head);
                        std::memset(mem(kC), 0, 0x40);
                        std::memcpy(mem(kC), "texture_name_which_is_longer_than_thirty_one", 45);
                        const uint32_t e = Axl_AllocTextureEntry(gptr<const char>(kC), kind).addr;
                        GA2T_CHECK(e == blocks[0]);
                        GA2T_CHECK(rd32(pool + 0xc) == 1u && rd32(pool + 0x10) == blocks[1]);
                        char want[32];
                        std::memset(want, 0, sizeof(want));
                        std::memcpy(want, "texture_name_which_is_longer_than_thirty_one", 31);
                        GA2T_CHECK(std::memcmp(mem(e + 0x34), want, 32) == 0 && rd8(e + 0x53) == 0u);
                        const TexModel m = modelTex(flag ? 0x10u : 0u, w, h, unk24, s6, 1);
                        GA2T_CHECK(rd64(e + 0) == m.q0 && rd64(e + 8) == m.q1 && rd64(e + 0x10) == m.q2);
                        GA2T_CHECK(rd8(e + 0x59) == 1u && rd32(e + 0x18) == 1u);
                        const uint32_t baseKind = kind == 1 ? 5u : 9u;
                        GA2T_CHECK(rd8(e + 0x5a) == (flag ? baseKind : baseKind | 0x10u));
                        GA2T_CHECK(rd32(e + 0x24) == 0 && rd32(e + 0x28) == 0 && rd16(e + 0x2c) == 0 && rd16(e + 0x2e) == 0 &&
                                   rd32(e + 0x30) == 0 && rd8(e + 0x5b) == 0);
                        GA2T_CHECK(rd16(e + 0x54) == (w & 0xffffu) && rd16(e + 0x56) == (h & 0xffffu) && rd8(e + 0x58) == (s6 & 0xffu));
                        GA2T_CHECK(rd32(e + 0x5c) == 0xaaaaaaaau);
                        // list: head -> node -> head
                        GA2T_CHECK(rd32(e + 0x1c) == head && rd32(e + 0x20) == head && rd32(head) == e + 0x1c && rd32(head + 4) == e + 0x1c);
                        // the second entry goes to the tail
                        const uint32_t e2 = Axl_AllocTextureEntry(gptr<const char>(0u), kind).addr;
                        GA2T_CHECK(e2 == blocks[1] && rd32(pool + 0xc) == 0u);
                        GA2T_CHECK(rd8(e2 + 0x34) == 0u && rd8(e2 + 0x53) == 0xaau);
                        GA2T_CHECK(rd32(e2 + 0x1c) == head && rd32(e2 + 0x20) == e + 0x1c);
                        GA2T_CHECK(rd32(e + 0x1c) == e2 + 0x1c && rd32(head + 4) == e2 + 0x1c && rd32(head) == e + 0x1c);
                        // the pool is empty now
                        const uint32_t before = rd32(head + 4);
                        GA2T_CHECK(Axl_AllocTextureEntry(gptr<const char>(kC), kind).addr == 0u);
                        GA2T_CHECK(rd32(head + 4) == before && rd32(pool + 0xc) == 0u);
                    }
            // an unknown kind allocates nothing
            wr32(pool + 0xc, 1);
            wr32(pool + 0x10, blocks[2]);
            GA2T_CHECK(Axl_AllocTextureEntry(gptr<const char>(kC), 0).addr == 0u);
            GA2T_CHECK(Axl_AllocTextureEntry(gptr<const char>(kC), 3).addr == 0u);
            GA2T_CHECK(Axl_AllocTextureEntry(gptr<const char>(kC), -1).addr == 0u);
            GA2T_CHECK(rd32(pool + 0xc) == 1u && rd32(pool + 0x10) == blocks[2]);
            // a width of 0 or a height of 0 (the original's unsigned/sign extended arithmetic): width-1 wraps, height-1 sign extends
            std::memset(mem(S), 0, 0x40);
            wr32(S + 8, 0);
            wr32(S + 0xc, 0);
            wr32(S + 0x24, 0);
            std::memset(mem(blocks[2]), 0xaa, 0x100);
            wr32(blocks[2], 0);
            wr32(head, head);
            wr32(head + 4, head);
            const uint32_t e = Axl_AllocTextureEntry(gptr<const char>(0u), 1).addr;
            GA2T_CHECK(e == blocks[2]);
            GA2T_CHECK(rd64(e + 0x10) == ((static_cast<uint64_t>(0xffffffffu) << 14) | (0xffffffffffffffffull << 34) | 0xa));
            GA2T_CHECK(((rd64(e) >> 26) & 0xf) == 1u && ((rd64(e) >> 30) & 0xf) == 1u);
        }

        // ------------------------------------------------------------------------------------------------ random

        void testRandom()
        {
            const uint32_t st = kData_RngState_7fd890;
            for (uint32_t i = 0; i < 0x210; ++i)
                wr32(st + 4 * i, 0x01000000u * (i + 1) + i);
            wr32(st, 5);
            const uint32_t expect = rd32(st + 4 * 7) >> 1;
            GA2T_CHECK(Axl_NextRandomFromGlobalState() == expect);
            GA2T_CHECK(rd32(st) == 6u);
            wr32(st, 0x207);
            const uint32_t expect2 = rd32(st + 4 * (0x208 + 1)) >> 1;
            GA2T_CHECK(Axl_NextRandomFromGlobalState() == expect2 && rd32(st) == 0x208u);
        }

        // ------------------------------------------------------------------------------------------------ VIF packets

        // Float to unsigned word as the original open codes it, computed in double arithmetic.
        uint32_t modelF2U(float f)
        {
            double d = static_cast<double>(f);
            uint32_t or80 = 0;
            if (d >= 2147483648.0)
            {
                d -= 2147483648.0;
                or80 = 0x80000000u;
            }
            int32_t v;
            if (std::isnan(d) || d >= 2147483648.0)
                v = INT32_MAX;
            else if (d <= -2147483648.0)
                v = INT32_MIN;
            else
                v = static_cast<int32_t>(d);
            return static_cast<uint32_t>(v) | or80;
        }

        struct Vert
        {
            uint32_t w[3];
            float f10, f14, f18, f1c;
            float f20, f24, f28, f2c;
            uint32_t w30, w34;
            uint32_t w0c;
        };

        float pick(Rng &rng)
        {
            switch (rng.below(8))
            {
            case 0: return -static_cast<float>(rng.below(1000)) / 8.0f;
            case 1: return 600000.0f + static_cast<float>(rng.below(1000)); // times 4096 is above 2^31
            case 2: return fromBits(0x7fc00000u);
            case 3: return 3.0e9f;
            case 4: return -3.0e9f;
            case 5: return static_cast<float>(rng.below(256)) + 0.75f;
            case 6: return static_cast<float>(rng.below(20000)) / 64.0f;
            default: return 524287.5f + static_cast<float>(rng.below(4)) / 4.0f; // the boundary of 2^31 after scaling
            }
        }

        void writeVerts(uint32_t base, const std::vector<Vert> &v)
        {
            std::memset(mem(base), 0x5a, v.size() * 0x70 + 0x20);
            for (size_t i = 0; i < v.size(); ++i)
            {
                const uint32_t a = base + 0x70u * static_cast<uint32_t>(i);
                wr32(a + 0, v[i].w[0]);
                wr32(a + 4, v[i].w[1]);
                wr32(a + 8, v[i].w[2]);
                wr32(a + 0xc, v[i].w0c);
                wrf(a + 0x10, v[i].f10);
                wrf(a + 0x14, v[i].f14);
                wrf(a + 0x18, v[i].f18);
                wrf(a + 0x1c, v[i].f1c);
                wrf(a + 0x20, v[i].f20);
                wrf(a + 0x24, v[i].f24);
                wrf(a + 0x28, v[i].f28);
                wrf(a + 0x2c, v[i].f2c);
                wr32(a + 0x30, v[i].w30);
                wr32(a + 0x34, v[i].w34);
            }
        }

        std::vector<Vert> makeVerts(Rng &rng, size_t n)
        {
            std::vector<Vert> v(n);
            for (auto &x : v)
            {
                x.w[0] = rng.next();
                x.w[1] = rng.next();
                x.w[2] = rng.next();
                x.w0c = rng.next();
                x.f10 = pick(rng);
                x.f14 = pick(rng);
                x.f18 = pick(rng);
                x.f1c = pick(rng);
                x.f20 = pick(rng);
                x.f24 = pick(rng);
                x.f28 = pick(rng);
                x.f2c = pick(rng);
                x.w30 = rng.next();
                x.w34 = rng.next();
            }
            return v;
        }

        uint32_t mScaled0(const Vert &v) { return (modelF2U(v.f14 * 4096.0f) << 16) | (modelF2U(v.f10 * 4096.0f) & 0xffffu); }
        uint32_t mScaled1(const Vert &v) { return (modelF2U(v.f1c * 4096.0f) << 16) | (modelF2U(v.f18 * 4096.0f) & 0xffffu); }
        uint32_t mBytes(const Vert &v)
        {
            return (modelF2U(v.f2c) << 24) | (modelF2U(v.f20) & 0xffu) | ((modelF2U(v.f24) & 0xffu) << 8) | ((modelF2U(v.f28) & 0xffu) << 16);
        }

        // One batch of a packet stream: header words, then the four blocks over the vertices of idx, then the footer.
        void modelBatch(std::vector<uint32_t> &o, const std::vector<Vert> &v, uint32_t meshW4, uint32_t k, bool fan,
                        const std::vector<size_t> &idx, bool &flagSet)
        {
            const uint32_t cnt = static_cast<uint32_t>(idx.size());
            const uint32_t sh = cnt << 16;
            o.push_back(0x01000404u);
            o.push_back(0x6c018000u);
            o.push_back(meshW4);
            o.push_back(fan ? (k & 1u) << 5 : 0u);
            o.push_back(k);
            o.push_back(cnt);
            o.push_back(0x01000104u);
            o.push_back(sh | (fan ? 0x6c008001u : 0x68008001u));
            for (size_t i : idx)
            {
                o.push_back(v[i].w[0]);
                o.push_back(v[i].w[1]);
                o.push_back(v[i].w[2]);
                if (fan)
                    o.push_back(v[i].w0c);
            }
            o.push_back(sh | 0x6d008002u);
            for (size_t i : idx)
            {
                o.push_back(mScaled0(v[i]));
                o.push_back(mScaled1(v[i]));
            }
            o.push_back(sh | 0x64008003u);
            for (size_t i : idx)
            {
                o.push_back(v[i].w30);
                o.push_back(v[i].w34);
            }
            o.push_back(sh | 0x6e00c004u);
            for (size_t i : idx)
                o.push_back(mBytes(v[i]));
            o.push_back(0x01000404u);
            o.push_back(flagSet ? 0x17000000u : 0x14000000u);
            flagSet = true;
        }

        // The batches of Axl_EmitVifVertexBatches: up to 63 vertices, the next batch starts at the last vertex of the one before.
        std::vector<uint32_t> modelList(const std::vector<Vert> &v, uint32_t meshW4, bool flagSet)
        {
            std::vector<uint32_t> o;
            size_t remaining = v.size();
            size_t start = 0;
            uint32_t k = 0;
            while (remaining != 0)
            {
                const size_t cnt = remaining < 64 ? remaining : 63;
                std::vector<size_t> idx;
                for (size_t j = 0; j < cnt; ++j)
                    idx.push_back(start + j);
                modelBatch(o, v, meshW4, k, false, idx, flagSet);
                remaining -= cnt;
                start = start + cnt - 1;
                if (remaining != 0)
                    remaining += 1;
                ++k;
            }
            return o;
        }

        // The fan batches: vertex 0 and the previous batch's last vertex (vertex 1 first), then up to 61 more.
        std::vector<uint32_t> modelFan(const std::vector<Vert> &v, uint32_t meshW4, bool flagSet)
        {
            std::vector<uint32_t> o;
            if (v.size() < 3)
                return o;
            size_t remaining = v.size() - 2;
            uint32_t k = 0;
            while (remaining != 0)
            {
                const size_t cnt = remaining < 62 ? remaining : 61;
                std::vector<size_t> idx;
                idx.push_back(0);
                idx.push_back(k == 0 ? 1 : 61u * k + 1);
                for (size_t j = 0; j < cnt; ++j)
                    idx.push_back(2 + 61u * k + j);
                modelBatch(o, v, meshW4, k, true, idx, flagSet);
                remaining -= cnt;
                ++k;
            }
            return o;
        }

        void checkPackets(bool fan, size_t n, int32_t flag, uint64_t seed, int line)
        {
            Rng rng(seed);
            const std::vector<Vert> v = makeVerts(rng, n);
            writeVerts(kA, v);
            const uint32_t mesh = kB, curWord = kC, out = kD;
            std::memset(mem(kB), 0, 0x40);
            wr32(mesh + 4, 0xabcd0000u + static_cast<uint32_t>(n));
            wr32(mesh + 8, kA);
            wr32(mesh + 0xc, static_cast<uint32_t>(n));
            std::memset(mem(out), 0xcc, 0x20000);
            wr32(curWord, out);
            if (fan)
                Axl_EmitVifVertexFanBatches(gptr<uint32_t>(curWord), gp(mesh), flag);
            else
                Axl_EmitVifVertexBatches(gptr<uint32_t>(curWord), gp(mesh), flag);
            const std::vector<uint32_t> want = fan ? modelFan(v, rd32(mesh + 4), flag != 0) : modelList(v, rd32(mesh + 4), flag != 0);
            bool same = rd32(curWord) == out + 4u * static_cast<uint32_t>(want.size());
            for (size_t i = 0; i < want.size() && same; ++i)
                same = rd32(out + 4u * static_cast<uint32_t>(i)) == want[i];
            ::ga2test::check(same, fan ? "vif fan packets" : "vif list packets", GA2_DISC_NAME, line);
            ::ga2test::check(rd32(out + 4u * static_cast<uint32_t>(want.size())) == 0xccccccccu, "vif packets: nothing past the end",
                             GA2_DISC_NAME, line);
            // the vertices are not modified
            bool intact = true;
            for (size_t i = 0; i < n && intact; ++i)
                intact = rd32(kA + 0x70u * static_cast<uint32_t>(i)) == v[i].w[0] &&
                         rd32(kA + 0x70u * static_cast<uint32_t>(i) + 0x14) == bits(v[i].f14);
            ::ga2test::check(intact, "vif packets: vertices unchanged", GA2_DISC_NAME, line);
        }

        void testVif()
        {
            const size_t listCounts[] = {1, 2, 3, 10, 62, 63, 64, 65, 100, 125, 126, 127, 128, 130, 200};
            uint64_t seed = 1;
            for (size_t n : listCounts)
                for (int32_t flag : {0, 1, 5, -1})
                    checkPackets(false, n, flag, seed++, __LINE__);
            const size_t fanCounts[] = {3, 4, 5, 10, 62, 63, 64, 65, 100, 123, 124, 125, 126, 130, 200};
            for (size_t n : fanCounts)
                for (int32_t flag : {0, 1, 7})
                    checkPackets(true, n, flag, seed++, __LINE__);
            // below the minimum nothing is written and the cursor stays
            for (size_t n : {0u, 1u, 2u})
            {
                const std::vector<Vert> v(n);
                writeVerts(kA, v);
                std::memset(mem(kB), 0, 0x40);
                wr32(kB + 8, kA);
                wr32(kB + 0xc, static_cast<uint32_t>(n));
                std::memset(mem(kD), 0xcc, 0x100);
                wr32(kC, kD);
                Axl_EmitVifVertexFanBatches(gptr<uint32_t>(kC), gp(kB), 0);
                GA2T_CHECK(rd32(kC) == kD && rd32(kD) == 0xccccccccu);
                if (n == 0)
                {
                    Axl_EmitVifVertexBatches(gptr<uint32_t>(kC), gp(kB), 0);
                    GA2T_CHECK(rd32(kC) == kD && rd32(kD) == 0xccccccccu);
                }
            }
            // the float conversions on their own: exact values around the boundaries (vertex field 0x2c is unscaled)
            {
                std::vector<Vert> v(3);
                for (auto &x : v)
                    std::memset(&x, 0, sizeof(x));
                const float probes[] = {0.0f, -0.0f, 1.9f, -1.9f, 255.5f, 256.0f, -1.0f, 2147483520.0f, 2147483648.0f, 3000000000.0f,
                                        4294967296.0f, -2147483648.0f, -4000000000.0f, 1.0e30f, -1.0e30f, fromBits(0x7fc00000u),
                                        fromBits(0xffc00000u), fromBits(0x7f800000u), fromBits(0xff800000u)};
                for (float p : probes)
                {
                    v[0].f2c = p;
                    v[0].f20 = p;
                    v[0].f24 = p;
                    v[0].f28 = p;
                    v[0].f10 = v[0].f14 = v[0].f18 = v[0].f1c = p / 4096.0f;
                    writeVerts(kA, v);
                    std::memset(mem(kB), 0, 0x40);
                    wr32(kB + 8, kA);
                    wr32(kB + 0xc, 1);
                    std::memset(mem(kD), 0xcc, 0x400);
                    wr32(kC, kD);
                    Axl_EmitVifVertexBatches(gptr<uint32_t>(kC), gp(kB), 0);
                    const std::vector<uint32_t> want = modelList(v, 0, false);
                    // only one vertex was given to the builder
                    std::vector<Vert> one(v.begin(), v.begin() + 1);
                    const std::vector<uint32_t> want1 = modelList(one, 0, false);
                    bool same = rd32(kC) == kD + 4u * static_cast<uint32_t>(want1.size());
                    for (size_t i = 0; i < want1.size() && same; ++i)
                        same = rd32(kD + 4u * static_cast<uint32_t>(i)) == want1[i];
                    GA2T_CHECK(same);
                    (void)want;
                }
            }
        }
    } // namespace

    int runN5C()
    {
        ::ga2test::installArena();
        const int before = counters().failures;
        testAccessors();
        testInit();
        testTables();
        testCg();
        testText();
        testPath();
        testTexture();
        testRandom();
        testVif();
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS

// Art-free tests of wave t14 (compiled once per disc): the event handlers, record and object initialisers, the free-list
// pool, the state reset, the 0x200-byte import and the path setter, on synthetic guest memory. Expected values are written
// out from the instruction listings (not by calling the function twice); the per-disc data addresses below are the
// lui/addiu sums of each disc's listing, which also checks the generated data header.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t14.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00c00000u;
        constexpr uint32_t kAux = 0x00d00000u;
        constexpr uint32_t kBuf = 0x00e00000u;
        constexpr uint32_t kPat = 0x55555555u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint32_t v) { uint16_t h = static_cast<uint16_t>(v); std::memcpy(mem(a), &h, 2); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void fill(uint32_t a, uint32_t bytes, uint8_t v) { std::memset(mem(a), v, bytes); }
        void putStr(uint32_t a, const char *s) { std::memcpy(mem(a), s, std::strlen(s) + 1); }
        uint32_t fbits(float f) { uint32_t v; std::memcpy(&v, &f, 4); return v; }

        constexpr uint32_t hi(uint32_t lui, int32_t off) { return (lui << 16) + static_cast<uint32_t>(off); }

        struct Addr
        {
            uint32_t w96, w134, w316, pairA, pairB, pairC, matrix, pool, listA, listB, records, obj441, vtbl487;
            uint32_t block, s80, s84, s88, s98, s9c, sb0, sbc, e44, e48, e4c, e940, zeroed, g, out, g2;
        };

        // The sums of lui + displacement in each disc's listing.
#if GA2_DISC_IS(ZETTAI)
        constexpr Addr e = {hi(0x4E, 0x67C8), hi(0x4E, 0x67D0), hi(0x7F, -0x6D40), hi(0x2B, 0x6618), hi(0x2B, 0x6620), hi(0x2B, 0x6628), hi(0x2B, 0x6900), hi(0x4E, 0x7108), hi(0x4F, -0x7778), hi(0x4F, -0x7768), hi(0x4F, -0x6F08), hi(0x2D, 0x3F80), 0, hi(0x2C, -0x3360), hi(0x2C, -0x3580), hi(0x2C, -0x357C), hi(0x2C, -0x3578), hi(0x2C, -0x3568), hi(0x2C, -0x3564), hi(0x2C, -0x3550), hi(0x2C, -0x3544), hi(0x7F, -0x52BC), hi(0x7F, -0x52B8), hi(0x7F, -0x52B4), hi(0x7F, -0x56C0), hi(0x2C, -0x34A0), hi(0x2C, -0x3160), hi(0x7F, -0x5680), hi(0x2E, -0x37E0)};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr Addr e = {hi(0x50, 0x4348), hi(0x50, 0x4350), hi(0x50, 0x6E08), hi(0x2D, 0x2B18), hi(0x2D, 0x2B20), hi(0x2D, 0x2B28), hi(0x2D, 0x2E00), hi(0x50, 0x4C88), hi(0x50, 0x6408), hi(0x50, 0x6418), hi(0x50, 0x6C78), hi(0x2F, 0x580), hi(0x2F, 0x5D8), hi(0x2E, -0x6E60), hi(0x2E, -0x7080), hi(0x2E, -0x707C), hi(0x2E, -0x7078), hi(0x2E, -0x7068), hi(0x2E, -0x7064), hi(0x2E, -0x7050), hi(0x2E, -0x7044), hi(0x51, -0x7778), hi(0x51, -0x7774), hi(0x51, -0x7770), hi(0x51, -0x7B80), hi(0x2E, -0x6FA0), hi(0x2E, -0x6C60), hi(0x51, -0x7B40), hi(0x30, -0x6FC0)};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr Addr e = {hi(0x4F, -0x7BB8), hi(0x4F, -0x7BB0), hi(0x7F, -0x50C0), hi(0x2C, -0x7EE8), hi(0x2C, -0x7EE0), hi(0x2C, -0x7ED8), hi(0x2C, -0x7C00), hi(0x4F, -0x7278), hi(0x4F, -0x5AF8), hi(0x4F, -0x5AE8), hi(0x4F, -0x5288), hi(0x2D, 0x5A80), 0, hi(0x2C, -0x1860), hi(0x2C, -0x1A80), hi(0x2C, -0x1A7C), hi(0x2C, -0x1A78), hi(0x2C, -0x1A68), hi(0x2C, -0x1A64), hi(0x2C, -0x1A50), hi(0x2C, -0x1A44), hi(0x7F, -0x363C), hi(0x7F, -0x3638), hi(0x7F, -0x3634), hi(0x7F, -0x3A40), hi(0x2C, -0x19A0), hi(0x2C, -0x1660), hi(0x7F, -0x3A00), hi(0x2E, -0x1C60)};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr Addr e = {hi(0x51, 0x2BC8), hi(0x51, 0x2BD0), hi(0x51, 0x5688), hi(0x2E, 0xB98), hi(0x2E, 0xBA0), hi(0x2E, 0xBA8), hi(0x2E, 0xE80), hi(0x51, 0x3508), hi(0x51, 0x4C88), hi(0x51, 0x4C98), hi(0x51, 0x54F8), hi(0x30, -0x1980), hi(0x30, -0x1928), hi(0x2E, 0x7220), hi(0x2E, 0x7000), hi(0x2E, 0x7004), hi(0x2E, 0x7008), hi(0x2E, 0x7018), hi(0x2E, 0x701C), hi(0x2E, 0x7030), hi(0x2E, 0x703C), hi(0x51, 0x7108), hi(0x51, 0x710C), hi(0x51, 0x7110), hi(0x51, 0x6D00), hi(0x2E, 0x70E0), hi(0x2E, 0x7420), hi(0x51, 0x6D40), hi(0x30, 0x72C0)};
#else // EIGOU_2
        constexpr Addr e = {hi(0x50, 0x57C8), hi(0x50, 0x57D0), hi(0x51, -0x7D78), hi(0x2D, 0x3B98), hi(0x2D, 0x3BA0), hi(0x2D, 0x3BA8), hi(0x2D, 0x3E80), hi(0x50, 0x6108), hi(0x50, 0x7888), hi(0x50, 0x7898), hi(0x51, -0x7F08), hi(0x2F, 0x1640), hi(0x2F, 0x1698), hi(0x2E, -0x5DB8), hi(0x2E, -0x6000), hi(0x2E, -0x5FFC), hi(0x2E, -0x5FF8), hi(0x2E, -0x5FE8), hi(0x2E, -0x5FE4), hi(0x2E, -0x5FD0), hi(0x2E, -0x5FC4), hi(0x51, -0x62F8), hi(0x51, -0x62F4), hi(0x51, -0x62F0), hi(0x51, -0x6700), hi(0x2E, -0x5EF8), hi(0x2E, -0x5BB8), hi(0x51, -0x66C0), hi(0x30, -0x5D70)};
#endif

        // Reference CRC-32 (reflected, polynomial 0xedb88320, initial 0xffffffff, complemented), bit by bit.
        uint32_t refCrc(const uint8_t *p, uint32_t n)
        {
            uint32_t c = 0xffffffffu;
            for (uint32_t i = 0; i < n; ++i)
            {
                c ^= p[i];
                for (int b = 0; b < 8; ++b)
                    c = (c & 1u) ? (c >> 1) ^ 0xedb88320u : c >> 1;
            }
            return ~c;
        }

        void testAddresses()
        {
            GA2T_CHECK(kData_Word_4e67c8 == e.w96 && kData_Word_4e67d0 == e.w134 && kData_Word_7e92c0 == e.w316);
            GA2T_CHECK(kData_PairA_2b6618 == e.pairA && kData_PairB_2b6620 == e.pairB && kData_PairC_2b6628 == e.pairC);
            GA2T_CHECK(kData_Matrix_2b6900 == e.matrix && kData_Pool_4e7108 == e.pool);
            GA2T_CHECK(kData_ListA_4e8888 == e.listA && kData_ListB_4e8898 == e.listB && kData_Records_4e90f8 == e.records);
            GA2T_CHECK(kData_Obj_2d3f80 == e.obj441);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(kData_Vtbl_C00487 == e.vtbl487);
#endif
            GA2T_CHECK(kData_Block_2bcca0 == e.block && kData_State_2bca80 == e.s80 && kData_State_2bca84 == e.s84);
            GA2T_CHECK(kData_State_2bca88 == e.s88 && kData_State_2bca98 == e.s98 && kData_State_2bca9c == e.s9c);
            GA2T_CHECK(kData_State_2bcab0 == e.sb0 && kData_State_2bcabc == e.sbc && kData_State_7ead44 == e.e44);
            GA2T_CHECK(kData_State_7ead48 == e.e48 && kData_State_7ead4c == e.e4c && kData_State_7ea940 == e.e940);
            GA2T_CHECK(kData_Words_2bcb60 == e.zeroed && kData_State_2bcea0 == e.g && kData_Block_7ea980 == e.out);
            GA2T_CHECK(kData_Word_2dc820 == e.g2);
            GA2T_CHECK(e.zeroed + 0x140u == e.block); // the 0x50 cleared words end where the block starts
        }

        // ------------------------------------------------------------------------------------------ event handlers

        struct Args
        {
            int64_t a0, a1;
            bool fires;
        };
        const Args kArgs[] = {{1, 0xffff, true},  {0, 0xffff, false}, {2, 0xffff, false}, {1, 0xfffe, false},
                              {1, 0, false},      {1, -1, false},     {1, 0x1ffff, false}, {-1, 0xffff, false},
                              {1, 0x100000000ll + 0xffff, false}, {0x100000000ll + 1, 0xffff, false},
                              {-0x7fffffff00000000ll + 1, 0xffff, false}, {1, 0x7fff00000000ffffll, false}};

        template <class F>
        void checkWordHandler(uint32_t addr, F fn)
        {
            for (const Args &a : kArgs)
            {
                fill(addr - 8, 0x14, 0x55);
                W32(addr, 0x8badf00du);
                fn(a.a0, a.a1);
                GA2T_CHECK(R32(addr) == (a.fires ? 0u : 0x8badf00du));
                GA2T_CHECK(R32(addr - 4) == kPat && R32(addr + 4) == kPat && R32(addr - 8) == kPat && R32(addr + 8) == kPat);
            }
        }

        void testEvents()
        {
            checkWordHandler(e.w96, Common_ClearWordOnEvent1FFFF_4e67c8);
            checkWordHandler(e.w134, Common_ClearWordOnEvent1FFFF_4e67d0);
            checkWordHandler(e.w316, Common_ClearWordOnEvent1FFFF_7e92c0);

            // C00299: three pairs of words (adjacent on the discs where the objects are)
            for (const Args &a : kArgs)
            {
                const uint32_t lo = e.pairA < e.pairB ? e.pairA : e.pairB;
                fill(lo - 0x10, 0x50, 0x55);
                const uint32_t addrs[6] = {e.pairA, e.pairA + 4, e.pairB, e.pairB + 4, e.pairC, e.pairC + 4};
                for (uint32_t x : addrs)
                    W32(x, 0x8badf00du);
                Common_ClearWordPairsOnEvent1FFFF(a.a0, a.a1);
                for (uint32_t x : addrs)
                    GA2T_CHECK(R32(x) == (a.fires ? 0u : 0x8badf00du));
                GA2T_CHECK(R32(e.pairA - 4) == kPat && R32(e.pairC + 8) == kPat);
            }

            // C00754: the identity matrix
            for (const Args &a : kArgs)
            {
                fill(e.matrix - 0x10, 0x70, 0x77);
                Common_InitIdentityMatrixOnEvent1FFFF(a.a0, a.a1);
                for (uint32_t i = 0; i < 16; ++i)
                {
                    const uint32_t expect = a.fires ? ((i % 5 == 0) ? 0x3f800000u : 0u) : 0x77777777u;
                    GA2T_CHECK(R32(e.matrix + 4 * i) == expect);
                }
                GA2T_CHECK(R32(e.matrix - 4) == 0x77777777u && R32(e.matrix + 0x40) == 0x77777777u);
            }
        }

        // ------------------------------------------------------------------------------------------ indexed words

        void testIndexedWords()
        {
            // flag != 0: bit 0 set
            fill(kObj, 0x2000, 0x55);
            W32(kAux, 2u);
            W32(kAux + 4, 5u);
            W32(kAux + 8, 2u);
            W32(kAux + 12, 0xffffffffu); // -1: the word at +0xc2c
            W32(kObj + 0xc30 + 8, 0x10u);
            W32(kObj + 0xc30 + 20, 0xfffffffeu);
            W32(kObj + 0xc2c, 0x20u);
            Common_SetBit0OfIndexedWords(gptr<void>(kObj), 1, gptr<int32_t>(kAux), 4);
            GA2T_CHECK(R32(kObj + 0xc30 + 8) == 0x11u);
            GA2T_CHECK(R32(kObj + 0xc30 + 20) == 0xffffffffu);
            GA2T_CHECK(R32(kObj + 0xc2c) == 0x21u);
            GA2T_CHECK(R32(kObj + 0xc30) == kPat && R32(kObj + 0xc30 + 12) == kPat && R32(kObj + 0xc28) == kPat);

            // any non-zero flag counts (the original tests the whole register)
            W32(kObj + 0xc30 + 8, 0x10u);
            Common_SetBit0OfIndexedWords(gptr<void>(kObj), -7, gptr<int32_t>(kAux), 1);
            GA2T_CHECK(R32(kObj + 0xc30 + 8) == 0x11u);
            // a flag whose low 32 bits are zero but whose upper half is not is still non-zero
            W32(kObj + 0xc30 + 8, 0x10u);
            Common_SetBit0OfIndexedWords(gptr<void>(kObj), 0x100000000ll, gptr<int32_t>(kAux), 1);
            GA2T_CHECK(R32(kObj + 0xc30 + 8) == 0x11u);

            // flag 0: bit 0 cleared, the others kept
            W32(kObj + 0xc30 + 8, 0xffffffffu);
            W32(kObj + 0xc30 + 20, 0x12345679u);
            W32(kObj + 0xc2c, 0x1u);
            Common_SetBit0OfIndexedWords(gptr<void>(kObj), 0, gptr<int32_t>(kAux), 4);
            GA2T_CHECK(R32(kObj + 0xc30 + 8) == 0xfffffffeu);
            GA2T_CHECK(R32(kObj + 0xc30 + 20) == 0x12345678u);
            GA2T_CHECK(R32(kObj + 0xc2c) == 0u);

            // a count of 0 or less touches nothing
            W32(kObj + 0xc30 + 8, 0xffffffffu);
            Common_SetBit0OfIndexedWords(gptr<void>(kObj), 0, gptr<int32_t>(kAux), 0);
            Common_SetBit0OfIndexedWords(gptr<void>(kObj), 0, gptr<int32_t>(kAux), -3);
            GA2T_CHECK(R32(kObj + 0xc30 + 8) == 0xffffffffu);
        }

        // ------------------------------------------------------------------------------------------ list and records

        void testPool()
        {
            const uint32_t poolEnd = e.pool + 0x20u * 0xbcu;
            GA2T_CHECK(poolEnd == e.listA); // the pool ends where the list words start (all five listings)
            fill(e.pool, 0x20u * 0xbcu + 0x40u, 0xcd);
            Common_InitFreeListPool32();
            for (uint32_t i = 0; i < 0x20u; ++i)
            {
                const uint32_t en = e.pool + i * 0xbcu;
                GA2T_CHECK(R32(en) == i);
                GA2T_CHECK(R32(en + 4) == 0u);
                GA2T_CHECK(R32(en + 0xb8) == (i < 0x1fu ? en + 0xbcu : 0u));
                GA2T_CHECK(R32(en + 8) == 0xcdcdcdcdu && R32(en + 0xb4) == 0xcdcdcdcdu);
            }
            GA2T_CHECK(R32(e.listA) == 0u && R32(e.listA + 4) == 0u && R32(e.listA + 8) == 0u);
            GA2T_CHECK(R32(e.listA + 0xc) == 0xcdcdcdcdu);
            GA2T_CHECK(R32(e.listB) == 0x20u && R32(e.listB + 4) == e.pool && R32(e.listB + 8) == e.pool + 0x1fu * 0xbcu);
            GA2T_CHECK(R32(e.listB + 0xc) == 0xcdcdcdcdu);

            // a second call starts from a cleared header again
            Common_InitFreeListPool32();
            GA2T_CHECK(R32(e.listB) == 0x20u && R32(e.pool + 0xb8) == e.pool + 0xbcu && R32(e.pool + 0x1fu * 0xbcu + 0xb8) == 0u);
        }

        void testRecords()
        {
            fill(e.records - 8, 0x28 * 9 + 0x10, 0x55);
            Common_InitRecords28x8();
            for (uint32_t r = 0; r < 8; ++r)
            {
                const uint32_t b = e.records + r * 0x28u;
                for (uint32_t o = 0; o < 0x28; o += 4)
                {
                    uint32_t expect = 0;
                    if (o == 0x18)
                        expect = 0xffffffffu;
                    else if (o == 0x20)
                        expect = kPat;
                    GA2T_CHECK(R32(b + o) == expect);
                }
            }
            GA2T_CHECK(R32(e.records - 4) == kPat && R32(e.records + 8 * 0x28) == kPat);
        }

        // ------------------------------------------------------------------------------------------ small objects

        void testSmall()
        {
            // C00138
            fill(kObj, 0x40, 0x55);
            Common_ClearWordsC4And8(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj) == kPat && R32(kObj + 4) == 0u && R32(kObj + 8) == 0u && R32(kObj + 0xc) == 0u && R32(kObj + 0x10) == kPat);

            // C00306
            fill(kObj, 0x40, 0x55);
            Common_SetWord4_C00306(gptr<void>(kObj), 0xdeadbeefu);
            GA2T_CHECK(R32(kObj) == kPat && R32(kObj + 4) == 0xdeadbeefu && R32(kObj + 8) == kPat);

            // C00308
            W32(kObj + 0x28, 0x00123450u);
            GA2T_CHECK(Common_GetEntryAddress8(gptr<void>(kObj), 3).addr == 0x00123468u);
            GA2T_CHECK(Common_GetEntryAddress8(gptr<void>(kObj), 0).addr == 0x00123450u);
            GA2T_CHECK(Common_GetEntryAddress8(gptr<void>(kObj), -2).addr == 0x00123440u);

            // C00441: the float block
            fill(kObj, 0x100, 0x55);
            Common_InitFloatBlock80(gptr<void>(kObj));
            const uint32_t one = 0x3f800000u, f2 = 0x3e4ccccc, f8 = 0x3f4ccccc, f7 = 0x3f333333u;
            for (uint32_t o = 0; o <= 0x84; o += 4)
            {
                uint32_t expect = 0;
                switch (o)
                {
                case 0x00: expect = f7; break;
                case 0x04: expect = one; break;
                case 0x08: expect = f2; break;
                case 0x30: case 0x34: case 0x38: expect = f8; break;
                case 0x60: case 0x64: case 0x68: expect = one; break;
                case 0x6c: expect = kPat; break; // not written
                case 0x70: case 0x74: case 0x78: expect = f2; break;
                case 0x7c: expect = one; break;
                case 0x80: expect = e.obj441; break;
                case 0x84: expect = kPat; break;
                default: expect = 0; break;
                }
                GA2T_CHECK(R32(kObj + o) == expect);
            }

            // C00444
            fill(kObj, 0x100, 0x55);
            W32(kAux, 0x11111111u);
            W32(kAux + 4, 0x22222222u);
            W32(kAux + 8, 0x33333333u);
            W32(kAux + 12, 0x44444444u);
            Common_CopyFloats4To70(gptr<void>(kObj), gptr<const void>(kAux));
            GA2T_CHECK(R32(kObj + 0x70) == 0x11111111u && R32(kObj + 0x74) == 0x22222222u);
            GA2T_CHECK(R32(kObj + 0x78) == 0x33333333u && R32(kObj + 0x7c) == 0x44444444u);
            GA2T_CHECK(R32(kObj + 0x6c) == kPat && R32(kObj + 0x80) == kPat);

            // C00460
            fill(kObj, 0x40, 0x55);
            Common_ResetWords0To18(gptr<void>(kObj));
            for (uint32_t o = 0; o <= 0x1c; o += 4)
                GA2T_CHECK(R32(kObj + o) == (o == 0x18 ? 0xffffffffu : o == 0x1c ? kPat : 0u));
            GA2T_CHECK(R32(kObj - 4) == 0u && R32(kObj + 0x20) == kPat); // (the arena before kObj is zero)

            // C00474: the record at +4
            fill(kObj, 0x40, 0x55);
            fill(kAux, 0x40, 0x66);
            W32(kObj + 4, kAux);
            W32(kAux + 0, 0u); // first word zero: nothing happens
            Common_UpdateStateWord8(gptr<void>(kObj));
            GA2T_CHECK(R32(kAux + 8) == 0x66666666u);
            W32(kAux + 0, 1u);
            W32(kAux + 4, 1u); // +4 == 1: +8 = 1
            Common_UpdateStateWord8(gptr<void>(kObj));
            GA2T_CHECK(R32(kAux + 8) == 1u);
            W32(kAux + 4, 0u); // anything else: +8 = 2
            Common_UpdateStateWord8(gptr<void>(kObj));
            GA2T_CHECK(R32(kAux + 8) == 2u);
            W32(kAux + 8, 0u);
            W32(kAux + 4, 0xffffffffu);
            Common_UpdateStateWord8(gptr<void>(kObj));
            GA2T_CHECK(R32(kAux + 8) == 2u && R32(kAux + 0xc) == 0x66666666u);
            W32(kAux + 0, 0xffffffffu); // any non-zero first word
            W32(kAux + 4, 1u);
            Common_UpdateStateWord8(gptr<void>(kObj));
            GA2T_CHECK(R32(kAux + 8) == 1u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            // C00487
            fill(kObj, 0x40, 0x55);
            Common_InitObjectWithTable1C(gptr<void>(kObj));
            for (uint32_t o = 0; o <= 0x20; o += 4)
            {
                uint32_t expect = 0;
                if (o == 0)
                    expect = e.vtbl487;
                else if (o == 0x1c)
                    expect = 0x3f800000u;
                else if (o == 0x20)
                    expect = kPat;
                GA2T_CHECK(R32(kObj + o) == expect);
            }

            // C00493: min(value, 5.0)
            const float cases[] = {0.0f, 1.0f, -3.5f, 4.999f, 5.0f, 5.001f, 6.5f, 1000.0f};
            const float want[] = {0.0f, 1.0f, -3.5f, 4.999f, 5.0f, 5.0f, 5.0f, 5.0f};
            for (int i = 0; i < 8; ++i)
            {
                fill(kObj, 0x40, 0x55);
                Common_SetFloat18Max5(gptr<void>(kObj), cases[i]);
                GA2T_CHECK(R32(kObj + 0x18) == fbits(want[i]));
                GA2T_CHECK(R32(kObj + 0x14) == kPat && R32(kObj + 0x1c) == kPat);
            }
#endif

            // C00713
            fill(kObj, 0x40, 0x55);
            Common_InitHalfFloatRecord(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj) == 0u && R32(kObj + 4) == 0u && R32(kObj + 8) == 0x80000000u && R32(kObj + 0xc) == 0x3f000000u);
            GA2T_CHECK(R32(kObj + 0x10) == kPat);

            // C00862, C00889: no effect
            fill(kObj, 0x40, 0x55);
            Common_EmptyFn862();
            Common_EmptyFn889();
            GA2T_CHECK(R32(kObj) == kPat);

            // C00925
            fill(kObj, 0xc0, 0x55);
            Common_ClearBlock80And90(gptr<void>(kObj));
            for (uint32_t o = 0; o < 0xa0; o += 4)
            {
                uint32_t expect = kPat;
                if (o == 0)
                    expect = 0x55555500u; // the low byte only
                else if (o == 0x84 || o == 0x88 || o == 0x8c || o == 0x94 || o == 0x98 || o == 0x9c)
                    expect = 0u;
                GA2T_CHECK(R32(kObj + o) == expect);
            }
            GA2T_CHECK(R32(kObj + 0x80) == kPat && R32(kObj + 0x90) == kPat);
        }

        void testMatrixTail()
        {
            // C00911 forwards to Common_SetMatrixSource
            constexpr uint32_t src = kAux + 0x2000, mat = kAux + 0x3000;
            fill(src, 0x40, 0x77);
            Common_SetMatrixSourceTail(gptr<void>(src), gptr<void>(mat), 3);
            GA2T_CHECK(R32(src + 0x20) == mat && R32(src + 0x24) == 3u);
            GA2T_CHECK(R32(src) == 0x77777777u && R32(src + 0x10) == 0x77777777u);
            installContext();
            fill(src, 0x40, 0x77);
            for (uint32_t i = 0; i < 16; ++i)
                W32(mat + i * 4, 0);
            W32(mat + 0x00, 0x3f800000u);
            W32(mat + 0x14, 0x3f800000u);
            W32(mat + 0x28, 0x3f800000u);
            W32(mat + 0x30, 0x3f800000u);
            W32(mat + 0x34, 0x40000000u);
            W32(mat + 0x38, 0x40400000u);
            W32(mat + 0x3c, 0x3f800000u);
            Common_SetMatrixSourceTail(gptr<void>(src), gptr<void>(mat), 0);
            GA2T_CHECK(R32(src + 0x20) == mat && R32(src + 0x24) == 0u);
            GA2T_CHECK(R32(src + 0x0) == 0xbf800000u && R32(src + 0x4) == 0xc0000000u && R32(src + 0x8) == 0xc0400000u);
            GA2T_CHECK(R32(src + 0x10) == 0u && R32(src + 0x14) == 0u && R32(src + 0x18) == 0u);
        }

        // ------------------------------------------------------------------------------------------ state and import

        void testReset()
        {
            const uint32_t spots[] = {e.s80, e.s84, e.s88, e.s98, e.s9c, e.sb0, e.sbc, e.e44, e.e48, e.e4c, e.e940};
            for (int variant = 0; variant < 4; ++variant)
            {
                const int32_t counts[4] = {3, 1, 0, -2};
                const int32_t count = counts[variant];
                for (uint32_t s : spots)
                    W32(s, 0x99999999u);
                fill(kBuf, 0x200, 0x77);
                W32(e.block + 0x1f0, static_cast<uint32_t>(count));
                W32(e.block + 0x1f4, kBuf);
                GA2T_CHECK(Common_ResetSettingsState() == 1);
                GA2T_CHECK(R32(e.s80) == 2u && R32(e.s84) == 7u && R32(e.s88) == 0x31u);
                GA2T_CHECK(R32(e.s98) == 0xffffffffu && R32(e.s9c) == 0xffffffffu);
                GA2T_CHECK(R32(e.sb0) == 0u && R32(e.sbc) == 0u);
                GA2T_CHECK(R32(e.e44) == 1u && R32(e.e48) == 1u && R32(e.e4c) == 0u && R32(e.e940) == 0u);
                // the +0x20 word of each of the first `count` 0x24-byte entries (the block lies at kBuf: entry i at +0x20 + 0x24 i)
                for (uint32_t i = 0; i < 8; ++i)
                {
                    const bool cleared = static_cast<int32_t>(i) < (count > 0 ? count : 0);
                    GA2T_CHECK(R32(kBuf + 0x20 + 0x24 * i) == (cleared ? 0u : 0x77777777u));
                    GA2T_CHECK(R32(kBuf + 0x24 + 0x24 * i) == 0x77777777u);
                }
            }
        }

        void putImage(uint32_t base)
        {
            // The 0x200-byte image: a byte pattern, then the fields the function reads, then the strings.
            for (uint32_t i = 0; i < 0x200; ++i)
                *mem(base + i) = static_cast<uint8_t>(i * 7 + 3);
            W32(base + 0x1d8, 0x25u); // length of the first range
            W32(base + 0x1e8, kAux + 1u); // its address (odd: the checksum is stored unaligned)
            W32(base + 0x1d4, 0x20u); // length of the second range
            W32(base + 0x1e0, kAux + 0x400u);
            W32(base + 0x1ec, 0xcafef00du);
            W16(base + 0xa4, 0xbeefu);
            W32(base + 0xa8, 0x01020304u);
            putStr(base + 0x60, "first string");
            putStr(base + 0x15c, "second");
            putStr(base + 0x17c, "third one");
            putStr(base + 0x19c, "fourth");
        }

        void runImport(uint32_t imageAddr)
        {
            fill(kAux, 0x800, 0x31);
            for (uint32_t i = 0; i < 0x25; ++i)
                *mem(kAux + 1 + i) = static_cast<uint8_t>(0x80 + i * 3);
            for (uint32_t i = 0; i < 0x20; ++i)
                *mem(kAux + 0x400 + i) = static_cast<uint8_t>(0x10 + i * 5);
            fill(e.zeroed - 8, 0x150, 0xcc);
            fill(e.out - 8, 0x3c4 + 0x10, 0xee);
            W32(e.g2, 0xa1b2c3d4u);
            W32(e.g, 0xffffffffu);
            putImage(imageAddr);
            // expected checksums over the source ranges, computed before the call (the call stores them into the ranges)
            const uint32_t crc1 = refCrc(mem(kAux + 1), 0x25 - 4);
            const uint32_t crc2 = refCrc(mem(kAux + 0x400), 0x20 - 4);
            uint8_t img[0x200];
            std::memcpy(img, mem(imageAddr), 0x200);
            uint8_t auxBefore[0x800];
            std::memcpy(auxBefore, mem(kAux), 0x800);

            const gptr<char> r = Common_ImportBuffer200(gptr<const void>(imageAddr));

            // the cleared words and the copy
            for (uint32_t i = 0; i < 0x50; ++i)
                GA2T_CHECK(R32(e.zeroed + 4 * i) == 0u);
            GA2T_CHECK(R32(e.zeroed - 4) == 0xccccccccu);
            GA2T_CHECK(std::memcmp(mem(e.block), img, 0x200) == 0);
            GA2T_CHECK(R32(e.g) == 0xcafef00du);
            // the two checksums, stored (unaligned) in the last four bytes of their ranges
            GA2T_CHECK(R32(kAux + 1 + 0x25 - 4) == crc1);
            GA2T_CHECK(R32(kAux + 0x400 + 0x20 - 4) == crc2);
            GA2T_CHECK(std::memcmp(mem(kAux), auxBefore, 0x21) == 0); // nothing before the stored word changed
            GA2T_CHECK(std::memcmp(mem(kAux + 0x25 + 1), auxBefore + 0x26, 0x400 - 0x26) == 0);
            GA2T_CHECK(R32(kAux + 0x400 + 0x1c + 4) == 0x31313131u);
            // the output block
            uint8_t want[0x3c4];
            std::memset(want, 0, sizeof want);
            const uint32_t g2 = 0xa1b2c3d4u;
            std::memcpy(want + 0, &g2, 4);
            std::memcpy(want + 6, img + 0xa4, 2);
            std::memcpy(want + 0xc, img + 0xa8, 4);
            std::memcpy(want + 0x10, img + 0xac, 0xb0);
            std::strcpy(reinterpret_cast<char *>(want + 0xc0), "first string");
            std::strcpy(reinterpret_cast<char *>(want + 0x104), "second");
            std::strcpy(reinterpret_cast<char *>(want + 0x144), "third one");
            std::strcpy(reinterpret_cast<char *>(want + 0x184), "fourth");
            GA2T_CHECK(std::memcmp(mem(e.out), want, 0x3c4) == 0);
            GA2T_CHECK(R32(e.out - 4) == 0xeeeeeeeeu && R32(e.out + 0x3c4) == 0xeeeeeeeeu);
            GA2T_CHECK(r.addr == e.out + 0x184u);
        }

        void testImport()
        {
            runImport(kBuf);      // the 8-byte aligned copy loop
            runImport(kBuf + 1u); // the unaligned one
            runImport(kBuf + 4u);
        }

        // ------------------------------------------------------------------------------------------ path setter

        uint32_t setPath(const char *s, uint32_t prevByte)
        {
            fill(kObj, 0x100, 0x55);
            fill(kAux, 0x80, 0x66);
            *mem(kAux) = static_cast<uint8_t>(prevByte);
            putStr(kAux + 1, s);
            return static_cast<uint32_t>(Common_SetPathWithTrailingSlash(gptr<void>(kObj), gptr<const char>(kAux + 1)));
        }

        void testPath()
        {
            // a null path
            fill(kObj, 0x100, 0x55);
            GA2T_CHECK(Common_SetPathWithTrailingSlash(gptr<void>(kObj), gptr<const char>(0u)) == 1);
            GA2T_CHECK(R8(kObj + 0x3c) == 0u && R8(kObj + 0x3d) == 0x55u && R8(kObj + 0x3b) == 0x55u);

            // no trailing slash: copied, '/' and terminator appended
            GA2T_CHECK(setPath("abc", 0) == 1);
            GA2T_CHECK(R8(kObj + 0x3c) == 'a' && R8(kObj + 0x3d) == 'b' && R8(kObj + 0x3e) == 'c' && R8(kObj + 0x3f) == '/');
            GA2T_CHECK(R8(kObj + 0x40) == 0u && R8(kObj + 0x41) == 0x55u && R8(kObj + 0x3b) == 0x55u);
            // a trailing slash: copied and terminated
            GA2T_CHECK(setPath("abc/", 0) == 1);
            GA2T_CHECK(R8(kObj + 0x3c) == 'a' && R8(kObj + 0x3f) == '/' && R8(kObj + 0x40) == 0u && R8(kObj + 0x41) == 0x55u);
            // the empty string: the byte before it decides
            GA2T_CHECK(setPath("", 'x') == 1);
            GA2T_CHECK(R8(kObj + 0x3c) == '/' && R8(kObj + 0x3d) == 0u && R8(kObj + 0x3e) == 0x55u);
            GA2T_CHECK(setPath("", '/') == 1);
            GA2T_CHECK(R8(kObj + 0x3c) == 0u && R8(kObj + 0x3d) == 0x55u);
            GA2T_CHECK(setPath("", 0xff) == 1); // a negative byte (lb) is not '/'
            GA2T_CHECK(R8(kObj + 0x3c) == '/' && R8(kObj + 0x3d) == 0u);

            // the length limits (the buffer holds 0x20 bytes)
            char s[0x30];
            auto build = [&](uint32_t n, bool slash) {
                for (uint32_t i = 0; i < n; ++i)
                    s[i] = static_cast<char>('A' + (i % 26));
                if (slash && n > 0)
                    s[n - 1] = '/';
                s[n] = 0;
            };
            build(0x1e, false); // 0x1e + 1 < 0x20: fits
            GA2T_CHECK(setPath(s, 0) == 1);
            GA2T_CHECK(R8(kObj + 0x3c) == 'A' && R8(kObj + 0x3c + 0x1d) == static_cast<uint32_t>('A' + (0x1d % 26)));
            GA2T_CHECK(R8(kObj + 0x3c + 0x1e) == '/' && R8(kObj + 0x3c + 0x1f) == 0u && R8(kObj + 0x3c + 0x20) == 0x55u);
            build(0x1f, false); // 0x1f + 1 == 0x20: refused, nothing written
            GA2T_CHECK(setPath(s, 0) == 0);
            GA2T_CHECK(R8(kObj + 0x3c) == 0x55u && R8(kObj + 0x3d) == 0x55u);
            build(0x1f, true); // a slash at 0x1f characters fits
            GA2T_CHECK(setPath(s, 0) == 1);
            GA2T_CHECK(R8(kObj + 0x3c + 0x1e) == '/' && R8(kObj + 0x3c + 0x1f) == 0u && R8(kObj + 0x3c + 0x20) == 0x55u);
            build(0x20, true); // 0x20 characters: refused
            GA2T_CHECK(setPath(s, 0) == 0);
            GA2T_CHECK(R8(kObj + 0x3c) == 0x55u);
            build(0x40 - 0x11, false);
            GA2T_CHECK(setPath(s, 0) == 0);
            GA2T_CHECK(R8(kObj + 0x3c) == 0x55u);
        }
    } // namespace

    int runWt14Small()
    {
        installArena();
        const int before = counters().failures;
        testAddresses();
        testEvents();
        testIndexedWords();
        testPool();
        testRecords();
        testSmall();
        testMatrixTail();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt14Small);

    int runWt14State()
    {
        installArena();
        const int before = counters().failures;
        testReset();
        testImport();
        testPath();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt14State);
} // namespace tests
GA2_END_DISC_NS

// Art-free tests of wave t5 (compiled once per disc): the small common-library functions, the table and image helpers and
// the list/record functions, on synthetic guest memory. Expected values are written out from the instruction listings (not
// by calling the function twice); the per-disc data addresses and object offsets are the ones the listings use, which also
// checks the generated data headers.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t5.h"
#include "ga2/fpu.h"
#include "test_support.h"
#include "w_t36_support.h"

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

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint32_t v) { uint16_t h = static_cast<uint16_t>(v); std::memcpy(mem(a), &h, 2); }
        void fill(uint32_t a, uint32_t bytes, uint8_t v) { std::memset(mem(a), v, bytes); }
        void putStr(uint32_t a, const char *s) { std::memcpy(mem(a), s, std::strlen(s) + 1); }
        constexpr uint32_t kPat = 0x55555555u;

        // Data addresses as the listings of each disc compute them (lui/addiu pairs), independent of the generated headers.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t eWord = 0x2bca84u, eCount = 0x2bcaa4u, eNames = 0x7ea420u, eCrcFlag = 0x2bcea4u, eCrcTab = 0x7eaf70u;
        constexpr uint32_t eCtlA = 0x7e9388u, eCtlW = 0x7e9350u, eDevA = 0x2b6848u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t eWord = 0x2d8f84u, eCount = 0x2d8fa4u, eNames = 0x507f60u, eCrcFlag = 0x2d93a4u, eCrcTab = 0x508ab8u;
        constexpr uint32_t eCtlA = 0x506ec8u, eCtlW = 0x506e90u, eDevA = 0x2d2d48u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t eWord = 0x2be584u, eCount = 0x2be5a4u, eNames = 0x7ec0a0u, eCrcFlag = 0x2be9a4u, eCrcTab = 0x7ecbf0u;
        constexpr uint32_t eCtlA = 0x7eb008u, eCtlW = 0x7eafd0u, eDevA = 0x2b8348u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t eWord = 0x2e7004u, eCount = 0x2e7024u, eNames = 0x5167e0u, eCrcFlag = 0x2e7424u, eCrcTab = 0x517338u;
        constexpr uint32_t eCtlA = 0x515748u, eCtlW = 0x515710u, eDevA = 0x2e0dc8u;
#else // EIGOU_2
        constexpr uint32_t eWord = 0x2da004u, eCount = 0x2da024u, eNames = 0x5093e0u, eCrcFlag = 0x2da44cu, eCrcTab = 0x509f38u;
        constexpr uint32_t eCtlA = 0x508348u, eCtlW = 0x508310u, eDevA = 0x2d3dc8u;
#endif

        void testAddresses()
        {
            GA2T_CHECK(kData_Word_2bca84 == eWord && kData_Word_2bca88 == eWord + 4);
            GA2T_CHECK(kData_NamedTableCount_2bcaa4 == eCount);
            GA2T_CHECK(kData_NamedTableEntries_7ea410 + 0x10u == eNames);
            GA2T_CHECK(kData_CrcTableReady_2bcea4 == eCrcFlag && kData_CrcTable_7eaf70 == eCrcTab);
            GA2T_CHECK(kData_CtlResetTripleA_7e9388 == eCtlA && kData_CtlResetTripleB_7e93a0 == eCtlA + 0x18u);
            GA2T_CHECK(kData_CtlResetTripleC_7e93b8 == eCtlA + 0x30u);
            GA2T_CHECK(kData_DeviceControllerWordBuffer == eCtlW && kData_CtlResetWords_7e9360 == eCtlW + 0x10u);
            GA2T_CHECK(kData_CtlResetWords_7e9370 == eCtlW + 0x20u && kData_CtlResetWords_7e9380 == eCtlW + 0x30u);
            GA2T_CHECK(kData_DeviceControllerTableA == eDevA && kData_DeviceControllerTableB == eDevA + 8u);
        }

        // ------------------------------------------------------------------------------------------ small functions

        void testSmall()
        {
            fill(kObj, 0x100, 0x55);
            Common_SetWord0ToMinus1(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj) == 0xffffffffu && R32(kObj + 4) == kPat);
            GA2T_CHECK(Common_GetConst600000() == 0x600000u);

            // C00509: the word at +4 of the object the word at +0 points to
            W32(kObj, kAux);
            W32(kAux + 4, 0x8badf00du);
            GA2T_CHECK(Common_GetWord4OfWord0(gptr<void>(kObj)) == 0x8badf00du);

            // C00344
            fill(kObj, 0x100, 0x55);
            Common_ClearWords16AndFlag(gptr<void>(kObj));
            for (uint32_t o = 0; o < 0x40; o += 4)
                GA2T_CHECK(R32(kObj + o) == 0u);
            GA2T_CHECK(R32(kObj + 0x40) == 0u && R32(kObj + 0x44) == 0u && R32(kObj + 0x48) == 0u && R32(kObj + 0x4c) == 1u);
            GA2T_CHECK(R32(kObj + 0x50) == kPat && R32(kObj - 4) == 0u);

            // C06075: CSceneControl slot 3
            fill(kObj, 0x40, 0x55);
            CSceneControl_vfn_3(gptr<void>(kObj), 0x11111111u, 0x22222222u, 0x33333333u);
            GA2T_CHECK(R32(kObj + 4) == 1u && R32(kObj + 8) == 0x11111111u && R32(kObj + 0xc) == 0x22222222u);
            GA2T_CHECK(R32(kObj + 0x10) == 0x33333333u && R32(kObj) == kPat && R32(kObj + 0x14) == kPat);

            // C00744 / C00745: output pointers, each optional
            fill(kObj, 0x100, 0);
            W32(kObj + 0x80, 0xaaaa0080u);
            W32(kObj + 0x84, 0xaaaa0084u);
            W32(kObj + 0xa0, 0xbbbb00a0u);
            W32(kObj + 0xa4, 0xbbbb00a4u);
            W32(kObj + 0xa8, 0xbbbb00a8u);
            W32(kAux, 1);
            W32(kAux + 4, 2);
            GA2T_CHECK(Common_GetWordPair80(gptr<void>(kObj), gptr<uint32_t>(kAux), gptr<uint32_t>(kAux + 4)).addr == kObj + 0xc0);
            GA2T_CHECK(R32(kAux) == 0xaaaa0080u && R32(kAux + 4) == 0xaaaa0084u);
            W32(kAux, 1);
            W32(kAux + 4, 2);
            GA2T_CHECK(Common_GetWordPair80(gptr<void>(kObj), gptr<uint32_t>(0u), gptr<uint32_t>(kAux + 4)).addr == kObj + 0xc0);
            GA2T_CHECK(R32(kAux) == 1u && R32(kAux + 4) == 0xaaaa0084u);
            W32(kAux + 4, 2);
            GA2T_CHECK(Common_GetWordPair80(gptr<void>(kObj), gptr<uint32_t>(kAux), gptr<uint32_t>(0u)).addr == kObj + 0xc0);
            GA2T_CHECK(R32(kAux) == 0xaaaa0080u && R32(kAux + 4) == 2u);
            W32(kAux, 1);
            GA2T_CHECK(Common_GetWordPairA4(gptr<void>(kObj), gptr<uint32_t>(kAux), gptr<uint32_t>(kAux + 4)) == 0xbbbb00a0u);
            GA2T_CHECK(R32(kAux) == 0xbbbb00a4u && R32(kAux + 4) == 0xbbbb00a8u);
            W32(kAux, 1);
            W32(kAux + 4, 2);
            GA2T_CHECK(Common_GetWordPairA4(gptr<void>(kObj), gptr<uint32_t>(0u), gptr<uint32_t>(kAux + 4)) == 0xbbbb00a0u);
            GA2T_CHECK(R32(kAux) == 1u && R32(kAux + 4) == 0xbbbb00a8u);
            W32(kAux + 4, 2);
            GA2T_CHECK(Common_GetWordPairA4(gptr<void>(kObj), gptr<uint32_t>(kAux), gptr<uint32_t>(0u)) == 0xbbbb00a0u);
            GA2T_CHECK(R32(kAux) == 0xbbbb00a4u && R32(kAux + 4) == 2u);

            // C00335: CDeviceController slot 3 = (~tableA[i] & tableB[i]) & mask
            W32(kObj + 4, 1);
            W32(eDevA + 4, 0x000000ffu);
            W32(eDevA + 8 + 4, 0x0000f0f0u);
            GA2T_CHECK(CDeviceController_vfn_3(gptr<void>(kObj), 0xffffu) == 0xf000u);
            GA2T_CHECK(CDeviceController_vfn_3(gptr<void>(kObj), 0x0ff0u) == 0x0000u);
            GA2T_CHECK(CDeviceController_vfn_3(gptr<void>(kObj), 0xf0000000u) == 0u);
            W32(eDevA + 4, 0x80000000u);
            W32(eDevA + 8 + 4, 0xc0000001u);
            GA2T_CHECK(CDeviceController_vfn_3(gptr<void>(kObj), 0xffffffffu) == 0x40000001u);
            W32(kObj + 4, 0);
            W32(eDevA, 0);
            W32(eDevA + 8, 0x12345678u);
            GA2T_CHECK(CDeviceController_vfn_3(gptr<void>(kObj), 0xffff0000u) == 0x12340000u);

            // C00443: rows
            for (uint32_t i = 0; i < 4; ++i)
            {
                W32(kAux + 0x100 + i * 4, 0xa0000000u + i);
                W32(kAux + 0x110 + i * 4, 0xb0000000u + i);
            }
            fill(kObj, 0x100, 0x55);
            Common_SetRowPair(gptr<void>(kObj), 2, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), 1.5f);
            for (uint32_t i = 0; i < 4; ++i)
            {
                GA2T_CHECK(R32(kObj + 0x20 + i * 4) == 0xa0000000u + i);
                GA2T_CHECK(R32(kObj + 0x50 + i * 4) == 0xb0000000u + i);
            }
            GA2T_CHECK(R32(kObj + 0x68) == 0x3fc00000u && R32(kObj + 0x60) == kPat && R32(kObj + 0x64) == kPat);
            GA2T_CHECK(R32(kObj + 0x10) == kPat && R32(kObj + 0x30) == kPat && R32(kObj + 0x40) == kPat);
            fill(kObj, 0x100, 0x55);
            Common_SetRowPair(gptr<void>(kObj), 0, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), -2.0f);
            GA2T_CHECK(R32(kObj) == 0xa0000000u && R32(kObj + 0xc) == 0xa0000003u && R32(kObj + 0x30) == 0xb0000000u);
            GA2T_CHECK(R32(kObj + 0x3c) == 0xb0000003u && R32(kObj + 0x60) == 0xc0000000u);
            fill(kObj, 0x100, 0x55);
            Common_SetRowPair(gptr<void>(kObj), 3, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), 1.0f);
            Common_SetRowPair(gptr<void>(kObj), 0xffffffffu, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), 1.0f);
            for (uint32_t o = 0; o < 0x100; o += 4)
                GA2T_CHECK(R32(kObj + o) == kPat);

            // C06716 (zettai, mugen-2) / C00909 (mugen-1, eigou-1, eigou-2)
            W32(kAux + 0x200, 0x01020304u);
            for (uint32_t o = 4; o < 0x30; o += 4)
                W32(kAux + 0x200 + o, 0xd0000000u + o);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            fill(kObj, 0x100, 0x55);
            GA2T_CHECK(Common_CopyWordAndFloats4(gptr<void>(kObj), gptr<const void>(kAux + 0x200)) == 0x01020304u);
            GA2T_CHECK(R32(kObj) == 0x01020304u && R32(kObj + 0x10) == 0xd0000010u && R32(kObj + 0x14) == 0xd0000014u);
            GA2T_CHECK(R32(kObj + 0x18) == 0xd0000018u && R32(kObj + 0x1c) == 0xd000001cu);
            GA2T_CHECK(R32(kObj + 4) == kPat && R32(kObj + 0x20) == kPat && R32(kObj + 0xc) == kPat);
#else
            fill(kObj, 0x100, 0x55);
            GA2T_CHECK(Common_CopyWordAndFloats5(gptr<void>(kObj), gptr<const void>(kAux + 0x200)).addr == kObj + 0x10);
            GA2T_CHECK(R32(kObj) == 0x01020304u && R32(kObj + 0x10) == 0xd0000010u && R32(kObj + 0x14) == 0xd0000014u);
            GA2T_CHECK(R32(kObj + 0x18) == 0xd0000018u && R32(kObj + 0x1c) == 0xd000001cu && R32(kObj + 0x20) == 0xd0000020u);
            GA2T_CHECK(R32(kObj + 4) == kPat && R32(kObj + 0x24) == kPat && R32(kObj + 0xc) == kPat);
#endif

#if !GA2_DISC_IS(ZETTAI)
            // The tail of the object: base offset per disc from the listings (0x10000 minus the lw displacement, minus 4 for C00708)
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t tail = 0x10000u - 0x7c7cu - 4u; // 0x8380
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t tail = 0x10000u - 0x277cu - 4u; // 0xd880
#else
            constexpr uint32_t tail = 0x10000u - 0x547cu - 4u; // 0xab80
#endif
            fill(kObj + tail - 0x10, 0x80, 0x55);
            W32(kObj + tail + 4, 0xfeedbeefu);
            GA2T_CHECK(Common_GetTailWord4(gptr<void>(kObj)) == 0xfeedbeefu);

            // C00702: bit 0 of tail+0x38 selects the source; the sign of tail+0x24 or of the word at tail decides
            constexpr uint32_t o0 = kAux + 0x300, o1 = kAux + 0x304;
            auto setOut = [&]() { W32(o0, 0x99999999u); W32(o1, 0x88888888u); };
            W32(kObj + tail + 0x18, 0x1800u);
            W32(kObj + tail + 0x1c, 0x1c00u);
            W32(kObj + tail + 0x28, 0x2800u);
            W32(kObj + tail + 0x2c, 0x2c00u);
            W32(kObj + tail + 0x38, 1u);
            W32(kObj + tail + 0x24, 0x7fffffffu);
            setOut();
            GA2T_CHECK(Common_GetTailWordPair(gptr<void>(kObj), gptr<uint32_t>(o0), gptr<uint32_t>(o1)) == 1u);
            GA2T_CHECK(R32(o0) == 0x2800u && R32(o1) == 0x2c00u);
            W32(kObj + tail + 0x24, 0u);
            setOut();
            GA2T_CHECK(Common_GetTailWordPair(gptr<void>(kObj), gptr<uint32_t>(o0), gptr<uint32_t>(o1)) == 1u);
            GA2T_CHECK(R32(o0) == 0x2800u && R32(o1) == 0x2c00u);
            W32(kObj + tail + 0x24, 0x80000000u);
            setOut();
            GA2T_CHECK(Common_GetTailWordPair(gptr<void>(kObj), gptr<uint32_t>(o0), gptr<uint32_t>(o1)) == 0u);
            GA2T_CHECK(R32(o0) == 0u && R32(o1) == 0u);
            W32(kObj + tail + 0x38, 0xfffffffeu); // bit 0 clear: the other source, decided by the word at tail
            W32(kObj + tail, 0x7fffffffu);
            W32(kObj + tail + 0x24, 0x80000000u); // must not matter now
            setOut();
            GA2T_CHECK(Common_GetTailWordPair(gptr<void>(kObj), gptr<uint32_t>(o0), gptr<uint32_t>(o1)) == 1u);
            GA2T_CHECK(R32(o0) == 0x1800u && R32(o1) == 0x1c00u);
            W32(kObj + tail, 0x80000000u);
            setOut();
            GA2T_CHECK(Common_GetTailWordPair(gptr<void>(kObj), gptr<uint32_t>(o0), gptr<uint32_t>(o1)) == 0u);
            GA2T_CHECK(R32(o0) == 0u && R32(o1) == 0u);
            W32(kObj + tail, 0xffffffffu);
            setOut();
            GA2T_CHECK(Common_GetTailWordPair(gptr<void>(kObj), gptr<uint32_t>(o0), gptr<uint32_t>(o1)) == 0u);
            W32(kObj + tail, 0u);
            setOut();
            GA2T_CHECK(Common_GetTailWordPair(gptr<void>(kObj), gptr<uint32_t>(o0), gptr<uint32_t>(o1)) == 1u);
            GA2T_CHECK(R32(o0) == 0x1800u && R32(o1) == 0x1c00u);
#endif
        }

        void testInitModel()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t holder = kAux + 0x1000, target = kAux + 0x2000;
            W32(kData_ObjPtr_2b6640, holder);
            W32(holder + 4, target);
            W32(target + 0x40, 0xcafef00du);
            installContext();
            fill(kObj, 0x110, 0x55);
            Common_InitModel(gptr<void>(kObj));
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t vtbl = 0x2f0480u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t vtbl = 0x2fe580u;
#else
            constexpr uint32_t vtbl = 0x2f1540u;
#endif
            GA2T_CHECK(R32(kObj + 0x1c) == vtbl);
            static const uint32_t zeros[] = {0x0, 0x4, 0x8, 0xc, 0x10, 0x14, 0x18, 0x24, 0x28, 0x2c, 0x34, 0x38, 0x3c,
                                             0x44, 0x48, 0x4c, 0x58, 0x5c, 0x60, 0x50, 0x64, 0x68, 0x70, 0x8c};
            for (uint32_t o : zeros)
                GA2T_CHECK(R32(kObj + o) == 0u);
            // not written by either function: +0x20, +0x30, +0x40, +0x54, +0x6c
            GA2T_CHECK(R32(kObj + 0x20) == kPat && R32(kObj + 0x30) == kPat && R32(kObj + 0x40) == kPat);
            GA2T_CHECK(R32(kObj + 0x54) == kPat && R32(kObj + 0x6c) == kPat);
            GA2T_CHECK(R32(kObj + 0xf8) == 0xcafef00du); // Common_ResetModelFields ran on the same object
#endif
        }

        // ------------------------------------------------------------------------------------------ tables

        void testTables()
        {
            // C00965
            W32(eWord - 4, 0x11u);
            W32(eWord, 0x22u);
            W32(eWord + 4, 0x33u);
            W32(eWord + 8, 0x44u);
            GA2T_CHECK(Common_ClearTwoWords() == 1u);
            GA2T_CHECK(R32(eWord) == 0u && R32(eWord + 4) == 0u && R32(eWord - 4) == 0x11u && R32(eWord + 8) == 0x44u);

            // C00966: entries of 0x40 bytes, id at +0, name at +0x10
            const uint32_t base = eNames - 0x10u;
            const char *names[3] = {"alpha", "beta", "gamma"};
            const uint32_t ids[3] = {11u, 0xfffffffbu /* -5 */, 33u};
            for (uint32_t i = 0; i < 3; ++i)
            {
                W32(base + i * 0x40, ids[i]);
                putStr(base + i * 0x40 + 0x10, names[i]);
            }
            putStr(kAux, "beta");
            putStr(kAux + 0x20, "gamma");
            putStr(kAux + 0x40, "delta");
            putStr(kAux + 0x60, "alpha");
            putStr(kAux + 0x80, "alph");
            W32(eCount, 3);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux)) == -5);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux + 0x20)) == 33);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux + 0x40)) == -1);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux + 0x60)) == 11);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux + 0x80)) == -1);
            W32(eCount, 2);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux + 0x20)) == -1);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux)) == -5);
            W32(eCount, 0);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux + 0x60)) == -1);
            W32(eCount, 0xffffffffu);
            GA2T_CHECK(Common_FindWordByName(gptr<const char>(kAux + 0x60)) == -1);

            // C00974: CRC-32 and its lazily built table
            W32(eCrcFlag, 0);
            putStr(kAux + 0x100, "123456789");
            GA2T_CHECK(Common_Crc32(gptr<const void>(kAux + 0x100), 9) == 0xcbf43926u);
            GA2T_CHECK(R32(eCrcFlag) == 1u);
            GA2T_CHECK(R32(eCrcTab + 4) == 0x77073096u && R32(eCrcTab + 8) == 0xee0e612cu && R32(eCrcTab + 255 * 4) == 0x2d02ef8du);
            GA2T_CHECK(R32(eCrcTab) == 0u);
            GA2T_CHECK(Common_Crc32(gptr<const void>(kAux + 0x100), 0) == 0u);
            GA2T_CHECK(Common_Crc32(gptr<const void>(kAux + 0x100), -3) == 0u);
            GA2T_CHECK(Common_Crc32(gptr<const void>(kAux + 0x100), 1) == 0x83dcefb7u); // CRC-32 of "1"
            // flag set: the table is used as it is (all zero: the result is ~(0x00ffffff))
            fill(eCrcTab, 0x400, 0);
            GA2T_CHECK(Common_Crc32(gptr<const void>(kAux + 0x100), 1) == 0xff000000u);
            GA2T_CHECK(R32(eCrcTab + 4) == 0u);
            W32(eCrcFlag, 0); // a zero flag rebuilds it
            GA2T_CHECK(Common_Crc32(gptr<const void>(kAux + 0x100), 9) == 0xcbf43926u);
        }

        void testImage()
        {
            constexpr uint32_t img = kAux + 0x400, out = kAux + 0x800;
            fill(img, 0x100, 0);
            W32(img, 0x53545346u);
            W32(img + 4, 3);
            W32(img + 8, 0x40);
            W32(img + 0xc, 0x1000);
            for (uint32_t i = 0; i < 3; ++i)
            {
                W32(img + 0x40 + i * 0x10, 0x100u * (i + 1));
                W32(img + 0x44 + i * 0x10, 0xe0000000u + i);
            }
            fill(out, 0x10, 0x55);
            GA2T_CHECK(Common_RelocateImageTable(gptr<void>(out), gptr<void>(img)) == 1u);
            GA2T_CHECK(R32(img + 0x40) == 0x100u + img + 0x1000u && R32(img + 0x50) == 0x200u + img + 0x1000u);
            GA2T_CHECK(R32(img + 0x60) == 0x300u + img + 0x1000u && R32(img + 0x44) == 0xe0000000u && R32(img + 0x64) == 0xe0000002u);
            GA2T_CHECK(R32(out) == img && R32(out + 4) == 3u && R32(out + 8) == img + 0x40u && R32(out + 0xc) == kPat);
            // count 0: nothing is relocated, the output is filled
            W32(img + 4, 0);
            W32(img + 0x40, 0x100u);
            fill(out, 0x10, 0x55);
            GA2T_CHECK(Common_RelocateImageTable(gptr<void>(out), gptr<void>(img)) == 1u);
            GA2T_CHECK(R32(img + 0x40) == 0x100u && R32(out) == img && R32(out + 4) == 0u && R32(out + 8) == img + 0x40u);
            // another first word: 0 and the output is untouched
            W32(img, 0x53545347u);
            fill(out, 0x10, 0x55);
            GA2T_CHECK(Common_RelocateImageTable(gptr<void>(out), gptr<void>(img)) == 0u);
            GA2T_CHECK(R32(out) == kPat && R32(out + 4) == kPat && R32(out + 8) == kPat && R32(img + 0x40) == 0x100u);
        }

        void testUnwrap()
        {
            constexpr uint32_t in = kAux + 0xa00, out = kAux + 0xb00;
            auto setIn = [&](int32_t a, int32_t b, int32_t c, int32_t d, int32_t e) {
                W32(in, static_cast<uint32_t>(a)); W32(in + 4, static_cast<uint32_t>(b)); W32(in + 8, static_cast<uint32_t>(c));
                W32(in + 12, static_cast<uint32_t>(d)); W32(in + 16, static_cast<uint32_t>(e));
            };
            auto outAt = [&](uint32_t i) { return static_cast<int32_t>(R32(out + i * 4)); };
            fill(out, 0x80, 0x55);
            setIn(10, 20, 30, 40, 50);
            GA2T_CHECK(Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in)) == 1u);
            const int32_t v1[5] = {10, 20, 30, 40, 50};
            for (uint32_t k=0;k<5u;++k)
                GA2T_CHECK(R32(0x1efffe0u+4u*k)==static_cast<uint32_t>(v1[k]));
            for (uint32_t k = 0; k < 5; ++k)
            {
                GA2T_CHECK(outAt(k) == v1[k] - 360 && outAt(5 + k) == v1[k] && outAt(10 + k) == v1[k] + 360);
            }
            GA2T_CHECK(outAt(15) == 10 + 720 && R32(out + 0x40) == kPat);
            // a value below its predecessor wraps one turn up
            fill(out, 0x80, 0x55);
            setIn(350, 10, 20, 30, 40);
            GA2T_CHECK(Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in)) == 1u);
            const int32_t v2[5] = {350, 370, 380, 390, 400};
            for (uint32_t k = 0; k < 5; ++k)
            {
                GA2T_CHECK(outAt(k) == v2[k] - 360 && outAt(5 + k) == v2[k] && outAt(10 + k) == v2[k] + 360);
            }
            GA2T_CHECK(outAt(15) == 350 + 720);
            // equal values do not wrap
            fill(out, 0x80, 0x55);
            setIn(5, 5, 5, 5, 5);
            GA2T_CHECK(Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in)) == 1u);
            GA2T_CHECK(outAt(5) == 5 && outAt(6) == 5 && outAt(9) == 5);
            // rejected: a predecessor more than a turn ahead; the value 0x168; a negative value; nothing written
            fill(out, 0x80, 0x55);
            setIn(350, 10, 5, 6, 7);
            GA2T_CHECK(Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in)) == 0u);
            setIn(1, 2, 3, 4, 0x168);
            GA2T_CHECK(Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in)) == 0u);
            setIn(1, 2, -1, 4, 5);
            GA2T_CHECK(Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in)) == 0u);
            setIn(0x167, 0x167, 0x167, 0x167, 0x167);
            GA2T_CHECK(Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in)) == 1u);
            fill(out, 0x80, 0x55);
            setIn(0x167, 0, 3, 4, 5); // second below the first: wraps to 0x168
            GA2T_CHECK(Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in)) == 1u && outAt(6) == 0x168);
            fill(out, 0x80, 0x55);
            setIn(350, 10, 5, 6, 7);
            Common_UnwrapAngles5(gptr<int32_t>(out), gptr<const int32_t>(in));
            for (uint32_t o = 0; o < 0x80; o += 4)
                GA2T_CHECK(R32(out + o) == kPat);
        }

        void testResetSlot()
        {
            for (int32_t idx = 0; idx < 2; ++idx)
            {
                fill(eCtlW - 0x10, 0x1b0, 0x55);
                Common_ResetControllerSlot(idx);
                const uint32_t w = static_cast<uint32_t>(idx) * 4u, r = static_cast<uint32_t>(idx) * 12u;
                for (uint32_t t = 0; t < 4; ++t)
                    GA2T_CHECK(R32(eCtlW + t * 0x10 + w) == 0xffffffffu);
                for (uint32_t t = 0; t < 3; ++t)
                    for (uint32_t k = 0; k < 3; ++k)
                        GA2T_CHECK(R32(eCtlA + t * 0x18 + r + k * 4) == 0u);
                // everything else of the region keeps its pattern
                uint32_t changed = 0;
                for (uint32_t o = 0; o < 0x1b0; o += 4)
                    if (R32(eCtlW - 0x10 + o) != kPat)
                        ++changed;
                GA2T_CHECK(changed == 4 + 9);
            }
        }

        // ------------------------------------------------------------------------------------------ lists and records

        void testBlendDefault()
        {
            installContext();
            fill(kObj, 0x40, 0x55);
            Common_SetBlendDefault(gptr<void>(kObj), 0, 1);
            GA2T_CHECK(R32(kObj) == kPat && R32(kObj + 0x10) == kPat);
            // restart != 0: mode, 1, 0x80000000, 0.5f stored; +0x10 = 0.0f
            Common_SetBlendDefault(gptr<void>(kObj), 2, 1);
            GA2T_CHECK(R32(kObj) == 2u && R32(kObj + 4) == 1u && R32(kObj + 8) == 0x80000000u && R32(kObj + 0xc) == 0x3f000000u);
            GA2T_CHECK(R32(kObj + 0x10) == 0u);
            // restart == 0, old mode 0 (ratio ignored), new mode 1: (1 - 0) * 0.5
            W32(kObj, 0);
            W32(kObj + 0xc, 0x40000000u); // 2.0f
            W32(kObj + 0x10, 0u);
            Common_SetBlendDefault(gptr<void>(kObj), 1, 0);
            GA2T_CHECK(R32(kObj) == 1u && R32(kObj + 8) == 0x80000000u && R32(kObj + 0xc) == 0x3f000000u && R32(kObj + 0x10) == 0x3f000000u);
        }

        void testReinsert()
        {
            // a list headed at kAux + 0x1000 with two nodes (next at +0, previous at +4, key at +0xc) and an object that has them
            constexpr uint32_t head = kAux + 0x1000, n1 = kAux + 0x1100, n2 = kAux + 0x1200, obj = kAux + 0x1300;
            constexpr uint32_t info = kAux + 0x1400, arr = kAux + 0x1500;
            auto setup = [&](uint32_t k1, uint32_t k2) {
                fill(kAux + 0x1000, 0x600, 0);
                W32(head, n1); W32(head + 4, n2);
                W32(n1, n2); W32(n1 + 4, head); W32(n1 + 0xc, k1);
                W32(n2, head); W32(n2 + 4, n1); W32(n2 + 0xc, k2);
                W32(obj + 8, 4); W32(obj + 0x28, info); W32(obj + 0x2c, arr);
                W32(info + 0x14, 2);
                W32(arr, n1); W32(arr + 4, n2);
            };
            setup(100, 200);
            GA2T_CHECK(Common_ReinsertNodesShifted(gptr<void>(head), gptr<void>(obj), 5) == 1u);
            GA2T_CHECK(R32(n1 + 0xc) == 105u && R32(n2 + 0xc) == 205u);
            setup(100, 200);
            GA2T_CHECK(Common_ReinsertNodesShifted(gptr<void>(head), gptr<void>(obj), 0) == 1u);
            GA2T_CHECK(R32(n1 + 0xc) == 100u && R32(n2 + 0xc) == 200u);
            setup(100, 200);
            GA2T_CHECK(Common_ReinsertNodesShifted(gptr<void>(head), gptr<void>(obj), -30) == 1u);
            GA2T_CHECK(R32(n1 + 0xc) == 70u && R32(n2 + 0xc) == 170u);
            // count 1: only the first; count 0: none
            setup(100, 200);
            W32(info + 0x14, 1);
            GA2T_CHECK(Common_ReinsertNodesShifted(gptr<void>(head), gptr<void>(obj), 5) == 1u);
            GA2T_CHECK(R32(n1 + 0xc) == 105u && R32(n2 + 0xc) == 200u);
            setup(100, 200);
            W32(info + 0x14, 0);
            GA2T_CHECK(Common_ReinsertNodesShifted(gptr<void>(head), gptr<void>(obj), 5) == 1u);
            GA2T_CHECK(R32(n1 + 0xc) == 100u);
            // a null object, a kind other than 4
            setup(100, 200);
            GA2T_CHECK(Common_ReinsertNodesShifted(gptr<void>(head), gptr<void>(0u), 5) == 0u);
            W32(obj + 8, 3);
            GA2T_CHECK(Common_ReinsertNodesShifted(gptr<void>(head), gptr<void>(obj), 5) == 0u);
            GA2T_CHECK(R32(n1 + 0xc) == 100u);

            // the key arithmetic, one node (a list of one) per case: key word, delta -> new key
            struct Case { uint32_t key; int32_t delta; uint32_t expect; };
            static const Case cases[] = {
                {10u, -30, 0xffffffe2u},          // key + delta < 0: the sum is dropped, the delta itself is used
                {30u, -30, 0u},                   // sum 0 is not negative
                {31u, -30, 1u},
                {0x7ffffffeu, 1, 0x7fffffffu},    // below the "big" threshold
                {0x7fffffffu, 1, 0x80000000u},    // big, not above 0x80000000: plain sum
                {0x80000000u, 5, 0x80000005u},
                {0x90000000u, 5, 0x90000005u},    // above 0x80000000, the sum fits
                {0xfffffffeu, 5, 4u},             // overflow: -1 is loaded first, then the delta added
                {0xfffffffau, 5, 0xffffffffu},    // room 5 is not below 5: plain sum
                {0xfffffffbu, 5, 4u},
                {0x90000000u, -5, 0x8ffffffbu},   // negative delta
                {0x90000000u, 1, 0x90000001u},
                {0xffffffffu, 1, 0u},             // room 0 < 1: -1 + 1
            };
            for (const Case &c : cases)
            {
                setup(c.key, 0x7777u);
                W32(info + 0x14, 1);
                W32(head, n1); W32(head + 4, n1);
                W32(n1, head); W32(n1 + 4, head);
                Common_ReinsertNodesShifted(gptr<void>(head), gptr<void>(obj), c.delta);
                GA2T_CHECK(R32(n1 + 0xc) == c.expect);
            }
        }

        void testStoreRecord()
        {
            constexpr uint32_t self = kObj, region = kBuf, p = kAux + 0x2000, rec = kAux + 0x2100, nameSrc = p + 4;
            auto setup = [&]() {
                fill(region, 0x400, 0x55);
                fill(self, 0x40, 0);
                W32(self + 4, region);          // start
                W32(self + 8, 0x400);           // size
                W32(self + 0xc, region + 0x100);
                W32(self + 0x1c, region + 0x80);
                W32(self + 0x10, 0xffffffffu);
                W32(self + 0x18, 0);
                W32(self + 0x20, 0xdeadu);
                fill(p, 0x40, 0);
                putStr(nameSrc, "ABC");
                fill(rec, 0x20, 0);
                W32(rec, 0);
                W16(rec + 8, 5);
                W16(rec + 0xa, 2);
                W32(rec + 0xc, 0x1234u);
                W32(region + 0xf8, 0x0a0a0a01u);
                W32(region + 0xfc, 0x0b0b0b02u);
            };
            // n differs from the halfword at +0xa: 7, nothing written
            setup();
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 3, 1) == 7u);
            GA2T_CHECK(R32(self + 0xc) == region + 0x100 && R32(region + 0x100) == kPat);
            setup();
            W16(rec + 0xa, 0xfffeu); // -2
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 0xfffe, 1) == 7u); // 0xfffe != -2
            // it does not fit: size too small for 0x30 + 4 * 2 bytes after the current pointer
            setup();
            W32(self + 8, 0x100 + 0x30 + 8 - 1);
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 2, 1) == 0xbu);
            GA2T_CHECK(R32(region + 0x100) == kPat && R32(self + 0xc) == region + 0x100);
            // it just fits
            setup();
            W32(self + 8, 0x100 + 0x30 + 8);
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 2, 1) == 0u);
            // flag != 0, n = 2: the record at the current pointer, two words moved behind its header
            setup();
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 2, 1) == 0u);
            GA2T_CHECK(R32(region + 0x130) == 0x0a0a0a01u && R32(region + 0x134) == 0x0b0b0b02u);
            GA2T_CHECK(R32(region + 0x100) == 0x80u);                    // current - previous
            GA2T_CHECK(std::memcmp(mem(region + 0x104), "ABC", 4) == 0);
            GA2T_CHECK(R32(region + 0x124) == p && R16(region + 0x128) == 2u && R16(region + 0x12a) == 5u);
            GA2T_CHECK(R32(region + 0x12c) == 0xdeadu);                  // the saved word of the buffer
            GA2T_CHECK(R32(self + 0xc) == region + 0x100 + 0x14 + 0x30);  // header + 5 slots
            GA2T_CHECK(R32(self + 0x18) == region + 0x100 + 0x14 + 0x30);
            GA2T_CHECK(R32(self + 0x1c) == region + 0x100 && R32(self + 0x20) == 0x1234u && R32(self + 0x10) == region + 0x100);
            // the record count is a signed halfword for the new end; a lower highest mark is kept, a higher lowest too
            setup();
            W16(rec + 8, 0xfffe); // -2 slots
            W32(self + 0x18, 0x7fffffffu);
            W32(self + 0x10, region);
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 2, 1) == 0u);
            GA2T_CHECK(R32(self + 0xc) == region + 0x100 - 8 + 0x30 && R32(self + 0x18) == 0x7fffffffu && R32(self + 0x10) == region);
            GA2T_CHECK(R16(region + 0x12a) == 0xfffeu);
            // flag == 0, n = 0: the record goes to the previous pointer; the name is copied only when the pointer at +0x24 differs
            setup();
            W16(rec + 0xa, 0);
            const uint32_t prev = region + 0x80;
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 0, 0) == 0u);
            GA2T_CHECK(R32(prev + 0x24) == p && std::memcmp(mem(prev + 4), "ABC", 4) == 0);
            GA2T_CHECK(R16(prev + 0x28) == 0u && R16(prev + 0x2a) == 5u && R32(prev) == kPat && R32(prev + 0x2c) == kPat);
            GA2T_CHECK(R32(self + 0xc) == prev + 0x14 + 0x30 && R32(self + 0x1c) == prev && R32(self + 0x20) == 0x1234u);
            GA2T_CHECK(R32(self + 0x10) == prev && R32(self + 0x18) == prev + 0x14 + 0x30);
            // same pointer again, a changed name source: no copy
            setup();
            W16(rec + 0xa, 0);
            W32(prev + 0x24, p);
            putStr(prev + 4, "xyz");
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 0, 0) == 0u);
            GA2T_CHECK(std::memcmp(mem(prev + 4), "xyz", 4) == 0 && R32(prev + 0x24) == p);
            // flag == 0, n = 1: one word before the current pointer moves behind the previous record's header
            setup();
            W16(rec + 0xa, 1);
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), 1, 0) == 0u);
            GA2T_CHECK(R32(prev + 0x30) == 0x0b0b0b02u && R32(prev + 0x34) == kPat && R16(prev + 0x28) == 1u);
            // n < 0: the (negative) count of the halfword matches, no move is made
            setup();
            W16(rec + 0xa, 0xffffu);
            GA2T_CHECK(Common_StoreRecord(gptr<void>(self), gptr<void>(p), gptr<void>(rec), -1, 0) == 0u);
            GA2T_CHECK(R16(prev + 0x28) == 0xffffu && R32(prev + 0x30) == kPat);
        }
    } // namespace

    int runWt5Small()
    {
        installArena();
        const int before = counters().failures;
        testAddresses();
        testSmall();
        testInitModel();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt5Small);

    int runWt5Tables()
    {
        installArena();
        const int before = counters().failures;
        testTables();
        testImage();
        auto &context=installContext();
        ::t36test::RuntimeScope runtime(context);
        context.r[29]=_mm_cvtsi64_si128(0x1f00000);
        testUnwrap();
        testResetSlot();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt5Tables);

    int runWt5List()
    {
        installArena();
        const int before = counters().failures;
        testBlendDefault();
        testReinsert();
        testStoreRecord();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt5List);
} // namespace tests
GA2_END_DISC_NS

// Art-free tests of wave t9 (compiled once per disc): small accessors and setters, the file cache, the node pools, the angle
// tables, the generator seeding, the node-tree matrices and the named-table block check, on synthetic guest memory. Expected
// values are written out from the instruction listings (not by calling the function twice); the per-disc data addresses are
// the ones the listings of each disc compute (lui/addiu pairs), independent of the generated headers, which they also check.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t5.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/vu0.h"
#include "runtime/ga2_kernel.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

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
        constexpr uint32_t kStack = 0x01e00000u;
        constexpr uint32_t kPat = 0x55555555u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint32_t v) { uint16_t h = static_cast<uint16_t>(v); std::memcpy(mem(a), &h, 2); }
        float Rf(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void Wf(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t fb(float f) { return ::ga2::bitsOfFloat(f); }
        void fill(uint32_t a, uint32_t bytes, uint8_t v) { std::memset(mem(a), v, bytes); }
        void putStr(uint32_t a, const char *s) { std::memcpy(mem(a), s, std::strlen(s) + 1); }

        R5900Context &setupStack()
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            return ctx;
        }

        // Data addresses as the listings of each disc compute them, independent of the generated headers.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t eVtbl = 0x2d3db0u, eFcache = 0x4e90e8u, eItems = 0x2b6958u, ePoolS = 0x2b9558u, ePoolA = 0x2ba178u;
        constexpr uint32_t eTable = 0x2bae00u, eFlagWords = 0x2b68d8u, eRand = 0x4e67e0u;
        constexpr uint32_t eW0 = 0x2bcaa0u, ePtr = 0x2bcea0u, eStr1 = 0x2bcca1u, eStr2 = 0x2dc810u, eStr3 = 0x2bcdfcu, eStr4 = 0x2bccc0u;
        constexpr uint32_t eW60 = 0x2bce60u, eNames = 0x7ea420u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t eVtbl = 0x2f03b0u, eFcache = 0x506c68u, eItems = 0x2d2e58u, ePoolS = 0x2d5a58u, ePoolA = 0x2d6678u;
        constexpr uint32_t eTable = 0x2d7300u, eFlagWords = 0x2d2dd8u, eRand = 0x504360u;
        constexpr uint32_t eW0 = 0x2d8fa0u, ePtr = 0x2d93a0u, eStr1 = 0x2d91a1u, eStr2 = 0x2f9030u, eStr3 = 0x2d92fcu, eStr4 = 0x2d91c0u;
        constexpr uint32_t eW60 = 0x2d9360u, eNames = 0x507f60u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t eVtbl = 0x2d58b0u, eFcache = 0x4ead68u, eItems = 0x2b8458u, ePoolS = 0x2bb058u, ePoolA = 0x2bbc78u;
        constexpr uint32_t eTable = 0x2bc900u, eFlagWords = 0x2b83d8u, eRand = 0x4e8460u;
        constexpr uint32_t eW0 = 0x2be5a0u, ePtr = 0x2be9a0u, eStr1 = 0x2be7a1u, eStr2 = 0x2de390u, eStr3 = 0x2be8fcu, eStr4 = 0x2be7c0u;
        constexpr uint32_t eW60 = 0x2be960u, eNames = 0x7ec0a0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t eVtbl = 0x2fe4b0u, eFcache = 0x5154e8u, eItems = 0x2e0ed8u, ePoolS = 0x2e3ad8u, ePoolA = 0x2e46f8u;
        constexpr uint32_t eTable = 0x2e5380u, eFlagWords = 0x2e0e58u, eRand = 0x512be0u;
        constexpr uint32_t eW0 = 0x2e7020u, ePtr = 0x2e7420u, eStr1 = 0x2e7221u, eStr2 = 0x3072b0u, eStr3 = 0x2e737cu, eStr4 = 0x2e7240u;
        constexpr uint32_t eW60 = 0x2e73e0u, eNames = 0x5167e0u;
#else // EIGOU_2
        constexpr uint32_t eVtbl = 0x2f1470u, eFcache = 0x5080e8u, eItems = 0x2d3ed8u, ePoolS = 0x2d6ad8u, ePoolA = 0x2d76f8u;
        constexpr uint32_t eTable = 0x2d8380u, eFlagWords = 0x2d3e58u, eRand = 0x5057e0u;
        constexpr uint32_t eW0 = 0x2da020u, ePtr = 0x2da448u, eStr1 = 0x2da249u, eStr2 = 0x2fa280u, eStr3 = 0x2da3a4u, eStr4 = 0x2da268u;
        constexpr uint32_t eW60 = 0x2da408u, eNames = 0x5093e0u;
#endif
        // the words the C00956 listing reads, relative to the flag word (the same distances on every disc)
        constexpr uint32_t eCount = eW0 + 4, eWa8 = eW0 + 8, eWac = eW0 + 0xc, eLimit = eW0 - 0xc, eWbc = eW0 + 0x1c;
        constexpr uint32_t eW74 = eW60 + 0x14, eW78 = eW60 + 0x18, eW7c = eW60 + 0x1c;

        void testAddresses()
        {
            GA2T_CHECK(kData_Vtbl_CDeviceController == eVtbl);
            GA2T_CHECK(kData_FcacheEnabled_4e90e8 == eFcache && kData_FcacheHead_4e90ec == eFcache + 4 && kData_FcacheTail_4e90f0 == eFcache + 8);
            GA2T_CHECK(kData_ItemTable_2b6958 == eItems && kData_PoolS_2b9558 == ePoolS && kData_PoolA_2ba178 == ePoolA);
            GA2T_CHECK(kData_AngleKeyTable_2bae00 == eTable);
            GA2T_CHECK(kData_DeviceControllerFlagWords == eFlagWords);
            GA2T_CHECK(kData_RandomState == eRand && kData_RandomIndex == eRand - 8);
            GA2T_CHECK(kData_Word_2bcaa0 == eW0 && kData_Word_2bca94 == eLimit && kData_Word_2bcaa8 == eWa8 && kData_Word_2bcaac == eWac);
            GA2T_CHECK(kData_NamedTableCount_2bcaa4 == eCount && kData_Word_2bcabc == eWbc);
            GA2T_CHECK(kData_Ptr_2bcea0 == ePtr && kData_Str_2bcca1 == eStr1 && kData_Str_2dc810 == eStr2);
            GA2T_CHECK(kData_Str_2bcdfc == eStr3 && kData_Str_2bccc0 == eStr4);
            GA2T_CHECK(kData_Word_2bce60 == eW60 && kData_Word_2bce74 == eW74 && kData_Word_2bce78 == eW78 && kData_Word_2bce7c == eW7c);
            GA2T_CHECK(kData_NamedTableEntries_7ea410 + 0x10u == eNames);
        }

        // ---------------------------------------------------------------------------------------- small functions

        void testSceneControl()
        {
            fill(kObj, 0x100, 0x55);
            fill(kAux, 0x400, 0x66);
            // three records: end = kAux + 0x28, begin = kAux + 0x10
            W32(kObj + 0x18, kAux + 0x10);
            W32(kObj + 0x1c, kAux + 0x28);
            W32(kAux + 0x20, 0xa0u);
            W32(kAux + 0x18, 0xa1u);
            W32(kAux + 0x10, 0xa2u);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 0) == 0xa0u);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 1) == 0xa1u);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 2) == 0xa2u);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 3) == 0u);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 0x80000000u) == 0u);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 0xffffffffu) == 0u);
            // end before begin: the count (end - begin) >> 3 is negative, i.e. a huge unsigned bound
            W32(kObj + 0x18, kAux + 0x100);
            W32(kObj + 0x1c, kAux + 0x80);
            W32(kAux + 0x78, 0xb0u);
            W32(kAux + 0x50, 0xb5u);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 0) == 0xb0u);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 5) == 0xb5u);
            // an empty vector
            W32(kObj + 0x18, kAux + 0x80);
            GA2T_CHECK(CSceneControl_vfn_7(gptr<void>(kObj), 0) == 0u);

            // slots 4 and 5
            fill(kObj, 0x40, 0x55);
            CSceneControl_vfn_4(gptr<void>(kObj), 0x11111111u, 0x22222222u);
            GA2T_CHECK(R32(kObj + 4) == 2u && R32(kObj + 8) == 0x11111111u && R32(kObj + 0xc) == 0x22222222u);
            GA2T_CHECK(R32(kObj) == kPat && R32(kObj + 0x10) == kPat);
            fill(kObj, 0x40, 0x55);
            CSceneControl_vfn_5(gptr<void>(kObj), 0x33333333u);
            GA2T_CHECK(R32(kObj + 4) == 3u && R32(kObj + 0xc) == 0x33333333u && R32(kObj + 8) == kPat && R32(kObj) == kPat);
        }

        void testSetters()
        {
            GA2T_CHECK(Common_ReturnZero() == 0u);

            fill(kObj, 0x40, 0x55);
            Common_InitCDeviceControllerVtbl(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj) == eVtbl && R32(kObj + 4) == 0u && R32(kObj + 8) == kPat);

            fill(kObj, 0x40, 0x55);
            Common_SetWord4(gptr<void>(kObj), 0xfeedf00du);
            GA2T_CHECK(R32(kObj + 4) == 0xfeedf00du && R32(kObj) == kPat && R32(kObj + 8) == kPat);

            // first free slot of a table of 16 words
            fill(kObj, 0x100, 0x55);
            for (uint32_t i = 0; i < 16; ++i)
                W32(kObj + i * 4, 0x100u + i);
            GA2T_CHECK(Common_StoreInFirstFreeSlot16(gptr<void>(kObj), 0x999u) == 0u);
            for (uint32_t i = 0; i < 16; ++i)
                GA2T_CHECK(R32(kObj + i * 4) == 0x100u + i);
            GA2T_CHECK(R32(kObj + 0x40) == kPat);
            W32(kObj + 0x3c, 0);
            GA2T_CHECK(Common_StoreInFirstFreeSlot16(gptr<void>(kObj), 0x999u) == 1u && R32(kObj + 0x3c) == 0x999u && R32(kObj + 0x38) == 0x10eu);
            W32(kObj + 0x10, 0);
            W32(kObj + 0x14, 0);
            GA2T_CHECK(Common_StoreInFirstFreeSlot16(gptr<void>(kObj), 0x777u) == 1u && R32(kObj + 0x10) == 0x777u && R32(kObj + 0x14) == 0u);
            // the stored value may itself be 0
            GA2T_CHECK(Common_StoreInFirstFreeSlot16(gptr<void>(kObj), 0u) == 1u && R32(kObj + 0x14) == 0u);

            // clamp to 0 .. 0x3fff of a 64-bit value
            struct Clamp { int64_t in; uint32_t out; };
            const Clamp cl[] = {{0, 0}, {1, 1}, {-1, 0}, {0x3ffe, 0x3ffe}, {0x3fff, 0x3fff}, {0x4000, 0x3fff}, {0x100000000ll, 0x3fff},
                                {INT64_MIN, 0}, {INT64_MAX, 0x3fff}, {-0x100000000ll, 0}, {0x7fffffff, 0x3fff}};
            for (const Clamp &c : cl)
            {
                fill(kObj, 0x20, 0x55);
                Common_SetWord8Clamped14(gptr<void>(kObj), c.in);
                GA2T_CHECK(R32(kObj + 8) == c.out && R32(kObj + 4) == kPat && R32(kObj + 0xc) == kPat);
            }

            // the halfword table: obj = word at +0, table = word at obj + 8, element idx + 1 (signed)
            fill(kObj, 0x100, 0x55);
            W32(kObj, kObj + 0x40);
            W32(kObj + 0x40 + 8, kAux);
            W16(kAux + 0, 0x1111);
            W16(kAux + 2, 0x7fff);
            W16(kAux + 4, 0xff80);
            W16(kAux + 6, 0x8000);
            GA2T_CHECK(Common_GetHalfOfWord0Obj(gptr<void>(kObj), 0) == 0x7fff);
            GA2T_CHECK(Common_GetHalfOfWord0Obj(gptr<void>(kObj), 1) == -128);
            GA2T_CHECK(Common_GetHalfOfWord0Obj(gptr<void>(kObj), 2) == -32768);
            GA2T_CHECK(Common_GetHalfOfWord0Obj(gptr<void>(kObj), -1) == 0x1111);

            // the state-checked pair setter: obj + 8 is the state (0 or 2 accepted)
            const uint32_t st[] = {0, 1, 2, 3, 0xffffffffu, 0x80000000u};
            for (const uint32_t s : st)
            {
                fill(kObj, 0x100, 0x55);
                W32(kObj + 8, s);
                const uint32_t r = Common_SetFloatPairIfState0Or2(0x1234u, gptr<void>(kObj), -5, 123456);
                if (s == 0 || s == 2)
                {
                    GA2T_CHECK(r == 1u && R32(kObj + 0x3c) == fb(-5.0f) && R32(kObj + 0x40) == fb(123456.0f));
                }
                else
                {
                    GA2T_CHECK(r == 0u && R32(kObj + 0x3c) == kPat && R32(kObj + 0x40) == kPat);
                }
                GA2T_CHECK(R32(kObj + 8) == s && R32(kObj + 0x38) == kPat && R32(kObj + 0x44) == kPat);
            }
            GA2T_CHECK(Common_SetFloatPairIfState0Or2(0u, gptr<void>(0u), 1, 2) == 0u);

            // the state-0 word reader
            fill(kObj, 0x100, 0x55);
            W32(kObj + 0x28, 0xcafe0001u);
            W32(kObj + 8, 0);
            GA2T_CHECK(Common_GetWord28IfState0(7u, gptr<void>(kObj)) == 0xcafe0001u);
            W32(kObj + 8, 2);
            GA2T_CHECK(Common_GetWord28IfState0(7u, gptr<void>(kObj)) == 0u);
            W32(kObj + 8, 0xffffffffu);
            GA2T_CHECK(Common_GetWord28IfState0(7u, gptr<void>(kObj)) == 0u);
            GA2T_CHECK(Common_GetWord28IfState0(7u, gptr<void>(0u)) == 0u);

            // the flag word array of the listing's address
            fill(eFlagWords - 8, 0x40, 0x55);
            Common_SetDeviceFlagWord(0, 0xa1a1a1a1u);
            Common_SetDeviceFlagWord(3, 0xb2b2b2b2u);
            GA2T_CHECK(R32(eFlagWords) == 0xa1a1a1a1u && R32(eFlagWords + 12) == 0xb2b2b2b2u && R32(eFlagWords + 4) == kPat);
            Common_SetDeviceFlagWord(-1, 0xc3c3c3c3u);
            GA2T_CHECK(R32(eFlagWords - 4) == 0xc3c3c3c3u && R32(eFlagWords - 8) == kPat);

            // equal words
            W32(eWbc, 0x12345678u);
            W32(eW74, 0x12345678u);
            GA2T_CHECK(Common_WordsEqual_2bcabc_2bce74() == 1u);
            W32(eW74, 0x12345679u);
            GA2T_CHECK(Common_WordsEqual_2bcabc_2bce74() == 0u);
            W32(eWbc, 0u);
            W32(eW74, 0u);
            GA2T_CHECK(Common_WordsEqual_2bcabc_2bce74() == 1u);
        }

        void testWrappers()
        {
            // rows: self + idx * 0x90 is the element, rowIdx the row inside it
            for (uint32_t i = 0; i < 4; ++i)
            {
                W32(kAux + 0x100 + i * 4, 0xa0000000u + i);
                W32(kAux + 0x110 + i * 4, 0xb0000000u + i);
            }
            fill(kObj, 0x400, 0x55);
            Common_SetRowPairOfElement(gptr<void>(kObj), 1, 2, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), 1.5f);
            for (uint32_t i = 0; i < 4; ++i)
            {
                GA2T_CHECK(R32(kObj + 0x90 + 0x20 + i * 4) == 0xa0000000u + i);
                GA2T_CHECK(R32(kObj + 0x90 + 0x50 + i * 4) == 0xb0000000u + i);
            }
            GA2T_CHECK(R32(kObj + 0x90 + 0x68) == fb(1.5f) && R32(kObj + 0x90) == kPat);
            // the word at +0x90 equals idx (1): it was written by row 0 of the same call
            fill(kObj, 0x400, 0x55);
            W32(kAux + 0x100, 1u);
            Common_SetRowPairOfElement(gptr<void>(kObj), 1, 0, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), 2.0f);
            GA2T_CHECK(R32(kObj + 0x90) == 0xffffffffu && R32(kObj + 0x94) == 0xa0000001u && R32(kObj + 0x90 + 0x60) == fb(2.0f));
            W32(kAux + 0x100, 2u);
            fill(kObj, 0x400, 0x55);
            Common_SetRowPairOfElement(gptr<void>(kObj), 1, 0, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), 2.0f);
            GA2T_CHECK(R32(kObj + 0x90) == 2u);
            // element 0: +0x90 holds idx
            fill(kObj, 0x400, 0x55);
            W32(kObj + 0x90, 0);
            Common_SetRowPairOfElement(gptr<void>(kObj), 0, 1, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), -4.0f);
            GA2T_CHECK(R32(kObj + 0x90) == 0xffffffffu && R32(kObj + 0x10) == 2u && R32(kObj + 0x40) == 0xb0000000u);
            GA2T_CHECK(R32(kObj + 0x64) == fb(-4.0f));
            W32(kObj + 0x90, 5);
            Common_SetRowPairOfElement(gptr<void>(kObj), 0, 1, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), -4.0f);
            GA2T_CHECK(R32(kObj + 0x90) == 5u);
            // a row index of 3 or more writes nothing, but the compare still happens
            fill(kObj, 0x400, 0x55);
            W32(kObj + 0x90, 7);
            Common_SetRowPairOfElement(gptr<void>(kObj), 7, 3, gptr<const void>(kAux + 0x100), gptr<const void>(kAux + 0x110), 1.0f);
            GA2T_CHECK(R32(kObj + 0x90) == 0xffffffffu && R32(kObj + 0x90 * 7) == kPat);

#if GA2_DISC_IS(ZETTAI)
            fill(kObj, 0x8000, 0x55);
            W32(kObj + 0x7878, 1);
            W32(kObj + 0x7864, 0x1111u);
            W32(kObj + 0x7840, 0x2222u);
            GA2T_CHECK(Common_GetWord7864Or7840(gptr<void>(kObj)) == 0x1111u);
            W32(kObj + 0x7878, 3);
            GA2T_CHECK(Common_GetWord7864Or7840(gptr<void>(kObj)) == 0x1111u);
            W32(kObj + 0x7878, 2);
            GA2T_CHECK(Common_GetWord7864Or7840(gptr<void>(kObj)) == 0x2222u);
            W32(kObj + 0x7878, 0xfffffffeu);
            GA2T_CHECK(Common_GetWord7864Or7840(gptr<void>(kObj)) == 0x2222u);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            // Common_CopyWordAndFloats4 on self, then the angle acquire on self + 0x20 (the manager has no +4 word: result 0)
            const uint32_t mgr = kBuf;
            fill(kObj, 0x100, 0x55);
            fill(kAux, 0x100, 0x66);
            fill(mgr, 0x40, 0);
            W32(kData_VectorPtr_2b6950, mgr);
            W32(kAux, 0x01020304u);
            for (uint32_t o = 4; o < 0x30; o += 4)
                W32(kAux + o, 0xd0000000u + o);
            GA2T_CHECK(Common_CopyWordAndFloats4ThenAcquireAngle(gptr<void>(kObj), gptr<const void>(kAux)) == 0);
            GA2T_CHECK(R32(kObj) == 0x01020304u && R32(kObj + 0x10) == 0xd0000010u && R32(kObj + 0x1c) == 0xd000001cu);
            GA2T_CHECK(R32(kObj + 0x20) == 0u && R32(kObj + 4) == kPat && R32(kObj + 0x24) == kPat);
            // the first word -1: the result is -1 and the word at +0x20 is cleared
            W32(kAux, 0xffffffffu);
            W32(kObj + 0x20, 0x777u);
            GA2T_CHECK(Common_CopyWordAndFloats4ThenAcquireAngle(gptr<void>(kObj), gptr<const void>(kAux)) == -1);
            GA2T_CHECK(R32(kObj) == 0xffffffffu && R32(kObj + 0x20) == 0u);
#endif
        }

        // ---------------------------------------------------------------------------------------- file cache

        constexpr uint32_t kEnt = 0x00a00000u; // entries of 0x200 bytes
        uint32_t E(uint32_t i) { return kEnt + i * 0x200u; }

        void cacheSetup(uint32_t n)
        {
            fill(kEnt, 0x1000, 0);
            fill(eFcache, 0x20, 0);
            const char *names[] = {"alpha", "beta", "gamma", "delta"};
            for (uint32_t i = 0; i < n; ++i)
            {
                putStr(E(i), names[i]);
                W32(E(i) + 0x80, 4 + i);
                W32(E(i) + 0x84, 0);
                for (uint32_t b = 0; b < 4 + i; ++b)
                    mem(E(i) + 0xc0)[b] = static_cast<uint8_t>(0x10 * (i + 1) + b);
                W32(E(i) + 0x88, i + 1 < n ? E(i + 1) : 0u);
                W32(E(i) + 0x8c, i ? E(i - 1) : 0u);
            }
            W32(eFcache, 1);
            W32(eFcache + 4, n ? E(0) : 0u);
            W32(eFcache + 8, n ? E(n - 1) : 0u);
        }

        void testFcache()
        {
            setupStack();
            auto prev = ::ga2::kernel::g_syscallHook;
            ::ga2::kernel::g_syscallHook = [](uint32_t, uint64_t, uint64_t, uint64_t, uint64_t) -> uint64_t { return 0; };
            const uint32_t nameBuf = kBuf;
            const uint32_t dst = kBuf + 0x100;

            // sizes
            cacheSetup(3);
            putStr(nameBuf, "beta");
            GA2T_CHECK(Common_FcacheGetSize(gptr<const char>(nameBuf)) == 5);
            putStr(nameBuf, "gamma");
            GA2T_CHECK(Common_FcacheGetSize(gptr<const char>(nameBuf)) == 6);
            putStr(nameBuf, "alpha");
            GA2T_CHECK(Common_FcacheGetSize(gptr<const char>(nameBuf)) == 4);
            putStr(nameBuf, "alph");
            GA2T_CHECK(Common_FcacheGetSize(gptr<const char>(nameBuf)) == -1);
            putStr(nameBuf, "beta");
            W32(eFcache, 0);
            GA2T_CHECK(Common_FcacheGetSize(gptr<const char>(nameBuf)) == -1);
            cacheSetup(0);
            GA2T_CHECK(Common_FcacheGetSize(gptr<const char>(nameBuf)) == -1);
            GA2T_CHECK(R32(eFcache + 4) == 0u); // nothing changed

            // read the middle entry (stored data): it moves to the head
            cacheSetup(3);
            fill(dst, 0x40, 0xaa);
            putStr(nameBuf, "beta");
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 100) == 5);
            for (uint32_t b = 0; b < 5; ++b)
                GA2T_CHECK(mem(dst)[b] == 0x20 + b);
            GA2T_CHECK(mem(dst)[5] == 0xaa);
            GA2T_CHECK(R32(eFcache + 4) == E(1) && R32(eFcache + 8) == E(2));
            GA2T_CHECK(R32(E(1) + 0x88) == E(0) && R32(E(1) + 0x8c) == 0u);
            GA2T_CHECK(R32(E(0) + 0x88) == E(2) && R32(E(0) + 0x8c) == E(1));
            GA2T_CHECK(R32(E(2) + 0x88) == 0u && R32(E(2) + 0x8c) == E(0));
            // the capacity is not checked for stored data
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 1) == 5);
            // the head again: no change
            GA2T_CHECK(R32(eFcache + 4) == E(1) && R32(E(1) + 0x8c) == 0u && R32(E(1) + 0x88) == E(0));
            // the tail: it becomes the head and the old second-last the tail
            putStr(nameBuf, "gamma");
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 100) == 6);
            GA2T_CHECK(R32(eFcache + 4) == E(2) && R32(eFcache + 8) == E(0));
            GA2T_CHECK(R32(E(2) + 0x88) == E(1) && R32(E(2) + 0x8c) == 0u && R32(E(1) + 0x8c) == E(2));
            GA2T_CHECK(R32(E(0) + 0x88) == 0u && R32(E(0) + 0x8c) == E(1));
            // unknown name and disabled cache: -1, nothing written
            putStr(nameBuf, "zeta");
            fill(dst, 0x40, 0xaa);
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 100) == -1 && mem(dst)[0] == 0xaa);
            putStr(nameBuf, "alpha");
            W32(eFcache, 0);
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 100) == -1 && mem(dst)[0] == 0xaa);
            GA2T_CHECK(R32(eFcache + 4) == E(2));
            // a single entry
            cacheSetup(1);
            putStr(nameBuf, "alpha");
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 100) == 4);
            GA2T_CHECK(R32(eFcache + 4) == E(0) && R32(eFcache + 8) == E(0) && R32(E(0) + 0x88) == 0u && R32(E(0) + 0x8c) == 0u);

            // a packed entry (an ARZ block of the LZSS method) is decoded; the result is the decoded size
            cacheSetup(3);
            std::vector<uint8_t> data;
            for (uint32_t i = 0; i < 64; ++i)
                data.push_back(static_cast<uint8_t>("abcabcabd"[i % 9]));
            const std::vector<uint8_t> block = arzBlock(data, 1, false);
            std::memcpy(mem(E(2) + 0xc0), block.data(), block.size());
            W32(E(2) + 0x84, static_cast<uint32_t>(block.size()));
            W32(E(2) + 0x80, 0x7777u);
            fill(dst, 0x100, 0xaa);
            putStr(nameBuf, "gamma");
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 100) == 64);
            GA2T_CHECK(std::memcmp(mem(dst), data.data(), 64) == 0 && mem(dst)[64] == 0xaa);
            GA2T_CHECK(R32(eFcache + 4) == E(2) && R32(eFcache + 8) == E(1) && R32(E(1) + 0x88) == 0u);
            // too small a capacity: the decoder refuses and leaves the size word as it was
            fill(dst, 0x100, 0xaa);
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 10) == 10 && mem(dst)[0] == 0xaa);
            // capacity 0: replaced by -1
            GA2T_CHECK(Common_FcacheRead(gptr<const char>(nameBuf), gptr<uint8_t>(dst), 0) == -1);
            ::ga2::kernel::g_syscallHook = prev;
        }

        // ---------------------------------------------------------------------------------------- pools

        constexpr uint32_t kRegion = 0xc20u * 2u + 0x2c00u; // items, pool S and pool A are contiguous

        void testPools()
        {
            // the three regions are contiguous on every disc
            GA2T_CHECK(ePoolS == eItems + 0x2c00u && ePoolA == ePoolS + 0xc20u);
            // a1 != 0xffff or a0 != 1: nothing happens
            fill(eItems, kRegion, 0x55);
            Common_InitPools(1, 0xfffe);
            Common_InitPools(1, 0x1ffff);
            Common_InitPools(0, 0xffff);
            Common_InitPools(2, 0xffff);
            Common_InitPools(-1, 0xffff);
            Common_InitPools(0x100000001ll, 0xffff);
            for (uint32_t o = 0; o < kRegion; o += 4)
                GA2T_CHECK(R32(eItems + o) == kPat);
            Common_InitPools(1, 0x10000ffffll);
            GA2T_CHECK(R32(eItems) == kPat);

            Common_InitPools(1, 0xffff);
            // the items: every record 0x2c bytes, word +0xc untouched, +0x10 = -1, the others 0
            for (uint32_t k = 0; k < 256; ++k)
            {
                const uint32_t r = eItems + k * 0x2c;
                for (uint32_t w = 0; w < 11; ++w)
                {
                    const uint32_t want = w == 3 ? kPat : (w == 4 ? 0xffffffffu : 0u);
                    GA2T_CHECK(R32(r + w * 4) == want);
                }
            }
            for (int p = 0; p < 2; ++p)
            {
                const uint32_t P = p ? ePoolA : ePoolS;
                GA2T_CHECK(R32(P + 0x18) == 0u && R32(P + 0x1c) == 0u);
                GA2T_CHECK(R32(P) == P && R32(P + 4) == P && R32(P + 8) == kPat);
                GA2T_CHECK(R32(P + 0xc) == P + 0x20 && R32(P + 0x10) == P + 0x20 + 12 * 255);
                for (uint32_t k = 0; k < 256; ++k)
                {
                    const uint32_t n = P + 0x20 + 12 * k;
                    GA2T_CHECK(R32(n) == (k == 255 ? P + 0xc : n + 12));
                    GA2T_CHECK(R32(n + 4) == (k == 0 ? P + 0xc : n - 12));
                    GA2T_CHECK(R32(n + 8) == kPat);
                }
            }

            // vfn_2: 256 nodes of pool A's free list are appended to its used list with the table's record addresses
            const uint32_t self = kObj;
            fill(self, 0x20, 0x55);
            CScreamSoundServiceMngImp_vfn_2(gptr<void>(self));
            GA2T_CHECK(R32(self + 4) == 1u && R32(self) == kPat);
            const uint32_t A = ePoolA;
            GA2T_CHECK(R32(A + 0x18) == 0x100u && R32(A) == A + 0x20 && R32(A + 4) == A + 0x20 + 12 * 255);
            for (uint32_t k = 0; k < 256; ++k)
            {
                const uint32_t n = A + 0x20 + 12 * k;
                GA2T_CHECK(R32(n) == (k == 255 ? A : n + 12));
                GA2T_CHECK(R32(n + 4) == (k == 0 ? A : n - 12));
                GA2T_CHECK(R32(n + 8) == eItems + 0x2c * k);
            }
            // the free list is empty again: the sentinel points at itself (the last node's next was the sentinel)
            GA2T_CHECK(R32(A + 0xc) == A + 0xc && R32(A + 0x10) == A + 0xc);
            GA2T_CHECK(R32(A + 0x20 + 12 * 255 + 0) == A);

            // a full count (0x100): nothing is moved; a null tail pointer: nothing is moved
            Common_InitPools(1, 0xffff);
            W32(A + 0x18, 0x100);
            CScreamSoundServiceMngImp_vfn_2(gptr<void>(self));
            GA2T_CHECK(R32(A) == A && R32(A + 4) == A && R32(A + 0x18) == 0x100u && R32(A + 0xc) == A + 0x20);
            Common_InitPools(1, 0xffff);
            W32(A + 4, 0);
            CScreamSoundServiceMngImp_vfn_2(gptr<void>(self));
            GA2T_CHECK(R32(A) == A && R32(A + 4) == 0u && R32(A + 0x18) == 0u && R32(A + 0xc) == A + 0x20);
            // an empty free list: nodes are not taken
            Common_InitPools(1, 0xffff);
            W32(A + 0xc, A + 0xc);
            CScreamSoundServiceMngImp_vfn_2(gptr<void>(self));
            GA2T_CHECK(R32(A) == A && R32(A + 4) == A && R32(A + 0x18) == 0u);

            // pool S: a node whose list count is 0 is passed over
            const uint32_t S = ePoolS;
            const uint32_t N1 = kBuf + 0x200;
            Common_InitPools(1, 0xffff);
            W32(A + 4, 0); // (nothing for pool A)
            W32(S, N1);
            W32(S + 4, N1);
            W32(N1, S);
            W32(N1 + 4, S);
            CScreamSoundServiceMngImp_vfn_2(gptr<void>(self));
            GA2T_CHECK(R32(S) == N1 && R32(N1) == S && R32(N1 + 4) == S && R32(S + 0x18) == 0u && R32(self + 4) == 1u);
            // count 1 and a free list whose head is S: the node moves to the head of the free list, the walk ends at S
            W32(S + 0x18, 1);
            W32(S + 0xc, S);
            CScreamSoundServiceMngImp_vfn_2(gptr<void>(self));
            GA2T_CHECK(R32(S + 0x18) == 0u && R32(S) == S && R32(S + 4) == N1);
            GA2T_CHECK(R32(N1 + 4) == S + 0xc && R32(N1) == S && R32(S + 0xc) == N1);
        }

        // ---------------------------------------------------------------------------------------- angle tables

        // the 16 keys the unwrap makes of five angles in order (all below 360, not decreasing by more than a turn)
        void unwrapModel(const int32_t in[5], int32_t k[16])
        {
            int32_t t[5];
            t[0] = in[0];
            for (int i = 1; i < 5; ++i)
                t[i] = in[i] < t[i - 1] ? in[i] + 360 : in[i];
            for (int i = 0; i < 5; ++i)
            {
                k[i] = t[i] - 360;
                k[5 + i] = t[i];
                k[10 + i] = t[i] + 360;
            }
            k[15] = t[0] + 720;
        }

        // the interpolated float of the keys for pos (the table values T), 0 when no interval holds it
        float interpModel(const int32_t k[16], const int32_t T[16], int32_t pos)
        {
            for (int i = 0; i < 15; ++i)
            {
                if (k[i] <= pos && pos <= k[i + 1])
                {
                    const float num = static_cast<float>(T[i + 1] - T[i]) * static_cast<float>(pos - k[i]);
                    return num / static_cast<float>(k[i + 1] - k[i]) + static_cast<float>(T[i]);
                }
            }
            return 0.0f;
        }

        void testAngles()
        {
            const int32_t inputs[][5] = {{10, 100, 200, 300, 350}, {200, 100, 150, 250, 300}, {0, 0, 359, 359, 0}, {359, 1, 2, 3, 4}};
            const int32_t tables[2][16] = {{0, 30, 60, 90, 120, 150, 180, 210, 240, 270, 300, 330, 360, 390, 420, 450},
                                           {-1800, 77, 1500, -359, 1000, 12, 700, -721, 359, 360, 719, 720, -3, 1441, 100, 0}};
            for (const auto &in : inputs)
            {
                for (const auto &T : tables)
                {
                    setupStack();
                    int32_t k[16];
                    unwrapModel(in, k);
                    for (uint32_t i = 0; i < 16; ++i)
                        W32(eTable + i * 4, static_cast<uint32_t>(T[i]));
                    for (uint32_t i = 0; i < 5; ++i)
                        W32(kAux + i * 4, static_cast<uint32_t>(in[i]));

                    // C00935: 360 ints
                    fill(kBuf, 360 * 4 + 16, 0x55);
                    GA2T_CHECK(Common_BuildAngleTable360(gptr<int32_t>(kBuf), gptr<const int32_t>(kAux)) == 1u);
                    for (int32_t p = 0; p < 360; ++p)
                    {
                        float f = interpModel(k, T, p);
                        while (f < 0.0f)
                            f = f + 360.0f;
                        while (360.0f <= f)
                            f = f - 360.0f;
                        int32_t v = static_cast<int32_t>(f);
                        if (0.5f <= f - static_cast<float>(v))
                            ++v;
                        if (v == 360)
                            v = 0;
                        GA2T_CHECK(R32(kBuf + 4u * p) == static_cast<uint32_t>(v));
                    }
                    GA2T_CHECK(R32(kBuf + 360 * 4) == kPat);

                    // C00936: 720 cos/sin pairs of the angle (value + 90) * 0.017453292 * 0.5
                    R5900Context &ctx = setupStack();
                    ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    fill(kBuf, 720 * 8 + 16, 0x55);
                    GA2T_CHECK(Common_BuildCosSinTable720(gptr<float>(kBuf), gptr<const int32_t>(kAux)) == 1u);
                    for (int32_t p = 0; p < 720; ++p)
                    {
                        float f = interpModel(k, T, p);
                        while (f < 0.0f)
                            f = f + 720.0f;
                        while (720.0f <= f)
                            f = f - 720.0f;
                        const float ang = ((f + 90.0f) * ::ga2::floatFromBits(0x3c8efa34u)) * 0.5f;
                        GA2T_CHECK(R32(kBuf + 8u * p) == fb(Axl_Cos(ang)) && R32(kBuf + 8u * p + 4) == fb(Axl_Sin(ang)));
                    }
                    GA2T_CHECK(R32(kBuf + 720 * 8) == kPat);
                }
            }
            // a rejected input (an angle of 360 or more): 0, nothing written
            setupStack();
            W32(kAux, 360u);
            fill(kBuf, 0x2000, 0x55);
            GA2T_CHECK(Common_BuildAngleTable360(gptr<int32_t>(kBuf), gptr<const int32_t>(kAux)) == 0u);
            GA2T_CHECK(Common_BuildCosSinTable720(gptr<float>(kBuf), gptr<const int32_t>(kAux)) == 0u);
            for (uint32_t o = 0; o < 0x2000; o += 4)
                GA2T_CHECK(R32(kBuf + o) == kPat);
        }

        // ---------------------------------------------------------------------------------------- generator seeding

        void seedModel(uint32_t seed, std::vector<uint32_t> &w)
        {
            w.assign(521, 0);
            uint32_t x = seed, acc = 0;
            for (int i = 0; i < 17; ++i)
            {
                for (int b = 0; b < 32; ++b)
                {
                    x = x * 0x5d588b65u + 1u;
                    acc = (acc >> 1) | (x & 0x80000000u);
                }
                w[i] = acc;
            }
            w[16] = (w[16] << 23) ^ (w[0] >> 9) ^ w[15];
            for (int i = 17; i < 521; ++i)
                w[i] = (w[i - 17] << 23) ^ (w[i - 16] >> 9) ^ w[i - 1];
            for (int r = 0; r < 3; ++r)
            {
                for (int i = 0; i < 32; ++i)
                    w[i] ^= w[i + 489];
                for (int i = 32; i < 521; ++i)
                    w[i] ^= w[i - 32];
            }
        }

        void testSeed()
        {
            const uint32_t seeds[] = {0u, 1u, 0xdeadbeefu, 0xffffffffu, 0x80000000u, 12345u};
            for (const uint32_t seed : seeds)
            {
                fill(eRand - 16, 521 * 4 + 32, 0x55);
                Common_SeedRandomState(seed);
                std::vector<uint32_t> w;
                seedModel(seed, w);
                bool ok = true;
                for (uint32_t i = 0; i < 521; ++i)
                    ok = ok && R32(eRand + i * 4) == w[i];
                GA2T_CHECK(ok);
                GA2T_CHECK(R32(eRand - 8) == 0x208u && R32(eRand - 4) == kPat && R32(eRand - 12) == kPat && R32(eRand - 16) == kPat);
                GA2T_CHECK(R32(eRand + 521 * 4) == kPat);
            }
        }

        // ---------------------------------------------------------------------------------------- node matrices

        void modelApply(const float p[16], const float r[4], float out[4], float acc[4])
        {
            for (int l = 0; l < 4; ++l)
            {
                acc[l] = (p[0 + l] * r[0] + p[4 + l] * r[1]) + p[8 + l] * r[2];
                out[l] = acc[l] + p[12 + l] * r[3];
            }
        }
        void wMat(uint32_t a, const float m[16])
        {
            for (int i = 0; i < 16; ++i)
                Wf(a + 4u * i, m[i]);
        }
        void rMat(uint32_t a, float m[16])
        {
            for (int i = 0; i < 16; ++i)
                m[i] = Rf(a + 4u * i);
        }
        bool vecIs(__m128 v, float a, float b, float c, float d)
        {
            float f[4];
            std::memcpy(f, &v, 16);
            return fb(f[0]) == fb(a) && fb(f[1]) == fb(b) && fb(f[2]) == fb(c) && fb(f[3]) == fb(d);
        }

        void testNodeTree()
        {
            const uint32_t nA = 0x00610000u, nB = 0x00611000u, nC = 0x00612000u, par = 0x00615000u;
            float P[16], LA[16], LB[16], LC[16];
            for (int i = 0; i < 16; ++i)
            {
                P[i] = 0.25f * static_cast<float>(i + 1) - 1.5f * static_cast<float>(i % 3);
                LA[i] = 0.5f * static_cast<float>((i * 7) % 11) - 2.0f;
                LB[i] = 1.0f / static_cast<float>(i + 3);
                LC[i] = static_cast<float>(i % 5) - 1.25f;
            }
            R5900Context &c = setupStack();
            c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            wMat(par, P);
            wMat(nA + 0x30, LA);
            wMat(nB + 0x30, LB);
            wMat(nC + 0x30, LC);
            W32(nA + 0x20, nC);
            W32(nA + 0x18, nB);
            Common_ConcatNodeMatrices(gptr<void>(nA), gptr<float>(par));
            float WA[16], WB[16], WC[16];
            rMat(nA + 0x70, WA);
            rMat(nB + 0x70, WB);
            rMat(nC + 0x70, WC);
            float acc[4], accLast[4];
            for (int r = 0; r < 4; ++r)
            {
                float e[4];
                modelApply(P, LA + 4 * r, e, acc);
                GA2T_CHECK(WA[4 * r + 0] == e[0] && WA[4 * r + 1] == e[1] && WA[4 * r + 2] == e[2] && WA[4 * r + 3] == e[3]);
                modelApply(WA, LC + 4 * r, e, acc); // the child's parent is A's world matrix
                GA2T_CHECK(WC[4 * r + 0] == e[0] && WC[4 * r + 1] == e[1] && WC[4 * r + 2] == e[2] && WC[4 * r + 3] == e[3]);
                modelApply(P, LB + 4 * r, e, accLast);
                GA2T_CHECK(WB[4 * r + 0] == e[0] && WB[4 * r + 1] == e[1] && WB[4 * r + 2] == e[2] && WB[4 * r + 3] == e[3]);
            }
            // the registers are the last node processed's (B: parent P, local LB, row 3)
            GA2T_CHECK(vecIs(c.vu0_vf[4], P[0], P[1], P[2], P[3]) && vecIs(c.vu0_vf[7], P[12], P[13], P[14], P[15]));
            GA2T_CHECK(vecIs(c.vu0_vf[8], LB[12], LB[13], LB[14], LB[15]) && vecIs(c.vu0_vf[9], WB[12], WB[13], WB[14], WB[15]));
            GA2T_CHECK(vecIs(c.vu0_acc, accLast[0], accLast[1], accLast[2], accLast[3]));
        }

        // ---------------------------------------------------------------------------------------- named blocks fit

        struct NamedModel
        {
            std::vector<std::pair<std::string, int32_t>> entries;
            int32_t find(const std::string &n) const
            {
                for (const auto &e : entries)
                    if (e.first == n)
                        return e.second;
                return -1;
            }
        };

        int32_t blk(int32_t r) { return (r + 0x3ff) >> 10; } // r is small and not negative here

        void testNamedFit()
        {
            struct Case
            {
                int32_t v1, v2, v3, v4;           // the values of the four fixed names (-1: absent)
                std::vector<int32_t> list;        // values of the list names l0, l1, ... (-1: absent)
                uint32_t flag;
                uint32_t w60, w74, w78, w7c, wa8, wac;
                int32_t limit;
            };
            const Case cases[] = {
                {5000, 2048, 100, 7, {1, 2000, -1}, 0, 5000, 10000, 3000, 4, 2, 1, 40},
                {-1, -1, -1, -1, {}, 0, 0, 0, 0, 0, 0, 0, 5},
                {-1, 3, 0, 0, {-1, -1}, 0, 1024, 1025, 2049, 1, 0, 0, 3},
                {0, 0, 0, 1, {0}, 2, 4096, 4096, 4096, 4, 7, 3, 100},
                {1, 1, 1, 1, {1, 1, 1, 1}, 1, 1, 1, 1, 1, 100, 1, 1000},
                {9000, 9000, 9000, 9000, {9000, 9000}, 0, 20000, 20000, 20000, 6, 0, 0, 7},
                {9000, 9000, 9000, 9000, {9000, 9000}, 0, 20000, 20000, 20000, 6, 0, 0, 1000},
                {1, 5, 0, 0, {}, 0, 0, 0, 3, 0, 9, 9, 2},
            };
            for (const Case &c : cases)
            {
                fill(kObj, 0x2000, 0);
                // the named table: the four fixed names, then the list names
                NamedModel nm;
                putStr(eStr1, "n1");
                putStr(eStr2, "n2");
                putStr(eStr3, "n3");
                putStr(eStr4, "n4");
                const int32_t fixed[4] = {c.v1, c.v2, c.v3, c.v4};
                const char *fixedNames[4] = {"n1", "n2", "n3", "n4"};
                for (int i = 0; i < 4; ++i)
                    if (fixed[i] != -1)
                        nm.entries.push_back({fixedNames[i], fixed[i]});
                // the pointer to the list: 0x30-byte strings, an empty one ends it
                const uint32_t listBase = kObj + 0x400;
                W32(ePtr, listBase);
                for (size_t i = 0; i < c.list.size(); ++i)
                {
                    char nbuf[8];
                    nbuf[0] = 'l';
                    nbuf[1] = static_cast<char>('0' + i);
                    nbuf[2] = 0;
                    putStr(listBase + static_cast<uint32_t>(i) * 0x30, nbuf);
                    if (c.list[i] != -1)
                        nm.entries.push_back({nbuf, c.list[i]});
                }
                // shuffle in an unrelated entry at the front and an unused one at the end
                const uint32_t entryBase = eNames - 0x10;
                std::vector<std::pair<std::string, int32_t>> all;
                all.push_back({"zz", 99});
                for (const auto &e : nm.entries)
                    all.push_back(e);
                all.push_back({"yy", 98});
                fill(entryBase, 0x40 * 16, 0);
                for (size_t i = 0; i < all.size(); ++i)
                {
                    W32(entryBase + static_cast<uint32_t>(i) * 0x40, static_cast<uint32_t>(all[i].second));
                    putStr(entryBase + static_cast<uint32_t>(i) * 0x40 + 0x10, all[i].first.c_str());
                }
                W32(eCount, static_cast<uint32_t>(all.size()));
                W32(eW0, c.flag);
                W32(eW60, c.w60);
                W32(eW74, c.w74);
                W32(eW78, c.w78);
                W32(eW7c, c.w7c);
                W32(eWa8, c.wa8);
                W32(eWac, c.wac);
                W32(eLimit, static_cast<uint32_t>(c.limit));

                // expected (the Ghidra expression, with the listing's arithmetic)
                int32_t counted = 0, fp = 0, istack = 0;
                if ((c.flag & 2) == 0)
                {
                    istack = 1;
                    fp = 1;
                    const int32_t r1 = nm.find("n1"), r2 = nm.find("n2"), r3 = nm.find("n3"), r4 = nm.find("n4");
                    if (r1 >= 0)
                        ++counted;
                    if (r2 >= 0)
                    {
                        ++counted;
                        fp = blk(r2) + 1;
                    }
                    if (r3 >= 0)
                    {
                        ++counted;
                        fp += blk(r3);
                    }
                    if (r4 > 0)
                    {
                        ++counted;
                        fp += blk(r4);
                    }
                    for (size_t i = 0; i < c.list.size(); ++i)
                    {
                        if (c.list[i] >= 0)
                        {
                            ++counted;
                            fp += blk(c.list[i]);
                        }
                    }
                }
                const int32_t blocksSum = static_cast<int32_t>((c.w60 + 0x3ff) >> 10) + 2 + static_cast<int32_t>((c.w74 + 0x3ff) >> 10) +
                                          static_cast<int32_t>((c.w78 + 0x3ff) >> 10) * static_cast<int32_t>(c.w7c);
                const int32_t aa = static_cast<int32_t>(c.w7c) + 4 - (counted + static_cast<int32_t>(c.wa8)) + 1;
                int32_t bb = 1 - (istack + static_cast<int32_t>(c.wac));
                if (bb < 0)
                    bb = 0;
                bb += 1;
                const int32_t total = blocksSum - fp + aa / 2 + bb / 2;
                const uint32_t want = c.limit < total ? 0u : 1u;
                GA2T_CHECK(Common_NamedBlocksFit() == want);
                // the boundary: raising or lowering the limit by one flips the answer exactly at the total
                W32(eLimit, static_cast<uint32_t>(total));
                GA2T_CHECK(Common_NamedBlocksFit() == 1u);
                W32(eLimit, static_cast<uint32_t>(total - 1));
                GA2T_CHECK(Common_NamedBlocksFit() == 0u);
            }
        }
    } // namespace

    int runWt9Small()
    {
        installArena();
        const int before = counters().failures;
        testAddresses();
        testSceneControl();
        testSetters();
        testWrappers();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt9Small);

    int runWt9Cache()
    {
        installArena();
        const int before = counters().failures;
        testFcache();
        testPools();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt9Cache);

    int runWt9Tables()
    {
        installArena();
        const int before = counters().failures;
        testAngles();
        testSeed();
        testNodeTree();
        testNamedFit();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt9Tables);
} // namespace tests
GA2_END_DISC_NS

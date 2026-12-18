// Art-free tests of the wave t99 game natives (compiled once per disc): the rotated-argument wrapper C01170 and the flag word setter
// C02881 (mugen-1, eigou-1, eigou-2) and the text entry reset of the global object's child C02900. Expected values are worked out
// from the instruction listings (dossiers); the callees run for real on the same memory image. The per-disc numbers (the offsets
// of the child word, the lui / lw pair of the pointer variable and the callee's own word offsets) are the listings' numbers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t99.h"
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
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void beginCtx99()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            c.pc = 0x00400100u;
        }
        constexpr uint32_t L99(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_2cca6c_t99 == L99(0x2D, -0x3594));
        constexpr uint32_t kChildOffset = 0x828;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_2cca6c_t99 == L99(0x2F, -0x7044));
        constexpr uint32_t kChildOffset = 0xCE0;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_2cca6c_t99 == L99(0x2D, -0x1A74));
        constexpr uint32_t kChildOffset = 0x828;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_2cca6c_t99 == L99(0x2F, 0x7070));
        constexpr uint32_t kChildOffset = 0xECC;
#else
        static_assert(kData_Ptr_2cca6c_t99 == L99(0x2F, -0x5F94));
        constexpr uint32_t kChildOffset = 0xCE0;
#endif
    } // namespace

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ---------------------------------------------------------------------------------------------------- C01170
    int runWT99SetWordByModeSwapped()
    {
        const int before = counters().failures;
        // the callee's word offsets of the listing of C01171 (the word of self it stores, the word of other it reads)
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kWord = 0x94, kSource = 0x1F8;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kWord = 0x7C, kSource = 0x258;
#else
        constexpr uint32_t kWord = 0x44, kSource = 0x1F8;
#endif
        constexpr uint32_t kSelf = 0x00800000u, kOther = 0x00810000u;
        auto setup = [&]() {
            beginCtx99();
            W32(kSelf + kWord, 0xA5A5A5A5u);
            W32(kOther + kWord, 0xC3C3C3C3u);   // the other object is only read
            W32(kOther + kSource, 0x80001234u);
            W32(kSelf + kSource, 0x7EEDBEEFu);  // swapped roles would read this word
        };
        // the arguments are (other, mode, self): mode 0 stores the word of `other` in `self` and returns it
        setup();
        GA2T_CHECK(Game_SetWordByModeSwapped_C01170(gptr<void>(kOther), 0, gptr<void>(kSelf)) == 0x80001234u);
        GA2T_CHECK(R32(kSelf + kWord) == 0x80001234u && R32(kOther + kWord) == 0xC3C3C3C3u);
        // mode 1: -1 goes to self and is returned
        setup();
        GA2T_CHECK(Game_SetWordByModeSwapped_C01170(gptr<void>(kOther), 1, gptr<void>(kSelf)) == 0xFFFFFFFFu);
        GA2T_CHECK(R32(kSelf + kWord) == 0xFFFFFFFFu && R32(kOther + kWord) == 0xC3C3C3C3u);
        // every other mode (a whole 64-bit register): nothing is stored, 1 is returned
        const int64_t others[] = {2, -1, 0x100000000ll, 0x100000001ll, -0x100000000ll, INT64_MIN};
        for (const int64_t mode : others)
        {
            setup();
            GA2T_CHECK(Game_SetWordByModeSwapped_C01170(gptr<void>(kOther), mode, gptr<void>(kSelf)) == 1u);
            GA2T_CHECK(R32(kSelf + kWord) == 0xA5A5A5A5u && R32(kOther + kWord) == 0xC3C3C3C3u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99SetWordByModeSwapped);

    // ---------------------------------------------------------------------------------------------------- C02881
    int runWT99SetDeviceFlagWord0To1()
    {
        const int before = counters().failures;
        beginCtx99();
        for (const uint32_t original : {0u, 7u, 0xffffffffu})
        {
            W32(kData_DeviceControllerFlagWords - 4, 0x5a5a5a5au);
            W32(kData_DeviceControllerFlagWords, original);
            W32(kData_DeviceControllerFlagWords + 4, 0xa5a5a5a5u);
            GA2T_CHECK(Game_SetDeviceFlagWord0To1_C02881() == 0);
            GA2T_CHECK(R32(kData_DeviceControllerFlagWords) == 1u);
            GA2T_CHECK(R32(kData_DeviceControllerFlagWords - 4) == 0x5a5a5a5au && R32(kData_DeviceControllerFlagWords + 4) == 0xa5a5a5a5u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99SetDeviceFlagWord0To1);
#endif

    // ---------------------------------------------------------------------------------------------------- C02900
    int runWT99ResetTextEntriesOfGlobalChild()
    {
        const int before = counters().failures;
        constexpr uint32_t kGlobal = 0x00820000u, kChild = 0x00830000u, kText = 0x00840000u;
        constexpr uint32_t kDecoyChild = 0x00850000u, kDecoyText = 0x00860000u;
        for (const int32_t count : {2, 0, -3, 1})
        {
            beginCtx99();
            W32(kData_Ptr_2cca6c_t99, kGlobal);
            // the other discs' child word offsets lead to a decoy whose text object must stay untouched
            for (const uint32_t off : {0x828u, 0xCE0u, 0xECCu})
                W32(kGlobal + off, kDecoyChild);
            W32(kGlobal + kChildOffset, kChild);
            W32(kChild + 0x164, kText);
            W32(kDecoyChild + 0x164, kDecoyText);
            std::memset(mem(kText), 0x5c, 0x2000);
            std::memset(mem(kDecoyText), 0x5c, 0x2000);
            W32(kText + 0x1c08, static_cast<uint32_t>(count));
            W32(kText + 0x1c10, 0x40490fdbu);
            W32(kText + 4, 0x01020304u);
            W32(kText + 12, 0x7f000000u);
            W32(kDecoyText + 0x1c08, 0x7u);
            const uint32_t decoyWord = R32(kDecoyText + 0x1c0c);
            GA2T_CHECK(Game_ResetTextEntriesOfGlobalChild_C02900() == 0);
            // Game_ResetTextEntries of the text object: the count is copied to +0x1c0c, entry i (8 bytes, flags at +4) keeps its
            // bits 24..30 and gets bit 31, the float at +0x1c10 lands in the word array at +0x1000
            GA2T_CHECK(R32(kText + 0x1c0c) == static_cast<uint32_t>(count));
            if (count >= 1)
            {
                GA2T_CHECK(R32(kText + 4) == ((0x01020304u & 0x00ffffffu) | 0x80000000u));
                GA2T_CHECK(R32(kText + 0x1000) == 0x40490fdbu);
            }
            else
            {
                GA2T_CHECK(R32(kText + 4) == 0x01020304u && R32(kText + 0x1000) == 0x5c5c5c5cu);
            }
            if (count >= 2)
            {
                GA2T_CHECK(R32(kText + 12) == ((0x7f000000u & 0x00ffffffu) | 0x80000000u));
                GA2T_CHECK(R32(kText + 0x1004) == 0x40490fdbu);
            }
            else
            {
                GA2T_CHECK(R32(kText + 12) == 0x7f000000u && R32(kText + 0x1004) == 0x5c5c5c5cu);
            }
            GA2T_CHECK(R32(kDecoyText + 0x1c0c) == decoyWord);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99ResetTextEntriesOfGlobalChild);
} // namespace tests
GA2_END_DISC_NS

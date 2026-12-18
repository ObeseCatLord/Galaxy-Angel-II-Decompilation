// r3 recheck: tests for the paths behind the formerly hidden second generated chunk (kFindAddress word search tail
// paths, kCopy word-copy exit with a2 upper bits, the C06356 per-disc scalar tail on pre-filled memory).
#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kArr = 0x00902000u, kDst = 0x00100000u, kSrc = 0x00110000u, kObj = 0x00900000u;
        constexpr uint64_t kRa = 0x12345678abcdef00ull;

        void put32(uint32_t p, uint32_t v) { std::memcpy(mem(p), &v, 4); }
        uint32_t get32(uint32_t p) { uint32_t v; std::memcpy(&v, mem(p), 4); return v; }
        void set(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], v); }
        uint64_t get(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        void enter(R5900Context &c, uint32_t pc)
        {
            c.pc = pc;
            c.branch_pc = 0xdeadbeefu;
            c.in_delay_slot = false;
            set(c, 29, 0x00101000u);
            set(c, 31, kRa);
        }

        // kFindAddress (C05964): lw v0,0(a0); beq v0,a2 -> movz/jr; else sltu v0,a0,a1 (a1 is an exclusive bound that
        // is still READ once: the word at the bound can match but then the result is null). a2 is compared as a whole
        // 64-bit register against the sign-extended word.
        void testFindAddress()
        {
            installArena();
            ::ga2::g_env.runtime = nullptr;
            auto &c = installContext();
            struct Case { uint32_t first, end; uint64_t a2; uint32_t want; };
            put32(kArr + 0, 4u);
            put32(kArr + 4, 9u);
            put32(kArr + 8, 7u);
            put32(kArr + 12, 0u);
            put32(kArr + 16, 5u);
            put32(kArr + 20, 0xfffffff0u);
            const Case cases[] = {
                {kArr + 12, kArr + 12, 0u, 0u},                  // first word matches but first == end: movz nulls it
                {kArr + 12, kArr + 12, 6u, 0u},                  // mismatch with first == end: beql slot nulls it
                {kArr, kArr + 8, 7u, 0u},                        // match is the word AT the bound: not in range, null
                {kArr, kArr + 12, 7u, kArr + 8},                 // match inside the range
                {kArr + 4, kArr + 12, 9u, kArr + 4},             // match on the first word, in range
                {kArr + 16, kArr, 5u, 0u},                       // first above end, first word matches: null
                {kArr + 16, kArr, 1u, 0u},                       // first above end, mismatch: null
                {kArr, kArr + 8, 0x100000004ull, 0u},            // a2 upper bits set: whole-register compare fails
                {kArr + 20, kArr + 24, sx(0xfffffff0u), kArr + 20}, // negative word matches sign-extended a2
                {kArr + 20, kArr + 24, 0xfffffff0ull, 0u},       // zero-extended a2 does not match the lw result
                {kArr, kArr + 4, 4u, kArr},                      // single in-range word
                {kArr + 4, kArr + 4, 9u, 0u},                    // empty range, word matches
            };
            for (const auto &t : cases)
            {
                enter(c, kAddr_Sce_kFindAddress_C05964);
                set(c, 4, t.first);
                set(c, 5, t.end);
                set(c, 6, t.a2);
                const auto got = Sce_kFindAddress_C05964(gptr<const int32_t>(t.first), gptr<const int32_t>(t.end),
                                                         static_cast<int32_t>(t.a2));
                GA2T_CHECK(got.addr == t.want);
                GA2T_CHECK(get(c, 2) == t.want && get(c, 4) == t.want);
                GA2T_CHECK(c.pc == static_cast<uint32_t>(kRa) && c.branch_pc == kAddr_Sce_kFindAddress_C05964 + 0x38u);
                GA2T_CHECK(get(c, 6) == t.a2 && get(c, 5) == t.end);
            }
            c.pc = 0;
        }

        // kCopy (C05963/C05972/C05986/C06045): srl a2,a2,2 narrows a2 to its low word, so upper bits are ignored.
        void testKCopyUpperBits()
        {
            using CopyFn = uint64_t (*)(gptr<void>, gptr<const void>, uint32_t);
            struct CopyCase { CopyFn fn; uint32_t entry; };
            const CopyCase copies[] = {
                {Common_KCopy_C05963, kAddr_Common_KCopy_C05963},
                {Common_KCopy_C05972, kAddr_Common_KCopy_C05972},
                {Common_KCopy_C05986, kAddr_Common_KCopy_C05986},
                {Common_KCopy_C06045, kAddr_Common_KCopy_C06045},
            };
            installArena();
            auto &c = installContext();
            // the word loop's back-edge checkpoint (abi::spin) is fatal without a runtime
            PS2Runtime runtime;
            runtime.eeScheduler().reset(::ga2::g_arena, c);
            ::ga2::g_env.runtime = &runtime;
            for (const auto &t : copies)
            {
                // two words copied, a2 = 0x1_0000_0008: low word 8 -> 2 words
                put32(kSrc, 0xa1a2a3a4u); put32(kSrc + 4, 0xb1b2b3b4u); put32(kSrc + 8, 0xc1c2c3c4u);
                put32(kDst, 0); put32(kDst + 4, 0); put32(kDst + 8, 0x55555555u);
                enter(c, t.entry);
                set(c, 4, kDst); set(c, 5, kSrc); set(c, 6, 0x100000008ull); set(c, 7, 0x77u);
                GA2T_CHECK(t.fn(gptr<void>(kDst), gptr<const void>(kSrc), 8u) == 0u);
                GA2T_CHECK(get32(kDst) == 0xa1a2a3a4u && get32(kDst + 4) == 0xb1b2b3b4u && get32(kDst + 8) == 0x55555555u);
                GA2T_CHECK(get(c, 4) == sx(kDst + 8) && get(c, 5) == sx(kSrc + 8));
                GA2T_CHECK(get(c, 6) == 2u && get(c, 7) == 2u && get(c, 2) == 0u && get(c, 3) == sx(0xb1b2b3b4u));
                GA2T_CHECK(c.branch_pc == t.entry + 0x30u && c.pc == static_cast<uint32_t>(kRa));

                // a2 = 0x1_0000_0003: low word 3 >> 2 == 0, nothing copied, v1 untouched, v0 = 0 in the jr slot
                put32(kDst, 0xfeedfaceu);
                enter(c, t.entry);
                set(c, 4, kDst); set(c, 5, kSrc); set(c, 6, 0x100000003ull); set(c, 7, 0x77u); set(c, 3, 0x1234u);
                set(c, 2, 0x99u);
                GA2T_CHECK(t.fn(gptr<void>(kDst), gptr<const void>(kSrc), 3u) == 0u);
                GA2T_CHECK(get32(kDst) == 0xfeedfaceu);
                GA2T_CHECK(get(c, 4) == kDst && get(c, 5) == kSrc && get(c, 6) == 0u && get(c, 7) == 0u);
                GA2T_CHECK(get(c, 3) == 0x1234u && get(c, 2) == 0u);
                GA2T_CHECK(c.branch_pc == t.entry + 0x30u && c.pc == static_cast<uint32_t>(kRa));
            }
            ::ga2::g_env.runtime = nullptr;
            c.pc = 0;
        }

        // C06356: pre-fill the object so every skipped or extra store shows; per-disc scalar tail from the listing.
        void testParticleStores()
        {
            installArena();
            ::ga2::g_env.runtime = nullptr;
            auto &c = installContext();
            for (uint32_t i = 0; i < 0x60u; i += 4)
                put32(kObj + i, 0xa5a5a5a5u);
            enter(c, kAddr_CSlgParticleObj_vfn_2_C06356);
            set(c, 4, kObj);
            c.vu0_vf[0] = _mm_set_epi32(0x44444444, 0x33333333, 0x22222222, 0x11111111);
            CSlgParticleObj_vfn_2_C06356(gptr<void>(kObj));
            for (uint32_t q = 0; q < 0x30u; q += 0x10u)
                GA2T_CHECK(get32(kObj + q) == 0x11111111u && get32(kObj + q + 4) == 0x22222222u &&
                           get32(kObj + q + 8) == 0x33333333u && get32(kObj + q + 12) == 0x44444444u);
            constexpr uint32_t one = 0x3f800000u;
            GA2T_CHECK(get32(kObj + 0x30) == 0u && get32(kObj + 0x34) == one && get32(kObj + 0x38) == 0u &&
                       get32(kObj + 0x3c) == one && get32(kObj + 0x40) == 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(get32(kObj + 0x44) == one && get32(kObj + 0x48) == one && get32(kObj + 0x4c) == one);
            GA2T_CHECK(get32(kObj + 0x50) == 0xa5a5a5a5u);
            GA2T_CHECK(c.branch_pc == kAddr_CSlgParticleObj_vfn_2_C06356 + 0x38u);
#else
            GA2T_CHECK(get32(kObj + 0x44) == one && get32(kObj + 0x48) == one);
            GA2T_CHECK(get32(kObj + 0x4c) == 0xa5a5a5a5u);
            GA2T_CHECK(c.branch_pc == kAddr_CSlgParticleObj_vfn_2_C06356 + 0x34u);
#endif
            GA2T_CHECK(get(c, 2) == kObj + 0x10u && get(c, 3) == kObj + 0x20u && get(c, 1) == one);
            GA2T_CHECK(c.pc == static_cast<uint32_t>(kRa));
            c.pc = 0;
        }
    } // namespace

    int runWR3RecheckTests()
    {
        const int before = counters().failures;
        testFindAddress();
        testKCopyUpperBits();
        testParticleStores();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWR3RecheckTests);
} // namespace tests
GA2_END_DISC_NS

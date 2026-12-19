// t123: art-free tests of _sceMpegErrorBdec (C05287) and _skipMB0 (C05308). The callback owner's table sends the events to stubs
// registered in the test function table (tests/w_t115_support.h), so the order and arguments of the dispatches are seen; every
// case runs as a guest entry through the call-in thunk and as a C++ call. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t123.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kDec = 0x00900000u, kOwner = 0x00901000u, kTable = 0x00902000u;
        constexpr uint32_t kOut0 = 0x00903000u, kOut1 = 0x00903100u, kOut2 = 0x00903200u, kFlags = 0x00903300u;
        constexpr uint32_t kFill = 0xaaaaaaaau;

        // the owner whose table (+0x40) routes event n to stub n (event 0: the error event of _sceMpegError)
        void setupOwner(uint32_t decAddr, uint32_t ownerWord)
        {
            put32(decAddr + 0x868u, ownerWord);
            put32(decAddr + 0xcu, 0x1u); // _sceMpegError: the object's word +0xc must be nonzero
            put32(kOwner + 0x40u, kTable);
            for (uint32_t event = 0u; event < 4u; ++event)
            {
                put32(kTable + event * 12u + 0xcu, stubAddress(event));
                put32(kTable + event * 12u + 0x10u, 0x1000u + event);
                put32(kTable + event * 12u + 0x14u, 0u);
            }
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
    }

    // C05287: error string through _sceMpegError (event 0 to stub 0), then the events 2 and 3 to stubs 2 and 3 with the event word
    // at the frame base; the status register's interrupt enable bit survives (DIntr / EIntr around the DMA stop).
    int runW123ErrorBdec()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (const uint32_t ownerWord : {kOwner})
                for (const bool enabled : {true, false})
                    for (const uint64_t mpeg : {static_cast<uint64_t>(kDec), static_cast<uint64_t>(0x1234567800000000ull | kDec)})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        env.ctx.cop0_status = enabled ? 0x00010001u : 0x00000001u;
                        setupOwner(kDec, ownerWord);
                        stubs().peekAddress = kStack - 0x40u; // the event word at the frame base
                        (void)invoke<&_sceMpegErrorBdec>(env, guest, kAddr__sceMpegErrorBdec, mpeg, 0x77u, 0x1111u, 0x2222u, 0x3333u,
                                                         0x4444u, 0x5555u, 0x6666u);
                        const uint64_t owner = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(ownerWord)));
                        GA2T_CHECK(env.preserved() && entered(env, guest));
                        GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x10u) == kReturn);
                        GA2T_CHECK(get32(kStack - 0x40u) == 3u);
                        GA2T_CHECK(env.ctx.cop0_status == (enabled ? 0x00010001u : 0x00000001u));
                        const auto &seen = stubs().seen;
                        GA2T_CHECK(seen.size() == 3u);
                        if (seen.size() != 3u)
                            continue;
                        // _sceMpegError: dispatch(owner, &event) with the event {0, string address} in its 0x20-byte frame
                        GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == owner);
                        GA2T_CHECK(seen[0].a2 == 0x1000u);
                        GA2T_CHECK(seen[0].a1 == kStack - 0x40u - 0x20u);
                        GA2T_CHECK(seen[1].stub == 2u && seen[1].a0 == owner && seen[1].a1 == kStack - 0x40u && seen[1].peek == 2u &&
                                   seen[1].a2 == 0x1002u);
                        GA2T_CHECK(seen[2].stub == 3u && seen[2].a0 == owner && seen[2].a1 == kStack - 0x40u && seen[2].peek == 3u &&
                                   seen[2].a2 == 0x1003u);
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW123ErrorBdec);

    // C05308: the listing's stores and branches on +0x160 / +0x184, including the re-reads after the stores (aliased outputs).
    int runW123SkipMb0()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (const uint32_t state160 : {1u, 2u, 3u})
                for (const uint32_t state184 : {2u, 3u, 5u})
                    for (int alias = 0; alias < 3; ++alias)
                        for (const uint32_t slotIndex : {0u, 2u, 0xfffffff0u})
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            setupOwner(kDec, kOwner);
                            put32(kDec + 0x160u, state160);
                            put32(kDec + 0x184u, state184);
                            put32(kDec + 0x820u, slotIndex);
                            const uint32_t slotWord = kDec + slotIndex * 0x140u + 0x6dcu;
                            put32(slotWord, 0u);
                            put32(kDec + 0x1c0u, 0u);
                            for (uint32_t i = 0; i < 8u; ++i)
                            {
                                put32(kOut0 + 4u * i, kFill);
                                put32(kOut1 + 4u * i, kFill);
                                put32(kOut2 + 4u * i, kFill);
                            }
                            put32(kFlags, 0xffffffffu);
                            // alias 1: out1 is the +0x184 word; alias 2: out2 is the +0x160 word and its neighbour (+0x164)
                            const uint32_t out1 = alias == 1 ? kDec + 0x184u : kOut1;
                            const uint32_t out2 = alias == 2 ? kDec + 0x160u : kOut2;
                            const uint64_t out1Arg = 0x5a5a000000000000ull | out1, out2Arg = 0x3c3c000000000000ull | out2;
                            // the expected effects, computed in the order of the listing
                            uint32_t w160 = state160, w184 = state184;
                            const uint32_t eq1 = alias == 1 ? 1u : 0u; // the stored 1 replaces +0x184 when aliased
                            uint32_t expectOut0 = (state160 == 2u) ? 0u : kFill;
                            uint32_t expectOut1Word = w184 == 3u ? 2u : 1u;
                            (void)eq1;
                            if (alias == 1)
                                w184 = expectOut1Word;
                            uint32_t expectOut2 = kFill;
                            uint32_t expectOut2b = kFill;
                            if (state184 != 3u)
                            {
                                const uint32_t equal = (w184 == 2u) ? 1u : 0u; // re-read after the store to out1
                                expectOut2 = equal;
                                expectOut2b = equal;
                                if (alias == 2)
                                {
                                    w160 = equal;
                                }
                            }
                            const bool callsError = w160 == 1u; // +0x160 read again after the stores
                            const int expectResult = callsError ? 0 : 1;
                            stubs().peekAddress = 0u;
                            const int64_t got = static_cast<int32_t>(invoke<&_skipMB0>(env, guest, kAddr__skipMB0, static_cast<uint64_t>(kDec),
                                                                                         gptr<uint32_t>(kOut0), out1Arg, out2Arg,
                                                                                         gptr<uint32_t>(kFlags), 0x9999u, 0xaaaau, 0xbbbbu));
                            GA2T_CHECK(got == expectResult);
                            GA2T_CHECK(env.preserved() && entered(env, guest));
                            GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x10u) == kReturn);
                            GA2T_CHECK(get32(slotWord) == 1u && get32(kDec + 0x1c0u) == 1u);
                            GA2T_CHECK(get32(kOut0) == expectOut0 && get32(kOut0 + 4u) == expectOut0 && get32(kOut0 + 0x10u) == expectOut0 &&
                                       get32(kOut0 + 0x14u) == expectOut0 && get32(kOut0 + 8u) == kFill && get32(kOut0 + 0xcu) == kFill);
                            if (alias != 1)
                                GA2T_CHECK(get32(kOut1) == expectOut1Word);
                            if (alias != 2 && alias != 1)
                            {
                                GA2T_CHECK(get32(kOut2) == expectOut2 && get32(kOut2 + 4u) == expectOut2b);
                            }
                            if (alias == 2)
                            {
                                if (state184 != 3u)
                                    GA2T_CHECK(get32(kDec + 0x160u) == expectOut2 && get32(kDec + 0x164u) == expectOut2b);
                                else
                                    GA2T_CHECK(get32(kDec + 0x160u) == state160 && get32(kDec + 0x164u) == 0u);
                            }
                            else if (alias == 1)
                            {
                                GA2T_CHECK(get32(kOut2) == expectOut2 && get32(kOut2 + 4u) == expectOut2b);
                                GA2T_CHECK(get32(kDec + 0x184u) == expectOut1Word);
                            }
                            GA2T_CHECK(get32(kFlags) == 0xfffffffeu);
                            const auto &seen = stubs().seen;
                            GA2T_CHECK(seen.size() == (callsError ? 1u : 0u));
                            if (callsError && seen.size() == 1u)
                            {
                                GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == kOwner);
                                GA2T_CHECK(get32(seen[0].a1 + 4u) == kData_Str_2ee7d0_t123 && get32(seen[0].a1) == 0u);
                            }
                        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW123SkipMb0);
}
GA2_END_DISC_NS

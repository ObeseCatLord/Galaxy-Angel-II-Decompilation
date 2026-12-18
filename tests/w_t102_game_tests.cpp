// Art-free tests of the wave t102 wrappers (compiled once per disc). Each wrapper runs on synthetic guest memory with its native
// callee; the expected bytes are worked out from the callee's listing for the chosen state, not by calling anything twice. The
// wrappers that only forward an object (C03872, C04039) are checked against a decoy: the owner holds a trap where a wrong
// argument would be walked or written.
#include "w_t40_env.h"

#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t99.h"

#include <climits>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t40;

    namespace
    {
        constexpr uint32_t kBase = 0x00c40000u, kSize = 0x00020000u;
        std::vector<uint8_t> snapshot() { return std::vector<uint8_t>(::ga2test::mem(kBase), ::ga2test::mem(kBase) + kSize); }
        void clearRegion() { std::memset(::ga2test::mem(kBase), 0, kSize); }
        // every byte of the region equals `before` except the listed words (4 bytes each)
        bool onlyWordsChanged(const std::vector<uint8_t> &before, std::initializer_list<uint32_t> words)
        {
            std::vector<uint8_t> expect = before;
            const auto now = snapshot();
            for (uint32_t w : words)
                std::memcpy(expect.data() + (w - kBase), now.data() + (w - kBase), 4);
            return expect == now;
        }
        bool continueNativeCheckpoint(PS2Runtime &, R5900Context *) { return true; }
    } // namespace

    int runWT102Tests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;
        const auto oldService = ::ga2::abi::g_checkpointService;
        ::ga2::abi::g_checkpointService = &continueNativeCheckpoint;
        struct Restore
        {
            ::ga2::abi::CheckpointService previous;
            ~Restore() { ::ga2::abi::g_checkpointService = previous; }
        } restore{oldService};

        // ---- C02599, C02742: the range object at self + 0x60 (an empty range and no block to free)
        {
            const uint32_t self = kBase + 0x4000u;
            for (auto call : {&Game_ReleaseRangeStorageAt60_C02599, &Game_ReleaseRangeStorageAt60_C02742})
            {
                // bit 1 of the flag word set: its masked value (2) comes back and nothing is written
                clearRegion();
                wr(self + 0x1C, 0x55u); // the same word of the owner itself: a callee called with self would use it
                wr(self + 0x60 + 0x1C, 0x0Fu);
                auto snap = snapshot();
                GA2T_CHECK(call(gptr<void>(self)) == 2u);
                GA2T_CHECK(onlyWordsChanged(snap, {}));
                // bit 1 clear, no block (+4 is 0): the flag word becomes flags | 2 and is returned
                clearRegion();
                wr(self + 0x1C, 0x2u);
                wr(self + 0x60 + 0x1C, 0x8u);
                snap = snapshot();
                GA2T_CHECK(call(gptr<void>(self)) == 0xAu);
                GA2T_CHECK(rd(self + 0x60 + 0x1C) == 0xAu && rd(self + 0x1C) == 0x2u);
                GA2T_CHECK(onlyWordsChanged(snap, {self + 0x60 + 0x1C}));
            }
        }

        // ---- C03872: CCamera::vfn_3 of self. The camera maths (view matrix at +0x20, its inverse at +0x60) is the callee's and has its own
        // tests; here an identical second object goes through the callee itself and both must end up byte for byte equal. The
        // words after +0xa0 carry a marker that must survive, and the matrix words are prefilled so that a missed call shows.
        {
            const uint32_t self = kBase + 0x1000u, twin = kBase + 0x1400u;
            clearRegion();
            for (const uint32_t obj : {self, twin})
            {
                wr(obj + 0, fbits(1.5f));
                wr(obj + 4, fbits(-2.25f));
                wr(obj + 8, fbits(3.0f));
                wr(obj + 12, fbits(1.0f));
                wr(obj + 0x10, fbits(0.1f));
                wr(obj + 0x14, fbits(-0.2f));
                wr(obj + 0x18, fbits(0.3f));
                for (uint32_t o = 0x1C; o < 0xA0; o += 4)
                    wr(obj + o, 0xDEADBEEFu);
                wr(obj + 0xA0, 0x600DF00Du);
            }
            CCamera_vfn_3(gptr<void>(twin));
            GA2T_CHECK(rd(twin + 0x20) != 0xDEADBEEFu && rd(twin + 0x90) != 0xDEADBEEFu);
            AdvMode_CRamblingCamera_vfn_3(gptr<void>(self));
            GA2T_CHECK(std::memcmp(::ga2test::mem(self), ::ga2test::mem(twin), 0xA4) == 0);
            GA2T_CHECK(rd(self + 0xA0) == 0x600DF00Du && rd(self + 0x1C) == 0xDEADBEEFu);
        }

        // ---- C04039: the walk of the node in the word at +4 of self. The walk changes no memory, so the owner carries the
        // trap: it is flagged (bit 1 of +8) and its list holds a child that links to itself, which never ends if it is walked.
        {
            const uint32_t self = kBase + 0x2000u, node = kBase + 0x2400u, child = kBase + 0x2800u, trap = kBase + 0x2C00u;
            clearRegion();
            wr(self + 4, node);
            wr(self + 8, 0xFFFFu);
            wr(self + 0x10, trap);
            wr(trap, trap);
            wr(trap + 8, 2u);
            // a flagged node with two plain children and the sentinel at +0x10 closing the circle
            wr(node + 8, 2u);
            wr(node + 0x10, child);
            wr(child, child + 0x100u);
            wr(child + 0x100u, node + 0x10u);
            wr(child + 8, 0u);
            wr(child + 0x108u, 0u);
            auto snap = snapshot();
            Game_WalkChildListFlaggedOfWord4_C04039(gptr<void>(self));
            GA2T_CHECK(onlyWordsChanged(snap, {}));
            // an unflagged node is not walked at all: its list is the trap
            wr(node + 8, 0xFFFDu);
            wr(node + 0x10, trap);
            snap = snapshot();
            Game_WalkChildListFlaggedOfWord4_C04039(gptr<void>(self));
            GA2T_CHECK(onlyWordsChanged(snap, {}));
        }

#if !GA2_DISC_IS(EIGOU_1)
        // ---- C06752: COmakeBgmPlayer slot 6 (Game_ReplaceFourReferences_C06754: four reference replacements, result 0)
        {
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kValues = 0x3C, kTable = 0x38, kPick = 0x88;
#else
            constexpr uint32_t kValues = 0x40, kTable = 0x3C, kPick = 0x8C;
#endif
            const uint32_t self = kBase + 0x6000u;
            auto obj = [](uint32_t k) { return kBase + 0x7000u + 0x100u * k; };
            auto val = [](uint32_t k) { return kBase + 0x8000u + 0x100u * k; };
            auto setup = [&](uint32_t gate, uint32_t pick) {
                clearRegion();
                for (uint32_t k = 0; k < 32; ++k)
                    wr(val(k) + 0x18, 5u + k);
                wr(self + 4, 0x4321u);
                wr(self + 8, gate);
                for (uint32_t i = 0; i < 4; ++i)
                {
                    wr(self + 0x20 + 4 * i, obj(i));
                    wr(self + kValues + 0x10 * i, val(10 + i));  // used when the gate is set and the pick equals i
                    wr(self + kTable + 16 * i, val(i));          // the table word of index 0 (the index words are 0)
                }
                wr(self + kPick, pick);
            };
            // gate clear: every object takes its table word
            setup(0u, 2u);
            GA2T_CHECK(COmakeBgmPlayer_vfn_6(gptr<void>(self)) == 0u);
            for (uint32_t i = 0; i < 4; ++i)
                GA2T_CHECK(rd(obj(i) + 0x28) == val(i) && rd(val(i) + 0x18) == 6u + i);
            // gate set, pick 2: object 2 takes the value word instead
            setup(1u, 2u);
            GA2T_CHECK(COmakeBgmPlayer_vfn_6(gptr<void>(self)) == 0u);
            for (uint32_t i = 0; i < 4; ++i)
                GA2T_CHECK(rd(obj(i) + 0x28) == (i == 2 ? val(12) : val(i)));
            GA2T_CHECK(rd(val(12) + 0x18) == 18u && rd(val(2) + 0x18) == 7u);
        }
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ---- C07203, C07204: the object in the word at +0x10 of the owner (Game_SetBit0ClearWordA0 / Game_SetBit1OfWord0AndTimer)
        {
            constexpr uint32_t kClr = 0xA0u, kTimer = 0x98u;
            const uint32_t owner = kBase + 0xA000u, node = kBase + 0xA400u;
            auto setup = [&](uint32_t word0, uint32_t timer) {
                clearRegion();
                wr(owner + 0x10, node);
                wr(owner + 0, 0x13572468u); // the owner's own words: a callee called with the owner would change them
                wr(owner + kClr, 0x55555555u);
                wr(owner + kTimer, 0x66666666u);
                wr(node + 0, word0);
                wr(node + kClr, 0x55555555u);
                wr(node + kTimer, timer);
            };
            // C07203: bit 0 of word 0 differs from set != 0 (the whole register): the bit follows and the word at kClr is cleared
            for (const int64_t set : {int64_t(1), int64_t(7), INT64_C(0x100000000), int64_t(-1)})
            {
                setup(0u, 0u);
                const auto snap = snapshot();
                Game_SetBit0ClearWordA0OfWord10_C07203(gptr<void>(owner), set);
                GA2T_CHECK(rd(node + 0) == 1u); // any non-zero 64-bit value counts as set
                GA2T_CHECK(rd(node + kClr) == 0u);
                GA2T_CHECK(onlyWordsChanged(snap, {node + 0, node + kClr}));
            }
            setup(1u, 0u); // the bit already matches: nothing changes
            auto snap = snapshot();
            Game_SetBit0ClearWordA0OfWord10_C07203(gptr<void>(owner), 3);
            GA2T_CHECK(onlyWordsChanged(snap, {}));
            setup(0xFFFFFFFFu, 0u); // set == 0 clears the bit
            Game_SetBit0ClearWordA0OfWord10_C07203(gptr<void>(owner), 0);
            GA2T_CHECK(rd(node + 0) == 0xFFFFFFFEu && rd(node + kClr) == 0u);
            // C07204: bit 1 of word 0 with the timer float at kTimer; on (whole register) sets, fast stores the fresh timer
            setup(0u, 0x3F800000u);
            snap = snapshot();
            Game_SetBit1OfWord0AndTimerOfWord10_C07204(gptr<void>(owner), 1, INT64_C(0x100000000));
            GA2T_CHECK(rd(node + 0) == 2u && rd(node + kTimer) == 0x3DCCCCCCu);
            GA2T_CHECK(onlyWordsChanged(snap, {node + 0, node + kTimer}));
            setup(0u, 0x3F800000u); // not fast: a timer above 0x3dcccccc is reset to 0.0
            Game_SetBit1OfWord0AndTimerOfWord10_C07204(gptr<void>(owner), 5, 0);
            GA2T_CHECK(rd(node + 0) == 2u && rd(node + kTimer) == 0u);
            setup(0u, 0x3C000000u); // not fast, timer in range: kept
            Game_SetBit1OfWord0AndTimerOfWord10_C07204(gptr<void>(owner), 5, 0);
            GA2T_CHECK(rd(node + 0) == 2u && rd(node + kTimer) == 0x3C000000u);
            setup(0xFFu, 0x3F800000u); // on == 0 clears bit 1
            Game_SetBit1OfWord0AndTimerOfWord10_C07204(gptr<void>(owner), 0, 1);
            GA2T_CHECK(rd(node + 0) == 0xFDu && rd(node + kTimer) == 0x3F800000u);
        }
#endif

#if GA2_DISC_IS(EIGOU_1)
        // ---- C02912: the word +0xb98 of the global object becomes 0, 64-bit zero comes back
        {
            const uint32_t global = kBase + 0xC000u;
            clearRegion();
            wr(kData_Ptr_2cca6c_t99, global);
            wr(global + 0xB94, 0xAAAAAAAAu);
            wr(global + 0xB98, 0xA5A5A5A5u);
            wr(global + 0xB9C, 0xBBBBBBBBu);
            GA2T_CHECK(Game_ClearGlobalObjectWordB98_C02912() == 0u);
            GA2T_CHECK(rd(global + 0xB94) == 0xAAAAAAAAu && rd(global + 0xB98) == 0u && rd(global + 0xB9C) == 0xBBBBBBBBu);
        }
#endif

        // ---- C00173: the lower-case path builder (the device prefix string "ab:cd/")
        {
            const uint32_t dst = kBase + 0xE000u, src = kBase + 0xE400u;
            const auto call = [&](const char *s, int64_t cap) {
                clearRegion();
                std::memcpy(::ga2test::mem(kData_Str_C00169_prefix), "ab:cd/", 7);
                put(src, s);
                std::memset(::ga2test::mem(dst), 0x77, 0x40);
                f.enter(0u);
                return Common_BuildLowerPathTail_C00173(gptr<char>(dst), gptr<const char>(src), cap);
            };
            GA2T_CHECK(call("Hello\\World", 32) == 17 && std::memcmp(::ga2test::mem(dst), "ab:cd/hello/world", 18) == 0);
            GA2T_CHECK(call("ab:cd/Foo", 32) == 9 && std::memcmp(::ga2test::mem(dst), "ab:cd/foo", 10) == 0);
            GA2T_CHECK(call("x", 6) == -1 && rb(dst) == 0x77u);
            GA2T_CHECK(call("x", 0x100000007ll) == 7 && rb(dst + 6) == 'x'); // the capacity is a whole register
            GA2T_CHECK(call("x", -1) == -1);
        }

#if GA2_DISC_IS(EIGOU_2)
        // ---- C07376: the low word of a1 * a2, sign-extended
        {
            struct Case
            {
                int32_t a, b;
            };
            const Case cases[] = {{3, 4}, {0, 5}, {-1, 5}, {0x10000, 0x10000}, {0x7FFFFFFF, 2}, {INT32_MIN, -1}, {-7, -9}, {0x12345678, 0x9ABCDEF}};
            for (const Case &c : cases)
            {
                const int64_t product = static_cast<int64_t>(c.a) * static_cast<int64_t>(c.b);
                const int32_t want = static_cast<int32_t>(static_cast<uint32_t>(product & 0xFFFFFFFFll));
                GA2T_CHECK(Axl_MulLow32_C07376(0xFFFFFFFF00000000ull, c.a, c.b) == want);
                GA2T_CHECK(Axl_MulLow32_C07376(0u, c.a, c.b) == want);
            }
        }
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT102Tests);
} // namespace tests
GA2_END_DISC_NS

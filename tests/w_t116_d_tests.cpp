// t116: art-free tests of C01664 / C01665 (flag set / clear with per-flag handlers). The handlers are native callees, so each
// case is compared with the effect of calling them directly, in the order the listing's compare tree gives, on an identical
// machine state: the object, the page at address 0 (null pointers) and the current word. Cases with handlers must change
// memory beyond the current word (so a missing call is seen).
#include "ga2gen.h"

#include "w_t115_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kGuard = 0xba8u, kCurrent = 0xba4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGuard = 0xd94u, kCurrent = 0xd90u;
#else
        constexpr uint32_t kGuard = 0x704u, kCurrent = 0x700u;
#endif
        constexpr uint32_t kSelf = 0x00900000u;
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x1000u);
            all.insert(all.end(), mem(0u), mem(0u) + 0x1000u);
            return all;
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // the listing's handler sequence for each flag value: 1 C01666, 2 C01719, 3 C01667, 4 C01718, 5 C01668
        std::vector<int> sequence(uint64_t flag)
        {
            switch (flag)
            {
            case 2u: return {1, 2, 3, 4, 5};
            case 8u: return {1, 2};
            case 0x20u:
            case 0x40u: return {1, 2, 3};
            case 4u:
            case 0x80u: return {1, 2, 4};
            case 0x100u: return {2};
            default: return {};
            }
        }
        void runReference(uint64_t flag, int64_t value, bool handlers = true)
        {
            const gptr<void> self(kSelf);
            Game_BuildMaskFromFlags(self);
            for (int step : handlers ? sequence(flag) : std::vector<int>{})
                switch (step)
                {
                case 1: Game_SweepFlagsByNestingCount_C01666(self, value); break;
                case 2: Game_StepCounterAndSetFlag(self, value); break;
                case 3: Game_ApplyNestedState_C01667(self, static_cast<uint64_t>(value)); break;
                case 4: Game_AdjustCounterAndNotifyChild_C01718(self, value); break;
                default: Game_AdjustCounterAndStoreFlags_C01668(self, static_cast<uint64_t>(value)); break;
                }
        }
    }

    int runW116FlagHandlers()
    {
        const int before = counters().failures;
        const uint64_t flags[] = {1u, 2u, 4u, 8u, 0x10u, 0x20u, 0x40u, 0x80u, 0x100u, 0x200u, 3u};
        for (const bool set : {true, false})
            for (bool guest : {true, false})
                for (const uint64_t flag : flags)
                    for (int variant = 0; variant < 5; ++variant)
                    {
                        // 0: guard and current allow the change; 1: guard word lacks the flag; 2: current word blocks (set) / lacks it (clear);
                        // 3: the flag as a whole register with extra upper bits: only bits that exist in the sign-extended words count;
                        // 4: guard word negative: its sign extension meets the upper register bits
                        uint64_t arg = flag;
                        uint32_t guard = static_cast<uint32_t>(flag) | 0x10000u;
                        uint32_t current = set ? 0x40000u : (static_cast<uint32_t>(flag) | 0x40000u);
                        if (variant == 1)
                            guard = 0x10000u;
                        if (variant == 2)
                            current = set ? (static_cast<uint32_t>(flag) | 0x40000u) : 0x40000u;
                        if (variant == 3)
                            arg = flag | 0x0000000100000000ull; // bit 32: in neither word
                        if (variant == 4)
                        {
                            guard = 0x80000000u;               // sign-extended: bits 31..63 set
                            arg = 0x0000000100000000ull;
                            current = set ? 0u : 0x80000000u;  // for clear: needs the flag in the current word too (sign extension)
                        }
                        // what the original does: 64-bit ANDs of the sign-extended words with the register
                        const uint64_t guardAnd = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(guard))) & arg;
                        const uint64_t currentExt = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(current)));
                        const bool pass = guardAnd != 0u && (set ? (currentExt & arg) == 0u : (currentExt & arg) != 0u);
                        std::vector<uint8_t> viaFunction, viaReference;
                        uint64_t got = 0;
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            put32(kSelf + kGuard, guard);
                            put32(kSelf + kCurrent, current);
                            const auto start = image();
                            if (set)
                                got = invoke<&Game_SetFlagAndRunHandlers_C01664>(env, guest, kAddr_Game_SetFlagAndRunHandlers_C01664,
                                                                                 gptr<void>(kSelf), arg);
                            else
                                got = invoke<&Game_ClearFlagAndRunHandlers_C01665>(env, guest, kAddr_Game_ClearFlagAndRunHandlers_C01665,
                                                                                   gptr<void>(kSelf), arg);
                            viaFunction = image();
                            GA2T_CHECK(got == (pass ? 1u : 0u));
                            GA2T_CHECK(env.preserved() && entered(env, guest));
                            GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) &&
                                       get64(kStack - 0x10u) == kReturn);
                            if (!pass)
                                GA2T_CHECK(viaFunction == start);
                        }
                        if (pass && !sequence(arg).empty())
                        {
                            // the handlers must leave a mark beyond the mask routine and the current word (else the case proves nothing)
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            put32(kSelf + kGuard, guard);
                            put32(kSelf + kCurrent, set ? (current | static_cast<uint32_t>(arg)) : (current & ~static_cast<uint32_t>(arg)));
                            runReference(arg, set ? 1 : 0, false);
                            GA2T_CHECK(image() != viaFunction);
                        }
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            put32(kSelf + kGuard, guard);
                            put32(kSelf + kCurrent, current);
                            if (pass)
                            {
                                put32(kSelf + kCurrent, set ? (current | static_cast<uint32_t>(arg)) : (current & ~static_cast<uint32_t>(arg)));
                                runReference(arg, set ? 1 : 0);
                            }
                            viaReference = image();
                        }
                        GA2T_CHECK(viaFunction == viaReference);
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116FlagHandlers);
}
GA2_END_DISC_NS

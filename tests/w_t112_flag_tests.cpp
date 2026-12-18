// t112: art-free test of C03964 (Game_SetFlag8AndRefresh_C03964): bit 3 of the word at +4 is set or cleared by the whole-register `on`, then the
// flag setter C03941 runs on the object. The effects of C03941 (native, tested elsewhere) come from running it on the restored state after
// the word was patched by hand: the decision (which bit, which polarity, when the call happens) is written out here.
#include "ga2gen.h"

#include "w_t104_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t104env;

    int runW112SetFlag8()
    {
        const int before = counters().failures;
        Env104 e;
        const uint32_t words[] = {0u, 8u, 0xffffffffu, 0xfffffff7u, 2u, 0xbau, 0x45u, 0x80000008u, 0x80000000u, 0x10u, 0x41u, 0x7u};
        const uint64_t ons[] = {0u, 1u, 0x100000000ull, 0x8000000000000000ull, 0xffffffffull, 0xffffffff00000000ull};
        for (const uint32_t word : words)
            for (const uint64_t on : ons)
            {
                e.reset();
                buildTable();
                presetHandleTable();
                presetInterfaceMgr();
                w32(kSelf + 4u, word);
                w32(kSelf + 0x24u, handleOf(3));
                w32(kMgr + 0x1Cu, handleOf(7));
                std::memset(mem(node(3)), 0x2E, 0x200);
                std::memset(mem(node(7)), 0x6D, 0x200);
                const auto start = image();
                // the listing: ori 8 for a nonzero register, and with -9 for zero; then the jal
                const uint32_t patched = on != 0u ? (word | 8u) : (word & 0xfffffff7u);
                w32(kSelf + 4u, patched);
                Game_SetRaNodeAndInterfaceFlags_C03941(gptr<void>(kSelf));
                const auto expected = image();
                restore(start);
                Game_SetFlag8AndRefresh_C03964(gptr<void>(kSelf), on);
                GA2T_CHECK(image() == expected);
                GA2T_CHECK(r32(kSelf + 4u) == patched);
                // the callee saw the patched word: its first effect (word +0x78 of the RA node) is the flag for that word
                GA2T_CHECK(r32(node(3) + 0x78u) == (((patched & 0xBAu) != 0u) ? 0u : 1u));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW112SetFlag8);
}
GA2_END_DISC_NS

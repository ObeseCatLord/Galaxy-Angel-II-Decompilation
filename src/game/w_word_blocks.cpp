#include "ga2gen.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    constexpr bool smallLayout = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
    constexpr uint32_t blockEnd = smallLayout ? 0x7a0 : GA2_DISC_IS(EIGOU_1) ? 0xe44 : 0xc58;

    void fillDescending(uint32_t entry, uint32_t end, unsigned last)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
        {
            for (unsigned i = 0; i <= last; ++i)
                ::ga2::store<uint32_t>(end - 4 * i, 1);
            return;
        }
        auto word = [&](unsigned r) { return static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[r])); };
        auto put = [&](unsigned r, uint32_t n) { ::ga2::abi::setScalarReg(ctx->r[r], static_cast<int32_t>(n)); };
        put(4, end);
        put(3, 1);
        put(2, last);
        // The branch slot decrements the address even on the final iteration.
        for (;;)
        {
            put(2, word(2) - 1);
            ::ga2::store<uint32_t>(word(4), word(3));
            put(4, word(4) - 4);
            ctx->branch_pc = entry + 0x24;
            ctx->in_delay_slot = false;
            if (static_cast<int32_t>(word(2)) < 0)
                break;
            ctx->pc = entry + 0x10;
            ::ga2::abi::spin(32);
            ctx = ::ga2::g_env.ctx;
        }
    }
}

// orig zettai 0x165c60, mugen-1 0x170260, mugen-2 0x167700, eigou-1 0x173f30, eigou-2 0x170d80; cluster C01743
// Writes one to every word in the backward range, including the final store at v0 == -1.
void Game_InitWordBlock_C01743(gptr<void> self)
{
    fillDescending(kAddr_Game_InitWordBlock_C01743, self.addr + blockEnd, smallLayout ? 33 : 38);
}

// orig zettai 0x165da0, mugen-1 0x1703a0, mugen-2 0x167840, eigou-1 0x174070, eigou-2 0x170ec0; cluster C01747
// Writes four words of 1, descending from the listed base address.
void Game_SetFourWordsOne_C01747(gptr<void> self)
{
    fillDescending(kAddr_Game_SetFourWordsOne_C01747, self.addr + blockEnd + 0x10, 3);
}

// orig zettai 0x165ee0, mugen-1 0x1704e0, mugen-2 0x167980, eigou-1 0x1741b0, eigou-2 0x171000; cluster C01751
// Writes four words of 1, descending from the listed base address.
void Game_SetFourWordsOne_C01751(gptr<void> self)
{
    fillDescending(kAddr_Game_SetFourWordsOne_C01751, self.addr + blockEnd + 0x20, 3);
}

GA2_END_DISC_NS

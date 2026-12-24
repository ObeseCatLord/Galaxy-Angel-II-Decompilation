// Wave t262: wrappers forwarding the incoming a0 to the queue of the handle at +0x30.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    void forwardQueue262(uint64_t self, uint32_t entry)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        // The nested frame saves the link from the jal at entry + 8.
        auto &ra = ::ga2::g_env.ctx->r[31];
        const auto saved = ra;
        ::ga2::abi::setScalarReg(ra, entry + 0x10u);
        Common_QueueTreeOfWord30_C00090(::ga2::gptr<void>(static_cast<uint32_t>(self)));
        ra = saved;
    }
}

// orig zettai 0x00196758, mugen-1 0x001a4850, mugen-2 0x001981f8, eigou-1 0x001a9dd0, eigou-2 0x001a53d8; cluster C02396
void Game_ForwardQueueTreeOfWord30_C02396(uint64_t self) { forwardQueue262(self, kAddr_Game_ForwardQueueTreeOfWord30_C02396); }

// orig zettai 0x001c1740, mugen-1 0x001c5d48, mugen-2 0x001c31e0, eigou-1 0x001cd310, eigou-2 0x001c68e0; cluster C02997
void Game_ForwardQueueTreeOfWord30_C02997(uint64_t self) { forwardQueue262(self, kAddr_Game_ForwardQueueTreeOfWord30_C02997); }

// orig zettai 0x001c2390, mugen-1 0x001c6968, mugen-2 0x001c3e30, eigou-1 0x001cdf58, eigou-2 0x001c7500; cluster C03004
void Game_ForwardQueueTreeOfWord30_C03004(uint64_t self) { forwardQueue262(self, kAddr_Game_ForwardQueueTreeOfWord30_C03004); }

// orig zettai 0x001c2d90, mugen-1 0x001c7378, mugen-2 0x001c4830, eigou-1 0x001ce990, eigou-2 0x001c7f10; cluster C03011
void Game_ForwardQueueTreeOfWord30_C03011(uint64_t self) { forwardQueue262(self, kAddr_Game_ForwardQueueTreeOfWord30_C03011); }

// orig zettai 0x001c58b0, mugen-1 0x001c9f68, mugen-2 0x001c7350, eigou-1 0x001d15b8, eigou-2 0x001cab00; cluster C03030
void Game_ForwardQueueTreeOfWord30_C03030(uint64_t self) { forwardQueue262(self, kAddr_Game_ForwardQueueTreeOfWord30_C03030); }

// orig zettai 0x001c6528, mugen-1 0x001caba8, mugen-2 0x001c7fc8, eigou-1 0x001d2208, eigou-2 0x001cb740; cluster C03037
void Game_ForwardQueueTreeOfWord30_C03037(uint64_t self) { forwardQueue262(self, kAddr_Game_ForwardQueueTreeOfWord30_C03037); }
GA2_END_DISC_NS

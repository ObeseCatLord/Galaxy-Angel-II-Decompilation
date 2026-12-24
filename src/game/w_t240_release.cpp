// t240: releases of model effect classes: the list entry and object of +0x60, then the clump of +0x64. The listings of all
// these clusters are the same instructions, with the same per-disc numbers.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t234.h"
#include "w_t233_vcall.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kClumps240 = 0x5c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClumps240 = 0x734u;
#else
    constexpr uint32_t kClumps240 = 0x670u;
#endif

    // The word +0x60 leaves the list at +4 of the model system; the object it names, when still set, is deleted through
    // slot +8 of its vtable at +0x1c (a1 = 3, a2 = the object); the clump of +0x64 goes to the game's clump pools.
    // Frame 0x10: s0 +0, ra +8.
    void releaseModel240(uint32_t self)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kRa);
        const uint32_t block = self + 0x60u;
        const uint32_t key = load<uint32_t>(block);
        Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t234) + 4u)), key);
        const uint32_t object = load<uint32_t>(block);
        if (object != 0u)
            t233::destroy3(object, 0x1cu);
        const uint32_t clump = load<uint32_t>(block + 4u);
        Common_ReleaseClumpParts_C00646(gptr<void>(load<uint32_t>(kData_Ptr_Game_t234) + kClumps240), gptr<void>(clump));
    }
}

// orig zettai 0x0019dbf0, mugen-1 0x001ab958, mugen-2 0x0019f690, eigou-1 0x001b0ef8, eigou-2 0x001ac4e0; cluster C02497
void Game_ReleaseModelEffect_C02497(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x0019df68, mugen-1 0x001abcd0, mugen-2 0x0019fa08, eigou-1 0x001b1270, eigou-2 0x001ac858; cluster C02502
void Game_ReleaseModelEffect_C02502(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x0019e3d0, mugen-1 0x001ac138, mugen-2 0x0019fe70, eigou-1 0x001b16d8, eigou-2 0x001accc0; cluster C02508
void Game_ReleaseModelEffect_C02508(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x0019e838, mugen-1 0x001ac5a0, mugen-2 0x001a02d8, eigou-1 0x001b1b40, eigou-2 0x001ad128; cluster C02514
void Game_ReleaseModelEffect_C02514(gptr<void> self) { releaseModel240(self.addr); }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00187e00, mugen-2 0x001898a0; cluster C06936
void Game_ReleaseModelEffect_C06936(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001963c8, mugen-2 0x00197e68; cluster C06969
void Game_ReleaseModelEffect_C06969(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x00196d38, mugen-2 0x001987d8; cluster C06974
void Game_ReleaseModelEffect_C06974(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001998b8, mugen-2 0x0019b358; cluster C06999
void Game_ReleaseModelEffect_C06999(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x00199ff0, mugen-2 0x0019ba90; cluster C07005
void Game_ReleaseModelEffect_C07005(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001ade98, mugen-2 0x001af938; cluster C07038
void Game_ReleaseModelEffect_C07038(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001afea0, mugen-2 0x001b1940; cluster C07050
void Game_ReleaseModelEffect_C07050(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001b35f0, mugen-2 0x001b5090; cluster C07075
void Game_ReleaseModelEffect_C07075(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001b5af8, mugen-2 0x001b7598; cluster C07087
void Game_ReleaseModelEffect_C07087(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001b9100, mugen-2 0x001baba0; cluster C07110
void Game_ReleaseModelEffect_C07110(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001b94d8, mugen-2 0x001baf78; cluster C07116
void Game_ReleaseModelEffect_C07116(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001b98b8, mugen-2 0x001bb358; cluster C07122
void Game_ReleaseModelEffect_C07122(gptr<void> self) { releaseModel240(self.addr); }

// orig zettai 0x001ba9b0, mugen-2 0x001bc450; cluster C07129
void Game_ReleaseModelEffect_C07129(gptr<void> self) { releaseModel240(self.addr); }
#else // the clusters below do not exist on zettai and mugen-2
// orig mugen-1 0x001cd190, eigou-1 0x001d4810, eigou-2 0x001cdd28; cluster C03059
void Game_ReleaseModelEffect_C03059(gptr<void> self) { releaseModel240(self.addr); }

// orig mugen-1 0x001d5a10, eigou-1 0x001dd200, eigou-2 0x001d65a8; cluster C03107
void Game_ReleaseModelEffect_C03107(gptr<void> self) { releaseModel240(self.addr); }

// orig mugen-1 0x001d5d40, eigou-1 0x001dd530, eigou-2 0x001d68d8; cluster C03112
void Game_ReleaseModelEffect_C03112(gptr<void> self) { releaseModel240(self.addr); }

// orig mugen-1 0x001dccf0, eigou-1 0x001e46c8, eigou-2 0x001dd888; cluster C03152
void Game_ReleaseModelEffect_C03152(gptr<void> self) { releaseModel240(self.addr); }

// orig mugen-1 0x001e2010, eigou-1 0x001ebf50, eigou-2 0x001e2bf0; cluster C03204
void Game_ReleaseModelEffect_C03204(gptr<void> self) { releaseModel240(self.addr); }
#endif
GA2_END_DISC_NS

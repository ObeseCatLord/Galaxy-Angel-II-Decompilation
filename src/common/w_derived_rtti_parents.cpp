// RTTI type-info singleton initializers with the shared C05574 constructor shape.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/data_addr_wave_t32.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    struct TypeInfoSingleton
    {
        uint32_t object;
        uint32_t name;
        uint32_t objectLui;
    };

#if GA2_DISC_IS(ZETTAI)
    constexpr TypeInfoSingleton kScene{0x004e6488u, 0x002d7490u, 0x004e0000u};
    constexpr TypeInfoSingleton kTypeInfo{0x004e65f0u, 0x004e5010u, 0x004e0000u};
    constexpr TypeInfoSingleton kException{0x004e65f8u, 0x004e5088u, 0x004e0000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x004e6570u, 0x002dda58u, 0x004e0000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x004e65a8u, 0x002e30f8u, 0x004e0000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x004e6568u, 0x002dd6b8u, 0x004e0000u};
    constexpr TypeInfoSingleton kDrawObj{0x004e64c8u, 0x002d9e70u, 0x004e0000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x004e65c8u, 0x002e4e60u, 0x004e0000u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr TypeInfoSingleton kScene{0x00504008u, 0x002f3ca0u, 0x00500000u};
    constexpr TypeInfoSingleton kTypeInfo{0x00504170u, 0x00502be0u, 0x00500000u};
    constexpr TypeInfoSingleton kException{0x00504178u, 0x00502c58u, 0x00500000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x005040f0u, 0x002fa508u, 0x00500000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x00504130u, 0x00300648u, 0x00500000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x005040e8u, 0x002fa128u, 0x00500000u};
    constexpr TypeInfoSingleton kDrawObj{0x00504048u, 0x002f6680u, 0x00500000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x00504148u, 0x00302530u, 0x00500000u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr TypeInfoSingleton kScene{0x004e8108u, 0x002d9018u, 0x004f0000u};
    constexpr TypeInfoSingleton kTypeInfo{0x004e8270u, 0x004e6cb0u, 0x004f0000u};
    constexpr TypeInfoSingleton kException{0x004e8278u, 0x004e6d28u, 0x004f0000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x004e81f0u, 0x002df608u, 0x004f0000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x004e8228u, 0x002e4d98u, 0x004f0000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x004e81e8u, 0x002df2b8u, 0x004f0000u};
    constexpr TypeInfoSingleton kDrawObj{0x004e8148u, 0x002db9f0u, 0x004f0000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x004e8248u, 0x002e6b00u, 0x004f0000u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr TypeInfoSingleton kScene{0x00512888u, 0x00301f20u, 0x00510000u};
    constexpr TypeInfoSingleton kTypeInfo{0x005129f0u, 0x00511450u, 0x00510000u};
    constexpr TypeInfoSingleton kException{0x005129f8u, 0x005114c8u, 0x00510000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x00512970u, 0x003088b8u, 0x00510000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x005129b0u, 0x0030ebe8u, 0x00510000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x00512968u, 0x00308398u, 0x00510000u};
    constexpr TypeInfoSingleton kDrawObj{0x005128c8u, 0x00304900u, 0x00510000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x005129c8u, 0x00310ca8u, 0x00510000u};
#else
    constexpr TypeInfoSingleton kScene{0x00505488u, 0x002f4da0u, 0x00500000u};
    constexpr TypeInfoSingleton kTypeInfo{0x005055f0u, 0x00504070u, 0x00500000u};
    constexpr TypeInfoSingleton kException{0x005055f8u, 0x005040e8u, 0x00500000u};
    constexpr TypeInfoSingleton kOmakePageBase{0x00505570u, 0x002fb800u, 0x00500000u};
    constexpr TypeInfoSingleton kSlgModeUpdate{0x005055b0u, 0x00301a78u, 0x00500000u};
    constexpr TypeInfoSingleton kConfigWinBase{0x00505568u, 0x002fb458u, 0x00500000u};
    constexpr TypeInfoSingleton kDrawObj{0x005054c8u, 0x002f7780u, 0x00500000u};
    constexpr TypeInfoSingleton kAdvEffectBase{0x005055c8u, 0x00303960u, 0x00500000u};
#endif

#if GA2_DISC_IS(ZETTAI)
    constexpr TypeInfoSingleton kRepeatC06072{0x004e6480u, 0x002d7498u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06088{0x004e6498u, 0x002d8550u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06089{0x004e64a0u, 0x002d8570u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06131{0x004e64c0u, 0x002d9c58u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06181{0x004e64e8u, 0x002d9fd8u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06193{0x004e6510u, 0x002da170u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06203{0x004e6540u, 0x002dbe88u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06221{0x004e6530u, 0x002dc000u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06222{0x004e6548u, 0x002dc018u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06223{0x004e6538u, 0x002dc030u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06224{0x004e6550u, 0x002dc048u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06233{0x004e6558u, 0x002dd228u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06354{0x004e6578u, 0x002e0000u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06542{0x004e65c0u, 0x002e4470u, 0x004e0000u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr TypeInfoSingleton kRepeatC06072{0x00504000u, 0x002f3ca8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06088{0x00504018u, 0x002f4d60u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06089{0x00504020u, 0x002f4d80u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06131{0x00504040u, 0x002f6468u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06181{0x00504068u, 0x002f67e8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06193{0x00504090u, 0x002f6980u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06203{0x005040c0u, 0x002f8698u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06221{0x005040b0u, 0x002f8810u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06222{0x005040c8u, 0x002f8828u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06223{0x005040b8u, 0x002f8840u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06224{0x005040d0u, 0x002f8858u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06233{0x005040d8u, 0x002f9a60u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06354{0x00504100u, 0x002fd268u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06542{0x00504140u, 0x00301b40u, 0x00500000u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr TypeInfoSingleton kRepeatC06072{0x004e8100u, 0x002d9020u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06088{0x004e8118u, 0x002da0d8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06089{0x004e8120u, 0x002da0f8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06131{0x004e8140u, 0x002db7d8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06181{0x004e8168u, 0x002dbb58u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06193{0x004e8190u, 0x002dbcf0u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06203{0x004e81c0u, 0x002dda08u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06221{0x004e81b0u, 0x002ddb80u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06222{0x004e81c8u, 0x002ddb98u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06223{0x004e81b8u, 0x002ddbb0u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06224{0x004e81d0u, 0x002ddbc8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06233{0x004e81d8u, 0x002dedc8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06354{0x004e81f8u, 0x002e1ca0u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06542{0x004e8240u, 0x002e6110u, 0x004f0000u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr TypeInfoSingleton kRepeatC06072{0x00512880u, 0x00301f28u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06088{0x00512898u, 0x00302fe0u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06089{0x005128a0u, 0x00303000u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06131{0x005128c0u, 0x003046e8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06181{0x005128e8u, 0x00304a68u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06193{0x00512910u, 0x00304c00u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06203{0x00512940u, 0x00306918u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06221{0x00512930u, 0x00306a90u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06222{0x00512948u, 0x00306aa8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06223{0x00512938u, 0x00306ac0u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06224{0x00512950u, 0x00306ad8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06233{0x00512958u, 0x00307ce0u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06354{0x00512980u, 0x0030b890u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06542{0x005129c0u, 0x003101b0u, 0x00510000u};
#elif GA2_DISC_IS(EIGOU_2)
    constexpr TypeInfoSingleton kRepeatC06072{0x00505480u, 0x002f4da8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06088{0x00505498u, 0x002f5e60u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06089{0x005054a0u, 0x002f5e80u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06131{0x005054c0u, 0x002f7568u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06181{0x005054e8u, 0x002f78e8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06193{0x00505510u, 0x002f7a80u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06203{0x00505540u, 0x002f9798u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06221{0x00505530u, 0x002f9910u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06222{0x00505548u, 0x002f9928u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06223{0x00505538u, 0x002f9940u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06224{0x00505550u, 0x002f9958u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06233{0x00505558u, 0x002fad90u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06354{0x00505580u, 0x002fe698u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06542{0x005055c0u, 0x00302f70u, 0x00500000u};
#endif

#if GA2_DISC_IS(ZETTAI)
    constexpr TypeInfoSingleton kRepeatC06124{0x004e64a8u, 0x002d9680u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x004e64b0u, 0x002d9c28u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x004e64d8u, 0x002d9f88u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x004e64e0u, 0x002d9fb0u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x004e6500u, 0x002da0f0u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x004e6508u, 0x002da128u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x004e6528u, 0x002dbe68u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x004e6560u, 0x002dd2c0u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x004e6580u, 0x002e0070u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x004e6588u, 0x002e00a0u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x004e6590u, 0x002e0190u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x004e65a0u, 0x002e1e58u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x004e65b8u, 0x002e4488u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x004e65d0u, 0x002e5420u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x004e65d8u, 0x002e5508u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x004e65e0u, 0x002e5e58u, 0x004e0000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x004e65e8u, 0x002e6068u, 0x004e0000u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr TypeInfoSingleton kRepeatC06124{0x00504028u, 0x002f5e90u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x00504030u, 0x002f6438u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x00504058u, 0x002f6798u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x00504060u, 0x002f67c0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x00504080u, 0x002f6900u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x00504088u, 0x002f6938u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x005040a8u, 0x002f8678u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x005040e0u, 0x002f9af8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x00504108u, 0x002fd2d0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x00504110u, 0x002fd300u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x00504118u, 0x002fd480u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x00504128u, 0x002ff488u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x00504138u, 0x00301b58u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x00504150u, 0x00302af8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x00504158u, 0x00302be0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x00504160u, 0x003035e8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x00504168u, 0x003037f8u, 0x00500000u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr TypeInfoSingleton kRepeatC06124{0x004e8128u, 0x002db200u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x004e8130u, 0x002db7a8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x004e8158u, 0x002dbb08u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x004e8160u, 0x002dbb30u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x004e8180u, 0x002dbc70u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x004e8188u, 0x002dbca8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x004e81a8u, 0x002dd9e8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x004e81e0u, 0x002dee60u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x004e8200u, 0x002e1d10u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x004e8208u, 0x002e1d40u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x004e8210u, 0x002e1e30u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x004e8220u, 0x002e3af8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x004e8238u, 0x002e6128u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x004e8250u, 0x002e70c0u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x004e8258u, 0x002e71a8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x004e8260u, 0x002e7af8u, 0x004f0000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x004e8268u, 0x002e7d08u, 0x004f0000u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr TypeInfoSingleton kRepeatC06124{0x005128a8u, 0x00304110u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x005128b0u, 0x003046b8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x005128d8u, 0x00304a18u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x005128e0u, 0x00304a40u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x00512900u, 0x00304b80u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x00512908u, 0x00304bb8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x00512928u, 0x003068f8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x00512960u, 0x00307d78u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x00512988u, 0x0030b900u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x00512990u, 0x0030b930u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x00512998u, 0x0030bab0u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x005129a8u, 0x0030d9d8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x005129b8u, 0x003101c8u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x005129d0u, 0x00311278u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x005129d8u, 0x00311360u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x005129e0u, 0x00311e28u, 0x00510000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x005129e8u, 0x00312038u, 0x00510000u};
#elif GA2_DISC_IS(EIGOU_2)
    constexpr TypeInfoSingleton kRepeatC06124{0x005054a8u, 0x002f6f90u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06129{0x005054b0u, 0x002f7538u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06176{0x005054d8u, 0x002f7898u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06177{0x005054e0u, 0x002f78c0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06190{0x00505500u, 0x002f7a00u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06192{0x00505508u, 0x002f7a38u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06201{0x00505528u, 0x002f9778u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06237{0x00505560u, 0x002fae28u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06378{0x00505588u, 0x002fe700u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06379{0x00505590u, 0x002fe730u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06402{0x00505598u, 0x002fe8b0u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06464{0x005055a8u, 0x003008b8u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06543{0x005055b8u, 0x00302f88u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06587{0x005055d0u, 0x00303f28u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06590{0x005055d8u, 0x00304010u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06609{0x005055e0u, 0x00304a68u, 0x00500000u};
    constexpr TypeInfoSingleton kRepeatC06613{0x005055e8u, 0x00304c78u, 0x00500000u};
#endif

    uint64_t scalar(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint64_t signExtendWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void putScalar(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    uint32_t addiuWord(uint32_t base, int32_t displacement)
    {
        return base + static_cast<uint32_t>(displacement);
    }

    gptr<void> initializeTypeInfo(const TypeInfoSingleton &info, uint32_t entryPc)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t entrySp = static_cast<uint32_t>(scalar(*ctx, 29));
        const uint32_t frameSp = addiuWord(entrySp, -0x10);
        putScalar(*ctx, 29, signExtendWord(frameSp));
        // LUI/ADDIU builds s0, then lw sign-extends the object's guard into v1.
        putScalar(*ctx, 2, signExtendWord(info.objectLui));
        ::ga2::store<uint64_t>(frameSp, scalar(*ctx, 16));
        putScalar(*ctx, 16, signExtendWord(info.object));
        const int32_t guard = ::ga2::field<int32_t>(gptr<void>(info.object), 0);
        putScalar(*ctx, 3, signExtendWord(static_cast<uint32_t>(guard)));
        putScalar(*ctx, 4, signExtendWord(info.object)); // daddu a0,s0,zero
        ::ga2::store<uint64_t>(frameSp + 8u, scalar(*ctx, 31)); // Guard branch delay slot.

        if (guard == 0)
        {
            const uint32_t jalPc = entryPc + 0x24u;
            const uint32_t continuation = jalPc + 8u;
            putScalar(*ctx, 5, signExtendWord(info.name)); // LUI/ADDIU delay slot is complete at dispatch.
            putScalar(*ctx, 31, signExtendWord(continuation));
            ctx->branch_pc = jalPc;
            ctx->pc = kAddr___user_type_info___user_type_info;
            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            const uint64_t epoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
            __user_type_info___user_type_info(info.object, info.name);
            // Stock C05574 returns with its vtable pointer in v0.
            putScalar(*ctx, 2, signExtendWord(::ga2::field<uint32_t>(gptr<void>(info.object), 4)));
            ctx->branch_pc = kAddr___user_type_info___user_type_info;
            ctx->pc = continuation;
            // Stock re-enters this initializer through a separate dispatcher pass after the JAL parks.
            if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            ctx = ::ga2::g_env.ctx;
        }

        // The caller's epilogue overwrites v0 with s0, restores s0/ra, and returns with sp restored.
        putScalar(*ctx, 2, signExtendWord(info.object));
        putScalar(*ctx, 16, ::ga2::load<uint64_t>(frameSp));
        putScalar(*ctx, 31, ::ga2::load<uint64_t>(frameSp + 8u));
        putScalar(*ctx, 29, signExtendWord(entrySp));
        ctx->branch_pc = entryPc + 0x38u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(scalar(*ctx, 31));
        return gptr<void>(info.object);
    }
}
// orig zettai 0x0027d9a8, mugen-1 0x00299508, mugen-2 0x0027f468, eigou-1 0x002a6288, eigou-2 0x0029a588; cluster C06065
// Initializes __tf6CScene; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_CSceneTypeInfo()
{
    return initializeTypeInfo(kScene, kAddr_Common_CSceneTypeInfo);
}

// orig zettai 0x00298360, mugen-1 0x002b4818, mugen-2 0x00299e70, eigou-1 0x002c2888, eigou-2 0x002b5898; cluster C06654
// Initializes __tf9type_info; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_TypeInfoTypeInfo()
{
    return initializeTypeInfo(kTypeInfo, kAddr_Common_TypeInfoTypeInfo);
}

// orig zettai 0x00286300, mugen-1 0x002a2160, mugen-2 0x00287dc0, eigou-1 0x002af0b0, eigou-2 0x002a31e0; cluster C06269
// Initializes __tf14COmakePageBase; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_OmakePageBaseTypeInfo()
{
    return initializeTypeInfo(kOmakePageBase, kAddr_Common_OmakePageBaseTypeInfo);
}

// orig zettai 0x002900f0, mugen-1 0x002ac628, mugen-2 0x00291c00, eigou-1 0x002ba670, eigou-2 0x002ad6a8; cluster C06492
// Initializes __tfQ211CSLGManager11IModeUpdate; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_SlgModeUpdateTypeInfo()
{
    return initializeTypeInfo(kSlgModeUpdate, kAddr_Common_SlgModeUpdateTypeInfo);
}

// orig zettai 0x00285d00, mugen-1 0x002a1b60, mugen-2 0x002877c0, eigou-1 0x002ae8e0, eigou-2 0x002a2be0; cluster C06247
// Initializes __tf14CConfigWinBase; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_ConfigWinBaseTypeInfo()
{
    return initializeTypeInfo(kConfigWinBase, kAddr_Common_ConfigWinBaseTypeInfo);
}

// orig zettai 0x00281040, mugen-1 0x0029cba0, mugen-2 0x00282b00, eigou-1 0x002a9920, eigou-2 0x0029dc20; cluster C06139
// Initializes __tf8CDrawObj; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_DrawObjTypeInfo()
{
    return initializeTypeInfo(kDrawObj, kAddr_Common_DrawObjTypeInfo);
}

// orig zettai 0x002941f8, mugen-1 0x002b06a8, mugen-2 0x00295d08, eigou-1 0x002be6f0, eigou-2 0x002b1728; cluster C06572
// Initializes __tfQ27AdvMode14CAdvEffectBase; RTTI name follows the recovered symbol in the executable.
gptr<void> Common_AdvEffectBaseTypeInfo()
{
    return initializeTypeInfo(kAdvEffectBase, kAddr_Common_AdvEffectBaseTypeInfo);
}

// orig zettai 0x002804c0, mugen-1 0x0029c020, mugen-2 0x00281f80, eigou-1 0x002a8da0, eigou-2 0x0029d0a0; cluster C06124
// Initializes __tf8CIdxRead from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06124()
{
    return initializeTypeInfo(kRepeatC06124, kAddr_Common_TypeInfo_C06124);
}

// orig zettai 0x002805e0, mugen-1 0x0029c140, mugen-2 0x002820a0, eigou-1 0x002a8ec0, eigou-2 0x0029d1c0; cluster C06129
// Initializes __tft10CSingleton1Z10CFramework from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06129()
{
    return initializeTypeInfo(kRepeatC06129, kAddr_Common_TypeInfo_C06129);
}

// orig zettai 0x00283918, mugen-1 0x0029f478, mugen-2 0x002853d8, eigou-1 0x002ac1f8, eigou-2 0x002a04f8; cluster C06176
// Initializes __tft10CSingleton1Zt13CReferManager1Z4CAxo from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06176()
{
    return initializeTypeInfo(kRepeatC06176, kAddr_Common_TypeInfo_C06176);
}

// orig zettai 0x00283958, mugen-1 0x0029f4b8, mugen-2 0x00285418, eigou-1 0x002ac238, eigou-2 0x002a0538; cluster C06177
// Initializes __tft10CSingleton1Zt13CReferManager1Z4CAmt from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06177()
{
    return initializeTypeInfo(kRepeatC06177, kAddr_Common_TypeInfo_C06177);
}

// orig zettai 0x00283c08, mugen-1 0x0029f9a0, mugen-2 0x002856c8, eigou-1 0x002ac720, eigou-2 0x002a0a20; cluster C06190
// Initializes __tft10CSingleton1Z13CMovieManager from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06190()
{
    return initializeTypeInfo(kRepeatC06190, kAddr_Common_TypeInfo_C06190);
}

// orig zettai 0x00283c98, mugen-1 0x0029fa30, mugen-2 0x00285758, eigou-1 0x002ac7b0, eigou-2 0x002a0ab0; cluster C06192
// Initializes __tft10CSingleton1Z18CPadVibrateManager from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06192()
{
    return initializeTypeInfo(kRepeatC06192, kAddr_Common_TypeInfo_C06192);
}

// orig zettai 0x002846d0, mugen-1 0x002a0468, mugen-2 0x00286190, eigou-1 0x002ad1e8, eigou-2 0x002a14e8; cluster C06201
// Initializes __tf22CScreamSoundServiceMng from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06201()
{
    return initializeTypeInfo(kRepeatC06201, kAddr_Common_TypeInfo_C06201);
}

// orig zettai 0x002859f0, mugen-1 0x002a1800, mugen-2 0x002874b0, eigou-1 0x002ae580, eigou-2 0x002a2880; cluster C06237
// Initializes __tf13CSceneFactory from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06237()
{
    return initializeTypeInfo(kRepeatC06237, kAddr_Common_TypeInfo_C06237);
}

// orig zettai 0x0028b208, mugen-1 0x002a7498, mugen-2 0x0028cd18, eigou-1 0x002b5348, eigou-2 0x002a8518; cluster C06378
// Initializes __tft10CSingleton1Zt13CReferManager1Z11CIdxReadObj from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06378()
{
    return initializeTypeInfo(kRepeatC06378, kAddr_Common_TypeInfo_C06378);
}

// orig zettai 0x0028b248, mugen-1 0x002a74d8, mugen-2 0x0028cd58, eigou-1 0x002b5388, eigou-2 0x002a8558; cluster C06379
// Initializes __tft10CSingleton1Zt13CReferManager1ZQ218CSLGModelCollision16CSLGModelColData from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06379()
{
    return initializeTypeInfo(kRepeatC06379, kAddr_Common_TypeInfo_C06379);
}

// orig zettai 0x0028b5c8, mugen-1 0x002a7858, mugen-2 0x0028d0d8, eigou-1 0x002b5708, eigou-2 0x002a88d8; cluster C06402
// Initializes __tf9ISLGModel from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06402()
{
    return initializeTypeInfo(kRepeatC06402, kAddr_Common_TypeInfo_C06402);
}

// orig zettai 0x0028f3c8, mugen-1 0x002ab928, mugen-2 0x00290ed8, eigou-1 0x002b9970, eigou-2 0x002ac9a8; cluster C06464
// Initializes __tft10CSingleton1Z9CUnitData from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06464()
{
    return initializeTypeInfo(kRepeatC06464, kAddr_Common_TypeInfo_C06464);
}

// orig zettai 0x00291ef0, mugen-1 0x002ae3a0, mugen-2 0x00293a00, eigou-1 0x002bc3e8, eigou-2 0x002af420; cluster C06543
// Initializes __tft10CSingleton1ZQ27AdvMode11CResourceDB from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06543()
{
    return initializeTypeInfo(kRepeatC06543, kAddr_Common_TypeInfo_C06543);
}

// orig zettai 0x00294718, mugen-1 0x002b0bc8, mugen-2 0x00296228, eigou-1 0x002bec10, eigou-2 0x002b1c48; cluster C06587
// Initializes __tft10CSingleton1ZQ27AdvMode12CIntefaceMgr from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06587()
{
    return initializeTypeInfo(kRepeatC06587, kAddr_Common_TypeInfo_C06587);
}

// orig zettai 0x00294800, mugen-1 0x002b0cb0, mugen-2 0x00296310, eigou-1 0x002becf8, eigou-2 0x002b1d30; cluster C06590
// Initializes __tft10CSingleton1ZQ27AdvMode10CEventMode from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06590()
{
    return initializeTypeInfo(kRepeatC06590, kAddr_Common_TypeInfo_C06590);
}

// orig zettai 0x00295800, mugen-1 0x002b1cb8, mugen-2 0x00297310, eigou-1 0x002bfd00, eigou-2 0x002b2d38; cluster C06609
// Initializes __tft10CSingleton1ZQ27AdvMode13CRamblingMode from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06609()
{
    return initializeTypeInfo(kRepeatC06609, kAddr_Common_TypeInfo_C06609);
}

// orig zettai 0x00295958, mugen-1 0x002b1e10, mugen-2 0x00297468, eigou-1 0x002bfe58, eigou-2 0x002b2e90; cluster C06613
// Initializes __tft10CSingleton1ZQ27AdvMode14CAdvHistoryMgr from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06613()
{
    return initializeTypeInfo(kRepeatC06613, kAddr_Common_TypeInfo_C06613);
}

// orig zettai 0x00298840, mugen-1 0x002b4cf8, mugen-2 0x0029a350, eigou-1 0x002c2d68, eigou-2 0x002b5d78; cluster C06669
// Guarded RTTI initializer for the recovered __tf9exception symbol.
gptr<void> Common_ExceptionTypeInfo()
{
    return initializeTypeInfo(kException, kAddr_Common_ExceptionTypeInfo);
}



// orig zettai 0x0027da58, mugen-1 0x002995b8, mugen-2 0x0027f518, eigou-1 0x002a6338, eigou-2 0x0029a638; cluster C06072
// Initializes __tf13CSceneControl from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06072()
{
    return initializeTypeInfo(kRepeatC06072, kAddr_Common_TypeInfo_C06072);
}

// orig zettai 0x0027e290, mugen-1 0x00299df0, mugen-2 0x0027fd50, eigou-1 0x002a6b70, eigou-2 0x0029ae70; cluster C06088
// Initializes __tft13CListItemBase1Z11tagPRI_EXEC from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06088()
{
    return initializeTypeInfo(kRepeatC06088, kAddr_Common_TypeInfo_C06088);
}

// orig zettai 0x0027e2d0, mugen-1 0x00299e30, mugen-2 0x0027fd90, eigou-1 0x002a6bb0, eigou-2 0x0029aeb0; cluster C06089
// Initializes __tft14CSListItemBase1Z12tagDELAYTASK from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06089()
{
    return initializeTypeInfo(kRepeatC06089, kAddr_Common_TypeInfo_C06089);
}

// orig zettai 0x002806e8, mugen-1 0x0029c248, mugen-2 0x002821a8, eigou-1 0x002a8fc8, eigou-2 0x0029d2c8; cluster C06131
// Initializes __tf11CController from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06131()
{
    return initializeTypeInfo(kRepeatC06131, kAddr_Common_TypeInfo_C06131);
}

// orig zettai 0x00283a38, mugen-1 0x0029f598, mugen-2 0x002854f8, eigou-1 0x002ac318, eigou-2 0x002a0618; cluster C06181
// Initializes __tft10CFixString2ZScSc_64_ from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06181()
{
    return initializeTypeInfo(kRepeatC06181, kAddr_Common_TypeInfo_C06181);
}

// orig zettai 0x00283cd8, mugen-1 0x0029fa70, mugen-2 0x00285798, eigou-1 0x002ac7f0, eigou-2 0x002a0af0; cluster C06193
// Initializes __tf14CAsmSeqManager from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06193()
{
    return initializeTypeInfo(kRepeatC06193, kAddr_Common_TypeInfo_C06193);
}

// orig zettai 0x00284748, mugen-1 0x002a04e0, mugen-2 0x00286208, eigou-1 0x002ad260, eigou-2 0x002a1560; cluster C06203
// Initializes __tf24CSpaceSoundSourceControl from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06203()
{
    return initializeTypeInfo(kRepeatC06203, kAddr_Common_TypeInfo_C06203);
}

// orig zettai 0x00285068, mugen-1 0x002a0e00, mugen-2 0x00286b28, eigou-1 0x002adb80, eigou-2 0x002a1e80; cluster C06221
// Initializes __tf18CSpaceSoundSource2 from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06221()
{
    return initializeTypeInfo(kRepeatC06221, kAddr_Common_TypeInfo_C06221);
}

// orig zettai 0x002850a8, mugen-1 0x002a0e40, mugen-2 0x00286b68, eigou-1 0x002adbc0, eigou-2 0x002a1ec0; cluster C06222
// Initializes __tf19CScreamSoundService from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06222()
{
    return initializeTypeInfo(kRepeatC06222, kAddr_Common_TypeInfo_C06222);
}

// orig zettai 0x002850e8, mugen-1 0x002a0e80, mugen-2 0x00286ba8, eigou-1 0x002adc00, eigou-2 0x002a1f00; cluster C06223
// Initializes __tf20CScreamSoundService2 from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06223()
{
    return initializeTypeInfo(kRepeatC06223, kAddr_Common_TypeInfo_C06223);
}

// orig zettai 0x00285128, mugen-1 0x002a0ec0, mugen-2 0x00286be8, eigou-1 0x002adc40, eigou-2 0x002a1f40; cluster C06224
// Initializes __tf26CSpaceSoundSourceParamater from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06224()
{
    return initializeTypeInfo(kRepeatC06224, kAddr_Common_TypeInfo_C06224);
}

// orig zettai 0x002858a8, mugen-1 0x002a16b8, mugen-2 0x00287368, eigou-1 0x002ae438, eigou-2 0x002a2738; cluster C06233
// Initializes __tft10CSingleton1Z13CGalaxyAngel2 from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06233()
{
    return initializeTypeInfo(kRepeatC06233, kAddr_Common_TypeInfo_C06233);
}

// orig zettai 0x00289f68, mugen-1 0x002a6210, mugen-2 0x0028ba78, eigou-1 0x002b3fb0, eigou-2 0x002a7290; cluster C06354
// Initializes __tf15CSlgParticleObj from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06354()
{
    return initializeTypeInfo(kRepeatC06354, kAddr_Common_TypeInfo_C06354);
}

// orig zettai 0x00291eb0, mugen-1 0x002ae360, mugen-2 0x002939c0, eigou-1 0x002bc3a8, eigou-2 0x002af3e0; cluster C06542
// Initializes __tft10CFixString2ZUsUs_30_ from the executable RTTI symbol.
gptr<void> Common_TypeInfo_C06542()
{
    return initializeTypeInfo(kRepeatC06542, kAddr_Common_TypeInfo_C06542);
}

namespace
{
    using ::ga2::field;
    struct RttiInitAddresses
    {
        uint32_t gpHigh;
        int32_t derivedDisp;
        uint32_t parentHigh;
        int32_t parentDisp;
        uint32_t parentName;
        uint32_t derivedName;
    };

#if GA2_DISC_IS(ZETTAI)
    constexpr RttiInitAddresses kDeviceController{0x00830000u, 0x79a0, 0x004e0000u, 0x64c0, 0x002d9c58u, 0x002d9c68u};
    constexpr RttiInitAddresses kSoundControl{0x00840000u, -0x7570, 0x004e0000u, 0x6540, 0x002dbe88u, 0x002dbea8u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr RttiInitAddresses kDeviceController{0x00550000u, 0x54e0, 0x00500000u, 0x4040, 0x002f6468u, 0x002f6478u};
    constexpr RttiInitAddresses kSoundControl{0x00550000u, 0x65d0, 0x00500000u, 0x40c0, 0x002f8698u, 0x002f86b8u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr RttiInitAddresses kDeviceController{0x00840000u, -0x69e0, 0x004f0000u, -0x7ec0, 0x002db7d8u, 0x002db7e8u};
    constexpr RttiInitAddresses kSoundControl{0x00840000u, -0x58f0, 0x004f0000u, -0x7e40, 0x002dda08u, 0x002dda28u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr RttiInitAddresses kDeviceController{0x00560000u, 0x3d60, 0x00510000u, 0x28c0, 0x003046e8u, 0x003046f8u};
    constexpr RttiInitAddresses kSoundControl{0x00560000u, 0x4e50, 0x00510000u, 0x2940, 0x00306918u, 0x00306938u};
#else
    constexpr RttiInitAddresses kDeviceController{0x00550000u, 0x6960, 0x00500000u, 0x54c0, 0x002f7568u, 0x002f7578u};
    constexpr RttiInitAddresses kSoundControl{0x00550000u, 0x7a50, 0x00500000u, 0x5540, 0x002f9798u, 0x002f97b8u};
#endif

    uint64_t guardedRttiScalar(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint64_t guardedRttiSignExtendWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void guardedRttiPutScalar(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    uint32_t guardedRttiAddiuWord(uint32_t base, int32_t displacement)
    {
        return base + static_cast<uint32_t>(displacement);
    }

    void saveRttiCallerFrame(R5900Context &ctx, uint32_t stack)
    {
        ::ga2::store<uint64_t>(stack + 0x10u, guardedRttiScalar(ctx, 18));
        ::ga2::store<uint64_t>(stack + 8u, guardedRttiScalar(ctx, 17));
        ::ga2::store<uint64_t>(stack, guardedRttiScalar(ctx, 16));
        // The stock branch delay slot at the first bnez stores ra.
        ::ga2::store<uint64_t>(stack + 0x18u, guardedRttiScalar(ctx, 31));
    }

    void restoreRttiCallerFrame(R5900Context &ctx, uint32_t stack, uint32_t entryStack)
    {
        guardedRttiPutScalar(ctx, 16, ::ga2::load<uint64_t>(stack));
        guardedRttiPutScalar(ctx, 17, ::ga2::load<uint64_t>(stack + 8u));
        guardedRttiPutScalar(ctx, 18, ::ga2::load<uint64_t>(stack + 0x10u));
        guardedRttiPutScalar(ctx, 31, ::ga2::load<uint64_t>(stack + 0x18u));
        guardedRttiPutScalar(ctx, 29, guardedRttiSignExtendWord(entryStack)); // JR delay slot restores sp.
    }

    // The native C05574 is void, but stock C05574 leaves the vtable address in v0. Set up the full guest call state
    // before spin(8): its scheduler checkpoint is the stock JAL dispatch point with the delay slot already executed.
    void callUserTypeInfo(uint32_t parent, uint32_t parentName, uint32_t targetPc, uint32_t returnPc)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        guardedRttiPutScalar(*ctx, 4, guardedRttiSignExtendWord(parent));
        guardedRttiPutScalar(*ctx, 5, guardedRttiSignExtendWord(parentName));
        guardedRttiPutScalar(*ctx, 31, guardedRttiSignExtendWord(returnPc));
        ctx->branch_pc = returnPc - 8u;
        ctx->pc = targetPc;
        PS2Runtime *const runtime = ::ga2::g_env.runtime;
        EeScheduler *const scheduler = runtime ? &runtime->eeScheduler() : nullptr;
        const uint64_t epoch = scheduler ? scheduler->fiberEpoch() : 0u;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx; // A served checkpoint may restore the live thread context.
        __user_type_info___user_type_info(parent, parentName);
        guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(field<uint32_t>(gptr<void>(parent), 4)));
        ctx->pc = returnPc;
        // Stock resumes this caller through another charged dispatcher pass after a parked JAL.
        if (scheduler && scheduler->fiberEpoch() != epoch && !scheduler->fiberVirtualPass(ctx))
        {
            scheduler->fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
    }

    // C05573 is value-returning and its i32 result is exactly the stock v0 after its JR delay slot.
    void callSiTypeInfo(uint32_t derived, uint32_t derivedName, uint32_t parent, uint32_t targetPc, uint32_t returnPc, uint64_t callerEpoch)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        guardedRttiPutScalar(*ctx, 4, guardedRttiSignExtendWord(derived));
        guardedRttiPutScalar(*ctx, 5, guardedRttiSignExtendWord(derivedName));
        guardedRttiPutScalar(*ctx, 6, guardedRttiSignExtendWord(parent));
        guardedRttiPutScalar(*ctx, 31, guardedRttiSignExtendWord(returnPc));
        ctx->branch_pc = returnPc - 8u;
        ctx->pc = targetPc;
        PS2Runtime *const runtime = ::ga2::g_env.runtime;
        EeScheduler *const scheduler = runtime ? &runtime->eeScheduler() : nullptr;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx; // A served checkpoint may restore the live thread context.
        const int32_t result = Abi_SiTypeInfoInitialize(derived, derivedName, parent);
        guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(static_cast<uint32_t>(result)));
        ctx->pc = returnPc;
        // If the first JAL parked, its continuation ends immediately after this
        // second JAL. The epilogue then needs its own dispatcher pass even
        // when the constructor itself returned without interruption.
        if (scheduler && scheduler->fiberEpoch() != callerEpoch && !scheduler->fiberVirtualPass(ctx))
        {
            scheduler->fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
    }

    gptr<void> initializeOneDerivedType(const RttiInitAddresses &addresses, uint32_t entryPc)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t entryStack = static_cast<uint32_t>(guardedRttiScalar(*ctx, 29));
        const uint32_t stack = guardedRttiAddiuWord(entryStack, -0x20);
        guardedRttiPutScalar(*ctx, 29, guardedRttiSignExtendWord(stack));
        saveRttiCallerFrame(*ctx, stack);

        // The caller's LUI/ADDIU pair builds s2/s1; lw is signed and the branch tests the full sign-extended word.
        guardedRttiPutScalar(*ctx, 18, guardedRttiSignExtendWord(addresses.gpHigh));
        const uint32_t derived = guardedRttiAddiuWord(addresses.gpHigh, addresses.derivedDisp);
        guardedRttiPutScalar(*ctx, 17, guardedRttiSignExtendWord(derived));
        const int32_t derivedGuard = field<int32_t>(gptr<void>(derived), 0);
        guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(static_cast<uint32_t>(derivedGuard)));

        if (derivedGuard == 0)
        {
            const uint32_t parent = guardedRttiAddiuWord(addresses.parentHigh, addresses.parentDisp);
            guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(addresses.parentHigh));
            guardedRttiPutScalar(*ctx, 16, guardedRttiSignExtendWord(parent));
            const int32_t parentGuard = field<int32_t>(gptr<void>(parent), 0);
            guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(static_cast<uint32_t>(parentGuard)));
            // bnez's delay slot moves s0 to a0 on both paths.
            guardedRttiPutScalar(*ctx, 4, guardedRttiSignExtendWord(parent));
            auto *runtime = ::ga2::g_env.runtime;
            const uint64_t callerEpoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
            if (parentGuard == 0)
            {
                const uint32_t firstJal = entryPc + 0x3cu;
                callUserTypeInfo(parent, addresses.parentName,
                                 kAddr___user_type_info___user_type_info, firstJal + 8u);
            }
            // The stock caller prepares a0/a1/a2 and executes the JAL delay-slot ADDIU before dispatch.
            const uint32_t secondJal = entryPc + 0x50u;
            callSiTypeInfo(derived, addresses.derivedName, parent,
                           kAddr_Abi_SiTypeInfoInitialize, secondJal + 8u, callerEpoch);
        }

        // Both the initialized and constructed paths return the address assembled in v0 by addiu s2, displacement.
        ctx = ::ga2::g_env.ctx;
        guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(derived));
        restoreRttiCallerFrame(*ctx, stack, entryStack);
        ctx->pc = static_cast<uint32_t>(guardedRttiScalar(*ctx, 31));
        ctx->branch_pc = entryPc + 0x6cu; // JR ra instruction in the 0x74-byte stock body.
        ctx->in_delay_slot = false;
        return gptr<void>(derived);
    }
}

// orig zettai 0x00280728, mugen-1 0x0029c288, mugen-2 0x002821e8, eigou-1 0x002a9008, eigou-2 0x0029d308; cluster C06132
// Initializes __tf17CDeviceController; RTTI class names come from the recovered __tf symbol.
gptr<void> Common_DeviceControllerTypeInfo()
{
    return initializeOneDerivedType(kDeviceController, kAddr_Common_DeviceControllerTypeInfo);
}

// orig zettai 0x00284788, mugen-1 0x002a0520, mugen-2 0x00286248, eigou-1 0x002ad2a0, eigou-2 0x002a15a0; cluster C06204
// Initializes __tf27CSpaceSoundSourceControlImp; RTTI class names come from the recovered __tf symbol.
gptr<void> Common_SpaceSoundSourceControlImpTypeInfo()
{
    return initializeOneDerivedType(kSoundControl, kAddr_Common_SpaceSoundSourceControlImpTypeInfo);
}

static gptr<void> Common_HierarchyListGuestEntry()
{
    constexpr TypeInfoSingleton list[]{
        {0x004e6490u, 0x002d85c0u, 0x004e0000u},
        {0x00504010u, 0x002f4dd0u, 0x00500000u},
        {0x004e8110u, 0x002da148u, 0x004f0000u},
        {0x00512890u, 0x00303050u, 0x00510000u},
        {0x00505490u, 0x002f5ed0u, 0x00500000u},
    };
    return initializeTypeInfo(list[GA2_DISC], kAddr___tft13CListItemBase1Z12tagHIERARCHY_C06104);
}

// orig zettai 0x00280620, mugen-1 0x0029c180, mugen-2 0x002820e0, eigou-1 0x002a8f00, eigou-2 0x0029d200; cluster C06130
// __tf10CGameFrame type information.
gptr<void> Common_GameFrameTypeInfo_C06130()
{
    constexpr TypeInfoSingleton gameFrame[]{
        {0x004e64b8u, 0x002d9c48u, 0x004e0000u},
        {0x00504038u, 0x002f6458u, 0x00500000u},
        {0x004e8138u, 0x002db7c8u, 0x004f0000u},
        {0x005128b8u, 0x003046d8u, 0x00510000u},
        {0x005054b8u, 0x002f7558u, 0x00500000u},
    };
    return initializeTypeInfo(gameFrame[GA2_DISC], kAddr_Common_GameFrameTypeInfo_C06130);
}
// orig zettai 0x0027e828, mugen-1 0x0029a388, mugen-2 0x002802e8, eigou-1 0x002a7108, eigou-2 0x0029b408; cluster C06104
// RTTI name hint: __tft13CListItemBase1Z12tagHIERARCHY. The one-time guard and user_type_info constructor follow the
// recorded static typeinfo initialization sequence.
gptr<void> __tft13CListItemBase1Z12tagHIERARCHY_C06104()
{
    if (auto *ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr___tft13CListItemBase1Z12tagHIERARCHY_C06104 &&
        ::ga2::g_env.runtime)
        return Common_HierarchyListGuestEntry();
    const gptr<void> object(kData_TypeInfo_C06104);
    if (field<uint32_t>(object, 0) == 0u)
        __user_type_info___user_type_info(object.addr, kData_Name_C06104);
    return object;
}

GA2_END_DISC_NS

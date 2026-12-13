#include "ga2gen.h"

#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kEntrySp = 0x00180000u;
        constexpr uint32_t kReturnPc = 0x00123450u;
        constexpr uint64_t kUpper = 0x76543210fedcba98ull;

        struct Addresses
        {
            uint32_t object;
            uint32_t name;
            uint32_t objectLui;
            uint32_t vtable;
            uint32_t entry;
        };

#if GA2_DISC_IS(ZETTAI)
        constexpr Addresses kScene{0x004e6488u, 0x002d7490u, 0x004e0000u, 0x002d66e0u, 0x0027d9a8u};
        constexpr Addresses kTypeInfo{0x004e65f0u, 0x004e5010u, 0x004e0000u, 0x002d66e0u, 0x00298360u};
        constexpr Addresses kOmakePageBase{0x004e6570u, 0x002dda58u, 0x004e0000u, 0x002d66e0u, 0x00286300u};
        constexpr Addresses kSlgModeUpdate{0x004e65a8u, 0x002e30f8u, 0x004e0000u, 0x002d66e0u, 0x002900f0u};
        constexpr Addresses kConfigWinBase{0x004e6568u, 0x002dd6b8u, 0x004e0000u, 0x002d66e0u, 0x00285d00u};
        constexpr Addresses kDrawObj{0x004e64c8u, 0x002d9e70u, 0x004e0000u, 0x002d66e0u, 0x00281040u};
        constexpr Addresses kAdvEffectBase{0x004e65c8u, 0x002e4e60u, 0x004e0000u, 0x002d66e0u, 0x002941f8u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr Addresses kScene{0x00504008u, 0x002f3ca0u, 0x00500000u, 0x002f2ef8u, 0x00299508u};
        constexpr Addresses kTypeInfo{0x00504170u, 0x00502be0u, 0x00500000u, 0x002f2ef8u, 0x002b4818u};
        constexpr Addresses kOmakePageBase{0x005040f0u, 0x002fa508u, 0x00500000u, 0x002f2ef8u, 0x002a2160u};
        constexpr Addresses kSlgModeUpdate{0x00504130u, 0x00300648u, 0x00500000u, 0x002f2ef8u, 0x002ac628u};
        constexpr Addresses kConfigWinBase{0x005040e8u, 0x002fa128u, 0x00500000u, 0x002f2ef8u, 0x002a1b60u};
        constexpr Addresses kDrawObj{0x00504048u, 0x002f6680u, 0x00500000u, 0x002f2ef8u, 0x0029cba0u};
        constexpr Addresses kAdvEffectBase{0x00504148u, 0x00302530u, 0x00500000u, 0x002f2ef8u, 0x002b06a8u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr Addresses kScene{0x004e8108u, 0x002d9018u, 0x004f0000u, 0x002d8228u, 0x0027f468u};
        constexpr Addresses kTypeInfo{0x004e8270u, 0x004e6cb0u, 0x004f0000u, 0x002d8228u, 0x00299e70u};
        constexpr Addresses kOmakePageBase{0x004e81f0u, 0x002df608u, 0x004f0000u, 0x002d8228u, 0x00287dc0u};
        constexpr Addresses kSlgModeUpdate{0x004e8228u, 0x002e4d98u, 0x004f0000u, 0x002d8228u, 0x00291c00u};
        constexpr Addresses kConfigWinBase{0x004e81e8u, 0x002df2b8u, 0x004f0000u, 0x002d8228u, 0x002877c0u};
        constexpr Addresses kDrawObj{0x004e8148u, 0x002db9f0u, 0x004f0000u, 0x002d8228u, 0x00282b00u};
        constexpr Addresses kAdvEffectBase{0x004e8248u, 0x002e6b00u, 0x004f0000u, 0x002d8228u, 0x00295d08u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr Addresses kScene{0x00512888u, 0x00301f20u, 0x00510000u, 0x00301138u, 0x002a6288u};
        constexpr Addresses kTypeInfo{0x005129f0u, 0x00511450u, 0x00510000u, 0x00301138u, 0x002c2888u};
        constexpr Addresses kOmakePageBase{0x00512970u, 0x003088b8u, 0x00510000u, 0x00301138u, 0x002af0b0u};
        constexpr Addresses kSlgModeUpdate{0x005129b0u, 0x0030ebe8u, 0x00510000u, 0x00301138u, 0x002ba670u};
        constexpr Addresses kConfigWinBase{0x00512968u, 0x00308398u, 0x00510000u, 0x00301138u, 0x002ae8e0u};
        constexpr Addresses kDrawObj{0x005128c8u, 0x00304900u, 0x00510000u, 0x00301138u, 0x002a9920u};
        constexpr Addresses kAdvEffectBase{0x005129c8u, 0x00310ca8u, 0x00510000u, 0x00301138u, 0x002be6f0u};
#else
        constexpr Addresses kScene{0x00505488u, 0x002f4da0u, 0x00500000u, 0x002f3fb8u, 0x0029a588u};
        constexpr Addresses kTypeInfo{0x005055f0u, 0x00504070u, 0x00500000u, 0x002f3fb8u, 0x002b5898u};
        constexpr Addresses kOmakePageBase{0x00505570u, 0x002fb800u, 0x00500000u, 0x002f3fb8u, 0x002a31e0u};
        constexpr Addresses kSlgModeUpdate{0x005055b0u, 0x00301a78u, 0x00500000u, 0x002f3fb8u, 0x002ad6a8u};
        constexpr Addresses kConfigWinBase{0x00505568u, 0x002fb458u, 0x00500000u, 0x002f3fb8u, 0x002a2be0u};
        constexpr Addresses kDrawObj{0x005054c8u, 0x002f7780u, 0x00500000u, 0x002f3fb8u, 0x0029dc20u};
        constexpr Addresses kAdvEffectBase{0x005055c8u, 0x00303960u, 0x00500000u, 0x002f3fb8u, 0x002b1728u};
#endif

#if GA2_DISC_IS(ZETTAI)
        constexpr Addresses kRepeatC06072{0x004e6480u, 0x002d7498u, 0x004e0000u, kScene.vtable, 0x0027da58u};
        constexpr Addresses kRepeatC06088{0x004e6498u, 0x002d8550u, 0x004e0000u, kScene.vtable, 0x0027e290u};
        constexpr Addresses kRepeatC06089{0x004e64a0u, 0x002d8570u, 0x004e0000u, kScene.vtable, 0x0027e2d0u};
        constexpr Addresses kRepeatC06124{0x004e64a8u, 0x002d9680u, 0x004e0000u, kScene.vtable, 0x002804c0u};
        constexpr Addresses kRepeatC06129{0x004e64b0u, 0x002d9c28u, 0x004e0000u, kScene.vtable, 0x002805e0u};
        constexpr Addresses kRepeatC06131{0x004e64c0u, 0x002d9c58u, 0x004e0000u, kScene.vtable, 0x002806e8u};
        constexpr Addresses kRepeatC06176{0x004e64d8u, 0x002d9f88u, 0x004e0000u, kScene.vtable, 0x00283918u};
        constexpr Addresses kRepeatC06177{0x004e64e0u, 0x002d9fb0u, 0x004e0000u, kScene.vtable, 0x00283958u};
        constexpr Addresses kRepeatC06181{0x004e64e8u, 0x002d9fd8u, 0x004e0000u, kScene.vtable, 0x00283a38u};
        constexpr Addresses kRepeatC06190{0x004e6500u, 0x002da0f0u, 0x004e0000u, kScene.vtable, 0x00283c08u};
        constexpr Addresses kRepeatC06192{0x004e6508u, 0x002da128u, 0x004e0000u, kScene.vtable, 0x00283c98u};
        constexpr Addresses kRepeatC06193{0x004e6510u, 0x002da170u, 0x004e0000u, kScene.vtable, 0x00283cd8u};
        constexpr Addresses kRepeatC06201{0x004e6528u, 0x002dbe68u, 0x004e0000u, kScene.vtable, 0x002846d0u};
        constexpr Addresses kRepeatC06203{0x004e6540u, 0x002dbe88u, 0x004e0000u, kScene.vtable, 0x00284748u};
        constexpr Addresses kRepeatC06221{0x004e6530u, 0x002dc000u, 0x004e0000u, kScene.vtable, 0x00285068u};
        constexpr Addresses kRepeatC06222{0x004e6548u, 0x002dc018u, 0x004e0000u, kScene.vtable, 0x002850a8u};
        constexpr Addresses kRepeatC06223{0x004e6538u, 0x002dc030u, 0x004e0000u, kScene.vtable, 0x002850e8u};
        constexpr Addresses kRepeatC06224{0x004e6550u, 0x002dc048u, 0x004e0000u, kScene.vtable, 0x00285128u};
        constexpr Addresses kRepeatC06233{0x004e6558u, 0x002dd228u, 0x004e0000u, kScene.vtable, 0x002858a8u};
        constexpr Addresses kRepeatC06237{0x004e6560u, 0x002dd2c0u, 0x004e0000u, kScene.vtable, 0x002859f0u};
        constexpr Addresses kRepeatC06354{0x004e6578u, 0x002e0000u, 0x004e0000u, kScene.vtable, 0x00289f68u};
        constexpr Addresses kRepeatC06378{0x004e6580u, 0x002e0070u, 0x004e0000u, kScene.vtable, 0x0028b208u};
        constexpr Addresses kRepeatC06379{0x004e6588u, 0x002e00a0u, 0x004e0000u, kScene.vtable, 0x0028b248u};
        constexpr Addresses kRepeatC06402{0x004e6590u, 0x002e0190u, 0x004e0000u, kScene.vtable, 0x0028b5c8u};
        constexpr Addresses kRepeatC06464{0x004e65a0u, 0x002e1e58u, 0x004e0000u, kScene.vtable, 0x0028f3c8u};
        constexpr Addresses kRepeatC06542{0x004e65c0u, 0x002e4470u, 0x004e0000u, kScene.vtable, 0x00291eb0u};
        constexpr Addresses kRepeatC06543{0x004e65b8u, 0x002e4488u, 0x004e0000u, kScene.vtable, 0x00291ef0u};
        constexpr Addresses kRepeatC06587{0x004e65d0u, 0x002e5420u, 0x004e0000u, kScene.vtable, 0x00294718u};
        constexpr Addresses kRepeatC06590{0x004e65d8u, 0x002e5508u, 0x004e0000u, kScene.vtable, 0x00294800u};
        constexpr Addresses kRepeatC06609{0x004e65e0u, 0x002e5e58u, 0x004e0000u, kScene.vtable, 0x00295800u};
        constexpr Addresses kRepeatC06613{0x004e65e8u, 0x002e6068u, 0x004e0000u, kScene.vtable, 0x00295958u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr Addresses kRepeatC06072{0x00504000u, 0x002f3ca8u, 0x00500000u, kScene.vtable, 0x002995b8u};
        constexpr Addresses kRepeatC06088{0x00504018u, 0x002f4d60u, 0x00500000u, kScene.vtable, 0x00299df0u};
        constexpr Addresses kRepeatC06089{0x00504020u, 0x002f4d80u, 0x00500000u, kScene.vtable, 0x00299e30u};
        constexpr Addresses kRepeatC06124{0x00504028u, 0x002f5e90u, 0x00500000u, kScene.vtable, 0x0029c020u};
        constexpr Addresses kRepeatC06129{0x00504030u, 0x002f6438u, 0x00500000u, kScene.vtable, 0x0029c140u};
        constexpr Addresses kRepeatC06131{0x00504040u, 0x002f6468u, 0x00500000u, kScene.vtable, 0x0029c248u};
        constexpr Addresses kRepeatC06176{0x00504058u, 0x002f6798u, 0x00500000u, kScene.vtable, 0x0029f478u};
        constexpr Addresses kRepeatC06177{0x00504060u, 0x002f67c0u, 0x00500000u, kScene.vtable, 0x0029f4b8u};
        constexpr Addresses kRepeatC06181{0x00504068u, 0x002f67e8u, 0x00500000u, kScene.vtable, 0x0029f598u};
        constexpr Addresses kRepeatC06190{0x00504080u, 0x002f6900u, 0x00500000u, kScene.vtable, 0x0029f9a0u};
        constexpr Addresses kRepeatC06192{0x00504088u, 0x002f6938u, 0x00500000u, kScene.vtable, 0x0029fa30u};
        constexpr Addresses kRepeatC06193{0x00504090u, 0x002f6980u, 0x00500000u, kScene.vtable, 0x0029fa70u};
        constexpr Addresses kRepeatC06201{0x005040a8u, 0x002f8678u, 0x00500000u, kScene.vtable, 0x002a0468u};
        constexpr Addresses kRepeatC06203{0x005040c0u, 0x002f8698u, 0x00500000u, kScene.vtable, 0x002a04e0u};
        constexpr Addresses kRepeatC06221{0x005040b0u, 0x002f8810u, 0x00500000u, kScene.vtable, 0x002a0e00u};
        constexpr Addresses kRepeatC06222{0x005040c8u, 0x002f8828u, 0x00500000u, kScene.vtable, 0x002a0e40u};
        constexpr Addresses kRepeatC06223{0x005040b8u, 0x002f8840u, 0x00500000u, kScene.vtable, 0x002a0e80u};
        constexpr Addresses kRepeatC06224{0x005040d0u, 0x002f8858u, 0x00500000u, kScene.vtable, 0x002a0ec0u};
        constexpr Addresses kRepeatC06233{0x005040d8u, 0x002f9a60u, 0x00500000u, kScene.vtable, 0x002a16b8u};
        constexpr Addresses kRepeatC06237{0x005040e0u, 0x002f9af8u, 0x00500000u, kScene.vtable, 0x002a1800u};
        constexpr Addresses kRepeatC06354{0x00504100u, 0x002fd268u, 0x00500000u, kScene.vtable, 0x002a6210u};
        constexpr Addresses kRepeatC06378{0x00504108u, 0x002fd2d0u, 0x00500000u, kScene.vtable, 0x002a7498u};
        constexpr Addresses kRepeatC06379{0x00504110u, 0x002fd300u, 0x00500000u, kScene.vtable, 0x002a74d8u};
        constexpr Addresses kRepeatC06402{0x00504118u, 0x002fd480u, 0x00500000u, kScene.vtable, 0x002a7858u};
        constexpr Addresses kRepeatC06464{0x00504128u, 0x002ff488u, 0x00500000u, kScene.vtable, 0x002ab928u};
        constexpr Addresses kRepeatC06542{0x00504140u, 0x00301b40u, 0x00500000u, kScene.vtable, 0x002ae360u};
        constexpr Addresses kRepeatC06543{0x00504138u, 0x00301b58u, 0x00500000u, kScene.vtable, 0x002ae3a0u};
        constexpr Addresses kRepeatC06587{0x00504150u, 0x00302af8u, 0x00500000u, kScene.vtable, 0x002b0bc8u};
        constexpr Addresses kRepeatC06590{0x00504158u, 0x00302be0u, 0x00500000u, kScene.vtable, 0x002b0cb0u};
        constexpr Addresses kRepeatC06609{0x00504160u, 0x003035e8u, 0x00500000u, kScene.vtable, 0x002b1cb8u};
        constexpr Addresses kRepeatC06613{0x00504168u, 0x003037f8u, 0x00500000u, kScene.vtable, 0x002b1e10u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr Addresses kRepeatC06072{0x004e8100u, 0x002d9020u, 0x004f0000u, kScene.vtable, 0x0027f518u};
        constexpr Addresses kRepeatC06088{0x004e8118u, 0x002da0d8u, 0x004f0000u, kScene.vtable, 0x0027fd50u};
        constexpr Addresses kRepeatC06089{0x004e8120u, 0x002da0f8u, 0x004f0000u, kScene.vtable, 0x0027fd90u};
        constexpr Addresses kRepeatC06124{0x004e8128u, 0x002db200u, 0x004f0000u, kScene.vtable, 0x00281f80u};
        constexpr Addresses kRepeatC06129{0x004e8130u, 0x002db7a8u, 0x004f0000u, kScene.vtable, 0x002820a0u};
        constexpr Addresses kRepeatC06131{0x004e8140u, 0x002db7d8u, 0x004f0000u, kScene.vtable, 0x002821a8u};
        constexpr Addresses kRepeatC06176{0x004e8158u, 0x002dbb08u, 0x004f0000u, kScene.vtable, 0x002853d8u};
        constexpr Addresses kRepeatC06177{0x004e8160u, 0x002dbb30u, 0x004f0000u, kScene.vtable, 0x00285418u};
        constexpr Addresses kRepeatC06181{0x004e8168u, 0x002dbb58u, 0x004f0000u, kScene.vtable, 0x002854f8u};
        constexpr Addresses kRepeatC06190{0x004e8180u, 0x002dbc70u, 0x004f0000u, kScene.vtable, 0x002856c8u};
        constexpr Addresses kRepeatC06192{0x004e8188u, 0x002dbca8u, 0x004f0000u, kScene.vtable, 0x00285758u};
        constexpr Addresses kRepeatC06193{0x004e8190u, 0x002dbcf0u, 0x004f0000u, kScene.vtable, 0x00285798u};
        constexpr Addresses kRepeatC06201{0x004e81a8u, 0x002dd9e8u, 0x004f0000u, kScene.vtable, 0x00286190u};
        constexpr Addresses kRepeatC06203{0x004e81c0u, 0x002dda08u, 0x004f0000u, kScene.vtable, 0x00286208u};
        constexpr Addresses kRepeatC06221{0x004e81b0u, 0x002ddb80u, 0x004f0000u, kScene.vtable, 0x00286b28u};
        constexpr Addresses kRepeatC06222{0x004e81c8u, 0x002ddb98u, 0x004f0000u, kScene.vtable, 0x00286b68u};
        constexpr Addresses kRepeatC06223{0x004e81b8u, 0x002ddbb0u, 0x004f0000u, kScene.vtable, 0x00286ba8u};
        constexpr Addresses kRepeatC06224{0x004e81d0u, 0x002ddbc8u, 0x004f0000u, kScene.vtable, 0x00286be8u};
        constexpr Addresses kRepeatC06233{0x004e81d8u, 0x002dedc8u, 0x004f0000u, kScene.vtable, 0x00287368u};
        constexpr Addresses kRepeatC06237{0x004e81e0u, 0x002dee60u, 0x004f0000u, kScene.vtable, 0x002874b0u};
        constexpr Addresses kRepeatC06354{0x004e81f8u, 0x002e1ca0u, 0x004f0000u, kScene.vtable, 0x0028ba78u};
        constexpr Addresses kRepeatC06378{0x004e8200u, 0x002e1d10u, 0x004f0000u, kScene.vtable, 0x0028cd18u};
        constexpr Addresses kRepeatC06379{0x004e8208u, 0x002e1d40u, 0x004f0000u, kScene.vtable, 0x0028cd58u};
        constexpr Addresses kRepeatC06402{0x004e8210u, 0x002e1e30u, 0x004f0000u, kScene.vtable, 0x0028d0d8u};
        constexpr Addresses kRepeatC06464{0x004e8220u, 0x002e3af8u, 0x004f0000u, kScene.vtable, 0x00290ed8u};
        constexpr Addresses kRepeatC06542{0x004e8240u, 0x002e6110u, 0x004f0000u, kScene.vtable, 0x002939c0u};
        constexpr Addresses kRepeatC06543{0x004e8238u, 0x002e6128u, 0x004f0000u, kScene.vtable, 0x00293a00u};
        constexpr Addresses kRepeatC06587{0x004e8250u, 0x002e70c0u, 0x004f0000u, kScene.vtable, 0x00296228u};
        constexpr Addresses kRepeatC06590{0x004e8258u, 0x002e71a8u, 0x004f0000u, kScene.vtable, 0x00296310u};
        constexpr Addresses kRepeatC06609{0x004e8260u, 0x002e7af8u, 0x004f0000u, kScene.vtable, 0x00297310u};
        constexpr Addresses kRepeatC06613{0x004e8268u, 0x002e7d08u, 0x004f0000u, kScene.vtable, 0x00297468u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr Addresses kRepeatC06072{0x00512880u, 0x00301f28u, 0x00510000u, kScene.vtable, 0x002a6338u};
        constexpr Addresses kRepeatC06088{0x00512898u, 0x00302fe0u, 0x00510000u, kScene.vtable, 0x002a6b70u};
        constexpr Addresses kRepeatC06089{0x005128a0u, 0x00303000u, 0x00510000u, kScene.vtable, 0x002a6bb0u};
        constexpr Addresses kRepeatC06124{0x005128a8u, 0x00304110u, 0x00510000u, kScene.vtable, 0x002a8da0u};
        constexpr Addresses kRepeatC06129{0x005128b0u, 0x003046b8u, 0x00510000u, kScene.vtable, 0x002a8ec0u};
        constexpr Addresses kRepeatC06131{0x005128c0u, 0x003046e8u, 0x00510000u, kScene.vtable, 0x002a8fc8u};
        constexpr Addresses kRepeatC06176{0x005128d8u, 0x00304a18u, 0x00510000u, kScene.vtable, 0x002ac1f8u};
        constexpr Addresses kRepeatC06177{0x005128e0u, 0x00304a40u, 0x00510000u, kScene.vtable, 0x002ac238u};
        constexpr Addresses kRepeatC06181{0x005128e8u, 0x00304a68u, 0x00510000u, kScene.vtable, 0x002ac318u};
        constexpr Addresses kRepeatC06190{0x00512900u, 0x00304b80u, 0x00510000u, kScene.vtable, 0x002ac720u};
        constexpr Addresses kRepeatC06192{0x00512908u, 0x00304bb8u, 0x00510000u, kScene.vtable, 0x002ac7b0u};
        constexpr Addresses kRepeatC06193{0x00512910u, 0x00304c00u, 0x00510000u, kScene.vtable, 0x002ac7f0u};
        constexpr Addresses kRepeatC06201{0x00512928u, 0x003068f8u, 0x00510000u, kScene.vtable, 0x002ad1e8u};
        constexpr Addresses kRepeatC06203{0x00512940u, 0x00306918u, 0x00510000u, kScene.vtable, 0x002ad260u};
        constexpr Addresses kRepeatC06221{0x00512930u, 0x00306a90u, 0x00510000u, kScene.vtable, 0x002adb80u};
        constexpr Addresses kRepeatC06222{0x00512948u, 0x00306aa8u, 0x00510000u, kScene.vtable, 0x002adbc0u};
        constexpr Addresses kRepeatC06223{0x00512938u, 0x00306ac0u, 0x00510000u, kScene.vtable, 0x002adc00u};
        constexpr Addresses kRepeatC06224{0x00512950u, 0x00306ad8u, 0x00510000u, kScene.vtable, 0x002adc40u};
        constexpr Addresses kRepeatC06233{0x00512958u, 0x00307ce0u, 0x00510000u, kScene.vtable, 0x002ae438u};
        constexpr Addresses kRepeatC06237{0x00512960u, 0x00307d78u, 0x00510000u, kScene.vtable, 0x002ae580u};
        constexpr Addresses kRepeatC06354{0x00512980u, 0x0030b890u, 0x00510000u, kScene.vtable, 0x002b3fb0u};
        constexpr Addresses kRepeatC06378{0x00512988u, 0x0030b900u, 0x00510000u, kScene.vtable, 0x002b5348u};
        constexpr Addresses kRepeatC06379{0x00512990u, 0x0030b930u, 0x00510000u, kScene.vtable, 0x002b5388u};
        constexpr Addresses kRepeatC06402{0x00512998u, 0x0030bab0u, 0x00510000u, kScene.vtable, 0x002b5708u};
        constexpr Addresses kRepeatC06464{0x005129a8u, 0x0030d9d8u, 0x00510000u, kScene.vtable, 0x002b9970u};
        constexpr Addresses kRepeatC06542{0x005129c0u, 0x003101b0u, 0x00510000u, kScene.vtable, 0x002bc3a8u};
        constexpr Addresses kRepeatC06543{0x005129b8u, 0x003101c8u, 0x00510000u, kScene.vtable, 0x002bc3e8u};
        constexpr Addresses kRepeatC06587{0x005129d0u, 0x00311278u, 0x00510000u, kScene.vtable, 0x002bec10u};
        constexpr Addresses kRepeatC06590{0x005129d8u, 0x00311360u, 0x00510000u, kScene.vtable, 0x002becf8u};
        constexpr Addresses kRepeatC06609{0x005129e0u, 0x00311e28u, 0x00510000u, kScene.vtable, 0x002bfd00u};
        constexpr Addresses kRepeatC06613{0x005129e8u, 0x00312038u, 0x00510000u, kScene.vtable, 0x002bfe58u};
#elif GA2_DISC_IS(EIGOU_2)
        constexpr Addresses kRepeatC06072{0x00505480u, 0x002f4da8u, 0x00500000u, kScene.vtable, 0x0029a638u};
        constexpr Addresses kRepeatC06088{0x00505498u, 0x002f5e60u, 0x00500000u, kScene.vtable, 0x0029ae70u};
        constexpr Addresses kRepeatC06089{0x005054a0u, 0x002f5e80u, 0x00500000u, kScene.vtable, 0x0029aeb0u};
        constexpr Addresses kRepeatC06124{0x005054a8u, 0x002f6f90u, 0x00500000u, kScene.vtable, 0x0029d0a0u};
        constexpr Addresses kRepeatC06129{0x005054b0u, 0x002f7538u, 0x00500000u, kScene.vtable, 0x0029d1c0u};
        constexpr Addresses kRepeatC06131{0x005054c0u, 0x002f7568u, 0x00500000u, kScene.vtable, 0x0029d2c8u};
        constexpr Addresses kRepeatC06176{0x005054d8u, 0x002f7898u, 0x00500000u, kScene.vtable, 0x002a04f8u};
        constexpr Addresses kRepeatC06177{0x005054e0u, 0x002f78c0u, 0x00500000u, kScene.vtable, 0x002a0538u};
        constexpr Addresses kRepeatC06181{0x005054e8u, 0x002f78e8u, 0x00500000u, kScene.vtable, 0x002a0618u};
        constexpr Addresses kRepeatC06190{0x00505500u, 0x002f7a00u, 0x00500000u, kScene.vtable, 0x002a0a20u};
        constexpr Addresses kRepeatC06192{0x00505508u, 0x002f7a38u, 0x00500000u, kScene.vtable, 0x002a0ab0u};
        constexpr Addresses kRepeatC06193{0x00505510u, 0x002f7a80u, 0x00500000u, kScene.vtable, 0x002a0af0u};
        constexpr Addresses kRepeatC06201{0x00505528u, 0x002f9778u, 0x00500000u, kScene.vtable, 0x002a14e8u};
        constexpr Addresses kRepeatC06203{0x00505540u, 0x002f9798u, 0x00500000u, kScene.vtable, 0x002a1560u};
        constexpr Addresses kRepeatC06221{0x00505530u, 0x002f9910u, 0x00500000u, kScene.vtable, 0x002a1e80u};
        constexpr Addresses kRepeatC06222{0x00505548u, 0x002f9928u, 0x00500000u, kScene.vtable, 0x002a1ec0u};
        constexpr Addresses kRepeatC06223{0x00505538u, 0x002f9940u, 0x00500000u, kScene.vtable, 0x002a1f00u};
        constexpr Addresses kRepeatC06224{0x00505550u, 0x002f9958u, 0x00500000u, kScene.vtable, 0x002a1f40u};
        constexpr Addresses kRepeatC06233{0x00505558u, 0x002fad90u, 0x00500000u, kScene.vtable, 0x002a2738u};
        constexpr Addresses kRepeatC06237{0x00505560u, 0x002fae28u, 0x00500000u, kScene.vtable, 0x002a2880u};
        constexpr Addresses kRepeatC06354{0x00505580u, 0x002fe698u, 0x00500000u, kScene.vtable, 0x002a7290u};
        constexpr Addresses kRepeatC06378{0x00505588u, 0x002fe700u, 0x00500000u, kScene.vtable, 0x002a8518u};
        constexpr Addresses kRepeatC06379{0x00505590u, 0x002fe730u, 0x00500000u, kScene.vtable, 0x002a8558u};
        constexpr Addresses kRepeatC06402{0x00505598u, 0x002fe8b0u, 0x00500000u, kScene.vtable, 0x002a88d8u};
        constexpr Addresses kRepeatC06464{0x005055a8u, 0x003008b8u, 0x00500000u, kScene.vtable, 0x002ac9a8u};
        constexpr Addresses kRepeatC06542{0x005055c0u, 0x00302f70u, 0x00500000u, kScene.vtable, 0x002af3e0u};
        constexpr Addresses kRepeatC06543{0x005055b8u, 0x00302f88u, 0x00500000u, kScene.vtable, 0x002af420u};
        constexpr Addresses kRepeatC06587{0x005055d0u, 0x00303f28u, 0x00500000u, kScene.vtable, 0x002b1c48u};
        constexpr Addresses kRepeatC06590{0x005055d8u, 0x00304010u, 0x00500000u, kScene.vtable, 0x002b1d30u};
        constexpr Addresses kRepeatC06609{0x005055e0u, 0x00304a68u, 0x00500000u, kScene.vtable, 0x002b2d38u};
        constexpr Addresses kRepeatC06613{0x005055e8u, 0x00304c78u, 0x00500000u, kScene.vtable, 0x002b2e90u};
#endif

        struct Checkpoint
        {
            uint32_t pc;
            uint32_t branchPc;
            std::array<uint64_t, 32> low;
            std::array<int64_t, 32> upper;
            std::array<uint64_t, 2> frame;
        };
        std::vector<Checkpoint> g_checkpoints;

        uint64_t scalar(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        uint64_t sext(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        bool checkpoint(PS2Runtime &, R5900Context *ctx)
        {
            Checkpoint c{};
            c.pc = ctx->pc;
            c.branchPc = ctx->branch_pc;
            for (unsigned i = 0; i < 32; ++i)
            {
                c.low[i] = scalar(*ctx, i);
                c.upper[i] = _mm_cvtsi128_si64(_mm_srli_si128(ctx->r[i], 8));
            }
            const uint32_t sp = static_cast<uint32_t>(c.low[29]);
            c.frame[0] = ::ga2::load<uint64_t>(sp);
            c.frame[1] = ::ga2::load<uint64_t>(sp + 8u);
            g_checkpoints.push_back(c);
            return true;
        }

        void seed(R5900Context &ctx)
        {
            ctx = R5900Context{};
            for (unsigned i = 0; i < 32; ++i)
                ctx.r[i] = _mm_set_epi64x(static_cast<int64_t>(0xabc0000000000000ull | (uint64_t(i) << 32) | i),
                                          static_cast<int64_t>(0x1234000000000000ull | (uint64_t(i) << 32) | (i + 1u)));
            ::ga2::abi::setScalarReg(ctx.r[2], 0x1122334455667788ull);
            ::ga2::abi::setScalarReg(ctx.r[29], kEntrySp);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturnPc);
            ctx.pc = 0x00100000u;
        }

        template <auto Fn>
        void runOne(const Addresses &a, uint32_t guard)
        {
            ::ga2test::installArena();
            std::memset(::ga2test::mem(a.object), 0x6d, 16);
            ::ga2::store<uint32_t>(a.object, guard);
            R5900Context ctx{};
            seed(ctx);
            std::array<uint64_t, 32> before{};
            std::array<int64_t, 32> upper{};
            for (unsigned i = 0; i < 32; ++i)
            {
                before[i] = scalar(ctx, i);
                upper[i] = _mm_cvtsi128_si64(_mm_srli_si128(ctx.r[i], 8));
            }
            const uint32_t initialObject[4] = {
                ::ga2::load<uint32_t>(a.object), ::ga2::load<uint32_t>(a.object + 4u),
                ::ga2::load<uint32_t>(a.object + 8u), ::ga2::load<uint32_t>(a.object + 12u)};
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &checkpoint;
            PS2Runtime runtime;
            runtime.eeScheduler().postEvent({EeEventType::ExternalWake, 0u, 0u});
            const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
            g_checkpoints.clear();
            ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &runtime);
            const uint64_t cyclesAfter = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::g_checkpointService = oldService;

            const bool fresh = guard == 0;
            GA2T_CHECK(g_checkpoints.size() == (fresh ? 1u : 0u));
            GA2T_CHECK(cyclesAfter - cyclesBefore == (fresh ? 8u : 0u));
            GA2T_CHECK(scalar(ctx, 2) == sext(a.object));
            GA2T_CHECK(ctx.pc == kReturnPc);
            GA2T_CHECK(ctx.branch_pc == a.entry + 0x38u);
            GA2T_CHECK(scalar(ctx, 29) == kEntrySp);
            GA2T_CHECK(scalar(ctx, 31) == kReturnPc);
            for (unsigned i = 0; i < 32; ++i)
            {
                uint64_t expected = before[i];
                if (i == 2) expected = sext(a.object);
                if (i == 3) expected = sext(guard);
                if (i == 4) expected = sext(a.object);
                if (fresh && i == 5) expected = sext(a.name);
                GA2T_CHECK(scalar(ctx, i) == expected);
                GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[i], 8)) == upper[i]);
            }
            if (fresh)
            {
                GA2T_CHECK(::ga2::load<uint32_t>(a.object) == a.name);
                GA2T_CHECK(::ga2::load<uint32_t>(a.object + 4u) == a.vtable);
                GA2T_CHECK(::ga2::load<uint32_t>(a.object + 8u) == initialObject[2]);
                GA2T_CHECK(::ga2::load<uint32_t>(a.object + 12u) == initialObject[3]);
                if (g_checkpoints.empty())
                    return;
                const Checkpoint &c = g_checkpoints.front();
                const uint32_t jalPc = a.entry + 0x24u;
                GA2T_CHECK(c.pc == kAddr___user_type_info___user_type_info);
                GA2T_CHECK(c.branchPc == jalPc);
                GA2T_CHECK(c.low[2] == sext(a.objectLui));
                GA2T_CHECK(c.low[3] == 0u);
                GA2T_CHECK(c.low[4] == sext(a.object));
                GA2T_CHECK(c.low[5] == sext(a.name));
                GA2T_CHECK(c.low[16] == sext(a.object));
                GA2T_CHECK(c.low[29] == kEntrySp - 0x10u);
                GA2T_CHECK(c.low[31] == sext(jalPc + 8u));
                GA2T_CHECK(c.frame[0] == before[16]);
                GA2T_CHECK(c.frame[1] == before[31]);
                for (unsigned i = 0; i < 32; ++i)
                {
                    if (i == 2 || i == 3 || i == 4 || i == 5 || i == 16 || i == 29 || i == 31)
                        continue;
                    GA2T_CHECK(c.low[i] == before[i]);
                }
            }
            else
            {
                for (unsigned i = 0; i < 4; ++i)
                {
                    const uint32_t expected = i == 0 ? guard : initialObject[i];
                    GA2T_CHECK(::ga2::load<uint32_t>(a.object + i * 4u) == expected);
                }
            }
            // The two caller stack saves remain at entry sp - 16 and entry sp - 8 after the epilogue.
            GA2T_CHECK(::ga2::load<uint64_t>(kEntrySp - 0x10u) == before[16]);
            GA2T_CHECK(::ga2::load<uint64_t>(kEntrySp - 8u) == before[31]);
        }
    }

    int runWRttiUnlockInitializers()
    {
        const int before = ::ga2test::counters().failures;
        runOne<&Common_CSceneTypeInfo>(kScene, 0u);
        runOne<&Common_CSceneTypeInfo>(kScene, 0x80000000u);
        runOne<&Common_TypeInfoTypeInfo>(kTypeInfo, 0u);
        runOne<&Common_TypeInfoTypeInfo>(kTypeInfo, 0x80000000u);
        runOne<&Common_OmakePageBaseTypeInfo>(kOmakePageBase, 0u);
        runOne<&Common_OmakePageBaseTypeInfo>(kOmakePageBase, 0x80000000u);
        runOne<&Common_SlgModeUpdateTypeInfo>(kSlgModeUpdate, 0u);
        runOne<&Common_SlgModeUpdateTypeInfo>(kSlgModeUpdate, 0x80000000u);
        runOne<&Common_ConfigWinBaseTypeInfo>(kConfigWinBase, 0u);
        runOne<&Common_ConfigWinBaseTypeInfo>(kConfigWinBase, 0x80000000u);
        runOne<&Common_DrawObjTypeInfo>(kDrawObj, 0u);
        runOne<&Common_DrawObjTypeInfo>(kDrawObj, 0x80000000u);
        runOne<&Common_AdvEffectBaseTypeInfo>(kAdvEffectBase, 0u);
        runOne<&Common_AdvEffectBaseTypeInfo>(kAdvEffectBase, 0x80000000u);
        runOne<&Common_TypeInfo_C06072>(kRepeatC06072, 0u);
        runOne<&Common_TypeInfo_C06072>(kRepeatC06072, 0x80000000u);
        runOne<&Common_TypeInfo_C06088>(kRepeatC06088, 0u);
        runOne<&Common_TypeInfo_C06088>(kRepeatC06088, 0x80000000u);
        runOne<&Common_TypeInfo_C06089>(kRepeatC06089, 0u);
        runOne<&Common_TypeInfo_C06089>(kRepeatC06089, 0x80000000u);
        runOne<&Common_TypeInfo_C06124>(kRepeatC06124, 0u);
        runOne<&Common_TypeInfo_C06124>(kRepeatC06124, 0x80000000u);
        runOne<&Common_TypeInfo_C06129>(kRepeatC06129, 0u);
        runOne<&Common_TypeInfo_C06129>(kRepeatC06129, 0x80000000u);
        runOne<&Common_TypeInfo_C06131>(kRepeatC06131, 0u);
        runOne<&Common_TypeInfo_C06131>(kRepeatC06131, 0x80000000u);
        runOne<&Common_TypeInfo_C06176>(kRepeatC06176, 0u);
        runOne<&Common_TypeInfo_C06176>(kRepeatC06176, 0x80000000u);
        runOne<&Common_TypeInfo_C06177>(kRepeatC06177, 0u);
        runOne<&Common_TypeInfo_C06177>(kRepeatC06177, 0x80000000u);
        runOne<&Common_TypeInfo_C06181>(kRepeatC06181, 0u);
        runOne<&Common_TypeInfo_C06181>(kRepeatC06181, 0x80000000u);
        runOne<&Common_TypeInfo_C06190>(kRepeatC06190, 0u);
        runOne<&Common_TypeInfo_C06190>(kRepeatC06190, 0x80000000u);
        runOne<&Common_TypeInfo_C06192>(kRepeatC06192, 0u);
        runOne<&Common_TypeInfo_C06192>(kRepeatC06192, 0x80000000u);
        runOne<&Common_TypeInfo_C06193>(kRepeatC06193, 0u);
        runOne<&Common_TypeInfo_C06193>(kRepeatC06193, 0x80000000u);
        runOne<&Common_TypeInfo_C06201>(kRepeatC06201, 0u);
        runOne<&Common_TypeInfo_C06201>(kRepeatC06201, 0x80000000u);
        runOne<&Common_TypeInfo_C06203>(kRepeatC06203, 0u);
        runOne<&Common_TypeInfo_C06203>(kRepeatC06203, 0x80000000u);
        runOne<&Common_TypeInfo_C06221>(kRepeatC06221, 0u);
        runOne<&Common_TypeInfo_C06221>(kRepeatC06221, 0x80000000u);
        runOne<&Common_TypeInfo_C06222>(kRepeatC06222, 0u);
        runOne<&Common_TypeInfo_C06222>(kRepeatC06222, 0x80000000u);
        runOne<&Common_TypeInfo_C06223>(kRepeatC06223, 0u);
        runOne<&Common_TypeInfo_C06223>(kRepeatC06223, 0x80000000u);
        runOne<&Common_TypeInfo_C06224>(kRepeatC06224, 0u);
        runOne<&Common_TypeInfo_C06224>(kRepeatC06224, 0x80000000u);
        runOne<&Common_TypeInfo_C06233>(kRepeatC06233, 0u);
        runOne<&Common_TypeInfo_C06233>(kRepeatC06233, 0x80000000u);
        runOne<&Common_TypeInfo_C06237>(kRepeatC06237, 0u);
        runOne<&Common_TypeInfo_C06237>(kRepeatC06237, 0x80000000u);
        runOne<&Common_TypeInfo_C06354>(kRepeatC06354, 0u);
        runOne<&Common_TypeInfo_C06354>(kRepeatC06354, 0x80000000u);
        runOne<&Common_TypeInfo_C06378>(kRepeatC06378, 0u);
        runOne<&Common_TypeInfo_C06378>(kRepeatC06378, 0x80000000u);
        runOne<&Common_TypeInfo_C06379>(kRepeatC06379, 0u);
        runOne<&Common_TypeInfo_C06379>(kRepeatC06379, 0x80000000u);
        runOne<&Common_TypeInfo_C06402>(kRepeatC06402, 0u);
        runOne<&Common_TypeInfo_C06402>(kRepeatC06402, 0x80000000u);
        runOne<&Common_TypeInfo_C06464>(kRepeatC06464, 0u);
        runOne<&Common_TypeInfo_C06464>(kRepeatC06464, 0x80000000u);
        runOne<&Common_TypeInfo_C06542>(kRepeatC06542, 0u);
        runOne<&Common_TypeInfo_C06542>(kRepeatC06542, 0x80000000u);
        runOne<&Common_TypeInfo_C06543>(kRepeatC06543, 0u);
        runOne<&Common_TypeInfo_C06543>(kRepeatC06543, 0x80000000u);
        runOne<&Common_TypeInfo_C06587>(kRepeatC06587, 0u);
        runOne<&Common_TypeInfo_C06587>(kRepeatC06587, 0x80000000u);
        runOne<&Common_TypeInfo_C06590>(kRepeatC06590, 0u);
        runOne<&Common_TypeInfo_C06590>(kRepeatC06590, 0x80000000u);
        runOne<&Common_TypeInfo_C06609>(kRepeatC06609, 0u);
        runOne<&Common_TypeInfo_C06609>(kRepeatC06609, 0x80000000u);
        runOne<&Common_TypeInfo_C06613>(kRepeatC06613, 0u);
        runOne<&Common_TypeInfo_C06613>(kRepeatC06613, 0x80000000u);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWRttiUnlockInitializers);
}
GA2_END_DISC_NS

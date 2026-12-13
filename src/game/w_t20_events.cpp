// Event handlers of the game proper (wave t20): GCC static-initialisation stubs of the scene modules that clear a program
// word (C01257: five words) when called with (1, 0xffff). The recompiled caller passes the two arguments; both are tested as
// whole 64-bit registers. Names are descriptive (the objects' classes are not decompiled); the word is named by its zettai
// address. the delay slots set v0 even on a miss.
#include "ga2gen.h"
#include "ga2/init_event.h"

#include "ga2/data_addr_wave_t20.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using init_event::recordWordInit;
}

// orig zettai 0x0013a108, mugen-1 0x0013aca8, mugen-2 0x0013a930, eigou-1 0x0013ae08, eigou-2 0x0013b9c0; cluster C00987
// Clears kData_Word_7eb380 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb380(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb380, a1, kData_Word_7eb380);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb380) = 0;
}

// orig zettai 0x0013a430, mugen-1 0x0013b010, mugen-2 0x0013ac78, eigou-1 0x0013b170, eigou-2 0x0013bd28; cluster C00993
// Clears kData_Word_7eb388 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb388(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb388, a1, kData_Word_7eb388);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb388) = 0;
}

// orig zettai 0x0013c350, mugen-1 0x0013d438, mugen-2 0x0013cee8, eigou-1 0x0013d108, eigou-2 0x0013e2c0; cluster C01014
// Clears kData_Word_7eb390 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb390(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb390, a1, kData_Word_7eb390);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb390) = 0;
}

// orig zettai 0x0013e570, mugen-1 0x00140558, mugen-2 0x0013f120, eigou-1 0x00140168, eigou-2 0x00141388; cluster C01048
// Clears kData_Word_7eb398 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb398(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb398, a1, kData_Word_7eb398);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb398) = 0;
}

// orig zettai 0x00146430, mugen-1 0x001491a8, mugen-2 0x00146c98, eigou-1 0x0014a240, eigou-2 0x00149d18; cluster C01156
// Clears kData_Word_7eb3a0 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3a0(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3a0, a1, kData_Word_7eb3a0);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3a0) = 0;
}

// orig zettai 0x00149410, mugen-1 0x0014c678, mugen-2 0x00149c78, eigou-1 0x0014da70, eigou-2 0x0014d290; cluster C01257
// When a1 == 0xffff and a0 == 1 clears the word kData_Word_7eb3b0 and then the pairs (second word first) at 2bcf18 and 2bcf20.
void Game_ClearWordsOnEvent1FFFF_7eb3b0(int64_t a0, int64_t a1)
{
    init_event::recordBlockInit(kAddr_Game_ClearWordsOnEvent1FFFF_7eb3b0, a0, a1,
                                kData_Word_7eb3b0, 0x28u, kData_Word_2bcf20);
    if (a1 != 0xffff)
        return;
    if (a0 != 1)
        return;
    at<uint32_t>(kData_Word_7eb3b0) = 0;
    at<uint32_t>(kData_Word_2bcf1c) = 0;
    at<uint32_t>(kData_Word_2bcf18) = 0;
    at<uint32_t>(kData_Word_2bcf24) = 0;
    at<uint32_t>(kData_Word_2bcf20) = 0;
}

// orig zettai 0x0014cfc0, mugen-1 0x00150550, mugen-2 0x0014d828, eigou-1 0x00151dc0, eigou-2 0x00151168; cluster C01288
// Clears kData_Word_7eb3b8 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3b8(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3b8, a1, kData_Word_7eb3b8);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3b8) = 0;
}

// orig zettai 0x0014f610, mugen-1 0x00153128, mugen-2 0x0014fe78, eigou-1 0x00154b58, eigou-2 0x00153d40; cluster C01325
// Clears kData_Word_7eb3c0 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3c0(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3c0, a1, kData_Word_7eb3c0);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3c0) = 0;
}

// orig zettai 0x00153518, mugen-1 0x00157438, mugen-2 0x00153e08, eigou-1 0x00159440, eigou-2 0x001582c8; cluster C01357
// Clears kData_Word_7eb3c8 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3c8(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3c8, a1, kData_Word_7eb3c8);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3c8) = 0;
}

// orig zettai 0x00155de8, mugen-1 0x00159d58, mugen-2 0x001566e0, eigou-1 0x0015bd20, eigou-2 0x0015abc8; cluster C01420
// Clears kData_Word_7eb3d0 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3d0(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3d0, a1, kData_Word_7eb3d0);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3d0) = 0;
}

// orig zettai 0x00156288, mugen-1 0x0015bf18, mugen-2 0x00157d20, eigou-1 0x0015df80, eigou-2 0x0015c948; cluster C01459
// Clears kData_Word_7eb3d8 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3d8(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3d8, a1, kData_Word_7eb3d8);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3d8) = 0;
}

// orig zettai 0x00156498, mugen-1 0x0015c128, mugen-2 0x00157f30, eigou-1 0x0015e190, eigou-2 0x0015cb58; cluster C01466
// Clears kData_Word_7eb3e0 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3e0(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3e0, a1, kData_Word_7eb3e0);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3e0) = 0;
}

// orig zettai 0x001572e8, mugen-1 0x0015d2a0, mugen-2 0x00158d80, eigou-1 0x0015f300, eigou-2 0x0015dcd0; cluster C01476
// Clears kData_Word_7eb3e8 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3e8(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3e8, a1, kData_Word_7eb3e8);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3e8) = 0;
}

// orig zettai 0x001583b8, mugen-1 0x0015e808, mugen-2 0x00159e50, eigou-1 0x00160868, eigou-2 0x0015f238; cluster C01512
// Clears kData_Word_7eb3f0 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3f0(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3f0, a1, kData_Word_7eb3f0);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3f0) = 0;
}

// orig zettai 0x001590c0, mugen-1 0x0015f548, mugen-2 0x0015ab58, eigou-1 0x001615a8, eigou-2 0x0015ff78; cluster C01532
// Clears kData_Word_7eb3f8 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb3f8(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb3f8, a1, kData_Word_7eb3f8);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb3f8) = 0;
}

// orig zettai 0x001ac210, mugen-1 0x001bb948, mugen-2 0x001adcb0, eigou-1 0x001c13b0, eigou-2 0x001bc4e0; cluster C02739
// Clears kData_Word_7eb7b8 when a1 == 0xffff and a0 == 1 (whole registers).
void Game_ClearWordOnEvent1FFFF_7eb7b8(int64_t a0, int64_t a1)
{
    recordWordInit(kAddr_Game_ClearWordOnEvent1FFFF_7eb7b8, a1, kData_Word_7eb7b8);
    if (a1 == 0xffff && a0 == 1)
        at<uint32_t>(kData_Word_7eb7b8) = 0;
}
GA2_END_DISC_NS

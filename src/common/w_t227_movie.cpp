// t227: the movie (PSS) stream block: opening a movie by disc sector or by path with retries, the per-frame pump and the
// shutdown. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t227.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // eigou-1 has one more word before the source object and the word behind it.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kShift227 = 4u;
#else
    constexpr uint32_t kShift227 = 0u;
#endif
    int64_t sx227m(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }
    gptr<void> source227() { return gptr<void>(kData_Obj_PssStream_t227 + 0x88u + kShift227); }
}

// orig zettai 0x00243cd0, mugen-1 0x0025d8d0, mugen-2 0x00245780, eigou-1 0x0026a5d8, eigou-2 0x0025e940; cluster C05021
// Pumps the movie stream while it is active: a drive error (C05114) ends it; returns 1 when C05022 (mode 0, the flags)
// reports progress, else 0. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_PumpMovie_C05021(uint32_t flags)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t block = kData_Obj_PssStream_t227;
    if (load<uint32_t>(block + 0x1b0u) == 0u)
        return 0;
    if (Game_CheckDrive_C05114(gptr<int32_t>(source227().addr)) != 0)
    {
        store<uint32_t>(block + 0x1b0u, 0u);
        return 0;
    }
    return Game_PumpPssStream_C05022(0u, flags) != 0 ? 1 : 0;
}

// orig zettai 0x00243ae8, mugen-1 0x0025d6e8, mugen-2 0x00245598, eigou-1 0x0026a3f0, eigou-2 0x0025e758; cluster C05017
// Prepares the movie of `input`, then opens the sectors {lbn, value} up to 100 times; a failed try closes the source.
// Returns 1 after starting the streams, else 0 (after the empty routine C05248). a3 is passed on to C05014 (which does
// not read it). Frame 0x30: s0..s4 +0..0x20, ra +0x28.
int32_t Game_OpenMovieBySector_C05017(uint32_t lbn, uint32_t value, int32_t input, uint64_t unusedA3)
{
    (void)unusedA3;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    (void)Game_PrepareMovie_C05014(input);
    const gptr<void> source = source227();
    for (int32_t tries = 0;;)
    {
        if (Sce_CdStreamStart_C05110(source, lbn, value) != 0)
        {
            (void)Common_StartMovieStreams_C05015();
            return 1;
        }
        (void)Game_CloseSoundSource_C05113(source);
        if (++tries == 100)
            break;
    }
    (void)ReturnConstant_C05248();
    return 0;
}

// orig zettai 0x00243a48, mugen-1 0x0025d648, mugen-2 0x002454f8, eigou-1 0x0026a350, eigou-2 0x0025e6b8; cluster C05016
// As C05017, but the movie is a file: the source is opened by path (C05109). a2 is passed on to C05014 (which does not
// read it). Frame 0x30: s0..s3 +0..0x18, ra +0x20.
int32_t Game_OpenMovieByPath_C05016(gptr<const char> path, int32_t input, uint64_t unusedA2)
{
    (void)unusedA2;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    (void)Game_PrepareMovie_C05014(input);
    const gptr<void> source = source227();
    for (int32_t tries = 0;;)
    {
        if (Common_OpenStreamFile_C05109(source, path) != 0)
        {
            (void)Common_StartMovieStreams_C05015();
            return 1;
        }
        (void)Game_CloseSoundSource_C05113(source);
        if (++tries == 100)
            break;
    }
    (void)ReturnConstant_C05248();
    return 0;
}

// orig zettai 0x00244588, mugen-1 0x0025e188, mugen-2 0x00246038, eigou-1 0x0026ae90, eigou-2 0x0025f1f8; cluster C05031
// Shuts the movie stream down. Mode 1: waits (at most 300 polls) for the pad ring, resets the sound stream and its voice
// words, stops the IPU stream and closes the source. Mode 2: ends the IPU transfer and clears its DMA registers. Then
// clears +0x1a8 and deletes the semaphore. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
void Game_ShutdownMovie_C05031()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t block = kData_Obj_PssStream_t227;
    const uint32_t mode = load<uint32_t>(block);
    if (mode == 1u)
    {
        for (int32_t polls = 0; polls < 300; ++polls)
        {
            if (Common_PadRing_C05104(gptr<void>(block + 0xc0u)) != 0)
                break;
        }
        const uint32_t sound = block + 0x118u;
        if (load<uint32_t>(block + 0x19cu) != 0u)
        {
            (void)Game_SoundStreamReset_C05065(gptr<void>(sound));
            (void)Game_ApplySpuVoiceWords_C05074(gptr<const void>(sound));
            if (load<uint32_t>(block + 0x198u) == 2u)
                (void)sceSdRemote(1u, 0x8010u, static_cast<uint32_t>(load<uint16_t>(block + 0x11cu)) | 0x800u,
                                  static_cast<uint64_t>(sx227m(load<uint32_t>(kData_Word_MovieSdArgument_t227))),
                                  w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
        }
        (void)ReturnImmediately_C05092();
        (void)Game_ShutdownIpuStreamDone_C05101(gptr<void>(block + 0xc0u));
        if (load<uint32_t>(block + 0x19cu) != 0u)
            (void)Game_SoundStreamFree_C05061(gptr<void>(sound));
        (void)Game_CloseSoundSource_C05113(source227());
        store<uint32_t>(block + 0x1b0u, 0u);
        store<uint32_t>(block + 0x198u, 0u);
    }
    else if (mode == 2u)
    {
        (void)Dma_WriteToIpuChcr(5u);
        store<uint32_t>(0x1000b420u, 0u);
        store<uint32_t>(0x1000b410u, 0u);
        store<uint32_t>(0x1000b430u, 0u);
    }
    store<uint32_t>(block + 0x1a8u, 0u);
    (void)ReturnConstant_C05248();
    const uint32_t semaphore = load<uint32_t>(kData_Word_MovieSema_t227);
    if (static_cast<int32_t>(semaphore) >= 0)
    {
        (void)DeleteSema(static_cast<uint64_t>(sx227m(semaphore)));
        store<uint32_t>(kData_Word_MovieSema_t227, 0xffffffffu);
    }
}
GA2_END_DISC_NS

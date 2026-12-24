// t235: small routines of the sound, movie and runtime code. Names are descriptive: owner and symbols are unknown.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t114.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t235.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx235(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void saveFloat235(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

    // The frame of a thunk: ra stored and reloaded before the tail jump.
    void thunkFrame235()
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }

    // The movie source object, as in w_t227_movie.cpp: eigou-1 has one more word before it.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSourceShift235 = 4u;
#else
    constexpr uint32_t kSourceShift235 = 0u;
#endif
}

// orig zettai 0x002076b8, mugen-1 0x00220eb0, mugen-2 0x00209168, eigou-1 0x0022dbb0, eigou-2 0x00221f20; cluster C04211
// A damped sine: 0 for time <= 0 or time >= duration. Frame 0x30: ra +0, f20 +8, f21 +0x10, f22 +0x18, f23 +0x20.
float Common_DampedSine_C04211(float amplitude, float frequency, float power, float duration, float time)
{
    ::ga2::GuestFrame frame(0x30u);
    saveFloat235(frame, 0x10u, 21u);
    saveFloat235(frame, 0x20u, 23u);
    saveFloat235(frame, 0x18u, 22u);
    w114::save(frame, 0x0u, w114::kRa);
    saveFloat235(frame, 0x8u, 20u);
    if (time <= 0.0f || duration <= time)
        return 0.0f;
    const float left = ::ga2::fdivS(duration - time, duration);
    const float envelope = Libc_PowfTail_C05486(left, power);
    const float wave = Axl_Sin(frequency * time);
    return wave * amplitude * envelope;
}

// orig zettai 0x00216820, mugen-1 0x00230050, mugen-2 0x002182d0, eigou-1 0x0023cd50, eigou-2 0x002310c0; cluster C04389
// Frame 0x10: ra +0. The unreferenced routine behind it in the cluster (+0x18, a sender of sound command 0x27) is not
// written.
void Game_UnpackFrameBlockTail_C04389()
{
    thunkFrame235();
    Game_UnpackFrameBlock_C04239();
}

// orig zettai 0x002168e8, mugen-1 0x00230118, mugen-2 0x00218398, eigou-1 0x0023ce18, eigou-2 0x00231188; cluster C04391
// Frame 0x10: ra +0. The unreferenced routine behind it in the cluster (+0x18, a voice bit mask setter) is not written.
int64_t Game_SoundCommand9Tail_C04391(int64_t value0, uint64_t value1)
{
    thunkFrame235();
    return Game_SoundCommand9_C04231(value0, value1);
}

// orig zettai 0x00217168, mugen-1 0x00230998, mugen-2 0x00218c18, eigou-1 0x0023d698, eigou-2 0x00231a08; cluster C04401
// Under the sound lock: with no block list, two diagnostics and -1. Otherwise calls C04290 with the key word of the
// record the list's word +8 names (20 byte records, read again every time) once per used record; returns 0.
// Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
int32_t Game_SoundReleaseAllBlocks_C04401()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    (void)C04410();
    const uint32_t list = load<uint32_t>(kData_Ptr_SoundList_t165);
    int32_t result = 0;
    if (list == 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_SoundNoListA_t235), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_SoundNoListB_t165), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        result = -1;
    }
    else
    {
        const uint32_t record = list + load<uint32_t>(list + 8u) * 20u;
        if (load<uint16_t>(kData_Half_SoundListCount_t165) != 0u)
        {
            int32_t done = 0;
            do
            {
                (void)C04290(sx235(load<uint32_t>(record)));
                ++done;
            } while (done < static_cast<int32_t>(load<uint16_t>(kData_Half_SoundListCount_t165)));
        }
    }
    const uint32_t pc = ::ga2::g_env.ctx->pc;
    (void)C04409();
    ::ga2::g_env.ctx->pc = pc;
    return result;
}

// orig zettai 0x00243b98, mugen-1 0x0025d798, mugen-2 0x00245648, eigou-1 0x0026a4a0, eigou-2 0x0025e808; cluster C05018
// As C05016 (w_t227_movie.cpp), with the file opened at `offset` with `mode`: prepares the movie of `input`, tries the
// open up to 100 times, closing the source after each failure. Returns 1 after starting the streams, else 0 (after the
// empty routine C05248). Frame 0x40: s0..s5 +0..0x28, ra +0x30.
int32_t Game_OpenMovieByPathAt_C05018(gptr<const char> path, int32_t offset, uint32_t mode, int32_t input)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, w114::kRa);
    (void)Game_PrepareMovie_C05014(input);
    const gptr<void> source(kData_Obj_PssStream_t227 + 0x88u + kSourceShift235);
    for (int32_t tries = 0;;)
    {
        if (Sce_StreamFileOpen_C05111(source, path, offset, mode) != 0)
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

// orig zettai 0x00243cb8, mugen-1 0x0025d8b8, mugen-2 0x00245768, eigou-1 0x0026a5c0, eigou-2 0x0025e928; cluster C05020
// Frame 0x10: ra +0.
int32_t Game_PumpMovieMode3_C05020()
{
    thunkFrame235();
    return Game_PumpMovie_C05021(3u);
}

// orig zettai 0x0025a8a8, mugen-1 0x002744a8, mugen-2 0x0025c358, eigou-1 0x00281228, eigou-2 0x00275518; cluster C05371
// Writes back the 0x1000 byte staging buffer. Kind 1 (whole register) stores what mceExtractSliceData returns in the
// slice's word +4; kind 2 copies +0xc bytes of the buffer to the running destination, cached and then uncached, and
// advances it; kind 2 and other kinds clear word +4. Returns the slice. Frame 0x50: s0 +0, s1 +0x10, s2 +0x20, s3 +0x30,
// ra +0x40.
gptr<void> Common_StoreSliceData_C05371(uint64_t kind, gptr<void> slice)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x40u, w114::kRa);
    const gptr<void> buffer(kData_Buf_SliceData_t235);
    Sce_SifWriteBackDCache(buffer, 0x1000);
    uint32_t stored = 0u;
    if (kind == 1u)
        stored = static_cast<uint32_t>(mceExtractSliceData(slice));
    else if (kind == 2u)
    {
        const uint32_t size = load<uint32_t>(slice.addr + 0xcu);
        (void)Libc_memcpy(gptr<void>(load<uint32_t>(kData_Word_MceSliceDestination_t176)), gptr<const void>(buffer.addr), size);
        const uint32_t to = load<uint32_t>(kData_Word_MceSliceDestination_t176) | 0x20000000u;
        const uint32_t again = load<uint32_t>(slice.addr + 0xcu);
        (void)Libc_memcpy(gptr<void>(to), gptr<const void>(buffer.addr), again);
        const uint32_t at = load<uint32_t>(kData_Word_MceSliceDestination_t176);
        store<uint32_t>(kData_Word_MceSliceDestination_t176, at + load<uint32_t>(slice.addr + 0xcu));
    }
    store<uint32_t>(slice.addr + 4u, stored);
    return slice;
}

// orig zettai 0x0025fb80, mugen-1 0x0027b6e8, mugen-2 0x00261630, eigou-1 0x00288468, eigou-2 0x0027c758; cluster C05510
// The runtime's static destructor pass: calls every function of the list the cursor walks (a0 = the list entry), then,
// once only, deregisters the program's unwind frame info (tail call). Frame 0x10: s0 +0, ra +8.
void Libc_RunStaticDestructors_C05510()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kRa);
        while (load<uint32_t>(load<uint32_t>(kData_Ptr_StaticDtorCursor_t235)) != 0u)
        {
            const uint32_t entry = load<uint32_t>(kData_Ptr_StaticDtorCursor_t235);
            store<uint32_t>(kData_Ptr_StaticDtorCursor_t235, entry + 4u);
            ::ga2::call<void(uint32_t)>(load<uint32_t>(entry), entry);
        }
        if (load<uint32_t>(kData_Word_StaticDtorsDone_t235) != 0u)
            return;
        store<uint32_t>(kData_Word_StaticDtorsDone_t235, 1u);
    }
    (void)__deregister_frame_info(sx235(kData_Data_2d6850_t114));
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x0029f738, eigou-1 0x002ac4b8, eigou-2 0x002a07b8; cluster C06185
// Draws `atomic` with alpha test (method 2, reference 0x80) and a source/destination blend, then
// restores the test (method 4) and ALPHA preset 0; a non-zero second argument (whole register) sets PABE (GS register
// 0x4a) around it. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Game_DrawAtomicAlphaTested_C06185(uint64_t atomic, uint64_t perPixelAlpha)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    if (perPixelAlpha != 0u)
        (void)Gs_WriteRegister(0x4au, 1u);
    (void)Gs_SetAlphaTest(0u, 1u, 2u, 0x80u, 0u);
    (void)Gs_SetAlphaBlend(0u, 0u, 1u, 2u, 1u, 0x80u);
    (void)AxlAtomicRender(atomic);
    (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    if (perPixelAlpha != 0u)
        (void)Gs_WriteRegister(0x4au, 0u);
}
#endif
GA2_END_DISC_NS

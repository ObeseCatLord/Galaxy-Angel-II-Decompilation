// t200: closes a handle of the Ms library (stops or releases whatever the handle's table entry is doing).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t200.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    inline uint64_t word200(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    inline void print200(uint32_t format, uint64_t argument)
    {
        (void)Libc_printf(gptr<const char>(format), argument, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f);
    }
    // The entry's handle word (+0x84) with its generation (upper half) advanced: after 0xFFFF comes 1.
    inline void nextGeneration200(uint32_t entry)
    {
        const uint32_t handle = ::ga2::load<uint32_t>(entry + 0x84u);
        const uint32_t generation = handle >> 16;
        const uint32_t next = generation != 0xffffu ? generation + 1u : 1u;
        ::ga2::store<uint32_t>(entry + 0x84u, (next << 16) | (handle & 0xffffu));
    }
}

// orig zettai 0x218c40, mugen-1 0x232470, mugen-2 0x21a6f0, eigou-1 0x23f170, eigou-2 0x2334e0; cluster C04423
// The handle's low half indexes the 0xB8-byte entries (table at state +0x1A8, count at +0x1AC); the entry counts when
// its +0x84 word, sign-extended, is the whole handle. Its state (+0x80) picks what is stopped; the state is cleared and
// the generation advanced. Returns 1, or 0 for state 4 (the pending file read is aborted), an unknown handle and an
// entry in no known state (both with two diagnostics). State 2 asserts when another entry is the open one (+0x1CC).
int32_t AxlMsFileClose(uint64_t handle)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t state = kData_MsState_t200;
    const uint32_t index = static_cast<uint32_t>(handle) & 0xffffu;
    uint32_t entry = 0u;
    if (static_cast<int32_t>(index) < ::ga2::load<int32_t>(state + 0x1acu))
    {
        const uint32_t candidate = index * 0xb8u + ::ga2::load<uint32_t>(state + 0x1a8u);
        if (word200(::ga2::load<uint32_t>(candidate + 0x84u)) == handle)
            entry = candidate;
    }
    if (entry == 0u)
    {
        print200(kData_Str_MsErrorFormat_t200, word200(kData_Str_MsCloseName_t200));
        print200(kData_Str_MsNoHandle_t200, handle);
        return 0;
    }
    const uint32_t mode = ::ga2::load<uint32_t>(entry + 0x80u);
    if (mode == 3u)
    {
        (void)Game_SoundCommand20_C04316(
            static_cast<uint32_t>(::ga2::load<uint16_t>(entry + 0x84u)) | 0x10000000u);
        ::ga2::store<uint32_t>(entry + 0x80u, 0u);
        nextGeneration200(entry);
        return 1;
    }
    if (mode == 2u)
    {
        if (::ga2::load<uint32_t>(state + 0x1ccu) != index)
            trap::assertionFailed({kData_Str_MsAssertFormat_t200, kData_Str_MsAssertFile_t200, 0x614u,
                                   kData_Str_MsCloseName_t200, kData_Str_MsCloseExpr_t200},
                                  kAddr_AxlMsFileClose + 0x10cu);
        ::ga2::store<uint32_t>(state + 0x1ccu, 0xffffffffu);
        ::ga2::store<uint32_t>(entry + 0x80u, 0u);
        nextGeneration200(entry);
        return 1;
    }
    if (mode == 1u)
    {
        ::ga2::store<uint32_t>(entry + 0x80u, 0u);
        nextGeneration200(entry);
        return 1;
    }
    if (mode == 4u)
    {
        (void)Game_SoundAbortFileRead_C04441(handle);
        ::ga2::store<uint32_t>(entry + 0x80u, 0u);
        nextGeneration200(entry);
        return 0;
    }
    print200(kData_Str_MsErrorFormat_t200, word200(kData_Str_MsCloseName_t200));
    print200(kData_Str_MsNotOpened_t200, handle);
    return 0;
}

GA2_END_DISC_NS

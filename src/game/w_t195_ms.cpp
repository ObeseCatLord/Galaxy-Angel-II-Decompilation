// t195: the start of a sound stream slot and of its playback request. The names are descriptive (no symbols). The state
// block is at kData_State_Ms: two 64-bit occupancy masks (+0 streams, +8 SPU channels), their counts (+0x10, +0x14), the
// SPU ring (+0x18, +0x1c end; +0x20 next offset; +0x24.. offsets and +0xe4.. sizes per channel) and the request table.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "runtime/ga2_abi.h"
#include "ga2/data_addr_wave_t195.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // Preserve the incoming saved registers while exposing the live values to nested guest frames.
    struct Saved195
    {
        uint64_t saved[6];
        static unsigned reg(unsigned i) { return i == 5u ? 31u : 16u + i; }
        Saved195() { for (unsigned i = 0; i < 6u; ++i) saved[i] = w114::reg(reg(i)); }
        ~Saved195() { for (unsigned i = 0; i < 6u; ++i) set(reg(i), saved[i]); }
        static void set(unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], v); }
    };
    constexpr uint32_t kOpenSizeReturn195[]{0x218300u, 0x231b30u, 0x219db0u, 0x23e830u, 0x232ba0u};
    constexpr uint32_t kOpenDReturnNegative195[]{0x2182e0u, 0x231b10u, 0x219d90u, 0x23e810u, 0x232b80u};
    constexpr uint32_t kOpenDReturn195[]{0x2182f4u, 0x231b24u, 0x219da4u, 0x23e824u, 0x232b94u};
    uint64_t sx195m(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print195m(uint32_t format, uint64_t arg = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), arg, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
}

// orig zettai 0x002180a0, mugen-1 0x002318d0, mugen-2 0x00219b50, eigou-1 0x0023e5d0, eigou-2 0x00232940; cluster C04417
// descriptive name: takes a free stream slot and, for `size` != 0 (whole register), an SPU channel with `size` bytes of the
// ring, fills `out` (slot, value, channel, offset, size) and sends the two sound commands. 0 (with out +0 and +8 = -1) when
// no slot or channel is free or the ring is too small. With size 0 the offset word is what the stack held. Frame 0x40:
// channel at +0, offset at +4.
int32_t Game_OpenStreamSlot_C04417(gptr<void> out, uint32_t value, uint64_t size)
{
    Saved195 saved;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x38u, w114::kRa);
    Saved195::set(16, sx195m(out.addr));
    Saved195::set(17, size);
    Saved195::set(19, sx195m(value));
    Saved195::set(20, (kData_State_Ms_t195 + 0x8000u) & 0xffff0000u);
    const uint32_t state = kData_State_Ms_t195, sp = frame.addr();
    int32_t slot = -1;
    {
        const int32_t count = load<int32_t>(state + 0x10u);
        if (count > 0)
        {
            const uint64_t mask = load<uint64_t>(state);
            for (int32_t i = 0; i < count; ++i)
                if (((mask >> (static_cast<uint32_t>(i) & 63u)) & 1u) == 0u)
                {
                    slot = i;
                    store<uint64_t>(state, mask | (uint64_t{1} << (static_cast<uint32_t>(i) & 63u)));
                    break;
                }
        }
    }
    store<int32_t>(sp, -1);
    const uint32_t bytes = static_cast<uint32_t>(size);
    if (size != 0u)
    {
        const uint32_t next = load<uint32_t>(state + 0x20u);
        const uint32_t end = load<uint32_t>(state + 0x18u) + load<uint32_t>(state + 0x1cu);
        if (sx195m(end) < sx195m(next + bytes + 0x40u))
        {
            print195m(kData_Str_MsError_t195);
            print195m(kData_Str_MsNoSpu_t195);
        }
        else
        {
            const int32_t count = load<int32_t>(state + 0x14u);
            int32_t channel = -1;
            uint64_t mask = 0u;
            if (count > 0)
            {
                mask = load<uint64_t>(state + 8u);
                for (int32_t j = 0; j < count; ++j)
                    if (((mask >> (static_cast<uint32_t>(j) & 63u)) & 1u) == 0u)
                    {
                        channel = j;
                        break;
                    }
            }
            if (channel >= 0)
            {
                const uint32_t at = state + 4u + (static_cast<uint32_t>(channel) << 2u);
                store<uint32_t>(at + 0x20u, next);
                store<uint32_t>(at + 0xe0u, bytes);
                store<uint64_t>(state + 8u, mask | (uint64_t{1} << (static_cast<uint32_t>(channel) & 63u)));
                const uint32_t offset = load<uint32_t>(state + 0x20u);
                store<int32_t>(sp, channel);
                store<uint32_t>(sp + 4u, offset);
                store<uint32_t>(state + 0x20u, offset + bytes + 0x40u);
            }
            else
            {
                print195m(kData_Str_MsError_t195);
                print195m(kData_Str_MsNoSpuChannel_t195);
            }
        }
    }

    bool failed = false;
    if (slot < 0)
    {
        print195m(kData_Str_MsErrorFn_t195, sx195m(kData_Str_MsOpenName_t195));
        print195m(kData_Str_MsNoStream_t195);
        failed = true;
    }
    else if (size != 0u && load<int32_t>(sp) < 0)
    {
        if (slot < load<int32_t>(state + 0x10u))
            store<uint64_t>(state, load<uint64_t>(state) & ~(uint64_t{1} << (static_cast<uint32_t>(slot) & 63u)));
        failed = true;
    }
    const uint32_t object = out.addr;
    if (failed)
    {
        const int32_t channel = load<int32_t>(sp);
        if (channel >= 0)
            Axl_ReleaseMsSlot_C04414(static_cast<int64_t>(channel));
        store<int32_t>(object + 8u, -1);
        store<int32_t>(object, -1);
        return 0;
    }
    const int32_t channel = load<int32_t>(sp);
    const int32_t offset = load<int32_t>(sp + 4u);
    store<uint32_t>(object + 0x10u, bytes);
    store<int32_t>(object, slot);
    store<uint32_t>(object + 4u, value);
    store<int32_t>(object + 8u, channel);
    store<int32_t>(object + 0xcu, offset);
    store<uint32_t>(object + 0x14u, 0u);
    Saved195::set(18, sx195m(static_cast<uint32_t>(slot)));
    if (channel < 0)
    {
        Saved195::set(31, kOpenDReturn195[GA2_DISC]);
        (void)Game_SoundCommandD_C04236(slot, 1, value);
    }
    else
    {
        Saved195::set(31, kOpenDReturnNegative195[GA2_DISC]);
        (void)Game_SoundCommandD_C04236(slot, offset, value);
        Saved195::set(31, kOpenSizeReturn195[GA2_DISC]);
        (void)C04238(slot, sx195m(load<uint32_t>(object + 0x10u)));
    }
    return 1;
}

// orig zettai 0x00218328, mugen-1 0x00231b58, mugen-2 0x00219dd8, eigou-1 0x0023e858, eigou-2 0x00232bc8; cluster C04418
// descriptive name: starts the request of the current entry (0xb8 bytes each) of the table: copies the 24 byte request to
// +0x88; a request without data only sets the entry's state to 1 (returns 0). Else sends the sound command, the file's
// host path when the entry has no word at +0xa4, sets the state 3 and records the start time. Frame 0x130: the path at +0.
int32_t Game_StartStreamRequest_C04418(gptr<const void> request)
{
    ::ga2::GuestFrame frame(0x130u);
    w114::save(frame, 0x118u, w114::kS3);
    w114::save(frame, 0x110u, w114::kS2);
    w114::save(frame, 0x100u, w114::kS0);
    w114::save(frame, 0x108u, w114::kS1);
    w114::save(frame, 0x120u, w114::kRa);
    const uint32_t state = kData_State_Ms_t195, from = request.addr;
    const uint32_t entry = load<uint32_t>(state + 0x1a8u) + load<uint32_t>(state + 0x1ccu) * 0xb8u;
    {
        uint64_t q[3];
        for (uint32_t i = 0; i < 3u; ++i)
            q[i] = load<uint64_t>(from + 8u * i);
        for (uint32_t i = 0; i < 3u; ++i)
            store<uint64_t>(entry + 0x88u + 8u * i, q[i]);
    }
    const uint32_t data = load<uint32_t>(from + 4u);
    if (data == 0u)
    {
        store<uint32_t>(entry + 0x80u, 1u);
        return 0;
    }
    const uint32_t id = static_cast<uint32_t>(load<uint16_t>(entry + 0x84u)) | 0x10000000u;
    const uint32_t level = load<uint32_t>(from + 8u);
    (void)Game_SoundCommand1E_C04247(id, load<uint32_t>(from), data, level, 0u);
    if (load<uint32_t>(entry + 0xa4u) == 0u)
    {
        (void)Axl_BuildHostPath_C04820(gptr<void>(frame.addr()), gptr<const char>(entry), 0x100u);
        (void)C04249(id, gptr<const char>(frame.addr()));
    }
    store<uint32_t>(entry + 0x80u, 3u);
    const gptr<void> timer = Axl_GetStateMember98OrNull();
    if (timer.addr != 0u)
    {
        const uint64_t ticks = Timer_ReadTicks(timer);
        const uint64_t base = load<uint64_t>(state + 0x1e0u);
        const uint64_t elapsed = ticks - base;
        const uint32_t mode = Axl_GetLow2BitsOfIndirectWord(timer);
        store<float>(entry + 0xb0u, Timer_ConvertTicksFolded(elapsed, sx195m(mode)));
    }
    return 1;
}
GA2_END_DISC_NS

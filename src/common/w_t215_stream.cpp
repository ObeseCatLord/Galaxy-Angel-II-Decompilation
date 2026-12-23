// t215: one step of the movie's PSS stream: reading file data into the ring and handing the demultiplexer what the
// ring holds. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t215.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx215p(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00243d48, mugen-1 0x0025d948, mugen-2 0x002457f8, eigou-1 0x0026a650, eigou-2 0x0025e9b8; cluster C05022
// Flag bit 0: while bytes remain (+0x190) and the ring (+0x84, eigou-1 +0x88) has a free span of at least the chunk
// size (+0x1b8), read one chunk from the file object (+0x88, eigou-1 +0x8c); -1 clears +0x1b0 and returns 0; a failed
// disc check returns 0; else advance the ring and count the bytes off. Flag bit 1: pass the ring's filled part to the
// MPEG demultiplexer (+8), consume what it took and count it off +0x194. Returns 1 then. `mode` goes to the read.
// Frame 0x40: the two out words +0 and +4, s0 +0x10, s1 +0x18, s2 +0x20, s3 +0x28, ra +0x30.
int32_t Game_PumpPssStream_C05022(uint64_t mode, uint32_t flags)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kRing = 0x88u, kFileObject = 0x8cu;
#else
    constexpr uint32_t kRing = 0x84u, kFileObject = 0x88u;
#endif
    const uint32_t base = kData_Obj_PssStream_t215;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t sp = frame.addr();
    if ((flags & 1u) != 0u)
    {
        const uint32_t space = static_cast<uint32_t>(
            Axl_GetSpanLengthAndStart(gptr<void>(load<uint32_t>(base + kRing)), gptr<uint32_t>(sp)));
        if (load<int32_t>(base + 0x190u) > 0)
        {
            const uint32_t chunk = load<uint32_t>(base + 0x1b8u);
            if (!(space < chunk))
            {
                const gptr<void> file(base + kFileObject);
                const int32_t got = Sce_StreamFileRead_C05116(file, gptr<void>(load<uint32_t>(sp)),
                                                              static_cast<int64_t>(sx215p(chunk)), mode);
                if (got == -1)
                {
                    store<uint32_t>(base + 0x1b0u, 0u);
                    return 0;
                }
                if (Game_IsCdCheckPassed_C05115(gptr<const int32_t>(file.addr)) == 0)
                    return 0;
                Common_RingAdvance(gptr<void>(load<uint32_t>(base + kRing)), got);
                store<uint32_t>(base + 0x190u, load<uint32_t>(base + 0x190u) - static_cast<uint32_t>(got));
            }
        }
    }
    if ((flags & 2u) != 0u)
    {
        const int32_t filled =
            Common_RingTailAddress(gptr<void>(load<uint32_t>(base + kRing)), gptr<int32_t>(sp + 4u));
        if (filled > 0)
        {
            const uint32_t ring = load<uint32_t>(base + kRing);
            const uint32_t data = load<uint32_t>(sp + 4u);
            const uint32_t ringBytes = load<uint32_t>(ring + 0xcu);
            const uint32_t ringStart = load<uint32_t>(ring);
            const int32_t taken = sceMpegDemuxPssRing(sx215p(base + 8u), gptr<void>(data), filled,
                                                      gptr<void>(ringStart), static_cast<int32_t>(ringBytes));
            (void)Axl_ConsumeFromSpan(gptr<void>(load<uint32_t>(base + kRing)), taken);
            store<uint32_t>(base + 0x194u, load<uint32_t>(base + 0x194u) - static_cast<uint32_t>(taken));
        }
    }
    return 1;
}
GA2_END_DISC_NS

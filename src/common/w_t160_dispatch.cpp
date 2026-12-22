// Wave t160, common: the handler dispatch over the chained hash table (C04490). Descriptive name, no symbol.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0021c758, mugen-1 0x00236150, mugen-2 0x0021e208, eigou-1 0x00242e50, eigou-2 0x002371c0; cluster C04490
// Looks key up in the table at self+0x68. Found: records key, count and the stack top (+0xc) - 4*count in +0x5c..+0x64 and
// calls handler(self, self->flags & 2, key, count, top, &word, handler data); flag 2 turns a result of 1 into 0. The result
// picks what is stored (jump tables; the same targets on every disc): 0/2/3/4 end the call record (+0x5c = -1, +0x24 = the
// handler's word, +0x64 = 0), 5 sets flag 4, 3 also clears +0x30. Results 0/2/4 (and a missing key, which is 0) pop count
// words from +0xc; 4, or a pop past the frame at header + 4*s16(header+0x2a) + 0x30, gives 0. *outResult receives the result
// when outResult is not 0. The empty count-down loop of the missing key arm has no effect and is not written.
// Frame 0x60: word +0, table value +4, frame start +8, s0..s7 +0x10..+0x48, fp +0x50, ra +0x58.
int32_t Common_DispatchHandler_C04490(::ga2::gptr<void> self, uint64_t key, uint64_t count, uint64_t outResult)
{
    using ::ga2::load;
    using ::ga2::store;
    const auto sx = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
    ::ga2::GuestFrame frame(0x60u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;
    const uint32_t bytes = static_cast<uint32_t>(count) << 2;
    const uint32_t header = load<uint32_t>(object + 0x1Cu);
    const uint32_t top = load<uint32_t>(object + 0xCu);
    const int32_t slot = load<int16_t>(header + 0x2Au);
    const uint32_t flags = load<uint32_t>(object);
    const uint32_t table = load<uint32_t>(object + 0x68u);
    const uint32_t popped = top - bytes;
    const uint32_t mode = flags & 2u;
    store<uint32_t>(sp + 8u, header + (static_cast<uint32_t>(slot) << 2) + 0x30u);

    uint64_t result = 0u;
    int32_t status = 1;
    if (Common_HashTableFind_C04470(::ga2::gptr<void>(table), key, sp + 4u) != 0u)
    {
        store<uint32_t>(sp, 0u);
        store<uint32_t>(object + 0x5Cu, static_cast<uint32_t>(key));
        const uint32_t handler = load<uint32_t>(sp + 4u);
        store<uint32_t>(object + 0x60u, static_cast<uint32_t>(count));
        store<uint32_t>(object + 0x64u, popped);
        const uint64_t data = sx(load<uint32_t>(handler + 4u));
        const uint32_t function = load<uint32_t>(handler);
        result = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
            function, sx(object), static_cast<uint64_t>(mode), key, count, sx(popped), sx(sp), data);
        const uint32_t after = load<uint32_t>(object);
        if ((after & 2u) != 0u && result == 1u)
            result = 0u;
        if (result == 0u || result == 2u || result == 3u || result == 4u)
        {
            const uint32_t word = load<uint32_t>(sp);
            store<uint32_t>(object + 0x5Cu, 0xFFFFFFFFu);
            store<uint32_t>(object + 0x24u, word);
            store<uint32_t>(object + 0x64u, 0u);
        }
        else if (result == 5u)
            store<uint32_t>(object, after | 4u);
        if (result == 3u)
            store<uint32_t>(object + 0x30u, 0u);
    }
    else
        store<uint32_t>(object + 0x24u, 0u);

    if (result == 0u || result == 2u || result == 4u)
    {
        if (result == 4u)
            status = 0;
        const uint32_t current = load<uint32_t>(object + 0xCu);
        const uint32_t start = load<uint32_t>(sp + 8u);
        store<uint32_t>(object + 0xCu, current - bytes);
        if (top < start + bytes)
            status = 0;
    }
    if (outResult != 0u)
        store<uint32_t>(static_cast<uint32_t>(outResult), static_cast<uint32_t>(result));
    return status;
}

GA2_END_DISC_NS

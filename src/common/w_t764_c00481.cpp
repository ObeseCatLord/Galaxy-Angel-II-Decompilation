// orig zettai 0x0011a4e0, mugen-1 0x0011a638, mugen-2 0x0011a560,
// eigou-1 0x0011a638, eigou-2 0x0011a638; cluster C00481.
// Movie/sequence worker: sleep until requested, alternate indexed source buffers, and exit on stop or failed processing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS


namespace
{
    struct WorkerGlobals764
    {
        uint32_t stop;
        uint32_t current;
        uint32_t state;
        uint32_t completed;
    };

    constexpr WorkerGlobals764 kWorker764[5] = {
        {0x002b6684u, 0x002b6670u, 0x002b667cu, 0x002b6678u},
        {0x002d2b84u, 0x002d2b70u, 0x002d2b7cu, 0x002d2b78u},
        {0x002b8184u, 0x002b8170u, 0x002b817cu, 0x002b8178u},
        {0x002e0c04u, 0x002e0bf0u, 0x002e0bfcu, 0x002e0bf8u},
        {0x002d3c04u, 0x002d3bf0u, 0x002d3bfcu, 0x002d3bf8u},
    };
}

void C00481()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);

    const auto &g = kWorker764[GA2_DISC];
    for (;;)
    {
        (void)SleepThread();
        if (::ga2::load<uint32_t>(g.stop) != 0u)
        {
            ExitThread();
            return;
        }
        if (::ga2::load<uint32_t>(g.state) != 2u)
            continue;

        ::ga2::store<uint32_t>(g.state, 3u);
        const uint32_t next = (::ga2::load<uint32_t>(g.current) + 1u) & 1u;
        Common_SetIndexedAddrA(static_cast<int64_t>(next));
        if (C05025() == 0)
        {
            ::ga2::store<uint32_t>(g.state, 4u);
            ExitThread();
            return;
        }

        ::ga2::store<uint32_t>(g.current, next);
        ::ga2::store<uint32_t>(g.completed, ::ga2::load<uint32_t>(g.completed) + 1u);
        ::ga2::store<uint32_t>(g.state, 1u);
    }
}

GA2_END_DISC_NS

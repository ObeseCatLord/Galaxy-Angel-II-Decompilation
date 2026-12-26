#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

constexpr uint32_t kAfterC00536[5] = {0x0011e914u, 0x0011eb2cu, 0x0011e994u, 0x0011eb2cu, 0x0011eb2cu};
constexpr uint32_t kAfterCgStart[5] = {0x0011e9b4u, 0x0011ebccu, 0x0011ea34u, 0x0011ebccu, 0x0011ebccu};

inline void setRa(uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], value);
}
}

// orig zettai 0x11e8d8, mugen-1 0x11eaf0, mugen-2 0x11e958, eigou-1 0x11eaf0, eigou-2 0x11eaf0; cluster C00539
// Create a resource node and insert it after all existing nodes with an equal key.
gptr<void> C00539(gptr<void> list, gptr<const char> path, uint64_t name, uint32_t extra, uint32_t key)
{
    const uint64_t callerRa = w114::reg(w114::kRa);
    uint32_t node = 0u;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);

        setRa(kAfterC00536[GA2_DISC]);
        node = C00536(path, name, extra, key, list.addr).addr;
        setRa(kAfterC00536[GA2_DISC]);
        if (node != 0u)
        {
            uint32_t current = load<uint32_t>(list.addr);
            store<uint32_t>(node + 0x0cu, key);
            if (current == list.addr)
            {
                store<uint32_t>(node + 0x00u, list.addr);
                store<uint32_t>(node + 0x04u, list.addr);
                store<uint32_t>(load<uint32_t>(list.addr) + 0x04u, node);
                store<uint32_t>(list.addr, node);
            }
            else
            {
                while (current != list.addr)
                {
                    const uint32_t currentKey = load<uint32_t>(current + 0x0cu);
                    if (key < currentKey)
                    {
                        const uint32_t previous = load<uint32_t>(current + 0x04u);
                        store<uint32_t>(node + 0x00u, current);
                        store<uint32_t>(node + 0x04u, previous);
                        store<uint32_t>(load<uint32_t>(current + 4u), node);
                        store<uint32_t>(current + 0x04u, node);
                        break;
                    }
                    current = load<uint32_t>(current);
                }
                if (current == list.addr)
                {
                    const uint32_t previous = load<uint32_t>(list.addr + 0x04u);
                    store<uint32_t>(node + 0x00u, list.addr);
                    store<uint32_t>(node + 0x04u, previous);
                    store<uint32_t>(load<uint32_t>(list.addr + 4u), node);
                    store<uint32_t>(list.addr + 0x04u, node);
                }
            }

            if (extra != 0u)
            {
                setRa(kAfterCgStart[GA2_DISC]);
                (void)Cg_Start(0.0f, list, gptr<void>(node), 1);
                setRa(kAfterCgStart[GA2_DISC]);
            }
        }
    }
    setRa(callerRa);
    return gptr<void>(node);
}
GA2_END_DISC_NS

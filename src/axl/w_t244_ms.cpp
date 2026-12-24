#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_n6_f.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0021a0a8, mugen-1 0x002338d8, mugen-2 0x0021bb58, eigou-1 0x002405d8, eigou-2 0x00234948; cluster C04437
// For status 2, copy either the path or the word at +0x88, followed by a zero and the word at +0x8c.
uint32_t Axl_CopyMsFileInfo_C04437(uint64_t handle, gptr<void> out)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
    if (AxlMsFileGetStatus(static_cast<uint32_t>(handle)) != 2u)
        return 0u;

    // The second lookup compares the sign-extended id against the entire incoming register.
    const uint32_t index = static_cast<uint32_t>(handle & 0xffffu);
    uint32_t entry = 0u;
    if (static_cast<int32_t>(index) < load<int32_t>(kData_MsFileBlock_7f6400 + 0x1acu))
    {
        const uint32_t p = load<uint32_t>(kData_MsFileBlock_7f6400 + 0x1a8u) + index * 0xb8u;
        if (static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(p + 0x84u))) == handle)
            entry = p;
    }
    if (load<uint32_t>(entry + 0xa4u) == 0u)
    {
        store<uint32_t>(out.addr, 1u);
        (void)Libc_strcpy(gptr<char>(out.addr + 4u), gptr<const char>(entry));
    }
    else
    {
        store<uint32_t>(out.addr, 0u);
        store<uint32_t>(out.addr + 4u, load<uint32_t>(entry + 0x88u));
    }
    store<uint32_t>(out.addr + 0x84u, 0u);
    store<uint32_t>(out.addr + 0x88u, load<uint32_t>(entry + 0x8cu));
    return 1u;
}
GA2_END_DISC_NS

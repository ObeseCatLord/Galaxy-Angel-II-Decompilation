// sceSifAddCmdHandler (SDK symbol database match, cluster C05854), wave t81.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t81.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    uint32_t currentGp() { return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::gpr128(28))); }
}

// orig zettai 0x00272630, mugen-1 0x0028e230, mugen-2 0x002740f0, eigou-1 0x0029afb0, eigou-2 0x0028f2b0; cluster C05854
// sceSifAddCmdHandler(cmd, handler, data) (SDK symbol match): sets the handler record of command `cmd` in the 12 byte entry
// table (handler +0, data +4, the caller's gp +8). A command with bit 31 set (the whole register is negative) uses the system
// table (the pointer word at base + 0xc) with the index cmd & 0x7fffffff, the others the user table (the pointer word at base +
// 0x14) with the index cmd; the entry offset is the low 32 bits of index * 12. The table pointer is read again after the
// handler and data stores, before the gp store.
void sceSifAddCmdHandler(int64_t cmd, uint32_t handler, uint32_t data)
{
    uint32_t table;
    uint32_t offset;
    if (cmd < 0)
    {
        table = kData_SifCmdTableSys_t81;
        offset = (static_cast<uint32_t>(cmd) & 0x7FFFFFFFu) * 12u;
    }
    else
    {
        table = kData_SifCmdTableUser_t81;
        offset = static_cast<uint32_t>(cmd) * 12u;
    }
    const uint32_t entry = at<uint32_t>(table) + offset;
    at<uint32_t>(entry + 4u) = data;
    at<uint32_t>(entry + 0u) = handler;
    const uint32_t gp = currentGp();
    at<uint32_t>(at<uint32_t>(table) + offset + 8u) = gp;
}
GA2_END_DISC_NS

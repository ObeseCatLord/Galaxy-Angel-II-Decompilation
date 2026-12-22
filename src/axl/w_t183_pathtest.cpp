// t183: C04821, the path utilities' self test (axl_pathutil.c): splits, disc paths and host paths of fixed strings, each
// result printed as OK or ERROR. Nothing in the program calls it. The two small character search leaves that follow it
// inside the cluster's range have no caller or pointer either and are not translated.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t183.h"
#include "ga2/ee.h"
#include "common/w_t115_vcall.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    // the cluster's strings follow each other in the same layout on all five discs; offsets from "axl_pathutil.c"
    constexpr uint32_t str(uint32_t offset) { return kData_Str_PathUtil_t183 + offset; }

    void print(uint32_t format, uint32_t line, uint32_t a, uint32_t b = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), str(0u), line, a, b, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }
    void verdict(bool ok, uint32_t line, uint32_t expression)
    {
        print(ok ? str(0x70) : str(0x98), line, expression);
    }
    void compare(uint32_t a, uint32_t b, uint32_t line)
    {
        const bool same = Libc_strcmp(gptr<const char>(a), gptr<const char>(b)) == 0;
        print(same ? str(0xb0) : str(0xc8), line, a, b);
    }
    // a zero address: that part is not wanted
    int32_t split(uint32_t path, uint32_t drive, uint32_t dir, uint32_t name, uint32_t ext, uint32_t version, int32_t size)
    {
        return Axl_SplitPathParts(gptr<const char>(path), gptr<char>(drive), gptr<char>(dir), gptr<char>(name), gptr<char>(ext),
                                  gptr<char>(version), size);
    }
    uint32_t discPath(uint32_t out, uint32_t source, int32_t size)
    {
        return Axl_BuildDiscPath(gptr<char>(out), gptr<const char>(source), size);
    }
    uint32_t hostPath(uint32_t out, uint32_t path, uint64_t size)
    {
        return Axl_BuildHostPath_C04820(gptr<void>(out), gptr<const char>(path), size);
    }

    void case0_C04821(uint32_t sp)
    {
        verdict(split(str(0x50), sp, sp + 0x80u, sp + 0x100u, sp + 0x180u, sp + 0x200u, 128) == 1u, 0x1e0u, str(0x88));
        compare(str(0x40), sp, 0x1e1u);
        compare(str(0xe0), sp + 0x80u, 0x1e2u);
        compare(str(0xe8), sp + 0x100u, 0x1e3u);
        compare(str(0xf0), sp + 0x180u, 0x1e4u);
        compare(str(0xf8), sp + 0x200u, 0x1e5u);
    }

    void case1_C04821(uint32_t sp)
    {
        verdict(split(str(0x100), sp, sp + 0x80u, sp + 0x100u, sp + 0x180u, sp + 0x200u, 128) == 1u, 0x1e9u, str(0x88));
        compare(str(0xf8), sp, 0x1eau);
        compare(str(0xe0), sp + 0x80u, 0x1ebu);
        compare(str(0xf8), sp + 0x100u, 0x1ecu);
        compare(str(0xf0), sp + 0x180u, 0x1edu);
        compare(str(0xf8), sp + 0x200u, 0x1eeu);
    }

    void case2_C04821(uint32_t sp)
    {
        verdict(split(str(0x110), sp, sp + 0x80u, sp + 0x100u, sp + 0x180u, sp + 0x200u, 128) == 1u, 0x1f2u, str(0x88));
        compare(str(0x40), sp, 0x1f3u);
        compare(str(0xf8), sp + 0x80u, 0x1f4u);
        compare(str(0xe8), sp + 0x100u, 0x1f5u);
        compare(str(0xf8), sp + 0x180u, 0x1f6u);
        compare(str(0xf8), sp + 0x200u, 0x1f7u);
    }

    void case3_C04821(uint32_t sp)
    {
        verdict(split(str(0x120), sp, sp + 0x80u, sp + 0x100u, sp + 0x180u, sp + 0x200u, 8) == 1u, 0x1fbu, str(0x88));
        compare(str(0x40), sp, 0x1fcu);
        compare(str(0xe0), sp + 0x80u, 0x1fdu);
        compare(str(0x140), sp + 0x100u, 0x1feu);
        compare(str(0x148), sp + 0x180u, 0x1ffu);
        compare(str(0xf8), sp + 0x200u, 0x200u);
    }

    void case4_C04821(uint32_t sp)
    {
        verdict(split(str(0x50), sp, sp + 0x80u, sp + 0x100u, sp + 0x180u, sp + 0x200u, 5) == 0u, 0x204u, str(0x150));
        compare(str(0x160), sp, 0x205u);
        compare(str(0x168), sp + 0x80u, 0x206u);
        compare(str(0x170), sp + 0x100u, 0x207u);
        compare(str(0xf0), sp + 0x180u, 0x208u);
        compare(str(0xf8), sp + 0x200u, 0x209u);
    }

    void case5_C04821(uint32_t sp)
    {
        verdict(split(str(0x178), sp, sp + 0x80u, sp + 0x100u, sp + 0x180u, sp + 0x200u, 128) == 1u, 0x20du, str(0x88));
        compare(str(0x40), sp, 0x20eu);
        compare(str(0x198), sp + 0x80u, 0x20fu);
        compare(str(0x1a0), sp + 0x100u, 0x210u);
        compare(str(0x1a8), sp + 0x180u, 0x211u);
        compare(str(0x1b0), sp + 0x200u, 0x212u);
    }

    void case6_C04821(uint32_t sp)
    {
        verdict(split(str(0x178), 0u, sp + 0x80u, 0u, 0u, 0u, 128) == 1u, 0x216u, str(0x88));
        compare(str(0x198), sp + 0x80u, 0x217u);
    }

    void case7_C04821(uint32_t sp)
    {
        verdict(split(str(0x178), 0u, 0u, sp + 0x100u, 0u, 0u, 128) == 1u, 0x21bu, str(0x88));
        compare(str(0x1a0), sp + 0x100u, 0x21cu);
    }

    void case8_C04821(uint32_t sp)
    {
        verdict(split(str(0x178), 0u, 0u, 0u, sp + 0x180u, 0u, 128) == 1u, 0x220u, str(0x88));
        compare(str(0x1a8), sp + 0x180u, 0x221u);
    }

    void case9_C04821(uint32_t sp)
    {
        verdict(discPath(sp + 0x210u, str(0x1b8), 128) == 1u, 0x22au, str(0x88));
        compare(sp + 0x210u, str(0x1c8), 0x22bu);
    }

    void case10_C04821(uint32_t sp)
    {
        verdict(discPath(sp + 0x210u, str(0x1c8), 128) == 1u, 0x22fu, str(0x88));
        compare(sp + 0x210u, str(0x1c8), 0x230u);
    }

    void case11_C04821(uint32_t sp)
    {
        verdict(discPath(sp + 0x210u, str(0x1e0), 128) == 1u, 0x234u, str(0x88));
        compare(sp + 0x210u, str(0x1f8), 0x235u);
    }

    void case12_C04821(uint32_t sp)
    {
        verdict(discPath(sp + 0x210u, str(0x1b8), 24) == 1u, 0x239u, str(0x88));
        compare(sp + 0x210u, str(0x1c8), 0x23au);
    }

    void case13_C04821(uint32_t sp)
    {
        verdict(discPath(sp + 0x210u, str(0x1b8), 23) == 0u, 0x23eu, str(0x150));
    }

    void case14_C04821(uint32_t sp)
    {
        verdict(hostPath(sp + 0x210u, str(0x1b8), 128) == 1u, 0x242u, str(0x88));
        compare(sp + 0x210u, str(0x210), 0x243u);
    }

    void case15_C04821(uint32_t sp)
    {
        verdict(hostPath(sp + 0x210u, str(0x1c8), 128) == 1u, 0x247u, str(0x88));
        compare(sp + 0x210u, str(0x228), 0x248u);
    }

    void case16_C04821(uint32_t sp)
    {
        verdict(hostPath(sp + 0x210u, str(0x1b8), 21) == 1u, 0x24cu, str(0x88));
        compare(sp + 0x210u, str(0x210), 0x24du);
    }

    void case17_C04821(uint32_t sp)
    {
        verdict(hostPath(sp + 0x210u, str(0x1b8), 20) == 0u, 0x251u, str(0x150));
    }
}

// orig zettai 0x00235960, mugen-1 0x0024f3c0, mugen-2 0x00237410, eigou-1 0x0025c0c0, eigou-2 0x00250430; cluster C04821
void Axl_PathUtilSelfTest_C04821()
{
    // the frame: drive, directory, name, extension, version at +0, +0x80, +0x100, +0x180, +0x200, the built path at +0x210
    ::ga2::GuestFrame frame(0x2e0u);
    const uint32_t sp = frame.addr();
    for (unsigned r = 16u; r <= 23u; ++r)
        t115::spill(frame, 0x290u + 8u * (r - 16u), r);
    t115::spill(frame, 0x2d0u, 30);
    t115::spill(frame, 0x2d8u, 31);
    case0_C04821(sp);
    case1_C04821(sp);
    case2_C04821(sp);
    case3_C04821(sp);
    case4_C04821(sp);
    case5_C04821(sp);
    case6_C04821(sp);
    case7_C04821(sp);
    case8_C04821(sp);
    case9_C04821(sp);
    case10_C04821(sp);
    case11_C04821(sp);
    case12_C04821(sp);
    case13_C04821(sp);
    case14_C04821(sp);
    case15_C04821(sp);
    case16_C04821(sp);
    case17_C04821(sp);
}
GA2_END_DISC_NS

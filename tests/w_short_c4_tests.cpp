// Synthetic memory and direct-entry state checks for the faithful Wave C4 leaf subset.
#include "ga2gen.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t self = 0x00c00000u;
        void put32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t get32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t reg(const R5900Context &c, unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n])); }
        void enter(R5900Context &c, uint32_t pc)
        {
            c = installContext();
            c.pc = pc;
            c.branch_pc = 0xdeadbeefu;
            c.in_delay_slot = false;
            ::ga2::abi::setScalarReg(c.r[31], 0x00123450u);
        }

        void controllerMaskQueries()
        {
            installArena();
            R5900Context &c = installContext();
            ::ga2::abi::setScalarReg(c.r[31], 0x00123450u);
            put32(self + 4, 2);
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t table = 0x007e9360u;
            constexpr uint32_t bits = 0x002b6858u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t table = 0x00506ea0u;
            constexpr uint32_t bits = 0x002d2d58u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t table = 0x007eafe0u;
            constexpr uint32_t bits = 0x002b8358u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t table = 0x00515720u;
            constexpr uint32_t bits = 0x002e0dd8u;
#else
            constexpr uint32_t table = 0x00508320u;
            constexpr uint32_t bits = 0x002d3dd8u;
#endif
            put32(table + 8, 0x00ff00ffu);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[5], 0x0000000000ff0000ull);
            c.pc = kAddr_CDeviceController_vfn_5;
            GA2T_CHECK(CDeviceController_vfn_5(::ga2::gptr<void>(self), 0x0000000000ff0000ull) == 0u);
            GA2T_CHECK(reg(c, 3) == 8u && reg(c, 2) == 0u);
            GA2T_CHECK(c.branch_pc == kAddr_CDeviceController_vfn_5 + 0x1cu && c.pc == 0x00123450u);
            put32(bits + 8, 0xf0f0u);
            c.pc = kAddr_CDeviceController_vfn_9;
            ::ga2::abi::setScalarReg(c.r[5], 0x0f00u);
            CDeviceController_vfn_9(::ga2::gptr<void>(self), 0x0f00u);
            GA2T_CHECK(get32(bits + 8) == (0xf0f0u & ~0x0f00u));
            GA2T_CHECK(reg(c, 1) == bits && reg(c, 5) == ~uint64_t{0x0f00u});
            c.pc = kAddr_CDeviceController_vfn_10;
            CDeviceController_vfn_10(::ga2::gptr<void>(self), 0x10000u);
            GA2T_CHECK(get32(bits + 8) == ((0xf0f0u & ~0x0f00u) | 0x10000u));
            GA2T_CHECK(reg(c, 1) == bits && reg(c, 3) == bits + 8u);
        }

        void copyAndStateSetter()
        {
            installArena();
            R5900Context &c = installContext();
            ::ga2::abi::setScalarReg(c.r[31], 0x00123450u);
            put32(0x00c10000u, 0x80000001u);
            put32(0x00c10004u, 0x12345678u);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[5], 0x00c10000u);
            c.pc = kAddr_Common_CopyTwoWords_C00124;
            Common_CopyTwoWords_C00124(::ga2::gptr<void>(self), ::ga2::gptr<const uint32_t>(0x00c10000u));
            GA2T_CHECK(get32(self + 0x40) == 0x80000001u && get32(self + 0x44) == 0x12345678u);
            GA2T_CHECK(reg(c, 6) == 2u && reg(c, 2) == self + 0x44u);
            GA2T_CHECK(c.branch_pc == kAddr_Common_CopyTwoWords_C00124 + 0x28u && c.pc == 0x00123450u);

            put32(self + 8, 0);
            c.pc = kAddr_Common_SetFloatPairIfState0Or1_C00606;
            GA2T_CHECK(Common_SetFloatPairIfState0Or1_C00606(0, ::ga2::gptr<void>(self), -7, 12) == 1u);
            GA2T_CHECK(get32(self + 0x44) == 0xc0e00000u && get32(self + 0x48) == 0x41400000u);
            put32(self + 8, 2);
            GA2T_CHECK(Common_SetFloatPairIfState0Or1_C00606(0, ::ga2::gptr<void>(self), 91, -22) == 0u);
            GA2T_CHECK(get32(self + 0x44) == 0xc0e00000u);
        }
    }

    int runShortC4()
    {
        controllerMaskQueries();
        copyAndStateSetter();
        return 0;
    }
    GA2T_REGISTER(runShortC4);
}
GA2_END_DISC_NS

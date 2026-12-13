// Independent synthetic coverage for the wave leaf 4 common functions.
#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00c00000u;
        constexpr uint32_t kArray = 0x00c01000u;
        constexpr uint32_t kRecord = 0x00c02000u;

        uint32_t read32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }
        void write32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }
        void setReg(R5900Context &ctx, unsigned reg, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[reg], value);
        }
        uint64_t getReg(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }
        R5900Context &entryContext(uint32_t pc)
        {
            R5900Context &ctx = installContext();
            ctx.pc = pc;
            ctx.branch_pc = 0xdeadbeefu;
            setReg(ctx, 31, 0x00123450u);
            return ctx;
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kDeviceTable = 0x002b6858u;
        constexpr uint32_t kStoredGlobal = 0x002b6674u;
        constexpr uint32_t kStateGlobal = 0x002bcac0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kDeviceTable = 0x002d2d58u;
        constexpr uint32_t kStoredGlobal = 0x002d2b74u;
        constexpr uint32_t kStateGlobal = 0x002d8fc0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kDeviceTable = 0x002b8358u;
        constexpr uint32_t kStoredGlobal = 0x002b8174u;
        constexpr uint32_t kStateGlobal = 0x002be5c0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kDeviceTable = 0x002e0dd8u;
        constexpr uint32_t kStoredGlobal = 0x002e0bf4u;
        constexpr uint32_t kStateGlobal = 0x002e7040u;
#else // EIGOU_2
        constexpr uint32_t kDeviceTable = 0x002d3dd8u;
        constexpr uint32_t kStoredGlobal = 0x002d3bf4u;
        constexpr uint32_t kStateGlobal = 0x002da040u;
#endif

        void testNullEffectAndEqualityLeaves()
        {
            write32(kObj, 0x1234abcdu);
            write32(kObj + 0x50u, 0u);
            Common_C00044(0u);
            GA2T_CHECK(read32(kObj) == 0x1234abcdu);
            write32(kObj + 0x50u, 0u);
            Common_C00044(kObj);
            GA2T_CHECK(read32(kObj) == 0x1234abcdu && read32(kObj + 0x50u) == 0u);
            write32(kObj + 0x50u, 0x00c03000u);
            Common_C00044(kObj);
            Common_C00044(uint64_t{1} << 32);
            GA2T_CHECK(read32(kObj) == 0x1234abcdu && read32(kObj + 0x50u) == 0x00c03000u);

            write32(kObj + 0x18u, 0x12345678u);
            write32(kObj + 0x1cu, 0x12345678u);
            GA2T_CHECK(CSceneControl_vfn_11(gptr<void>(kObj)) == 1u);
            write32(kObj + 0x1cu, 0x12345679u);
            GA2T_CHECK(CSceneControl_vfn_11(gptr<void>(kObj)) == 0u);
        }

        void testFloatAndAddressLeaves()
        {
            GA2T_CHECK(Common_C00069(2.0f, 10.0f, 0.25f) == 4.0f);
            GA2T_CHECK(Common_C00069(-3.0f, 5.0f, 0.0f) == -3.0f);
            GA2T_CHECK(Common_C00069(-3.0f, 5.0f, 1.0f) == 5.0f);

            write32(kObj + 4u, 0x10000000u);
            GA2T_CHECK(Common_C00139(gptr<void>(kObj), 3) == 0x10000030);
            write32(kObj + 4u, 0xfffffff0u);
            GA2T_CHECK(Common_C00139(gptr<void>(kObj), 2) == 0x10);
            GA2T_CHECK(Common_C00139(gptr<void>(kObj), -1) == 0xffffffE0u);
        }

        void testIndexedGlobalAndPointerLeaves()
        {
            write32(kObj + 4u, 3u);
            write32(kDeviceTable + 3u * 4u, 0x13579bdfu);
            CDeviceController_vfn_11(gptr<void>(kObj));
            GA2T_CHECK(read32(kDeviceTable + 3u * 4u) == 0xffffffffu);
            write32(kObj + 4u, 0xffffffffu);
            write32(kDeviceTable - 4u, 0x13579bdfu);
            CDeviceController_vfn_11(gptr<void>(kObj));
            GA2T_CHECK(read32(kDeviceTable - 4u) == 0xffffffffu);

            write32(kObj + 0x50u, 1u);
            write32(kObj + 0x44u, kArray);
            write32(kArray + 4u, kRecord);
            write32(kRecord + 8u, 0x7ffffffeu);
            GA2T_CHECK(Common_C00406(gptr<void>(kObj)) == 0x7ffffffe);

            Common_C00480(0x89abcdefu);
            GA2T_CHECK(read32(kStoredGlobal) == 0x89abcdefu);
        }

        void testEmptyAndFlagLeaves()
        {
            GA2T_CHECK(Common_C00626() == 0u);
            write32(kObj + 0x60u, 0xa55a5aa5u);
            Common_C00623();
            GA2T_CHECK(read32(kObj + 0x60u) == 0xa55a5aa5u);

#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t flagOffset = 0xabb8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t flagOffset = 0x83b8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t flagOffset = 0xd8b8u;
#elif GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t flagOffset = 0xabb8u;
#endif
#if !GA2_DISC_IS(ZETTAI)
            write32(kObj + flagOffset, 0x0cu);
            GA2T_CHECK(Common_C00698(gptr<void>(kObj)) == 1u);
            GA2T_CHECK(Common_C00699(gptr<void>(kObj)) == 1u);
            write32(kObj + flagOffset, 0x08u);
            GA2T_CHECK(Common_C00698(gptr<void>(kObj)) == 1u);
            GA2T_CHECK(Common_C00699(gptr<void>(kObj)) == 0u);
            write32(kObj + flagOffset, 0x80000000u);
            GA2T_CHECK(Common_C00698(gptr<void>(kObj)) == 0u);
            GA2T_CHECK(Common_C00699(gptr<void>(kObj)) == 0u);
#endif
        }

        void testVtableOffsetLeaves()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(CSpaceSoundSourceControlKeep1_vfn_2(gptr<void>(kObj)) == static_cast<int32_t>(kObj + 0x80u));
            GA2T_CHECK(CSpaceSoundSourceControlKeep1_vfn_2(gptr<void>(0x7fffffc0u)) == static_cast<int32_t>(0x7fffffc0u + 0x80u));
#else
            GA2T_CHECK(CSpaceSoundSourceControlKeep1_vfn_2(gptr<void>(kObj)) == static_cast<int32_t>(kObj + 0x90u));
            GA2T_CHECK(CSpaceSoundSourceControlKeep1_vfn_2(gptr<void>(0x7fffffc0u)) == static_cast<int32_t>(0x7fffffc0u + 0x90u));
#endif
            GA2T_CHECK(CSpaceSoundSourceControlShot1_vfn_2(gptr<void>(kObj)) == static_cast<int32_t>(kObj + 0x24u));
            GA2T_CHECK(CSpaceSoundSourceControlShot2_vfn_2(gptr<void>(kObj), 0u) == static_cast<int32_t>(kObj + 0x24u));
            GA2T_CHECK(CSpaceSoundSourceControlShot2_vfn_2(gptr<void>(kObj), 1u) == static_cast<int32_t>(kObj + 0x28u));
            GA2T_CHECK(CSpaceSoundSourceControlShot2_vfn_2(gptr<void>(kObj), uint64_t{1} << 32) == static_cast<int32_t>(kObj + 0x28u));
            GA2T_CHECK(CSpaceSoundSourceControlShot1_vfn_2(gptr<void>(0x7fffffc0u)) == static_cast<int32_t>(0x7fffffc0u + 0x24u));
            GA2T_CHECK(CSpaceSoundSourceControlShot2_vfn_2(gptr<void>(0x7fffffc0u), 1u) == static_cast<int32_t>(0x7fffffc0u + 0x28u));

            write32(kObj + 0x24u, 0u);
            GA2T_CHECK(Common_C00916(gptr<void>(kObj)) == static_cast<int32_t>(kObj + 0x10u));
            write32(kObj + 0x24u, 0x00c04000u);
            GA2T_CHECK(Common_C00916(gptr<void>(kObj)) == 0x00c04000);
            write32(kObj + 0x24u, 0x80004000u);
            GA2T_CHECK(Common_C00916(gptr<void>(kObj)) == static_cast<int32_t>(0x80004000u));
        }

        void testStateSettersAndEmptyEntry()
        {
            GA2T_CHECK(Common_C00964() == 1u);
            GA2T_CHECK(read32(kStateGlobal) == 10u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1)
            write32(kObj + 0x64u, 0x5aa5a55au);
            Common_C01023();
            GA2T_CHECK(read32(kObj + 0x64u) == 0x5aa5a55au);
#endif
#if GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(Common_C07365() == 1u);
            GA2T_CHECK(read32(kStateGlobal) == 11u);
#endif
        }

        void testDirectGuestContextEffects()
        {
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00044);
                setReg(ctx, 4, kObj);
                setReg(ctx, 2, 0x1122334455667788ull);
                write32(kObj + 0x50u, 0x80001234u);
                Common_C00044(kObj);
                GA2T_CHECK(getReg(ctx, 4) == 0xffffffff80001234ull);
                GA2T_CHECK(getReg(ctx, 2) == 0x1122334455667788ull);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == 0xdeadbeefu && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00044);
                setReg(ctx, 4, 0u);
                Common_C00044(0u);
                GA2T_CHECK(getReg(ctx, 4) == 0u && ctx.pc == 0x00123450u);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00044);
                setReg(ctx, 4, kObj);
                write32(kObj + 0x50u, 0u);
                Common_C00044(kObj);
                GA2T_CHECK(getReg(ctx, 4) == 0u && ctx.pc == 0x00123450u);
                setReg(ctx, 4, uint64_t{1} << 32);
                write32(0x50u, 0x76543210u);
                ctx.pc = kAddr_Common_C00044;
                Common_C00044(uint64_t{1} << 32);
                GA2T_CHECK(getReg(ctx, 4) == 0x76543210u && ctx.pc == 0x00123450u);
            }
            {
                R5900Context &ctx = entryContext(kAddr_CSceneControl_vfn_11);
                setReg(ctx, 4, kObj);
                write32(kObj + 0x18u, 0x80000001u);
                write32(kObj + 0x1cu, 0x80000001u);
                GA2T_CHECK(CSceneControl_vfn_11(gptr<void>(kObj)) == 1u);
                GA2T_CHECK(getReg(ctx, 4) == kObj + 0x14u);
                GA2T_CHECK(getReg(ctx, 3) == 0xffffffff80000001ull);
                GA2T_CHECK(getReg(ctx, 2) == 1u);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == kAddr_CSceneControl_vfn_11 + 0x10u && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_CSceneControl_vfn_11);
                setReg(ctx, 4, kObj);
                write32(kObj + 0x18u, 1u);
                write32(kObj + 0x1cu, 2u);
                GA2T_CHECK(CSceneControl_vfn_11(gptr<void>(kObj)) == 0u && getReg(ctx, 2) == 0u);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00069);
                ctx.f[12] = 2.0f;
                ctx.f[13] = 10.0f;
                ctx.f[14] = 0.25f;
                GA2T_CHECK(Common_C00069(2.0f, 10.0f, 0.25f) == 4.0f);
                GA2T_CHECK(getReg(ctx, 1) == 0x3f800000u);
                GA2T_CHECK(ctx.f[1] == 0.75f && ctx.f[13] == 2.5f && ctx.f[0] == 4.0f);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == kAddr_Common_C00069 + 0x14u && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00139);
                setReg(ctx, 4, kObj);
                setReg(ctx, 5, 0xfffffffffffffffeull);
                write32(kObj + 4u, 0x10000010u);
                GA2T_CHECK(Common_C00139(gptr<void>(kObj), -2) == 0x0ffffff0);
                GA2T_CHECK(getReg(ctx, 5) == 0xffffffffffffffe0ull);
                GA2T_CHECK(getReg(ctx, 2) == 0x0ffffff0u);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == kAddr_Common_C00139 + 8u && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_CDeviceController_vfn_11);
                setReg(ctx, 4, kObj);
                write32(kObj + 4u, 3u);
                CDeviceController_vfn_11(gptr<void>(kObj));
#if GA2_DISC_IS(ZETTAI)
                constexpr uint32_t lui = 0x002b0000u;
#elif GA2_DISC_IS(MUGEN_1)
                constexpr uint32_t lui = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t lui = 0x002c0000u;
#elif GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t lui = 0x002e0000u;
#else
                constexpr uint32_t lui = 0x002d0000u;
#endif
                GA2T_CHECK(getReg(ctx, 1) == lui + 12u);
                GA2T_CHECK(getReg(ctx, 2) == 12u && getReg(ctx, 3) == 0xffffffffffffffffull);
                GA2T_CHECK(read32(kDeviceTable + 12u) == 0xffffffffu);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == 0xdeadbeefu && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00406);
                setReg(ctx, 4, kObj);
                write32(kObj + 0x50u, 1u);
                write32(kObj + 0x44u, kArray);
                write32(kArray + 4u, kRecord);
                write32(kRecord + 8u, 0x80000001u);
                GA2T_CHECK(Common_C00406(gptr<void>(kObj)) == static_cast<int32_t>(0x80000001u));
                GA2T_CHECK(getReg(ctx, 3) == kArray + 4u && getReg(ctx, 4) == kRecord);
                GA2T_CHECK(getReg(ctx, 2) == 0xffffffff80000001ull);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == kAddr_Common_C00406 + 0x14u && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00480);
                setReg(ctx, 4, 0x89abcdefu);
                Common_C00480(0x89abcdefu);
                GA2T_CHECK(getReg(ctx, 2) == kStoredGlobal && read32(kStoredGlobal) == 0x89abcdefu);
                GA2T_CHECK(getReg(ctx, 4) == 0x89abcdefu && ctx.pc == 0x00123450u);
                GA2T_CHECK(ctx.branch_pc == 0xdeadbeefu && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00623);
                setReg(ctx, 2, 0x76543210u);
                Common_C00623();
                GA2T_CHECK(getReg(ctx, 2) == 0x76543210u && ctx.pc == 0x00123450u);
                GA2T_CHECK(ctx.branch_pc == 0xdeadbeefu && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00626);
                GA2T_CHECK(Common_C00626() == 0u);
                GA2T_CHECK(getReg(ctx, 2) == 0u && ctx.pc == 0x00123450u);
                GA2T_CHECK(ctx.branch_pc == kAddr_Common_C00626 && !ctx.in_delay_slot);
            }
#if !GA2_DISC_IS(ZETTAI)
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00698);
                setReg(ctx, 4, kObj);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t flagOffset = 0xabb8u;
#elif GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t flagOffset = 0x83b8u;
#else
                constexpr uint32_t flagOffset = 0xd8b8u;
#endif
                write32(kObj + flagOffset, 0x08u);
                GA2T_CHECK(Common_C00698(gptr<void>(kObj)) == 1u);
                GA2T_CHECK(getReg(ctx, 2) == 1u && ctx.pc == 0x00123450u);
                GA2T_CHECK(ctx.branch_pc == kAddr_Common_C00698 + 0x10u && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00699);
                setReg(ctx, 4, kObj);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t flagOffset = 0xabb8u;
#elif GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t flagOffset = 0x83b8u;
#else
                constexpr uint32_t flagOffset = 0xd8b8u;
#endif
                write32(kObj + flagOffset, 0x04u);
                GA2T_CHECK(Common_C00699(gptr<void>(kObj)) == 1u);
                GA2T_CHECK(getReg(ctx, 2) == 1u && ctx.pc == 0x00123450u);
                GA2T_CHECK(ctx.branch_pc == kAddr_Common_C00699 + 0x10u && !ctx.in_delay_slot);
            }
#endif
            {
                R5900Context &ctx = entryContext(kAddr_CSpaceSoundSourceControlKeep1_vfn_2);
                setReg(ctx, 4, kObj);
                const int32_t result = CSpaceSoundSourceControlKeep1_vfn_2(gptr<void>(kObj));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t offset = 0x80u;
#else
                constexpr uint32_t offset = 0x90u;
#endif
                GA2T_CHECK(result == static_cast<int32_t>(kObj + offset) && getReg(ctx, 2) == kObj + offset);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == kAddr_CSpaceSoundSourceControlKeep1_vfn_2 && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_CSpaceSoundSourceControlShot1_vfn_2);
                setReg(ctx, 4, kObj);
                GA2T_CHECK(CSpaceSoundSourceControlShot1_vfn_2(gptr<void>(kObj)) == static_cast<int32_t>(kObj + 0x24u));
                GA2T_CHECK(getReg(ctx, 2) == kObj + 0x24u && ctx.pc == 0x00123450u);
            }
            {
                R5900Context &ctx = entryContext(kAddr_CSpaceSoundSourceControlShot2_vfn_2);
                setReg(ctx, 4, kObj);
                setReg(ctx, 5, uint64_t{1} << 32);
                GA2T_CHECK(CSpaceSoundSourceControlShot2_vfn_2(gptr<void>(kObj), uint64_t{1} << 32) == static_cast<int32_t>(kObj + 0x28u));
                GA2T_CHECK(getReg(ctx, 4) == kObj + 0x28u && getReg(ctx, 2) == kObj + 0x28u);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == kAddr_CSpaceSoundSourceControlShot2_vfn_2 + 8u && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_CSpaceSoundSourceControlShot2_vfn_2);
                setReg(ctx, 4, kObj);
                setReg(ctx, 5, 0u);
                GA2T_CHECK(CSpaceSoundSourceControlShot2_vfn_2(gptr<void>(kObj), 0u) == static_cast<int32_t>(kObj + 0x24u));
                GA2T_CHECK(getReg(ctx, 4) == kObj + 0x28u && getReg(ctx, 2) == kObj + 0x24u);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00916);
                setReg(ctx, 4, kObj);
                write32(kObj + 0x24u, 0u);
                GA2T_CHECK(Common_C00916(gptr<void>(kObj)) == static_cast<int32_t>(kObj + 0x10u));
                GA2T_CHECK(getReg(ctx, 4) == kObj + 0x10u && getReg(ctx, 2) == kObj + 0x10u);
                GA2T_CHECK(ctx.pc == 0x00123450u && ctx.branch_pc == kAddr_Common_C00916 + 8u && !ctx.in_delay_slot);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00916);
                setReg(ctx, 4, kObj);
                write32(kObj + 0x24u, 0x00c04000u);
                GA2T_CHECK(Common_C00916(gptr<void>(kObj)) == 0x00c04000);
                GA2T_CHECK(getReg(ctx, 4) == kObj + 0x10u && getReg(ctx, 2) == 0x00c04000u);
            }
            {
                R5900Context &ctx = entryContext(kAddr_Common_C00964);
                GA2T_CHECK(Common_C00964() == 1u);
#if GA2_DISC_IS(ZETTAI)
                constexpr uint32_t lui = 0x002c0000u;
#elif GA2_DISC_IS(MUGEN_1)
                constexpr uint32_t lui = 0x002e0000u;
#elif GA2_DISC_IS(MUGEN_2)
                constexpr uint32_t lui = 0x002c0000u;
#else
                constexpr uint32_t lui = 0x002e0000u;
#endif
                GA2T_CHECK(getReg(ctx, 2) == 1u && getReg(ctx, 3) == lui);
                GA2T_CHECK(read32(kStateGlobal) == 10u && ctx.pc == 0x00123450u);
                GA2T_CHECK(ctx.branch_pc == kAddr_Common_C00964 + 0x0cu && !ctx.in_delay_slot);
            }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1)
            {
                R5900Context &ctx = entryContext(kAddr_Common_C01023);
                setReg(ctx, 2, 0x98765432u);
                Common_C01023();
                GA2T_CHECK(getReg(ctx, 2) == 0x98765432u && ctx.pc == 0x00123450u);
                GA2T_CHECK(ctx.branch_pc == 0xdeadbeefu && !ctx.in_delay_slot);
            }
#endif
#if GA2_DISC_IS(EIGOU_2)
            {
                R5900Context &ctx = entryContext(kAddr_Common_C07365);
                GA2T_CHECK(Common_C07365() == 1u);
                GA2T_CHECK(getReg(ctx, 2) == 1u && getReg(ctx, 3) == 0x002e0000u);
                GA2T_CHECK(read32(kStateGlobal) == 11u && ctx.pc == 0x00123450u);
                GA2T_CHECK(ctx.branch_pc == kAddr_Common_C07365 + 0x0cu && !ctx.in_delay_slot);
            }
#endif
        }
    } // namespace

    int runLeaf4Tests()
    {
        installArena();
        ::ga2::g_env.ctx = nullptr;
        const int before = counters().failures;
        testNullEffectAndEqualityLeaves();
        testFloatAndAddressLeaves();
        testIndexedGlobalAndPointerLeaves();
        testEmptyAndFlagLeaves();
        testVtableOffsetLeaves();
        testStateSettersAndEmptyEntry();
        testDirectGuestContextEffects();
        return counters().failures - before;
    }
    GA2T_REGISTER(runLeaf4Tests);
} // namespace tests
GA2_END_DISC_NS

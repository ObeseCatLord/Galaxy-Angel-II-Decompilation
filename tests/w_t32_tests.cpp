// Art-free synthetic tests for wave t32; expected values are derived from the raw instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t32.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    constexpr unsigned kMultiplier = GA2_DISC_IS(EIGOU_1) ? 0x64u : 0x60u;
    constexpr unsigned kFirstAligned = GA2_DISC_IS(EIGOU_1) ? 0x58u : 0x54u;

    namespace
    {
        uint32_t read32(uint32_t addr)
        {
            uint32_t value;
            std::memcpy(&value, mem(addr), sizeof(value));
            return value;
        }
        void write32(uint32_t addr, uint32_t value) { std::memcpy(mem(addr), &value, sizeof(value)); }
    }

    int runWT32CommonTests()
    {
        installArena();
        const int before = counters().failures;
        constexpr uint32_t obj = 0x00c10000u;
        constexpr uint32_t ind = 0x00c10100u;
        write32(obj + 0x9c, 1u);
        write32(obj + 0x94, ind);
        write32(ind + 8, 0x12345678u);
        GA2T_CHECK(Common_GetStateWord8_C04452(gptr<void>(obj)) == 0u);
        write32(obj + 0x9c, 2u);
        GA2T_CHECK(Common_GetStateWord8_C04452(gptr<void>(obj)) == 0x12345678u);

        write32(obj + 0x40, 5u);
        write32(obj + 0x3c, 0x00c10200u);
        GA2T_CHECK(Common_GetIndexedPtrBounded_C04458(gptr<void>(obj), -1).addr == 0u);
        GA2T_CHECK(Common_GetIndexedPtrBounded_C04458(gptr<void>(obj), 4).addr == 0x00c10204u);
        GA2T_CHECK(Common_GetIndexedPtrBounded_C04458(gptr<void>(obj), 5).addr == 0u);
        GA2T_CHECK(Common_GetIndexedPtrBounded_C04458(gptr<void>(obj), 0x100000000ll).addr == 0u);

        GA2T_CHECK(Common_InitLinkedRecord_C04526(gptr<void>(obj), 0x11112222u, 0x33334444u).addr == obj + 0x10u);
        GA2T_CHECK(read32(obj + 0x10u) == obj + 0x10u && read32(obj + 0x1cu) == obj);
        GA2T_CHECK(read32(obj + 0x2cu) == 0x33334444u && read32(obj + 0x34u) == 0x11112222u);

        write32(obj, ind);
        write32(ind, 0xfffffc01u);
        Common_SetIndirectFlag_C04566(gptr<void>(obj));
        GA2T_CHECK(read32(ind) == 0xfffff081u);

        // The mode word immediately precedes the float, including on Zettai.
        static_assert(kData_Word_2ceeec + 4u == kData_Word_2ceef0);
#if GA2_DISC_IS(ZETTAI)
        write32(0x002ceedcu, 0xa5c3097du);
#endif
        Common_SetGlobalFloats_C04571(0u, 0u);
        GA2T_CHECK(read32(kData_Word_2ceeec) == 0x3d09u);
        GA2T_CHECK(read32(kData_Word_2ceef0) == 0x42470a3du);
        Common_SetGlobalFloats_C04571(0x100000000ull, 0x100000000ull);
        GA2T_CHECK(read32(kData_Word_2ceeec) == 0x3d76u);
        GA2T_CHECK(read32(kData_Word_2ceef0) == 0x426fc28fu);
        Common_SetGlobalFloats_C04571(0u, 1u);
        GA2T_CHECK(read32(kData_Word_2ceef0) == 0x42480000u);
        Common_SetGlobalFloats_C04571(1u, 0u);
        GA2T_CHECK(read32(kData_Word_2ceef0) == 0x426f47aeu);

#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(read32(0x002ceedcu) == 0xa5c3097du);
#endif
        Game_SetStaticWord19C_C05032(0xaabbccddu);
        Game_SetStaticPair1C4_C05033(0x1234u, 0x5678u);
        Game_SetStaticBounds_C05034(9u, 4u, 7u, 12u);
        Game_SetStaticPair1A0_C05040(0xabcdu, 0xdef0u);
        const unsigned neighbor = GA2_DISC_IS(EIGOU_1) ? 0x60u : 0x64u;
        write32(kData_Obj_2cfa28 + neighbor, 0x1d9e4c33u);
        Game_SetStaticPositive_C05042(-1);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + 0x19cu) == 0xaabbccddu);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + 0x1c4u) == 0x1234u && read32(kData_Obj_2cfa28 + 0x1c8u) == 0x5678u);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + 0x1d0u) == 7u && read32(kData_Obj_2cfa28 + 0x1ccu) == 9u);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + 0x1d8u) == 4u && read32(kData_Obj_2cfa28 + 0x1d4u) == 12u);
        Game_SetStaticBounds_C05034(0x100000002ull, 0u, 0x200000001ull, 0u);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + 0x1d0u) == 2u && read32(kData_Obj_2cfa28 + 0x1ccu) == 1u);
        Game_SetStaticBounds_C05034(0u, 0x100000002ull, 0u, 0x100000001ull);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + 0x1d8u) == 1u && read32(kData_Obj_2cfa28 + 0x1d4u) == 2u);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + 0x1a0u) == 0xabcdu && read32(kData_Obj_2cfa28 + 0x1a4u) == 0xdef0u);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + kMultiplier) == 0u);
        Game_SetStaticPositive_C05042(19);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + kMultiplier) == 19u);
        Game_SetStaticPositive_C05042(0x100000001ll);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + kMultiplier) == 1u);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + neighbor) == 0x1d9e4c33u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT32CommonTests);

    int runWT32CopyTests()
    {
        installArena();
        const int before = counters().failures;
        constexpr uint32_t src = 0x00c20000u, dst = 0x00c21000u;
        for (uint32_t i = 0; i != 0x140u; ++i)
            *mem(src + i) = static_cast<uint8_t>(i * 13u + 7u);
        GA2T_CHECK(Common_Copy8Until_C06078(src, src + 8u, dst) == dst + 8u);
        GA2T_CHECK(std::memcmp(mem(src), mem(dst), 8u) == 0);
        GA2T_CHECK(Common_Copy8Until_C06078(src, src + 16u, 0u) == 16u);
        GA2T_CHECK(std::memcmp(mem(src + 8u), mem(8u), 8u) == 0);
        GA2T_CHECK(Common_UninitCopy11C_C06199(dst + 0x100u, 1u, src) == dst + 0x100u + 0x11cu);
        GA2T_CHECK(std::memcmp(mem(src), mem(dst + 0x100u), 0x11cu) == 0);
        GA2T_CHECK(Common_UninitCopy11C_C06199(dst + 0x801u, 1u, src + 1u) == dst + 0x801u + 0x11cu);
        GA2T_CHECK(std::memcmp(mem(src + 1u), mem(dst + 0x801u), 0x11cu) == 0);
        GA2T_CHECK(Game_CopyRepeated8_C06533(dst + 0x300u, 2u, src) == dst + 0x310u);
        GA2T_CHECK(std::memcmp(mem(src), mem(dst + 0x300u), 8u) == 0);
        GA2T_CHECK(Game_CopyRepeated8_C06533(dst, 0u, src) == dst);
        GA2T_CHECK(Game_CopyRepeated8_C06232(dst + 0x340u, 2u, src) == dst + 0x350u);
        Game_CopyRepeated8_C06232(0u, 2u, src);
        GA2T_CHECK(Game_CopyWords_C06566(dst + 0x380u, 1u, src) == dst + 0x384u);
        GA2T_CHECK(read32(dst + 0x380u) == read32(src));
        Game_UninitCopy100_C06569(dst + 0x400u, 1u, src);
        Game_UninitCopy60_C06605(dst + 0x600u, 1u, src);
        GA2T_CHECK(std::memcmp(mem(src), mem(dst + 0x400u), 0x100u) == 0);
        GA2T_CHECK(std::memcmp(mem(src), mem(dst + 0x600u), 0x60u) == 0);
        GA2T_CHECK(Game_CopyWords_C06566(0x100000000ull, 0u, src) == 0x100000000ull);
        GA2T_CHECK(Common_Copy8Until_C06078(0x100000000ull, 0x100000000ull, 0x200000000ull) == 0x200000000ull);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT32CopyTests);

    int runWT32StaticsTests()
    {
        installArena();
        const int before = counters().failures;
        write32(kData_Obj_2cfa28 + 0x1c4u, 0x100u);
        write32(kData_Obj_2cfa28 + 0x1c8u, 4u);
        write32(kData_Obj_2cfa28 + kMultiplier, 2u);
        write32(kData_Obj_2cfa28 + 0x1c0u, 1u);
        write32(kData_Obj_2cfa28 + 0x1b4u, 1u);
        const int32_t result = Game_RebuildStaticLayout_C05012(64);
        GA2T_CHECK(result == 24320);
        GA2T_CHECK(read32(kData_Obj_2cfa28) == 1u && read32(kData_Obj_2cfa28 + kFirstAligned) == 64u);
        GA2T_CHECK(Game_RebuildStaticLayout_C05012(-64) == 24256);
        GA2T_CHECK(read32(kData_Obj_2cfa28 + kFirstAligned) == 0u);
        const gptr<void> record = Game_InitStaticRecord_C05829(0x55667788u);
        GA2T_CHECK(record.addr == kData_Obj_8304c0 && read32(record.addr) == 0x55667788u);
        GA2T_CHECK(read32(record.addr + 4u) == 0u && read32(record.addr + 8u) == record.addr + 0x10u);
        constexpr uint32_t productRecord = 0x00c23000u;
        Game_InitProductRecord_C05091(gptr<void>(productRecord), -3, 7);
        GA2T_CHECK(read32(productRecord + 4u) == 0u && read32(productRecord + 8u) == 0u);
        GA2T_CHECK(read32(productRecord + 0xcu) == static_cast<uint32_t>(-21));
        // C05081 writes the IPU DMA MMIO registers and is kept for the coordinator's L1 hardware/effect gate.
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT32StaticsTests);

    int runWT32InitSdkTests()
    {
        installArena();
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c30000u;
        const gptr<void> typeInfo = __tft13CListItemBase1Z12tagHIERARCHY_C06104();
        GA2T_CHECK(typeInfo.addr == kData_TypeInfo_C06104);
        GA2T_CHECK(read32(typeInfo.addr) == kData_Name_C06104);
        GA2T_CHECK(__tft13CListItemBase1Z12tagHIERARCHY_C06104().addr == typeInfo.addr);

        Libc___sinit_C05624(gptr<void>(self));
        GA2T_CHECK(read32(self + 0x38u) == 1u && read32(self + 0x1d8u) == 0u);
        GA2T_CHECK(read32(self + 0x1e0u) == self + 0x1e4u && read32(self + 0x1dcu) == 3u);
        GA2T_CHECK(static_cast<uint16_t>(read32(self + 0x1e4u + 0x0cu)) == 4u);
        GA2T_CHECK(read32(self + 0x1e4u + 0x54u) == self);

        constexpr uint32_t out = 0x00c31000u, first = 0x00c31100u, second = 0x00c31200u;
        write32(out, 0xfeedbeefu);
        write32(second + 4u, 0xaabbccddu);
        const int32_t result = Sce_StoreWord4_ConditionalClear_C05630(gptr<void>(out), gptr<void>(first), gptr<void>(second));
        GA2T_CHECK(result == 0 && read32(out) == 0xfeedbeefu);
        GA2T_CHECK(read32(second + 4u) == 0x2000u && read32(second + 0x48u) == 0u && read32(second + 0x4cu) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT32InitSdkTests);
} // namespace tests
GA2_END_DISC_NS

// Tests of the wave t35 natives (art-free, synthetic guest memory; expected values from the instruction listings).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/field.h"
#include "test_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }
        void wr(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }

        // Common layout of the flag-select functions: self -> inner -> block with the index byte at +2.
        constexpr uint32_t kSelf = 0x00100000u, kInner = 0x00100100u, kBlock = 0x00100200u;
        constexpr uint32_t kHolder = 0x00110000u, kObject = 0x00120000u;

        void setupSelect(int8_t idx, uint32_t table, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3)
        {
            installArena();
            wr(kSelf, kInner);
            wr(kInner + 8, kBlock);
            at<int8_t>(kBlock + 2) = idx;
            wr(kData_GamePtr_2cca6c, kHolder);
            wr(kHolder + 0x540, kObject);
            wr(kHolder + 0x5e0, kObject);
            const uint32_t base = table + (static_cast<uint32_t>(idx) << 2);
            wr(base, w0);
            (void)w1; (void)w2; (void)w3;
        }
    } // namespace

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW35FlagOn()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTable = 0x00300d34u, kObjOff = 0x540u, kWordOff = 0xbc0u, kSlot = 0xc5cu, kAttr = 0xc6cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTable = 0x0030f2d4u, kObjOff = 0x5e0u, kWordOff = 0xdacu, kSlot = 0xe48u, kAttr = 0xe58u;
#else
        constexpr uint32_t kTable = 0x00302164u, kObjOff = 0x540u, kWordOff = 0xbc0u, kSlot = 0xc5cu, kAttr = 0xc6cu;
#endif
        (void)kObjOff;
        // index below 0x27 (including negative): C01741 table word and the +0x3d0 word of the object at kObjOff
        for (int idx : {0, 5, 0x26, -1, -128})
        {
            setupSelect(static_cast<int8_t>(idx), kTable, 0, 0, 0, 0);
            GA2T_CHECK(Game_ApplyIndexedFlagOn_C02784(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kHolder + kWordOff + (static_cast<uint32_t>(idx) << 2)) == 1u);
            GA2T_CHECK(rd(kObject + 0x3d0u + (static_cast<uint32_t>(idx) << 2)) == 1u);
            GA2T_CHECK(rd(kData_DeviceControllerFlagWords) == 1u);
        }
        // 0x27 .. 0x2a: the table word is the selector of C01749 (selectors 4 .. 7 store 1; 0x10 .. is a no-op)
        {
            const struct { int idx; uint32_t sel; uint32_t off; } cases[] = {
                {0x27, 6, 0xc6c}, {0x28, 7, 0xc70}, {0x29, 4, 0xc74}, {0x2a, 5, 0xc78}, {0x27, 0x10, 0}, {0x2a, 0x13, 0}};
            for (const auto &c : cases)
            {
                setupSelect(static_cast<int8_t>(c.idx), kTable, c.sel, 0, 0, 0);
                GA2T_CHECK(Game_ApplyIndexedFlagOn_C02784(gptr<void>(kSelf)) == 0);
#if GA2_DISC_IS(EIGOU_1)
                const uint32_t off = c.off ? c.off + 0x1ec : 0;
#else
                const uint32_t off = c.off;
#endif
                for (uint32_t o : {0xc6cu, 0xc70u, 0xc74u, 0xc78u})
                {
#if GA2_DISC_IS(EIGOU_1)
                    const uint32_t real = o + 0x1ecu;
#else
                    const uint32_t real = o;
#endif
                    GA2T_CHECK(rd(kHolder + real) == (off == real ? 1u : 0u));
                }
                GA2T_CHECK(rd(kData_DeviceControllerFlagWords) == 1u);
            }
            (void)kAttr;
        }
        // 0x2b: slots 6 and 7 (+0 and +4 from kSlot); 0x2c: slots 4 and 5 (+8 and +0xc); anything else: only the flag word
        {
            setupSelect(0x2b, kTable, 0, 0, 0, 0);
            GA2T_CHECK(Game_ApplyIndexedFlagOn_C02784(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kHolder + kSlot) == 1u && rd(kHolder + kSlot + 4) == 1u);
            GA2T_CHECK(rd(kHolder + kSlot + 8) == 0u && rd(kHolder + kSlot + 12) == 0u);
            GA2T_CHECK(rd(kData_DeviceControllerFlagWords) == 1u);
            setupSelect(0x2c, kTable, 0, 0, 0, 0);
            GA2T_CHECK(Game_ApplyIndexedFlagOn_C02784(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kHolder + kSlot) == 0u && rd(kHolder + kSlot + 4) == 0u);
            GA2T_CHECK(rd(kHolder + kSlot + 8) == 1u && rd(kHolder + kSlot + 12) == 1u);
            setupSelect(0x2d, kTable, 0, 0, 0, 0);
            GA2T_CHECK(Game_ApplyIndexedFlagOn_C02784(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kHolder + kSlot) == 0u && rd(kHolder + kSlot + 8) == 0u);
            GA2T_CHECK(rd(kData_DeviceControllerFlagWords) == 1u);
            setupSelect(0x7f, kTable, 0, 0, 0, 0);
            GA2T_CHECK(Game_ApplyIndexedFlagOn_C02784(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kData_DeviceControllerFlagWords) == 1u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35FlagOn);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW35FlagOff()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTable = 0x002e3cd8u;
#else
        constexpr uint32_t kTable = 0x002e5978u;
#endif
        constexpr uint32_t kWordOff = 0x71cu, kSlot = 0x7a4u;
        for (int idx : {0, 7, 0x21, -1, -128})
        {
            setupSelect(static_cast<int8_t>(idx), kTable, 0, 0, 0, 0);
            wr(kHolder + kWordOff + (static_cast<uint32_t>(idx) << 2), 0xffffffffu);
            GA2T_CHECK(Game_ApplyIndexedFlagOff_C07137(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kHolder + kWordOff + (static_cast<uint32_t>(idx) << 2)) == 0u);
            GA2T_CHECK(rd(kData_DeviceControllerFlagWords) == 1u);
        }
        {
            // 0x22 .. 0x25: selector words (offsets 0x7b4 0x7b8 0x7bc 0x7c0 for the selectors 6 7 4 5, stored value 0)
            const struct { int idx; uint32_t sel; uint32_t off; } cases[] = {
                {0x22, 6, 0x7b4}, {0x23, 7, 0x7b8}, {0x24, 4, 0x7bc}, {0x25, 5, 0x7c0}, {0x22, 0x10, 0}};
            for (const auto &c : cases)
            {
                setupSelect(static_cast<int8_t>(c.idx), kTable, c.sel, 0, 0, 0);
                for (uint32_t o : {0x7b4u, 0x7b8u, 0x7bcu, 0x7c0u})
                    wr(kHolder + o, 0xffffffffu);
                GA2T_CHECK(Game_ApplyIndexedFlagOff_C07137(gptr<void>(kSelf)) == 0);
                for (uint32_t o : {0x7b4u, 0x7b8u, 0x7bcu, 0x7c0u})
                    GA2T_CHECK(rd(kHolder + o) == (o == c.off ? 0u : 0xffffffffu));
                GA2T_CHECK(rd(kData_DeviceControllerFlagWords) == 1u);
            }
        }
        {
            for (uint32_t o : {0u, 4u, 8u, 12u})
                wr(kHolder + kSlot + o, 0xffffffffu);
            setupSelect(0x26, kTable, 0, 0, 0, 0);
            for (uint32_t o : {0u, 4u, 8u, 12u})
                wr(kHolder + kSlot + o, 0xffffffffu);
            GA2T_CHECK(Game_ApplyIndexedFlagOff_C07137(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kHolder + kSlot) == 0u && rd(kHolder + kSlot + 4) == 0u);
            GA2T_CHECK(rd(kHolder + kSlot + 8) == 0xffffffffu && rd(kHolder + kSlot + 12) == 0xffffffffu);
            setupSelect(0x27, kTable, 0, 0, 0, 0);
            for (uint32_t o : {0u, 4u, 8u, 12u})
                wr(kHolder + kSlot + o, 0xffffffffu);
            GA2T_CHECK(Game_ApplyIndexedFlagOff_C07137(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kHolder + kSlot) == 0xffffffffu && rd(kHolder + kSlot + 4) == 0xffffffffu);
            GA2T_CHECK(rd(kHolder + kSlot + 8) == 0u && rd(kHolder + kSlot + 12) == 0u);
            setupSelect(0x28, kTable, 0, 0, 0, 0);
            for (uint32_t o : {0u, 4u, 8u, 12u})
                wr(kHolder + kSlot + o, 0xffffffffu);
            GA2T_CHECK(Game_ApplyIndexedFlagOff_C07137(gptr<void>(kSelf)) == 0);
            GA2T_CHECK(rd(kHolder + kSlot) == 0xffffffffu && rd(kHolder + kSlot + 8) == 0xffffffffu);
            GA2T_CHECK(rd(kData_DeviceControllerFlagWords) == 1u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35FlagOff);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    int runW35EmptyUnit()
    {
        const int before = counters().failures;
        installArena();
        wr(0x100, 0x12345678u);
        CUnit_vfn_7();
        GA2T_CHECK(rd(0x100) == 0x12345678u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35EmptyUnit);
#endif

    namespace
    {
        float asF(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        uint32_t asU(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
    } // namespace

    int runW35RestartTransition()
    {
        const int before = counters().failures;
        constexpr uint32_t S = 0x00130000u;
        auto fill = [&](float elapsed, float total) {
            installArena();
            for (uint32_t i = 0; i < 0x60; i += 4)
                wr(S + i, 0xa0a00000u + i);
            wr(S + 0x14, asU(elapsed));
            wr(S + 0x18, asU(total));
            wr(S + 0x30, 0x11111111u);
            wr(S + 0x34, 0x22222222u);
            wr(S + 0x38, asU(7.5f));
            wr(S + 0x3c, 0x33333333u);
            wr(S + 0x40, 0x44444444u);
            wr(S + 0x44, 0x55555555u);
            wr(S + 0x48, 0x66666666u);
            wr(S + 0x4c, 0x77777777u);
        };
        // t <= 0 (including -0.0 and a negative value): the request is cleared
        for (float t : {0.0f, -0.0f, -3.25f})
        {
            fill(1.0f, 2.0f);
            Game_RestartTransition_C04196(t, gptr<void>(S));
            GA2T_CHECK(rd(S + 0x34) == 0u && rd(S + 0x38) == 0u && rd(S + 0x4c) == 0u);
            GA2T_CHECK(rd(S + 0x30) == 0xffffffffu && rd(S + 0x10) == 0xffffffffu);
            GA2T_CHECK(rd(S + 0x3c) == 0u && rd(S + 0x40) == 0u && rd(S + 0x44) == 0u && rd(S + 0x48) == 0u);
            // untouched words
            GA2T_CHECK(rd(S + 0x14) == asU(1.0f) && rd(S + 0x18) == asU(2.0f) && rd(S + 0x1c) == 0xa0a0001cu);
            GA2T_CHECK(rd(S + 0x20) == 0xa0a00020u && rd(S + 0x50) == 0xa0a00050u);
        }
        // t > 0 and the stored total (copied from +0x38 = 7.5 first) is positive: fraction = elapsed' / total'
        // after the copy +0x14 is the old +0x34 word (0x22222222 as float) and +0x18 is 7.5
        {
            fill(1.0f, 2.0f);
            Game_RestartTransition_C04196(4.0f, gptr<void>(S));
            GA2T_CHECK(rd(S + 0x10) == 0x11111111u && rd(S + 0x14) == asU((1.0f - asF(0x22222222u) / 7.5f) * 4.0f));
            GA2T_CHECK(rd(S + 0x18) == asU(4.0f));
            GA2T_CHECK(rd(S + 0x1c) == 0x33333333u && rd(S + 0x20) == 0x44444444u && rd(S + 0x24) == 0x55555555u);
            GA2T_CHECK(rd(S + 0x28) == 0x66666666u && rd(S + 0x2c) == 0x77777777u);
            GA2T_CHECK(rd(S + 0x30) == 0xffffffffu && rd(S + 0x34) == 0u && rd(S + 0x38) == asU(4.0f) && rd(S + 0x4c) == 0u);
            GA2T_CHECK(rd(S + 0x3c) == 0u && rd(S + 0x40) == 0u && rd(S + 0x44) == 0u && rd(S + 0x48) == 0u);
        }
        // the copied total (+0x38) is not positive: the fraction is 1
        for (float total : {0.0f, -2.0f})
        {
            fill(1.0f, 2.0f);
            wr(S + 0x38, asU(total));
            wr(S + 0x34, asU(3.0f));
            Game_RestartTransition_C04196(2.5f, gptr<void>(S));
            GA2T_CHECK(rd(S + 0x14) == asU((1.0f - 1.0f) * 2.5f) && rd(S + 0x18) == asU(2.5f));
            GA2T_CHECK(rd(S + 0x10) == 0x11111111u && rd(S + 0x1c) == 0x33333333u);
            GA2T_CHECK(rd(S + 0x30) == 0xffffffffu && rd(S + 0x38) == asU(2.5f));
        }
        // a real fraction: copied elapsed 1.5, copied total 6.0 -> (1 - 0.25) * 3 = 2.25
        {
            fill(0.0f, 0.0f);
            wr(S + 0x34, asU(1.5f));
            wr(S + 0x38, asU(6.0f));
            Game_RestartTransition_C04196(3.0f, gptr<void>(S));
            GA2T_CHECK(rd(S + 0x14) == asU(2.25f) && rd(S + 0x18) == asU(3.0f));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35RestartTransition);
} // namespace tests
GA2_END_DISC_NS

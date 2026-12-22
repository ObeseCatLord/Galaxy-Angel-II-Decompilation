// t196: the display start up (C04648). The hardware it resets is the runtime's; the result is compared with a model that
// makes the calls the listing makes, one by one, with the arguments worked out from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_n4_c.h"

#include "ga2/data_addr_wave_t196.h"
#include "w_t176_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kSource = 0x00600000u, kChannel = 0x00601000u;

        struct Display
        {
            uint32_t flags, zFormat, width, drawFormat, dispWidth;
            uint64_t keep;
        };

        struct DisplayResult
        {
            std::vector<uint8_t> image;
            std::string printed;
            uint64_t pmode = 0, dmaControl = 0;
            int32_t value = 99;
            int sent = 0;
        };

        DisplayResult runDisplay(const Display &d, bool model, int &expected)
        {
            DisplayResult out;
            World world;
            t185test::seedStdout();
            t185test::putText(kData_Str_DisplayErrorPrefix_t196, "E: ");
            t185test::putText(kData_Str_DisplayErrorDrawWidth_t196, "draw\n");
            t185test::putText(kData_Str_DisplayErrorDispWidth_t196, "disp\n");
            t185test::putText(kData_Str_DisplayErrorZ16_t196, "z16\n");
            t185test::putText(kData_Str_DisplayErrorZ32_t196, "z32\n");
            const uint32_t source[13] = {d.flags, d.zFormat, d.width, 0x1c0u, d.drawFormat, 0u, d.dispWidth, 0x1c0u,
                                         1u, 2u, 3u, 4u, 5u};
            for (uint32_t i = 0; i < 13u; ++i)
                put32(kSource + 4u * i, source[i]);
            std::memset(mem(kData_Obj_DisplayState_t196), 0x77, 0xa8u);
            std::memset(mem(kChannel), 0, 0x40u);
            put32(kData_SceTable10 + 8u, kChannel);
            world.runtime.memory().writeIORegister(0x1000e000u, 0u);
            ::ga2::store<uint64_t>(0x12000000u, 0x1234u);

            bool ok = (d.width & 0x3fu) == 0u;
            if ((d.flags & 0x10u) != 0u && (d.dispWidth & 0x3fu) != 0u)
                ok = false;
            if (d.zFormat < 2u && d.drawFormat == 0x32u)
                ok = false;
            expected = ok ? 1 : 0;

            std::function<void()> watch;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    watch = [&] {
                        if ((get32(kChannel) & 0x100u) != 0u)
                        {
                            ++out.sent;
                            put32(kChannel, get32(kChannel) & ~0x100u);
                        }
                        t176test::onWait(rt, watch);
                    };
                    t176test::onWait(rt, watch);
                    std::memset(mem(kSp - 0x800u), 0, 0x800u);
#ifdef runNative
                    // origcheck.py supplies the game's read-only data to the original: the model's callees get it too
                    ::origcheck::readOnlyData();
#endif
                    set(ctx, 29u, kSp);
                    ::ga2::g_env.ctx = &ctx;
                    if (!model)
                    {
                        out.value = static_cast<int32_t>(enter<&Axl_StartDisplay_C04648>(
                            kAddr_Axl_StartDisplay_C04648, ctx, rt, {kSource, d.keep}));
                        return;
                    }
                    set(ctx, 29u, kSp - 0x20u);
                    const auto say = [](uint32_t text) {
                        (void)Libc_printf(gptr<const char>(text), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f);
                    };
                    const auto complain = [&](uint32_t text) {
                        say(kData_Str_DisplayErrorPrefix_t196);
                        say(text);
                    };
                    if ((d.width & 0x3fu) != 0u)
                        complain(kData_Str_DisplayErrorDrawWidth_t196);
                    if ((d.flags & 0x10u) != 0u && (d.dispWidth & 0x3fu) != 0u)
                        complain(kData_Str_DisplayErrorDispWidth_t196);
                    if (d.zFormat == 2u && (d.drawFormat == 0x30u || d.drawFormat == 0x31u))
                        complain(kData_Str_DisplayErrorZ16_t196);
                    if (d.zFormat < 2u && d.drawFormat == 0x32u)
                        complain(kData_Str_DisplayErrorZ32_t196);
                    out.value = ok ? 1 : 0;
                    if (!ok)
                        return;
                    // the callee saved registers and ra of each jal: the display block takes stale words of the stack
                    const auto from = [&](uint32_t offset) {
                        set(ctx, 16u, static_cast<uint64_t>(kSource));
                        set(ctx, 17u, 1u);
                        set(ctx, 18u, d.keep);
                        set(ctx, 31u, static_cast<uint64_t>(kAddr_Axl_StartDisplay_C04648 + offset));
                    };
                    if (d.keep == 0u)
                    {
                        from(0x118u);
                        (void)sceDmaReset(1);
                    }
                    from(0x120u);
                    C05121_sceGsResetPath();
                    const bool progressive = (d.flags & 2u) != 0u;
                    from(0x15cu);
                    (void)sceGsResetGraph(0, progressive ? 0 : 1, (d.flags & 1u) != 0u ? 3 : 2,
                                          progressive || (d.flags & 4u) != 0u ? 0 : 1);
                    ::ga2::store<uint64_t>(0x12000000u, 4u);
                    from(0x184u);
                    Common_SetGlobalFloats_C04571((d.flags & 1u) != 0u ? 0u : 1u, (d.flags & 2u) != 0u ? 0u : 1u);
                    from(0x18cu);
                    (void)Axl_InitGsSetupBlock_C04642();
                    put32(kData_Obj_DisplayState_t196 + 0x98u, kData_Buf_DisplayState_t196);
                    for (const uint32_t at : {0xa4u, 0x84u, 0x88u, 0x8cu, 0x90u, 0x94u, 0x9cu, 0xa0u})
                        put32(kData_Obj_DisplayState_t196 + at, 0u);
                    from(0x1c8u);
                    (void)Axl_ApplyDisplaySettings_C04647(gptr<const void>(kSource));
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
            out.printed = t185test::printed();
            out.pmode = ::ga2::load<uint64_t>(0x12000000u);
            out.dmaControl = world.runtime.memory().readIORegister(0x1000e000u);
            out.image.assign(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.image.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        void displayCases()
        {
            const Display cases[] = {
                {0u, 0u, 0x280u, 0x30u, 0x280u, 0u},
                {1u, 0u, 0x280u, 0x31u, 0x281u, 0u},          // the display width is only looked at with bit 4
                {0x11u, 1u, 0x280u, 0x30u, 0x200u, 1u},
                {2u, 0u, 0x280u, 0u, 0x280u, 0x100000000ull}, // whole register
                {4u, 0u, 0x40u, 0u, 0x40u, 0u},
                {7u, 3u, 0x280u, 0x32u, 0x280u, 0u},          // z format 3: nothing to refuse
                {5u, 2u, 0x280u, 0x32u, 0x280u, 0u},
                {0u, 2u, 0x280u, 0x30u, 0x280u, 0u},          // warns and goes on
                {0u, 2u, 0x280u, 0x31u, 0x280u, 0u},
                {0u, 2u, 0x280u, 0x2fu, 0x280u, 0u},
                {0u, 2u, 0x280u, 0x33u, 0x280u, 0u},
                {0u, 0u, 0x281u, 0u, 0x280u, 0u},
                {0x10u, 0u, 0x280u, 0u, 0x2a0u, 0u},
                {0u, 1u, 0x280u, 0x32u, 0x280u, 0u},
                {0u, 0u, 0x280u, 0x32u, 0x280u, 0u},
                {0u, 0xffffffffu, 0x280u, 0x32u, 0x280u, 0u},
                {0x10u, 0u, 0x260u, 0x32u, 0x250u, 0u},
            };
            for (const Display &d : cases)
            {
                int expected = 0;
                const DisplayResult got = runDisplay(d, false, expected);
                const DisplayResult want = runDisplay(d, true, expected);
                GA2T_CHECK(got.value == expected && want.value == expected);
                GA2T_CHECK(got.printed == want.printed);
                GA2T_CHECK(got.pmode == want.pmode && got.pmode == (expected != 0 ? got.pmode : 0x1234u));
                GA2T_CHECK(got.dmaControl == want.dmaControl);
                GA2T_CHECK(got.dmaControl == (expected != 0 && d.keep == 0u ? 1u : 0u));
                GA2T_CHECK(got.sent == want.sent && (got.sent != 0) == (expected != 0));
                GA2T_CHECK(got.image == want.image);
            }
        }
    }

    int runW196Display()
    {
        displayCases();
        return 0;
    }
    GA2T_REGISTER(runW196Display);
}
GA2_END_DISC_NS

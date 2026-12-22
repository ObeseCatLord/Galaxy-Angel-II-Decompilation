// Wave t196, axl: the display start up (checks the display description, resets DMA, GIF and GS, and applies it). Name
// descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sx196d(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void print196(uint32_t text)
    {
        (void)Libc_printf(gptr<const char>(text), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    // jal: the callee finds s0..s2 as this function holds them, and its own return address in ra
    void calling196(uint32_t settings, uint32_t ok, uint64_t skipDmaReset, uint32_t returnTo)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16], sx196d(settings));
        ::ga2::abi::setScalarReg(ctx->r[17], ok);
        ::ga2::abi::setScalarReg(ctx->r[18], skipDmaReset);
        ::ga2::abi::setScalarReg(ctx->r[31], sx196d(returnTo));
    }

    void restore196(uint32_t frame)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16], ::ga2::load<uint64_t>(frame));
        ::ga2::abi::setScalarReg(ctx->r[17], ::ga2::load<uint64_t>(frame + 8u));
        ::ga2::abi::setScalarReg(ctx->r[18], ::ga2::load<uint64_t>(frame + 0x10u));
        ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(frame + 0x18u));
    }
}

// orig zettai 0x002283f8, mugen-1 0x00241e50, mugen-2 0x00229ea8, eigou-1 0x0024eb50, eigou-2 0x00242ec0; cluster C04648
//
// Description: +0 flags (bit 0 video standard, bit 1 non-interlaced, bit 2 field mode off), +4 z buffer format, +8 draw
// width, +0x10 draw format, +0x18 display width. A width that is no multiple of 64 refuses the description (0); so does
// a 32/24 bit draw buffer with a PSMZ16 z buffer. The PSMCT16 case only warns and goes on. A non zero `keepDma` (whole
// register) leaves the DMA controller alone.
int32_t Axl_StartDisplay_C04648(gptr<const void> description, uint64_t keepDma)
{
    const uint32_t settings = description.addr;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    uint32_t ok = 1u;
    if ((::ga2::load<uint32_t>(settings + 8u) & 0x3fu) != 0u)
    {
        calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x38u);
        print196(kData_Str_DisplayErrorPrefix_t196);
        calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x44u);
        print196(kData_Str_DisplayErrorDrawWidth_t196);
        ok = 0u;
    }
    if ((::ga2::load<uint32_t>(settings) & 0x10u) != 0u && (::ga2::load<uint32_t>(settings + 0x18u) & 0x3fu) != 0u)
    {
        calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x74u);
        print196(kData_Str_DisplayErrorPrefix_t196);
        calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x80u);
        print196(kData_Str_DisplayErrorDispWidth_t196);
        ok = 0u;
    }
    const uint32_t zFormat = ::ga2::load<uint32_t>(settings + 4u);
    if (zFormat == 2u)
    {
        if (::ga2::load<uint32_t>(settings + 0x10u) - 0x30u < 2u)
        {
            calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0xb4u);
            print196(kData_Str_DisplayErrorPrefix_t196);
            calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0xc0u);
            print196(kData_Str_DisplayErrorZ16_t196);
        }
    }
    else if (zFormat < 2u && ::ga2::load<uint32_t>(settings + 0x10u) == 0x32u)
    {
        calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0xecu);
        print196(kData_Str_DisplayErrorPrefix_t196);
        calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0xf8u);
        print196(kData_Str_DisplayErrorZ32_t196);
        ok = 0u;
    }
    if (ok == 0u)
    {
        restore196(frame.addr());
        return 0;
    }
    if (keepDma == 0u)
    {
        calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x118u);
        (void)sceDmaReset(1);
    }
    calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x120u);
    C05121_sceGsResetPath();
    const uint32_t flags = ::ga2::load<uint32_t>(settings);
    const int32_t video = (flags & 1u) == 0u ? 2 : 3;
    int32_t interlace = 0, fieldMode = 0;
    if ((flags & 2u) == 0u)
    {
        interlace = 1;
        fieldMode = (flags & 4u) == 0u ? 1 : 0;
    }
    calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x15cu);
    (void)sceGsResetGraph(0, interlace, video, fieldMode);
    const uint32_t again = ::ga2::load<uint32_t>(settings);
    ::ga2::store<uint64_t>(0x12000000u, 4u); // PMODE
    calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x184u);
    Common_SetGlobalFloats_C04571((again ^ 1u) & 1u, ((again >> 1) ^ 1u) & 1u);
    calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x18cu);
    (void)Axl_InitGsSetupBlock_C04642();
    const uint32_t state = kData_Obj_DisplayState_t196;
    ::ga2::store<uint32_t>(state + 0x98u, kData_Buf_DisplayState_t196);
    ::ga2::store<uint32_t>(state + 0xa4u, 0u);
    for (uint32_t offset = 0x84u; offset <= 0x94u; offset += 4u)
        ::ga2::store<uint32_t>(state + offset, 0u);
    ::ga2::store<uint32_t>(state + 0x9cu, 0u);
    ::ga2::store<uint32_t>(state + 0xa0u, 0u);
    calling196(settings, ok, keepDma, kAddr_Axl_StartDisplay_C04648 + 0x1c8u);
    (void)Axl_ApplyDisplaySettings_C04647(description);
    restore196(frame.addr());
    return 1;
}
GA2_END_DISC_NS

// Wave t35, game: small functions (an empty virtual function and a blend-state restart).
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // Leaves a 32-bit value in a GPR as the original's lui/addiu/daddu leaves it (sign-extended, upper half kept).
    void leaveReg(unsigned reg, int64_t value)
    {
        if (auto *ctx = ::ga2::g_env.ctx)
            ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002aa3f8, eigou-2 0x002ab478; cluster C07340
// CUnit vtable slot 7 (name hint of db/clusters.tsv): does nothing (jr ra).
void CUnit_vfn_7()
{
}
#endif

// orig zettai 0x00205c08, mugen-1 0x0021f338, mugen-2 0x002076b0, eigou-1 0x0022bff0, eigou-2 0x002203a8; cluster C04196
// descriptive name: restarts the transition record at self (floats at +0x14 / +0x18 are the elapsed and total time, the words
// +0x30 .. +0x4c the pending request). With t <= 0 the request is cleared (+0x30 and +0x10 become -1). Otherwise the request
// block +0x30 .. +0x4f is copied to +0x10 .. +0x2f, the elapsed time is rescaled to the new total t (the fraction
// +0x14 / +0x18 when +0x18 is positive, else 1) and the request is cleared. In both cases +0x3c .. +0x48 end as 0.
void Game_RestartTransition_C04196(float t, gptr<void> self)
{
    float f2 = 0.0f;
    uint32_t v1 = self.addr + 0x30u;
    if (t <= f2)
    {
        field<float>(self, 0x34) = f2;
        field<float>(self, 0x38) = f2;
        field<uint32_t>(self, 0x4c) = 0u;
        field<uint32_t>(self, 0x30) = 0xffffffffu;
        field<uint32_t>(self, 0x10) = 0xffffffffu;
        leaveReg(2, -1);
    }
    else
    {
        // four 8-byte copies (ldl/ldr, sdl/sdr): all loads happen before the stores
        uint8_t block[32];
        std::memcpy(block, &field<uint8_t>(self, 0x30), 32);
        std::memcpy(&field<uint8_t>(self, 0x10), block, 32);
        float f3 = 1.0f;
        const float f1 = field<float>(self, 0x18);
        if (f2 < f1)
        {
            const float f0 = field<float>(self, 0x14);
            f3 = ::ga2::fdivS(f0, f1);
        }
        field<uint32_t>(self, 0x30) = 0xffffffffu;
        const float f0 = 1.0f - f3;
        field<float>(self, 0x34) = f2;
        field<float>(self, 0x38) = t;
        field<float>(self, 0x18) = t;
        field<uint32_t>(self, 0x4c) = 0u;
        field<float>(self, 0x14) = f0 * t;
        leaveReg(2, -1);
    }
    leaveReg(3, static_cast<int32_t>(v1));
    field<float>(self, 0x44) = 0.0f;
    field<float>(self, 0x3c) = 0.0f;
    field<float>(self, 0x48) = 0.0f;
    field<float>(self, 0x40) = 0.0f;
}
GA2_END_DISC_NS

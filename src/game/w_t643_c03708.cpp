#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
constexpr uint32_t kDiagnosticLeft643[5] = {0x002b6610u, 0x002d2b10u, 0x002b8110u, 0x002e0b90u, 0x002d3b90u};
constexpr uint32_t kDiagnosticRight643[5] = {0x002b6614u, 0x002d2b14u, 0x002b8114u, 0x002e0b94u, 0x002d3b94u};
constexpr uint32_t kDiagnosticObject643[5] = {0x002b6590u, 0x002d2a90u, 0x002b8090u, 0x002e0b10u, 0x002d3b10u};
constexpr uint32_t kDiagnosticFormat643[5] = {0x002e54a0u, 0x00302b78u, 0x002e7140u, 0x003112f8u, 0x00303fa8u};
constexpr uint32_t kSlot643[5] = {0x002b68e0u, 0x002d2de0u, 0x002b83e0u, 0x002e0e60u, 0x002d3e60u};
constexpr uint32_t kScene643[5] = {0x002cdb80u, 0x002ea1b0u, 0x002cf6a0u, 0x002f82b0u, 0x002eb260u};
constexpr uint32_t kToggleOffset643[5] = {0x78u, 0x78u, 0x78u, 0x7cu, 0x78u};
constexpr uint32_t kFadeOffset643[5] = {0x88u, 0x88u, 0x88u, 0x8cu, 0x88u};
}

// orig zettai 0x1e6d90, mugen-1 0x1ff470, mugen-2 0x1e8838, eigou-1 0x209d88, eigou-2 0x200070; cluster C03708
// Steps the event mode's model, fade and visibility state from dt, including the disc-specific Eigou-1 secondary fades.
void C03708(float dt, gptr<void> self)
{
    auto &regs = ::ga2::g_env.ctx->r;
    const auto callerS0 = regs[16], callerS1 = regs[17];
    const uint64_t callerRa = w114::reg(w114::kRa);
    const float callerF20 = ::ga2::g_env.ctx->f[20];
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        ::ga2::store<uint32_t>(frame.addr() + 0x18u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));

        ::ga2::abi::setScalarReg(regs[17], self.addr);
        ::ga2::g_env.ctx->f[20] = dt;
        const uint32_t model = field<uint32_t>(self, 8u);
        if (model != 0u)
        {
            if (::ga2::load<uint32_t>(kDiagnosticLeft643[GA2_DISC]) ==
                ::ga2::load<uint32_t>(kDiagnosticRight643[GA2_DISC]))
            {
                const int32_t span = Common_GetSpan4To18(gptr<void>(model));
                Common_AppendFormattedText_C00291(
                    gptr<void>(kDiagnosticObject643[GA2_DISC]), gptr<const char>(kDiagnosticFormat643[GA2_DISC]),
                    static_cast<uint64_t>(static_cast<int64_t>(span)), 0u, 0u, 0u, 0u, 0u,
                    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
            }
            if (Common_GetWord30(gptr<void>(field<uint32_t>(self, 8u))) != 0u)
            {
                const float timer = field<float>(self, 0x30u);
                if (timer > 0.0f)
                    field<float>(self, 0x30u) = timer - dt;
#if GA2_DISC_IS(EIGOU_1)
                if (field<uint32_t>(self, 0x124u) != 0u)
                {
                    const float secondary = field<float>(self, 0x128u);
                    if (secondary > 0.0f)
                        field<float>(self, 0x128u) = secondary - dt;
                }
                if (field<uint32_t>(self, 0x130u) == 3u)
                {
                    const float tertiary = field<float>(self, 0x134u);
                    if (tertiary > 0.0f)
                        field<float>(self, 0x134u) = tertiary - dt;
                }
#endif
                Game_StepRandomOffsetEase_C03711(dt, self);
                Game_StepCgToggle(gptr<void>(self.addr + kToggleOffset643[GA2_DISC]));
                Game_StepCgFade(gptr<void>(self.addr + kFadeOffset643[GA2_DISC]), dt);

                const uint32_t slot = field<uint32_t>(self, 0xe8u);
                if (slot != 0u && Common_IsSlotFlagSet(gptr<void>(kSlot643[GA2_DISC]), static_cast<int64_t>(static_cast<int32_t>(slot))) == 0u)
                    field<float>(self, 0xecu) = field<float>(self, 0xecu) + dt;

                const uint32_t currentModel = field<uint32_t>(self, 8u);
                const int32_t kind = static_cast<int32_t>(Common_GetWord30(gptr<void>(currentModel)));
                // The VM spills the event pointer and model state on its nested calls.
                // The branch delay slot copies the full signed word returned in v0.
                ::ga2::abi::setScalarReg(regs[16], static_cast<uint64_t>(static_cast<int64_t>(kind)));
                ::ga2::abi::setScalarReg(regs[31], kAddr_C03708 + (GA2_DISC_IS(EIGOU_1) ? 0x138u : 0xe8u));
                const int32_t status = C04505(gptr<void>(currentModel));
                if (kind == 1 && status == 0 && field<uint32_t>(gptr<void>(kScene643[GA2_DISC]), 0x54u) == 0u)
                    (void)Game_SetMaterialName_C04057(gptr<void>(kScene643[GA2_DISC]), 3u, 0xffffffffu, 0u);

                if (Game_GetBit0Of16_6(self) == 0u)
                {
                    (void)Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x34u)),
                                        gptr<void>(field<uint32_t>(self, 0x3cu)), 0);
                }
                else
                {
                    const uint32_t visible = Common_GlobalKindIsOther();
                    (void)Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x34u)),
                                        gptr<void>(field<uint32_t>(self, 0x3cu)), static_cast<int32_t>(visible));
                }
            }
        }
    }
    regs[16] = callerS0;
    regs[17] = callerS1;
    ::ga2::g_env.ctx->f[20] = callerF20;
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], callerRa);
}
GA2_END_DISC_NS

#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001d0c48, eigou-1 0x001d8390, eigou-2 0x001d17e0; cluster C03086
// Probe for a matching slot, create the model effect when needed, then update its matrices.
void C03086(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x130u);
    const uint32_t sp = frame.ptr<void>(0u).addr;
    w114::save(frame, 0xf0u, 16u);
    w114::save(frame, 0xf8u, 17u);
    w114::save(frame, 0x100u, 18u);
    w114::save(frame, 0x108u, 19u);
    w114::save(frame, 0x110u, 20u);
    w114::save(frame, 0x118u, 31u);
    store<float>(sp + 0x120u, ::ga2::g_env.ctx->f[20]);
    ::ga2::g_env.ctx->f[20] = dt;
    const auto restore = [&]() {
        auto *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16], load<uint64_t>(sp + 0xf0u));
        ::ga2::abi::setScalarReg(ctx->r[17], load<uint64_t>(sp + 0xf8u));
        ::ga2::abi::setScalarReg(ctx->r[18], load<uint64_t>(sp + 0x100u));
        ::ga2::abi::setScalarReg(ctx->r[19], load<uint64_t>(sp + 0x108u));
        ::ga2::abi::setScalarReg(ctx->r[20], load<uint64_t>(sp + 0x110u));
        ::ga2::abi::setScalarReg(ctx->r[31], load<uint64_t>(sp + 0x118u));
        ctx->f[20] = load<float>(sp + 0x120u);
    };

    const uint32_t s = self.addr;
    const uint32_t data = s + 0x60u;
    uint32_t record = load<uint32_t>(data + 0x54u);
    const auto timerTail = [&]() {
        record = load<uint32_t>(data + 0x54u);
        const uint32_t child = load<uint32_t>(record + 0x30u);
        const uint32_t mode = load<uint32_t>(record + 0x58u);
        const float limit = mode ? load<float>(child + 0xc4u) : load<float>(child + 0x34u);
        if (limit <= load<float>(record + 0x24u))
        {
            store<uint32_t>(record + 0x50u, 1u);
            C03079(gptr<void>(record));
            record = load<uint32_t>(data + 0x54u);
        }
        const float next = load<float>(record + 0x24u) + dt;
        store<float>(record + 0x24u, next);
        if (load<uint32_t>(record + 0x50u) != 0u)
            Common_QueueTreeOfWord30_C00090(self);
    };

    // The listing loads record->+0x28, then that object's +0x160; zero exits.
    const uint32_t recordObject = load<uint32_t>(record + 0x28u);
    if (load<uint32_t>(recordObject + 0x160u) == 0u)
    {
        restore();
        return;
    }
    if (load<uint32_t>(record + 0x50u) != 0u)
    {
        // The bnez targets are 1d1030, 1d8790, and 1d1bc8 respectively: C03078, then the reloaded timer tail.
        C03078(gptr<void>(record));
        timerTail();
        restore();
        return;
    }
    store<uint32_t>(sp + 0x2cu, 0u);
    store<uint32_t>(sp + 0x30u, 2u);
    store<float>(sp + 0x00u, load<float>(record + 0x10u));
    store<float>(sp + 0x04u, load<float>(record + 0x14u));
    store<float>(sp + 0x08u, load<float>(record + 0x18u));
    store<float>(sp + 0x0cu, 1.0f);
    store<uint32_t>(sp + 0x38u, 1u);
    store<uint32_t>(sp + 0x20u, 0u);
    store<uint32_t>(sp + 0x24u, 0u);
    store<uint32_t>(sp + 0x28u, 0u);
    store<uint32_t>(sp + 0x3cu, 0u);
    store<uint32_t>(sp + 0x34u, 0u);
    store<uint32_t>(sp + 0x40u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x44u, 0u);
#endif
    store<float>(sp + 0x10u, load<float>(record + 0x00u));
    store<float>(sp + 0x14u, load<float>(record + 0x04u));
    store<float>(sp + 0x18u, load<float>(record + 0x08u));
    store<float>(sp + 0x1cu, 1.0f);

    const uint32_t target = load<uint32_t>(record + 0x58u);
    if (target != 0u)
    {
        const uint32_t child = load<uint32_t>(record + 0x30u);
        store<uint32_t>(sp + 0x20u, load<uint32_t>(child + 0xb4u));
    }
    else
    {
        const uint32_t child = load<uint32_t>(record + 0x30u);
        store<uint32_t>(sp + 0x20u, load<uint32_t>(child + 0x20u));
    }

    const uint32_t parentRecord = load<uint32_t>(recordObject + 0x168u);
    store<uint32_t>(sp + 0x24u, parentRecord);
    const uint32_t parentChild = load<uint32_t>(record + 0x30u);
    const uint32_t selected = load<uint32_t>(record + 0x58u)
        ? load<uint32_t>(parentChild + 0xc0u)
        : load<uint32_t>(parentChild + 0x30u);
    store<uint32_t>(sp + 0x28u, selected);

    const uint32_t probeTable = kData_Holder_t64;
    Game_ProbeThenIntersect_C01693(gptr<void>(load<uint32_t>(probeTable)), gptr<void>(sp));
    const uint32_t hit = static_cast<uint32_t>(w114::reg(2u));
    if (hit != 0u)
    {
        const uint32_t type = load<uint32_t>(hit + 0x16cu);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t excludedType = 0x14u;
#else
        constexpr uint32_t excludedType = 0x0au;
#endif
        if (type != excludedType)
        {
            const uint32_t hitWord = load<uint32_t>(hit + 0x168u);
            store<uint32_t>(sp + 0x70u, hitWord);
            store<uint32_t>(sp + 0x74u, load<uint32_t>(sp + 0x20u));
            store<uint32_t>(sp + 0x78u, load<uint32_t>(sp + 0x24u));
            store<uint32_t>(sp + 0x7cu, load<uint32_t>(sp + 0x28u));
            store<uint32_t>(sp + 0x80u, 0u);
            Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(probeTable)), gptr<void>(sp + 0x70u));
        }
        // Transfer can replace the record. Both hit paths reload it here.
        record = load<uint32_t>(data + 0x54u);
        const uint32_t modelOwner = load<uint32_t>(record + 0x28u);
        (void)Game_CreateMappedModelEffect_C02462(
            gptr<void>(record), load<uint32_t>(modelOwner + 0x170u), gptr<void>(0u), 1u, 0.5f, 1.5f);
        // The listing reloads data+0x54 after the effect before setting state.
        // The shared state branch below then enters C03078 and the timer tail.
        record = load<uint32_t>(data + 0x54u);
        store<uint32_t>(record + 0x50u, 1u);
    }

    // Both the probe miss and the effect path reload the record before the
    // state test at 1d0ddc (and its per-disc equivalents).
    record = load<uint32_t>(data + 0x54u);
    if (load<uint32_t>(record + 0x50u) != 0u)
    {
        C03078(gptr<void>(record));
        timerTail();
        restore();
        return;
    }

    // Null-hit and zero-state path enters the matrix setup.
    ::ga2::store128(record + 0x10u, ::ga2::load128(record));
    store<uint32_t>(data + 0x40u, 0u);
    store<uint32_t>(data + 0x44u, 0u);
    store<uint32_t>(data + 0x48u, 0u);

    const uint32_t vector = sp + 0x90u;
    (void)Libc_memset(gptr<void>(vector), 0, 0x10u);
    store<float>(vector + 0x00u, load<float>(data + 0x30u));
    store<float>(vector + 0x04u, load<float>(data + 0x34u));
    store<float>(vector + 0x08u, load<float>(data + 0x38u));
    ShortB3_C03084(dt, gptr<void>(vector), gptr<void>(record));
    record = load<uint32_t>(data + 0x54u);

    const uint32_t matrix = sp + 0xa0u;
    (void)Libc_memset(gptr<void>(matrix), 0, 0x10u);
    Game_C03083(gptr<void>(matrix), gptr<void>(record));
    record = load<uint32_t>(data + 0x54u);
    Game_SetFlag54IfOutOfReach_C03080(gptr<void>(record), gptr<void>(matrix));
    record = load<uint32_t>(data + 0x54u);

    if (load<uint32_t>(record + 0x54u) != 0u)
    {
        // bc1fl at the listing's record+0x54 test skips the alignment block;
        // its delay slot selects data+0x10 as C01907's matrix source.
        store<float>(data + 0x40u, load<float>(record + 0x00u));
        store<float>(data + 0x44u, load<float>(record + 0x04u));
        store<float>(data + 0x48u, load<float>(record + 0x08u));
        Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(data + 0x50u)), gptr<void>(data + 0x10u), 0.0f);
    }
    else
    {
        namespace vu = ::ga2::vu0;
        const vu::Vec vf4 = vu::lqc2(matrix);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        const float length = vu::sqrt(vu::lane<vu::x>(vf5));
        vu::setQ(length);
        vf5 = vu::addq<vu::X>(vf5, vu::reg(0), vu::q());
        vu::set(5, vf5);
        const float reciprocal = vu::div(vu::lane<vu::w>(vu::reg(0)), vu::lane<vu::x>(vf5));
        vu::Vec vf6 = vu::sub<vu::XYZW>(vu::reg(6), vu::reg(0), vu::reg(0));
        vu::setQ(reciprocal);
        vf6 = vu::mulq<vu::XYZ>(vf6, vf4, vu::q());
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::sqc2(matrix, vf6);

            const uint32_t rotation = sp + 0xb0u;
            t35vu::makeIdentity(rotation);
            const vu::Vec from = vu::lqc2(vector);
            const vu::Vec to = vu::lqc2(matrix);
            vu::set(4, from);
            vu::set(5, to);
            vu::Vec dot = vu::mul<vu::XYZ>(vu::reg(4), vu::reg(4), vu::reg(5));
            dot = vu::add<vu::X>(dot, dot, vu::bc<vu::y>(dot));
            dot = vu::add<vu::X>(dot, dot, vu::bc<vu::z>(dot));
            vu::set(4, dot);
            vu::set(5, to);
            ::ga2::setGpr128(25u, vu::qmfc2(dot));
            ::ga2::g_env.ctx->f[1] = vu::lane<vu::x>(dot);

            const float dotValue = ::ga2::g_env.ctx->f[1];
            float cosine = 1.0f;
            if (dotValue < 1.0f)
            {
                cosine = -1.0f;
                if (!(dotValue < -1.0f))
                {
                    cosine = 1.0f;
                    if (dotValue < cosine)
                        cosine = dotValue;
                }
            }
            const float angle = Libc_acosf_C05483(cosine);
            Game_StepFloat20WithLimits_C03077(dt, angle, gptr<void>(record));
            record = load<uint32_t>(data + 0x54u);
            const uint32_t maxAngleChild = load<uint32_t>(record + 0x30u);
            const int32_t maxAngleUnits = load<uint32_t>(record + 0x58u)
                ? load<int32_t>(maxAngleChild + 0xc8u)
                : load<int32_t>(maxAngleChild + 0x98u);
            float maxAngle = static_cast<float>(maxAngleUnits) * ::ga2::floatFromBits(0x3c8efa34u);
            maxAngle = maxAngle * dt;
            (void)Common_BuildAlignRotation_C00067(gptr<float>(rotation), gptr<float>(vector), gptr<float>(matrix), maxAngle);
            t35vu::multiplyRows(data + 0x10u, rotation, data + 0x10u, 4u);
            record = load<uint32_t>(data + 0x54u);
            store<float>(data + 0x40u, load<float>(record + 0x00u));
            store<float>(data + 0x44u, load<float>(record + 0x04u));
            store<float>(data + 0x48u, load<float>(record + 0x08u));
            Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(data + 0x50u)), gptr<void>(data + 0x10u), 0.0f);
    }
    timerTail();
    restore();
}
#endif

GA2_END_DISC_NS

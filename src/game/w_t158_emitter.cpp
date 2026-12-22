// Wave t158, game: the per-frame update of a particle emitter.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS

// orig zettai 0x001dac40, mugen-1 0x001f32e0, mugen-2 0x001dc6e8, eigou-1 0x001fd618, eigou-2 0x001f3ec0; cluster C03519
// descriptive name. Emitter: +0x00 position (vector), +0x10 definition (+0x00 and +0xb0 vectors, +0xc0 capacity, +0xc4 base
// interval, +0xc8 interval spread), +0x14 particles (0x40 bytes each, +0x00 free link, +0x0c alive), +0x18 free list, +0x1c
// live count, +0x20 age, +0x28 time to the next emission. Steps the live particles (C03517), returns dead ones to the free
// list, emits when the timer runs out (while C03525 allows) and moves the position by the definition's +0xb0 vector.
void Game_UpdateEmitter_C03519(::ga2::gptr<void> self, float dt)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x60u);
    store<float>(frame.addr() + 0x58u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x38, w114::kS3);
    w114::save(frame, 0x40, w114::kS4);
    w114::save(frame, 0x48, w114::kS5);
    w114::save(frame, 0x50, w114::kRa);
    if (dt <= 0.0f)
        return;
    const uint32_t emitter = self.addr;
    const uint32_t sp = frame.addr();

    const float age = load<float>(emitter + 0x20u);
    const uint32_t first = load<uint32_t>(emitter + 0x10u);
    store<float>(emitter + 0x20u, age + dt);
    {
        const vu0::Vec source = vu0::lqc2(first);
        const vu0::Vec scale = vu0::qmtc2AfterMfc1(dt, 25);
        const vu0::Vec scaled = vu0::mul<vu0::XYZ>(source, source, vu0::bc<vu0::x>(scale));
        vu0::set(4, scaled);
        vu0::set(5, scale);
        vu0::sqc2(sp, scaled);
    }
    uint32_t definition = load<uint32_t>(emitter + 0x10u);
    int32_t index = 0, visited = 0;
    const int32_t live = load<int32_t>(emitter + 0x1cu);
    if (load<int32_t>(definition + 0xc0u) > 0 && live > 0)
    {
        do
        {
            const uint32_t offset = static_cast<uint32_t>(index) << 6;
            ++index;
            const uint32_t particle = offset + load<uint32_t>(emitter + 0x14u);
            if (load<uint32_t>(particle + 0x0cu) != 0u)
            {
                if (Game_StepParticle_C03517(dt, gptr<void>(particle), gptr<void>(first), gptr<void>(sp)) == 0)
                {
                    store<uint32_t>(load<uint32_t>(emitter + 0x14u) + offset, load<uint32_t>(emitter + 0x18u));
                    store<uint32_t>(load<uint32_t>(emitter + 0x14u) + offset + 0x0cu, 0u);
                    const uint32_t count = load<uint32_t>(emitter + 0x1cu) - 1u;
                    const uint32_t freed = load<uint32_t>(emitter + 0x14u) + offset;
                    store<uint32_t>(emitter + 0x1cu, count);
                    store<uint32_t>(emitter + 0x18u, freed);
                }
                definition = load<uint32_t>(emitter + 0x10u);
                ++visited;
            }
        } while (index < load<int32_t>(definition + 0xc0u) && visited < live);
    }

    if (Game_C03525(self) != 0u)
    {
        const float left = load<float>(emitter + 0x28u) - dt;
        store<float>(emitter + 0x28u, left);
        if (left <= 0.0f)
        {
            Game_EmitParticles_C03521(self);
            const int32_t random = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
            uint32_t bits = 0x34000001u;
            float unit;
            std::memcpy(&unit, &bits, 4);
            const float scaled = static_cast<float>(random >> 8) * unit;
            const uint32_t current = load<uint32_t>(emitter + 0x10u);
            const float spread = load<float>(current + 0xc8u);
            const float base = load<float>(current + 0xc4u);
            store<float>(emitter + 0x28u, base + spread * scaled);
        }
    }

    const uint32_t current = load<uint32_t>(emitter + 0x10u);
    const vu0::Vec velocity = vu0::lqc2(current + 0xb0u);
    const vu0::Vec scale = vu0::qmtc2AfterMfc1(dt, 25);
    vu0::sqc2(sp + 0x10u, vu0::mul<vu0::XYZ>(velocity, velocity, vu0::bc<vu0::x>(scale)));
    const vu0::Vec position = vu0::lqc2(emitter);
    const vu0::Vec step = vu0::lqc2(sp + 0x10u);
    const vu0::Vec moved = vu0::add<vu0::XYZ>(position, position, step);
    vu0::set(4, moved);
    vu0::set(5, step);
    vu0::sqc2(emitter, moved);
}

GA2_END_DISC_NS

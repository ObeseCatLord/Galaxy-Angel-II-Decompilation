// t219: the task draws of an owner's effect or unit model. C07086 and C07172 (zettai, mugen-2) and C03151 and C03058
// (mugen-1, eigou) are the same code with other material words; the later discs read the mode from the object itself and
// keep the source vector and matrices at other offsets.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t219.h"
#include "game/w_t219_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSource219 = 0x190u, kMatrices219 = 0x870u;
    uint32_t mode219() { return load<uint32_t>(load<uint32_t>(kData_Word_ModeObject_t219) + 0x4f0u); }
#elif !GA2_FAMILY_IS(A)
    constexpr uint32_t kSource219 = 0x190u, kMatrices219 = 0x780u;
    uint32_t mode219() { return load<uint32_t>(load<uint32_t>(kData_Word_ModeObject_t219) + 0x450u); }
#else
    constexpr uint32_t kSource219 = 0x180u, kMatrices219 = 0x710u;
    uint32_t mode219() { return Game_GetWord448(gptr<void>(load<uint32_t>(kData_Word_ModeObject_t219))); }
#endif

    // The task at +0x60 holds the model (+4), the source matrices (+8) and the mode seen (+0x18). +0x78 is the mode in which
    // the matrix is left alone. `u`, `v` and `w` are the words written to every material record (+0, +4, +8).
    int32_t drawModel219(uint32_t self, uint32_t u, uint32_t v, uint32_t w)
    {
        ::ga2::GuestFrame frame(0x20u);
#if !GA2_FAMILY_IS(A)
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
#else
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
#endif
        const uint32_t task = self + 0x60u;
        if (load<uint32_t>(task + 4u) == 0u)
            return 1;
        if (load<uint32_t>(self + 0x78u) != mode219())
        {
            w219::identity(load<uint32_t>(task + 4u) + 0x10u);
            const uint32_t seen = mode219();
            store<uint32_t>(task + 0x18u, seen);
            if (seen == 0u)
            {
                const uint32_t model = load<uint32_t>(task + 4u);
                const float scale = std::bit_cast<float>(0x3a83126eu);
                const uint32_t source = load<uint32_t>(task + 8u) + kSource219;
                store<float>(model + 0x10u, scale);
                store<float>(model + 0x24u, scale);
                store<float>(model + 0x38u, scale);
                const float x = load<float>(source);
                store<uint32_t>(model + 0x44u, 0u);
                store<float>(model + 0x40u, x * scale);
                const float z = load<float>(source + 8u);
                store<float>(model + 0x48u, z * scale);
            }
            else
            {
                const uint32_t matrix = load<uint32_t>(task + 4u) + 0x10u;
                w219::transformRows(matrix, load<uint32_t>(task + 8u) + kMatrices219, matrix);
                const uint32_t source = load<uint32_t>(task + 8u) + kSource219;
                const uint32_t model = load<uint32_t>(task + 4u);
                store<float>(model + 0x40u, load<float>(source));
                store<float>(model + 0x44u, load<float>(source + 4u));
                store<float>(model + 0x48u, load<float>(source + 8u));
            }
        }
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        (void)Gs_SetAlphaPreset(0u, 1u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        Axl_SetFlag(4);
        {
            const uint32_t model = load<uint32_t>(task + 4u);
            (void)EffectModelClumpUpdateFrame(w219::sx(load<uint32_t>(model)), gptr<float>(model + 0x10u));
        }
        const uint32_t model = load<uint32_t>(task + 4u);
        uint32_t materials = load<uint16_t>(load<uint32_t>(model + 4u) + 0xau);
        uint32_t node = load<uint32_t>(model + 8u);
        while (materials != 0u)
        {
            const uint32_t record = load<uint32_t>(node + 0x10u);
            --materials;
            node = load<uint32_t>(node + 0x18u);
            store<uint32_t>(record + 8u, w);
            store<uint32_t>(record, u);
            store<uint32_t>(record + 4u, v);
        }
        int32_t atomics = load<int32_t>(load<uint32_t>(model) + 0x1cu);
        node = load<uint32_t>(model + 8u);
        if (atomics > 0)
        {
            do
            {
                (void)AxlAtomicRender(w219::sx(load<uint32_t>(node)));
                --atomics;
                node = load<uint32_t>(node + 0x18u);
            } while (atomics != 0);
        }
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        return 1;
    }
}

// orig zettai 0x001b5878, mugen-2 0x001b7318; cluster C07086
// descriptive name: the draw of the owner effect task: places the model (the identity and then either a unit at a
// thousandth of the source position or the source matrices), sets the materials' three words and renders the atomics.
int32_t Game_DrawOwnerEffectModel_C07086(gptr<void> self)
{
    return drawModel219(self.addr, 0x3ed80000u, 0x3f400000u, 0x3f4a0000u);
}

// orig zettai 0x001c8840, mugen-2 0x001ca2e0; cluster C07172
// descriptive name: as C07086 for the unit task, with its own three material words.
int32_t Game_DrawUnitModel_C07172(gptr<void> self)
{
    return drawModel219(self.addr, 0x3ed20000u, 0x3f7e0000u, 0x3ed80000u);
}

// orig mugen-1 0x001ccf20, eigou-1 0x001d45a0, eigou-2 0x001cdab8; cluster C03058
// descriptive name: the later discs' draw of the unit task (the material words of C07172).
int32_t Game_DrawUnitModel_C03058(gptr<void> self)
{
    return drawModel219(self.addr, 0x3ed20000u, 0x3f7e0000u, 0x3ed80000u);
}

// orig mugen-1 0x001dca80, eigou-1 0x001e4458, eigou-2 0x001dd618; cluster C03151
// descriptive name: the later discs' draw of the busy effect task (the material words of C07086).
int32_t Game_DrawBusyEffectModel_C03151(gptr<void> self)
{
    return drawModel219(self.addr, 0x3ed80000u, 0x3f400000u, 0x3f4a0000u);
}

GA2_END_DISC_NS

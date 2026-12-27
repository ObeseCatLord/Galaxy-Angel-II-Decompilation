// Scene transform diagnostics and model list controls.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
struct SavedFloat366 {
    uint32_t address;
    explicit SavedFloat366(uint32_t p) : address(p) {
        store<uint32_t>(p,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    }
    ~SavedFloat366() { ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(address)); }
};
}

// orig zettai 0x1f6ef0, mugen-1 0x2103e0, mugen-2 0x1f89a8, eigou-1 0x21ca08, eigou-2 0x211140; cluster C03939
// Render the scene groups and append the selected transform when the two words agree.
void C03939(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50);
    for (unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x40,31);
    SavedFloat366 saved(frame.addr()+0x48);
    if (load<int32_t>(self.addr+0x74)<0 || (load<uint32_t>(self.addr+4)&1u)) return;
    Game_RenderSceneGroups_C03917(gptr<void>(load<uint32_t>(self.addr+0x10)));
    constexpr uint32_t managerSlot[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t first[]{0x2b6610,0x2d2b10,0x2b8110,0x2e0b90,0x2d3b90};
    constexpr uint32_t second[]{0x2b6614,0x2d2b14,0x2b8114,0x2e0b94,0x2d3b94};
    constexpr uint32_t window[]{0x2b6590,0x2d2a90,0x2b8090,0x2e0b10,0x2d3b10};
    constexpr uint32_t format[]{0x2e5d68,0x3034b0,0x2e7a08,0x311cf0,0x304930};
    const uint32_t object=load<uint32_t>(self.addr+0x10);
    const uint32_t table=load<uint32_t>(load<uint32_t>(managerSlot[GA2_DISC])+0xc);
    const uint32_t transform=load<uint32_t>(table+4u*load<uint32_t>(object+0x14));
    if (load<uint32_t>(first[GA2_DISC])!=load<uint32_t>(second[GA2_DISC])) return;
    const float degrees=::ga2::floatFromBits(0x42652ee1u);
    ::ga2::g_env.ctx->f[20]=degrees;
    auto extend=[&](float value) {
        ::ga2::g_env.ctx->f[12]=value;
        return Libgcc_extendsfdf2(value);
    };
    const uint64_t rx=extend(load<float>(transform+0x10)*degrees);
    const uint64_t ry=extend(load<float>(transform+0x14)*degrees);
    const uint64_t rz=extend(load<float>(transform+0x18)*degrees);
    const uint64_t x=extend(load<float>(transform));
    const uint64_t y=extend(load<float>(transform+4));
    const uint64_t z=extend(load<float>(transform+8));
    auto &f=::ga2::g_env.ctx->f;
    Common_AppendFormattedText_C00291(gptr<void>(window[GA2_DISC]),gptr<const char>(format[GA2_DISC]),
        x,y,z,rx,ry,rz,f[12],f[13],f[14],f[15],f[16],f[17],f[18],f[19]);
}
GA2_END_DISC_NS
// Scene update for the zettai and mugen-2 unit layout.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_FAMILY_IS(A)
namespace
{
    struct SceneFloats366
    {
        uint32_t address;
        SceneFloats366(uint32_t p, float dt) : address(p)
        {
            auto *ctx = ::ga2::g_env.ctx;
            store<uint32_t>(p, std::bit_cast<uint32_t>(ctx->f[20]));
            store<uint32_t>(p + 8u, std::bit_cast<uint32_t>(ctx->f[21]));
            ctx->f[20] = dt;
        }
        ~SceneFloats366()
        {
            auto *ctx = ::ga2::g_env.ctx;
            ctx->f[20] = std::bit_cast<float>(load<uint32_t>(address));
            ctx->f[21] = std::bit_cast<float>(load<uint32_t>(address + 8u));
        }
    };
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t sceneSlot366 = 0x2cca6cu, handlesSlot366 = 0x2b6640u;
#else
    constexpr uint32_t sceneSlot366 = 0x2ce58cu, handlesSlot366 = 0x2b8140u;
#endif
    gptr<void> scene366() { return gptr<void>(load<uint32_t>(sceneSlot366)); }

    void queue366(gptr<void> self, int32_t group)
    {
        const uint32_t list = load<uint32_t>(load<uint32_t>(handlesSlot366) + 0xcu);
        const uint32_t index = Game_GetWord448(scene366());
        Game_QueueModelPair_C01837(gptr<void>(load<uint32_t>(list + 4u * index)), group,
                                    self.addr + 0x180u);
    }
}

// orig zettai 0x17db40, mugen-2 0x17f5e0; cluster C06884
// Advance the unit state, select a scene record and integrate the local motion.
void C06884(float dt, gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x00u, 16u); w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u); w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 20u); w114::save(frame, 0x28u, 21u);
    w114::save(frame, 0x30u, 22u); w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x40u, 30u); w114::save(frame, 0x48u, 31u);
    SceneFloats366 floats(frame.addr() + 0x50u, dt);
    const uint32_t s = self.addr;
    auto word = [&](uint32_t offset) { return load<uint32_t>(s + offset); };
    auto clear = [&](uint32_t offset) { store<uint32_t>(s + offset, 0u); };
    auto setWord = [&](uint32_t offset, uint32_t value) { store<uint32_t>(s + offset, value); };
    const int32_t range = Game_RangeBaseOfWord168(self);
    if (word(0x1e0u) && static_cast<int32_t>(word(0x1dcu)) <= 0)
        clear(0x1dcu);
    if (range == 10)
    {
        const uint32_t current = word(0x664u);
        if (load<uint32_t>(current + 0x94u) == 3u && !load<uint32_t>(current + 0x98u))
            Game_ResetObjectThenClearSubObjectWord_C01940(self);
    }
    else if (static_cast<int32_t>(word(0x1d0u)) <= 0)
    {
        if (range == 1 || range == 51)
        {
            if (word(0x2f4u) != 9u)
            {
                setWord(0x2f4u, 9u);
                clear(0x1a8u);
                if (word(0x168u) == load<uint32_t>(scene366().addr + 0x544u))
                {
                    Game_ClaimCurrentSceneRecord_C06848(self, 6u);
                    if (!load<uint32_t>(scene366().addr + 0x54cu))
                        (void)Game_CreateModelTask_C06990(self);
                    else
                    {
                        const uint32_t task = Game_CreateOwnerTask_C02425(word(0x624u)).addr;
                        (void)Common_MoveHandleNodeToList_C00092(self, load<uint32_t>(task + 0x30u));
                    }
                }
                else
                {
                    Game_ClaimCurrentSceneRecord_C06848(self, 5u);
                    (void)Game_CreateModelFromObject_C02492(self);
                }
                queue366(self, 6);
            }
            if (word(0x364u))
                return;
            Game_ResetObjectThenClearSubObjectWord_C01940(self);
            return;
        }
        if (word(0x2f4u) != 9u)
        {
            if (!load<uint32_t>(scene366().addr + 0x54cu))
                (void)Game_CreateModelTask_C06990(self);
            else
            {
                const uint32_t task = Game_CreateOwnerTask_C02426(s).addr;
                (void)Common_MoveHandleNodeToList_C00092(self, load<uint32_t>(task + 0x30u));
            }
            queue366(self, 13);
            setWord(0x2f4u, 9u);
        }
        Game_ResetObjectThenClearSubObjectWord_C01940(self);
        return;
    }
    {
        C06843(self);
        if (word(0x1e0u) && !word(0x1dcu) && word(0x2f4u) != 6u)
        {
            if (word(0x168u) != load<uint32_t>(scene366().addr + 0x544u) || !word(0xaacu))
            {
                if (load<float>(s + 0x1a8u) != 0.0f)
                    clear(0x1a8u);
            }
            bool reset = word(0x2f8u) != 3u;
            if (!reset)
            {
                const gptr<void> previous(word(0x2fcu));
                const int32_t previousRange = Game_RangeBaseOfWord168(previous);
                reset = previousRange != 0 && previousRange != 50;
            }
            if (reset)
            {
                clear(0x2f4u); clear(0x2f8u); clear(0x5ecu);
                setWord(0x300u, s); setWord(0x2fcu, s);
                Game_UpdateSceneStatus_C01922(self, dt);
                Game_PushApart_C06894(self, dt);
                Game_SteerAroundBoundary_C06896(self, dt);
                return;
            }
        }
    }

    namespace vu = ::ga2::vu0;
    vu::sqc2(s + 0x740u, vu::reg(0));
    if (!word(0x160u))
        return;
    if (word(0x168u) == load<uint32_t>(scene366().addr + 0x544u) &&
        static_cast<int32_t>(word(0x5ecu)) < 6)
        clear(0xa9cu);
    const uint32_t state = word(0x2f4u);
    bool choose = word(0x1f8u) && state != 3u && state != 6u &&
                  state != 4u && state != 5u && state != 7u;
    if (choose && word(0x168u) == load<uint32_t>(scene366().addr + 0x544u))
        choose = !word(0xaacu) && Game_GetWord448(scene366()) != 1u;
    if (choose)
    {
        const uint32_t current = Game_GetWord2FCOfCurrentObject(scene366());
        choose = !current || current != s;
    }
    if (choose)
    {
        const bool acquiring = !word(0x1fcu);
        for (int32_t i = 0; i < 0x50; ++i)
        {
            if (!Game_CheckRange168Transition(self, i))
                continue;
            const uint32_t candidate = Game_GetTableWord174(scene366(), i);
            if (!candidate || !load<uint32_t>(candidate + 0x364u))
                continue;
            const uint32_t slot = 0x374u + 4u * static_cast<uint32_t>(i);
            if (candidate == word(0x2fcu) || !word(slot))
                continue;
            setWord(0x2fcu, candidate);
            if (acquiring) {
                setWord(0x1fcu, 1u);
                clear(0x2f8u);
            }
            if (!word(0x200u))
                setWord(0x2f4u, 2u);
            clear(slot);
            Game_ClaimCurrentSceneRecord_C06848(self, 0x13u);
        }
    }
    clear(0x610u);
    for (int32_t i = 0; i < 0x50; ++i)
    {
        if (!Game_CheckRange168Transition(self, i))
            continue;
        const uint32_t slot = 0x4b0u + 4u * static_cast<uint32_t>(i);
        // Each pending flag has a separate elapsed time, initially zero.
        if (!word(slot - 0x13cu))
            continue;
        setWord(0x610u, 1u);
        const float elapsed = load<float>(s + slot) + dt;
        store<float>(s + slot, elapsed);
        if (::ga2::floatFromBits(0x3dccccccu) < elapsed)
        {
            clear(slot);
            clear(slot - 0x13cu);
        }
    }
    // A full scan leaves the terminating index in a1. An early match retains
    // the indexed base from the last table lookup instead.
    uint64_t callbackA1 = 0x50u;
    for (int32_t i = 0; i < 0x50; ++i)
    {
        if (!Game_CheckRange168Transition(self, i))
            continue;
        const uint32_t candidate = Game_GetTableWord174(scene366(), i);
        if (!candidate || !load<uint32_t>(candidate + 0x364u))
            continue;
        if (load<uint32_t>(candidate + 0x2fcu) == s)
        {
            callbackA1 = w114::reg(5);
            setWord(0x368u, 1u);
            break;
        }
        clear(0x368u);
    }
    const bool sameScene = word(0x168u) == load<uint32_t>(scene366().addr + 0x544u);
    if (!sameScene || static_cast<int32_t>(word(0x5ecu)) < 7)
    {
        const float speed = load<float>(s + 0x1a8u);
        if (speed != 0.0f)
            for (uint32_t n = 0; n < 4u; ++n)
                store<uint32_t>(s + 0x320u + 4u*n, load<uint32_t>(s + 0x180u + 4u*n));
        const float scale = load<float>(s + 0x1b0u);
        const float rate = load<float>(s + 0x1b8u);
        for (uint32_t n = 0; n < 3u; ++n)
        {
            const uint32_t pos = s + 0x180u + 4u*n;
            const float delta = ((load<float>(s + 0x190u + 4u*n) * speed) * dt) * scale;
            store<float>(pos, load<float>(pos) + delta);
        }
        const float limit = load<float>(s + 0x1b4u);
        const float next = scale + rate * dt;
        const bool overshot = 0.0f <= rate ? limit < next : next < limit;
        store<float>(s + 0x1b0u, overshot ? limit : next);
    }
    if (word(0x2f4u))
        clear(0x264u);
    const bool forceUpdate = word(0x1e0u) && !word(0x1dcu) && word(0x2f4u) == 6u;
    if (forceUpdate || !word(0x24cu))
    {
        const uint32_t entry = load<uint32_t>(s + 8u) + 0x20u;
        const int16_t offset = load<int16_t>(entry);
        const uint32_t callback = load<uint32_t>(entry + 4u);
        ::ga2::g_env.ctx->f[12] = dt;
        ::ga2::call<void(gptr<void>, uint64_t)>(callback, gptr<void>(s + offset), callbackA1);
    }
    store<float>(s + 0x1acu, load<float>(s + 0x1a8u));
    Game_StepFloat1A8(dt, self);
    Game_UpdateSceneStatus_C01922(self, dt);
    Game_DampRotationSpeeds(self, dt);
    if (word(0x168u) != load<uint32_t>(scene366().addr + 0x544u) ||
        static_cast<int32_t>(word(0x5ecu)) < 6)
    {
        Game_SteerAroundBoundary_C06896(self, dt);
        Game_PushApart_C06894(self, dt);
    }
}
#endif
GA2_END_DISC_NS

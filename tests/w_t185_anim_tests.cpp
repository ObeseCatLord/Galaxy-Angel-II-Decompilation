// t185: AxlAnimUpdate (C04885) and EffectModelAnimUpdate (C00642) on synthetic chunk data. Every channel has one key,
// so its value is that key's (C04888 / C00637) or quaternion (C04889 / C00638).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t185.h"
#include "w_t185_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t185test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00600000u, kInfo = 0x00601000u, kObjects = 0x00610000u, kMaterials = 0x00620000u,
                           kSubs = 0x00630000u, kNodes = 0x00640000u, kData = 0x00700000u, kSpare = 0x00800000u;
        constexpr uint8_t kFill = 0xc3u;

        struct Stream
        {
            uint32_t at = kData;
            uint32_t chunk(uint32_t size) // header of 0x10 bytes, payload after it; returns the payload
            {
                put32(at + 4u, size);
                const uint32_t payload = at + 0x10u;
                at = payload + size;
                return payload;
            }
            void prologue(uint32_t frames)
            {
                (void)chunk(0x20u);
                put16x(chunk(0x10u), frames);
            }
            void node(uint32_t flags, uint32_t channels)
            {
                const uint32_t p = chunk(0x10u);
                put16x(p, flags);
                put16x(p + 2u, channels);
            }
            void channelHead(uint32_t type, uint32_t keys)
            {
                const uint32_t p = chunk(0x10u);
                put16x(p, type);
                put16x(p + 2u, keys);
            }
            void scalar(uint32_t type, float value)
            {
                channelHead(type, 1u);
                const uint32_t p = chunk(0x10u);
                putF(p + 4u, value);
            }
            void quat(float first)
            {
                channelHead(10u, 1u);
                const uint32_t p = chunk(0x20u);
                for (uint32_t i = 0; i < 4u; ++i)
                    putF(p + 4u + 4u * i, first + static_cast<float>(i));
            }
        };

        // Where each scalar type is stored in the 0x50 / 0x80 byte target.
        constexpr uint32_t kFieldOf[10]{0x10u, 0x14u, 0x18u, 0x20u, 0x24u, 0x28u, 0x30u, 0x34u, 0x38u, 0x4u};

        // The expected rotation: the quaternion of the three angles, normalised (both natives have their own suites).
        std::vector<uint8_t> quatOf(float x, float y, float z)
        {
            putF(kSpare, x);
            putF(kSpare + 4u, y);
            putF(kSpare + 8u, z);
            putF(kSpare + 0xcu, 0.0f);
            Axl_EulerToQuat(gptr<float>(kSpare + 0x40u), gptr<float>(kSpare));
            Axl_NormalizeVec4InPlace(gptr<float>(kSpare + 0x40u));
            return std::vector<uint8_t>(mem(kSpare + 0x40u), mem(kSpare + 0x50u));
        }

        void checkQuat(uint32_t object, const std::vector<uint8_t> &expected)
        {
            GA2T_CHECK(std::memcmp(mem(object + 0x40u), expected.data(), 16u) == 0);
        }

        // The time of a model after one update with frame count `frames`.
        struct Clock
        {
            uint32_t state, frames;
            float time, dt, expected;
            uint32_t expectedState;
        };
        const Clock kClocks[]{
            {1u, 600u, 0.25f, 0.25f, 0.5f, 1u},        // inside the duration
            {1u, 30u, 0.75f, 0.25f, 0.5f, 0u},         // past it, no loop: clamped, stopped
            {3u, 30u, 0.75f, 0.25f, 0.5f, 3u},         // past it, loop: 1.0 - 0.5
            {3u, 30u, 0.2499f, 0.25f, 0.2499f + 0.25f, 3u},    // the frame count rounds up to 30, the time is still below 0.5
            {1u, 30u, 35791396.0f, 0.0f, 35791396.0f, 1u}, // over 2^31 frames: the unsigned conversion, low half 0
        };

        // A stored assertion of the model being tested.
        std::string assertText(const char *file, const char *function, unsigned line)
        {
            return std::string("ASSERT: ") + file + ":" + std::to_string(line) + ": " + function + ": EXPR='FALSE'\n";
        }
    }

    int runW185AnimUpdate()
    {
        const int before = counters().failures;
        EnvGuard guard;
        const auto seedStrings = [] {
            putText(kData_Str_AxlAnimAssertFormat_t185, "ASSERT: %s:%u: %s: EXPR='%s'\n");
            putText(kData_Str_AxlAnimAssertFile_t185, "axl_anim.c");
            putText(kData_Str_AxlAnimAssertFunction_t185, "AxlAnimUpdate");
            putText(kData_Str_AxlAnimAssertExpr_t185, "FALSE");
        };
        const auto seedSelf = [](uint32_t state, float time, uint32_t objects, uint32_t materials) {
            std::memset(mem(kSelf), kFill, 0x40u);
            put32(kSelf, state);
            putF(kSelf + 4u, time);
            put16x(kSelf + 8u, objects);
            put16x(kSelf + 0xau, materials);
            put32(kSelf + 0x14u, kObjects);
            put32(kSelf + 0x18u, kMaterials);
            put32(kSelf + 0x1cu, kData);
        };

        { // nothing to do: each missing part
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            AxlAnimUpdate(gptr<void>(0u), 1.0f);
            for (const uint32_t missing : {0x14u, 0x1cu, 0x0u})
            {
                seedSelf(1u, 0.25f, 1u, 1u);
                put32(kSelf + missing, 0u);
                const std::vector<uint8_t> image(mem(kSelf), mem(kSelf) + 0x40u);
                AxlAnimUpdate(gptr<void>(kSelf), 1.0f);
                GA2T_CHECK(std::memcmp(mem(kSelf), image.data(), image.size()) == 0);
            }
        }

        for (const Clock &c : kClocks)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            Stream s;
            s.prologue(c.frames);
            seedSelf(c.state, c.time, 0u, 0u);
            AxlAnimUpdate(gptr<void>(kSelf), c.dt);
            GA2T_CHECK(get32(kSelf + 4u) == floatBitsOf(c.expected));
            GA2T_CHECK(get32(kSelf) == c.expectedState);
        }

        { // objects and materials
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            seedStdout();
            seedStrings();
            clearBreak(env);
            std::memset(mem(kObjects), kFill, 5u * 0x50u);
            std::memset(mem(kMaterials), kFill, 3u * 0x20u);
            std::memset(mem(kSubs), kFill, 8u * 0x80u);
            // The original stores a single-key quaternion at +0, +0x10, +0x20 and +0x30 of the output (object + 0x40),
            // so it spreads into the next object: its word 0, +0x10 and +0x20. Object 4 is out of reach and skipped.
            for (uint32_t i = 0; i < 5u; ++i)
                put32(kObjects + 0x50u * i, i == 4u ? 1u : 2u);
            for (uint32_t i = 0; i < 3u; ++i)
                put32(kMaterials + 0x20u * i + 0x14u, kSubs + 0x100u * i);
            Stream s;
            s.prologue(600u);
            // object 0: every scalar type, a channel without keys, a quaternion, then the euler quaternion
            s.node(0u, 12u);
            for (uint32_t type = 0; type < 10u; ++type)
                s.scalar(type, 100.0f + static_cast<float>(type));
            s.channelHead(3u, 0u);
            s.quat(7.0f);
            // object 1: nothing of its own, keeps what object 0's quaternion left there
            s.node(1u, 0u);
            // object 2: a quaternion only, no euler conversion (header bit 0); its x angle goes to object 3
            s.node(1u, 1u);
            s.quat(3.0f);
            // object 3: no channels, euler conversion of what is there
            s.node(0u, 0u);
            putF(kObjects + 0x50u * 3u + 0x24u, -0.25f);
            putF(kObjects + 0x50u * 3u + 0x28u, 1.25f);
            // object 4: skipped, two chunks per channel
            s.node(0u, 2u);
            s.scalar(0u, 5.0f);
            s.scalar(1u, 6.0f);
            // material 0: a type 9 channel and a channel without keys; two sub-objects
            put16x(s.chunk(0x10u), 2u);
            {
                const uint32_t list = s.chunk(0x10u);
                put16x(list + 2u, 2u);
            }
            s.scalar(9u, 42.0f);
            s.channelHead(9u, 0u);
            {
                const uint32_t p = s.chunk(0x10u);
                put16x(p + 2u, 9u);
                for (uint32_t type = 0; type < 9u; ++type)
                    s.scalar(type, 200.0f + static_cast<float>(type));
            }
            {
                const uint32_t p = s.chunk(0x10u);
                put16x(p + 2u, 3u);
                s.scalar(9u, 1.0f); // types 9 and 10 have no field
                s.scalar(2u, 2.5f);
                s.channelHead(1u, 0u);
            }
            // material 1: nothing at all
            put16x(s.chunk(0x10u), 0u);
            put16x(s.chunk(0x10u) + 2u, 0u);
            // material 2: one sub-object without channels
            put16x(s.chunk(0x10u), 1u);
            put16x(s.chunk(0x10u) + 2u, 0u);
            put16x(s.chunk(0x10u) + 2u, 0u);

            seedSelf(1u, 0.25f, 5u, 3u);
            const std::vector<uint8_t> turned0 = quatOf(103.0f, 104.0f, 105.0f);
            const std::vector<uint8_t> turned3 = quatOf(6.0f, -0.25f, 1.25f);
            AxlAnimUpdate(gptr<void>(kSelf), 0.25f);

            GA2T_CHECK(get32(kSelf + 4u) == floatBitsOf(0.5f) && get32(kSelf) == 1u);
            for (uint32_t type = 0; type < 10u; ++type)
                GA2T_CHECK(get32(kObjects + kFieldOf[type]) == floatBitsOf(100.0f + static_cast<float>(type)));
            checkQuat(kObjects, turned0);
            // object 0's quaternion 7,8,9,10: the last three stores land in object 1
            GA2T_CHECK(getF(kObjects + 0x50u) == 8.0f && getF(kObjects + 0x60u) == 9.0f && getF(kObjects + 0x70u) == 10.0f);
            GA2T_CHECK(allBytes(kObjects + 0x54u, 0xcu, kFill) && allBytes(kObjects + 0x64u, 0xcu, kFill) &&
                       allBytes(kObjects + 0x74u, 0x2cu, kFill));
            // object 2's quaternion 3,4,5,6: the four spread stores
            GA2T_CHECK(getF(kObjects + 0xe0u) == 3.0f && getF(kObjects + 0xf0u) == 4.0f &&
                       getF(kObjects + 0x100u) == 5.0f && getF(kObjects + 0x110u) == 6.0f);
            GA2T_CHECK(allBytes(kObjects + 0xe4u, 0xcu, kFill));
            checkQuat(kObjects + 0xf0u, turned3);
            GA2T_CHECK(get32(kObjects + 0x140u) == 1u && allBytes(kObjects + 0x144u, 0x4cu, kFill));
            GA2T_CHECK(get32(kMaterials + 0xcu) == floatBitsOf(42.0f));
            GA2T_CHECK(allBytes(kMaterials + 0x20u, 0x14u, kFill));
            for (uint32_t type = 0; type < 9u; ++type)
                GA2T_CHECK(get32(kSubs + kFieldOf[type]) == floatBitsOf(200.0f + static_cast<float>(type)));
            GA2T_CHECK(get32(kSubs + 0x80u + 0x18u) == floatBitsOf(2.5f));
            GA2T_CHECK(allBytes(kSubs + 0x80u, 0x18u, kFill) && allBytes(kSubs + 0x80u + 0x1cu, 0x64u, kFill));
            GA2T_CHECK(allBytes(kSubs + 0x100u, 0x300u, kFill));
            GA2T_CHECK(printed().empty() && env.ctx.cop0_epc == 0u);
            GA2T_CHECK(env.preserved());
        }

        // one bad channel at each place that checks the type
        struct Bad
        {
            unsigned where; // 0 object, 1 material type, 2 material wrong type, 3 sub quat, 4 sub type
            uint32_t line, offset;
        };
        for (const Bad &bad : {Bad{0u, 0x340u, 0x310u}, Bad{1u, 0x377u, 0x3f8u}, Bad{2u, 0x38cu, 0x45cu},
                               Bad{3u, 0x3b4u, 0x4f8u}, Bad{4u, 0x3e6u, 0x608u}})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            seedStdout();
            seedStrings();
            clearBreak(env);
            std::memset(mem(kObjects), kFill, 0x50u);
            put32(kObjects, 2u);
            put32(kMaterials + 0x14u, kSubs);
            std::memset(mem(kSubs), kFill, 0x80u);
            put32(kMaterials + 0xcu, 0x11111111u);
            Stream s;
            s.prologue(600u);
            s.node(1u, bad.where == 0u ? 2u : 0u);
            if (bad.where == 0u)
            {
                s.scalar(11u, 9.0f);
                s.scalar(0u, 8.0f); // the walk goes on
            }
            put16x(s.chunk(0x10u), 1u);
            {
                const uint32_t list = s.chunk(0x10u);
                put16x(list + 2u, bad.where == 1u || bad.where == 2u ? 2u : 0u);
            }
            if (bad.where == 1u)
            {
                s.channelHead(10u, 1u); // asserts without consuming a values chunk
                s.channelHead(0u, 0u);
            }
            if (bad.where == 2u)
            {
                s.scalar(3u, 4.0f);
                s.scalar(9u, 6.0f);
            }
            {
                const uint32_t p = s.chunk(0x10u);
                put16x(p + 2u, bad.where >= 3u ? 2u : 0u);
            }
            if (bad.where == 3u)
            {
                s.channelHead(10u, 1u);
                s.channelHead(0u, 0u);
            }
            if (bad.where == 4u)
            {
                s.scalar(11u, 4.0f);
                s.scalar(1u, 6.0f);
            }
            seedSelf(1u, 0.25f, 1u, 1u);
            AxlAnimUpdate(gptr<void>(kSelf), 0.25f);
            GA2T_CHECK(printed() == assertText("axl_anim.c", "AxlAnimUpdate", bad.line));
            GA2T_CHECK(brokeAt(env, kAddr_AxlAnimUpdate + bad.offset));
            if (bad.where == 0u)
                GA2T_CHECK(getF(kObjects + 0x10u) == 8.0f);
            if (bad.where == 2u)
                GA2T_CHECK(getF(kMaterials + 0xcu) == 6.0f);
            if (bad.where == 4u)
                GA2T_CHECK(getF(kSubs + 0x14u) == 6.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185AnimUpdate);

    int runW185EffectModelAnim()
    {
        const int before = counters().failures;
        EnvGuard guard;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t shift = 0u;
#else
        constexpr uint32_t shift = 9u;
#endif
        const auto seedStrings = [] {
            putText(kData_Str_EffAnimAssertFormat_t185, "ASSERT: %s:%u: %s: EXPR='%s'\n");
            putText(kData_Str_EffAnimAssertFile_t185, "common/effectmodel.c");
            putText(kData_Str_EffAnimAssertFunction_t185, "EffectModelAnimUpdate");
            putText(kData_Str_EffAnimAssertExpr_t185, "FALSE");
        };
        // model kSelf: +4 the info block, +8 the node list; node i at kNodes + 0x40 i: +0xc object, +0x10 and +0x14 targets
        const auto seed = [](uint32_t state, float time, uint32_t objects, uint32_t materials) {
            put32(kSelf + 4u, kInfo);
            put32(kSelf + 8u, kNodes);
            put32(kInfo, state);
            putF(kInfo + 4u, time);
            put16x(kInfo + 8u, objects);
            put16x(kInfo + 0xau, materials);
            put32(kInfo + 0x1cu, kData);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                const uint32_t node = kNodes + 0x40u * i;
                put32(node + 0xcu, kObjects + 0x100u * i);
                put32(node + 0x10u, kMaterials + 0x20u * i);
                put32(node + 0x14u, kSubs + 0x80u * i);
                put32(node + 0x18u, node + 0x40u);
            }
        };

        { // nothing to do
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            EffectModelAnimUpdate(gptr<void>(0u), 1.0f);
            for (unsigned missing = 0; missing < 2u; ++missing)
            {
                seed(1u, 0.25f, 1u, 1u);
                put32(missing == 0u ? kInfo : kSelf + 8u, 0u);
                const std::vector<uint8_t> image(mem(kInfo), mem(kInfo) + 0x20u);
                EffectModelAnimUpdate(gptr<void>(kSelf), 1.0f);
                GA2T_CHECK(std::memcmp(mem(kInfo), image.data(), image.size()) == 0);
            }
        }

        for (const Clock &c : kClocks)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            Stream s;
            s.prologue(c.frames);
            seed(c.state, c.time, 0u, 0u);
            EffectModelAnimUpdate(gptr<void>(kSelf), c.dt);
            GA2T_CHECK(get32(kInfo + 4u) == floatBitsOf(c.expected));
            GA2T_CHECK(get32(kInfo) == c.expectedState);
        }

        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            seedStdout();
            seedStrings();
            clearBreak(env);
            std::memset(mem(kObjects), kFill, 4u * 0x100u);
            std::memset(mem(kMaterials), kFill, 4u * 0x20u);
            std::memset(mem(kSubs), kFill, 4u * 0x80u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kObjects + 0x100u * i, i == 1u ? 1u : 2u);
            Stream s;
            s.prologue(600u);
            s.node(0u, 12u);
            for (uint32_t type = 0; type < 10u; ++type)
                s.scalar(type, 100.0f + static_cast<float>(type));
            s.channelHead(3u, 0u);
            s.quat(7.0f);
            s.node(0u, 2u);
            s.scalar(0u, 5.0f);
            s.scalar(1u, 6.0f);
            s.node(1u, 1u);
            s.quat(3.0f);
            // material 0: a type 9 channel; the header flag set, so one channel block for the object at +0x14
            put16x(s.chunk(0x10u), 1u);
            put16x(s.chunk(0x10u) + 2u, 2u);
            s.scalar(9u, 42.0f);
            s.channelHead(9u, 0u);
            {
                const uint32_t p = s.chunk(0x10u);
                put16x(p + 2u, 11u);
                for (uint32_t type = 0; type < 9u; ++type)
                    s.scalar(type, 200.0f + static_cast<float>(type));
                s.scalar(9u, 1.0f);
                s.scalar(9u, 2.0f);
            }
            // material 1: header flag clear, nothing follows
            put16x(s.chunk(0x10u), 0u);
            put16x(s.chunk(0x10u) + 2u, 0u);
            // material 2: flag set, no channels
            put16x(s.chunk(0x10u), 1u);
            put16x(s.chunk(0x10u) + 2u, 0u);
            put16x(s.chunk(0x10u) + 2u, 0u);

            seed(1u, 0.25f, 3u, 3u);
            const std::vector<uint8_t> turned0 = quatOf(103.0f, 104.0f, 105.0f);
            EffectModelAnimUpdate(gptr<void>(kSelf), 0.25f);

            GA2T_CHECK(get32(kInfo + 4u) == floatBitsOf(0.5f) && get32(kInfo) == 1u);
            for (uint32_t type = 0; type < 10u; ++type)
                GA2T_CHECK(get32(kObjects + kFieldOf[type]) == floatBitsOf(100.0f + static_cast<float>(type)));
            checkQuat(kObjects, turned0);
            // The original stores a single-key quaternion at +0, +0x10, +0x20 and +0x30 of the output (object + 0x40).
            // Object 0's euler conversion then rewrites +0x40..+0x4c; 8, 9, 10 of its quaternion 7,8,9,10 stay.
            GA2T_CHECK(getF(kObjects + 0x50u) == 8.0f && getF(kObjects + 0x60u) == 9.0f && getF(kObjects + 0x70u) == 10.0f);
            GA2T_CHECK(get32(kObjects + 0x100u) == 1u && allBytes(kObjects + 0x104u, 0xfcu, kFill)); // skipped
            GA2T_CHECK(getF(kObjects + 0x240u) == 3.0f && getF(kObjects + 0x250u) == 4.0f &&
                       getF(kObjects + 0x260u) == 5.0f && getF(kObjects + 0x270u) == 6.0f);
            GA2T_CHECK(allBytes(kObjects + 0x244u, 0xcu, kFill) && allBytes(kObjects + 0x254u, 0xcu, kFill) &&
                       allBytes(kObjects + 0x264u, 0xcu, kFill));
            GA2T_CHECK(allBytes(kObjects + 0x304u, 0xfcu, kFill));
            GA2T_CHECK(get32(kMaterials + 0xcu) == floatBitsOf(42.0f));
            GA2T_CHECK(allBytes(kMaterials + 0x20u, 0x60u, kFill));
            for (uint32_t type = 0; type < 9u; ++type)
                GA2T_CHECK(get32(kSubs + kFieldOf[type]) == floatBitsOf(200.0f + static_cast<float>(type)));
            GA2T_CHECK(allBytes(kSubs + 4u, 0xcu, kFill) && allBytes(kSubs + 0x80u, 0x180u, kFill));
            GA2T_CHECK(printed().empty() && env.ctx.cop0_epc == 0u);
            GA2T_CHECK(env.preserved());
        }

        struct Bad
        {
            unsigned where;
            uint32_t line, offset;
        };
        for (const Bad &bad : {Bad{0u, 0x551u, 0x320u}, Bad{1u, 0x58cu, 0x428u}, Bad{2u, 0x5a1u, 0x494u},
                               Bad{3u, 0x5c9u, 0x520u}, Bad{4u, 0x5fbu, 0x638u}})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return 1;
            env.prepare();
            seedStdout();
            seedStrings();
            clearBreak(env);
            std::memset(mem(kObjects), kFill, 0x50u);
            put32(kObjects, 2u);
            std::memset(mem(kSubs), kFill, 0x80u);
            put32(kMaterials + 0xcu, 0x11111111u);
            Stream s;
            s.prologue(600u);
            s.node(1u, bad.where == 0u ? 2u : 0u);
            if (bad.where == 0u)
            {
                s.scalar(11u, 9.0f);
                s.scalar(0u, 8.0f);
            }
            put16x(s.chunk(0x10u), 1u);
            put16x(s.chunk(0x10u) + 2u, bad.where == 1u || bad.where == 2u ? 2u : 0u);
            if (bad.where == 1u)
            {
                s.channelHead(10u, 1u);
                s.channelHead(0u, 0u);
            }
            if (bad.where == 2u)
            {
                s.scalar(3u, 4.0f);
                s.scalar(9u, 6.0f);
            }
            {
                const uint32_t p = s.chunk(0x10u);
                put16x(p + 2u, bad.where >= 3u ? 2u : 0u);
            }
            if (bad.where == 3u)
            {
                s.channelHead(10u, 1u);
                s.channelHead(0u, 0u);
            }
            if (bad.where == 4u)
            {
                s.scalar(11u, 4.0f);
                s.scalar(1u, 6.0f);
            }
            seed(1u, 0.25f, 1u, 1u);
            EffectModelAnimUpdate(gptr<void>(kSelf), 0.25f);
            GA2T_CHECK(printed() == assertText("common/effectmodel.c", "EffectModelAnimUpdate", bad.line + shift));
            GA2T_CHECK(brokeAt(env, kAddr_EffectModelAnimUpdate + bad.offset));
            if (bad.where == 0u)
                GA2T_CHECK(getF(kObjects + 0x10u) == 8.0f);
            if (bad.where == 2u)
                GA2T_CHECK(getF(kMaterials + 0xcu) == 6.0f);
            if (bad.where == 4u)
                GA2T_CHECK(getF(kSubs + 0x14u) == 6.0f);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW185EffectModelAnim);
} // namespace tests
GA2_END_DISC_NS

// t143: art-free tests of C00763 (angle routine), C02990 (node recycler), C00776 (root node stamp), C05238 (_sdrCB), C04469 (hash
// taker) and C04744 (view rows). Same conventions as w_t143_tests.cpp: stub handlers for indirect calls, guest entry and C++ call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t143.h"
#include "w_t115_support.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        uint64_t sext(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
        std::vector<uint8_t> image(uint32_t at, uint32_t size) { return std::vector<uint8_t>(mem(at), mem(at) + size); }
        uint32_t upperHalf(uint32_t address) { return (address + 0x8000u) & 0xffff0000u; }

        // ------------------------------------------------------------------------------------------------- C00763
        using Vec4 = std::array<float, 4>;
        constexpr uint32_t kA = 0x00900000u, kB = 0x00900040u, kWork = 0x00900100u;

        Vec4 normalised(const Vec4 &v)
        {
            float x = v[0] * v[0];
            const float y = v[1] * v[1], z = v[2] * v[2];
            x = x + y;
            x = x + z;
            const float len = sqrtf(fabsf(x));
            const float inv = len != 0.0f ? 1.0f / len : 3.402823466e+38f;
            return {v[0] * inv, v[1] * inv, v[2] * inv, 0.0f};
        }
        float expectedAngle(const Vec4 &a, const Vec4 &b)
        {
            const Vec4 na = normalised(a), nb = normalised(b);
            std::memcpy(mem(kWork), na.data(), 16);
            std::memcpy(mem(kWork + 16u), nb.data(), 16);
            const float c = sceVu0InnerProduct(gptr<float>(kWork), gptr<float>(kWork + 16u));
            const float f12 = sqrtf(fabsf(1.0f - c * c));
            return Libc_Atan2fWrapper_C05484(f12, c);
        }
    }

    int runW143AngleCopy()
    {
        const int before = counters().failures;
        const std::vector<std::pair<Vec4, Vec4>> cases = {
            {{1, 0, 0, 5}, {0, 1, 0, -7}}, {{1, 2, 3, 9}, {-3, 2, 1, 0}}, {{0.5f, 0.25f, 0.125f, 1}, {0.5f, 0.25f, 0.125f, 2}},
            {{1, 0, 0, 0}, {-1, 0, 0, 0}}, {{0, 0, 0, 1}, {1, 2, 3, 4}}, {{-2, -3, -5, 1}, {7, 11, 13, 1}}, {{3, 4, 0, 0}, {4, 3, 0, 0}},
        };
        for (bool guest : {true, false})
            for (const auto &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                std::memcpy(mem(kA), c.first.data(), 16);
                std::memcpy(mem(kB), c.second.data(), 16);
                const float expect = expectedAngle(c.first, c.second);
                const std::vector<uint8_t> inputs(mem(kA), mem(kA) + 0x60u);
                float got;
                if (guest)
                {
                    env.ctx.pc = kAddr_Common_AngleBetweenVectorsCopy_C00763;
                    set(env.ctx, 4u, kA);
                    set(env.ctx, 5u, kB);
                    ::ga2::abi::callin<&Common_AngleBetweenVectorsCopy_C00763, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                    got = env.ctx.f[0];
                }
                else
                {
                    env.ctx.pc = 0x00400100u;
                    got = Common_AngleBetweenVectorsCopy_C00763(gptr<void>(kA), gptr<void>(kB));
                }
                GA2T_CHECK(floatBitsOf(got) == floatBitsOf(expect));
                GA2T_CHECK(std::memcmp(mem(kA), inputs.data(), 0x60u) == 0);
                GA2T_CHECK(env.preserved() && (!guest || env.ctx.pc == kReturn));
                GA2T_CHECK(get64(kStack - 0x30u + 0x20u) == kReturn);
                const Vec4 na = normalised(c.first), nb = normalised(c.second);
                GA2T_CHECK(std::memcmp(mem(kStack - 0x30u), na.data(), 16) == 0);
                GA2T_CHECK(std::memcmp(mem(kStack - 0x20u), nb.data(), 16) == 0);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143AngleCopy);

    // ------------------------------------------------------------------------------------------------------- C02990
    namespace
    {
        constexpr uint32_t kList = 0x00900000u, kNode = 0x00900200u, kPrev = 0x00900400u, kNext = 0x00900600u, kNodeVt = 0x00900800u,
                           kFreeOld = 0x00900a00u;
        uint32_t g_effectNode = 0, g_effectValue = 0;
        void rewriteFade(unsigned, R5900Context *) { put32(g_effectNode + 0x40u, g_effectValue); }

        void recycleCase(bool guest, uint32_t tBits, bool hasPrev, bool hasNext, bool changeDuringCall)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            std::memset(mem(kList), 0x5A, 0xC00);
            put32(kList + 0x68u, kFreeOld);
            put32(kList + 0x6Cu, kNode);
            put32(kNode + 0x40u, tBits);
            put32(kNode + 0x44u, 0xDEADBEEFu);
            put32(kNode + 0x70u, hasPrev ? kPrev : 0u);
            put32(kNode + 0x74u, hasNext ? kNext : 0u);
            put32(kNode + 0x78u, kNodeVt);
            put16(kNodeVt + 0x18u, static_cast<uint16_t>(-0x30));
            put32(kNodeVt + 0x1Cu, stubAddress(0));
            put32(kPrev + 0x70u, 0x11u);
            put32(kPrev + 0x74u, kNode);
            put32(kNext + 0x70u, kNode);
            put32(kNext + 0x74u, 0x22u);
            uint32_t effective = tBits;
            if (changeDuringCall)
            {
                g_effectNode = kNode;
                g_effectValue = 0x3F000000u; // 0.5
                stubs().effect = &rewriteFade;
                effective = g_effectValue;
            }
            invoke<&Game_RecycleFadedNode_C02990>(env, guest, kAddr_Game_RecycleFadedNode_C02990, gptr<void>(kList), gptr<void>(kNode));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u);
            if (!seen.empty())
            {
                GA2T_CHECK(static_cast<uint32_t>(seen[0].a0) == kNode - 0x30u);
                GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x20u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == pattern(17) && seen[0].frame[2] == kReturn);
            }
            const float t = floatOf(effective), limit = floatOf(0x3E999999u);
            const float fade = 1.0f - t / limit;
            GA2T_CHECK(get32(kNode + 0x44u) == floatBitsOf(fade));
            const bool unlink = limit <= t;
            if (!unlink)
            {
                GA2T_CHECK(get32(kList + 0x68u) == kFreeOld && get32(kList + 0x6Cu) == kNode);
                GA2T_CHECK(get32(kNode + 0x74u) == (hasNext ? kNext : 0u));
            }
            else
            {
                GA2T_CHECK(get32(kList + 0x68u) == kNode);
                GA2T_CHECK(get32(kNode + 0x74u) == kFreeOld);
                GA2T_CHECK(get32(kNode + 0x70u) == (hasPrev ? kPrev : 0u));
                if (!hasPrev && !hasNext)
                    GA2T_CHECK(get32(kList + 0x6Cu) == 0u);
                if (hasPrev && !hasNext)
                    GA2T_CHECK(get32(kPrev + 0x74u) == 0u && get32(kList + 0x6Cu) == kNode);
                if (!hasPrev && hasNext)
                    GA2T_CHECK(get32(kList + 0x6Cu) == kNext && get32(kNext + 0x70u) == 0u);
                if (hasPrev && hasNext)
                    GA2T_CHECK(get32(kNext + 0x70u) == kPrev && get32(kPrev + 0x74u) == kNext && get32(kList + 0x6Cu) == kNode);
            }
            GA2T_CHECK(env.preserved());
            GA2T_CHECK(!guest || env.ctx.pc == kReturn);
        }
    }

    int runW143RecycleFadedNode()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (const uint32_t t : {0x3DCCCCCDu, 0x00000000u, 0x3E999998u, 0x3E999999u, 0x3E99999Au, 0x3F800000u, 0x40200000u, 0xBF000000u})
                for (bool prev : {false, true})
                    for (bool next : {false, true})
                        recycleCase(guest, t, prev, next, false);
        for (bool guest : {true, false})
            for (bool prev : {false, true})
                recycleCase(guest, 0x3DCCCCCDu, prev, true, true); // the fade is read after the call (a value below the limit becomes 0.5)
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143RecycleFadedNode);

    // ------------------------------------------------------------------------------------------------------- C00776
    namespace
    {
        constexpr uint32_t kRegion = 0x00901000u, kX = 0x00901100u, kY = 0x00901200u, kRoot = 0x00901300u, kNextNode = 0x00901500u,
                           kGlobalNode = 0x00901700u;
        constexpr int32_t kStampG = 10;

        struct RootCase
        {
            int depth = 0; // 0: the argument is the root, 1: one parent, 2: two parents
            int32_t rootStamp = 0;
            uint32_t callback = 0;
            uint32_t busy = 0;
            int32_t callbackArgument = 0x1234;
            uint32_t rootOffset = 0; // the root node lies at kRoot + rootOffset (the copy masks the low four bits)
            bool argIsCurrent = false; // the argument node already carries the global stamp
        };
        void rootCase(bool guest, const RootCase &c)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            std::memset(mem(kRegion), 0x5A, 0x1000u);
            const uint32_t root = kRoot + c.rootOffset;
            const uint32_t base = root & ~15u;
            put32(kData_Word_C00776_Stamp_t143, static_cast<uint32_t>(kStampG));
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                put32(base + i, 0x1000u + i);
            const uint32_t arg = c.depth == 0 ? root : kX;
            if (c.depth >= 1)
            {
                put32(kX + 0x80u, c.depth == 1 ? root : kY);
                put32(kX + 0x8Cu, static_cast<uint32_t>(c.argIsCurrent ? kStampG : 3));
                if (c.depth == 2)
                    put32(kY + 0x80u, root);
                put32(kY + 0x8Cu, 0x99u);
            }
            put32(root + 0x80u, 0u);
            put32(root + 0x8Cu, static_cast<uint32_t>(c.depth == 0 && c.argIsCurrent ? kStampG : c.rootStamp));
            put32(root + 0x88u, kNextNode);
            put32(root + 0x90u, c.callback);
            put32(root + 0x94u, static_cast<uint32_t>(c.callbackArgument));
            put32(root + 0x98u, c.busy);
            // the next node: stamp 8 (below the global 10, not below the old stamps used here), the parent's matrix is the identity
            put32(kNextNode + 0x80u, kGlobalNode);
            put32(kNextNode + 0x84u, 0u);
            put32(kNextNode + 0x88u, 0u);
            put32(kNextNode + 0x8Cu, 8u);
            put32(kNextNode + 0x90u, 0u);
            const float rows[16] = {1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f, 8.5f, 9.5f, 10.5f, 11.5f, 12.5f, 13.5f, 14.5f, 15.5f, 16.5f};
            std::memcpy(mem(kNextNode), rows, 64);
            const float identity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
            std::memcpy(mem(kGlobalNode + 0x40u), identity, 64);
            const std::vector<uint8_t> before = image(kRegion, 0x1000u);
            stubs().peekAddress = root + 0x98u;
            stubs().results[0] = {0};
            invoke<&Common_UpdateRootNodeStamp_C00776>(env, guest, kAddr_Common_UpdateRootNodeStamp_C00776, gptr<void>(arg));
            const auto &seen = stubs().seen;
            if (c.argIsCurrent)
            {
                // nothing happens; s1 is not restored (it keeps the LUI half of the global's address), s0 and ra are
                GA2T_CHECK(image(kRegion, 0x1000u) == before);
                GA2T_CHECK(seen.empty());
                GA2T_CHECK(get(env.ctx, 17u) == sext(static_cast<int32_t>(upperHalf(kData_Word_C00776_Stamp_t143))));
                GA2T_CHECK(get(env.ctx, 16u) == pattern(16) && get(env.ctx, 31u) == kReturn && get(env.ctx, 29u) == kStack);
                return;
            }
            GA2T_CHECK(env.preserved());
            GA2T_CHECK(!guest || env.ctx.pc == kReturn);
            GA2T_CHECK(get32(root + 0x8Cu) == static_cast<uint32_t>(kStampG));
            const bool copied = c.rootStamp == 0;
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                GA2T_CHECK(get32(base + 0x40u + i) == (copied ? 0x1000u + i : 0x5A5A5A5Au));
            // the next node: the second argument of C00778 is the global (zero root stamp) or the old stamp
            GA2T_CHECK(get32(kNextNode + 0x8Cu) == static_cast<uint32_t>(kStampG));
            for (uint32_t i = 0; i < 16u; ++i)
                GA2T_CHECK(get32(kNextNode + 0x40u + i * 4u) == (copied ? floatBitsOf(rows[i]) : 0x5A5A5A5Au));
            const bool called = copied && c.callback != 0u && c.busy == 0u;
            GA2T_CHECK(seen.size() == (called ? 1u : 0u));
            if (called && !seen.empty())
            {
                GA2T_CHECK(static_cast<uint32_t>(seen[0].a0) == root);
                GA2T_CHECK(seen[0].a1 == sext(c.callbackArgument));
                GA2T_CHECK(seen[0].peek == 1u);
                GA2T_CHECK(static_cast<uint32_t>(seen[0].sp) == kStack - 0x20u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == pattern(17) && seen[0].frame[2] == kReturn);
            }
            GA2T_CHECK(get32(root + 0x98u) == (copied && c.callback != 0u && c.busy == 0u ? 0u : c.busy));
        }
    }

    int runW143RootNodeStamp()
    {
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            for (const int depth : {0, 1, 2})
            {
                RootCase e;
                e.depth = depth;
                e.argIsCurrent = true;
                rootCase(guest, e);
                RootCase d;
                d.depth = depth;
                rootCase(guest, d); // copy, no callback
                d.rootOffset = 8u;
                rootCase(guest, d);
                d.rootOffset = 0;
                d.rootStamp = 5; // not copied: the old stamp goes to C00778
                rootCase(guest, d);
                d.rootStamp = -3;
                rootCase(guest, d);
                d.rootStamp = 0;
                d.callback = stubAddress(0);
                rootCase(guest, d);
                d.callbackArgument = -5;
                rootCase(guest, d);
                d.busy = 1;
                rootCase(guest, d);
                d.rootStamp = 5;
                d.busy = 0;
                rootCase(guest, d);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW143RootNodeStamp);
}
GA2_END_DISC_NS

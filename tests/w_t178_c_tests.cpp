// t178: art-free tests of the event atomic drawing (C03687). The GS helpers, the classification and AxlAtomicRender run for
// real; the render callback is a stub that records what it would draw. The expected event list is written out from the
// listing: every GS register write (read back from the packet) and every render with the Z selector and the colour record.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t178.h"
#include "ga2/data_addr_wave_t115.h"
#include "w_t178_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t178c
    {
        using ::ga2::gptr;
        using namespace ::t115test;
        using t178::kBlk80;
        using t178::kBuf;

        constexpr uint32_t kSelf = 0x00900000u, kOther = 0x00901000u, kView = 0x00902000u, kObjectA = 0x00903000u;
        constexpr uint32_t kNode = 0x00904000u, kPlanes = 0x00905000u;
        constexpr uint32_t kAtomics = 0x00910000u, kGeometry = 0x00920000u, kBounds = 0x00940000u;
        constexpr uint32_t kShadow = kData_SlotWords_7f8df0;

        // one event: a GS register write (kind 0: a = register, b = value) or a render (kind 1: a = atomic, b = selector)
        using Event = std::vector<uint64_t>;
        std::vector<Event> g_events;
        uint32_t g_parsed = 0;

        void parsePackets()
        {
            const uint32_t end = get32(kBlk80 + 0xcu);
            if (end == 0u)
                return;
            while (g_parsed < end)
            {
                const uint32_t count = static_cast<uint32_t>(get64(g_parsed) & 0x7fffu);
                for (uint32_t i = 0; i < count; ++i)
                    g_events.push_back({0u, get64(g_parsed + 24u + 16u * i), get64(g_parsed + 16u + 16u * i)});
                g_parsed += 16u * (count + 1u);
            }
        }
        Event renderEvent(uint64_t atomic, uint32_t selector, const std::array<uint64_t, 2> &first,
                          const std::array<uint64_t, 2> &second)
        {
            return {1u, atomic, selector, first[0], first[1], second[0], second[1]};
        }
        uint32_t atomicAt(uint32_t n) { return kAtomics + 0x40u * n; }
        uint32_t recordOf(uint32_t n) { return kGeometry + 0x40u * n + 0x10u; }

        void onStub(unsigned stub, R5900Context *ctx)
        {
            if (stub != 0u)
                return;
            parsePackets();
            const uint32_t atomic = static_cast<uint32_t>(get(*ctx, 4u));
            const uint32_t record = recordOf((atomic - kAtomics) / 0x40u);
            g_events.push_back(renderEvent(atomic, get32(kShadow + 0x118u), {get64(record), get64(record + 8u)},
                                           {get64(record + 0x20u), get64(record + 0x28u)}));
        }

        struct Case
        {
            float viewY = 80.0f;
            int64_t whole = 0;
            uint32_t flags = 0xffu;
            bool other = false;
            float otherBelow = 30.0f, otherNear = 10.0f; // other +0x31c / +0x320
            bool classify = false, zSelect = false, logged = false, present = true;
            uint32_t selected = 3u, maskA = 0u, maskB = 0u;
            int32_t extra = 0;    // +0x314
            uint32_t ninth = 4u; // the order table's last kind
        };

        // what the drawing should be, in the order of the listing
        struct Model
        {
            const Case &c;
            std::vector<Event> events;
            uint32_t selector = 0, on = 0, off = 0;
            explicit Model(const Case &cc) : c(cc) {}
            void reg(uint64_t number, uint64_t value) { events.push_back({0u, number, value}); }
            void frameMask(uint32_t mask) { reg(0x4cu, static_cast<uint64_t>(mask) << 32); }
            void zContext(uint32_t enable, uint32_t mode, uint32_t write)
            {
                reg(0x47u, static_cast<uint64_t>(enable != 0u ? mode : 1u) << 17);
                reg(0x4eu, write != 0u ? 0ull : 1ull << 32);
            }
            static uint32_t classOf(uint32_t n) { return n % 3u; } // the sphere of atomic n: 0 out, 1 cut, 2 inside
            bool admit(uint32_t n)
            {
                if (c.classify)
                {
                    if (classOf(n) == 0u)
                        return false;
                    selector = (c.zSelect && classOf(n) == 1u) ? 1u : 0u;
                }
                (selector != 0u ? on : off) += 1u;
                return true;
            }
            static std::array<uint64_t, 2> quad(float a, float b, float cc, float d)
            {
                return {floatBitsOf(a) | (static_cast<uint64_t>(floatBitsOf(b)) << 32),
                        floatBitsOf(cc) | (static_cast<uint64_t>(floatBitsOf(d)) << 32)};
            }
            static std::array<uint64_t, 2> first(uint32_t n, float alpha)
            {
                return quad(100.0f + static_cast<float>(n), 2.0f, 3.0f, alpha);
            }
            static std::array<uint64_t, 2> second(uint32_t n) { return quad(200.0f + static_cast<float>(n), 5.0f, 6.0f, 7.0f); }
            void scaled(uint32_t n, float alpha)
            {
                events.push_back(renderEvent(atomicAt(n), selector, first(n, alpha == 1.0f ? 0.5f : 0.5f * alpha), second(n)));
            }
        };

        void seedAtomic(uint32_t n)
        {
            const uint32_t a = atomicAt(n), geometry = kGeometry + 0x40u * n, record = recordOf(n);
            const uint32_t bounds = kBounds + 0x40u * n;
            put32(a, 1u);
            put32(a + 0xcu, kObjectA);
            put32(a + 0x10u, kNode);
            put32(a + 0x14u, geometry);
            put32(a + 0x18u, bounds);
            const float firstValues[4] = {100.0f + static_cast<float>(n), 2.0f, 3.0f, 0.5f};
            const float secondValues[4] = {200.0f + static_cast<float>(n), 5.0f, 6.0f, 7.0f};
            std::memcpy(mem(record), firstValues, 16u);
            std::memcpy(mem(record + 0x20u), secondValues, 16u);
            // the first plane is x: centre 5 is outside, 0 cuts it, -5 is inside (radius 1)
            const float centre[4] = {Model::classOf(n) == 0u ? 5.0f : Model::classOf(n) == 1u ? 0.0f : -5.0f, 0.0f, 0.0f,
                                     1.0f};
            std::memcpy(mem(bounds + 0x18u), centre, 12u);
            put32(bounds + 0x24u, floatBitsOf(1.0f));
        }

        void run(const Case &c, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            t178::packetState();
            std::memset(mem(kShadow), 0, 0x180u);
            put32(kData_Obj_C04725 + 0x4cu, 1u);
            put32(kObjectA + 0x18u, stubAddress(1));
            put32(kObjectA + 0x70u, stubAddress(0));
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kNode + 0x70u + 0x14u * i, floatBitsOf(1.0f));
            put32(kPlanes, floatBitsOf(1.0f));
            for (uint32_t p = 1; p < 6u; ++p)
                put32(kPlanes + 0x10u * p + 0xcu, floatBitsOf(-100.0f));

            const auto putF = [](uint32_t a, float f) { put32(a, floatBitsOf(f)); };
            putF(kSelf + 4u, 100.0f);
            putF(kSelf + 0x320u, 10.0f); // top 90
            putF(kSelf + 0x31cu, 30.0f); // bottom 70
            putF(kOther + 4u, 100.0f);
            putF(kOther + 0x320u, c.otherNear);
            putF(kOther + 0x31cu, c.otherBelow);
            putF(kView + 4u, c.viewY);
            put32(kSelf + 0x10u, c.present ? 1u : 0u);
            put32(kSelf + 0x318u, c.selected);
            put32(kSelf + 0x324u, c.other ? kOther : 0u);
            put32(kSelf + 0x328u, c.flags);
            put32(kSelf + 0x314u, static_cast<uint32_t>(c.extra));
            put32(kData_Word_Classify_C03687, c.classify ? 1u : 0u);
            put32(kData_Word_ZSelect_C03687, c.zSelect ? 7u : 0u);
            put32(kData_Word_CountOn_C03687, 1000u);
            put32(kData_Word_CountOff_C03687, 2000u);
            put32(kData_Word_LogA_C03687, 5u);
            put32(kData_Word_LogA_C03687 + 4u, c.logged ? 5u : 6u);
            put32(kData_Obj_Log_C03687 + 0x14u, 0u); // the log is off: the arguments are only spilled
            const uint32_t order[8] = {1u, 3u, 6u, 5u, 7u, 0u, 2u, c.ninth};
            for (uint32_t i = 0; i < 8u; ++i)
                put32(kData_Tbl_Order_C03687 + 4u * i, order[i]);
            for (uint32_t row = 0; row < 3u; ++row)
                for (uint32_t column = 0; column < 2u; ++column)
                    for (uint32_t i = 0; i < 8u; ++i)
                        putF(kData_Tbl_Colours_C03687 + 32u * (row * 2u + column) + 4u * i,
                             static_cast<float>(1000u * (row * 2u + column + 1u) + i));

            // atomics: kind k, slot i (three slots per kind), and the +0x214 list; atomic numbers are kind * 16 + i
            uint32_t next = 0;
            const uint32_t slots[3] = {1u, 3u, 15u};
            std::array<std::array<uint32_t, 3>, 10> number{};
            for (uint32_t kind = 0; kind < 10u; ++kind)
                for (uint32_t s = 0; s < 3u; ++s)
                {
                    number[kind][s] = next;
                    seedAtomic(next);
                    // kind k >= 8 reads the slots of kind k - 8 shifted by one, so a case with such a kind fills only it and kind 0
                    if (c.ninth < 8u ? kind < 8u : (kind == 0u || kind == c.ninth))
                        put32(kSelf + 0x14u + 4u * kind + 0x20u * slots[s], atomicAt(next));
                    ++next;
                }
            std::vector<uint32_t> extras;
            for (int32_t i = 0; i < c.extra; ++i)
            {
                seedAtomic(next);
                put32(kSelf + 0x214u + 4u * static_cast<uint32_t>(i), i == 1 ? 0u : atomicAt(next));
                if (i != 1)
                    extras.push_back(next);
                ++next;
            }
            // (the sixteen slots of kinds 0..7 end below +0x214)

            // ---- expected
            Model m(c);
            bool drawn = c.present;
            float alpha = 1.0f, soft = 1.0f;
            const auto fade = [&](float near, float below) {
                const float top = 100.0f - near, bottom = 100.0f - below;
                if (top <= c.viewY)
                    return 0.0f;
                if (!(bottom < c.viewY))
                    return 1.0f;
                return (top - c.viewY) / (top - bottom);
            };
            if (drawn && c.whole == 0)
            {
                alpha = fade(10.0f, 30.0f);
                drawn = alpha != 0.0f;
                soft = alpha;
                if (drawn && alpha == 1.0f && c.other)
                {
                    const float share = fade(c.otherNear, c.otherBelow);
                    if (share == 1.0f)
                        drawn = false;
                    else if (0.0f < share)
                        soft = 1.0f - share;
                }
            }
            if (drawn)
            {
                m.selector = c.zSelect ? 1u : 0u;
                m.reg(0x42u, 0x44u);
                if ((c.flags & 0x20u) != 0u)
                {
                    m.frameMask(0xff000000u);
                    m.zContext(1u, 2u, 1u);
                    for (const uint32_t n : extras)
                        if (m.admit(n))
                            m.scaled(n, alpha);
                }
                for (uint32_t g = 0; g < 8u; ++g)
                {
                    const uint32_t kind = order[g];
                    if ((c.flags & (1u << kind)) == 0u)
                        continue;
                    float level = alpha;
                    uint32_t column = 0u;
                    if (kind == 2u || kind == 3u || kind == 4u || kind == 7u)
                    {
                        level = soft * 0.75f;
                        m.frameMask(level < 0.1f ? 0xff000000u : 0u);
                        m.zContext(0u, 2u, 0u);
                        column = 1u;
                    }
                    else
                    {
                        m.zContext(1u, 2u, (kind == 5u || kind == 6u) ? 0u : 1u);
                        m.frameMask(0xff000000u);
                        column = kind >= 8u ? 2u : 0u;
                    }
                    for (uint32_t s = 0; s < 3u; ++s)
                    {
                        const uint32_t n = number[kind][s], i = slots[s];
                        if (!m.admit(n))
                            continue;
                        if (column == 2u)
                        {
                            m.scaled(n, level);
                            continue;
                        }
                        uint32_t row = 0u;
                        if (c.selected == i)
                        {
                            if (((c.maskA | c.maskB) >> i) & 1u)
                            {
                                m.reg(0x42u, 0x48u);
                                row = 1u;
                            }
                        }
                        else if ((c.maskA >> i) & 1u)
                            row = 2u;
                        const float base = static_cast<float>(1000u * (row * 2u + column + 1u));
                        m.events.push_back(renderEvent(atomicAt(n), m.selector,
                                                       Model::quad(base, base + 1.0f, base + 2.0f, level),
                                                       Model::quad(base + 4.0f, base + 5.0f, base + 6.0f, base + 7.0f)));
                        if (c.selected == i)
                            m.reg(0x42u, 0x44u);
                    }
                }
                m.frameMask(0u);
            }

            g_events.clear();
            g_parsed = kBuf + 0x10u;
            stubs().effect = &onStub;
            const std::vector<uint8_t> records(mem(kGeometry), mem(kGeometry) + 0x40u * next);
            env.prepare();
            const uint32_t sp = kStack - 0xb0u;
            std::memset(mem(sp - 0x30u), 0x77, 0x30u);
            const uint32_t planes = c.classify ? kPlanes : 0x00abcdefu;
            const uint64_t got = invoke<&Game_DrawEventAtomics_C03687>(
                env, guest, kAddr_Game_DrawEventAtomics_C03687, gptr<void>(kSelf), gptr<void>(kView), planes, c.maskA,
                c.maskB, c.whole);
            parsePackets();
            GA2T_CHECK(static_cast<int32_t>(got) == (drawn ? 1 : 0));
            GA2T_CHECK(g_events.size() == m.events.size());
            GA2T_CHECK(g_events == m.events);
            // every colour record is put back
            GA2T_CHECK(std::vector<uint8_t>(mem(kGeometry), mem(kGeometry) + 0x40u * next) == records);
            GA2T_CHECK(!guest || env.preserved());
            GA2T_CHECK(get(env.ctx, 29u) == kStack);
            GA2T_CHECK(get32(sp + 0x30u) == planes && get32(sp + 0x34u) == c.maskA && get32(sp + 0x38u) == c.maskB);
            if (guest)
            {
                GA2T_CHECK(get64(sp + 0x88u) == kReturn && get64(sp + 0x78u) == pattern(23u));
                for (uint32_t i = 0; i < 4u; ++i)
                    GA2T_CHECK(get32(sp + 0x90u + 8u * i) == 0x3f000000u + 20u + i);
            }
            GA2T_CHECK(get32(kData_Word_CountOn_C03687) == 1000u + m.on);
            GA2T_CHECK(get32(kData_Word_CountOff_C03687) == 2000u + m.off);
            if (drawn)
                GA2T_CHECK(get32(kShadow + 0x114u) == 1u);
            // The log call spills its arguments into the top of its 0x480 byte frame, right below this one. Later calls use
            // the same stack, so it is looked at only when nothing is drawn (and after a fill, when the line is off).
            const uint32_t log = sp - 0x480u + 0x450u;
            if (!drawn && c.present)
            {
                if (c.logged)
                    GA2T_CHECK(get64(log) == sx(c.maskA) && get64(log + 8u) == sx(c.maskB) &&
                               get64(log + 16u) == sx(c.selected) && get64(log + 24u) == 0u);
                else
                    GA2T_CHECK(get64(log) == 0x7777777777777777ull && get64(log + 8u) == 0x7777777777777777ull);
            }
            stubs().effect = nullptr;
        }
    }

    int runW178DrawEventAtomics()
    {
        using namespace t178c;
        const int before = ::ga2test::counters().failures;
        R5900Context *const old = ::ga2::g_env.ctx;
        std::vector<Case> cases;
        const auto with = [&](auto change) {
            Case c;
            change(c);
            cases.push_back(c);
        };
        with([](Case &c) { c.present = false; c.logged = true; });
        with([](Case &c) { c.viewY = 95.0f; c.logged = true; c.maskA = 0x80000002u; c.maskB = 0x80000008u; });
        with([](Case &c) { c.viewY = 95.0f; c.maskA = 0x80000002u; });
        // the fade by the view height: above the top, at it, inside the band, at the bottom, below
        for (const float y : {95.0f, 90.0f, 85.0f, 75.0f, 70.0f, 60.0f})
            with([&](Case &c) { c.viewY = y; c.flags = 0x3fu; c.extra = 3; });
        with([](Case &c) { c.viewY = 89.0f; }); // 0.05 * 0.75 is below 0.1: the 0.75 groups mask the colours
        with([](Case &c) { c.viewY = 95.0f; c.whole = 0x100000000ll; c.extra = 3; c.flags = 0xffu; });
        with([](Case &c) { c.viewY = 95.0f; c.whole = -1; c.logged = true; c.maskA = 0x80000002u; c.maskB = 0x80000008u; });
        // the other object: none of it, half, all of it
        with([](Case &c) { c.viewY = 60.0f; c.other = true; c.otherNear = 50.0f; c.otherBelow = 60.0f; });
        with([](Case &c) { c.viewY = 60.0f; c.other = true; c.otherNear = 30.0f; c.otherBelow = 50.0f; });
        with([](Case &c) { c.viewY = 60.0f; c.other = true; c.otherNear = 10.0f; c.otherBelow = 30.0f; });
        with([](Case &c) { c.viewY = 80.0f; c.other = true; c.otherNear = 30.0f; c.otherBelow = 50.0f; });
        // the masks and the selected slot
        with([](Case &c) { c.selected = 3u; c.maskA = 0x800au; c.maskB = 0u; });
        with([](Case &c) { c.selected = 3u; c.maskA = 0x8002u; c.maskB = 8u; });
        with([](Case &c) { c.selected = 15u; c.maskA = 0u; c.maskB = 0x8002u; });
        with([](Case &c) { c.selected = 1u; c.maskA = 8u; c.maskB = 0u; });
        with([](Case &c) { c.selected = 99u; c.maskA = 0x800au; });
        // classification and the depth selector
        for (const bool classify : {false, true})
            for (const bool zSelect : {false, true})
                with([&](Case &c) { c.classify = classify; c.zSelect = zSelect; c.extra = 4; c.flags = 0x1ffu; });
        // flags choose the groups; a list count of zero and below; a kind above seven keeps its colours
        with([](Case &c) { c.flags = 0u; });
        with([](Case &c) { c.flags = 0x20u; c.extra = -3; });
        with([](Case &c) { c.flags = 0x41u; c.extra = 0; });
        with([](Case &c) { c.ninth = 9u; c.flags = 0x200u; });
        with([](Case &c) { c.ninth = 9u; c.flags = 0x201u; c.viewY = 60.0f; });
        for (const bool guest : {true, false})
            for (const Case &c : cases)
                run(c, guest);
        ::ga2::g_env.ctx = old;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW178DrawEventAtomics);
}
GA2_END_DISC_NS

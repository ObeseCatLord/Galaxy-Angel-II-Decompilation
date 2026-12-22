// t179: _motionComp0 (C05292), _sceSifCmdIntrHdlr (C05859), CRearViewCamera::vfn_3 (C02632).
//
// _motionComp0 polls D9_CHCR (0x1000d400) bit 8. The runtime's scratchpad DMA never stays busy, so the busy turns are
// scripted (World::replay); dmaRefImage runs for real with a picture of no rows, so its four D9 stores mark its place.
#include "ga2/data_addr_n5_k.h"
#include "ga2/data_addr_wave_t170.h"
#include "ga2/data_addr_wave_t179.h"
#include "w_t179_support.h"

#include <cmath>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t179test;
    using ::ga2::gptr;

    namespace t179b
    {
        constexpr uint32_t kDec = 0x00a00000u, kDecSize = 0x1000u, kPic3 = 0x00b00000u, kPic2 = 0x00b00100u, kPic1 = 0x00b00200u,
                           kVec = 0x00b10000u, kSel = 0x00b11000u, kIn = 0x00b12000u, kOwner = 0x00b20000u, kTable = 0x00b21000u;
        constexpr uint32_t kCallback = 0x002bfb00u;

        inline std::string &message()
        {
            static std::string s;
            return s;
        }
        // the libmpeg error callback: (mpeg, {id, message}, argument)
        inline void errorCallback(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t data = static_cast<uint32_t>(get(*ctx, 5u));
            message() = reinterpret_cast<const char *>(mem(get32(data + 4u)));
            set(*ctx, 2u, 0x55u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        inline std::vector<uint64_t> &formatted() // format address, then the formatter's argument slots
        {
            static std::vector<uint64_t> v;
            return v;
        }
        // stands for the C library's formatter (recompiled): records its inputs and writes a marker into the buffer
        inline void formatterSpy(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t cursor = get32(static_cast<uint32_t>(get(*ctx, 5u)));
            const uint32_t slots = static_cast<uint32_t>(get(*ctx, 8u));
            formatted() = {get(*ctx, 7u)};
            for (unsigned i = 0; i < 5u; ++i)
                formatted().push_back(static_cast<uint64_t>(get32(slots + i * 8u)) |
                                      (static_cast<uint64_t>(get32(slots + i * 8u + 4u)) << 32u));
            std::memcpy(mem(cursor), "formatted", 10u);
            set(*ctx, 2u, 9u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        inline void seedDecoder(uint32_t width, uint32_t slot, uint32_t structure)
        {
            for (uint32_t o = 0; o < kDecSize; o += 4u)
                put32(kDec + o, 0x6d6d0000u + o);
            put32(kDec + 0x13cu, width);
            put32(kDec + 0x820u, slot);
            put32(kDec + 0x87cu, 0u);
            put32(kDec + 0x160u, 0u);
            put32(kDec + 0x130u, 0u);
            put32(kDec + 0x184u, structure);
            put32(kDec + 0x188u, 0u);
            put32(kDec + 0x830u, 0x2000u);
            put32(kDec + 0x1d0u, kPic3);
            put32(kDec + 0x1f0u, kPic2);
            put32(kDec + 0x1e0u, kPic1);
            put32(kDec + slot * 0x140u + 0x5a0u, 0x70000000u + 0x400u * (slot + 1u));
            const uint32_t pictures[3] = {kPic3, kPic2, kPic1};
            for (uint32_t i = 0; i < 3u; ++i)
            {
                put32(pictures[i], 0x00c00000u + 0x00100000u * i);
                put32(pictures[i] + 0x10u, 11u + 2u * i);
            }
        }
    }

    int runW179MotionComp()
    {
        using namespace t179b;
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        R5900Context &c = world.ctx;
        const auto row = [](uint32_t slot, uint32_t off) { return get32(kDec + slot * 0x140u + off); };
        const uint64_t mpeg = kDec;
        const auto dmaStart = [&](std::vector<Effect> &script, uint32_t slot) {
            append(script, {S(0x1000d480u, 0x70000000u + 0x400u * (slot + 1u)), S(0x1000d430u, kData_MpegRefTagBuffer),
                            S(0x1000d420u, 0u), S(0x1000d400u, 0x105u)});
        };
        const auto wait = [](unsigned busy) {
            std::vector<Effect> script(busy, L(0x1000d400u, 0x00000100u));
            script.push_back(L(0x1000d400u, 0xfffffeffu)); // only bit 8 counts
            return script;
        };

        struct Case
        {
            uint32_t width, slot, structure;
            int32_t address;
            int64_t skip, mode;
            uint64_t flags;
            uint32_t column, line; // address % width, address / width, worked out by hand
            unsigned busy;
        };
        const Case cases[] = {{7u, 1u, 3u, 100, 1, 1, 0x2u, 2u, 14u, 0u},
                              {7u, 0u, 2u, 100, 1, 2, 0x0u, 2u, 14u, 3u},
                              {7u, 1u, 1u, 100, 0, 3, 0x2u, 2u, 14u, 1u},
                              {45u, 0u, 3u, 317, 0x100000001ll, 0x100000001ll, 0x2u, 2u, 7u, 0u},
                              {45u, 1u, 2u, 317, 2, 2, 0x100000002ull, 2u, 7u, 2u},
                              {9u, 1u, 0u, -40, -1, 0x7fffffff00000003ll, 0x12u, static_cast<uint32_t>(-4), static_cast<uint32_t>(-4), 0u}};
        for (const Case &k : cases)
            for (const uint32_t predicted : {0u, 1u}) // flag bit 0: nothing to predict
            {
                const uint64_t flags = k.flags | predicted;
                seedDecoder(k.width, k.slot, k.structure);
                put32(kDec + k.slot * 0x140u + 0x6ccu, 0x77u);
                set(c, 29u, kSp);
                std::vector<Effect> script = wait(k.busy);
                if (predicted == 0u)
                    dmaStart(script, k.slot);
                int32_t result = -1;
                GA2T_CHECK(world.replay(script, [&] {
                    result = _motionComp0(mpeg, k.address, k.skip, flags, k.mode, 0u, 0u, 0u);
                }));
                GA2T_CHECK(result == 1);
                GA2T_CHECK(row(k.slot, 0x6d8u) == (predicted == 0u ? 1u : 0u));
                // _getAllRefs clears the row's slot count; without prediction it is not called
                GA2T_CHECK(row(k.slot, 0x6ccu) == (predicted == 0u ? 0u : 0x77u));
                GA2T_CHECK(row(k.slot, 0x6d4u) == (k.skip == 1 && (flags & 2u) != 0u ? 1u : 0u));
                GA2T_CHECK(row(k.slot, 0x6d0u) == predicted);
                const uint32_t picture = k.structure == 3u ? 0u : k.structure == 2u ? 1u : 2u;
                const uint32_t base = 0x00c00000u + 0x00100000u * picture, stride = 11u + 2u * picture;
                GA2T_CHECK(row(k.slot, 0x6c8u) == base + (k.column * stride + k.line) * 0x180u);
                const uint32_t other = k.slot ^ 1u;
                GA2T_CHECK(row(other, 0x6d8u) == 0x6d6d0000u + other * 0x140u + 0x6d8u);
                GA2T_CHECK(row(other, 0x6c8u) == 0x6d6d0000u + other * 0x140u + 0x6c8u);
                GA2T_CHECK(get32(kDec + 0x12cu) == 0x6d6d012cu);
                GA2T_CHECK(get(c, 29u) == kSp);
            }

        // what _getAllRefs receives: with a luma vector the descriptors depend on the column and line passed to it
        {
            const uint32_t slot = 1u, width = 7u;
            const uint64_t flags = 0x8u;
            const auto seed = [&] {
                seedDecoder(width, slot, 3u);
                put32(kDec + 0x87cu, 0u);
                put32(kDec + 0x1c8u, kPic3);
                put32(kVec, 14u);
                put32(kVec + 4u, 22u);
                set(c, 29u, kSp);
            };
            std::vector<uint8_t> want(kDecSize);
            seed();
            Mpeg_getAllRefs_C05291(mpeg, 2u << 4u, 14u << 4u, flags, 2, kVec, kSel, kIn);
            std::memcpy(want.data(), mem(kDec), kDecSize);
            const auto patch = [&](uint32_t off, uint32_t value) { std::memcpy(want.data() + slot * 0x140u + off, &value, 4); };
            patch(0x6d8u, 1u);
            patch(0x6d4u, 0u);
            patch(0x6d0u, 0u);
            patch(0x6c8u, 0x00c00000u + (2u * 11u + 14u) * 0x180u);
            seed();
            std::vector<Effect> script = wait(1u);
            // rows of the dmaRefImage chain = the slot count _getAllRefs left
            uint32_t rows;
            std::memcpy(&rows, want.data() + slot * 0x140u + 0x6ccu, 4);
            GA2T_CHECK(rows == 1u);
            int32_t result = -1;
            const std::vector<Effect> got = world.record([&] {
                result = _motionComp0(mpeg, 100, 0, flags, 2, kVec, kSel, kIn);
            });
            GA2T_CHECK(result == 1);
            GA2T_CHECK(std::memcmp(mem(kDec), want.data(), kDecSize) == 0);
        }

        // a mode outside 1..3 (low word): the message through the libmpeg error callback, +0x12c, result 0
        {
            GA2T_CHECK(world.runtime.registerFunction(kCallback, &errorCallback));
            GA2T_CHECK(world.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, &formatterSpy));
            for (const int64_t mode : {int64_t(0), int64_t(4), int64_t(-1), int64_t(0x100000000ll), int64_t(9)})
            {
                seedDecoder(7u, 1u, 3u);
                put32(kDec + 0x868u, kOwner);
                put32(kDec + 0xcu, 1u);
                put32(kOwner + 0x40u, kTable);
                put32(kTable + 0xcu, kCallback);
                put32(kTable + 0x10u, 0u);
                put32(kTable + 0x14u, 0u);
                std::vector<uint8_t> want(mem(kDec), mem(kDec) + kDecSize);
                const uint32_t one = 1u;
                std::memcpy(want.data() + 0x12cu, &one, 4);
                message().clear();
                set(c, 4u, mpeg);
                set(c, 5u, 100u);
                set(c, 6u, 1u);
                set(c, 7u, 2u);
                set(c, 8u, static_cast<uint64_t>(mode));
                set(c, 9u, 0x111u);
                set(c, 10u, 0x222u);
                set(c, 11u, 0x333u);
                set(c, 29u, kSp);
                set(c, 31u, kReturnTo);
                formatted().clear();
                c.pc = kAddr__motionComp0;
                ::ga2::abi::callin<&_motionComp0, 0u>(::ga2::g_arena, &c, &world.runtime);
                ::ga2::g_env.ctx = &c;
                GA2T_CHECK(get(c, 2u) == 0u);
                GA2T_CHECK(message() == "formatted");
                const uint64_t m = static_cast<uint64_t>(mode);
                GA2T_CHECK(formatted() ==
                           (std::vector<uint64_t>{kData_Str_MotionCompMode_t179, m, m, 0x111u, 0x222u, 0x333u}));
                GA2T_CHECK(std::memcmp(mem(kDec), want.data(), kDecSize) == 0);
                GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
            }
        }

        // width 0: break 7 in the delay slot of the branch at +0x48, then quotient -1 / 1 and remainder = address
        for (const int32_t address : {100, -100})
        {
            seedDecoder(0u, 0u, 1u);
            set(c, 29u, kSp);
            c.cop0_cause = 0u;
            c.cop0_epc = 0u;
            int32_t result = -1;
            GA2T_CHECK(world.replay(wait(0u), [&] { result = _motionComp0(mpeg, address, 0, 1u, 1, 0u, 0u, 0u); }));
            GA2T_CHECK(result == 1);
            GA2T_CHECK(((c.cop0_cause >> 2) & 0x1fu) == 9u && (c.cop0_cause >> 31) == 1u);
            GA2T_CHECK(c.cop0_epc == kAddr__motionComp0 + 0x48u);
            const uint32_t q = address < 0 ? 1u : 0xffffffffu;
            GA2T_CHECK(row(0u, 0x6c8u) == 0x00e00000u + (static_cast<uint32_t>(address) * 15u + q) * 0x180u);
            c.cop0_status = 0x00010001u;
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW179MotionComp);

    // ---------------------------------------------------------------- C05859
    namespace t179b
    {
        constexpr uint32_t kPacket = 0x00a40000u, kSys = 0x00a50000u, kUser = 0x00a60000u, kHandlerA = 0x002bfb40u,
                           kGp = 0x00345670u;
        struct Seen
        {
            int calls = 0;
            uint64_t a0 = 0, a1 = 0, sp = 0, gp = 0;
            std::vector<uint8_t> copy;
        };
        inline Seen &seen()
        {
            static Seen s;
            return s;
        }
        inline void sifHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            Seen &s = seen();
            ++s.calls;
            s.a0 = get(*ctx, 4u);
            s.a1 = get(*ctx, 5u);
            s.sp = get(*ctx, 29u);
            s.gp = get(*ctx, 28u);
            s.copy.assign(mem(static_cast<uint32_t>(s.a0)), mem(static_cast<uint32_t>(s.a0)) + 0x70u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
    }

    int runW179SifCmdIntr()
    {
        using namespace t179b;
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        R5900Context &c = world.ctx;
        GA2T_CHECK(world.runtime.registerFunction(kHandlerA, &sifHandler));
        const uint32_t ctxAt = kData_Obj_SifCmdContext_t179;
        const uint32_t frame = kSp - 0xa0u;

        struct Case
        {
            uint32_t size, id;
            int32_t sysCount, userCount;
            uint32_t table; // 0 none, 1 system, 2 user: whose entry `index` must be called
            uint32_t index;
        };
        const Case cases[] = {{1u, 0x80000002u, 5, 0, 1u, 2u},  {16u, 0x80000004u, 5, 9, 1u, 4u},
                              {17u, 0x80000005u, 5, 9, 0u, 5u}, {112u, 0x80000001u, -1, 9, 0u, 1u},
                              {48u, 3u, 0, 4, 2u, 3u},          {49u, 4u, 9, 4, 0u, 4u},
                              {32u, 0u, 9, 1, 2u, 0u},          {32u, 0x7fffffffu, 9, -1, 0u, 0u},
                              {32u, 1u, 9, 4, 0u, 1u} /* empty slot */};
        for (const Case &k : cases)
        {
            std::memset(mem(frame - 0x20u), 0xcc, 0x140u);
            for (uint32_t i = 0; i < 0x100u; ++i)
                *mem(kPacket + i) = static_cast<uint8_t>(i * 5u + 1u);
            *mem(kPacket) = static_cast<uint8_t>(k.size);
            put32(kPacket + 8u, k.id);
            put32(ctxAt, kPacket);
            put32(ctxAt + 0xcu, kSys);
            put32(ctxAt + 0x10u, static_cast<uint32_t>(k.sysCount));
            put32(ctxAt + 0x14u, kUser);
            put32(ctxAt + 0x18u, static_cast<uint32_t>(k.userCount));
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kSys + 12u * i, kHandlerA);
                put32(kSys + 12u * i + 4u, 0x80000100u + i);
                put32(kSys + 12u * i + 8u, kGp + 0x10u * i);
                put32(kUser + 12u * i, k.index == 1u && k.table == 0u && i == 1u ? 0u : kHandlerA);
                put32(kUser + 12u * i + 4u, 0x00200200u + i);
                put32(kUser + 12u * i + 8u, kGp + 0x1000u + 0x10u * i);
            }
            std::vector<uint8_t> source(mem(kPacket), mem(kPacket) + 0x100u);
            source[0] = 0u;
            const uint32_t quads = (k.size + 15u) / 16u;

            seen() = Seen{};
            set(c, 16u, 0x1616161616161616ull);
            set(c, 17u, 0x1717171717171717ull);
            set(c, 28u, 0x00123456u);
            set(c, 29u, kSp);
            set(c, 31u, kReturnTo);
            c.cop0_status = 0x00000001u;
            c.pc = kAddr__sceSifCmdIntrHdlr;
            const std::vector<Effect> got = world.record([&] {
                ::ga2::abi::callin<&_sceSifCmdIntrHdlr, 0u>(::ga2::g_arena, &c, &world.runtime);
            });
            ::ga2::g_env.ctx = &c;

            std::vector<Effect> kernel;
            for (const Effect &e : got)
                if (e.kind == Effect::Syscall)
                    kernel.push_back(e);
            GA2T_CHECK(kernel.size() == 1u);
            if (kernel.size() == 1u)
            {
                GA2T_CHECK(kernel[0].addr == static_cast<uint32_t>(-0x78));
                GA2T_CHECK(kernel[0].args == (std::vector<uint64_t>{0u, quads, kPacket + 16u * quads, kPacket}));
            }
            GA2T_CHECK(std::memcmp(mem(kPacket), source.data(), 0x100u) == 0);
            GA2T_CHECK(std::memcmp(mem(frame), source.data(), 16u * quads) == 0);
            GA2T_CHECK(16u * quads >= 0x70u || *mem(frame + 16u * quads) == 0xccu);
            GA2T_CHECK(seen().calls == (k.table != 0u ? 1 : 0));
            if (k.table != 0u && seen().calls == 1)
            {
                // the handler's a0 is the listing's sp; ga2::call itself keeps 16 bytes below it
                GA2T_CHECK(seen().a0 == frame && seen().sp == frame - 0x10u);
                GA2T_CHECK(seen().a1 == (k.table == 1u ? sx(0x80000100u + k.index) : sx(0x00200200u + k.index)));
                GA2T_CHECK(seen().gp == (k.table == 1u ? kGp : kGp + 0x1000u) + 0x10u * k.index);
                GA2T_CHECK(std::memcmp(seen().copy.data(), source.data(), 16u * quads) == 0);
            }
            GA2T_CHECK(get(c, 2u) == 0u && c.pc == kReturnTo && get(c, 29u) == kSp && get(c, 28u) == 0x00123456u);
            GA2T_CHECK(get(c, 16u) == 0x1616161616161616ull && get(c, 17u) == 0x1717171717171717ull);
            GA2T_CHECK(c.cop0_status == 0x00010001u); // EI
        }

        // size byte 0: nothing happens, no SYNC; EI, no kernel call
        {
            put32(ctxAt, kPacket);
            put32(kPacket, 0x11223300u);
            std::memset(mem(frame), 0xcc, 0x60u);
            seen() = Seen{};
            set(c, 29u, kSp);
            set(c, 31u, kReturnTo);
            c.cop0_status = 0x00000001u;
            int32_t result = -1;
            const std::vector<Effect> got = world.record([&] { result = _sceSifCmdIntrHdlr(); });
            GA2T_CHECK(result == 0 && seen().calls == 0 && c.cop0_status == 0x00000001u);
            for (const Effect &e : got)
                GA2T_CHECK(e.kind != Effect::Syscall);
            GA2T_CHECK(get32(kPacket) == 0x11223300u && *mem(frame) == 0xccu);
        }

        // a packet longer than 0x70: nine quadwords reach the save slots of s0 (+0x70) and s1 (+0x80)
        {
            for (uint32_t i = 0; i < 0x100u; ++i)
                *mem(kPacket + i) = static_cast<uint8_t>(i);
            *mem(kPacket) = 0x90u;
            put32(kPacket + 8u, 0x80000000u);
            put32(ctxAt, kPacket);
            put32(ctxAt + 0x10u, 0u);
            set(c, 16u, 1u);
            set(c, 17u, 2u);
            set(c, 29u, kSp);
            set(c, 31u, kReturnTo);
            c.pc = kAddr__sceSifCmdIntrHdlr;
            ::ga2::abi::callin<&_sceSifCmdIntrHdlr, 0u>(::ga2::g_arena, &c, &world.runtime);
            ::ga2::g_env.ctx = &c;
            GA2T_CHECK(get(c, 16u) == 0x7776757473727170ull);
            GA2T_CHECK(get(c, 17u) == 0x8786858483828180ull);
            GA2T_CHECK(std::memcmp(mem(frame + 0x10u), mem(kPacket + 0x10u), 0x80u) == 0);
            GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW179SifCmdIntr);
}
GA2_END_DISC_NS

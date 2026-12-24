// t231: _quantMatrixExtension (scripted IPU), sceMcSeek, snd_BankLoad_CB, topThread, sceSifSetIopAddr and EndTimer. The
// kernel and RPC callees run for real on the t169 World; per-disc addresses are written out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/data_addr_wave_t231.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <array>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace sce231
    {
        using namespace t194test;

        constexpr uint64_t kSaved = 0x1122334400000000ull;
        constexpr uint32_t kBadIop = 0x7f000000u, kStub = 0x002bff00u;

        inline uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // ------------------------------------------------------------------------------------------ C05323
        constexpr uint32_t kDec = 0x00641000u, kOwner = 0x00650000u, kCallbacks = 0x00651000u;
        constexpr uint32_t kCtrl = 0x10002010u, kCmd = 0x10002000u, kBp = 0x10002020u;
        constexpr uint32_t kNonIntra =
            std::array<uint32_t, 5>{0x2ee930u, 0x30c0d0u, 0x2f05d0u, 0x31a940u, 0x30d560u}[GA2_DISC];

        // The error report: the owner's callback gets (owner, event, argument). A replay does not run it, the script holds it.
        Effect report(uint32_t event)
        {
            Effect e;
            e.kind = Effect::Call;
            e.addr = kStub;
            e.name = "indirect call";
            e.args.assign(24u, 0u);
            e.args[0] = kOwner;
            e.args[1] = event;
            e.args[2] = 0x1234u;
            e.lo = 0xffffffff80000001ull;
            return e;
        }

        Effect wide(uint32_t value)
        {
            Effect e = L(kCmd, value);
            e.bytes = 8u;
            return e;
        }

        void testQuantMatrix()
        {
            for (uint32_t flags = 0u; flags < 16u; ++flags)
            {
                const bool bit[4]{(flags & 1u) != 0u, (flags & 2u) != 0u, (flags & 4u) != 0u, (flags & 8u) != 0u};
                const auto word = [&](unsigned i) { return bit[i] ? 0x80000001u : 0x7ffffffeu; };
                std::vector<Effect> script;
                bool refill = false;
                for (unsigned i = 0; i < 4u; ++i)
                {
                    // the word the next read peeks; after a matrix load it is read again, so the first copy is a decoy
                    const bool load = i < 2u && bit[i];
                    const uint32_t next = i == 3u ? 0u : (load ? ~word(i + 1u) : word(i + 1u));
                    append(script, {L(kCtrl, 0u)});
                    if (refill)
                        append(script, {S(kCmd, 0x40000000u), wide(word(i))});
                    append(script, {S(kCmd, 0x40000001u), wide(next)});
                    refill = load;
                    if (load)
                        // the second wait sees the IPU busy once: with a DMA mode left at +0x82c it would read D4 QWC
                        append(script, {L(kCtrl, 0u), S(kCmd, i == 0u ? 0x50000000u : 0x58000000u),
                                        L(kCtrl, 0x80000000u), L(kCtrl, 0x80000000u), L(kBp, 0u), L(kCtrl, 0u)});
                    // the last report is a tail call: this function's frame is gone by then
                    if (i >= 2u && bit[i])
                        append(script, {report(i == 2u ? kSp - 0x40u : kSp - 0x20u)});
                }
                World world;
                std::memset(mem(kDec), 0, 0x1000u);
                put32(kDec + 0xcu, 1u);
                put32(kDec + 0x848u, word(0u));
                put32(kDec + 0x84cu, 0x20u);
                put32(kDec + 0x850u, 0x55u);
                put32(kDec + 0x854u, 0x66u);
                put32(kDec + 0x868u, kOwner);
                put32(kOwner + 0x40u, kCallbacks);
                std::memset(mem(kCallbacks), 0, 0x20u);
                put32(kCallbacks + 0xcu, kStub);
                put32(kCallbacks + 0x10u, 0x1234u);
                uint64_t got = 99u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    GA2T_CHECK(world.replay(script, [&] {
                        got = enter<&_quantMatrixExtension>(kAddr__quantMatrixExtension, c, rt, {kDec});
                    }));
                });
                GA2T_CHECK(get32(kDec + 0x850u) == (bit[0] ? 1u : 0u) && get32(kDec + 0x854u) == (bit[1] ? 1u : 0u));
                // the event of the last report; the first one's message is overwritten by the bit read after it
                if (bit[3])
                    GA2T_CHECK(get32(kSp - 0x20u) == 0u && get32(kSp - 0x1cu) == kNonIntra);
                GA2T_CHECK(got == (bit[3] ? 0xffffffff80000001ull : 0ull));
            }
        }

        // ------------------------------------------------------------------------------------------ C05348
        constexpr uint32_t kMc = std::array<uint32_t, 5>{0x827080u, 0x544bc0u, 0x828d00u, 0x553440u, 0x546040u}[GA2_DISC];
        constexpr uint32_t kMcSema =
            std::array<uint32_t, 5>{0x2d1bd4u, 0x2ee1d4u, 0x2d36d4u, 0x2fc2d4u, 0x2ef294u}[GA2_DISC];
        constexpr uint32_t kMcEnd =
            std::array<uint32_t, 5>{0x258eb0u, 0x272ab0u, 0x25a960u, 0x27f830u, 0x273b20u}[GA2_DISC];

        bool descriptor(uint32_t source, uint32_t size)
        {
            for (uint32_t a = kSp - 0x800u; a < kSp; a += 4u)
                if (get32(a) == source && get32(a + 4u) == kServer && get32(a + 8u) == size && get32(a + 12u) == 0u)
                    return true;
            return false;
        }

        void testSeek()
        {
            enum class Path
            {
                Sent,
                Unbound,
                Taken,
                Failed
            };
            for (const Path path : {Path::Sent, Path::Unbound, Path::Taken, Path::Failed})
            {
                World world;
                std::memset(mem(kMc), 0xee, 0x1600u);
                seedPackets(1u);
                seedClient(kMc);
                if (path == Path::Unbound)
                    put32(kMc + 0x24u, 0u);
                if (path == Path::Failed)
                    put32(kData_Word_SifCmdData_t157, kBadIop);
                const int sema = world.semaphore(path == Path::Taken ? 0 : 1);
                put32(kMcSema, static_cast<uint32_t>(sema));
                put32(kMcSema - 4u, 0xababababu);
                int32_t got = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    for (unsigned r = 16u; r <= 20u; ++r)
                        set(c, r, kSaved + r);
                    got = static_cast<int32_t>(
                        enter<&sceMcSeek>(kAddr_sceMcSeek, c, rt, {0x80000005u, 0x12345678u, 2u}));
                });
                for (unsigned r = 16u; r <= 20u; ++r)
                    GA2T_CHECK(get64Frame(kSp - 0x70u + 0x10u * (r - 15u)) == kSaved + r);
                GA2T_CHECK(get64Frame(kSp - 0x10u) == kReturnTo);
                const int32_t want = path == Path::Sent ? 0 : path == Path::Unbound ? -100 : path == Path::Taken ? -200 : -91;
                GA2T_CHECK(got == want);
                GA2T_CHECK(world.count(sema) == (path == Path::Sent || path == Path::Taken ? 0 : 1));
                GA2T_CHECK(get32(kMcSema - 4u) == (path == Path::Sent ? 4u : 0xababababu));
                if (path == Path::Sent || path == Path::Failed)
                    GA2T_CHECK(get32(kMc + 0x80u) == 0x80000005u && get32(kMc + 0x90u) == 0x12345678u &&
                               get32(kMc + 0x94u) == 2u && get32(kMc + 0x84u) == 0xeeeeeeeeu);
                else
                    GA2T_CHECK(get32(kMc + 0x80u) == 0xeeeeeeeeu);
                if (path != Path::Sent)
                    continue;
                GA2T_CHECK(get32(kPackets + 0x20u) == 4u && get32(kPackets + 0x24u) == 0x30u);
                GA2T_CHECK(get32(kPackets + 0x28u) == kMc + 0x15c0u && get32(kPackets + 0x2cu) == 4u);
                GA2T_CHECK(get32(kPackets + 0x30u) == 1u && get32(kPackets + 0x1cu) == kMc);
                GA2T_CHECK(get32(kMc + 0x1cu) == kMcEnd && get32(kMc + 0x20u) == 0u);
                GA2T_CHECK(get32(kSp - 0x70u) == 0u);
                GA2T_CHECK(descriptor(kMc + 0x80u, 0x30u));
            }
        }

        // ------------------------------------------------------------------------------------------ C05382
        struct Scream
        {
            uint32_t pending, unk, quiet, send, result, client, callback, busy;
        };
        constexpr Scream kScream = std::array<Scream, 5>{
            Scream{0x4e6438u, 0x4e6408u, 0x4e6450u, 0x82b080u, 0x82fa80u, 0x82fa40u, 0x2d1ce0u, 0x4e46c8u},
            Scream{0x503fb8u, 0x503f88u, 0x503fd0u, 0x548bc0u, 0x54d5c0u, 0x54d580u, 0x2ee2e0u, 0x501e68u},
            Scream{0x4e80b8u, 0x4e8088u, 0x4e80d0u, 0x82cd00u, 0x831700u, 0x8316c0u, 0x2d37e0u, 0x4e6368u},
            Scream{0x512838u, 0x512808u, 0x512850u, 0x557440u, 0x55be40u, 0x55be00u, 0x2fc3e0u, 0x5106d8u},
            Scream{0x505438u, 0x505408u, 0x505450u, 0x54a040u, 0x54ea40u, 0x54ea00u, 0x2ef3a0u, 0x5032f8u}}[GA2_DISC];

        void testBankLoad()
        {
            constexpr uint32_t kName = 0x00614000u;
            struct Case
            {
                uint32_t pending, quiet;
            };
            for (const Case k : {Case{0u, 0u}, Case{2u, 0u}, Case{1u, 5u}})
            {
                World world;
                t185test::seedStdout();
                putText(kScream.busy, "busy\n");
                seedPackets(1u);
                seedClient(kScream.client);
                put32(kScream.pending, k.pending);
                put32(kScream.quiet, k.quiet);
                put32(kScream.unk, 0x55u);
                std::memset(mem(kScream.send), 0xee, 0x40u);
                std::memset(mem(kScream.callback), 0xee, 0x10u);
                put32(kScream.result, 0x1234u);
                putText(kName, "bank.bd");
                int32_t got = 99;
                uint64_t saved[3][2]{};
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    for (unsigned r = 16u; r <= 18u; ++r)
                        c.r[r] = _mm_set_epi64x(static_cast<int64_t>(0x5500ull + r), static_cast<int64_t>(kSaved + r));
                    got = static_cast<int32_t>(enter<&snd_BankLoad_CB>(kAddr_snd_BankLoad_CB, c, rt,
                                                                       {kName, 0x89abcdefu, 0x00234560u,
                                                                        0x1122334455667788ull}));
                });
                GA2T_CHECK(get32(kScream.unk) == 0u);
                // s0 +0x40, s1 +0x30, s2 +0x20 (128 bits), ra +0x10
                const uint32_t frame = kSp - 0x50u;
                for (unsigned r = 16u; r <= 18u; ++r)
                {
                    const uint32_t at = r == 16u ? 0x40u : r == 17u ? 0x30u : 0x20u;
                    GA2T_CHECK(get64Frame(frame + at) == kSaved + r && get64Frame(frame + at + 8u) == 0x5500ull + r);
                }
                GA2T_CHECK(get64Frame(frame + 0x10u) == kReturnTo);
                GA2T_CHECK(t185test::printed() == (k.pending != 0u && k.quiet == 0u ? "busy\n" : ""));
                if (k.pending != 0u)
                {
                    GA2T_CHECK(got == 0);
                    GA2T_CHECK(get32(kScream.pending) == k.pending && get32(kScream.result) == 0x1234u);
                    GA2T_CHECK(get32(kScream.send) == 0xeeeeeeeeu && get32(kScream.callback) == 0xeeeeeeeeu);
                    continue;
                }
                GA2T_CHECK(got == 1);
                GA2T_CHECK(get32(kScream.callback) == 0x00234560u && get32(kScream.callback + 4u) == 0xeeeeeeeeu);
                GA2T_CHECK(get64Frame(kScream.callback + 8u) == 0x1122334455667788ull);
                GA2T_CHECK(get32(kScream.result) == 0xffffffffu && get32(kScream.pending) == 1u);
                GA2T_CHECK(get32(kScream.send) == 0x89abcdefu);
                GA2T_CHECK(std::memcmp(mem(kScream.send + 4u), "bank.bd", 8u) == 0);
                GA2T_CHECK(get32(kPackets + 0x20u) == 2u && get32(kPackets + 0x24u) == 12u);
                GA2T_CHECK(get32(kPackets + 0x28u) == kScream.result && get32(kPackets + 0x2cu) == 4u);
                // without an end function an asynchronous request asks for no answer (+0x30)
                GA2T_CHECK(get32(kPackets + 0x30u) == 0u && get32(kPackets + 0x1cu) == kScream.client);
                GA2T_CHECK(get32(kScream.client + 0x1cu) == 0u && get32(kScream.client + 0x20u) == 0u);
                GA2T_CHECK(get32(frame) == 0u && descriptor(kScream.send, 12u));
            }
        }

        // ------------------------------------------------------------------------------------------ C05821
        constexpr uint32_t kTopSema =
            std::array<uint32_t, 5>{0x8300a0u, 0x54dbe0u, 0x831d20u, 0x55c460u, 0x54f060u}[GA2_DISC];
        constexpr uint32_t kTopText =
            std::array<uint32_t, 5>{0x4e57b0u, 0x503380u, 0x4e7450u, 0x511bf0u, 0x504810u}[GA2_DISC];

        void testTopThread()
        {
            constexpr uint32_t kQueue = 0x00620000u;
            World world;
            seedPrinter(world.runtime);
            GA2T_CHECK(world.runtime.registerFunction(kAddr_Libc_EmitDiagnosticChar_C05843, &captureEmit));
            putText(kTopText, "kernel\n");
            std::memset(mem(kQueue), 0, 0x500u);
            put32(kQueue, 0xfffffdffu); // only the low nine bits index the ring
            const auto entry = [&](uint32_t index, uint32_t operation, uint32_t argument) {
                putByte(kQueue + 8u + 2u * index, operation);
                putByte(kQueue + 9u + 2u * index, argument);
            };
            entry(511u, 0u, 0x51u);
            entry(0u, 1u, 0x62u);
            entry(1u, 2u, 0xf3u);
            entry(2u, 3u, 0x44u);
            entry(3u, 0x80u, 0x45u);
            const int sema = world.semaphore(5);
            put32(kTopSema, static_cast<uint32_t>(sema));
            std::vector<Effect> effects;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    ::ga2::diff::detail::log().startRecord();
                    (void)enter<&topThread>(kAddr_topThread, c, rt, {kQueue});
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    effects = ::ga2::diff::detail::log().effects();
                    ::ga2::diff::detail::log().stop();
                    rt.eeScheduler().requestStop();
                },
                2);
            std::vector<std::pair<uint32_t, uint64_t>> calls;
            for (const Effect &e : effects)
                if (e.kind == Effect::Syscall)
                    calls.emplace_back(static_cast<uint32_t>(e.addr), e.args.at(0));
            const uint64_t s = static_cast<uint64_t>(sema);
            const std::vector<std::pair<uint32_t, uint64_t>> want{{0x44u, s}, {0x33u, 0x51u}, {0x44u, s}, {0x2bu, 0x62u},
                                                                  {0x44u, s}, {0x37u, 0xf3u}, {0x44u, s}, {0x44u, s},
                                                                  {0x44u, s}};
            GA2T_CHECK(calls == want);
            GA2T_CHECK(printed() == "kernel\nkernel\n");
            GA2T_CHECK(get32(kQueue) == 4u);
        }

        // ------------------------------------------------------------------------------------------ C05954
        constexpr uint32_t kRequest =
            std::array<uint32_t, 5>{0x833e40u, 0x551980u, 0x835ac0u, 0x560200u, 0x552e00u}[GA2_DISC];
        constexpr uint32_t kLoadClient =
            std::array<uint32_t, 5>{0x834040u, 0x551b80u, 0x835cc0u, 0x560400u, 0x553000u}[GA2_DISC];

        void testSetIopAddr()
        {
            constexpr uint32_t kSource = 0x00614000u;
            enum class Path
            {
                Sent,
                Negative,
                NoServer,
                Failed
            };
            struct Case
            {
                Path path;
                uint64_t type;
                uint32_t value; // request +8 afterwards
            };
            const Case cases[]{{Path::Sent, 0u, 0xeeeeeed4u},          {Path::Sent, 1u, 0xeeeec3d4u},
                               {Path::Sent, 2u, 0xa1b2c3d4u},          {Path::Sent, 3u, 0xeeeeeeeeu},
                               {Path::Sent, 0x100000000ull, 0xeeeeeeeeu}, {Path::NoServer, 0u, 0xeeeeeeeeu},
                               {Path::Failed, 2u, 0xa1b2c3d4u}};
            for (const Case &k : cases)
            {
                World world;
                seedPackets(k.path == Path::NoServer ? 0u : 4u);
                seedClient(kLoadClient);
                if (k.path == Path::Failed)
                    put32(kData_Word_SifCmdData_t157, kBadIop);
                put32(kData_Word_LfBound_t190, k.path == Path::NoServer ? 0xffffffffu : 0u);
                std::memset(mem(kRequest), 0xee, 0x20u);
                put32(kSource, 0xa1b2c3d4u);
                int32_t got = 99;
                const auto body = [&](R5900Context &c, PS2Runtime &rt) {
                    for (unsigned r = 16u; r <= 18u; ++r)
                        set(c, r, kSaved + r);
                    got = static_cast<int32_t>(
                        enter<&sceSifSetIopAddr>(kAddr_sceSifSetIopAddr, c, rt, {0x001fff00u, kSource, k.type}));
                };
                const int turns = served(world, kLoadClient, body, [&](int) {});
                const bool sends = k.path == Path::Sent && k.type <= 2u;
                GA2T_CHECK(turns == (sends ? 1 : 0));
                for (unsigned r = 16u; r <= 18u; ++r)
                    GA2T_CHECK(get64Frame(kSp - 0x50u + 0x10u * (r - 15u)) == kSaved + r);
                if (k.path == Path::NoServer)
                {
                    GA2T_CHECK(got == static_cast<int32_t>(0xffff0000u));
                    GA2T_CHECK(get32(kRequest) == 0xeeeeeeeeu);
                    continue;
                }
                GA2T_CHECK(get32(kRequest) == 0x001fff00u && get32(kRequest + 4u) == static_cast<uint32_t>(k.type));
                GA2T_CHECK(get32(kRequest + 8u) == k.value);
                if (k.path == Path::Failed)
                    GA2T_CHECK(got == static_cast<int32_t>(0xfffeffffu));
                else if (!sends)
                    GA2T_CHECK(got == static_cast<int32_t>(0xfffefffeu));
                else
                {
                    GA2T_CHECK(got == 0);
                    GA2T_CHECK(get32(kPackets + 0x20u) == 2u && get32(kPackets + 0x24u) == 0x20u);
                    GA2T_CHECK(get32(kPackets + 0x28u) == kRequest && get32(kPackets + 0x2cu) == 0x10u);
                    GA2T_CHECK(get32(kPackets + 0x1cu) == kLoadClient);
                    GA2T_CHECK(descriptor(kRequest, 0x20u));
                }
            }
        }

        // ------------------------------------------------------------------------------------------ C05994
        constexpr uint32_t kTimer =
            std::array<uint32_t, 5>{0x2d3570u, 0x2efb70u, 0x2d5070u, 0x2fdc70u, 0x2f0c30u}[GA2_DISC];

        void testEndTimer()
        {
            struct Case
            {
                uint32_t id, busy, removed; // removed: what RemoveIntcHandler answers
                bool interrupts;
                uint32_t want;
            };
            const Case cases[]{{7u, 0u, 0u, true, 0u},          {0u, 0u, 0u, false, 0u},
                               {7u, 0u, 1u, true, 0u},          {7u, 0u, 0xffffffffu, false, 0u},
                               {0xffffffffu, 0u, 0u, true, 0x80008001u},
                               {0x80000000u, 1u, 0u, true, 0x80008001u},
                               {7u, 2u, 0u, true, 0x80000010u}};
            for (const Case &k : cases)
            {
                World world;
                put32(kTimer, 0x11111111u);
                put32(kTimer + 4u, 0x22222222u);
                put32(kTimer + 8u, k.id);
                put32(kTimer + 0xcu, 0x33333333u);
                put32(kTimer + 0x10u, k.busy);
                uint32_t got = 99u;
                bool enabled = false;
                std::vector<Effect> effects;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    if (!k.interrupts)
                        c.cop0_status &= ~0x10000u;
                    const auto call = [&] {
                        got = static_cast<uint32_t>(enter<&EndTimer>(kAddr_EndTimer, c, rt, {}));
                    };
                    if (k.removed != 0u) // no timer register access and no other kernel call
                        GA2T_CHECK(replayKernel(world, {K(0x11, 0xbu, k.id, 0u, 0u, sx(k.removed))}, call));
                    else
                        effects = world.record(call);
                    enabled = (c.cop0_status & 0x10000u) != 0u;
                    c.cop0_status |= 0x10000u;
                });
                GA2T_CHECK(got == k.want && enabled == k.interrupts);
                if (k.want != 0u)
                {
                    GA2T_CHECK(effects.empty());
                    GA2T_CHECK(get32(kTimer) == 0x11111111u && get32(kTimer + 8u) == k.id);
                    continue;
                }
                GA2T_CHECK(get32(kTimer) == 0u && get32(kTimer + 4u) == 0u && get32(kTimer + 8u) == 0xffffffffu);
                GA2T_CHECK(get32(kTimer + 0xcu) == 0x33333333u && get32(kTimer + 0x10u) == 0u);
                if (k.removed != 0u)
                    continue;
                std::vector<std::pair<uint32_t, uint64_t>> seen; // kernel call or register, first argument or value
                for (const Effect &e : effects)
                    if (e.kind == Effect::Syscall)
                        seen.emplace_back(static_cast<uint32_t>(e.addr), e.args.at(0));
                    else if (e.kind == Effect::Store)
                        seen.emplace_back(static_cast<uint32_t>(e.addr) & 0x0fffffffu, e.lo);
                const std::vector<std::pair<uint32_t, uint64_t>> want{
                    {0x11u, 0xbu}, {0x15u, 0xbu}, {0x1010u, 0xc00u}, {0x1000u, 0u}};
                GA2T_CHECK(seen == want);
            }
        }
    }

    int runW231Sce()
    {
        sce231::testQuantMatrix();
        sce231::testSeek();
        sce231::testBankLoad();
        sce231::testTopThread();
        sce231::testSetIopAddr();
        sce231::testEndTimer();
        return 0;
    }
    GA2T_REGISTER(runW231Sce);
}
GA2_END_DISC_NS

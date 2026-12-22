// t204 tests: _decMB0 (C05299) against a scripted IPU (replay): every IPU and DMA access must be the next entry of the
// script. Expected values from the instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t204.h"
#include "w_t194_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace mpeg204
    {
        using namespace t194test;

        constexpr uint32_t kDec = 0x00600000u, kOut = 0x00601000u, kPmv = 0x00601100u, kFs = 0x00601200u,
                           kDm = 0x00601300u, kOwner = 0x00602000u, kTable = 0x00603000u, kCallback = 0x002bfd00u,
                           kDest = 0x00700000u;
        constexpr uint32_t kCmd = 0x10002000u, kCtrl = 0x10002010u, kBp = 0x10002020u, kTop = 0x10002030u;
        constexpr uint32_t kType = kOut, kMotion = kOut + 4u, kDct = kOut + 8u;

        // The script of one macroblock. The bits a read returns are those the load before it left in +0x848.
        struct Script
        {
            std::vector<Effect> effects;
            size_t stream = 0; // the doubleword load that fills +0x848 last

            static Effect L64(uint32_t address, uint64_t value)
            {
                Effect e = L(address, 0u);
                e.bytes = 8u;
                e.lo = value;
                return e;
            }
            void header(uint32_t control, uint32_t picture, uint32_t type, uint32_t bp = 0x20u, uint64_t top = 0x13579u)
            {
                append(effects, {L(kCtrl, control), S(kCtrl, (control & 0xf8ffffffu) | (picture << 24u)), L(kCtrl, 0u),
                                 S(kCmd, 0x34000000u), L64(kCmd, type == 0u ? 0u : 0x00050000u | type), L(kBp, bp),
                                 L64(kTop, top)});
                stream = effects.size() - 1u;
            }
            // _sceMpegNextBit(n) returning `value`
            void bits(uint32_t n, uint32_t value)
            {
                effects[stream].lo = (effects[stream].lo & 0xffffffff00000000ull) | (value << (32u - n));
                append(effects, {L(kCtrl, 0u), S(kCmd, n | 0x40000000u), L64(kCmd, 0x2468u)});
                stream = effects.size() - 1u;
            }
            void vdec(uint32_t command, int32_t code) // 999: no code, the unit answers 0
            {
                const uint64_t value = code == 999 ? 0u : 0x00050000u | (static_cast<uint32_t>(code) & 0xffffu);
                append(effects, {L(kCtrl, 0u), S(kCmd, command), L64(kCmd, value), L(kBp, 0x20u), L64(kTop, 0x97531u)});
                stream = effects.size() - 1u;
            }
            // _motionVector with code 1 and the residual in each component whose size is not 0
            void vector(uint32_t hSize, uint32_t hResidual, uint32_t vSize, uint32_t vResidual, bool dmv = false)
            {
                vdec(0x38000000u, 1);
                if (hSize != 0u)
                    bits(hSize, hResidual);
                if (dmv)
                    vdec(0x3c000000u, -1);
                vdec(0x38000000u, 1);
                if (vSize != 0u)
                    bits(vSize, vResidual);
                if (dmv)
                    vdec(0x3c000000u, 1);
            }
            void failedVector()
            {
                vdec(0x38000000u, 999);
                vdec(0x38000000u, 999);
            }
            void flush()
            {
                append(effects, {L(kCtrl, 0u), S(kCmd, 0x40000001u), L64(kCmd, 0x2468u)});
                stream = effects.size() - 1u;
            }
            void blocks(uint32_t command)
            {
                append(effects, {S(0x1000b010u, kDest), S(0x1000b020u, 0x30u), S(0x1000b000u, 0x100u), L(kCtrl, 0u),
                                 S(kCmd, command)});
            }
        };

        struct Words
        {
            uint32_t picture = 1u, structure = 1u, frameFlag = 0u, concealment = 0u, mpeg2 = 0u, dcReset = 0u, scale = 7u,
                     slot = 0u;
        };

        void seed(World &world, const Words &w)
        {
            std::memset(mem(kDec), 0, 0x900u);
            put32(kDec + 0x160u, w.picture);
            put32(kDec + 0x164u, 0u);  // full pel, forward
            put32(kDec + 0x168u, 5u);  // forward size 4
            put32(kDec + 0x16cu, 0u);
            put32(kDec + 0x170u, 3u);  // backward size 2
            put32(kDec + 0x174u, 6u);  // MPEG-2: forward sizes 5 and 3, backward 2 and 4
            put32(kDec + 0x178u, 4u);
            put32(kDec + 0x17cu, 3u);
            put32(kDec + 0x180u, 5u);
            put32(kDec + 0x184u, w.structure);
            put32(kDec + 0x18cu, w.frameFlag);
            put32(kDec + 0x190u, w.concealment);
            put32(kDec + 0x1c0u, w.dcReset);
            put32(kDec + 0x1c4u, w.scale);
            put32(kDec + 0x820u, w.slot);
            put32(kDec + 0x858u, w.mpeg2);
            put32(kDec + 0x5a4u + w.slot * 0x140u, kDest);
            put32(kDec + 0x868u, kOwner);
            put32(kDec + 0xcu, 1u);
            put32(kOwner + 0x40u, kTable);
            put32(kTable + 0xcu, kCallback);
            put32(kType, 0x55u);
            put32(kMotion, 0x77u);
            put32(kDct, 0x99u);
            for (uint32_t i = 0; i < 8u; ++i)
                put32(kPmv + 4u * i, 5u + 2u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFs + 4u * i, 0xaau);
            put32(kDm, 0x51u);
            put32(kDm + 4u, 0x52u);
        }

        int32_t decode(World &world, const Script &script)
        {
            world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
            int32_t result = 1234;
            GA2T_CHECK(world.replay(script.effects, [&] {
                result = _decMB0(gptr<void>(kDec), gptr<int32_t>(kType), gptr<int32_t>(kMotion), gptr<int32_t>(kDct),
                                 gptr<int32_t>(kPmv), gptr<int32_t>(kFs), gptr<int32_t>(kDm));
            }));
            return result;
        }

        bool words(uint32_t at, std::initializer_list<uint32_t> want)
        {
            uint32_t i = 0u;
            for (const uint32_t w : want)
                if (get32(at + 4u * i++) != w)
                {
                    std::fprintf(stderr, "t204 mpeg: word %u is %x, want %x\n", i - 1u, get32(at + 4u * (i - 1u)), w);
                    return false;
                }
            return true;
        }
        constexpr uint32_t kIntraCmd = 0x28000000u;

        void errorCase()
        {
            World world;
            seed(world, {});
            Script s;
            s.header(0xffffffffu, 1u, 0u);
            // _sceMpegError hands event 0 with the message to the owner's callback: (owner, event, argument)
            constexpr uint32_t kEvent = kSp - 0xd0u - 0x20u;
            Effect call;
            call.kind = Effect::Call;
            call.addr = kCallback;
            call.args.assign(24u, 0u);
            call.args[0] = kOwner;
            call.args[1] = kEvent;
            call.args[2] = 0x1234u;
            put32(kTable + 0x10u, 0x1234u);
            s.effects.push_back(call);
            GA2T_CHECK(decode(world, s) == 0);
            GA2T_CHECK(get32(kType) == 0u && get32(kDec + 0x12cu) == 1u && get32(kMotion) == 0x77u && get32(kDct) == 0x99u);
            GA2T_CHECK(get32(kEvent) == 0u && get32(kEvent + 4u) == kData_Str_MpegBadMbType_t204);
        }

        // intra: the block decode into the current buffer; without concealment vectors the predictors are cleared
        void intraCases()
        {
            for (const bool negative : {false, true})
            {
                World world;
                Words w;
                w.dcReset = 1u;
                w.picture = 2u;
                w.slot = 1u;
                seed(world, w);
                Script s;
                // negative top: the bits left come from the bit pointer
                s.header(0x07000000u, 2u, 1u, 0x23u, negative ? 0xffffffff00013579ull : 0x13579ull);
                s.blocks(kIntraCmd | 0x04000000u | (7u << 16u));
                GA2T_CHECK(decode(world, s) == 1);
                GA2T_CHECK(get32(kType) == 1u && get32(kMotion) == 0x77u && get32(kDct) == 0u);
                GA2T_CHECK(get32(kDec + 0x12cu) == 0u && get32(kDec + 0x848u) == 0x13579u);
                GA2T_CHECK(get32(kDec + 0x84cu) == (negative ? 29u : 32u));
                GA2T_CHECK(get32(kDec + 0x82cu) == 0x20000000u && get32(kDec + 0x828u) == 0u && get32(kDec + 0x1c0u) == 0u);
                GA2T_CHECK(words(kPmv, {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}));
                GA2T_CHECK(get32(kDec + 0x6dcu + 0x140u) == 0u);
            }
        }

        // concealment vectors of an intra macroblock: frame picture (motion type 2) with DCT type, or a field (1)
        void concealmentCases()
        {
            for (const uint32_t structure : {3u, 1u})
            {
                World world;
                Words w;
                w.structure = structure;
                w.concealment = 1u;
                seed(world, w);
                Script s;
                s.header(0u, 1u, 0x11u);
                if (structure == 3u)
                    s.bits(1u, 1u); // the DCT type
                s.bits(5u, 19u);    // the quantiser scale code
                s.vector(4u, 3u, 4u, 1u);
                s.flush();
                s.blocks(kIntraCmd | (structure == 3u ? 0x02000000u : 0u) | (19u << 16u));
                GA2T_CHECK(decode(world, s) == 1);
                GA2T_CHECK(get32(kMotion) == (structure == 3u ? 2u : 1u));
                GA2T_CHECK(get32(kDct) == (structure == 3u ? 1u : 0u) && get32(kDec + 0x1c4u) == 19u);
                // predictors 5 and 7 plus 1 + residual
                GA2T_CHECK(words(kPmv, {9u, 9u, 9u, 11u, 13u, 15u, 17u, 19u}));
                GA2T_CHECK(words(kFs, {0xaau, 0xaau, 0xaau, 0xaau}));
            }
        }

        // not intra and no vectors: the DC reset is set, and in a P picture (2) the predictors are cleared
        void skippedMotionCases()
        {
            for (const uint32_t structure : {3u, 2u, 1u})
                for (const uint32_t picture : {2u, 3u})
                {
                    World world;
                    Words w;
                    w.structure = structure;
                    w.picture = picture;
                    w.concealment = 1u;
                    seed(world, w);
                    Script s;
                    s.header(0u, picture, 0x12u);
                    if (structure == 3u)
                        s.bits(1u, 1u);
                    s.bits(5u, 30u);
                    s.blocks(0x20000000u | (structure == 3u ? 0x02000000u : 0u) | (30u << 16u));
                    GA2T_CHECK(decode(world, s) == 1);
                    GA2T_CHECK(get32(kDec + 0x1c0u) == 1u);
                    if (picture == 2u)
                    {
                        GA2T_CHECK(words(kPmv, {0u, 0u, 9u, 11u, 0u, 0u, 17u, 19u}));
                        GA2T_CHECK(get32(kMotion) == (structure == 3u ? 2u : 1u));
                        GA2T_CHECK(get32(kFs) == (structure == 3u ? 0xaau : structure == 2u ? 1u : 0u));
                    }
                    else
                    {
                        GA2T_CHECK(words(kPmv, {5u, 7u, 9u, 11u, 13u, 15u, 17u, 19u}));
                        GA2T_CHECK(get32(kMotion) == 0x77u && get32(kFs) == 0xaau);
                    }
                }
        }

        // MPEG-1 style vectors: forward, backward (size 2, into pmv + 8), both
        void oldVectorCases()
        {
            for (const uint32_t type : {8u, 4u, 0xcu})
                for (const uint32_t frameFlag : {0u, 1u})
                {
                    World world;
                    Words w;
                    w.structure = 3u;
                    w.frameFlag = frameFlag;
                    w.slot = 1u;
                    w.picture = 3u;
                    seed(world, w);
                    Script s;
                    s.header(0u, 3u, type);
                    if (frameFlag == 0u)
                        s.bits(2u, 2u); // the motion type
                    if ((type & 8u) != 0u)
                        s.vector(4u, 3u, 4u, 1u);
                    if ((type & 4u) != 0u)
                        s.vector(2u, 2u, 2u, 3u);
                    GA2T_CHECK(decode(world, s) == 1);
                    GA2T_CHECK(get32(kMotion) == 2u && get32(kDct) == 0u);
                    GA2T_CHECK(words(kPmv, {(type & 8u) != 0u ? 9u : 5u, (type & 8u) != 0u ? 9u : 7u,
                                            (type & 4u) != 0u ? 12u : 9u, (type & 4u) != 0u ? 15u : 11u, 13u, 15u, 17u, 19u}));
                    GA2T_CHECK(get32(kDec + 0x6dcu + 0x140u) == 1u && get32(kDec + 0x6dcu) == 0u);
                    GA2T_CHECK(get32(kDec + 0x1c0u) == 1u);
                }
        }

        // full-pel flags of the two directions: the predictor is halved before and doubled after
        void fullPelCases()
        {
            for (const uint32_t type : {8u, 4u})
            {
                World world;
                Words w;
                w.structure = 3u;
                w.frameFlag = 1u;
                w.picture = 3u;
                seed(world, w);
                put32(kDec + (type == 8u ? 0x164u : 0x16cu), 1u);
                Script s;
                s.header(0u, 3u, type);
                if (type == 8u)
                    s.vector(4u, 3u, 4u, 1u);
                else
                    s.vector(2u, 2u, 2u, 3u);
                GA2T_CHECK(decode(world, s) == 1);
                if (type == 8u) // (5 >> 1) + 4, (7 >> 1) + 2, doubled
                    GA2T_CHECK(words(kPmv, {12u, 10u, 9u, 11u}));
                else // (9 >> 1) + 3, (11 >> 1) + 4, doubled
                    GA2T_CHECK(words(kPmv, {5u, 7u, 14u, 18u}));
            }
        }

        // MPEG-2 vectors in a frame picture with motion type 1: two vectors per direction, field selects, vertical scale
        void twoVectorCase()
        {
            World world;
            Words w;
            w.structure = 3u;
            w.mpeg2 = 1u;
            w.picture = 3u;
            seed(world, w);
            Script s;
            s.header(0u, 3u, 0xeu);
            s.bits(2u, 1u); // motion type
            s.bits(1u, 0u); // DCT type
            s.bits(1u, 1u);
            s.vector(5u, 3u, 3u, 1u);
            s.bits(1u, 0u);
            s.vector(5u, 6u, 3u, 2u);
            s.bits(1u, 0u);
            s.vector(2u, 2u, 4u, 3u);
            s.bits(1u, 1u);
            s.vector(2u, 1u, 4u, 5u);
            s.blocks(0x20000000u | (7u << 16u));
            GA2T_CHECK(decode(world, s) == 1);
            // vertical: ((v >> 1) + 1 + residual) * 2
            GA2T_CHECK(words(kPmv, {9u, 10u, 12u, 18u, 20u, 20u, 19u, 30u}));
            GA2T_CHECK(words(kFs, {1u, 0u, 0u, 1u}));
        }

        // MPEG-2, one vector: field picture, motion type 1 (field select) or 3 (dual prime, with differentials)
        void oneVectorCases()
        {
            for (const uint32_t motion : {1u, 3u})
            {
                World world;
                Words w;
                w.structure = 1u;
                w.mpeg2 = 1u;
                w.picture = 3u;
                seed(world, w);
                Script s;
                s.header(0u, 3u, 0xcu);
                s.bits(2u, motion);
                for (int direction = 0; direction < 2; ++direction)
                {
                    // the backward call passes no dual-prime flag, so it reads a field select for motion type 3 too
                    if (motion == 1u || direction == 1)
                        s.bits(1u, direction == 0 ? 1u : 0u);
                    if (direction == 0)
                        s.vector(5u, 3u, 3u, 1u, motion == 3u);
                    else
                        s.vector(2u, 2u, 4u, 3u);
                }
                GA2T_CHECK(decode(world, s) == 1);
                // the second direction has no differentials
                GA2T_CHECK(words(kPmv, {9u, 9u, 12u, 15u, 9u, 9u, 12u, 15u}));
                GA2T_CHECK(get32(kDm) == (motion == 3u ? 0xffffffffu : 0x51u));
                GA2T_CHECK(get32(kDm + 4u) == (motion == 3u ? 1u : 0x52u));
                if (motion == 1u)
                    GA2T_CHECK(words(kFs, {1u, 0u, 1u, 0u}));
                else
                    GA2T_CHECK(words(kFs, {0xaau, 0u, 0xaau, 0u}));
            }
        }

        // a vector with no code ends the macroblock: after the first direction, or after the second
        void vectorErrors()
        {
            for (const bool second : {false, true})
            {
                World world;
                Words w;
                w.structure = 3u;
                w.frameFlag = 1u;
                w.dcReset = 0x33u;
                seed(world, w);
                Script s;
                s.header(0u, 1u, 0xeu);
                if (second)
                    s.vector(4u, 3u, 4u, 1u);
                s.failedVector();
                GA2T_CHECK(decode(world, s) == 0);
                GA2T_CHECK(get32(kDec + 0x12cu) == 1u && get32(kDec + 0x1c0u) == 0x33u);
            }
        }
    }

    int runW204Mpeg()
    {
        using namespace mpeg204;
        const int before = counters().failures;
        errorCase();
        intraCases();
        concealmentCases();
        skippedMotionCases();
        oldVectorCases();
        fullPelCases();
        twoVectorCase();
        oneVectorCases();
        vectorErrors();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW204Mpeg);
}
GA2_END_DISC_NS

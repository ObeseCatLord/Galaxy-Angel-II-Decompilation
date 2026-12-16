// Art-free synthetic tests for wave t40 (small routines); expected values come from the instruction listings.
#include "w_t40_env.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t40;

    namespace
    {
        // per-disc literals taken from the listings (lui/addiu pairs)
        uint32_t nodePool() { return perDisc(0x2b6490u, 0x2d2990u, 0x2b7f90u, 0x2e0a10u, 0x2d3a10u); }
        uint32_t noCallerText() { return perDisc(0x2d7458u, 0x2f3c68u, 0x2d8fe0u, 0x301ee8u, 0x2f4d68u); }
    }

    int runWT40SmallTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;

        // C00042: signed word at +0x38
        wr(0xc00038u, 0x80000001u);
        GA2T_CHECK(Common_GetWord_C00042(gptr<void>(0xc00000u)) == static_cast<int32_t>(0x80000001u));

        // C00574: bit 0 of the whole flags register decides the tail release (null payload keeps the heap untouched)
        f.enter(kAddr_Common_ReleaseIfFlagged_C00574);
        Common_ReleaseIfFlagged_C00574(gptr<void>(0u), 0x100000000ull);
        GA2T_CHECK(f.returned(kAddr_Common_ReleaseIfFlagged_C00574 + 0x24u));
        GA2T_CHECK(f.reg(5u) == 0u);
        f.enter(kAddr_Common_ReleaseIfFlagged_C00574);
        Common_ReleaseIfFlagged_C00574(gptr<void>(0u), 0x100000001ull);
        GA2T_CHECK(f.ctx->pc == GEnv::kReturn);
        GA2T_CHECK(f.reg(29u) == GEnv::kStack);
        f.enter(0u);
        Common_ReleaseIfFlagged_C00574(gptr<void>(0u), 3u); // readable path: only the call, nothing to see

        // C00760: tail jump to sceVu0InnerProduct: 1*4 + 2*5 + 3*6 (w ignored)
        const float a[4]{1.0f, 2.0f, 3.0f, 9.0f}, b[4]{4.0f, 5.0f, 6.0f, 9.0f};
        std::memcpy(::ga2test::mem(0xc01000u), a, 16);
        std::memcpy(::ga2test::mem(0xc01010u), b, 16);
        f.enter(0u);
        GA2T_CHECK(fbits(Common_InnerProduct_C00760(gptr<float>(0xc01000u), gptr<float>(0xc01010u))) == fbits(32.0f));
        f.enter(kAddr_Common_InnerProduct_C00760);
        GA2T_CHECK(fbits(Common_InnerProduct_C00760(gptr<float>(0xc01000u), gptr<float>(0xc01010u))) == fbits(32.0f));
        GA2T_CHECK(f.ctx->pc == GEnv::kReturn);
        GA2T_CHECK(f.reg(29u) == GEnv::kStack);
        GA2T_CHECK(fbits(f.ctx->f[0]) == fbits(32.0f));

        // C00195: node pool push unless the whole register is zero
        {
            const uint32_t pool = nodePool(), n0 = 0xc02000u, n1 = 0xc02100u;
            const uint32_t tag = perDisc(0x10b888u, 0x10b8f0u, 0x10b908u, 0x10b8f0u, 0x10b8f0u);
            auto setup = [&] {
                wr(pool + 8, n0);
                wr(n0 + 0x10, n1);
                wr(pool + 0xc, 0x5555u);
                wr(pool + 0x10, 1u);
                wr(pool + 0x14, 1u);
            };
            setup();
            f.enter(kAddr_Common_ReleasePoolNode_C00195);
            Common_ReleasePoolNode_C00195(0xc03000u);
            GA2T_CHECK(f.returned(kAddr_Common_ReleasePoolNode_C00195 + 0x30u));
            GA2T_CHECK(rd(n0) == 0u && rd(n0 + 4) == tag && rd(n0 + 8) == 0xc03000u && rd(n0 + 0xc) == 2u);
            GA2T_CHECK(rd(pool + 8) == n1 && rd(pool + 0xc) == n0 && rd(pool + 0x10) == 2u);
            setup();
            f.enter(kAddr_Common_ReleasePoolNode_C00195);
            Common_ReleasePoolNode_C00195(0u);
            GA2T_CHECK(f.returned(kAddr_Common_ReleasePoolNode_C00195 + 0x30u));
            GA2T_CHECK(rd(pool + 8) == n0 && rd(pool + 0x10) == 1u && f.reg(6u) == 0u);
            f.enter(0u);
            Common_ReleasePoolNode_C00195(0x100000000ull); // nonzero register, zero low word
            GA2T_CHECK(rd(n0 + 8) == 0u && rd(pool + 0x10) == 2u && rd(n0 + 4) == tag);

            // C00617: replace the reference at +0x28
            const uint32_t obj = 0xc04000u, oldNode = 0xc05000u, value = 0xc06000u;
            const uint32_t ctag = perDisc(0x120a98u, 0x120cb0u, 0x120b18u, 0x120cb0u, 0x120cb0u);
            setup();
            wr(obj + 8, 0u);
            wr(obj + 0x28, oldNode);
            wr(value + 0x18, 5u);
            f.enter(kAddr_Common_ReplaceReference_C00617);
            GA2T_CHECK(Common_ReplaceReference_C00617(0u, obj, value) == 1u);
            GA2T_CHECK(f.returned(kAddr_Common_ReplaceReference_C00617 + 0x68u) && f.reg(2u) == 1u);
            GA2T_CHECK(rd(obj + 0x28) == value && rd(value + 0x18) == 6u);
            GA2T_CHECK(rd(n0 + 4) == ctag && rd(n0 + 8) == oldNode && rd(n0 + 0xc) == 2u && rd(pool + 0x10) == 2u);
            setup();
            wr(n0, 0xdeadu);
            wr(obj + 0x28, 0u); // no old node: no push; new value 0: no AddRef
            f.enter(kAddr_Common_ReplaceReference_C00617);
            GA2T_CHECK(Common_ReplaceReference_C00617(0u, obj, 0u) == 1u);
            GA2T_CHECK(f.returned(kAddr_Common_ReplaceReference_C00617 + 0x68u));
            GA2T_CHECK(rd(obj + 0x28) == 0u && rd(n0) == 0xdeadu && rd(pool + 0x10) == 1u);
            wr(obj + 8, 1u); // busy object: nothing changes, result 0
            wr(obj + 0x28, oldNode);
            f.enter(kAddr_Common_ReplaceReference_C00617);
            GA2T_CHECK(Common_ReplaceReference_C00617(0u, obj, value) == 0u);
            GA2T_CHECK(f.returned(kAddr_Common_ReplaceReference_C00617 + 0x68u) && f.reg(2u) == 0u);
            GA2T_CHECK(rd(obj + 0x28) == oldNode && rd(value + 0x18) == 6u);
            f.enter(0u);
            GA2T_CHECK(Common_ReplaceReference_C00617(7u, 0u, value) == 0u); // null object
            wr(obj + 8, 0u);
            wr(0x18u, 0u);
            wr(obj + 0x28, 0u);
            GA2T_CHECK(Common_ReplaceReference_C00617(0u, obj, 0x100000000ull) == 1u); // AddRef on the zero low word
            GA2T_CHECK(rd(obj + 0x28) == 0u && rd(0x18u) == 1u);
        }

        // C04514: bit array (count at +0x70, words at *(+0x78))
        {
            const uint32_t self = 0xc07000u, words = 0xc07100u;
            const uint32_t jr = kAddr_Common_SetBit_C04514 + 0x94u + (GA2_DISC == 0 ? 4u : 0u);
            const uint32_t jrFail = kAddr_Common_SetBit_C04514 + 0x1cu + (GA2_DISC == 0 ? 4u : 0u);
            wr(self + 0x70, 70u);
            wr(self + 0x78, words);
            f.enter(kAddr_Common_SetBit_C04514);
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 0, 1u) == 1u && f.returned(jr) && f.reg(2u) == 1u);
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 33, 5u) == 1u && Common_SetBit_C04514(gptr<void>(self), 69, 1u) == 1u);
            GA2T_CHECK(rd(words) == 1u && rd(words + 4) == 2u && rd(words + 8) == 0x20u);
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 33, 0u) == 1u && rd(words + 4) == 0u);
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 31, 0x100000000ull) == 1u && rd(words) == 0x80000001u);
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 0, 0u) == 1u && rd(words) == 0x80000000u);
            f.enter(kAddr_Common_SetBit_C04514);
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 70, 1u) == 0u && f.returned(jrFail) && f.reg(2u) == 0u);
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), -1, 1u) == 0u);
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 0x100000001ll, 1u) == 0u); // the whole register is compared
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 0xffffffffll, 1u) == 0u);
            GA2T_CHECK(rd(words + 8) == 0x20u && rd(words + 0xc) == 0u);
            wr(self + 0x70, 0x80000000u); // a negative count rejects everything
            GA2T_CHECK(Common_SetBit_C04514(gptr<void>(self), 0, 1u) == 0u);
        }

        // C00043: caller info of a block header
        {
            const uint32_t text = noCallerText();
            std::memcpy(::ga2test::mem(text), "ABCDEFGHIJKLMNOP", 17);
            const uint32_t p = 0xc08100u, outWord = 0xc08200u, outA = 0xc08300u, outB = 0xc08400u;
            auto clear = [&] {
                wr(outWord, 0u);
                for (uint32_t i = 0; i != 16u; ++i)
                {
                    wb(outA + i, 0x55u);
                    wb(outB + i, 0x66u);
                }
            };
            clear();
            wr(p - 8u, 2u); // type 2, no owner offset
            wr(p - 0xcu, 0x1234u);
            f.enter(kAddr_Common_GetBlockCallerInfo_C00043);
            GA2T_CHECK(Common_GetBlockCallerInfo_C00043(9u, gptr<void>(p), outWord, outA, outB) == 1u);
            GA2T_CHECK(f.returned(kAddr_Common_GetBlockCallerInfo_C00043 + 0xd8u) && f.reg(2u) == 1u);
            GA2T_CHECK(rd(outWord) == 0x1234u);
            for (uint32_t i = 0; i != 15u; ++i)
                GA2T_CHECK(rb(outA + i) == 'A' + i && rb(outB + i) == 'A' + i);
            GA2T_CHECK(rb(outA + 15u) == 0x55u && rb(outB + 15u) == 0x66u);
            clear();
            GA2T_CHECK(Common_GetBlockCallerInfo_C00043(9u, gptr<void>(p), 0u, 0u, outB) == 1u);
            GA2T_CHECK(rd(outWord) == 0u && rb(outA) == 0x55u && rb(outB) == 'A');
            // owner offset 0x40: the type is read from the owning block 0x40 + 0x10 below
            const uint32_t owner = p - 0x40u - 0x10u;
            wr(p - 8u, 0x40u | 3u); // own nibble 3 is not looked at
            wr(owner + 8u, 2u);
            wr(owner + 4u, 0x4321u);
            clear();
            GA2T_CHECK(Common_GetBlockCallerInfo_C00043(9u, gptr<void>(p), outWord, outA, 0u) == 1u);
            GA2T_CHECK(rd(outWord) == 0x4321u && rb(outA + 14u) == 'O');
            wr(owner + 8u, 5u); // wrong type
            clear();
            f.enter(kAddr_Common_GetBlockCallerInfo_C00043);
            GA2T_CHECK(Common_GetBlockCallerInfo_C00043(9u, gptr<void>(p), outWord, outA, outB) == 0u);
            GA2T_CHECK(f.returned(kAddr_Common_GetBlockCallerInfo_C00043 + 0xd8u) && f.reg(2u) == 0u);
            GA2T_CHECK(rd(outWord) == 0u && rb(outA) == 0x55u);
        }

        // C00526: anchors of a rectangle x 10, y 20, w 30, h 40
        {
            const uint32_t out = 0xc09000u, pt = 0xc09100u, rect = 0xc09200u;
            const auto setRect = [&] {
                wr(rect + 0x3c, fbits(10.0f));
                wr(rect + 0x40, fbits(20.0f));
                wr(rect + 0x4c, fbits(30.0f));
                wr(rect + 0x50, fbits(40.0f));
            };
            const auto run = [&](int64_t mode, float x, float y, float &result) {
                setRect();
                wr(pt, fbits(x));
                wr(pt + 4, fbits(y));
                wr(out, 0xaaaaaaaau);
                f.enter(kAddr_Common_RectAnchorDistance_C00526);
                const uint32_t r = Common_RectAnchorDistance_C00526(gptr<float>(out), gptr<const float>(pt), gptr<const void>(rect), mode);
                GA2T_CHECK(f.returned(kAddr_Common_RectAnchorDistance_C00526 + 0x150u));
                result = bitsf(rd(out));
                return r;
            };
            float d = 0.0f;
            // mode 0: anchor (25, 60), rejected when y < 60
            GA2T_CHECK(run(0, 30.0f, 70.0f, d) == 1u && fbits(d) == fbits(125.0f));
            GA2T_CHECK(run(0, 30.0f, 59.5f, d) == 0u && rd(out) == 0xaaaaaaaau);
            // mode 1: anchor (25, 20), rejected when 20 < y
            GA2T_CHECK(run(1, 30.0f, 15.0f, d) == 1u && fbits(d) == fbits(50.0f));
            GA2T_CHECK(run(1, 30.0f, 20.5f, d) == 0u);
            GA2T_CHECK(run(1, 25.0f, 20.0f, d) == 1u && fbits(d) == fbits(0.0f));
            // mode 2: anchor (40, 40), rejected when x < 40
            GA2T_CHECK(run(2, 45.0f, 44.0f, d) == 1u && fbits(d) == fbits(41.0f));
            GA2T_CHECK(run(2, 39.0f, 40.0f, d) == 0u);
            // mode 3: anchor (10, 40), rejected when 10 < x
            GA2T_CHECK(run(3, 5.0f, 44.0f, d) == 1u && fbits(d) == fbits(41.0f));
            GA2T_CHECK(run(3, 11.0f, 40.0f, d) == 0u);
            GA2T_CHECK(run(4, 5.0f, 44.0f, d) == 0u && run(-1, 5.0f, 44.0f, d) == 0u);
            GA2T_CHECK(run(0x100000001ll, 30.0f, 70.0f, d) == 0u); // the whole register is compared (1 is not 0x100000001)
            GA2T_CHECK(run(0x100000000ll, 30.0f, 70.0f, d) == 0u);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT40SmallTests);
} // namespace tests
GA2_END_DISC_NS

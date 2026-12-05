// libmpeg's reference image bookkeeping (N5, group a): _updateRefImage of the SDK's MPEG decoder. The decoder context is a
// large block (fields read at +0x158..+0x1f4 and +0x838/+0x840); its members are named by offset only, nothing in the
// program names them. The context holds, from +0x1c8, three image descriptor pointers (+0x1c8, +0x1d8, +0x1e8) and their
// swap partners (+0x1cc, +0x1dc, +0x1ec) plus three "current" pointers (+0x1d0, +0x1e0, +0x1f0); every descriptor has a
// word at +0x28 that this code sets to 0 and tests against 1, and a header block (+0x18 .. +0x60) that is filled from the
// context at the end.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // the int word at +0x28 of the descriptor at guest address p
    int32_t &flag28(uint32_t p) { return field<int32_t>(gptr<void>(p), 0x28); }
}

// orig zettai 0x0024e698, mugen-1 0x00268298, mugen-2 0x00250148, eigou-1 0x00275010, eigou-2 0x00269308; cluster 5244
// _updateRefImage (SDK symbol database match): called per decoded picture with `keep` (a1): selects/rotates the three
// image descriptors by the picture structure at +0x160 and the picture type at +0x184, resets the descriptor flags, and
// copies the picture parameters into the header block of the descriptor that is current for the type. Returns 1 when the
// descriptors the picture refers to are ready (flag 1), else 0. For a type outside 1..3 the original's "current descriptor"
// is the null pointer: it writes through address 0 (stores at 0x28 and 0x18..0x60) and so do we.
int32_t Mpeg_updateRefImage(gptr<void> ctx, int32_t keep)
{
    auto I = [&](uint32_t off) -> int32_t & { return field<int32_t>(ctx, off); };
    auto U = [&](uint32_t off) -> uint32_t & { return field<uint32_t>(ctx, off); };

    int32_t t1 = I(0x184);
    const int32_t t2 = I(0x160);
    uint32_t t0 = 0;
    int32_t t5 = 0;
    const int32_t t3 = (t1 == 3) ? 2 : 4;

    if (t2 == 3)
    {
        I(0x1d0) = I(0x1d4);
        I(0x1e0) = I(0x1e4);
        I(0x1f0) = I(0x1f4);
        if (!(static_cast<int32_t>(static_cast<uint32_t>(I(0xb4)) + static_cast<uint32_t>(I(0xb8))) < t3))
        {
            I(0xfc) = 0;
            I(0x1b8) = 0;
            I(0x1b4) = 0;
        }
        if (I(0xfc) == 0 && I(0x1b8) == 0)
            I(0xfc) = 0;
        else if (I(0x1b4) != 0)
            I(0xfc) = 0;
        else
        {
            // no descriptor is kept: clear the flags of all three
            const uint32_t p0 = U(0x1c8);
            const uint32_t p1 = U(0x1d8);
            flag28(p0) = 0;
            const uint32_t p2 = U(0x1e8);
            flag28(p1) = 0;
            flag28(p2) = 0;
            t1 = I(0x184);
            I(0xfc) = 0;
        }
        I(0x1b8) = 0;
        if (t1 == 3)
        {
            uint32_t p;
            if (flag28(U(0x1c8)) == 1)
                p = U(0x1cc);
            else
            {
                if (I(0x1b4) == 0)
                    goto done;
                p = U(0x1cc);
            }
            t5 = (flag28(p) == 1) ? 1 : 0;
        }
        else
        {
            uint32_t p;
            bool first = true;
            if (flag28(U(0x1d8)) == 1)
            {
                if (flag28(U(0x1e8)) != 1)
                    first = false;
            }
            else
                first = false;
            if (first)
                p = U(0x1dc);
            else
            {
                if (I(0x1b4) == 0)
                    goto done;
                p = U(0x1dc);
            }
            if (flag28(p) != 1)
                goto done;
            p = U(0x1ec);
            t5 = (flag28(p) == 1) ? 1 : 0;
        }
    }
    else
    {
        if (keep == 0)
        {
            // swap each descriptor with its partner
            const uint32_t a2 = U(0x1c8);
            const uint32_t a0 = U(0x1cc);
            U(0x1cc) = a2;
            const uint32_t a2b = U(0x1d8);
            const uint32_t v1 = U(0x1dc);
            U(0x1dc) = a2b;
            const uint32_t a2c = U(0x1e8);
            const uint32_t v0 = U(0x1ec);
            U(0x1c8) = a0;
            U(0x1d8) = v1;
            U(0x1e8) = v0;
            U(0x1ec) = a2c;
        }
        {
            const uint32_t v0 = U(0x1cc);
            const uint32_t a0 = U(0x1dc);
            const uint32_t v1 = U(0x1ec);
            U(0x1d0) = v0;
            U(0x1e0) = a0;
            U(0x1f0) = v1;
        }
        if (t1 == 3)
        {
            if (t2 == 2)
            {
                if (flag28(U(0x1c8)) == 1)
                    t5 = 1;
            }
            else
                t5 = 1;
        }
        else
        {
            const uint32_t sel = (t1 != 1) ? U(0x1dc) : U(0x1ec);
            if (t2 != 2)
                t5 = 1;
            else
            {
                if (keep != 0 && flag28(sel) == 1)
                    t5 = 1;
                else
                {
                    const int32_t a0 = flag28(U(0x1d8));
                    if (a0 == 1)
                    {
                        const int32_t v1 = flag28(U(0x1e8));
                        if (v1 == a0)
                            t5 = 1;
                    }
                }
            }
        }
    }
done:
    // clear the flag of the descriptor that is current for the picture type
    // (UNVERIFIED: the null "current descriptor" of a type outside 1..3 is a path the decoder is not expected to take)
    if (t1 == 2)
    {
        t0 = U(0x1f0);
        flag28(t0) = 0;
    }
    else if (t1 < 3)
    {
        if (t1 == 1)
        {
            t0 = U(0x1e0);
            flag28(t0) = 0;
        }
        else
            flag28(0) = 0; // t0 stays 0: the original stores at address 0x28
    }
    else if (t1 == 3)
    {
        t0 = U(0x1d0);
        flag28(t0) = 0;
    }
    else
        flag28(0) = 0;

    // the header block of that descriptor
    const gptr<void> d(t0);
    field<uint64_t>(d, 0x18) = field<uint64_t>(ctx, 0x838);
    field<int32_t>(d, 0x2c) = I(0x160);
    field<uint64_t>(d, 0x20) = field<uint64_t>(ctx, 0x840);
    field<int32_t>(d, 0x30) = I(0x184);
    field<int32_t>(d, 0x34) = I(0x14c);
    field<int32_t>(d, 0x38) = I(0x198);
    field<int32_t>(d, 0x3c) = I(0x188);
    field<int32_t>(d, 0x40) = I(0x194);
    field<int32_t>(d, 0x44) = I(0x19c);
    field<int32_t>(d, 0x48) = I(0x1a0);
    field<int32_t>(d, 0x4c) = I(0x1a4);
    field<int32_t>(d, 0x50) = I(0x1a8);
    field<int32_t>(d, 0x54) = I(0x1ac);
    field<int32_t>(d, 0x58) = I(0x1b0);
    field<int32_t>(d, 0x5c) = I(0x158);
    field<int32_t>(d, 0x60) = I(0x15c);
    return t5;
}
GA2_END_DISC_NS

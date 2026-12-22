// t172: art-free tests of the clump loader (C04845) and copy (C04846). Expected values are worked out from the listings;
// the matrix expected values are built with the VU0 matrix natives in the order the listing calls them.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n6_f.h"
#include "w_t172_support.h"

#include <cmath>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t172test;

    namespace
    {
        constexpr uint32_t kSrc = 0x00a40000u, kSrcFrames = 0x00a41000u, kSrcTextures = 0x00a42000u,
                           kSrcAtomics = 0x00a43000u, kSrcTrailer = 0x00a44000u, kDst = 0x00a48000u, kHeap = 0x00a3f000u,
                           kPlug0 = 0x00a50000u, kPlug1 = 0x00a50100u, kVt = 0x00a50200u, kRef0 = 0x00a50300u,
                           kRef1 = 0x00a50400u, kOther = 0x00a50500u, kScratch = 0x00a51000u, kModel = 0x00a60000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kNullLine = 0x2f3u, kCloneLine = 0x304u;
#else
        constexpr uint32_t kNullLine = 0x2f6u, kCloneLine = 0x307u;
#endif
        struct Call
        {
            unsigned stub;
            uint32_t t0, t1;
        };
        std::vector<Call> calls;
        uint32_t zeroAt;    // a word the stub `zeroStub` clears
        unsigned zeroStub;

        void stubEffect(unsigned stub, R5900Context *ctx)
        {
            calls.push_back({stub, static_cast<uint32_t>(get(*ctx, 8u)), static_cast<uint32_t>(get(*ctx, 9u))});
            if (zeroAt != 0u && stub == zeroStub)
                put32(zeroAt, 0u);
        }
        void putFloat(uint32_t at, float v) { put32(at, floatBitsOf(v)); }
        float getFloat(uint32_t at) { return floatOf(get32(at)); }

        void seedGlobals()
        {
            calls.clear();
            zeroAt = 0u;
            zeroStub = 0u;
            stubs().effect = &stubEffect;
            put32(kData_Word_AtomicStride_t172, 0x40u);
            put32(kData_Word_ClumpExtra_t172, 0x40u); // the plug-in size includes the 0x30 byte header
            put32(kData_Word_ClumpBase_t172, 0x111u);
            put32(kData_Word_ClumpSize_t172, 0x222u);
            put32(kData_Word_AtomicBase_t172, 0x333u);
            put32(kData_Word_AtomicSize_t172, 0x444u);
            // the plug-in table (and entry table): the count before the entry pointers
            put32(kData_PlugInTable_7fb788 - 4u, 2u);
            put32(kData_PlugInTable_7fb788, kPlug0);
            put32(kData_PlugInTable_7fb788 + 4u, kPlug1);
            put32(kData_EntryTable_7fb780 + 4u, 2u);
            put32(kPlug0, 0x10u);
            put32(kPlug1, 0x11u);
            put32(kHeap, 0x80000077u);
            put32(kHeap + 4u, stubAddress(0));
            text(kData_Str_ClumpErrorFormat_t172, "E %x;");
            text(kData_Str_ClumpAssertFormat_t172, "A %x %x %x %x;");
            text(kData_Str_ClumpNoMemoryMessage_t172, "M;");
            text(kData_Str_ClumpBadModelMessage_t172, "B;");
            text(kData_Str_ClumpBadVersionMessage_t172, "V %x %x;");
            text(kData_Str_ClumpNoTextureNameMessage_t172, "N %x;");
            text(kData_Str_ClumpNoTextureMessage_t172, "T %x;");
        }

        // A source clump: two frames (the second the child of the first), two textures, two atomics, a trailer.
        void seedSource()
        {
            seedGlobals();
            put32(kSrc + 4u, kSrcFrames);
            put32(kSrc + 8u, 2u);
            put32(kSrc + 0x10u, kSrcTextures);
            put32(kSrc + 0x14u, 2u);
            put32(kSrc + 0x18u, kSrcAtomics);
            put32(kSrc + 0x1cu, 2u);
            put32(kSrc + 0x20u, kSrcTrailer);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t f = kSrcFrames + i * 0xc0u;
                put32(f, 100u + i);
                put32(f + 0xcu, i == 0u ? 0xffffffffu : 100u);
                put32(f + 0x14u, 0xffffffffu);
                put32(f + 0x1cu, i == 0u ? 101u : 0xffffffffu);
                for (uint32_t d = 0; d < 4u; ++d)
                    putFloat(f + 0x30u + d * 0x14u, 1.0f);
                for (uint32_t c = 0; c < 3u; ++c)
                    putFloat(f + 0x60u + 4u * c, (i == 0u ? 1.0f : 10.0f) * static_cast<float>(c + 1u));
                const uint32_t t = kSrcTextures + i * 0x80u;
                fill(t, 0x50u, 5u + i);
                put32(t, 200u + i);
                put32(t + 0x58u, 9u);
                put32(t + 0x5cu, i == 0u ? kRef0 : 0u);
            }
            put32(kRef0 + 0x18u, 4u);
            put32(kOther, 999u);
            put32(kSrcAtomics + 0x10u, kSrcFrames + 0xc0u);
            put32(kSrcAtomics + 0x14u, kSrcTextures + 0x80u);
            put32(kSrcAtomics + 0xcu, kVt);
            put32(kVt + 0x6cu, stubAddress(2));
            put32(kSrcAtomics + 0x40u + 0x10u, kOther);
            put32(kSrcAtomics + 0x40u + 0x14u, kOther);
            fill(kSrcTrailer, 0x28u, 77u);
            put32(kPlug0 + 0x5cu, stubAddress(3));
            put32(kData_Word_ClumpCopy_t172, stubAddress(1));
            put32(kData_Word_AtomicCopy_t172, stubAddress(1));
        }
    }

    int runW172Clone()
    {
        const int before = counters().failures;
        constexpr uint32_t frames = kDst + 0x40u, atomics = kDst + 0x1c0u, textures = kDst + 0x240u, trailer = kDst + 0x340u;
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (w.env.ok)
            {
                seedSource();
                stubs().results[0] = {kDst};
                const uint32_t result = AxlClumpClone(kSrc, gptr<void>(kHeap)).addr;
                GA2T_CHECK(result == kDst);
                const auto &seen = stubs().seen;
                // allocate, plug-in copy, atomic 0's owner, clump copy, two atomic copies
                GA2T_CHECK(seen.size() == 6u && calls.size() == 6u);
                if (seen.size() == 6u)
                {
                    GA2T_CHECK(seen[0].a0 == sx(0x80000077u) && seen[0].a1 == 0x370u && seen[0].a2 == 0x10u);
                    GA2T_CHECK(seen[0].a3 == kData_Str_ClumpAllocName_t172);
                    GA2T_CHECK(calls[0].t0 == kData_Str_ClumpFile_t172 && calls[0].t1 == kCloneLine);
                    GA2T_CHECK(seen[1].stub == 3u && seen[1].a0 == kDst && seen[1].a1 == kSrc && seen[1].a2 == kHeap);
                    GA2T_CHECK(seen[2].stub == 2u && seen[2].a0 == atomics && seen[2].a1 == kSrcAtomics);
                    GA2T_CHECK(seen[2].a2 == kDst && seen[2].a3 == kSrc && calls[2].t0 == kHeap);
                    GA2T_CHECK(seen[3].stub == 1u && seen[3].a0 == kDst && seen[3].a1 == kSrc && seen[3].a2 == 0x111u &&
                               seen[3].a3 == 0x222u);
                    for (uint32_t i = 0; i < 2u; ++i)
                        GA2T_CHECK(seen[4u + i].a0 == atomics + 0x40u * i && seen[4u + i].a1 == kSrcAtomics + 0x40u * i &&
                                   seen[4u + i].a2 == 0x333u && seen[4u + i].a3 == 0x444u);
                }
                GA2T_CHECK(get32(kDst + 4u) == frames && get32(kDst + 8u) == 2u && get32(kDst + 0xcu) == frames);
                GA2T_CHECK(get32(kDst + 0x10u) == textures && get32(kDst + 0x14u) == 2u);
                GA2T_CHECK(get32(kDst + 0x18u) == atomics && get32(kDst + 0x1cu) == 2u);
                GA2T_CHECK(get32(kDst + 0x20u) == trailer && get32(kDst + 0x24u) == kHeap);
                // the world matrices: the child is moved by its parent
                for (uint32_t c = 0; c < 3u; ++c)
                {
                    GA2T_CHECK(getFloat(frames + 0xa0u + 4u * c) == static_cast<float>(c + 1u));
                    GA2T_CHECK(getFloat(frames + 0xc0u + 0xa0u + 4u * c) == 11.0f * static_cast<float>(c + 1u));
                }
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    const uint32_t t = textures + i * 0x80u;
                    GA2T_CHECK(same(t, kSrcTextures + i * 0x80u, 0x50u));
                    GA2T_CHECK(get32(t + 0x58u) == 1u && get32(t + 0x50u) == t + 0x6cu && get32(t + 0x54u) == t + 0x6cu);
                }
                GA2T_CHECK(get32(kRef0 + 0x18u) == 5u);
                GA2T_CHECK(get32(atomics + 0x10u) == frames + 0xc0u && get32(atomics + 0x14u) == textures + 0x80u);
                GA2T_CHECK(get32(atomics + 0x40u + 0x10u) == 0u && get32(atomics + 0x40u + 0x14u) == 0u);
                GA2T_CHECK(same(trailer, kSrcTrailer, 0x28u) && *mem(trailer + 0x28u) == 0u);
                GA2T_CHECK(w.lastBreak() == 0u && w.out().empty());
            }
        }
        {
            World w; // no textures, no atomics, no callbacks
            if (w.env.ok)
            {
                seedSource();
                put32(kSrc + 0x14u, 0u);
                put32(kSrc + 0x1cu, 0u);
                put32(kPlug0 + 0x5cu, 0u);
                put32(kData_Word_ClumpCopy_t172, 0u);
                stubs().results[0] = {kDst};
                GA2T_CHECK(AxlClumpClone(kSrc, gptr<void>(kHeap)).addr == kDst);
                GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a1 == (4u + 24u) * 16u + 0x30u);
                GA2T_CHECK(get32(kDst + 0x10u) == 0u && get32(kDst + 0x20u) == atomics);
            }
        }
        // the allocation fails: the size rounds a negative plug-in size toward zero; a null source asserts first
        for (const int32_t extra : {-0x40, -1, -0x10, 0x11})
        {
            for (const uint64_t source : {uint64_t{kSrc}, uint64_t{0}})
            {
                World w;
                if (!w.env.ok)
                    break;
                seedSource();
                put32(kData_Word_ClumpExtra_t172, static_cast<uint32_t>(extra));
                GA2T_CHECK(AxlClumpClone(source, gptr<void>(kHeap)).addr == 0u);
                GA2T_CHECK(stubs().seen.size() == 1u);
                const int32_t quads = extra == -0x40 ? -3 : extra == -0x10 ? 0 : extra == -1 ? 0 : 2;
                const uint32_t body = source != 0u ? 16u + 24u + 8u : 0u;
                GA2T_CHECK(stubs().seen[0].a1 == sx((static_cast<uint32_t>(quads) + body) * 16u + 0x30u));
                const std::string report = format("E %x;M;", kData_Str_ClumpCloneName_t172);
                if (source != 0u)
                    GA2T_CHECK(w.out() == report && w.lastBreak() == 0u);
                else
                {
                    GA2T_CHECK(w.out() == format("A %x %x %x %x;", kData_Str_ClumpFile_t172, kNullLine,
                                                 kData_Str_ClumpCloneName_t172, kData_Str_ClumpCloneExpression_t172) +
                                              report);
                    GA2T_CHECK(w.lastBreak() == kAddr_AxlClumpClone + 0x64u);
                }
            }
        }
        {
            World w; // the plug-in's copy takes the texture array away: the first walk asserts
            if (w.env.ok)
            {
                seedSource();
                put32(kSrc + 0x1cu, 0u);
                put32(0x58u, 0u);
                zeroStub = 3u;
                zeroAt = kDst + 0x10u;
                stubs().results[0] = {kDst};
                (void)AxlClumpClone(kSrc, gptr<void>(kHeap));
                GA2T_CHECK(w.lastBreak() == kAddr_AxlClumpClone + 0x3a4u);
            }
        }
        {
            World w; // the owner's copy of atomic 0 takes it away: atomic 1's search asserts
            if (w.env.ok)
            {
                seedSource();
                zeroStub = 2u;
                zeroAt = kDst + 0x10u;
                put32(0u, 1u);
                put32(0x80u, 2u);
                stubs().results[0] = {kDst};
                (void)AxlClumpClone(kSrc, gptr<void>(kHeap));
                GA2T_CHECK(w.lastBreak() == kAddr_AxlClumpClone + 0x58cu);
                GA2T_CHECK(get32(atomics + 0x40u + 0x14u) == 0u);
            }
        }
        {
            World w; // the atomic's texture id names the first texture; the frame id the first frame
            if (w.env.ok)
            {
                seedSource();
                put32(kSrcAtomics + 0x10u, kSrcFrames);
                put32(kSrcAtomics + 0x14u, kSrcTextures);
                stubs().results[0] = {kDst};
                (void)AxlClumpClone(kSrc, gptr<void>(kHeap));
                GA2T_CHECK(get32(atomics + 0x10u) == frames && get32(atomics + 0x14u) == textures);
                GA2T_CHECK(w.lastBreak() == 0u);
            }
        }
        return counters().failures - before;
    }

    namespace
    {
        // Appends a chunk (tag, size, count, data) at `at`; returns its data address and moves `at` behind it.
        uint32_t chunk(uint32_t &at, uint32_t tag, uint32_t size, uint32_t count)
        {
            put32(at, tag);
            put32(at + 4u, size);
            put32(at + 8u, count);
            const uint32_t data = at + 0x10u;
            at = data + size;
            return data;
        }

        struct Model
        {
            uint32_t fram, atom, mtrl, cbbx, gbbx, geog, tex, frames, atomics, materials;
        };
        constexpr uint32_t kFram = 0x4d415246u, kAtom = 0x4d4f5441u, kMtrl = 0x4c52544du, kCbbx = 0x58424243u,
                           kGbbx = 0x58424247u, kGeog = 0x474f4547u, kPlgi = 0x49474c50u, kBbox = 0x584f4242u,
                           kGeom = 0x4d4f4547u, kEnd = 0x20444e45u;

        // Three frames, three atomics of six entries, four materials, two geometry records.
        Model buildModel(uint32_t frames, uint32_t atomics, uint32_t materials, bool box)
        {
            Model m{};
            m.frames = frames;
            m.atomics = atomics;
            m.materials = materials;
            uint32_t at = kModel;
            put32(at, 0x4f464e49u); // "INFO"
            put32(at + 4u, 0x10u);
            put32(at + 0x10u, 0x5f4f5841u); // "AXO_"
            put32(at + 0x14u, 5u);
            at += 0x20u;
            m.fram = chunk(at, kFram, frames * 0x3cu + 4u, frames);
            for (uint32_t i = 0; i < frames; ++i)
            {
                const uint32_t f = m.fram + i * 0x3cu;
                put32(f, 100u + i);
                put32(f + 4u, 0x500u + i);
                put32(f + 8u, 0x600u + i);
                for (uint32_t c = 0; c < 3u; ++c)
                {
                    putFloat(f + 0xcu + 4u * c, static_cast<float>(c + 1u) * (i == 1u ? 10.0f : 1.0f)); // translate
                    putFloat(f + 0x24u + 4u * c, i == 0u ? 2.0f : 1.0f);                                 // scale
                }
                if (i == 2u) // rotate: one angle of each axis out of the range
                {
                    putFloat(f + 0x18u, 7.0f);
                    putFloat(f + 0x1cu, -4.0f);
                    putFloat(f + 0x20u, 0.5f);
                }
                put32(f + 0x30u, i == 0u ? 0xffffffffu : 100u);
                put32(f + 0x34u, i == 1u ? 102u : 0xffffffffu);
                put32(f + 0x38u, i == 0u ? 101u : 0xffffffffu);
            }
            const uint32_t perAtomic = 6u * 8u;
            m.atom = chunk(at, kAtom, atomics * perAtomic, atomics);
            put32(m.atom - 4u, perAtomic);
            const uint32_t entries[3][6][2] = {
                {{kPlgi, 0x10u}, {kFram, 101u}, {kMtrl, 201u}, {kBbox, 2u}, {kGeom, 1u}, {0x12345678u, 0x99u}},
                {{kPlgi, 0x77u}, {kFram, 100u}, {kMtrl, 200u}, {kBbox, 0u}, {kGeom, 0u}, {0x12345678u, 0x9au}},
                {{kFram, 101u}, {kFram, 555u}, {kMtrl, 201u}, {kMtrl, 555u}, {kPlgi, 0x11u}, {0x12345678u, 0x9bu}}};
            for (uint32_t i = 0; i < atomics; ++i)
                for (uint32_t j = 0; j < 6u; ++j)
                {
                    put32(m.atom + i * perAtomic + j * 8u, entries[i][j][0]);
                    put32(m.atom + i * perAtomic + j * 8u + 4u, entries[i][j][1]);
                }
            m.mtrl = chunk(at, kMtrl, materials * 0x44u + 4u, materials);
            const int32_t ids[4] = {5, 6, 7, -1};
            for (uint32_t i = 0; i < materials; ++i)
            {
                const uint32_t e = m.mtrl + i * 0x44u;
                for (uint32_t o = 0; o < 0x44u; o += 4u)
                    put32(e + o, 0x70000000u + i * 0x100u + o);
                put32(e, 200u + i);
                put32(e + 0x3cu, static_cast<uint32_t>(ids[i]));
                put32(e + 0x40u, 0x102u);
            }
            if (box)
            {
                m.cbbx = chunk(at, kCbbx, 0x30u, 1u);
                fill(m.cbbx, 0x28u, 41u);
            }
            m.gbbx = chunk(at, kGbbx, 0x80u, 3u);
            m.geog = chunk(at, kGeog, 0x60u, 2u);
            put32(m.geog + 4u, 0x20u);
            put32(m.geog + 0x10u, 0x11u);
            put32(m.geog + 0x18u, 31u);
            const uint32_t second = m.geog + 0x30u;
            put32(second + 4u, 0x10u);
            put32(second + 0x10u, 0x55u);
            put32(second + 0x18u, 32u);
            m.tex = chunk(at, 0x20584554u, 2u * 0x24u + 8u, 2u);
            put32(m.tex, 5u);
            text(m.tex + 4u, "woodA");
            put32(m.tex + 0x24u, 6u);
            text(m.tex + 0x28u, "stoneB");
            chunk(at, kEnd, 0u, 0u);
            return m;
        }

        void seedLoad()
        {
            seedGlobals();
            // the sine polynomial's coefficients the rotation natives read (Taylor c9 c7 c5 c3)
            const float coefficients[4] = {2.7557319e-06f, -1.984127e-04f, 8.3333333e-03f, -1.6666667e-01f};
            for (uint32_t i = 0; i < 4u; ++i)
                putFloat(kData_Vu0SinCoefs + 4u * i, coefficients[i]);
            // one texture entry named "woodA"
            put32(kData_NodeList_7fb700, kRef0 + 0x1cu);
            put32(kRef0 + 0x1cu, kData_NodeList_7fb700);
            text(kRef0 + 0x34u, "woodA");
            put32(kRef0 + 0x18u, 4u);
            put32(kPlug0 + 0x54u, stubAddress(3));
            put32(kPlug0 + 0x64u, stubAddress(2));
            put32(kData_Word_ClumpCtor_t172, stubAddress(1));
            put32(kData_Word_AtomicCtor_t172, stubAddress(1));
        }
    }

    int runW172Load()
    {
        const int before = counters().failures;
        constexpr uint32_t frames = kDst + 0x40u, atomics = kDst + 0x280u, materials = kDst + 0x340u, box = kDst + 0x540u;
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (w.env.ok)
            {
                seedLoad();
                const Model m = buildModel(3u, 3u, 4u, true);
                stubs().results[0] = {kDst};
                const uint32_t result = Axl_BuildClumpFromModel_C04845(gptr<void>(kModel), gptr<void>(kHeap)).addr;
                GA2T_CHECK(result == kDst);
                const auto &seen = stubs().seen;
                // allocate, set-up, atomic 0's own entry, the clump's and three atomic constructors
                GA2T_CHECK(seen.size() == 7u && calls.size() == 7u);
                if (seen.size() == 7u)
                {
                    // (4 + 32 + 12 + 36) * 16 + 0x30
                    GA2T_CHECK(seen[0].a1 == 84u * 16u + 0x30u && seen[0].a2 == 0x10u);
                    GA2T_CHECK(seen[0].a3 == kData_Str_ClumpAllocName_t172 && calls[0].t0 == kData_Str_ClumpFile_t172 &&
                               calls[0].t1 == 0x11fu);
                    GA2T_CHECK(seen[1].stub == 3u && seen[1].a0 == kDst && seen[1].a1 == kModel && seen[1].a2 == kHeap);
                    GA2T_CHECK(seen[2].stub == 2u && seen[2].a0 == atomics && seen[2].a1 == m.atom + 40u &&
                               seen[2].a2 == kDst && seen[2].a3 == kHeap);
                    GA2T_CHECK(seen[3].stub == 1u && seen[3].a0 == kDst && seen[3].a1 == 0x111u && seen[3].a2 == 0x222u);
                    for (uint32_t i = 0; i < 3u; ++i)
                        GA2T_CHECK(seen[4u + i].a0 == atomics + 0x40u * i && seen[4u + i].a1 == 0x333u &&
                                   seen[4u + i].a2 == 0x444u);
                    // atomic 1 names no known plug-in and atomic 2's (0x11) has no reader: neither calls out
                }
                GA2T_CHECK(get32(kDst) == 0u && get32(kDst + 4u) == frames && get32(kDst + 8u) == 3u);
                GA2T_CHECK(get32(kDst + 0xcu) == frames && get32(kDst + 0x10u) == materials && get32(kDst + 0x14u) == 4u);
                GA2T_CHECK(get32(kDst + 0x18u) == atomics && get32(kDst + 0x1cu) == 3u && get32(kDst + 0x20u) == box);
                GA2T_CHECK(get32(kDst + 0x24u) == kHeap);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    const uint32_t f = frames + i * 0xc0u, s = m.fram + i * 0x3cu;
                    GA2T_CHECK(get32(f) == 100u + i && get32(f + 4u) == 0x500u + i && get32(f + 8u) == 0x600u + i);
                    GA2T_CHECK(get32(f + 0xcu) == get32(s + 0x30u) && get32(f + 0x14u) == get32(s + 0x34u) &&
                               get32(f + 0x1cu) == get32(s + 0x38u));
                    GA2T_CHECK(get32(f + 0xb0u) == 0x3f800000u);
                }
                // the local matrices: scale on the diagonal, then the rotations, then the translation
                // (the rotations by zero are the sine polynomial's approximation, hence the tolerance)
                for (const uint32_t diagonal : {0x30u, 0x44u, 0x58u})
                    GA2T_CHECK(std::fabs(getFloat(frames + diagonal) - 2.0f) < 0.001f);
                for (uint32_t c = 0; c < 3u; ++c)
                {
                    GA2T_CHECK(getFloat(frames + 0x60u + 4u * c) == static_cast<float>(c + 1u));
                    // world of the child: parent's scale applied to its translation
                    GA2T_CHECK(std::fabs(getFloat(frames + 0xc0u + 0xa0u + 4u * c) - 21.0f * static_cast<float>(c + 1u)) < 0.5f);
                }
                {
                    const gptr<float> m4(kScratch);
                    sceVu0UnitMatrix(m4);
                    float angle[3] = {7.0f, -4.0f, 0.5f};
                    if (GA2_DISC != 0 && GA2_DISC != 2)
                        for (float &a : angle)
                            a = Axl_WrapAngle(a);
                    sceVu0RotMatrixZ(m4, m4, angle[2]);
                    sceVu0RotMatrixX(m4, m4, angle[0]);
                    sceVu0RotMatrixY(m4, m4, angle[1]);
                    putFloat(kScratch + 0x40u, 1.0f);
                    putFloat(kScratch + 0x44u, 2.0f);
                    putFloat(kScratch + 0x48u, 3.0f);
                    put32(kScratch + 0x4cu, 0u);
                    sceVu0TransMatrix(m4, m4, gptr<float>(kScratch + 0x40u));
                    GA2T_CHECK(same(frames + 2u * 0xc0u + 0x30u, kScratch, 0x40u));
                }
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const uint32_t d = materials + i * 0x80u, s = m.mtrl + i * 0x44u;
                    GA2T_CHECK(get32(d) == 200u + i && get32(d + 4u) == get32(s + 4u));
                    GA2T_CHECK(same(d + 0x10u, s + 8u, 12u));
                    GA2T_CHECK(same(d + 0x1cu, s + 0x14u, 0x28u));
                    GA2T_CHECK(get32(d + 0x58u) == 1u);
                }
                GA2T_CHECK(get32(materials + 0x5cu) == kRef0 && get32(materials + 0x60u) == 0x112u);
                GA2T_CHECK(get32(materials + 0x80u + 0x5cu) == 0u && get32(materials + 0x80u + 0x60u) == 0x112u);
                GA2T_CHECK(get32(materials + 0x100u + 0x5cu) == 0u && get32(materials + 0x100u + 0x60u) == 0x112u);
                GA2T_CHECK(get32(materials + 0x180u + 0x5cu) == 0u && get32(materials + 0x180u + 0x60u) == 0u);
                GA2T_CHECK(get32(kRef0 + 0x18u) == 5u);
                // atomics
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    GA2T_CHECK(get32(atomics + 0x40u * i) == 1u);
                    GA2T_CHECK(get32(atomics + 0x40u * i + 4u) == kAddr_AxlAtomicRender);
                }
                GA2T_CHECK(get32(atomics + 0xcu) == kPlug0 && get32(atomics + 0x10u) == frames + 0xc0u);
                GA2T_CHECK(get32(atomics + 0x14u) == materials + 0x80u && get32(atomics + 0x18u) == m.gbbx + 80u);
                GA2T_CHECK(get32(atomics + 0x1cu) == m.geog + 0x40u && get32(atomics + 8u) == 32u);
                GA2T_CHECK(get32(atomics + 0x4cu) == 0u && get32(atomics + 0x50u) == frames &&
                           get32(atomics + 0x54u) == materials);
                GA2T_CHECK(get32(atomics + 0x58u) == m.gbbx && get32(atomics + 0x5cu) == m.geog + 0x10u &&
                           get32(atomics + 0x48u) == 31u);
                GA2T_CHECK(get32(atomics + 0x8cu) == kPlug1 && get32(atomics + 0x90u) == 0u &&
                           get32(atomics + 0x94u) == 0u);
                // the geometry records got their looked-up entries
                GA2T_CHECK(get32(m.geog + 0x14u) == kPlug1 && get32(m.geog + 0x44u) == 0u);
                GA2T_CHECK(same(box, m.cbbx, 0x28u) && *mem(box + 0x28u) == 0u);
                // material 1's name ("stoneB") has no entry, material 2's id (7) no name
                const std::string prefix = format("E %x;", kData_Str_ClumpLoadName_t172);
                const size_t split = w.out().find("T ");
                GA2T_CHECK(w.out().compare(0u, prefix.size(), prefix) == 0 && split == prefix.size());
                GA2T_CHECK(w.out().size() > split && w.out().substr(w.out().find(';', split) + 1u) == prefix + "N 7;");
                GA2T_CHECK(w.lastBreak() == 0u);
            }
        }
        {
            World w; // nothing to build: no frames, atomics or materials, no box, no callbacks
            if (w.env.ok)
            {
                seedLoad();
                put32(kPlug0 + 0x54u, 0u);
                put32(kData_Word_ClumpCtor_t172, 0u);
                (void)buildModel(0u, 0u, 0u, false);
                fill(kDst + 0x40u, 0x28u, 3u);
                stubs().results[0] = {kDst};
                GA2T_CHECK(Axl_BuildClumpFromModel_C04845(gptr<void>(kModel), gptr<void>(kHeap)).addr == kDst);
                GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a1 == 4u * 16u + 0x30u);
                GA2T_CHECK(get32(kDst + 0x10u) == 0u && get32(kDst + 0x20u) == kDst + 0x40u);
                for (uint32_t i = 0; i < 0x28u; i += 4u)
                    GA2T_CHECK(get32(kDst + 0x40u + i) == 0u);
            }
        }
        {
            World w; // the set-up callback takes the material array away: the walk asserts
            if (w.env.ok)
            {
                seedLoad();
                (void)buildModel(1u, 0u, 1u, true);
                zeroStub = 3u;
                zeroAt = kDst + 0x10u;
                put32(0x58u, 0u);
                stubs().results[0] = {kDst};
                (void)Axl_BuildClumpFromModel_C04845(gptr<void>(kModel), gptr<void>(kHeap));
                GA2T_CHECK(w.lastBreak() == kAddr_Axl_BuildClumpFromModel_C04845 + 0x738u);
            }
        }
        {
            World w; // bad model
            if (w.env.ok)
            {
                seedLoad();
                (void)buildModel(1u, 0u, 0u, false);
                put32(kModel, 0u);
                GA2T_CHECK(Axl_BuildClumpFromModel_C04845(gptr<void>(kModel), gptr<void>(kHeap)).addr == 0u);
                GA2T_CHECK(w.out() == format("E %x;B;", kData_Str_ClumpLoadName_t172) && stubs().seen.empty());
            }
        }
        {
            World w; // bad version
            if (w.env.ok)
            {
                seedLoad();
                (void)buildModel(1u, 0u, 0u, false);
                put32(kModel + 0x14u, 4u);
                GA2T_CHECK(Axl_BuildClumpFromModel_C04845(gptr<void>(kModel), gptr<void>(kHeap)).addr == 0u);
                GA2T_CHECK(w.out() == format("E %x;V %x %x;", kData_Str_ClumpLoadName_t172, 4u, 5u) && stubs().seen.empty());
            }
        }
        {
            World w; // the allocation fails
            if (w.env.ok)
            {
                seedLoad();
                (void)buildModel(1u, 1u, 1u, false);
                GA2T_CHECK(Axl_BuildClumpFromModel_C04845(gptr<void>(kModel), gptr<void>(kHeap)).addr == 0u);
                GA2T_CHECK(w.out() == format("E %x;M;", kData_Str_ClumpLoadName_t172) && stubs().seen.size() == 1u);
            }
        }
        return counters().failures - before;
    }

    GA2T_REGISTER(runW172Clone);
    GA2T_REGISTER(runW172Load);
}
GA2_END_DISC_NS

// t172: the construction of a clump from a model file (axl_clump.c).
#include "ga2gen.h"

#include "../common/w_t115_vcall.h"
#include "w_t172_clump.h"

#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using t172::sext;

namespace
{
    // Chunk tags of the model file (the four characters, little endian).
    constexpr uint32_t kFram = 0x4d415246u, kAtom = 0x4d4f5441u, kMtrl = 0x4c52544du, kCbbx = 0x58424243u, kGbbx = 0x58424247u,
                       kGeog = 0x474f4547u, kPlgi = 0x49474c50u, kBbox = 0x584f4242u, kGeom = 0x4d4f4547u;

    uint32_t find(uint32_t model, uint32_t tag) { return Axl_FindChunk(gptr<void>(model), tag).addr; }
    void copyWord(uint32_t to, uint32_t from) { at<uint32_t>(to) = at<uint32_t>(from); }
    uint32_t extraRounded(int32_t v) { return static_cast<uint32_t>(v + 0xf < 0 ? v + 0x1e : v + 0xf); }

    // The frame records of the clump (0xc0 bytes each) from the "FRAM" entries (0x3c bytes each): the words, two unit
    // matrices, and the local matrix from the scale, rotate and translate vectors (built in the frame's three vectors at
    // sp + 0, + 0x10 and + 0x20).
    void buildFrames(uint32_t sp, uint32_t dst, uint32_t src, uint32_t count)
    {
        uint32_t i = 0u;
        do
        {
            const uint32_t local = dst + 0x30u;
            ++i;
            copyWord(dst, src);
            copyWord(dst + 4u, src + 4u);
            copyWord(dst + 0xcu, src + 0x30u);
            copyWord(dst + 0x14u, src + 0x34u);
            copyWord(dst + 0x1cu, src + 0x38u);
            copyWord(dst + 8u, src + 8u);
            sceVu0UnitMatrix(gptr<float>(local));
            sceVu0UnitMatrix(gptr<float>(dst + 0x70u));
            at<uint32_t>(dst + 0xb0u) = 0x3f800000u;
            copyWord(sp + 0x0u, src + 0x24u);
            copyWord(sp + 0x4u, src + 0x28u);
            copyWord(sp + 0x8u, src + 0x2cu);
            at<uint32_t>(sp + 0xcu) = 0u;
            copyWord(sp + 0x10u, src + 0x18u);
            copyWord(sp + 0x14u, src + 0x1cu);
            copyWord(sp + 0x18u, src + 0x20u);
            at<uint32_t>(sp + 0x1cu) = 0u;
            copyWord(sp + 0x20u, src + 0xcu);
            copyWord(sp + 0x24u, src + 0x10u);
            copyWord(sp + 0x28u, src + 0x14u);
            src += 0x3cu;
            at<uint32_t>(sp + 0x2cu) = 0u;
#if !GA2_FAMILY_IS(A)
            // families B and C wrap the three angles into range first
            const float x = Axl_WrapAngle(at<float>(sp + 0x10u));
            at<float>(sp + 0x10u) = x;
            const float y = Axl_WrapAngle(at<float>(sp + 0x14u));
            at<float>(sp + 0x14u) = y;
            const float z = Axl_WrapAngle(at<float>(sp + 0x18u));
            at<float>(sp + 0x18u) = z;
#endif
            copyWord(local, sp + 0x0u);
            copyWord(dst + 0x44u, sp + 0x4u);
            copyWord(dst + 0x58u, sp + 0x8u);
            dst += 0xc0u;
            sceVu0RotMatrixZ(gptr<float>(local), gptr<float>(local), at<float>(sp + 0x18u));
            sceVu0RotMatrixX(gptr<float>(local), gptr<float>(local), at<float>(sp + 0x10u));
            sceVu0RotMatrixY(gptr<float>(local), gptr<float>(local), at<float>(sp + 0x14u));
            sceVu0TransMatrix(gptr<float>(local), gptr<float>(local), gptr<float>(sp + 0x20u));
        } while (i < count);
    }

    // The material textures (0x80 bytes each) from the "MTRL" entries (0x44 bytes each); the texture named by an entry's
    // id is looked up in the model (the name goes through the frame at sp + 0x70).
    void buildMaterials(uint32_t sp, uint32_t model, uint32_t out, uint32_t src, uint32_t count)
    {
        const uint32_t name = sp + 0x70u;
        uint32_t i = 0u;
        do
        {
            if (out == 0u)
                trap::assertionFailed({kData_Str_ClumpAssertFormat_t172, kData_Str_ClumpFile_t172, 0x93u,
                                       kData_Str_ClumpMaterialFunction_t172, kData_Str_ClumpMaterialExpression_t172},
                                      kAddr_Axl_BuildClumpFromModel_C04845 + 0x508u);
            (void)Libc_memset(gptr<void>(out), 0, 0x80u);
            const uint32_t first = at<uint32_t>(src + 8u);
            at<uint32_t>(out) = 0xffffffffu;
            at<uint32_t>(out + 0x10u) = first;
            {
                const uint32_t word = at<uint32_t>(src), value = at<uint32_t>(src + 0xcu);
                at<uint32_t>(out) = word;
                at<uint32_t>(out + 0x14u) = value;
            }
            {
                const uint32_t word = at<uint32_t>(src + 4u), value = at<uint32_t>(src + 0x10u);
                at<uint32_t>(out + 4u) = word;
                at<uint32_t>(out + 0x18u) = value;
            }
            const int32_t id = at<int32_t>(src + 0x3cu);
            for (uint32_t offset = 0x14u; offset < 0x38u; offset += 4u)
                copyWord(out + offset + 8u, src + offset);
            copyWord(out + 0x40u, src + 0x38u);
            if (id >= 0)
            {
                const uint32_t found = AxlAxoGetTextureNameByTextureId(gptr<void>(model), id);
                if (found != 0u)
                {
                    uint64_t words[4];
                    std::memcpy(words, gptr<void>(found).get(), 32u);
                    std::memcpy(gptr<void>(name).get(), words, 32u);
                }
                else
                {
                    t172::print(kData_Str_ClumpErrorFormat_t172, sext(kData_Str_ClumpLoadName_t172));
                    t172::print(kData_Str_ClumpNoTextureNameMessage_t172, sext(at<uint32_t>(src + 0x3cu)));
                }
                at<uint8_t>(sp + 0x8fu) = 0u;
                at<uint32_t>(out + 0x5cu) = 0u;
                at<uint32_t>(out + 0x60u) = at<uint32_t>(src + 0x40u) | 0x10u;
                if (found != 0u)
                {
                    const uint32_t node = Axl_FindNodeByName(gptr<const char>(name)).addr;
                    at<uint32_t>(out + 0x5cu) = node;
                    if (node == 0u)
                    {
                        t172::print(kData_Str_ClumpErrorFormat_t172, sext(kData_Str_ClumpLoadName_t172));
                        t172::print(kData_Str_ClumpNoTextureMessage_t172, sext(name));
                    }
                }
            }
            else
            {
                at<uint32_t>(out + 0x5cu) = 0u;
                at<uint32_t>(out + 0x60u) = 0u;
            }
            const uint32_t list = out + 0x50u;
            at<uint32_t>(list) = list;
            at<uint32_t>(out + 0x54u) = list;
            at<uint32_t>(out + 0x58u) = 0u;
            Axl_ListAppend(gptr<void>(out), gptr<void>(out + 0x5cu));
            ++i;
            out += 0x80u;
            src += 0x44u;
        } while (i < count);
    }
}

// orig zettai 0x00237b98, mugen-1 0x002515f8, mugen-2 0x00239648, eigou-1 0x0025e2f8, eigou-2 0x00252668; cluster C04845
// Descriptive name (axl_clump.c). Builds a clump from the model file `model` (version 5) in one block from `allocator`
// (heap, allocate function): header, plug-in data, frames ("FRAM"), atomics ("ATOM", with their plug-in entries), material
// textures ("MTRL") and the 0x28-byte bounding box ("CBBX"). Each atomic entry is a (tag, value) pair: a plug-in id, a
// frame id, a texture id, a box index ("GBBX"), a geometry index ("GEOG") or one for the plug-in's own reader (+0x64).
// Then the plug-in and clump callbacks run. Returns the block; 0 (reported) for a bad model or a failed allocation.
gptr<void> Axl_BuildClumpFromModel_C04845(gptr<void> model, gptr<void> allocator)
{
    // locals: three vectors at sp + 0, a matrix at + 0x30, a texture name at + 0x70, the version at + 0x90, the plug-in
    // table pointer at + 0x94
    ::ga2::GuestFrame frame(0x120u);
    for (unsigned reg = 16u; reg <= 23u; ++reg)
        t115::spill(frame, 0xd0u + 8u * (reg - 16u), reg);
    t115::spill(frame, 0x110u, 30u);
    t115::spill(frame, 0x118u, 31u);
    const uint32_t sp = frame.addr();
    const uint32_t file = model.addr;
    const uint32_t alloc = allocator.addr;

    at<uint32_t>(sp + 0x90u) = 0u;
    if (AxlAxoCheckAxoModel(model, gptr<uint32_t>(sp + 0x90u), gptr<uint32_t>(0u), gptr<uint32_t>(0u)) == 0u)
    {
        t172::print(kData_Str_ClumpErrorFormat_t172, sext(kData_Str_ClumpLoadName_t172));
        t172::print(kData_Str_ClumpBadModelMessage_t172);
        return gptr<void>(0u);
    }
    if (at<uint32_t>(sp + 0x90u) != 5u)
    {
        t172::print(kData_Str_ClumpErrorFormat_t172, sext(kData_Str_ClumpLoadName_t172));
        t172::print(kData_Str_ClumpBadVersionMessage_t172, sext(at<uint32_t>(sp + 0x90u)), 5u);
        return gptr<void>(0u);
    }
    const uint32_t fram = find(file, kFram);
    const uint32_t atom = find(file, kAtom);
    const uint32_t mtrl = find(file, kMtrl);
    const uint32_t cbbx = find(file, kCbbx);
    const uint32_t gbbx = find(file, kGbbx) + 0x10u;
    const uint32_t geog = find(file, kGeog);

    const uint32_t frames = at<uint32_t>(fram + 8u);
    const uint32_t atomics = at<uint32_t>(atom + 8u);
    uint32_t stride = at<uint32_t>(kData_Word_AtomicStride_t172);
    int32_t extra = at<int32_t>(kData_Word_ClumpExtra_t172);
    const uint32_t materials = at<uint32_t>(mtrl + 8u);
    const uint32_t frameBytes = frames * 0xc0u;
    const uint32_t materialBytes = materials << 7;
    const uint32_t entries = at<uint32_t>(atom + 0xcu) >> 3;
    const uint32_t size = ((static_cast<uint32_t>(static_cast<int32_t>(extraRounded(extra)) >> 4) + (materialBytes >> 4) +
                            (((stride * atomics + 0xfu) >> 4) + (frameBytes >> 4)))
                           << 4) +
                          0x30u;
    const uint32_t function = at<uint32_t>(alloc + 4u);
    const uint32_t heap = at<uint32_t>(alloc);
    const uint64_t result = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        function, sext(heap), sext(size), 0x10u, sext(kData_Str_ClumpAllocName_t172), sext(kData_Str_ClumpFile_t172), 0x11fu);
    if (result == 0u)
    {
        t172::print(kData_Str_ClumpErrorFormat_t172, sext(kData_Str_ClumpLoadName_t172));
        t172::print(kData_Str_ClumpNoMemoryMessage_t172);
        return gptr<void>(0u);
    }
    const uint32_t clump = static_cast<uint32_t>(result);
    stride = at<uint32_t>(kData_Word_AtomicStride_t172);
    extra = at<int32_t>(kData_Word_ClumpExtra_t172);
    const uint32_t framesAt = static_cast<uint32_t>(static_cast<int32_t>(extraRounded(extra)) >> 4) << 4;
    const uint32_t atomicBytes = ((stride * atomics + 0xfu) >> 4) << 4;
    const uint32_t frameArray = clump + framesAt;
    const uint32_t atomicsAt = framesAt + ((frameBytes >> 4) << 4);
    uint32_t end = atomicsAt + atomicBytes;
    uint32_t materialArray = 0u;
    if (materials != 0u)
    {
        materialArray = clump + end;
        end += (materialBytes >> 4) << 4;
    }
    const uint32_t box = clump + end;
    at<uint32_t>(clump + 0x18u) = clump + atomicsAt;
    at<uint32_t>(clump) = 0u;
    at<uint32_t>(clump + 4u) = frameArray;
    at<uint32_t>(clump + 0xcu) = 0u;
    at<uint32_t>(clump + 8u) = frames;
    at<uint32_t>(clump + 0x10u) = materialArray;
    at<uint32_t>(clump + 0x14u) = materials;
    at<uint32_t>(clump + 0x1cu) = atomics;
    at<uint32_t>(clump + 0x20u) = box;
    at<uint32_t>(clump + 0x24u) = alloc;

    if (frameArray != 0u)
    {
        if (frames != 0u)
            buildFrames(sp, frameArray, fram + 0x10u, frames);
        at<uint32_t>(clump + 0xcu) = AxlFrameRestruct(sext(frameArray), sext(frames)).addr;
        sceVu0UnitMatrix(gptr<float>(sp + 0x30u));
        t172::concatFrames(at<uint32_t>(clump + 0xcu), sp + 0x30u);
    }

    if (materialArray != 0u && materials != 0u)
        buildMaterials(sp, file, materialArray, mtrl + 0x10u, materials);

    int32_t plugins = AxlPlgGetPlugInTable(gptr<uint32_t>(sp + 0x94u));
    if (plugins > 0)
    {
        do
        {
            uint32_t entry = at<uint32_t>(sp + 0x94u);
            const uint32_t setup = at<uint32_t>(at<uint32_t>(entry) + 0x54u);
            if (setup != 0u)
            {
                ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(setup, sext(clump), sext(file), sext(alloc));
                entry = at<uint32_t>(sp + 0x94u);
            }
            at<uint32_t>(sp + 0x94u) = entry + 4u;
        } while (--plugins != 0);
    }

    if (at<uint32_t>(clump + 0x14u) != 0u)
    {
        uint32_t i = 0u;
        do
        {
            t172::checkMatTex(clump, i, 0u, kAddr_Axl_BuildClumpFromModel_C04845 + 0x738u,
                              kAddr_Axl_BuildClumpFromModel_C04845 + 0x790u);
            t172::addTextureRefs(at<uint32_t>(clump + 0x10u) + (i << 7));
            ++i;
        } while (i < at<uint32_t>(clump + 0x14u));
    }

    // the geometry records: word +4 is the size of the data at +0x10; the data's first word is looked up, the entry put
    // in its second word
    const uint32_t geometry = geog + 0x10u;
    if (at<uint32_t>(geog + 8u) != 0u)
    {
        uint32_t record = geometry;
        uint32_t i = 0u;
        do
        {
            const uint32_t data = record + 0x10u;
            ++i;
            const uint32_t found = Axl_FindEntryByFirstWord(at<int32_t>(data)).addr;
            const uint32_t bytes = at<uint32_t>(record + 4u);
            at<uint32_t>(data + 4u) = found;
            record += bytes + 0x10u;
        } while (i < at<uint32_t>(geog + 8u));
    }

    if (atomics != 0u)
    {
        uint32_t pair = atom + 0x10u;
        uint32_t i = 0u;
        do
        {
            const uint32_t atomic = AxlClumpGetAtomic(sext(clump), sext(i)).addr;
            if (atomic == 0u)
                trap::assertionFailed({kData_Str_ClumpAssertFormat_t172, kData_Str_ClumpFile_t172, 0x80u,
                                       kData_Str_ClumpGetAtomicFunction_t172, kData_Str_ClumpAtomicExpression_t172},
                                      kAddr_Axl_BuildClumpFromModel_C04845 + 0x89cu);
            (void)Libc_memset(gptr<void>(atomic), 0, at<uint32_t>(kData_Word_AtomicStride_t172));
            at<uint32_t>(atomic + 4u) = kAddr_AxlAtomicRender;
            if (atomic == 0u)
                trap::assertionFailed({kData_Str_ClumpAssertFormat_t172, kData_Str_ClumpMatTexFile_t172, 0x1e4u,
                                       kData_Str_ClumpAtomicRenderFunction_t172, kData_Str_ClumpAtomicExpression_t172},
                                      kAddr_Axl_BuildClumpFromModel_C04845 + 0x8e4u);
            at<uint32_t>(atomic) = at<uint32_t>(atomic) | 1u;

            for (uint32_t j = 0u; j < entries; ++j, pair += 8u)
            {
                const uint32_t tag = at<uint32_t>(pair);
                if (tag == kPlgi)
                    at<uint32_t>(atomic + 0xcu) = Axl_FindEntryByFirstWord(at<int32_t>(pair + 4u)).addr;
                else if (tag == kFram)
                {
                    at<uint32_t>(atomic + 0x10u) = 0u;
                    if (frames != 0u)
                    {
                        const uint32_t first = at<uint32_t>(frameArray);
                        const uint32_t id = at<uint32_t>(pair + 4u);
                        if (first == id)
                            at<uint32_t>(atomic + 0x10u) = frameArray;
                        else
                            for (uint32_t k = 1u; k < frames; ++k)
                                if (at<uint32_t>(frameArray + k * 0xc0u) == id)
                                {
                                    at<uint32_t>(atomic + 0x10u) = frameArray + k * 0xc0u;
                                    break;
                                }
                    }
                }
                else if (tag == kMtrl && materialArray != 0u)
                {
                    at<uint32_t>(atomic + 0x14u) = 0u;
                    if (materials != 0u)
                    {
                        const uint32_t first = at<uint32_t>(materialArray);
                        const uint32_t id = at<uint32_t>(pair + 4u);
                        if (first == id)
                            at<uint32_t>(atomic + 0x14u) = materialArray;
                        else
                            for (uint32_t k = 1u; k < materials; ++k)
                                if (at<uint32_t>(materialArray + (k << 7)) == id)
                                {
                                    at<uint32_t>(atomic + 0x14u) = materialArray + (k << 7);
                                    break;
                                }
                    }
                }
                else if (tag == kBbox && gbbx != 0u)
                    at<uint32_t>(atomic + 0x18u) = gbbx + at<uint32_t>(pair + 4u) * 40u;
                else if (tag == kGeom)
                {
                    const int32_t index = at<int32_t>(pair + 4u);
                    uint32_t record = geometry;
                    for (int32_t left = index; left > 0; --left)
                        record += at<uint32_t>(record + 4u) + 0x10u;
                    const uint32_t data = record + 0x10u;
                    const uint32_t number = at<uint32_t>(data + 8u);
                    at<uint32_t>(atomic + 0x1cu) = data;
                    at<uint32_t>(atomic + 8u) = number;
                }
                else
                {
                    const uint32_t owner = at<uint32_t>(atomic + 0xcu);
                    if (owner != 0u)
                    {
                        const uint32_t read = at<uint32_t>(owner + 0x64u);
                        if (read != 0u)
                            ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t)>(read, sext(atomic), sext(pair), sext(clump),
                                                                                    sext(alloc));
                    }
                }
            }
            ++i;
        } while (i < atomics);
    }

    if (cbbx != 0u)
    {
        uint64_t words[4];
        std::memcpy(words, gptr<void>(cbbx + 0x10u).get(), 32u);
        std::memcpy(gptr<void>(box).get(), words, 32u);
        std::memcpy(words, gptr<void>(cbbx + 0x30u).get(), 8u);
        std::memcpy(gptr<void>(box + 0x20u).get(), words, 8u);
    }
    else
        (void)Libc_memset(gptr<void>(box), 0, 0x28u);

    {
        const uint32_t setup = at<uint32_t>(kData_Word_ClumpCtor_t172);
        if (setup != 0u)
            ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(setup, sext(clump), sext(at<uint32_t>(kData_Word_ClumpBase_t172)),
                                                            sext(at<uint32_t>(kData_Word_ClumpSize_t172)));
    }
    if (at<uint32_t>(kData_Word_AtomicCtor_t172) != 0u && at<uint32_t>(clump + 0x1cu) != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint32_t atomic = AxlClumpGetAtomic(sext(clump), sext(i)).addr;
            ++i;
            const uint32_t setup = at<uint32_t>(kData_Word_AtomicCtor_t172);
            const uint32_t base = at<uint32_t>(kData_Word_AtomicBase_t172);
            const uint32_t bytes = at<uint32_t>(kData_Word_AtomicSize_t172);
            ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(setup, sext(atomic), sext(base), sext(bytes));
        } while (i < at<uint32_t>(clump + 0x1cu));
    }
    return gptr<void>(clump);
}
GA2_END_DISC_NS

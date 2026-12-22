// Wave t174, game: a texture register packet (C01619), the IDX settings of a record vector (C02070) and two searches of a clump's
// materials by texture name (C03350, C03911, with the inlined AxlClumpGetMatTex of axl_clump.h). Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t174.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t sext174g(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The strings of one inlined AxlClumpGetMatTex and the offsets of its three breaks from the function's entry.
    struct MatStrings174
    {
        uint32_t format, file, function, clumpExpression, arrayExpression, warnFormat, indexExpression, indexFormat, end;
        uint32_t entry, clumpBreak, arrayBreak, indexBreak;
    };

    void print174(uint32_t format, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0)
    {
        (void)Libc_printf(::ga2::gptr<const char>(format), a1, a2, a3, t0, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    // The material `index` (0x80 bytes each, array +0x10, count +0x14) with its asserts.
    uint32_t material174(uint64_t clump, uint32_t index, const MatStrings174 &s)
    {
        using ::ga2::load;
        const uint32_t self = static_cast<uint32_t>(clump);
        if (clump == 0u)
            trap::assertionFailed({s.format, s.file, 0x1d4u, s.function, s.clumpExpression}, s.entry + s.clumpBreak);
        if (load<uint32_t>(self + 0x10u) == 0u)
            trap::assertionFailed({s.format, s.file, 0x1d5u, s.function, s.arrayExpression}, s.entry + s.arrayBreak);
        if (!(index < load<uint32_t>(self + 0x14u)))
        {
            print174(s.warnFormat, sext174g(s.file), 0x1d6u, sext174g(s.function), sext174g(s.indexExpression));
            print174(s.indexFormat, sext174g(index), sext174g(load<uint32_t>(self + 0x14u)), 0u, 0u);
            print174(s.end, 0u, 0u, 0u, 0u);
            trap::breakAt(s.entry + s.indexBreak);
        }
        return load<uint32_t>(self + 0x10u) + (index << 7);
    }

    // The first texture (material by material, texture by texture) named like the string at `name`. The material count is read
    // once, before anything else.
    bool findTexture174(uint64_t clump, uint32_t name, const MatStrings174 &s, uint32_t &outMaterial, uint32_t &outTexture)
    {
        using ::ga2::gptr;
        using ::ga2::load;
        const uint32_t count = load<uint32_t>(static_cast<uint32_t>(clump) + 0x14u);
        if (count == 0u)
            return false;
        uint32_t index = 0u;
        do
        {
            const uint32_t material = material174(clump, index, s);
            const uint32_t textures = Axl_GetWord_58(gptr<void>(material));
            for (uint32_t i = 0u; i < textures; ++i)
            {
                const uint32_t texture = Axl_GetListElementWord0(gptr<void>(material), i);
                if (texture == 0u)
                    continue;
                const uint32_t text = Axl_AddrOf_34(gptr<void>(texture)).addr;
                if (Libc_strcmp(gptr<const char>(text), gptr<const char>(name)) == 0)
                {
                    outMaterial = material;
                    outTexture = i;
                    return true;
                }
            }
            index += 1u;
        } while (index < count);
        return false;
    }
}

// orig zettai 0x0015bea0, mugen-1 0x00162858, mugen-2 0x0015d940, eigou-1 0x001648a0, eigou-2 0x001632d0; cluster C01619
// Only when bit 1 of the byte +0x5a is set and the format byte +0x58 is below 3 or 10: seven GS register writes (data, register)
// from the texture's TEX0 word at +0 (base and CLUT fields) and its size halfwords: registers base + 0x4c (the buffer word),
// base + 0x4e, base + 0x47, base + 0x18, base + 0x40 and two fixed ones at +0x50/+0x60 that depend on the format. Result 1, else
// 0. Frame 0xb0: the pairs at +0.
int32_t Game_WriteTextureRegisters_C01619(::ga2::gptr<void> self, uint32_t base)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0xb0u);
    const uint32_t sp = frame.addr();
    if ((load<uint8_t>(self.addr + 0x5au) & 2u) == 0u)
        return 0;
    const uint32_t format = Axl_GetByte_58(self);
    if (!(format < 3u) && format != 10u)
        return 0;
    const uint64_t tex = load<uint64_t>(self.addr);
    const uint32_t width = Axl_GetU16_54(self);
    const uint32_t clutBase = static_cast<uint32_t>(tex >> 14) & 0x3fu;
    const uint32_t tbp = static_cast<uint32_t>(tex) & 0x3fffu;
    const uint32_t height = Axl_GetU16_56(self);
    const uint64_t first = static_cast<uint64_t>(tbp >> 5) | (static_cast<uint64_t>(clutBase) << 16) |
                           (static_cast<uint64_t>(format) << 24);
    store<uint64_t>(sp, first);
    store<uint64_t>(sp + 8u, sext174g(base + 0x4cu));
    store<uint64_t>(sp + 0x10u, format == 2u ? 0x132000000ull : 0x131000000ull);
    const uint64_t size = (static_cast<uint64_t>(width - 1u) << 16) | (static_cast<uint64_t>(height - 1u) << 48);
    store<uint64_t>(sp + 0x18u, sext174g(base + 0x4eu));
    store<uint64_t>(sp + 0x20u, 0x30000u);
    store<uint64_t>(sp + 0x28u, sext174g(base + 0x47u));
    store<uint64_t>(sp + 0x38u, sext174g(base + 0x18u));
    store<uint64_t>(sp + 0x40u, size);
    store<uint64_t>(sp + 0x48u, sext174g(base + 0x40u));
    store<uint64_t>(sp + 0x30u, 0u);
    if (format == 2u || format == 10u)
    {
        store<uint64_t>(sp + 0x50u, 1u);
        store<uint64_t>(sp + 0x58u, 0x45u);
        store<uint64_t>(sp + 0x60u, 0x6071243571603524ull);
        store<uint64_t>(sp + 0x68u, 0x44u);
    }
    else
    {
        store<uint64_t>(sp + 0x50u, 0u);
        store<uint64_t>(sp + 0x68u, 0x45u);
        store<uint64_t>(sp + 0x58u, 0x45u);
        store<uint64_t>(sp + 0x60u, 0u);
    }
    Gs_WriteRegisterList(gptr<void>(sp), 7);
    return 1;
}

// orig zettai 0x0017aa40, mugen-1 0x00185750, mugen-2 0x0017c4e0, eigou-1 0x00189670, eigou-2 0x00186270; cluster C02070
// Reads four sections of the IDX file into the record vector of self (data pointer at vector +4, records of 0x14 or 0x18 bytes).
// Section A: ids until -1; each is appended (C02077) and, when the object at self's member answers its virtual slot +0xa8 with a
// clump, the frame with that user id gives the record's +4 (frame + 0x70). B: words until -1 to +8. C: ints times 0.01f until one
// is negative, to +0xc. D: floats (default -1.0f) until one is negative, added to +0x10. Frame 0x60.
void Game_LoadRecordSettings_C02070(::ga2::gptr<void> self, ::ga2::gptr<::ga2::types::CIdxRead> idx)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kVector = 0xaa0u, kObject = 0x684u, kRecord = 0x18u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kVector = 0xba0u, kObject = 0x764u, kRecord = 0x18u;
#else
    constexpr uint32_t kVector = 0x9b0u, kObject = 0x624u, kRecord = 0x14u;
#endif
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, 23u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x40, w114::kRa);
    {
        uint32_t bits;
        std::memcpy(&bits, &::ga2::g_env.ctx->f[21], 4);
        store<uint32_t>(frame.addr() + 0x50u, bits);
        std::memcpy(&bits, &::ga2::g_env.ctx->f[20], 4);
        store<uint32_t>(frame.addr() + 0x48u, bits);
    }
    const uint32_t data = self.addr + kVector + 4u;

    (void)CIdxRead_OpenSection(idx, gptr<const char>(kData_Str_SectionA_t174));
    const uint32_t object = load<uint32_t>(self.addr + kObject);
    const uint32_t table = load<uint32_t>(object);
    const int16_t adjust = load<int16_t>(table + 0xa8u);
    const uint32_t method = load<uint32_t>(table + 0xacu);
    const uint64_t clump =
        ::ga2::call<uint64_t(uint64_t)>(method, sext174g(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))));
    uint32_t offset = 0u;
    for (int32_t i = 0;; ++i)
    {
        const int32_t id = CIdxRead_GetIntFromIdx(idx, i, -1);
        if (id == -1)
            break;
        Game_AppendRecord_C02077(self, static_cast<uint32_t>(id));
        if (clump != 0u)
        {
            const uint32_t found = AxlClumpGetFrameByUserId(clump, sext174g(static_cast<uint32_t>(id))).addr;
            if (found != 0u)
                store<uint32_t>(load<uint32_t>(data) + offset + 4u, found + 0x70u);
        }
        offset += kRecord;
    }

    (void)CIdxRead_OpenSection(idx, gptr<const char>(kData_Str_SectionB_t174));
    offset = 0u;
    for (int32_t i = 0;; ++i)
    {
        const int32_t value = CIdxRead_GetIntFromIdx(idx, i, -1);
        if (value == -1)
            break;
        store<int32_t>(load<uint32_t>(data) + offset + 8u, value);
        offset += kRecord;
    }

    (void)CIdxRead_OpenSection(idx, gptr<const char>(kData_Str_SectionC_t174));
    uint32_t scaleBits = 0x3c23d70au;
    float scale;
    std::memcpy(&scale, &scaleBits, 4);
    offset = 0u;
    for (int32_t i = 0;; ++i)
    {
        const float value = static_cast<float>(CIdxRead_GetIntFromIdx(idx, i, -1)) * scale;
        if (value < 0.0f)
            break;
        store<float>(load<uint32_t>(data) + offset + 0xcu, value);
        offset += kRecord;
    }

    (void)CIdxRead_OpenSection(idx, gptr<const char>(kData_Str_SectionD_t174));
    offset = 0u;
    for (int32_t i = 0;; ++i)
    {
        const float value = CIdxRead_GetFloatFromIdx_C00244(idx, static_cast<int64_t>(i), -1.0f);
        if (value < 0.0f)
            break;
        const uint32_t record = load<uint32_t>(data) + offset;
        store<float>(record + 0x10u, load<float>(record + 0x10u) + value);
        offset += kRecord;
    }
}

// orig zettai 0x001d3668, mugen-1 0x001eb898, mugen-2 0x001d5108, eigou-1 0x001f5888, eigou-2 0x001ec478; cluster C03350
// The first material of the clump with a texture of one fixed name (text at texture +0x34): the material, and the texture's
// index in *outIndex. Null (nothing written) when none has it. Asserts of axl_clump.h as inlined. Frame 0x60.
::ga2::gptr<void> Game_FindNamedTextureMaterial_C03350(uint64_t clump, ::ga2::gptr<uint32_t> outIndex)
{
    ::ga2::GuestFrame frame(0x60u);
    const MatStrings174 s = {kData_Str_MatFmt_t174,        kData_Str_MatFile_t174,      kData_Str_MatFunc_t174,
                             kData_Str_MatExprClump_t174,  kData_Str_MatExprArray_t174, kData_Str_MatWarnFmt_t174,
                             kData_Str_MatExprIndex_t174,  kData_Str_MatIndexFmt_t174,  kData_Str_MatEnd_t174,
                             kAddr_Game_FindNamedTextureMaterial_C03350, 0x70u, 0xa0u, 0xf4u};
    uint32_t material = 0u, texture = 0u;
    if (!findTexture174(clump, kData_Str_MatTexName_t174, s, material, texture))
        return ::ga2::gptr<void>(0u);
    ::ga2::store<uint32_t>(outIndex.addr, texture);
    return ::ga2::gptr<void>(material);
}

// orig zettai 0x001f3ae0, mugen-1 0x0020cf08, mugen-2 0x001f5598, eigou-1 0x00219530, eigou-2 0x0020dc68; cluster C03911
// The same search for the given name: *outMaterial and *outIndex get the hit, or 0 and -1. Frame 0x60.
void Game_FindTextureMaterialByName_C03911(uint64_t clump, ::ga2::gptr<const char> name, ::ga2::gptr<uint32_t> outMaterial,
                                           ::ga2::gptr<uint32_t> outIndex)
{
    ::ga2::GuestFrame frame(0x60u);
    const MatStrings174 s = {kData_Str_Mat2Fmt_t174,       kData_Str_Mat2File_t174,      kData_Str_Mat2Func_t174,
                             kData_Str_Mat2ExprClump_t174, kData_Str_Mat2ExprArray_t174, kData_Str_Mat2WarnFmt_t174,
                             kData_Str_Mat2ExprIndex_t174, kData_Str_Mat2IndexFmt_t174,  kData_Str_Mat2End_t174,
                             kAddr_Game_FindTextureMaterialByName_C03911, 0x78u, 0xa8u, 0xfcu};
    uint32_t material = 0u, texture = 0u;
    if (findTexture174(clump, name.addr, s, material, texture))
    {
        ::ga2::store<uint32_t>(outMaterial.addr, material);
        ::ga2::store<uint32_t>(outIndex.addr, texture);
    }
    else
    {
        ::ga2::store<uint32_t>(outMaterial.addr, 0u);
        ::ga2::store<uint32_t>(outIndex.addr, 0xffffffffu);
    }
}

GA2_END_DISC_NS

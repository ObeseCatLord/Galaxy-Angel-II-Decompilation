#include "ga2/data_addr_n5_c.h"
#include "ga2gen.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t29.h"

GA2_BEGIN_DISC_NS
namespace
{
    struct SceneFrame
    {
        R5900Context *ctx;
        uint32_t entry;
        explicit SceneFrame(uint32_t pc) : ctx(::ga2::g_env.ctx), entry(pc)
        {
            if (ctx && ctx->pc != entry)
                ctx = nullptr;
        }
        uint64_t reg(unsigned r) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[r])); }
        uint32_t word(unsigned r) const { return static_cast<uint32_t>(reg(r)); }
        void put(unsigned r, uint64_t x) { ::ga2::abi::setScalarReg(ctx->r[r], x); }
        void putWord(unsigned r, uint32_t x) { put(r, static_cast<int32_t>(x)); }
        void checkpoint(uint32_t branch, uint32_t target, uint32_t cost)
        {
            ctx->branch_pc = entry + branch;
            ctx->pc = target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(cost);
            ctx = ::ga2::g_env.ctx;
        }
        void finish(uint32_t offset, uint32_t size, uint32_t savedRa)
        {
            const auto sp = word(29);
            put(31, ::ga2::load<uint64_t>(sp + savedRa));
            putWord(29, sp + size);
            ctx->branch_pc = entry + offset;
            ctx->in_delay_slot = false;
        }
    };

    using ::ga2::field;
    using ::ga2::gptr;

    // Reproduce C00666's scratch registers alongside the native slot update.
    void activate(SceneFrame &frame)
    {
        const uint32_t manager = frame.word(4);
        const uint64_t handle = frame.reg(5);
        const uint32_t index = handle & 255u;
        frame.put(3, index);
        if (!handle)
            return;
        frame.put(2, index * 8u);
        if (index >= 4u)
            return;
        constexpr bool eigou = GA2_DISC_IS(EIGOU_1);
        const uint32_t offset = (eigou ? 0xd0u : 0xa0u) + index * 0x48u;
        const uint32_t slot = manager + offset;
        frame.put(2, offset);
        frame.putWord(4, slot);
        frame.putWord(3, ::ga2::load<uint32_t>(slot + (eigou ? 8u : 16u)));
        if (frame.reg(3) != handle)
            return;
        const uint32_t flags = ::ga2::load<uint32_t>(slot + (eigou ? 0u : 8u));
        frame.putWord(3, flags);
        frame.put(2, flags & 1u);
        frame.put(5, flags & 2u);
        if (!(flags & 1u))
            return;
        frame.putWord(2, flags | 2u);
        if (flags & 2u)
            return;
        frame.put(1, 0x3e000000u);
        frame.ctx->f[0] = 0.125f;
        Common_ActivateSlot(gptr<void>(manager), static_cast<int32_t>(handle));
    }
}

// orig zettai 0x001dd4e8, mugen-1 0x001f5b70, mugen-2 0x001def90, eigou-1 0x001fffc0, eigou-2 0x001f6750; cluster C03565
// Activate each nonzero handle before clearing it. Both dispatch and loop edges can park.
void Game_ClearActiveParticleSlots(gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Game_ClearActiveParticleSlots;
    SceneFrame f(entry);
    if (!f.ctx)
    {
        for (uint32_t i = 0; i < 4; ++i)
        {
            auto &id = field<int32_t>(self, 0x5c + i * 0xa0);
            if (id)
            {
                Common_ActivateSlot(gptr<void>(::ga2::load<uint32_t>(kData_ParticleManagerPtr_t30)), id);
                id = 0;
            }
        }
        return;
    }
    const uint32_t sp = f.word(29) - 32u;
    f.putWord(29, sp);
    ::ga2::store<uint64_t>(sp + 24, f.reg(31));
    for (unsigned i = 0; i < 3; ++i)
        ::ga2::store<uint64_t>(sp + i * 8u, f.reg(16 + i));
    f.putWord(16, self.addr + 0x5c);
    f.put(17, 3);
    constexpr uint32_t upper = (kData_ParticleManagerPtr_t30 + 0x8000u) & 0xffff0000u;
    f.put(18, upper);
    for (;;)
    {
        const auto id = ::ga2::load<uint32_t>(f.word(16));
        f.putWord(2, id);
        f.putWord(5, id);
        if (id)
        {
            f.put(31, entry + 0x34);
            f.putWord(4, ::ga2::load<uint32_t>(f.word(18) + (kData_ParticleManagerPtr_t30 - upper)));
            f.checkpoint(0x2c, kAddr_Common_ActivateSlot, 8);
            activate(f);
            ::ga2::store<uint32_t>(f.word(16), 0u);
        }
        f.putWord(17, f.word(17) - 1u);
        f.putWord(16, f.word(16) + 0xa0);
        if (static_cast<int32_t>(f.word(17)) < 0)
            break;
        f.checkpoint(0x3c, entry + 0x20, 32);
    }
    for (unsigned i = 0; i < 3; ++i)
        f.put(16 + i, ::ga2::load<uint64_t>(f.word(29) + i * 8u));
    f.finish(0x54, 32, 24);
}

// orig zettai 0x001e8238, mugen-1 0x00200918, mugen-2 0x001e9ce0, eigou-1 0x0020b308, eigou-2 0x00201518; cluster C03736
// Pack the color bytes for C00612 and retain the multiply-by-two store across the call.
uint32_t Game_SetCgColorAndScale(gptr<void> self, uint32_t color, uint32_t scale, float time)
{
    constexpr uint32_t entry = kAddr_Game_SetCgColorAndScale;
    SceneFrame f(entry);
    if (f.ctx)
    {
        f.putWord(29, f.word(29) - 16u);
        ::ga2::store<uint64_t>(f.word(29), f.reg(31));
    }
    field<float>(self, 12) = time;
    const auto object = field<uint32_t>(self, 4);
    field<uint32_t>(self, 8) = scale << 1;
    const auto manager = field<uint32_t>(self, 0);
    if (!f.ctx)
        return Cg_SetColor(gptr<void>(manager), gptr<void>(object), color & 255u,
                           color >> 8 & 255u, color >> 16 & 255u, color >> 24);
    f.putWord(2, scale << 1);
    f.putWord(4, manager);
    f.putWord(5, object);
    for (unsigned j = 0; j < 4; ++j)
        f.put(6 + j, (color >> (8 * j)) & 255u);
    f.put(31, entry + 0x3c);
    f.checkpoint(0x34, kAddr_Cg_SetColor, 8);
    const uint32_t a = f.word(6) & 255u, b = f.word(7) & 255u;
    const uint32_t c = f.word(8) & 255u, d = f.word(9) & 255u;
    const gptr<void> obj(f.word(5));
    const uint32_t result = Cg_SetColor(gptr<void>(f.word(4)), obj, a, b, c, d);
    f.put(8, c);
    f.put(9, d);
    if (obj.addr)
    {
        const int64_t type = field<int32_t>(obj, 8);
        f.put(10, static_cast<uint64_t>(type) ^ 1u);
        f.put(11, result == 0);
    }
    f.putWord(3, result ? (d << 24) | (a << 16) | (b << 8) | c : a);
    f.put(4, result ? (b << 8) | c : b);
    f.finish(0x40, 16, 0);
    return result;
}

namespace
{
    constexpr uint32_t gameSlot = kData_GameObjPtr_2cca6c_t30;
    constexpr uint32_t sceneOffset = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x164u : 0x168u;
    constexpr uint32_t readyOffset = GA2_DISC_IS(EIGOU_1) ? 0x600u : 0x558u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr auto indexedByte = Common_GetIndexedByte2B;
    constexpr uint32_t byteEntry = kAddr_Common_GetIndexedByte2B;
#else
    constexpr auto indexedByte = Common_GetIndexedByte2;
    constexpr uint32_t byteEntry = kAddr_Common_GetIndexedByte2;
#endif

    // Both wrappers fetch a word from the current stream table, then seek
    // relative to the stream's base. Each call can resume with new arguments.
    void seekFromTable(SceneFrame &f, bool compare)
    {
        const uint32_t call = compare ? 0x34u : 0x20u;
        f.put(31, f.entry + call + 8u);
        f.put(5, 0);
        // C02901's table JAL has a NOP slot. The original emitter leaves
        // branch_pc at the preceding BNE in this case.
        f.checkpoint(compare ? 0x2cu : call, kAddr_Common_GetTableWord, 8);
        const gptr<uint32_t> stream(f.word(4));
        const auto table = ::ga2::load<uint32_t>(*stream + 8u);
        const uint32_t offset = Common_GetTableWord(stream, static_cast<int32_t>(f.word(5)));
        f.putWord(2, offset);
        f.putWord(3, table);
        f.put(4, f.reg(compare ? 17 : 16));
        f.putWord(5, offset);
        f.put(31, f.entry + call + 20u);
        f.checkpoint(call + 12u, kAddr_Common_SeekStream, 8);
        const gptr<uint32_t> target(f.word(4));
        f.putWord(3, *target);
        Common_SeekStream(target, static_cast<int32_t>(f.word(5)));
    }
}

// orig zettai 0x001be3c8, mugen-1 0x001c1598, mugen-2 0x001bfe68, eigou-1 0x001c8810, eigou-2 0x001c2130; cluster C02901
// Compare an unsigned scene byte with the signed table byte before seeking.
uint32_t Game_SeekIfSceneTableByteMatches(gptr<void> self)
{
    SceneFrame f(kAddr_Game_SeekIfSceneTableByteMatches);
    if (!f.ctx)
    {
        const uint32_t global = ::ga2::load<uint32_t>(gameSlot);
        if (indexedByte(self, 0) == ::ga2::load<uint8_t>(global + sceneOffset))
        {
            const gptr<uint32_t> stream(self.addr);
            Common_SeekStream(stream, static_cast<int32_t>(Common_GetTableWord(stream, 0)));
        }
        return 0;
    }
    const uint32_t sp = f.word(29) - 32u;
    f.putWord(29, sp);
    ::ga2::store<uint64_t>(sp + 8, f.reg(17));
    f.put(17, f.reg(4));
    ::ga2::store<uint64_t>(sp, f.reg(16));
    f.put(5, 0);
    ::ga2::store<uint64_t>(sp + 16, f.reg(31));
    f.put(2, (gameSlot + 0x8000u) & 0xffff0000u);
    f.putWord(3, ::ga2::load<uint32_t>(gameSlot));
    f.put(31, f.entry + 0x28u);
    f.put(16, ::ga2::load<uint8_t>(f.word(3) + sceneOffset));
    f.checkpoint(0x20u, byteEntry, 8);
    const gptr<void> source(f.word(4));
    const uint32_t block = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(source.addr) + 8u);
    f.putWord(3, block + f.word(5));
    f.putWord(2, indexedByte(source, f.word(5)));
    f.put(4, f.reg(17));
    f.put(5, 0);
    if (f.reg(16) == f.reg(2))
        seekFromTable(f, true);
    f.put(16, ::ga2::load<uint64_t>(f.word(29)));
    f.put(17, ::ga2::load<uint64_t>(f.word(29) + 8));
    f.finish(0x58u, 32, 16);
    return 0;
}

// orig mugen-1 0x001c18b8, eigou-1 0x001c8b30, eigou-2 0x001c2450; cluster C02918
// A zero ready word skips both calls while preserving the caller frame.
uint32_t Game_SeekStreamIfReady(gptr<uint32_t> stream)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    SceneFrame f(kAddr_Game_SeekStreamIfReady);
    if (f.ctx)
    {
        const uint32_t sp = f.word(29) - 16u;
        f.putWord(29, sp);
        ::ga2::store<uint64_t>(sp, f.reg(16));
        ::ga2::store<uint64_t>(sp + 8, f.reg(31));
        f.put(2, (gameSlot + 0x8000u) & 0xffff0000u);
        f.putWord(3, ::ga2::load<uint32_t>(gameSlot));
        f.putWord(5, ::ga2::load<uint32_t>(f.word(3) + readyOffset));
        f.put(16, f.reg(4));
        if (f.reg(5))
            seekFromTable(f, false);
        f.put(16, ::ga2::load<uint64_t>(f.word(29)));
        f.finish(0x40u, 16, 8);
        return 0;
    }
#endif
    const uint32_t global = ::ga2::load<uint32_t>(gameSlot);
    if (::ga2::load<uint32_t>(global + readyOffset))
        Common_SeekStream(stream, static_cast<int32_t>(Common_GetTableWord(stream, 0)));
    return 0;
}

namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    constexpr bool shortLayout = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
    constexpr uint32_t currentIndex = shortLayout ? 0x544u : GA2_DISC_IS(EIGOU_1) ? 0x5fcu : 0x554u;
    constexpr uint32_t ready = shortLayout ? 0x364u : GA2_DISC_IS(EIGOU_1) ? 0x3ecu : 0x3bcu;
    constexpr uint32_t dataOffset = shortLayout ? 0x180u : 0x190u;
    constexpr uint32_t gamePtr = kData_GameObjectPtr_C02874_2cca6c;
    constexpr uint32_t gameUpper = (gamePtr + 0x8000u) & 0xffff0000u;
    constexpr uint32_t resultPtr = kData_BlendResultBufferGlobal_C02795;
    static_assert(gamePtr == kData_GameObjPtr_2cca6c_t30 && resultPtr == kData_CgOutputGlobalPtr_t30);
#if GA2_DISC_IS(EIGOU_1)
    constexpr auto readByte = Common_GetIndexedByte2B;
    constexpr uint32_t bytePC = kAddr_Common_GetIndexedByte2B;
#else
    constexpr auto readByte = Common_GetIndexedByte2;
    constexpr uint32_t bytePC = kAddr_Common_GetIndexedByte2;
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr auto readRecord = Game_GetTableWord178;
    constexpr uint32_t recordPC = kAddr_Game_GetTableWord178;
#else
    constexpr auto readRecord = Game_GetTableWord174;
    constexpr uint32_t recordPC = kAddr_Game_GetTableWord174;
#endif

    void applyTyped(gptr<void> self, bool scene)
    {
        const int32_t selector = scene ? readByte(self, 0) : -1;
        const gptr<void> game(load<uint32_t>(gamePtr));
        const int32_t index = selector >= 0 ? selector : load<int32_t>(game.addr + currentIndex);
        uint32_t record = 0;
        if (shortLayout || selector >= 0 || index > 0)
            record = readRecord(game, index);
        if (!scene && !shortLayout && !record)
            record = readRecord(game, 0);
        if (!record || (scene && !load<uint32_t>(record + ready)))
            return;
        const uint32_t output = load<uint32_t>(load<uint32_t>(load<uint32_t>(resultPtr) + 12));
        const float scale = ::ga2::floatFromBits(0x3a83126eu);
        store<float>(output, load<float>(record + dataOffset) * scale);
        store<float>(output + 4, Common_GetTableFloat(gptr<uint32_t>(self.addr), 0));
        store<float>(output + 8, load<float>(record + dataOffset + 8) * scale);
    }

    void fetchRecord(SceneFrame &f, uint32_t call, uint32_t branch)
    {
        f.put(31, f.entry + call + 8);
        f.checkpoint(branch, recordPC, 8);
        const gptr<void> game(f.word(4));
        const int32_t index = static_cast<int32_t>(f.word(5));
        f.putWord(5, game.addr + 4u * f.word(5));
        f.putWord(2, readRecord(game, index));
    }

    bool selectScene(SceneFrame &f)
    {
        f.put(5, 0);
        f.put(31, f.entry + 0x20);
        f.checkpoint(0x18, bytePC, 8);
        const gptr<void> stream(f.word(4));
        const uint32_t index = f.word(5);
        f.putWord(3, load<uint32_t>(load<uint32_t>(stream.addr) + 8) + index);
        const int32_t selector = readByte(stream, index);
        f.putWord(5, selector);
        f.put(2, gameUpper);
        const uint32_t game = load<uint32_t>(gamePtr);
        f.putWord(4, game);
        if (selector >= 0)
            fetchRecord(f, 0x2c, 0x2c);
        else if (shortLayout)
        {
            f.putWord(5, load<uint32_t>(game + currentIndex));
            fetchRecord(f, 0x48, 0x48);
        }
        else
        {
            f.putWord(3, game);
            const int32_t current = load<int32_t>(game + currentIndex);
            f.putWord(5, current);
            if (current <= 0)
                return false;
            f.putWord(2, current);
            fetchRecord(f, 0x58, 0x50); // JAL with a NOP slot keeps BLEZ's branch PC
        }
        if (!f.reg(2))
            return false;
        const uint32_t record = f.word(2);
        f.putWord(17, record + dataOffset);
        return load<uint32_t>(record + ready) != 0;
    }

    bool selectCurrent(SceneFrame &f)
    {
        const uint32_t game = shortLayout ? f.word(4) : load<uint32_t>(gamePtr);
        f.putWord(4, game);
        const int32_t index = load<int32_t>(game + currentIndex);
        f.putWord(5, index);
        if (shortLayout)
        {
            f.put(2, gameUpper);
            fetchRecord(f, 0x20, 0x20);
            f.put(4, f.reg(16));
            f.put(5, 0);
        }
        else
        {
            f.put(16, gameUpper);
            if (index > 0)
            {
                f.putWord(2, index);
                fetchRecord(f, 0x30, 0x28);
            }
            if (index <= 0 || !f.reg(2))
            {
                f.put(2, 0);
                f.put(17, dataOffset);
                f.putWord(4, load<uint32_t>(f.word(16) + (gamePtr - gameUpper)));
                f.put(5, 0);
                fetchRecord(f, 0x50, 0x50);
            }
        }
        f.putWord(17, f.word(2) + dataOffset);
        return f.reg(2) != 0;
    }

    void publishFloats(SceneFrame &f, bool scene)
    {
        const bool wide = !scene && !shortLayout;
        const uint32_t root = load<uint32_t>(resultPtr);
        const uint32_t outer = load<uint32_t>(root + 12);
        const bool reversed = !scene && shortLayout;
        f.putWord(2, reversed ? outer : root);
        f.putWord(3, reversed ? root : outer);
        if (!reversed)
            f.put(4, f.reg(wide ? 18 : 16));
        f.put(5, 0);
        f.put(1, 0x3a83126eu);
        f.ctx->f[20] = ::ga2::floatFromBits(0x3a83126eu);
        f.ctx->f[0] = load<float>(f.word(17)) * f.ctx->f[20];
        f.putWord(16, load<uint32_t>(outer));
        const uint32_t call = scene ? (shortLayout ? 0x94 : 0xb0) : (shortLayout ? 0x5c : 0x8c);
        f.put(31, f.entry + call + 8);
        store<float>(f.word(16), f.ctx->f[0]); // JAL delay slot
        f.checkpoint(call, kAddr_Common_GetTableFloat, 8);
        const gptr<uint32_t> stream(f.word(4));
        const int32_t index = static_cast<int32_t>(f.word(5));
        const uint32_t table = load<uint32_t>(*stream + 8);
        f.putWord(3, table);
        f.putWord(5, table + 4u * f.word(5));
        f.ctx->f[0] = Common_GetTableFloat(stream, index);
        store<float>(f.word(16) + 4, f.ctx->f[0]);
        f.ctx->f[0] = load<float>(f.word(17) + 8) * f.ctx->f[20];
        store<float>(f.word(16) + 8, f.ctx->f[0]);
    }

    void applyBlend(gptr<void> self, bool scene)
    {
        SceneFrame f(scene ? kAddr_Game_ApplySceneTableFloats : kAddr_Game_LoadSelectedBlendFloats_C02795);
        if (!f.ctx)
            return applyTyped(self, scene);
        const bool wide = !scene && !shortLayout;
        const uint32_t size = wide ? 48u : 32u;
        const uint32_t sp = f.word(29) - size;
        f.putWord(29, sp);
        store<uint64_t>(sp, f.reg(16));
        if (wide)
            store<uint64_t>(sp + 16, f.reg(18));
        f.put(wide ? 18 : 16, f.reg(4));
        store<uint64_t>(sp + 8, f.reg(17));
        if (!scene && shortLayout)
            f.putWord(4, load<uint32_t>(gamePtr));
        store<uint64_t>(sp + (wide ? 24 : 16), f.reg(31));
        store<float>(sp + (wide ? 32 : 24), f.ctx->f[20]);
        if (scene ? selectScene(f) : selectCurrent(f))
            publishFloats(f, scene);
        const uint32_t frame = f.word(29);
        f.put(16, load<uint64_t>(frame));
        f.put(17, load<uint64_t>(frame + 8));
        if (wide)
            f.put(18, load<uint64_t>(frame + 16));
        f.ctx->f[20] = load<float>(frame + (wide ? 32 : 24));
        f.finish(scene ? (shortLayout ? 0xc0 : 0xdc) : (shortLayout ? 0x88 : 0xbc), size, wide ? 24 : 16);
    }
}

// orig zettai 0x001bc268, mugen-1 0x001be518, mugen-2 0x001bdd08, eigou-1 0x001c4040, eigou-2 0x001bf0b0; cluster C02794
// A negative signed table byte selects the current game index.
uint32_t Game_ApplySceneTableFloats(gptr<void> self)
{
    applyBlend(self, true);
    return 0;
}

// orig zettai 0x001bc330, mugen-1 0x001be600, mugen-2 0x001bddd0, eigou-1 0x001c4128, eigou-2 0x001bf198; cluster C02795
// Later layouts retry record zero if the current selection is unavailable.
int64_t Game_LoadSelectedBlendFloats_C02795(gptr<void> self)
{
    applyBlend(self, false);
    return 0;
}

namespace
{
    // A typed call uses private registers. Only a live guest entry can suspend at a loop edge.
    struct RecordFrame : SceneFrame
    {
        R5900Context local{};
        RecordFrame(uint32_t pc, uint32_t dst, uint32_t src) : SceneFrame(pc)
        {
            if (!ctx)
            {
                ctx = &local;
                put(4, dst);
                put(5, src);
            }
        }
        void repeat(uint32_t branch, uint32_t target)
        {
            if (ctx != &local)
                checkpoint(branch, entry + target, 32);
        }
        void mergeHeader(unsigned dst, unsigned src, unsigned dstArea, unsigned srcArea,
                         unsigned output, unsigned count)
        {
            put(dst, reg(4));
            put(src, reg(5));
            putWord(dstArea, word(dst) + 8);
            putWord(srcArea, word(src) + 8);
            store<uint32_t>(word(dst) + 4, load<uint32_t>(word(dst) + 4) | load<uint32_t>(word(src) + 4));
            put(6, 0);
            put(output, reg(dstArea));
            put(7, reg(srcArea));
            for (;;)
            {
                const uint32_t offset = word(6) * 4;
                putWord(6, word(6) + 1);
                putWord(3, word(output) + offset);
                putWord(4, load<uint32_t>(word(7) + offset));
                put(5, reg(6) < count);
                putWord(2, load<uint32_t>(word(3)) | word(4));
                store<uint32_t>(word(3), word(2));
                if (!reg(5))
                    break;
                repeat(0x50, 0x30);
            }
        }
        void mergeBlock(unsigned dst, unsigned src, uint32_t start, unsigned count, uint32_t loop)
        {
            put(7, 0);
            put(6, start);
            for (;;)
            {
                putWord(5, word(dst) + word(6));
                putWord(4, load<uint32_t>(word(src) + word(6)));
                putWord(7, word(7) + 1);
                put(3, reg(7) < count);
                putWord(6, word(6) + 4);
                putWord(2, load<uint32_t>(word(5)) | word(4));
                store<uint32_t>(word(5), word(2));
                if (!reg(3))
                    break;
                repeat(loop + 0x20, loop);
            }
        }
        void mergeRank(bool minimum, uint32_t base)
        {
            const uint32_t offset = word(10) + base;
            putWord(7, word(minimum ? 4 : 14) + offset);
            putWord(3, word(minimum ? 5 : 15) + offset);
            putWord(6, load<uint32_t>(word(3)));
            putWord(2, load<uint32_t>(word(7)));
            const bool replace = minimum ? reg(6) < reg(2) : reg(2) < reg(6);
            if (minimum)
                putWord(10, word(10) + 4);
            if (replace)
            {
                // The first halfword may alias the sort key. The second is read after both stores.
                const uint32_t distance = minimum ? 0xc0 : 0x3c0;
                put(3, load<uint16_t>(word(8) - distance));
                store<uint32_t>(word(7), word(6));
                store<uint16_t>(word(9) - distance, word(3));
                put(2, load<uint16_t>(word(8) - distance + 0xc0));
                store<uint16_t>(word(9) - distance + 0xc0, word(2));
            }
        }
    };
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001597a0, mugen-2 0x0015b240; cluster C06784
// Merge flags and keep the larger unsigned value in each of 32 slots.
void Game_MergeSceneRecordFlags(gptr<uint32_t> dst, gptr<const uint32_t> src)
{
    RecordFrame f(kAddr_Game_MergeSceneRecordFlags, dst.addr, src.addr);
    f.mergeHeader(8, 10, 11, 12, 9, 8);
    f.put(9, f.reg(12));
    f.mergeBlock(11, 9, 0x20, 3, 0x68);
    f.putWord(4, f.word(8) + 4);
    f.put(8, 0);
    f.putWord(5, f.word(10) + 4);
    f.put(7, 0x30);
    f.putWord(2, f.word(5) + f.word(7));
    for (;;)
    {
        f.putWord(6, f.word(4) + f.word(7));
        f.putWord(3, load<uint32_t>(f.word(2)));
        f.putWord(2, load<uint32_t>(f.word(6)));
        f.putWord(7, f.word(7) + 4);
        if (f.reg(2) < f.reg(3))
            store<uint32_t>(f.word(6), f.word(3));
        f.putWord(8, f.word(8) + 1);
        f.put(2, f.reg(8) < 32);
        if (!f.reg(2))
            break;
        f.putWord(2, f.word(5) + f.word(7));
        f.repeat(0xcc, 0xa8);
    }
    // The untaken BNEL annuls its slot, leaving the comparison branch visible.
    f.ctx->branch_pc = f.entry + 0xb8;
}
#else
// orig mugen-1 0x0015fea8, eigou-1 0x00161f68, eigou-2 0x001608e0; cluster C01561
// Merge save flags and three rows of maximum and minimum records with their paired fields.
void Game_MergeSceneSaveLoadRecords(gptr<uint32_t> dst, gptr<const uint32_t> src)
{
    RecordFrame f(kAddr_Game_MergeSceneSaveLoadRecords, dst.addr, src.addr);
    constexpr bool e1 = GA2_DISC_IS(EIGOU_1);
    if constexpr (e1)
    {
        f.mergeHeader(10, 11, 13, 12, 8, 32);
        f.put(9, f.reg(13));
        f.put(8, f.reg(12));
        f.mergeBlock(9, 8, 0x80, 4, 0x68);
        f.mergeBlock(10, 11, 0xb0, 0x521, 0x98);
        f.put(9, f.reg(13));
        f.put(8, f.reg(12));
        f.mergeBlock(9, 8, 0x90, 6, 0xd0);
        f.putWord(5, f.word(11) + 4);
        f.putWord(4, f.word(10) + 4);
    }
    else
    {
        f.mergeHeader(12, 13, 10, 9, 8, 16);
        f.put(11, f.reg(10));
        f.put(8, f.reg(9));
        f.mergeBlock(11, 8, 0x40, 3, 0x68);
        f.put(8, f.reg(9));
        f.mergeBlock(10, 8, 0x60, 0x465, 0xa0);
        f.putWord(9, f.word(12) + 4);
        f.putWord(8, f.word(13) + 4);
        f.mergeBlock(9, 8, 0x50, 5, 0xd8);
        f.putWord(5, f.word(13) + 12);
        f.putWord(4, f.word(12) + 12);
    }
    f.put(25, 0);
    f.put(15, f.reg(5));
    f.put(14, f.reg(4));
    f.put(24, 0);
    f.put(13, f.reg(5));
    f.put(12, f.reg(4));
    constexpr uint32_t records = e1 ? 0x1a70 : 0x1730;
    for (;;)
    {
        f.put(11, 0);
        f.putWord(9, f.word(12) + records);
        f.putWord(8, f.word(13) + records);
        f.putWord(10, f.word(24) * 4);
        for (;;)
        {
            f.mergeRank(false, e1 ? 0x1530 : 0x11f0);
            f.mergeRank(true, e1 ? 0x1830 : 0x14f0);
            f.putWord(11, f.word(11) + 1);
            f.putWord(9, f.word(9) + 2);
            f.put(2, f.reg(11) < 32);
            f.putWord(8, f.word(8) + 2);
            if (!f.reg(2))
                break;
            f.repeat(e1 ? 0x19c : 0x1a4, e1 ? 0x128 : 0x130);
        }
        f.putWord(25, f.word(25) + 1);
        f.putWord(13, f.word(13) + 0x40);
        f.put(2, f.reg(25) < 3);
        f.putWord(12, f.word(12) + 0x40);
        f.putWord(24, f.word(24) + 32);
        if (!f.reg(2))
            break;
        f.repeat(e1 ? 0x1b4 : 0x1bc, e1 ? 0x118 : 0x120);
    }
    f.ctx->branch_pc = f.entry + (e1 ? 0x1b4 : 0x1bc);
}
#endif

#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    // C04817 restores its frame in the tail jump to C04814. A refill can
    // suspend in either XOR pass, so fetch the cursor again after every edge.
    void sceneRandom(SceneFrame &f, uint32_t call)
    {
        f.put(31, f.entry + call + 8);
        f.checkpoint(call == 0xb0 ? 0x18 : 0x48, kAddr_Axl_NextRandomFromGlobalState, 8);
        store<uint64_t>(f.word(29) - 16, f.reg(31));
        f.putWord(29, f.word(29));
        f.putWord(4, kData_RngState_7fd890);
        f.putWord(7, f.word(4) + 4);
        const uint32_t index = load<uint32_t>(f.word(4)) + 1;
        if (static_cast<int32_t>(index) < 0x209)
        {
            f.putWord(2, Axl_NextRandomFromGlobalState());
        }
        else
        {
            store<uint32_t>(f.word(4), index);
            auto mix = [&](uint32_t count, uint32_t offset, uint32_t loop)
            {
                f.put(6, count - 1);
                for (;;)
                {
                    const auto cursor = f.word(5);
                    f.putWord(6, f.word(6) - 1);
                    f.putWord(2, load<uint32_t>(cursor + offset));
                    f.putWord(3, load<uint32_t>(cursor) ^ f.word(2));
                    store<uint32_t>(cursor, f.word(3));
                    f.putWord(5, cursor + 4);
                    if (static_cast<int32_t>(f.word(6)) < 0)
                        break;
                    const uint32_t target = kAddr_Rng_Next + loop;
                    f.checkpoint(target + 0x14 - f.entry, target, 32);
                }
            };
            f.put(5, f.reg(7));
            mix(32, 0x7a4, 0x20);
            f.putWord(5, f.word(7) + 0x80);
            mix(489, 0u - 0x80, 0x48);
            store<uint32_t>(f.word(4), 0);
            f.putWord(2, load<uint32_t>(f.word(7)) >> 1);
        }
        f.putWord(3, f.word(7) + 4 * load<uint32_t>(f.word(4)));
    }
}

// orig eigou-1 0x00213548, eigou-2 0x00207f68; cluster C03809
// Only mode 2 reads the limits. Other modes store one unbounded draw.
uint32_t Game_SetRandomSlotInRange(uint64_t, uint64_t, uint64_t, uint64_t mode,
                                   gptr<const int32_t> limits, gptr<int32_t> result)
{
    SceneFrame f(kAddr_Game_SetRandomSlotInRange);
    R5900Context local{};
    const bool live = f.ctx != nullptr;
    if (live)
    {
        f.putWord(29, f.word(29) - 32);
        store<uint64_t>(f.word(29) + 16, f.reg(18));
        store<uint64_t>(f.word(29), f.reg(16));
        store<uint64_t>(f.word(29) + 8, f.reg(17));
        store<uint64_t>(f.word(29) + 24, f.reg(31));
        f.put(18, f.reg(9));
    }
    else
    {
        f.ctx = &local;
        f.put(18, result.addr);
    }
    auto draw = [&](uint32_t offset)
    {
        if (live)
            sceneRandom(f, offset);
        else
            f.putWord(2, Axl_NextRandomFromGlobalState());
    };
    f.put(2, 2);
    if (mode != 2)
        draw(0xb0);
    else
    {
        const int32_t high = load<int32_t>(limits.addr + 4);
        const int32_t low = load<int32_t>(limits.addr);
        f.put(3, low < 0);
        f.put(16, high < 0 ? 0 : high);
        f.put(17, low < 0 ? 0 : low);
        if (f.reg(16) == f.reg(17))
            f.put(2, f.reg(17));
        else
        {
            if (f.reg(16) < f.reg(17))
            {
                const auto temp = f.reg(16);
                f.put(16, f.reg(17));
                f.put(17, temp);
            }
            f.put(2, 0x7fffffff);
            const bool full = f.word(16) == 0x7fffffff && f.word(17) == 0;
            draw(full ? 0x74 : 0x88);
            if (!full)
            {
                f.putWord(3, f.word(16) - f.word(17) + 1);
                const auto divisor = static_cast<int32_t>(f.word(3));
                const auto value = static_cast<int32_t>(f.word(2));
                if (divisor)
                {
                    f.ctx->lo = value / divisor;
                    f.ctx->hi = value % divisor;
                }
                else
                {
                    // Only a change to the saved bounds while parked can reach BREAK 7.
                    f.ctx->lo = ~uint64_t{};
                    f.ctx->hi = value;
                    f.ctx->pc = f.entry + 0xa0;
                    f.ctx->branch_pc = f.entry + 0x9c;
                    f.ctx->in_delay_slot = true;
                    ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, f.ctx);
                    f.ctx->in_delay_slot = false;
                }
                f.put(4, f.ctx->hi);
                f.putWord(2, f.word(4) + f.word(17));
            }
        }
    }
    store<uint32_t>(f.word(18), f.word(2));
    if (live)
    {
        f.put(16, load<uint64_t>(f.word(29)));
        f.put(17, load<uint64_t>(f.word(29) + 8));
        f.put(18, load<uint64_t>(f.word(29) + 16));
        f.finish(0xd0, 32, 24);
    }
    return 0;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    // This call can park after the JAL and at the part loop's taken branches.
    uint32_t updateSceneVisibility(SceneFrame &f)
    {
        if (!f.reg(5))
            return 0;
        const uint32_t object = f.word(5);
        const bool visible = f.reg(6) != 0;
        const uint32_t flags = load<uint32_t>(object + 0x10);
        store<uint32_t>(object + 0x10, visible ? flags | 0x20000000u : flags & 0xdfffffffu);
        f.putWord(3, load<uint32_t>(object + 8));
        if (f.reg(3) != 4)
            return 1;
        const auto updated = load<uint32_t>(object + 0x10);
        store<uint32_t>(object + 0x10, visible ? updated | 0x800u : updated & ~7u);
        if (!visible)
            f.putWord(3, ~7u);
        f.putWord(7, load<uint32_t>(load<uint32_t>(object + 0x28) + 0x14));
        f.put(6, 0);
        if (!f.reg(7))
            return 1;
        f.putWord(8, visible ? 0x20000000u : 0xdfffffffu);
        f.putWord(3, load<uint32_t>(object + 0x2c));
        for (;;)
        {
            const auto slot = f.word(3) + 4 * f.word(6);
            f.putWord(6, f.word(6) + 1);
            f.putWord(3, load<uint32_t>(slot));
            f.put(4, f.reg(6) < f.reg(7));
            if (f.reg(3))
            {
                const auto part = f.word(3) + 0x10;
                const auto bits = load<uint32_t>(part);
                f.putWord(2, visible ? bits | f.word(8) : bits & f.word(8));
                store<uint32_t>(part, f.word(2));
            }
            else
                f.putWord(2, slot);
            if (!f.reg(4))
                return 1;
            f.putWord(3, load<uint32_t>(f.word(5) + 0x2c));
            const auto resume = kAddr_Cg_SetVisible + (visible ? 0x80u : 0xd0u);
            f.checkpoint(resume + 0x24 - f.entry, resume, 32);
        }
    }
}

// orig mugen-1 0x00177558, eigou-1 0x0017b220, eigou-2 0x00178078; cluster C01890
// Compare the sign-extended mode against the full register or hide unconditionally when forced.
uint32_t Game_SetCgVisibleIfModeMatches(gptr<void> self, int64_t mode, int64_t force)
{
    constexpr uint32_t managerOffset = GA2_DISC_IS(EIGOU_1) ? 0x500u : 0x460u;
    SceneFrame f(kAddr_Game_SetCgVisibleIfModeMatches);
    if (!f.ctx)
    {
        const auto current = load<int32_t>(self.addr + 0x16c);
        if (current != mode && !force)
            return static_cast<uint32_t>(current);
        const auto game = load<uint32_t>(gamePtr);
        return Cg_SetVisible(gptr<void>(load<uint32_t>(game + managerOffset)),
                             gptr<void>(load<uint32_t>(self.addr + 0x160)), 0);
    }
    f.putWord(29, f.word(29) - 16);
    f.put(3, f.reg(6));
    store<uint64_t>(f.word(29), f.reg(31));
    f.putWord(2, load<uint32_t>(f.word(4) + 0x16c));
    f.put(6, 0);
    uint32_t result = f.word(2);
    if (f.reg(2) == f.reg(5) || f.reg(3))
    {
        f.putWord(3, gameUpper);
        f.putWord(5, load<uint32_t>(f.word(4) + 0x160));
        f.putWord(2, load<uint32_t>(gamePtr));
        f.put(31, f.entry + 0x34);
        f.putWord(4, load<uint32_t>(f.word(2) + managerOffset));
        f.checkpoint(0x2c, kAddr_Cg_SetVisible, 8);
        result = updateSceneVisibility(f);
    }
    f.finish(0x38, 16, 0);
    return result;
}
#endif
GA2_END_DISC_NS

// Wave t167, game: loaders that fill containers from CIdxRead table sections (a fixed count table of 0x18 byte records, the
// five pad vibration patterns and, on eigou-1, the revival unit parameters). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t167.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;

    uint32_t load167(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void store167(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }
    float loadF167(uint32_t address) { return ::ga2::load<float>(address); }
    void storeF167(uint32_t address, float value) { ::ga2::store<float>(address, value); }
    uint64_t sx167(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void format167(uint32_t buffer, uint32_t format, uint64_t a2, uint64_t a3 = 0u, uint64_t a4 = 0u)
    {
        (void)Libc_sprintf_C05663(gptr<char>(buffer), gptr<const char>(format), a2, a3, a4, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    int32_t open167(gptr<CIdxRead> reader, uint32_t name) { return CIdxRead_OpenSection(reader, gptr<const char>(name)); }
    float float167(gptr<CIdxRead> reader, uint32_t key, float def)
    {
        return CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(key), def);
    }
    int32_t int167(gptr<CIdxRead> reader, uint32_t key)
    {
        return CIdxRead_GetIntFromKey(reader, gptr<const char>(key), 0);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTableCount = 0x32u;
#else
    constexpr uint32_t kTableCount = 0x38u;
#endif

    // C06406 takes its arguments from the guest registers and returns by setting pc to ra: give it the registers of the
    // call and put the caller's ra and pc back.
    void insertCopies167(uint32_t vector, uint32_t position, uint64_t count, uint32_t value)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t pc = ctx->pc;
        const uint64_t ra = w114::reg(31u);
        ::ga2::abi::setIntReg(ctx, 0u, sx167(vector));
        ::ga2::abi::setIntReg(ctx, 1u, sx167(position));
        ::ga2::abi::setIntReg(ctx, 2u, count);
        ::ga2::abi::setIntReg(ctx, 3u, sx167(value));
        C06406(gptr<void>(vector), gptr<void>(position), count, gptr<const void>(value));
        ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[31], ra);
        ctx->pc = pc;
    }
}

// orig zettai 0x1685d8, mugen-1 0x172fc0, mugen-2 0x16a078, eigou-1 0x176d58, eigou-2 0x173ae0; cluster C01805
// Sizes the vector at self+4 (0x18 byte records, C06406 / C01802) to the disc's table count (0x32 or 0x38) with empty
// records, then loads record i from the section "TBL<table>_<i>" when the reader has it. The two words of the temporary
// record that the original never writes (+0, +8) are whatever the stack holds.
void Game_LoadTableRecords_C01805(gptr<void> self, gptr<CIdxRead> reader, uint64_t table, gptr<void> tree)
{
    ::ga2::GuestFrame frame(0xb0u);
    w114::save(frame, 0x80, w114::kS4);
    w114::save(frame, 0x88, w114::kS5);
    w114::save(frame, 0x90, 22u);
    w114::save(frame, 0x98, 23u);
    w114::save(frame, 0x60, w114::kS0);
    w114::save(frame, 0x68, w114::kS1);
    w114::save(frame, 0x70, w114::kS2);
    w114::save(frame, 0x78, w114::kS3);
    w114::save(frame, 0xa0, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t vector = self.addr + 4u;

    store167(sp + 4u, 0u);
    const uint32_t end = load167(vector + 8u);
    const uint32_t begin = load167(vector + 4u);
    store167(sp + 0xcu, 0u);
    store167(sp + 0x10u, 0u);
    // the byte length over 24: an arithmetic shift, then the low word of the product with the inverse of 3
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3) * 0xaaaaaaabu;
    store167(sp + 0x14u, 0u);
    if (kTableCount < size)
    {
        const uint32_t newEnd = begin + kTableCount * 0x18u;
        store167(sp + 0x30u, newEnd);
        for (uint32_t record = newEnd; record != end; record += 0x18u)
            C01802(gptr<void>(record), 2u);
        const uint32_t current = load167(vector + 8u);
        store167(vector + 8u, current - (end - newEnd));
    }
    else
    {
        insertCopies167(vector, end, sx167(kTableCount - size), sp);
    }
    C01802(gptr<void>(sp), 2u);

    const uint32_t name = sp + 0x40u;
    uint32_t offset = 0u;
    for (uint32_t i = 0u; i < kTableCount; offset += 0x18u)
    {
        format167(name, kData_Str_TblFmt_t167, table, sx167(i));
        const int32_t found = open167(reader, name);
        ++i;
        if (found != 0)
        {
            Game_LoadIdxRecordVector_C01803(gptr<void>(load167(vector + 4u) + offset), reader, tree);
            CIdxRead_CloseSection(reader);
        }
    }
}

// orig zettai 0x16add0, mugen-1 0x1757f0, mugen-2 0x16c870, eigou-1 0x1794b0, eigou-2 0x176310; cluster C01839
// Reloads the five pad vibration vectors (0x14 byte records {index, time, distance, strong, weak != 0}; the pointer to the
// five {?, begin, end, cap} objects is a global) from the sections VIBRATE_PAD_*: records are read until a time is <= 0.
// The words of the pushed record after its index are whatever the stack holds; all four are then overwritten.
void Game_LoadPadVibration_C01839(gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x1b0u);
    w114::save(frame, 0x178, w114::kS5);
    w114::save(frame, 0x180, 22u);
    w114::save(frame, 0x188, 23u);
    w114::save(frame, 0x190, 30u);
    w114::save(frame, 0x150, w114::kS0);
    w114::save(frame, 0x158, w114::kS1);
    w114::save(frame, 0x160, w114::kS2);
    w114::save(frame, 0x168, w114::kS3);
    w114::save(frame, 0x170, w114::kS4);
    w114::save(frame, 0x198, w114::kRa);
    const uint32_t sp = frame.addr();
    storeF167(sp + 0x1a0u, ::ga2::g_env.ctx->f[20]);
    storeF167(sp + 0x1a8u, ::ga2::g_env.ctx->f[21]);
    for (uint32_t i = 0u; i < 5u; ++i)
        store167(sp + 4u * i, load167(kData_PadNames_t167 + 4u * i));
    const uint32_t global = kData_Ptr_VibrateTables_t167;
    const uint32_t name = sp + 0x20u, record = sp + 0x130u;

    for (uint32_t slot = 0u; slot < 5u; ++slot)
    {
        const uint32_t at = slot * 0x10u;
        const uint32_t object = load167(global) + at;
        const uint32_t begin = load167(object + 4u);
        store167(sp + 0x120u, begin);
        const uint32_t section = load167(sp + 4u * slot);
        store167(object + 8u, begin);
        if (open167(reader, section) == 0)
            continue;
        for (uint32_t i = 0u;; ++i)
        {
            format167(name, kData_Str_VibTimeFmt_t167, sx167(i));
            const float time = float167(reader, name, 0.0f);
            if (time <= 0.0f)
                break;
            const uint32_t base = load167(global);
            store167(record, i);
            const uint32_t vector = base + at;
            const uint32_t end = load167(vector + 8u);
            if (end == load167(vector + 0xcu))
            {
                Game_PadVibrateDefineVectorInsert_C06426(gptr<void>(vector), gptr<void>(end), gptr<const void>(record));
            }
            else
            {
                uint32_t last = 0u;
                if (end != 0u)
                {
                    for (uint32_t w = 0u; w < 0x14u; w += 4u)
                        store167(end + w, load167(record + w));
                    last = load167(vector + 8u);
                }
                store167(vector + 8u, last + 0x14u);
            }
            const uint32_t offset = i * 0x14u;
            const auto element = [&] { return load167(load167(global) + at + 4u) + offset; };

            uint32_t entry = element();
            store167(entry, i);
            storeF167(entry + 4u, time);
            format167(name, kData_Str_VibDistFmt_t167, sx167(i));
            const float distance = float167(reader, name, 0.0f);
            entry = element();
            storeF167(entry + 8u, distance);
            format167(name, kData_Str_VibStrongFmt_t167, sx167(i));
            const int32_t strong = int167(reader, name);
            entry = element();
            store167(entry + 0xcu, static_cast<uint32_t>(strong));
            format167(name, kData_Str_VibWeakFmt_t167, sx167(i));
            // the element's address is read before the last lookup
            entry = element();
            const int32_t weak = int167(reader, name);
            store167(entry + 0x10u, weak != 0 ? 1u : 0u);
        }
    }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x172338; cluster C01682
// Loads one revival entry from the section `section`: the time (+0x14, default 10), VOICEID (+0x28) and FIXED (+0x2c), then up
// to six groups of up to four unit records from the sections "<section><g>_<n>" (0x28 bytes: {-1, x, y, z, rotation, command,
// option pointer, option floats[3]}); each non-empty group is appended to the vector of vectors at out+0 (+4 begin, +8 end).
// Finally out+0x1c is a random index below the number of groups. +0x20 and +0x24 of a record are only written for command 1;
// the original leaves the stack's (or the previous record's) words otherwise.
void Game_LoadRevivalEntry_C01682(gptr<void> self, gptr<void> out, gptr<CIdxRead> reader, gptr<const char> section)
{
    ::ga2::GuestFrame frame(0x1f0u);
    w114::save(frame, 0x190, w114::kS2);
    w114::save(frame, 0x1b0, 22u);
    w114::save(frame, 0x198, w114::kS3);
    w114::save(frame, 0x1c0, 30u);
    w114::save(frame, 0x180, w114::kS0);
    w114::save(frame, 0x188, w114::kS1);
    w114::save(frame, 0x1a0, w114::kS4);
    w114::save(frame, 0x1a8, w114::kS5);
    w114::save(frame, 0x1b8, 23u);
    w114::save(frame, 0x1c8, w114::kRa);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0u; i < 3u; ++i)
        storeF167(sp + 0x1d0u + 8u * i, ::ga2::g_env.ctx->f[20u + i]);
    const uint32_t result = out.addr;

    if (open167(reader, section.addr) != 0)
    {
        storeF167(result + 0x14u, float167(reader, kData_Str_RevivalTime_t167, 10.0f));
        store167(result + 0x28u, static_cast<uint32_t>(int167(reader, kData_Str_VoiceId_t167)));
        store167(result + 0x2cu, static_cast<uint32_t>(int167(reader, kData_Str_Fixed_t167)));
    }

    const float zero = 0.0f;
    const float furthest = loadF167(kData_Float_RevivalDefault_t167);
    const float tau = __builtin_bit_cast(float, 0x40c90fdau);
    const float pi = __builtin_bit_cast(float, 0x40490fdau);
    const float minusPi = __builtin_bit_cast(float, 0xc0490fdau);
    const uint32_t inner = sp + 0x100u; // {?, begin +4, end +8, cap +0xc}
    const uint32_t record = sp + 0x120u;
    for (uint32_t group = 0u; group < 6u; ++group)
    {
        store167(inner + 4u, 0u);
        store167(inner + 8u, 0u);
        store167(inner + 0xcu, 0u);
        for (uint32_t unit = 0u; unit < 4u; ++unit)
        {
            store167(record, 0xffffffffu);
            storeF167(record + 0x10u, zero);
            storeF167(record + 0xcu, zero);
            storeF167(record + 8u, zero);
            storeF167(record + 4u, zero);
            store167(record + 0x14u, 0u);
            store167(record + 0x18u, 0u);
            storeF167(record + 0x1cu, zero);
            format167(sp, kData_Str_RevivalFmt_t167, sx167(section.addr), sx167(group), sx167(unit));
            if (open167(reader, sp) == 0)
                break;
            storeF167(record + 4u, float167(reader, kData_Str_StartPosX_t167, furthest));
            storeF167(record + 8u, float167(reader, kData_Str_StartPosY_t167, furthest));
            storeF167(record + 0xcu, float167(reader, kData_Str_StartPosZ_t167, furthest));
            const float degrees = float167(reader, kData_Str_StartRot_t167, 0.0f);
            const float turns = ((degrees * tau) / 360.0f) / tau;
            float angle = Libc_modff(turns, gptr<float>(sp + 0x150u)) * tau;
            if (pi < angle)
                angle = angle - tau;
            else if (angle <= minusPi)
                angle = angle + tau;
            storeF167(record + 0x10u, angle);
            const int32_t command = int167(reader, kData_Str_StartCmd_t167);
            store167(record + 0x14u, static_cast<uint32_t>(command));
            if (command == 1)
            {
                storeF167(record + 0x1cu, float167(reader, kData_Str_StartOpt0_t167, zero));
                storeF167(record + 0x20u, float167(reader, kData_Str_StartOpt1_t167, zero));
                storeF167(record + 0x24u, float167(reader, kData_Str_StartOpt2_t167, zero));
            }
            else if (command != 0)
            {
                const uint32_t index = static_cast<uint32_t>(int167(reader, kData_Str_StartOpt0_t167));
                store167(record + 0x18u, load167(self.addr + (index << 2) + 0x178u));
            }

            const uint32_t end = load167(inner + 8u);
            if (end == load167(inner + 0xcu))
            {
                Game_VectorInsertAux40_C06331(gptr<void>(inner), sx167(end), gptr<const void>(record));
            }
            else
            {
                uint32_t last = 0u;
                if (end != 0u)
                {
                    for (uint32_t w = 0u; w < 0x28u; w += 4u)
                        store167(end + w, load167(record + w));
                    last = load167(inner + 8u);
                }
                store167(inner + 8u, last + 0x28u);
            }
        }

        const uint32_t end = load167(inner + 8u);
        const uint32_t begin = load167(inner + 4u);
        const uint32_t eighths = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3);
        // the number of records: eighths times the inverse of 5. Every way through the block below leaves the begin of the
        // inner vector at sp +0x170.
        if (eighths * 0xcccccccdu != 0u)
        {
            const uint32_t slot = load167(result + 8u);
            if (slot == load167(result + 0xcu))
            {
                Common_InsertRevivalVector_C06332(out, sx167(slot), gptr<void>(inner));
            }
            else
            {
                uint32_t last = 0u;
                if (slot != 0u)
                {
                    const uint32_t label = load167(kData_Ptr_RevivalTag_t167);
                    const uint32_t bytes = eighths << 3;
                    store167(slot + 4u, 0u);
                    store167(slot + 8u, 0u);
                    store167(slot + 0xcu, 0u);
                    const uint32_t block = C00022(gptr<void>(kData_Heap_Default), sx167(bytes), 0x10u,
                                                  gptr<const char>(label), gptr<const char>(kData_Str_RepallocFile_t167), 0x7bu)
                                               .addr;
                    store167(slot + 4u, block);
                    store167(slot + 0xcu, block + bytes);
                    store167(slot + 8u, block);
                    store167(sp + 0x170u, block);
                    const uint64_t copied = Game_CopyRecords40_C06363(sx167(load167(inner + 4u)), sx167(load167(inner + 8u)),
                                                                      sx167(block));
                    last = load167(result + 8u);
                    store167(slot + 8u, static_cast<uint32_t>(copied));
                }
                store167(result + 8u, last + 0x10u);
            }
        }
        store167(sp + 0x170u, load167(inner + 4u));
        const uint32_t storage = load167(inner + 4u);
        if (storage != 0u)
            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(storage), sx167(kData_Str_RepallocFile_t167), 0x86u);
    }

    if ((static_cast<int32_t>(load167(result + 8u) - load167(result + 4u)) >> 4) != 0)
    {
        const uint32_t number = Rng_NextGlobal();
        const uint32_t count = static_cast<uint32_t>(
            static_cast<int32_t>(load167(result + 8u) - load167(result + 4u)) >> 4);
        uint32_t remainder = number; // HI of divu by zero is the dividend
        if (count != 0u)
            remainder = number % count;
        else
            trap::breakAt(kAddr_Game_LoadRevivalEntry_C01682 + 0x474u, kAddr_Game_LoadRevivalEntry_C01682 + 0x470u);
        store167(result + 0x1cu, remainder);
    }
}
#endif
GA2_END_DISC_NS

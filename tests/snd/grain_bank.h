#pragma once
// A small encoder for SCREAM banks whose sounds are lists of grains, for tests (task A3b): no game data. bank_builder.h writes the one-tone sounds of A2; this one
// writes any grain list, with the grain data (tones, LFO settings, child sound references), a name table for the sounds found by name, and the two kinds of sample
// (a looping one, a one-shot one). The file layout is bank_builder.h's (docs/snd/SCREAM.md: A2): a FileAttributes header, chunk 0 (SFXBlock, SFX table, grain
// table, grain data, optional names) and chunk 1 (the samples).
#include "bank_builder.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace grainbank
{
    // Grain types (gGrainHandler's index), SFX flags
    enum : uint8_t
    {
        NUL = 0, TONE = 1, XREF_ID = 2, XREF_NUM = 3, LFO = 4, STARTCHILD = 5, STOPCHILD = 6, PLUGIN = 7, BRANCH = 8, TONE9 = 9, UNKNOWN = 10, CONTROL_NULL = 20, LOOP_START = 21,
        LOOP_END = 22, LOOP_CONTINUE = 23, STOP = 24, RAND_PLAY = 25, RAND_DELAY = 26, RAND_PB = 27, PB = 28, ADD_PB = 29, SET_REG = 30, SET_REG_RAND = 31, INC_REG = 32,
        DEC_REG = 33, TEST_REG = 34, MARKER = 35, GOTO_MARKER = 36, GOTO_RANDOM_MARKER = 37, WAIT_VOICES = 38, PLAY_CYCLE = 39, ADD_REG = 40, KEY_OFF = 41, KILL = 42,
        ON_STOP = 43, COPY_REG = 44
    };
    constexpr uint16_t F_LOOP = 1, F_STOP_OTHERS = 2, F_COLLAPSE_PAN = 4, F_LIMITED = 8, F_LOWEST = 0x10, F_OLDEST = 0x20;

    struct G
    {
        uint8_t type;
        uint8_t a0 = 0, a1 = 0, a2 = 0;
        bool data = false;
        uint32_t offset = 0;
        int32_t delay = 0;
    };
    inline G gi(uint8_t type, int a0, int a1, int a2, int32_t delay) { return G{type, uint8_t(a0), uint8_t(a1), uint8_t(a2), false, 0, delay}; }
    inline G g0(uint8_t type, int32_t delay) { return gi(type, 0, 0, 0, delay); }
    inline G gd(uint8_t type, uint32_t offset, int32_t delay) { return G{type, 0, 0, 0, true, offset, delay}; }

    struct Snd
    {
        int8_t vol = 100, group = 0;
        int16_t pan = 0;
        uint8_t limit = 0;
        uint16_t flags = 0;
        std::vector<G> grains;
    };

    struct Bank
    {
        std::vector<Snd> sounds;
        std::vector<uint8_t> data;                              // the grain data
        std::vector<std::pair<std::string, int>> names;         // child sounds found by name
        uint32_t looping = 0, oneShot = 0;                      // sample offsets in the bank's sound RAM
        std::vector<uint8_t> samples;

        uint32_t align() { while (data.size() % 4) data.push_back(0); return uint32_t(data.size()); }
        // a tone (24 bytes): priority, volume, centre note, centre fine, pan, flags (1 effect mix, 8 noise, 0x10 no direct, bits 1-2 priority scaling), sample
        uint32_t tone(int8_t prio, int8_t vol, int8_t note, int8_t fine, int16_t pan, uint16_t flags, uint32_t sample)
        {
            const uint32_t at = align();
            data.resize(at + 24, 0);
            data[at + 0] = uint8_t(prio);
            data[at + 1] = uint8_t(vol);
            data[at + 2] = uint8_t(note);
            data[at + 3] = uint8_t(fine);
            std::memcpy(&data[at + 4], &pan, 2);
            data[at + 6] = 0;
            data[at + 7] = 127;
            const uint16_t adsr1 = 0x00ff, adsr2 = 0x1fc0;
            std::memcpy(&data[at + 0xa], &adsr1, 2);
            std::memcpy(&data[at + 0xc], &adsr2, 2);
            std::memcpy(&data[at + 0xe], &flags, 2);
            std::memcpy(&data[at + 0x10], &sample, 4);
            return at;
        }
        // an LFO setting (16 bytes): which of the four, target (0 off, 1 volume, 2 pan, 3 pitch modifier, 4 pitch bend, 5 another LFO's rate, 6 its depth), target_extra,
        // shape (1 sine, 2 square, 3 triangle, 4 saw, 5 random), duty cycle, depth, flags (bit 0 inverted, bit 1 random start), start offset, step size
        uint32_t lfo(uint8_t which, uint8_t target, uint8_t extra, uint8_t shape, uint16_t duty, uint16_t depth, uint16_t flags, uint16_t start, uint32_t step)
        {
            const uint32_t at = align();
            data.resize(at + 16, 0);
            data[at + 0] = which;
            data[at + 1] = target;
            data[at + 2] = extra;
            data[at + 3] = shape;
            std::memcpy(&data[at + 4], &duty, 2);
            std::memcpy(&data[at + 6], &depth, 2);
            std::memcpy(&data[at + 8], &flags, 2);
            std::memcpy(&data[at + 0xa], &start, 2);
            std::memcpy(&data[at + 0xc], &step, 4);
            return at;
        }
        // child / branch data (32 bytes): volume (or a register), pan (or a register), -, sound index (>= 0) or -1 with a name
        uint32_t child(int32_t vol, int32_t pan, int32_t sound, const char *name = nullptr)
        {
            const uint32_t at = align();
            data.resize(at + 32, 0);
            std::memcpy(&data[at + 0], &vol, 4);
            std::memcpy(&data[at + 4], &pan, 4);
            std::memcpy(&data[at + 12], &sound, 4);
            if (name) std::memcpy(&data[at + 16], name, std::min<size_t>(15, std::strlen(name)));
            return at;
        }
    };

    inline uint32_t nameHash(const char *name)
    {
        char b[16] = {};
        std::memcpy(b, name, std::min<size_t>(15, std::strlen(name)));
        int sum = int8_t(b[0]) + int8_t(b[4]) + int8_t(b[8]) + int8_t(b[12]);
        if (sum < 0) sum = -sum;
        return uint32_t(sum % 32);
    }

    // The bank file as it lies in EE memory (the layout of bank_builder.h, with the grains of `bank`).
    inline std::vector<uint8_t> buildFile(Bank &bank, uint32_t blockId)
    {
        const int sounds = int(bank.sounds.size());
        std::vector<uint8_t> c0(64, 0);
        const auto put = [&](std::vector<uint8_t> &v, uint32_t o, uint32_t x) { std::memcpy(&v[o], &x, 4); };
        const auto putH = [&](std::vector<uint8_t> &v, uint32_t o, uint16_t x) { std::memcpy(&v[o], &x, 2); };
        const uint32_t soundTable = uint32_t(c0.size());
        c0.resize(c0.size() + 12u * uint32_t(sounds), 0);
        const uint32_t grainTable = uint32_t(c0.size());
        int total = 0;
        for (const Snd &s : bank.sounds) total += int(s.grains.size());
        c0.resize(c0.size() + 8u * uint32_t(total), 0);
        const uint32_t grainData = uint32_t(c0.size());
        c0.insert(c0.end(), bank.data.begin(), bank.data.end());
        int g = 0;
        for (int i = 0; i < sounds; ++i)
        {
            const Snd &s = bank.sounds[size_t(i)];
            const uint32_t o = soundTable + 12u * uint32_t(i);
            c0[o + 0] = uint8_t(s.vol);
            c0[o + 1] = uint8_t(s.group);
            putH(c0, o + 2, uint16_t(s.pan));
            c0[o + 4] = uint8_t(s.grains.size());
            c0[o + 5] = s.limit;
            putH(c0, o + 6, uint16_t(0x4000 | s.flags));
            put(c0, o + 8, 8u * uint32_t(g));
            for (const G &x : s.grains)
            {
                const uint32_t at = grainTable + 8u * uint32_t(g++);
                const uint32_t opcode = x.data ? ((uint32_t(x.type) << 24) | x.offset) : ((uint32_t(x.type) << 24) | uint32_t(x.a0) | uint32_t(x.a1) << 8 | uint32_t(x.a2) << 16);
                put(c0, at, opcode);
                put(c0, at + 4, uint32_t(x.delay));
            }
        }
        uint32_t flags = 0x4;
        if (!bank.names.empty())
        {
            while (c0.size() % 4) c0.push_back(0);
            const uint32_t namesOffset = uint32_t(c0.size());
            const uint32_t n = uint32_t(bank.names.size());
            std::vector<std::pair<uint32_t, size_t>> order;   // (bucket, index)
            for (size_t i = 0; i < bank.names.size(); ++i) order.emplace_back(nameHash(bank.names[i].first.c_str()), i);
            std::stable_sort(order.begin(), order.end());
            c0.resize(c0.size() + 152 + 20 * (n + 1) + 3 * 20, 0);
            put(c0, namesOffset + 8, 152);                        // SFXNameTableOffset
            put(c0, namesOffset + 12, 152 + 20 * (n + 1));        // VAGNameTableOffset (empty tables: a zero entry each)
            put(c0, namesOffset + 16, 152 + 20 * (n + 2));
            put(c0, namesOffset + 20, 152 + 20 * (n + 3));
            for (uint32_t b = 0; b < 32; ++b)
            {
                int first = int(n);   // the terminating zero entry
                for (size_t k = 0; k < order.size(); ++k)
                    if (order[k].first == b) { first = int(k); break; }
                putH(c0, namesOffset + 0x18 + 2 * b, uint16_t(first));
                putH(c0, namesOffset + 0x58 + 2 * b, 0);
            }
            for (size_t k = 0; k < order.size(); ++k)
            {
                const auto &nm = bank.names[order[k].second];
                const uint32_t e = namesOffset + 152 + 20 * uint32_t(k);
                std::memcpy(&c0[e], nm.first.data(), std::min<size_t>(15, nm.first.size()));
                putH(c0, e + 16, uint16_t(nm.second));
            }
            put(c0, 0x38, namesOffset);
            flags |= 0x100;
        }
        put(c0, 0x0, 0x6b6c4253u);
        put(c0, 0x4, 3);
        put(c0, 0x8, flags);
        put(c0, 0xc, blockId);
        putH(c0, 0x16, uint16_t(sounds));
        putH(c0, 0x18, uint16_t(total));
        putH(c0, 0x1a, 2);
        put(c0, 0x1c, soundTable);
        put(c0, 0x20, grainTable);
        put(c0, 0x24, 0);
        put(c0, 0x28, uint32_t(bank.samples.size()));
        put(c0, 0x2c, uint32_t(bank.samples.size()));
        put(c0, 0x34, grainData);
        const uint32_t headerSize = 24;
        const uint32_t chunk1Offset = (headerSize + uint32_t(c0.size()) + 15u) & ~15u;
        std::vector<uint8_t> file(chunk1Offset + bank.samples.size(), 0);
        put(file, 0, 3);
        put(file, 4, 2);
        put(file, 8, headerSize);
        put(file, 12, uint32_t(c0.size()));
        put(file, 16, chunk1Offset);
        put(file, 20, uint32_t(bank.samples.size()));
        std::memcpy(&file[headerSize], c0.data(), c0.size());
        std::memcpy(&file[chunk1Offset], bank.samples.data(), bank.samples.size());
        return file;
    }

    inline void samples(Bank &b)
    {
        // a looping sample (plays until it is keyed off) and a one-shot one
        std::vector<int16_t> a, o;
        uint32_t x = 12345u;
        for (int k = 0; k < 28 * 40; ++k)
        {
            x = x * 1664525u + 1013904223u;
            a.push_back(int16_t(int(x >> 20) - 2048 + (k % 9) * 120));
        }
        for (int k = 0; k < 28 * 20; ++k)
        {
            x = x * 1664525u + 1013904223u;
            o.push_back(int16_t(int(x >> 20) - 2048 + (k % 5) * 80));
        }
        std::vector<uint8_t> sa = bankbuilder::encodeAdpcm(a), so = bankbuilder::encodeAdpcm(o);
        sa[sa.size() - 16 + 1] = 0x03;   // end with repeat: loops
        b.looping = 0;
        b.oneShot = uint32_t(sa.size());
        b.samples = sa;
        b.samples.insert(b.samples.end(), so.begin(), so.end());
    }

}

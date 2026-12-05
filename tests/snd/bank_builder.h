#pragma once
// A small encoder for SCREAM bank files, for tests (task A2): no game data. It writes what snd_ReadBank reads (scream_rpc.h,
// "bank file"): a FileAttributes header (type 3, number of chunks, one {offset, size} per chunk), chunk 0 (an SFXBlock followed by
// its tables) and chunk 1 (SPU ADPCM sample data), with the stored values being offsets the loader turns into addresses; and it
// computes what the block must look like after a load at a given arena address and sound-RAM address, from the file format alone
// (independently of the driver's relocation code).
//
// Layout of chunk 0, as in the recorded banks: SFXBlock (64 bytes), SFX table (12 bytes each), grain table (8 bytes each), grain data
// (tones, 24 bytes each), then optionally the name tables (BlockNames, flag 0x100) and the user data (SFXUserData, flag 0x200).
#include "ga2/snd/scream_types.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace bankbuilder
{
    using namespace ga2::snd::scream;

    struct Spec
    {
        int sounds = 3;                    // each sound: one tone grain, one stop grain
        uint32_t sampleBlocks = 40;        // 16-byte ADPCM blocks of sample data (0: a bank without chunk 1)
        uint32_t flags = 0x4;              // SFXBlock.Flags before loading: 0x4 = sound RAM allocated at load time
        uint32_t fixedSramLoc = 0;         // VagsInSR as stored (only meaningful without flag 0x4)
        bool userData = false;             // flag 0x200
        bool names = false;                // flag 0x100
        uint32_t numChunks = 2;
        uint32_t version = 3;
        uint32_t seed = 1;
    };

    // SPU ADPCM, filter 0 only: 28 samples per 16-byte block ([shift|filter], [flags], 14 bytes of nibbles). The flags mark the first
    // block as a loop start and the last as an end (one-shot sound).
    inline std::vector<uint8_t> encodeAdpcm(const std::vector<int16_t> &pcm)
    {
        std::vector<uint8_t> out;
        const size_t blocks = (pcm.size() + 27) / 28;
        for (size_t b = 0; b < blocks; ++b)
        {
            int16_t s[28] = {};
            for (size_t i = 0; i < 28; ++i)
                if (b * 28 + i < pcm.size()) s[i] = pcm[b * 28 + i];
            int shift = 12;
            for (int candidate = 12; candidate >= 0; --candidate)
            {
                const int step = 1 << (12 - candidate);
                bool fits = true;
                for (int i = 0; i < 28; ++i)
                {
                    const int n = (s[i] + (s[i] >= 0 ? step / 2 : -step / 2)) / step;
                    if (n < -8 || n > 7) fits = false;
                }
                if (fits) { shift = candidate; break; }
                shift = 0;
            }
            const int step = 1 << (12 - shift);
            uint8_t block[16] = {};
            block[0] = uint8_t(shift);
            block[1] = uint8_t(b == 0 ? 0x04 : (b + 1 == blocks ? 0x01 : 0x00));
            for (int i = 0; i < 28; ++i)
            {
                int n = (s[i] + (s[i] >= 0 ? step / 2 : -step / 2)) / step;
                n = n < -8 ? -8 : (n > 7 ? 7 : n);
                block[2 + i / 2] |= uint8_t((n & 0xf) << ((i & 1) * 4));
            }
            out.insert(out.end(), block, block + 16);
        }
        return out;
    }

    struct Bank
    {
        std::vector<uint8_t> file;            // the bank file as it lies in EE memory
        std::vector<uint8_t> samples;         // chunk 1
        uint32_t chunk0Offset = 0, chunk0Size = 0, chunk1Offset = 0, chunk1Size = 0;
        Spec spec;
        std::vector<uint32_t> toneOffsets;    // offsets of the tones inside chunk 0
        uint32_t grainDataOffset = 0, grainTableOffset = 0, soundTableOffset = 0, namesOffset = 0, userDataOffset = 0;
        int grains = 0;

        // chunk 0 as it must be after the bank was loaded at arena address `at` (the block pointer) with its samples at sound-RAM
        // address `spu`, and with `next` as NextBlock.
        std::vector<uint8_t> expectedBlock(uint32_t at, uint32_t spu, uint32_t next = 0, uint32_t extraFlags = 0) const
        {
            std::vector<uint8_t> b(file.begin() + chunk0Offset, file.begin() + chunk0Offset + chunk0Size);
            const auto rd = [&](uint32_t o) { uint32_t v; std::memcpy(&v, &b[o], 4); return v; };
            const auto wr = [&](uint32_t o, uint32_t v) { std::memcpy(&b[o], &v, 4); };
            const uint32_t flags = rd(0x8);
            if (spec.sampleBlocks != 0 && (flags & 4)) wr(0x24, spu);   // VagsInSR
            wr(0x1c, rd(0x1c) + at);                                     // FirstSound
            const uint32_t firstGrainOffset = rd(0x20);
            wr(0x20, firstGrainOffset + at);                             // FirstGrain
            wr(0x8, flags | 1 | extraFlags);
            wr(0x30, next);
            wr(0x34, rd(0x34) + at);                                     // GrainData
            for (uint32_t t : toneOffsets)
            {
                const uint32_t vag = rd(t + 0x10);
                wr(t + 0x10, vag + rd(0x24));                            // Tone.VAGInSR += VagsInSR
            }
            for (int i = 0; i < spec.sounds; ++i)
            {
                const uint32_t o = soundTableOffset + 12u * uint32_t(i);
                wr(o + 8, rd(o + 8) + firstGrainOffset + at);            // SFX.FirstGrain += FirstGrain
                uint16_t f;
                std::memcpy(&f, &b[o + 6], 2);
                f = uint16_t(f & 0xbfff);
                std::memcpy(&b[o + 6], &f, 2);
            }
            if (flags & 0x100)
            {
                wr(0x38, rd(0x38) + at);
                const uint32_t n = rd(0x38) - at;                       // offset of BlockNames in the chunk
                for (uint32_t k : {8u, 12u, 16u, 20u}) wr(n + k, rd(n + k) + rd(0x38));
            }
            if (flags & 0x200) wr(0x3c, rd(0x3c) + at);
            return b;
        }
    };

    inline Bank build(const Spec &spec)
    {
        Bank bank;
        bank.spec = spec;
        const int sounds = spec.sounds;
        bank.grains = sounds * 2;
        // chunk 0
        std::vector<uint8_t> c0(64, 0);
        const auto put = [&](std::vector<uint8_t> &v, uint32_t o, uint32_t x) { std::memcpy(&v[o], &x, 4); };
        const auto put16 = [&](std::vector<uint8_t> &v, uint32_t o, uint16_t x) { std::memcpy(&v[o], &x, 2); };
        const uint32_t soundTable = uint32_t(c0.size());
        c0.resize(c0.size() + 12u * uint32_t(sounds), 0);
        const uint32_t grainTable = uint32_t(c0.size());
        c0.resize(c0.size() + 8u * uint32_t(bank.grains), 0);
        const uint32_t grainData = uint32_t(c0.size());
        c0.resize(c0.size() + 24u * uint32_t(sounds), 0);
        bank.soundTableOffset = soundTable;
        bank.grainTableOffset = grainTable;
        bank.grainDataOffset = grainData;
        // samples: a deterministic waveform per sound, concatenated; each tone points at its sound's first block
        std::vector<int16_t> pcm;
        std::vector<uint32_t> vagOffset;
        uint32_t x = spec.seed * 2654435761u + 12345u;
        const uint32_t perSound = spec.sampleBlocks == 0 ? 0 : (spec.sampleBlocks / uint32_t(sounds ? sounds : 1)) * 28u;
        for (int i = 0; i < sounds; ++i)
        {
            vagOffset.push_back(uint32_t(pcm.size() / 28) * 16u);
            for (uint32_t k = 0; k < perSound; ++k)
            {
                x = x * 1664525u + 1013904223u;
                pcm.push_back(int16_t(int(x >> 20) - 2048 + int(k % 7) * 40));
            }
        }
        bank.samples = encodeAdpcm(pcm);
        if (spec.sampleBlocks != 0 && bank.samples.size() < size_t(spec.sampleBlocks) * 16u)
            bank.samples.resize(size_t(spec.sampleBlocks) * 16u, 0);   // up to the requested size
        for (int i = 0; i < sounds; ++i)
        {
            const uint32_t t = grainData + 24u * uint32_t(i);
            bank.toneOffsets.push_back(t);
            c0[t + 0] = 10;   // Priority
            c0[t + 1] = 127;  // Vol
            c0[t + 2] = 60;   // CenterNote
            c0[t + 4] = 0;    // Pan
            c0[t + 6] = 0;    // MapLow
            c0[t + 7] = 127;  // MapHigh
            put16(c0, t + 0xa, 0x00ff);
            put16(c0, t + 0xc, 0x1fc0);
            put(c0, t + 0x10, vagOffset[size_t(i)]);   // VAGInSR: offset into the bank's sound RAM
            // sound
            const uint32_t s = soundTable + 12u * uint32_t(i);
            c0[s + 0] = 100;  // Vol
            c0[s + 4] = 2;    // NumGrains
            put16(c0, s + 6, uint16_t(0x4000 | (i & 1)));   // Flags: bit 14 is cleared by the loader
            put(c0, s + 8, 8u * uint32_t(2 * i));           // FirstGrain: offset into the grain table
            // grains: tone (type 1, argument = tone offset in grain data) and stop (type 0)
            put(c0, grainTable + 16u * uint32_t(i), (1u << 24) | (24u * uint32_t(i)));
            put(c0, grainTable + 16u * uint32_t(i) + 8, 0);
        }
        if (spec.names)
        {
            bank.namesOffset = uint32_t(c0.size());
            c0.resize(c0.size() + 152 + 4 * 40, 0);   // the block-names header, then four tables of 40 bytes
            put(c0, bank.namesOffset + 8, 152);    // SFXNameTableOffset (relative to the names block)
            put(c0, bank.namesOffset + 12, 192);
            put(c0, bank.namesOffset + 16, 232);
            put(c0, bank.namesOffset + 20, 272);
            put(c0, 0x38, bank.namesOffset);
        }
        if (spec.userData)
        {
            bank.userDataOffset = uint32_t(c0.size());
            c0.resize(c0.size() + 16u * uint32_t(sounds), 0);
            put(c0, 0x3c, bank.userDataOffset);
        }
        uint32_t flags = spec.flags | (spec.names ? 0x100u : 0u) | (spec.userData ? 0x200u : 0u);
        put(c0, 0x0, 0x6b6c4253u);   // 'SBlk'
        put(c0, 0x4, spec.version);
        put(c0, 0x8, flags);
        put(c0, 0xc, 0x1234u);       // BlockID
        put16(c0, 0x16, uint16_t(sounds));
        put16(c0, 0x18, uint16_t(bank.grains));
        put16(c0, 0x1a, uint16_t(sounds));
        put(c0, 0x1c, soundTable);   // FirstSound (offset)
        put(c0, 0x20, grainTable);   // FirstGrain (offset)
        put(c0, 0x24, spec.fixedSramLoc);
        put(c0, 0x28, uint32_t(bank.samples.size()));    // VagDataSize
        put(c0, 0x2c, uint32_t(bank.samples.size()));    // SRAMAllocSize
        put(c0, 0x34, grainData);                        // GrainData (offset)
        // file
        const uint32_t headerSize = 24;   // type, num_chunks, two {offset, size}
        bank.chunk0Offset = headerSize;
        bank.chunk0Size = uint32_t(c0.size());
        bank.chunk1Offset = (bank.chunk0Offset + bank.chunk0Size + 15u) & ~15u;
        bank.chunk1Size = uint32_t(bank.samples.size());
        std::vector<uint8_t> file(bank.chunk1Offset + bank.chunk1Size, 0);
        put(file, 0, 3);
        put(file, 4, spec.numChunks);
        put(file, 8, bank.chunk0Offset);
        put(file, 12, bank.chunk0Size);
        put(file, 16, bank.chunk1Size ? bank.chunk1Offset : 0);
        put(file, 20, bank.chunk1Size);
        std::memcpy(&file[bank.chunk0Offset], c0.data(), c0.size());
        if (bank.chunk1Size) std::memcpy(&file[bank.chunk1Offset], bank.samples.data(), bank.samples.size());
        bank.file = std::move(file);
        return bank;
    }
}

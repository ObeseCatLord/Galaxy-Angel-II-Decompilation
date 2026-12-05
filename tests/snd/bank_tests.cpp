// Public tests of SCREAM's bank loading and sound-RAM allocator (task A2): no game data, banks come from tests/snd/bank_builder.h.
// The comparison against the real driver on recorded bank loads is replay.cpp (needs the private oracle files).
//
//   ninja ga2d_snd_bank_tests && ga2d_snd_bank_tests
#include "bank_builder.h"
#include "sd_fixture.h"

#include "ga2/snd/device_bus.h"
#include "ga2/snd/scream_driver.h"

#include <ga2/spu_device.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <set>

using namespace ga2::snd;
using namespace ga2::snd::scream;
using namespace sdfixture;

namespace
{
    int g_failures = 0;
#define CHECK(cond)                                                                                  \
    do                                                                                               \
    {                                                                                                \
        if (!(cond))                                                                                 \
        {                                                                                            \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);            \
            ++g_failures;                                                                            \
        }                                                                                            \
    } while (0)

    bool throwsUnsupported(const std::function<void()> &f)
    {
        try { f(); } catch (const Unsupported &) { return true; } catch (...) { return false; }
        return false;
    }

    // ---- the arena ---------------------------------------------------------------------------------------------------------
    void testArena()
    {
        IopArena arena(0x100000, 1u << 20);
        CHECK(arena.base() == 0x100000 && arena.size() == (1u << 20));
        const uint32_t a = arena.allocate(100);   // 128
        const uint32_t b = arena.allocate(64);
        const uint32_t c = arena.allocate(1);
        CHECK(a == 0x100000 && b == a + 128 && c == b + 64);
        CHECK(arena.allocationSize(a) == 128 && arena.allocationSize(c) == 64);
        CHECK(arena.allocate(0) == 0);
        // zero-filled hand-out, also after reuse
        arena.write32(b, 0xdeadbeef);
        CHECK(arena.free(b));
        CHECK(!arena.free(b));            // already free
        CHECK(!arena.free(a + 4));        // not an allocation start
        const uint32_t b2 = arena.allocate(64);
        CHECK(b2 == b && arena.read32(b2) == 0);
        // coalescing: free all three, the whole arena is one block again
        CHECK(arena.free(a) && arena.free(b2) && arena.free(c));
        CHECK(arena.largestFree() == (1u << 20) && arena.bytesInUse() == 0);
        // exhaustion
        CHECK(arena.allocate((1u << 20) + 64) == 0);
        const uint32_t whole = arena.allocate(1u << 20);
        CHECK(whole == 0x100000 && arena.allocate(1) == 0 && arena.largestFree() == 0);
        // bounds
        bool threw = false;
        try { (void)arena.read32(0x100000 + (1u << 20)); } catch (const std::out_of_range &) { threw = true; }
        CHECK(threw);
        threw = false;
        try { (void)arena.read32(0xffffc); } catch (const std::out_of_range &) { threw = true; }
        CHECK(threw);
        // a block of memory: load/store round trip
        IopArena a2;
        const uint32_t p = a2.allocate(64);
        SFXBlock blk{};
        blk.DataID = 0x6b6c4253;
        blk.NumSounds = -3;
        a2.store(p, blk);
        const SFXBlock back = a2.load<SFXBlock>(p);
        CHECK(back.DataID == 0x6b6c4253 && back.NumSounds == -3);
    }

    // ---- the sound-RAM allocator -----------------------------------------------------------------------------------------------
    struct Sram
    {
        IopArena arena;
        FakeEe ee;
        SdWorld sd;
        Driver driver{arena, ee, sd.api, {}};
        Sram() { driver.initLoader(); driver.sramInitMalloc(); }
    };

    void testSramBasics()
    {
        Sram s;
        // as the module computes it: [0x5010, 0x5010 + 0x1fb000) in one node (the end overshoots 0x200000 by 16 bytes)
        const auto init = s.driver.sramFreeRanges();
        CHECK(init.size() == 1 && init[0].first == 0x5010 && init[0].second == 0x1fb000);
        // the game's two marks (observed): [0x5010, +0x20180) and [0x1c0000, +0x40000)
        CHECK(s.driver.sramMarkUsed(0x5010, 0x20180) == 0x5010);
        const auto afterFirst = s.driver.sramFreeRanges();
        CHECK(afterFirst.size() == 1 && afterFirst[0].first == 0x25190 && afterFirst[0].second == 0x1fb000 - 0x20180);   // sizes round to 64
        CHECK(s.driver.sramMarkUsed(0x1c0000, 0x40000) == 0x1c0000);
        const auto two = s.driver.sramFreeRanges();
        CHECK(two.size() == 2 && two[0] == std::make_pair(0x25190u, 0x1c0000u - 0x25190u) && two[1].first == 0x200000);
        // the first bank of the recorded streams lands right after the first mark
        CHECK(s.driver.sramMalloc(0x179c0) == 0x25190);
        // best fit: a 64-byte hole is preferred to the big range
        CHECK(s.driver.sramMalloc(0x1000) == 0x25190 + 0x179c0);
        s.driver.sramFree(0x25190, 0x179c0);               // free the first again
        CHECK(s.driver.sramMalloc(0x100) == 0x25190);      // the freed hole is the smallest range that fits
        // failure: nothing fits
        CHECK(s.driver.sramMalloc(0x4000000) == 0);
        CHECK(!s.driver.errors().empty() && s.driver.errors().back().cause == 32);
        // a mark of memory that is not free
        const size_t before = s.driver.errors().size();
        CHECK(s.driver.sramMarkUsed(0x5010, 0x40) == 0);
        CHECK(s.driver.errors().size() == before + 1 && s.driver.errors().back().cause == 35);
        // free of size 0
        s.driver.sramFree(0x30000, 0);
        CHECK(s.driver.errors().back().cause == 93);
    }

    // Randomised operations against a unit bitmap model: the allocator may place and merge as it likes, but the free space it reports must
    // equal the model's, the ranges must be disjoint, and every address it returns must have been free in the model.
    void testSramRandom()
    {
        Sram s;
        constexpr uint32_t kUnit = 64, kFirst = 0x5010, kEnd = 0x5010 + 0x1fb000;   // 0x5010 is not 64-aligned: work in offsets from kFirst
        std::vector<bool> used((kEnd - kFirst) / kUnit, false);
        std::mt19937 rng(7);
        struct Alloc { uint32_t loc, size; };
        std::vector<Alloc> live;
        const auto mark = [&](uint32_t loc, uint32_t size, bool value)
        {
            const uint32_t from = (loc - kFirst) / kUnit, n = (size + kUnit - 1) / kUnit;
            for (uint32_t i = 0; i < n; ++i) used.at(from + i) = value;
        };
        const auto check = [&]()
        {
            std::vector<bool> freeUnits(used.size(), false);
            uint32_t prevEnd = 0;
            bool disjoint = true;
            for (auto &[loc, size] : s.driver.sramFreeRanges())
            {
                if (loc < prevEnd) disjoint = false;
                prevEnd = loc + size;
                for (uint32_t u = loc; u < loc + size; u += kUnit) freeUnits.at((u - kFirst) / kUnit) = true;
            }
            CHECK(disjoint);
            for (size_t i = 0; i < used.size(); ++i)
                if (freeUnits[i] == used[i])
                {
                    std::fprintf(stderr, "sram model: unit %zu is %s in both\n", i, used[i] ? "used and free" : "neither used nor free");
                    CHECK(freeUnits[i] != used[i]);
                    return;
                }
        };
        for (int step = 0; step < 4000; ++step)
        {
            uint32_t pick = rng() % 10;
            // the node table holds 129 free ranges: a free or a mark that needs a 130th loses memory (error 33 / 35), which is the module's
            // limit, not what this test is about
            if (pick >= 5 && s.driver.sramFreeRanges().size() >= 124) pick = 0;
            if (pick < 5 || live.empty())
            {
                const uint32_t size = 1 + rng() % 0x3000;
                const uint32_t loc = s.driver.sramMalloc(size);
                if (loc == 0) continue;
                const uint32_t rounded = (size + 63) & ~63u;
                for (uint32_t u = loc; u < loc + rounded; u += kUnit) CHECK(!used.at((u - kFirst) / kUnit));
                mark(loc, rounded, true);
                live.push_back({loc, rounded});
            }
            else if (pick < 9)
            {
                const size_t i = rng() % live.size();
                s.driver.sramFree(live[i].loc, live[i].size);
                mark(live[i].loc, live[i].size, false);
                live.erase(live.begin() + long(i));
            }
            else
            {
                // mark a random range inside one free range (the original misbehaves when a mark spans two adjacent free nodes that
                // the merge pass has not joined: its front cut underflows; the game never does that)
                const auto ranges = s.driver.sramFreeRanges();
                if (ranges.empty()) continue;
                const auto [rloc, rsize] = ranges[rng() % ranges.size()];
                const uint32_t units = rsize / kUnit;
                if (units < 2) continue;
                const uint32_t first = rng() % units, n = 1 + rng() % std::min<uint32_t>(8, units - first);
                const uint32_t loc = rloc + first * kUnit;
                const auto before = ranges;
                const uint32_t got = s.driver.sramMarkUsed(loc, n * kUnit);
                if (got != loc)
                {
                    std::fprintf(stderr, "mark %x +%x (range %x +%x) -> %x; step %d; ranges:", loc, n * kUnit, rloc, rsize, got, step);
                    for (auto &r : before) std::fprintf(stderr, " (%x,%x)", r.first, r.second);
                    std::fprintf(stderr, "\n");
                }
                CHECK(got == loc);
                mark(loc, n * kUnit, true);
            }
            if (step % 97 == 0) check();
        }
        check();
        // give everything back: the allocations vanish from the model and the allocator agrees
        std::sort(live.begin(), live.end(), [](const Alloc &a, const Alloc &b) { return a.loc < b.loc; });
        for (const auto &a : live)
        {
            if (s.driver.sramFreeRanges().size() >= 127) continue;   // table full: see above
            s.driver.sramFree(a.loc, a.size);
            mark(a.loc, a.size, false);
        }
        check();
    }

    // ---- bank loading ----------------------------------------------------------------------------------------------------------
    struct World
    {
        IopArena arena;
        FakeEe ee;
        SdWorld sd;
        Driver driver;
        // the bank tests stand in for the sound engine with seams (the engine's own tests are in engine_tests.cpp)
        static Driver::Options seamOptions() { Driver::Options o; o.hostEngine = false; return o; }
        explicit World(Driver::Options options = seamOptions()) : driver(arena, ee, sd.api, std::move(options))
        {
            driver.initLoader();
            driver.sramInitMalloc();
            driver.sramMarkUsed(0x5010, 0x20180);
            driver.sramMarkUsed(0x1c0000, 0x40000);
        }
        std::vector<uint8_t> block(IopPtr<SFXBlock> p, uint32_t size) const
        {
            const uint8_t *b = arena.bytes(p.addr, size);
            return std::vector<uint8_t>(b, b + size);
        }
        std::vector<uint8_t> sram(uint32_t at, uint32_t size) const { return std::vector<uint8_t>(sd.bus.ram.begin() + at, sd.bus.ram.begin() + at + size); }
    };

    void testLoadOne()
    {
        World w;
        const auto bank = bankbuilder::build({.sounds = 4, .sampleBlocks = 200, .flags = 0x4, .userData = true});
        w.ee.put(0x1fbfac0, bank.file);
        const IopPtr<SFXBlock> p = w.driver.bankLoadFromEE(0x1fbfac0);
        CHECK(p.addr != 0 && w.driver.errors().empty());
        CHECK(w.driver.blockListHead().addr == p.addr);
        // the block: relocated against the arena address, samples at the first free sound-RAM address after the game's marks
        CHECK(w.block(p, bank.chunk0Size) == bank.expectedBlock(p.addr, 0x25190));
        // the samples are in sound RAM, byte for byte
        CHECK(w.sram(0x25190, uint32_t(bank.samples.size())) == bank.samples);
        // the libsd sequence of the original: release a channel, set the handler, transfer (one piece)
        const auto &calls = w.sd.log;
        CHECK(calls.size() == 3);
        if (calls.size() == 3)
        {
            CHECK(calls[0].kind == 'H' && calls[0].channel == 0 && !calls[0].hasCallback);
            CHECK(calls[1].kind == 'H' && calls[1].channel == 0 && calls[1].hasCallback);
            CHECK(calls[2].kind == 'T' && calls[2].channel == 0 && calls[2].mode == 0 && calls[2].spuAddress == 0x25190 &&
                  calls[2].size == bank.samples.size());
        }
        CHECK(w.driver.transferPieces() == 1);
        // the transfer is done and the channel is free again
        w.sd.log.clear();
        const auto bank2 = bankbuilder::build({.sounds = 2, .sampleBlocks = 64, .seed = 5});
        w.ee.put(0x1c00000, bank2.file);
        const IopPtr<SFXBlock> p2 = w.driver.bankLoadFromEE(0x1c00000);
        CHECK(p2.addr != 0 && p2.addr != p.addr);
        CHECK(w.sd.log.size() == 3 && w.sd.log[0].channel == 0);
        const uint32_t spu2 = 0x25190 + uint32_t(bank.samples.size());
        CHECK(w.block(p2, bank2.chunk0Size) == bank2.expectedBlock(p2.addr, spu2));
        CHECK(w.sram(spu2, uint32_t(bank2.samples.size())) == bank2.samples);
        // the first block now links to the second, and the list is in load order
        CHECK(w.block(p, bank.chunk0Size) == bank.expectedBlock(p.addr, 0x25190, p2.addr));
        CHECK(w.driver.blockLoaded(p) && w.driver.blockLoaded(p2));
        CHECK(!w.driver.blockLoaded({0}) && !w.driver.blockLoaded({0xffffffffu}) && !w.driver.blockLoaded({p2.addr + 4}));
        // RESOLVEBANKS sets bit 1 of every block
        w.driver.resolveBankXREFs();
        CHECK(w.block(p, bank.chunk0Size) == bank.expectedBlock(p.addr, 0x25190, p2.addr, 2));
        CHECK(w.block(p2, bank2.chunk0Size) == bank2.expectedBlock(p2.addr, spu2, 0, 2));
    }

    void testUnloadAndReuse()
    {
        World w;
        std::vector<bankbuilder::Bank> banks;
        std::vector<IopPtr<SFXBlock>> ptrs;
        for (int i = 0; i < 3; ++i)
        {
            banks.push_back(bankbuilder::build({.sounds = 2 + i, .sampleBlocks = 100u + 37u * uint32_t(i), .seed = uint32_t(i + 1)}));
            w.ee.put(0x1000000u + 0x100000u * uint32_t(i), banks.back().file);
            ptrs.push_back(w.driver.bankLoadFromEE(0x1000000u + 0x100000u * uint32_t(i)));
            CHECK(ptrs.back().addr != 0);
        }
        const auto rangesAfterThree = w.driver.sramFreeRanges();
        // unload the middle one: the list skips it, its sound RAM is free
        w.driver.unloadBank(ptrs[1]);
        CHECK(w.driver.errors().empty());
        CHECK(!w.driver.blockLoaded(ptrs[1]) && w.driver.blockLoaded(ptrs[0]) && w.driver.blockLoaded(ptrs[2]));
        const uint32_t spu0 = 0x25190, spu1 = spu0 + uint32_t(banks[0].samples.size());
        CHECK(w.block(ptrs[0], banks[0].chunk0Size) == banks[0].expectedBlock(ptrs[0].addr, spu0, ptrs[2].addr));
        const auto freed = w.driver.sramFreeRanges();
        CHECK(freed != rangesAfterThree);
        // a new bank of the same size reuses the freed sound RAM exactly
        const auto again = bankbuilder::build({.sounds = 2 + 1, .sampleBlocks = 100u + 37u * 1u, .seed = 9});
        w.ee.put(0x3000000, again.file);
        const IopPtr<SFXBlock> p = w.driver.bankLoadFromEE(0x3000000);
        CHECK(p.addr != 0 && w.sram(spu1, uint32_t(again.samples.size())) == again.samples);
        CHECK(w.block(p, again.chunk0Size) == again.expectedBlock(p.addr, spu1));
        // unload everything in list order: the head moves, then the list is empty; sound RAM is back to the two marks
        w.driver.unloadBank(ptrs[0]);
        CHECK(w.driver.blockListHead().addr == ptrs[2].addr);
        w.driver.unloadBank(ptrs[2]);
        w.driver.unloadBank(p);
        CHECK(w.driver.blockListHead().addr == 0 && w.driver.errors().empty());
        const auto empty = w.driver.sramFreeRanges();
        uint32_t sum = 0;
        for (auto &r : empty) sum += r.second;
        CHECK(sum == 0x1fb000 - 0x20180 - 0x40000);
        // unloading a block that is not loaded: error 22, no change
        w.driver.unloadBank(ptrs[1]);
        CHECK(w.driver.errors().size() == 1 && w.driver.errors()[0].cause == 22);
    }

    void testMultiPieceAndLimits()
    {
        // the samples arrive in several pieces when the transfer buffer is limited; the result in sound RAM does not depend on it
        World w({.maxTransferPiece = 4096});
        const auto bank = bankbuilder::build({.sounds = 4, .sampleBlocks = 1000});   // 16000 bytes
        w.ee.put(0x2000000, bank.file);
        const IopPtr<SFXBlock> p = w.driver.bankLoadFromEE(0x2000000);
        CHECK(p.addr != 0);
        CHECK(w.sram(0x25190, uint32_t(bank.samples.size())) == bank.samples);
        CHECK(w.block(p, bank.chunk0Size) == bank.expectedBlock(p.addr, 0x25190));
        CHECK(w.driver.transferPieces() == 4);
        // per piece: set handler (null), set handler (callback), transfer at the piece's offset
        size_t transfers = 0;
        uint32_t offset = 0;
        for (const auto &c : w.sd.log)
            if (c.kind == 'T')
            {
                CHECK(c.spuAddress == 0x25190 + offset);
                offset += c.size;
                ++transfers;
            }
        CHECK(transfers == 4 && offset == bank.samples.size());
        CHECK(w.sd.log.size() == 12);
    }

    void testNoSamples()
    {
        World w;
        const auto bank = bankbuilder::build({.sounds = 3, .sampleBlocks = 0, .flags = 0x0});
        CHECK(bank.chunk1Size == 0);
        w.ee.put(0x1000000, bank.file);
        const IopPtr<SFXBlock> p = w.driver.bankLoadFromEE(0x1000000);
        CHECK(p.addr != 0 && w.sd.log.empty() && w.driver.transferPieces() == 0);
        CHECK(w.block(p, bank.chunk0Size) == bank.expectedBlock(p.addr, 0));
        w.driver.unloadBank(p);                // SRAMAllocSize is 0: nothing is freed
        CHECK(w.driver.errors().empty() && w.driver.blockListHead().addr == 0);
    }

    void testNamesAndUserData()
    {
        World w;
        const auto bank = bankbuilder::build({.sounds = 2, .sampleBlocks = 32, .userData = true, .names = true});
        w.ee.put(0x1000000, bank.file);
        const IopPtr<SFXBlock> p = w.driver.bankLoadFromEE(0x1000000);
        CHECK(p.addr != 0);
        CHECK(w.block(p, bank.chunk0Size) == bank.expectedBlock(p.addr, 0x25190));
    }

    void testFixedSoundRam()
    {
        // a bank without flag 0x4 has its place in sound RAM (VagsInSR as stored); the loader marks it used
        World w;
        const auto bank = bankbuilder::build({.sounds = 2, .sampleBlocks = 64, .flags = 0x0, .fixedSramLoc = 0x100000});
        w.ee.put(0x1000000, bank.file);
        const IopPtr<SFXBlock> p = w.driver.bankLoadFromEE(0x1000000);
        CHECK(p.addr != 0);
        CHECK(w.sram(0x100000, uint32_t(bank.samples.size())) == bank.samples);
        CHECK(w.block(p, bank.chunk0Size) == bank.expectedBlock(p.addr, 0x100000));
        // a second bank at the same place fails (error 27, load error 18, nothing linked)
        w.ee.put(0x2000000, bank.file);
        const size_t before = w.driver.errors().size();
        const IopPtr<SFXBlock> q = w.driver.bankLoadFromEE(0x2000000);
        CHECK(q.addr == 0);
        bool saw27 = false, saw18 = false;
        for (size_t i = before; i < w.driver.errors().size(); ++i)
        {
            saw27 = saw27 || w.driver.errors()[i].cause == 27;
            saw18 = saw18 || w.driver.errors()[i].cause == 18;
        }
        CHECK(saw27 && saw18);
        CHECK(w.driver.blockListHead().addr == p.addr && w.arena.bytesInUse() > 0);
    }

    void testFailures()
    {
        {   // the reference port's behaviour: every high allocation refused (cause 15), reply 0, nothing leaks
            World w({.failHighAllocations = true});
            const auto bank = bankbuilder::build({});
            w.ee.put(0x1000000, bank.file);
            const uint32_t used = w.arena.bytesInUse();
            CHECK(w.driver.bankLoadFromEE(0x1000000).addr == 0);
            CHECK(w.driver.errors().size() == 1 && w.driver.errors()[0].cause == 15 && w.driver.errors()[0].a1 == bank.chunk0Size);
            CHECK(w.driver.lastLoadError() == 258 && w.arena.bytesInUse() == used);
            // through the loader entry: reply 0
            uint8_t arg[4] = {0, 0, 0, 1};   // 0x01000000 little endian
            CHECK(w.driver.loaderMessage(59, arg, 4) == 0);
        }
        {   // not a bank
            World w;
            std::vector<uint8_t> junk(256, 0x55);
            w.ee.put(0x1000000, junk);
            CHECK(w.driver.bankLoadFromEE(0x1000000).addr == 0 && w.driver.errors().size() == 1 && w.driver.errors()[0].cause == 84);
            CHECK(w.driver.lastLoadError() == 263);
        }
        {   // unreadable EE memory
            World w;
            CHECK(w.driver.bankLoadFromEE(0x1000000).addr == 0);
            CHECK(w.driver.errors().size() == 1 && w.driver.errors()[0].cause == 14);
        }
        {   // version 1 banks are rejected, with the memory given back
            World w;
            const auto bank = bankbuilder::build({.version = 1});
            w.ee.put(0x1000000, bank.file);
            const uint32_t used = w.arena.bytesInUse();
            CHECK(w.driver.bankLoadFromEE(0x1000000).addr == 0);
            CHECK(w.driver.errors().size() == 1 && w.driver.errors()[0].cause == 113 && w.arena.bytesInUse() == used);
        }
        {   // truncated sample data: the read of chunk 1 fails (error 14), memory given back
            World w;
            auto bank = bankbuilder::build({.sampleBlocks = 100});
            bank.file.resize(bank.file.size() - 100);
            w.ee.put(0x1000000, bank.file);
            const uint32_t used = w.arena.bytesInUse();
            CHECK(w.driver.bankLoadFromEE(0x1000000).addr == 0);
            CHECK(!w.driver.errors().empty() && w.driver.errors().back().cause == 14 && w.arena.bytesInUse() == used);
            CHECK(w.driver.blockListHead().addr == 0);
        }
        {   // sound RAM exhausted: error 26, then 18, nothing linked, memory given back
            World w;
            const auto bank = bankbuilder::build({.sounds = 1, .sampleBlocks = 100});
            w.ee.put(0x1000000, bank.file);
            CHECK(w.driver.sramMalloc(0x1c0000 - 0x25190 - 0x40) != 0);   // leave 64 bytes below the second mark
            const uint32_t used = w.arena.bytesInUse();
            CHECK(w.driver.bankLoadFromEE(0x1000000).addr == 0);
            bool saw32 = false, saw26 = false, saw18 = false;
            for (const auto &e : w.driver.errors())
            {
                saw32 = saw32 || e.cause == 32;
                saw26 = saw26 || e.cause == 26;
                saw18 = saw18 || e.cause == 18;
            }
            CHECK(saw32 && saw26 && saw18);
            CHECK(w.driver.blockListHead().addr == 0 && w.arena.bytesInUse() == used);
            CHECK(w.driver.lastLoadError() == 259);
        }
        {   // the unreached disc sources throw rather than pretend
            World w;
            uint8_t arg[4] = {0, 0, 0, 0};
            CHECK(throwsUnsupported([&] { (void)w.driver.loaderMessage(2, arg, 4); }));
            CHECK(throwsUnsupported([&] { (void)w.driver.loaderMessage(3, arg, 4); }));
            CHECK(throwsUnsupported([&] { (void)w.driver.loaderMessage(60, arg, 4); }));
            CHECK(w.driver.loaderMessage(1, arg, 4) == 0);
        }
    }

    void testLoaderMessage()
    {
        World w;
        const auto bank = bankbuilder::build({.sounds = 2, .sampleBlocks = 40});
        w.ee.put(0x1fbfac0, bank.file);
        uint8_t arg[4];
        const uint32_t ee = 0x1fbfac0;
        std::memcpy(arg, &ee, 4);
        const uint32_t reply = w.driver.loaderMessage(59, arg, 4);
        CHECK(reply != 0 && reply != 0xffffffffu && reply == w.driver.blockListHead().addr);
    }

    void testUnloadNeedsHandlers()
    {
        World w;
        const auto bank = bankbuilder::build({.sounds = 3, .sampleBlocks = 40});
        w.ee.put(0x1000000, bank.file);
        const IopPtr<SFXBlock> p = w.driver.bankLoadFromEE(0x1000000);
        // with a (future) sound playing and no handler code installed, unloading throws instead of leaving it playing
        w.driver.activeHandlers = 1;
        CHECK(throwsUnsupported([&] { w.driver.unloadBank(p); }));
        w.driver.activeHandlers = 0;
        // the hook gets every sound of the bank, with silence = 1, under the master-tick lock
        std::vector<uint32_t> seen;
        w.driver.stopAllHandlersForSound = [&](IopPtr<SFX> sfx, int32_t silence) { CHECK(silence == 1); seen.push_back(sfx.addr); };
        const uint32_t firstSound = w.arena.load<SFXBlock>(p).FirstSound.addr;
        w.driver.unloadBank(p);
        CHECK(seen.size() == 3 && seen[0] == firstSound && seen[1] == firstSound + 12 && seen[2] == firstSound + 24);
    }

    void testMonitorAndEe()
    {
        World w;
        std::vector<std::pair<uint32_t, int32_t>> events;
        w.driver.bankMonitor = [&](IopPtr<SFXBlock> b, int32_t loaded) { events.emplace_back(b.addr, loaded); };
        const auto bank = bankbuilder::build({.sounds = 1, .sampleBlocks = 8});
        w.ee.put(0x1000000, bank.file);
        const IopPtr<SFXBlock> p = w.driver.bankLoadFromEE(0x1000000);
        w.driver.unloadBank(p);
        CHECK(events.size() == 2 && events[0] == std::make_pair(p.addr, 1) && events[1] == std::make_pair(p.addr, 0));
    }

    // The same load through the real software SPU2: the samples read back through libsd.
    void testRealDevice()
    {
        ga2::spu::Device device;
        DeviceBus bus(device);
        LibSd libsd(bus);
        LibSdApi api(libsd);
        IopArena arena;
        FakeEe ee;
        Driver driver(arena, ee, api);
        driver.initLoader();
        driver.sramInitMalloc();
        const auto bank = bankbuilder::build({.sounds = 3, .sampleBlocks = 300, .seed = 3});
        ee.put(0x1000000, bank.file);
        const IopPtr<SFXBlock> p = driver.bankLoadFromEE(0x1000000);
        CHECK(p.addr != 0 && driver.errors().empty());
        const uint32_t spu = arena.load<SFXBlock>(p).VagsInSR.addr;
        CHECK(spu == 0x5010);   // no marks in this fixture: the start of the free range
        std::vector<uint8_t> back(((bank.samples.size() + 63) & ~63u));
        CHECK(libsd.VoiceTrans(0, 1, back.data(), spu, uint32_t(bank.samples.size())) == int32_t(back.size()));
        CHECK(std::equal(bank.samples.begin(), bank.samples.end(), back.begin()));

        // A bank the size of the biggest in the game (1.44 MB of samples) in ONE transfer through the device: the configuration the
        // game will run (the arena has no 2 MiB limit, so the loader makes a single piece; the reference's pieces were 990,016 bytes).
        const auto big = bankbuilder::build({.sounds = 8, .sampleBlocks = 90000, .seed = 11});
        CHECK(big.samples.size() == 1440000);
        ee.put(0x2000000, big.file);
        const uint32_t piecesBefore = driver.transferPieces();
        const IopPtr<SFXBlock> q = driver.bankLoadFromEE(0x2000000);
        CHECK(q.addr != 0 && driver.errors().empty() && driver.transferPieces() == piecesBefore + 1);
        const uint32_t spuBig = arena.load<SFXBlock>(q).VagsInSR.addr;
        std::vector<uint8_t> bigBack((big.samples.size() + 63) & ~63u);
        CHECK(libsd.VoiceTrans(0, 1, bigBack.data(), spuBig, uint32_t(big.samples.size())) == int32_t(bigBack.size()));
        CHECK(std::equal(big.samples.begin(), big.samples.end(), bigBack.begin()));
        // and the first bank is still intact next to it
        CHECK(libsd.VoiceTrans(0, 1, back.data(), spu, uint32_t(bank.samples.size())) == int32_t(back.size()));
        CHECK(std::equal(bank.samples.begin(), bank.samples.end(), back.begin()));
    }
}

int main()
{
    testArena();
    testSramBasics();
    testSramRandom();
    testLoadOne();
    testUnloadAndReuse();
    testMultiPieceAndLimits();
    testNoSamples();
    testNamesAndUserData();
    testFixedSoundRam();
    testFailures();
    testLoaderMessage();
    testUnloadNeedsHandlers();
    testMonitorAndEe();
    testRealDevice();
    if (g_failures)
    {
        std::fprintf(stderr, "bank_tests: %d failure(s)\n", g_failures);
        return 1;
    }
    std::puts("bank_tests: ok");
    return 0;
}

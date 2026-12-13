#include "ga2gen.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstring>
#include <string_view>
#include <vector>

#include "test_support.h"
#include "ga2_return_references.inc"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kReturnPc = 0x00100200u;
        bool sameRegisters(const R5900Context &a, const R5900Context &b)
        {
            for (unsigned reg = 0; reg < 32; ++reg)
                if (_mm_movemask_epi8(_mm_cmpeq_epi8(a.r[reg], b.r[reg])) != 0xffff)
                    return false;
            return a.pc == b.pc;
        }

        struct DirectedRam
        {
            std::vector<uint8_t> original;
            std::vector<uint8_t> native;
        };

        struct RestoreArena
        {
            uint8_t *saved = ::ga2::g_arena;
            ~RestoreArena() { ::ga2::g_arena = saved; }
        };

        void seedLowGpr(R5900Context &ctx, unsigned reg, uint64_t value)
        {
            ctx.r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(value)),
                                            _mm_srli_si128(ctx.r[reg], 8));
        }

        void checkReferenceReturn(PS2Runtime &runtime, const DirectedReturnLeaf &leaf, DirectedRam &ram)
        {
            // The instructions with an explicit access start with equal RAM as well as equal GPRs.
            constexpr uint32_t base = 0x00010000u;
            constexpr size_t windowSize = 16;
            std::array<uint8_t, 2 * base> originalRam;
            std::array<uint8_t, 2 * base> nativeRam;
            constexpr std::array<uint64_t, 8> seeds{
                0u, 1u, 0x31415926u, 0xffffffffu, 0x80000001u, 31u, 32u, 63u};
            constexpr std::array<uint64_t, 8> scalarValues{
                0u, 1u, 0x7fffffffu, 0x80000000u, 0xffffffffu, 0x100000000ull,
                0x8000000000000000ull, 0xffffffffffffffffull};
            constexpr std::array<uint32_t, 8> scalarWords{
                0u, 0xffffffffu, 0x80000000u, 0x7fffffffu, 0x12345678u, 0xaaaaaaaau, 0x55555555u, 0x1ffu};
            constexpr std::array<uint64_t, 5> eventA0{1u, 2u, 1u, 0x100000001ull, 1u};
            constexpr std::array<uint64_t, 5> eventA1{0xffffu, 0xffffu, 0xfffeu, 0xffffu, 0x10000ffffull};
            const bool event = leaf.access == DirectedLeafAccess::EventWord;
            const bool tail = leaf.access == DirectedLeafAccess::GlobalTail;
            const bool flagWord = leaf.access == DirectedLeafAccess::FlagWord;
            const bool addressStore = leaf.access == DirectedLeafAccess::AddressStore;
            const bool indexedMember = leaf.access == DirectedLeafAccess::IndexedMember;
            const bool indirectMember = leaf.access == DirectedLeafAccess::IndirectMember;
            const bool scalarMemory = leaf.access == DirectedLeafAccess::ScalarMemory || indexedMember || indirectMember;
            const bool absolute = leaf.access == DirectedLeafAccess::AbsoluteMemory || tail || flagWord;
            const bool scalar = scalarMemory || absolute || leaf.access == DirectedLeafAccess::ScalarRegister;
            const size_t sampleCount = scalar ? scalarValues.size() : event ? eventA0.size() : 4u;
            for (size_t index = 0; index < sampleCount; ++index)
            {
                const uint64_t seed = seeds[index];
                R5900Context original{};
                for (unsigned reg = 1; reg < 32; ++reg)
                {
                    const uint64_t hi = 0x9e3779b97f4a7c15ull * (seed + reg);
                    const uint64_t lo = 0x8b9a7e131ffc013dull * (seed ^ reg);
                    original.r[reg] = _mm_set_epi64x(static_cast<int64_t>(hi), static_cast<int64_t>(lo));
                }
                original.r[29] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(0x01ff0000), _mm_srli_si128(original.r[29], 8));
                original.r[31] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(kReturnPc), _mm_srli_si128(original.r[31], 8));
                original.pc = leaf.address;
                uint8_t *originalMemory = nullptr;
                uint8_t *nativeMemory = nullptr;
                size_t memoryStart = 0;
                size_t memoryLength = 0;
                if (scalar)
                {
                    seedLowGpr(original, 4, scalarValues[index]);
                    seedLowGpr(original, 5, seeds[index]);
                }
                if (leaf.access == DirectedLeafAccess::A0Offset || scalarMemory || addressStore)
                {
                    const uint32_t pointer = base + static_cast<uint32_t>(seed & 1u);
                    seedLowGpr(original, 4, (0xa9876543ull << 32) | pointer);
                    const uint32_t address = pointer + static_cast<uint32_t>(leaf.operand);
                    if (scalarMemory)
                    {
                        const uint32_t word = scalarWords[index];
                        // Mix in the word index so storing to a neighboring field is observable.
                        for (size_t off = 0; off < originalRam.size(); off += sizeof(word))
                        {
                            const uint32_t value = word ^ static_cast<uint32_t>((off - (address & ~3u)) & 0x00003ffcu);
                            std::memcpy(originalRam.data() + off, &value, sizeof(value));
                        }
                    }
                    else
                    {
                        const uint32_t word = (seed & 1u) != 0 ? 0x8afedcba : 0x12345678;
                        originalRam.fill(0x5cu);
                        std::memcpy(originalRam.data() + address, &word, sizeof(word));
                    }
                    if (indirectMember)
                    {
                        constexpr uint32_t child = base + 0x180u;
                        std::memcpy(originalRam.data() + address, &child, sizeof(child));
                        std::memcpy(originalRam.data() + child + 8u, &scalarWords[index], sizeof(uint32_t));
                    }
                    nativeRam = originalRam;
                    originalMemory = originalRam.data();
                    nativeMemory = nativeRam.data();
                    memoryLength = originalRam.size();
                }
                else if (event || absolute)
                {
                    if (event)
                    {
                        seedLowGpr(original, 4, eventA0[index]);
                        seedLowGpr(original, 5, eventA1[index]);
                    }
                    originalMemory = ram.original.data();
                    nativeMemory = ram.native.data();
                    memoryStart = static_cast<uint32_t>(leaf.operand) & ~(windowSize - 1u);
                    memoryLength = windowSize;
                    const int fill = int(0x35u + index);
                    std::memset(originalMemory + memoryStart, fill, memoryLength);
                    std::memset(nativeMemory + memoryStart, fill, memoryLength);
                    if (absolute)
                    {
                        // One seed deliberately aliases the outgoing RA save with the source global.
                        if (tail && index == scalarWords.size() - 1u)
                            seedLowGpr(original, 29, static_cast<uint32_t>(leaf.operand) + 16u);
                        const uint32_t aligned = static_cast<uint32_t>(leaf.operand) & ~3u;
                        std::memcpy(originalMemory + aligned, &scalarWords[index], sizeof(uint32_t));
                        std::memcpy(nativeMemory + aligned, &scalarWords[index], sizeof(uint32_t));
                    }
                }
                R5900Context native = original;
                const uint32_t savedRa = static_cast<uint32_t>(_mm_cvtsi128_si32(original.r[29])) - 16u;
                RestoreArena restoreArena;
                ::ga2::g_arena = nativeMemory;

                const uint64_t before = runtime.eeScheduler().eeCycleCount();
                leaf.original(originalMemory, &original, &runtime);
                const uint64_t between = runtime.eeScheduler().eeCycleCount();
                leaf.native(nativeMemory, &native, &runtime);
                const uint64_t after = runtime.eeScheduler().eeCycleCount();
                const bool checkBranchPc = scalar || addressStore;
                const bool matched = sameRegisters(original, native) && original.pc == kReturnPc &&
                                     (!checkBranchPc || (original.branch_pc == native.branch_pc && !original.in_delay_slot && !native.in_delay_slot)) &&
                                     (!tail || (original.branch_pc == native.branch_pc &&
                                                std::memcmp(originalMemory + savedRa, nativeMemory + savedRa, 8) == 0)) &&
                                     between == before && after == between &&
                                     (memoryLength == 0 || std::memcmp(originalMemory + memoryStart,
                                                                      nativeMemory + memoryStart, memoryLength) == 0);
                if (!matched)
                    std::fprintf(stderr, "[directed leaf] %s %s seed %llx differs at %08x\n", GA2_DISC_NAME,
                                 leaf.cluster, static_cast<unsigned long long>(seed), leaf.address);
                GA2T_CHECK(matched);
            }
        }

        void checkTypeInfo(PS2Runtime &runtime, const DirectedReturnLeaf &leaf, DirectedRam &ram)
        {
            // A nonzero upper word passes BEQZ even when the store address wraps to zero.
            constexpr std::array<uint64_t, 4> receivers{0, 0x18000, 0x100000000ull, 0x8765432100018004ull};
            RestoreArena restore;
            for (uint64_t receiver : receivers)
            {
                R5900Context stock{};
                for (unsigned reg = 1; reg < 32; ++reg)
                    stock.r[reg] = _mm_set_epi64x(0x1122334400ll + reg, 0x5566778800ll + reg);
                seedLowGpr(stock, 4, receiver);
                seedLowGpr(stock, 5, 0x0123456787654321ull);
                seedLowGpr(stock, 6, 0xdeadbeef12345678ull);
                seedLowGpr(stock, 31, kReturnPc);
                stock.pc = leaf.address;
                stock.branch_pc = kReturnPc - 8u;
                R5900Context native = stock;
                const uint32_t base = static_cast<uint32_t>(receiver);
                std::memset(ram.original.data() + base, 0x9b, 16);
                std::memset(ram.native.data() + base, 0x9b, 16);
                const auto start = runtime.eeScheduler().eeCycleCount();
                ::ga2::g_arena = ram.original.data();
                leaf.original(ram.original.data(), &stock, &runtime);
                GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == start);
                ::ga2::g_arena = ram.native.data();
                leaf.native(ram.native.data(), &native, &runtime);
                GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == start);
                GA2T_CHECK(sameRegisters(stock, native) && native.pc == kReturnPc);
                GA2T_CHECK(stock.branch_pc == leaf.address && native.branch_pc == stock.branch_pc);
                GA2T_CHECK(!stock.in_delay_slot && !native.in_delay_slot);
                GA2T_CHECK(ram.original == ram.native);
                if (!receiver)
                    GA2T_CHECK(_mm_cvtsi128_si32(native.r[2]) == leaf.operand);
            }
        }

        void checkWordSelection(PS2Runtime &runtime, const DirectedReturnLeaf &leaf, DirectedRam &memory)
        {
            constexpr uint32_t output = 0x00010040u;
            const auto &data = *leaf.selection;
            uint8_t *const originalMemory = memory.original.data();
            uint8_t *const nativeMemory = memory.native.data();
            const auto seedWord = [&](uint32_t address, uint32_t value)
            {
                std::memcpy(originalMemory + address, &value, sizeof(value));
                std::memcpy(nativeMemory + address, &value, sizeof(value));
            };
            for (uint32_t index = 0; index < data.inputs.size(); ++index)
            {
                seedWord(data.jumpTable + 4u*index, leaf.address + 0x28u + 0x10u*index);
                seedWord(data.inputs[index], (index % 2 == 0 ? 0x81230000u : 0x12340000u) + index);
            }

            constexpr std::array<uint64_t, 18> selectors{
                0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0x100000000ull, 0xffffffffffffffffull,
            };
            RestoreArena restoreArena;
            ::ga2::g_arena = nativeMemory;
            for (const uint64_t selector : selectors)
            {
                seedWord(output, 0x55abcdefu);
                R5900Context original{};
                for (unsigned reg = 1; reg < 32; ++reg)
                    original.r[reg] = _mm_set_epi64x(0xdeadbeef00ll + reg, 0x1122334400ll + reg);
                seedLowGpr(original, 4, selector);
                seedLowGpr(original, 5, 0x8765432100000000ull | output);
                seedLowGpr(original, 29, 0x01ff0000u);
                seedLowGpr(original, 31, kReturnPc);
                original.pc = leaf.address;
                R5900Context native = original;
                const auto before = runtime.eeScheduler().eeCycleCount();
                leaf.original(originalMemory, &original, &runtime);
                if (original.pc == data.returnEntry)
                    data.resume(originalMemory, &original, &runtime);
                const auto between = runtime.eeScheduler().eeCycleCount();
                leaf.native(nativeMemory, &native, &runtime);
                const auto after = runtime.eeScheduler().eeCycleCount();
                GA2T_CHECK(sameRegisters(original, native) && original.pc == kReturnPc);
                GA2T_CHECK(original.branch_pc == native.branch_pc && !original.in_delay_slot && !native.in_delay_slot);
                GA2T_CHECK(before == between && between == after);
                GA2T_CHECK(std::memcmp(originalMemory + output - 4, nativeMemory + output - 4, 12) == 0);
            }
        }

        void checkVuCosSin(PS2Runtime &runtime, const DirectedReturnLeaf &leaf, DirectedRam &memory)
        {
            constexpr std::array<float, 4> coefficients{-0.0001984f, 0.0083333f, -0.166667f, 0.0000027f};
            constexpr std::array<float, 7> values{0.0f, -0.0f, 0.03125f, -0.75f, 0.5f, 1.25f, -1.5f};
            constexpr std::array<uint64_t, 4> signs{0u, 1u, 0x100000000ull, 0x8000000000000000ull};
            constexpr size_t vuStart = offsetof(R5900Context, vu0_vf);
            constexpr size_t vuLength = offsetof(R5900Context, cop0_index) - vuStart;
            const uint32_t coefficientAddress = static_cast<uint32_t>(leaf.operand);
            uint8_t *const originalRam = memory.original.data();
            uint8_t *const nativeRam = memory.native.data();
            std::memcpy(originalRam + coefficientAddress, coefficients.data(), sizeof(coefficients));
            std::memcpy(nativeRam + coefficientAddress, coefficients.data(), sizeof(coefficients));
            RestoreArena restoreArena;
            ::ga2::g_arena = nativeRam;
            for (const float t : values)
            {
                for (const uint64_t sign : signs)
                {
                    R5900Context original{};
                    original.pc = leaf.address;
                    for (unsigned reg = 1; reg < 32; ++reg)
                        original.r[reg] = _mm_set_epi64x(0x1234567812340000ll + reg, 0x1122334400ll + reg);
                    for (unsigned reg = 1; reg < 32; ++reg)
                    {
                        const float value = static_cast<float>(reg);
                        original.vu0_vf[reg] = _mm_set_ps(-value, value + 2.0f, value + 1.5f, value);
                    }
                    original.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    original.vu0_vf[6] = _mm_set_ps(11.0f, 13.0f, 17.0f, t);
                    original.vu0_q = 3.0f;
                    original.vu0_status = 0x13u;
                    original.vu0_mac_flags = 0x0badu;
                    original.vu0_clip_flags = 0x12345u;
                    seedLowGpr(original, 7, sign);
                    seedLowGpr(original, 29, 0x01ff0000u);
                    seedLowGpr(original, 31, kReturnPc);
                    R5900Context native;
                    std::memcpy(&native, &original, sizeof(original));

                    const uint64_t before = runtime.eeScheduler().eeCycleCount();
                    leaf.original(originalRam, &original, &runtime);
                    const uint64_t between = runtime.eeScheduler().eeCycleCount();
                    leaf.native(nativeRam, &native, &runtime);
                    const uint64_t after = runtime.eeScheduler().eeCycleCount();
                    const auto *const originalVu = reinterpret_cast<const uint8_t *>(&original) + vuStart;
                    const auto *const nativeVu = reinterpret_cast<const uint8_t *>(&native) + vuStart;
                    const bool equal = sameRegisters(original, native) && original.pc == kReturnPc &&
                                       original.branch_pc == native.branch_pc && !original.in_delay_slot && !native.in_delay_slot &&
                                       std::memcmp(originalVu, nativeVu, vuLength) == 0 &&
                                       before == between && between == after;
                    if (!equal)
                        std::fprintf(stderr, "[directed VU] %s %s t=%g sign=%llx differs\n", GA2_DISC_NAME,
                                     leaf.cluster, static_cast<double>(t), static_cast<unsigned long long>(sign));
                    GA2T_CHECK(equal);
                }
            }
        }

        void checkCallerUnlock(PS2Runtime &runtime, const DirectedReturnLeaf &leaf, DirectedRam &ram)
        {
            constexpr uint32_t object = 0x00018000u;
            constexpr uint32_t neighbor = object + 0x200u;
            constexpr uint32_t startAddress = object - 4u;
            constexpr size_t bytes = 0x504u;
            constexpr std::array<uint32_t, 5> kWords{0u, 2u, 0x80000100u, 0x7fffffffu, 0xffffffffu};
            constexpr std::array<uint32_t, 5> kFloats{0u, 0x80000000u, 0x7fc01234u, 0xbf800000u, 0x3e800000u};
            constexpr std::array<uint64_t, 5> kEnables{0u, 1u, 0x100000000ull, 0xffffffffffffffffull, 0u};
            constexpr std::array<uint32_t, 5> kIndexes{0u, 1u, 0x40000002u, 0xffffffffu, 0x80000003u};
            const std::string_view cluster = leaf.cluster;
            const uint32_t absolute = static_cast<uint32_t>(leaf.operand);
            const auto seedWord = [&](uint32_t address, uint32_t word) {
                std::memcpy(ram.original.data() + address, &word, sizeof(word));
            };
            RestoreArena restoreArena;
            ::ga2::g_arena = ram.native.data();
            for (size_t sample = 0; sample < kWords.size(); ++sample)
            {
                std::memset(ram.original.data() + startAddress, 0x57, bytes);
                if (absolute != 0u)
                    seedWord(absolute, 0x4fccfea1u);
                if (cluster == "C00499")
                {
                    seedWord(object, neighbor);
                    seedWord(neighbor + 0xcu, kWords[sample]);
                }
                if (cluster == "C00827")
                {
                    seedWord(object, sample == 0u ? 0u : neighbor);
                    seedWord(neighbor, kWords[sample]);
                    seedWord(neighbor + 8u, sample < 3u ? 5u : 4u);
                }
                if (cluster == "C01497")
                {
                    const uint32_t index = sample == 0u ? 0xffffffefu : static_cast<uint32_t>(sample);
                    seedWord(object + 0xa4u, index);
                    seedWord(object + 0x194u, index);
                    seedWord(object + 0x54u + static_cast<uint32_t>(sample) * 4u, kWords[sample]);
                }
                if (cluster == "C03252")
                    seedWord(object + (kIndexes[sample] << 2), kWords[sample]);
                if (cluster == "C03319")
                    seedWord(object, kWords[sample]);
                if (cluster == "C05999")
                {
                    const uint32_t next = sample == 1u || sample == 3u ? 0u : neighbor;
                    const uint32_t prev = sample < 2u ? 0u : sample == 4u ? object + 4u : neighbor + 0x40u;
                    seedWord(object, next);
                    seedWord(object + 4u, prev);
                }

                std::memcpy(ram.native.data() + startAddress, ram.original.data() + startAddress, bytes);
                if (absolute != 0u)
                    std::memcpy(ram.native.data() + absolute, ram.original.data() + absolute, sizeof(uint32_t));
                R5900Context stock{};
                for (unsigned reg = 1; reg < 32; ++reg)
                    stock.r[reg] = _mm_set_epi64x(0x4ba91319672500ll + reg, 0x4f4f4f4f88000000ll + reg);
                seedLowGpr(stock, 4, 0x0123456700000000ull | object);
                seedLowGpr(stock, 5, cluster == "C03252" ? kIndexes[sample] : kEnables[sample]);
                seedLowGpr(stock, 29, 0x01fee000u);
                seedLowGpr(stock, 31, kReturnPc);
                stock.pc = leaf.address;
                stock.branch_pc = 0x001001f8u;
                stock.f[12] = std::bit_cast<float>(kFloats[sample]);
                R5900Context native = stock;
                const uint64_t start = runtime.eeScheduler().eeCycleCount();
                leaf.original(ram.original.data(), &stock, &runtime);
                leaf.native(ram.native.data(), &native, &runtime);
                const bool equal = sameRegisters(stock, native) && stock.pc == kReturnPc &&
                                   stock.branch_pc == native.branch_pc && stock.in_delay_slot == native.in_delay_slot &&
                                   runtime.eeScheduler().eeCycleCount() == start &&
                                   std::memcmp(ram.original.data() + startAddress, ram.native.data() + startAddress, bytes) == 0 &&
                                   (absolute == 0u || std::memcmp(ram.original.data() + absolute,
                                                                 ram.native.data() + absolute, sizeof(uint32_t)) == 0);
                if (!equal)
                    std::fprintf(stderr, "[directed frontier] %s %s sample %zu differs\n", GA2_DISC_NAME, leaf.cluster, sample);
                GA2T_CHECK(equal);
            }
        }

        struct TimedClearPoint
        {
            R5900Context ctx;
            uint64_t cycles;
        };

        std::vector<TimedClearPoint> *g_clearPoints = nullptr;
        bool captureTimedClear(PS2Runtime &runtime, R5900Context *ctx)
        {
            g_clearPoints->push_back({*ctx, runtime.eeScheduler().eeCycleCount()});
            return true;
        }

        void checkTimedClear(const DirectedReturnLeaf &leaf, DirectedRam &ram)
        {
            constexpr uint32_t base = 0x00018000u;
            constexpr size_t bytes = 32u;
            constexpr std::array<uint64_t, 5> counts{0u, 1u, 4u, 0x100000002ull, 0xffffffff00000001ull};
            constexpr std::array<uint32_t, 5> cleared{0u, 1u, 4u, 2u, 0u};
            RestoreArena restoreArena;
            for (size_t sample = 0; sample < counts.size(); ++sample)
            {
                PS2Runtime stockRuntime, nativeRuntime;
                std::memset(ram.original.data() + base, 0x57, bytes);
                std::memset(ram.native.data() + base, 0x57, bytes);
                R5900Context stock{};
                for (unsigned reg = 1; reg < 32; ++reg)
                    stock.r[reg] = _mm_set_epi64x(0x7ba91319672500ll + reg, 0x6f4f4f4f88000000ll + reg);
                seedLowGpr(stock, 5, 0x1234567800000000ull | base);
                seedLowGpr(stock, 6, counts[sample]);
                seedLowGpr(stock, 29, 0x01fee000u);
                seedLowGpr(stock, 31, kReturnPc);
                stock.pc = leaf.address;
                stock.branch_pc = 0x001001f8u;
                R5900Context native = stock;
                stockRuntime.eeScheduler().reset(ram.original.data(), stock);
                nativeRuntime.eeScheduler().reset(ram.native.data(), native);
                stockRuntime.eeScheduler().requestStop();
                nativeRuntime.eeScheduler().requestStop();

                std::vector<TimedClearPoint> stockPoints, nativePoints;
                for (size_t pass = 0; pass < 5u && stock.pc != kReturnPc; ++pass)
                {
                    leaf.original(ram.original.data(), &stock, &stockRuntime);
                    if (stock.pc != kReturnPc)
                        stockPoints.push_back({stock, stockRuntime.eeScheduler().eeCycleCount()});
                }
                auto previous = ::ga2::abi::g_checkpointService;
                g_clearPoints = &nativePoints;
                ::ga2::abi::g_checkpointService = &captureTimedClear;
                leaf.native(ram.native.data(), &native, &nativeRuntime);
                ::ga2::abi::g_checkpointService = previous;
                g_clearPoints = nullptr;

                const uint32_t edges = cleared[sample] == 0u ? 0u : cleared[sample] - 1u;
                GA2T_CHECK(stockPoints.size() == edges && nativePoints.size() == edges);
                for (size_t edge = 0; edge < std::min(stockPoints.size(), nativePoints.size()); ++edge)
                {
                    const auto &left = stockPoints[edge];
                    const auto &right = nativePoints[edge];
                    GA2T_CHECK(sameRegisters(left.ctx, right.ctx) && left.ctx.pc == leaf.address + 8u);
                    GA2T_CHECK(left.ctx.branch_pc == leaf.address + 0x1cu &&
                               left.ctx.branch_pc == right.ctx.branch_pc && !right.ctx.in_delay_slot);
                    GA2T_CHECK(left.cycles == (edge + 1u) * 32u && left.cycles == right.cycles);
                }
                GA2T_CHECK(sameRegisters(stock, native) && stock.pc == kReturnPc && stock.branch_pc == native.branch_pc);
                GA2T_CHECK(stockRuntime.eeScheduler().eeCycleCount() == 32u * edges &&
                           nativeRuntime.eeScheduler().eeCycleCount() == 32u * edges);
                GA2T_CHECK(std::memcmp(ram.original.data() + base, ram.native.data() + base, bytes) == 0);
                for (size_t i = 0; i < bytes; ++i)
                    GA2T_CHECK(ram.native[base + i] == (i < cleared[sample] * 4u ? 0u : 0x57u));
            }
        }

        int runDirectedReturnLeaves()
        {
            const int before = ::ga2test::counters().failures;
            PS2Runtime runtime;
            DirectedRam ram;
            if (std::any_of(std::begin(directedReturnLeaves), std::end(directedReturnLeaves),
                            [](const auto &leaf) {
                                return leaf.access == DirectedLeafAccess::TypeInfo ||
                                       leaf.access == DirectedLeafAccess::EventWord ||
                                       leaf.access == DirectedLeafAccess::AbsoluteMemory ||
                                       leaf.access == DirectedLeafAccess::GlobalTail ||
                                       leaf.access == DirectedLeafAccess::FlagWord ||
                                       leaf.access == DirectedLeafAccess::VuCosSin ||
                                       leaf.access == DirectedLeafAccess::CallerUnlock ||
                                       leaf.access == DirectedLeafAccess::TimedClear || leaf.selection;
                            }))
            {
                ram.original.resize(PS2_RAM_SIZE);
                ram.native.resize(PS2_RAM_SIZE);
            }
            for (const auto &leaf : directedReturnLeaves)
            {
                if (leaf.access == DirectedLeafAccess::TypeInfo)
                    checkTypeInfo(runtime, leaf, ram);
                else if (leaf.selection)
                    checkWordSelection(runtime, leaf, ram);
                else if (leaf.access == DirectedLeafAccess::VuCosSin)
                    checkVuCosSin(runtime, leaf, ram);
                else if (leaf.access == DirectedLeafAccess::CallerUnlock)
                    checkCallerUnlock(runtime, leaf, ram);
                else if (leaf.access == DirectedLeafAccess::TimedClear)
                    checkTimedClear(leaf, ram);
                else
                    checkReferenceReturn(runtime, leaf, ram);
            }
            GA2T_CHECK(ram.original == ram.native);
            const int failures = ::ga2test::counters().failures - before;
            std::fprintf(stderr, "[directed leaf] %s: %zu entries, %d failures\n", GA2_DISC_NAME,
                         sizeof(directedReturnLeaves) / sizeof(directedReturnLeaves[0]), failures);
            return failures;
        }
        GA2T_REGISTER(runDirectedReturnLeaves);
    }
}
GA2_END_DISC_NS

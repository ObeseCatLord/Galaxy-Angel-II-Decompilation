// C06404 (insert count copies of a plain record into a vector of 0x20 byte records, 0x24 on eigou-1) called from C++ with typed
// arguments (context registers holding garbage) against the guest-entry run on the same state: same memory (vector, heap,
// dead stack) and the C++ call leaves the caller's guest state as it was. Each step of a sequence runs both from the same
// snapshot and the sequence continues from the guest run, so the vector's buffer always belongs to the seeded default heap
// (the reallocation branch allocates and frees through C00022 / C00024). The element order is checked against an
// independent model (std::vector insert).
#include "w_d1_support.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t36_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace d1;
    using ::ga2::gptr;

    namespace
    {
        constexpr bool kExtended = GA2_DISC_IS(EIGOU_1);
        constexpr uint32_t kStride = kExtended ? 0x24u : 0x20u;
        constexpr uint32_t kEntry = kAddr_C06404, kJr = kEntry + (kExtended ? 0x374u : 0x314u);
        constexpr uint32_t kSelf = 0x00900000u, kValueSlot = 0x00920000u, kBlock = 0x00a00000u;

        struct Op
        {
            unsigned position; // element index (clamped to the size)
            uint32_t count;
            bool upper;        // set bit 32 of the count register
            int alias;         // 0: external value, 1: the first element, 2: the last element
        };

        using Record = std::vector<uint32_t>;
        Record readRecord(uint32_t address)
        {
            Record r(kStride / 4u);
            std::memcpy(r.data(), ::ga2test::mem(address), kStride);
            return r;
        }
    }

    int runD1HeapInsertTests()
    {
        const int before = ::ga2test::counters().failures;
        const Op ops[] = {{0, 3, false, 0}, {1, 1, false, 0}, {0, 5, false, 1}, {2, 2, false, 2}, {99, 4, false, 0},
                          {3, 0, false, 0}, {0, 1, false, 2}, {4, 2, true, 0},  {9, 1, false, 1}, {99, 2, false, 0},
                          {5, 3, false, 2}, {1, 4, true, 1},  {0, 1, false, 0}, {12, 7, false, 0}, {6, 1, false, 1}};
        // two sequences: the second starts with spare capacity already present (a single large first insert)
        for (int variant = 0; variant < 2; ++variant)
        {
            Rig rig;
            t36test::seedHeap(kData_Heap_Default, kBlock, 0x10000u);
            t36test::put32(kSelf + 4u, 0u);
            t36test::put32(kSelf + 8u, 0u);
            t36test::put32(kSelf + 0xcu, 0u);
            std::vector<Record> model;
            unsigned step = 0;
            for (Op op : ops)
            {
                ++step;
                if (variant == 1 && step == 1)
                    op = {0, 20, false, 0};
                const unsigned index = op.position < model.size() ? op.position : static_cast<unsigned>(model.size());
                const uint32_t begin = t40::rd(kSelf + 4u);
                const uint32_t position = begin + index * kStride;
                Record value(kStride / 4u);
                uint32_t valueAddress = kValueSlot;
                if (op.alias != 0 && !model.empty())
                    valueAddress = begin + (op.alias == 1 ? 0u : static_cast<uint32_t>(model.size() - 1u)) * kStride;
                else
                {
                    for (uint32_t w = 0; w < value.size(); ++w)
                        value[w] = 0x10000u * step + w * 0x111u + 5u;
                    std::memcpy(::ga2test::mem(kValueSlot), value.data(), kStride);
                }
                value = readRecord(valueAddress);
                const uint64_t count = op.count | (op.upper ? 0x100000000ull : 0ull);

                rig.snapshot();
                const auto none = [] {};
                const auto args = [&] {
                    rig.f.set(4u, kSelf);
                    rig.f.set(5u, position);
                    rig.f.set(6u, count);
                    rig.f.set(7u, valueAddress);
                };
                const auto call = [&] {
                    C06404(gptr<void>(kSelf), gptr<void>(position), count, gptr<const void>(valueAddress));
                    return 0ull;
                };
                const Run n = rig.drive(false, kEntry, kJr, false, none, args, call);
                const Run g = rig.drive(true, kEntry, kJr, false, none, args, call);
                GA2T_CHECK(n.arena == g.arena);

                // the model, against the guest run's final memory (what the sequence continues from)
                model.insert(model.begin() + index, op.count, value);
                const uint32_t nowBegin = t40::rd(kSelf + 4u);
                GA2T_CHECK(t40::rd(kSelf + 8u) == nowBegin + model.size() * kStride);
                GA2T_CHECK(t40::rd(kSelf + 0xcu) >= t40::rd(kSelf + 8u));
                bool ok = true;
                for (size_t i = 0; i < model.size(); ++i)
                    ok = ok && readRecord(nowBegin + static_cast<uint32_t>(i) * kStride) == model[i];
                GA2T_CHECK(ok);
                if (!model.empty())
                    GA2T_CHECK(nowBegin >= kBlock && nowBegin < kBlock + 0x10000u);
            }
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runD1HeapInsertTests);
}
GA2_END_DISC_NS

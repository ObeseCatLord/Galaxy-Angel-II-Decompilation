// t167: art-free test of the ChapFlowData vector fill insert (C06545). The expected contents are the plain meaning of
// vector::insert(position, count, value), checked record by record with the three sub-vectors.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t167.h"
#include "w_t57_env.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using namespace t57env;

        uint32_t get167(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        void set167(uint32_t at, uint32_t v) { std::memcpy(mem(at), &v, 4); }

        struct Model
        {
            uint32_t word0, word1;
            std::array<std::vector<uint32_t>, 3> subs; // the first word of each 0x24 byte element; the others follow from it
        };

        Model model167(uint32_t seed)
        {
            Model m{seed, seed * 3u + 1u, {}};
            for (uint32_t s = 0; s < 3u; ++s)
                for (uint32_t i = 0; i < (seed + s) % 3u; ++i)
                    m.subs[s].push_back(seed * 0x100u + s * 0x10u + i);
            return m;
        }

        void write167(uint32_t at, const Model &m)
        {
            set167(at, m.word0);
            set167(at + 4u, m.word1);
            for (uint32_t s = 0; s < 3u; ++s)
            {
                const uint32_t vector = at + 8u + 0x10u * s;
                const uint32_t bytes = static_cast<uint32_t>(m.subs[s].size()) * 0x24u;
                const uint32_t block = bytes ? allocate57(bytes).addr : 0u;
                for (size_t i = 0; i < m.subs[s].size(); ++i)
                    for (uint32_t w = 0; w < 9u; ++w)
                        set167(block + static_cast<uint32_t>(i) * 0x24u + 4u * w, m.subs[s][i] + w * 0x01000000u);
                set167(vector + 4u, block);
                set167(vector + 8u, block + bytes);
                set167(vector + 0xcu, block + bytes);
            }
        }

        void check167(uint32_t at, const Model &m, std::vector<uint32_t> &blocks)
        {
            GA2T_CHECK(get167(at) == m.word0 && get167(at + 4u) == m.word1);
            for (uint32_t s = 0; s < 3u; ++s)
            {
                const uint32_t vector = at + 8u + 0x10u * s;
                const uint32_t begin = get167(vector + 4u), end = get167(vector + 8u);
                GA2T_CHECK(end - begin == m.subs[s].size() * 0x24u);
                if (end - begin != m.subs[s].size() * 0x24u)
                    continue;
                for (size_t i = 0; i < m.subs[s].size(); ++i)
                    for (uint32_t w = 0; w < 9u; ++w)
                        GA2T_CHECK(get167(begin + static_cast<uint32_t>(i) * 0x24u + 4u * w) == m.subs[s][i] + w * 0x01000000u);
                if (begin != 0u)
                {
                    for (const uint32_t other : blocks) // every record owns its storage
                        GA2T_CHECK(other != begin);
                    blocks.push_back(begin);
                }
            }
        }

        constexpr uint32_t kVector167 = 0x00700000u;

        void insertCase(uint32_t size, uint32_t capacity, uint32_t position, uint64_t count)
        {
            Env57 env;
            for (const uint32_t label : {kData_Ptr_ChapFlowTempTag_t167, kData_Ptr_ChapFlowTag_t167})
                set167(label, 0u);
            std::memset(mem(kVector167), 0, 0x20);
            const uint32_t block = capacity ? allocate57(capacity * 0x38u).addr : 0u;
            std::vector<Model> want;
            for (uint32_t i = 0; i < size; ++i)
            {
                want.push_back(model167(i + 1u));
                write167(block + i * 0x38u, want.back());
            }
            set167(kVector167 + 4u, block);
            set167(kVector167 + 8u, block + size * 0x38u);
            set167(kVector167 + 0xcu, block + capacity * 0x38u);
            const Model value = model167(0x41u); // sub-vectors of 2, 0 and 1 elements
            const uint32_t valueAt = 0x00710000u;
            write167(valueAt, value);
            const std::vector<uint8_t> valueImage = snapshot57(valueAt, 0x38u);
            // the frame: the destroy loops leave the last destroyed record's first sub-vector begin at +0x60, and the last
            // record address handed to a helper stays at +0x90
            const uint32_t frame = kStack57 - 0xf0u;
            std::memset(mem(frame), 0xee, 0xf0u);
            const uint32_t lastOldSub = size ? get167(block + (size - 1u) * 0x38u + 0xcu) : 0u;

            Game_ChapFlowVectorInsertFill_C06545(gptr<void>(kVector167),
                                                 static_cast<uint64_t>(block + position * 0x38u), count,
                                                 gptr<const void>(valueAt));
            GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
            GA2T_CHECK(snapshot57(valueAt, 0x38u) == valueImage);

            const uint32_t added = static_cast<uint32_t>(count);
            want.insert(want.begin() + position, added, value);
            const uint32_t begin = get167(kVector167 + 4u), end = get167(kVector167 + 8u), cap = get167(kVector167 + 0xcu);
            GA2T_CHECK(end - begin == want.size() * 0x38u);
            const uint32_t spare = capacity - size;
            const uint32_t oldEndAddress = block + size * 0x38u;
            if (count == 0u || count <= spare)
            {
                GA2T_CHECK(begin == block && cap == block + capacity * 0x38u);
                if (count != 0u)
                {
                    const uint32_t after = size - position;
                    GA2T_CHECK(get167(frame + 0x90u) ==
                               (added < after ? oldEndAddress : oldEndAddress + (added - after) * 0x38u));
                }
                else
                    GA2T_CHECK(get167(frame + 0x90u) == 0xeeeeeeeeu);
            }
            else
            {
                const uint32_t grow = count > size ? added : size;
                GA2T_CHECK(begin != block || block == 0u);
                GA2T_CHECK(cap - begin == (size + grow) * 0x38u);
                GA2T_CHECK(get167(frame + 0x90u) == block);
                if (size != 0u)
                    GA2T_CHECK(get167(frame + 0x60u) == lastOldSub);
            }
            if (end - begin != want.size() * 0x38u)
                return;
            std::vector<uint32_t> blocks;
            for (size_t i = 0; i < want.size(); ++i)
                check167(begin + static_cast<uint32_t>(i) * 0x38u, want[i], blocks);
        }
    }

    int runW167ChapFlowInsert()
    {
        const int before = ::ga2test::counters().failures;
        insertCase(3u, 3u, 1u, 0u);                     // nothing to do
        insertCase(0u, 0u, 0u, 2u);                     // first allocation
        insertCase(3u, 3u, 1u, 1u);                     // full: grows by the size
        insertCase(2u, 2u, 2u, 5u);                     // full: grows by the count
        insertCase(2u, 3u, 0u, 0x100000000ull);         // count is a 64 bit value: nonzero, low word zero
        insertCase(4u, 6u, 1u, 1u);                     // room, fewer inserted than follow
        insertCase(4u, 8u, 0u, 2u);
        insertCase(4u, 7u, 3u, 3u);                     // room, more inserted than follow
        insertCase(3u, 4u, 3u, 1u);                     // room, at the end
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW167ChapFlowInsert);
}
GA2_END_DISC_NS

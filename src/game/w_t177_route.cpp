// Wave t177, game: the cheapest route between two nodes of the map graph, with a cache of the routes found before.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint32_t read177(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    int32_t readS177(uint32_t address) { return ::ga2::load<int32_t>(address); }
    float readF177(uint32_t address) { return ::ga2::load<float>(address); }
    void write177(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }
    void writeF177(uint32_t address, float value) { ::ga2::store<float>(address, value); }

    // The work block (0x1c04 bytes): the heap count at +0, heap entries {node, f32 key} of 8 bytes from +4, the heap index
    // of each of 256 nodes from +0x804, and 16 bytes per node from +0xc04: cost, number of hops, closed mark, previous node.
    struct Block177
    {
        uint32_t base;
        uint32_t count() const { return base; }
        uint32_t entry(int32_t i) const { return base + 4u + static_cast<uint32_t>(i) * 8u; }
        uint32_t key(int32_t i) const { return base + 8u + static_cast<uint32_t>(i) * 8u; }
        uint32_t index(int32_t node) const { return base + 0x804u + static_cast<uint32_t>(node) * 4u; }
        uint32_t cost(int32_t node) const { return base + 0xc04u + static_cast<uint32_t>(node) * 16u; }
        uint32_t hops(int32_t node) const { return base + 0xc08u + static_cast<uint32_t>(node) * 16u; }
        uint32_t closed(int32_t node) const { return base + 0xc0cu + static_cast<uint32_t>(node) * 16u; }
        uint32_t previous(int32_t node) const { return base + 0xc10u + static_cast<uint32_t>(node) * 16u; }

        // exchanges two heap entries and records where their nodes now are (`first` is loaded and written first)
        void exchange(int32_t first, int32_t second) const
        {
            const uint64_t a = ::ga2::load<uint64_t>(entry(first));
            const uint64_t b = ::ga2::load<uint64_t>(entry(second));
            ::ga2::store<uint64_t>(entry(first), b);
            ::ga2::store<uint64_t>(entry(second), a);
            write177(index(readS177(entry(first))), static_cast<uint32_t>(first));
            write177(index(readS177(entry(second))), static_cast<uint32_t>(second));
        }

        void siftUp(int32_t at) const
        {
            while (at > 0)
            {
                const int32_t parent = (at - 1) / 2;
                if (!(readF177(key(at)) < readF177(key(parent))))
                    return;
                exchange(parent, at);
                at = parent;
            }
        }

        // appends {node, value} and moves it up
        void push(int32_t node, float value) const
        {
            const int32_t at = readS177(count());
            write177(entry(at), static_cast<uint32_t>(node));
            writeF177(cost(node), value);
            write177(index(node), static_cast<uint32_t>(at));
            writeF177(key(at), value);
            write177(count(), static_cast<uint32_t>(at) + 1u);
            siftUp(at);
        }

        // takes the root away: the last entry moves to the root (its recorded index changes only if it then moves) and down
        int32_t pop() const
        {
            const int32_t node = readS177(entry(0));
            write177(index(node), 0xffffffffu);
            const int32_t last = static_cast<int32_t>(read177(count()) - 1u);
            write177(count(), static_cast<uint32_t>(last));
            ::ga2::store<uint64_t>(entry(0), ::ga2::load<uint64_t>(entry(last)));
            int32_t at = 0, child = 2;
            while (child < readS177(count()))
            {
                if (readF177(key(child - 1)) < readF177(key(child)))
                    --child;
                if (!(readF177(key(child)) < readF177(key(at))))
                    return node;
                exchange(child, at);
                at = child;
                child = at * 2 + 2;
            }
            if (child == readS177(count()))
            {
                --child;
                if (readF177(key(child)) < readF177(key(at)))
                    exchange(child, at);
            }
            return node;
        }
    };
}

// orig zettai 0x001f2120, mugen-1 0x0020b548, mugen-2 0x001f3bd8, eigou-1 0x00217b70, eigou-2 0x0020c2a8; cluster C03892
// descriptive name: the route from node `start` to node `goal`, written to `out` (64 node numbers, then at +0x100 the number
// of nodes, -1 when there is none). A route found before is copied from the map at self +0x1640 (C03882). Otherwise a
// cheapest-path search over the nodes (self +0x1614 .. +0x1618, 0x60 bytes each: type at +0x24, number of links at +0x2c,
// linked node pointers from +0x30 with the link costs from +0x44, the node's number at +0x20) with a binary heap; a linked
// node of type 4 is closed at once and never expanded. The result is added to the map (C03883). Returns the word at
// out +0x100. Frame 0xd0.
int32_t Game_FindRouteCached_C03892(gptr<void> self, uint32_t start, uint32_t goal, gptr<void> out)
{
    ::ga2::GuestFrame frame(0xd0u);
    w114::save(frame, 0x80, w114::kS0);
    w114::save(frame, 0x88, w114::kS1);
    w114::save(frame, 0x90, w114::kS2);
    w114::save(frame, 0x98, w114::kS3);
    w114::save(frame, 0xa0, w114::kS4);
    w114::save(frame, 0xa8, w114::kS5);
    w114::save(frame, 0xb0, 22u);
    w114::save(frame, 0xb8, 23u);
    w114::save(frame, 0xc0, 30u);
    w114::save(frame, 0xc8, w114::kRa);
    const uint32_t object = self.addr, path = out.addr;

    const gptr<void> cached = Game_FindIntMapPayload_C03882(gptr<void>(read177(object + 0x1640u)), start, goal);
    if (cached.addr != 0u)
    {
        uint32_t from = cached.addr, to = path;
        for (uint32_t block = 0u; block < 8u; ++block, from += 32u, to += 32u)
        {
            uint64_t words[4];
            for (uint32_t i = 0; i < 4u; ++i)
                words[i] = ::ga2::load<uint64_t>(from + i * 8u);
            for (uint32_t i = 0; i < 4u; ++i)
                ::ga2::store<uint64_t>(to + i * 8u, words[i]);
        }
        write177(to, read177(from));
        return readS177(path + 0x100u);
    }

    const Block177 work{C00063(0x1c04u, 1u).addr};
    if (work.base != 0u)
    {
        write177(work.count(), 0u);
        // the indices of nodes 255 .. 0
        for (int32_t node = 255; node >= 0; --node)
            write177(work.index(node), 0xffffffffu);
    }
    const uint32_t bounds = object + 0x1610u;
    const uint32_t end = read177(bounds + 8u);
    const uint32_t nodes = read177(bounds + 4u);
    const int32_t total = static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(end - nodes) >> 5) * 0xaaaaaaabu);
    for (int32_t node = 0; node < total; ++node)
    {
        write177(work.closed(node), 0u);
        write177(work.previous(node), 0xffffffffu);
    }

    const int32_t first = static_cast<int32_t>(start), last = static_cast<int32_t>(goal);
    write177(work.previous(first), 0xffffffffu);
    write177(work.hops(first), 0u);
    writeF177(work.cost(first), 0.0f);
    {
        const int32_t at = readS177(work.count());
        write177(work.entry(at), start);
        write177(work.index(first), static_cast<uint32_t>(at));
        writeF177(work.key(at), 0.0f);
        write177(work.count(), static_cast<uint32_t>(at) + 1u);
        work.siftUp(at);
    }

    while (read177(work.count()) != 0u)
    {
        const int32_t current = work.pop();
        write177(work.closed(current), 1u);
        const uint32_t record = nodes + static_cast<uint32_t>(current) * 0x60u;
        const int32_t hops = readS177(work.hops(current));
        const float cost = readF177(work.cost(current));
        if (current == last)
            break;
        const int32_t links = readS177(record + 0x2cu);
        for (int32_t link = 0; link < links; ++link)
        {
            const uint32_t offset = static_cast<uint32_t>(link) * 4u;
            const int32_t next = readS177(read177(record + 0x30u + offset) + 0x20u);
            if (read177(work.closed(next)) != 0u)
                continue;
            const float weight = readF177(record + 0x44u + offset);
            const int32_t at = readS177(work.index(next));
            if (at != -1)
            {
                const float value = cost + weight;
                if (!(value < readF177(work.key(at))))
                    continue;
                writeF177(work.cost(next), value);
                write177(work.previous(next), static_cast<uint32_t>(current));
                write177(work.hops(next), static_cast<uint32_t>(hops) + 1u);
                const int32_t where = readS177(work.index(next));
                writeF177(work.key(where), value);
                work.siftUp(where);
                continue;
            }
            const uint32_t type = read177(nodes + static_cast<uint32_t>(next) * 0x60u + 0x24u);
            write177(work.previous(next), static_cast<uint32_t>(current));
            write177(work.hops(next), static_cast<uint32_t>(hops) + 1u);
            const float value = cost + weight;
            if (type == 4u)
            {
                write177(work.closed(next), 1u);
                writeF177(work.cost(next), value);
            }
            else
                work.push(next, value);
        }
    }

    int32_t result = -1;
    if (readS177(work.previous(last)) >= 0)
    {
        const int32_t length = readS177(work.hops(last));
        int32_t node = last, at = length;
        // only the first 64 nodes of a longer route are kept
        if (at >= 64)
            do
            {
                --at;
                node = readS177(work.previous(node));
            } while (!(at < 64));
        uint32_t slot = path + static_cast<uint32_t>(at) * 4u;
        for (; at >= 0; --at, slot -= 4u)
        {
            write177(slot, static_cast<uint32_t>(node));
            node = readS177(work.previous(node));
        }
        result = length + 1;
    }
    write177(path + 0x100u, static_cast<uint32_t>(result));
    (void)C00060(gptr<void>(work.base));
    Game_InsertKeyedRecord_C03883(gptr<void>(read177(object + 0x1640u)), start, goal, gptr<const void>(path));
    return readS177(path + 0x100u);
}
GA2_END_DISC_NS

#pragma once
// Independent model of the standard red-black insertion (colours: red 0, black 1; header node: root +4, leftmost +8,
// rightmost +0xc; node: colour +0, parent +4, left +8, right +0xc) for the t36 tree-insert tests.
#include <cstdint>
#include <map>

namespace t36test
{
struct Node
{
    uint32_t color, parent, left, right;
};

template <class K>
struct Model
{
    uint32_t header = 0;
    std::map<uint32_t, Node> nodes;
    std::map<uint32_t, K> keys;
    uint32_t &root() { return nodes[header].parent; }
    uint32_t &leftmost() { return nodes[header].left; }
    uint32_t &rightmost() { return nodes[header].right; }
    uint32_t &leftOf(uint32_t n) { return nodes[n].left; }
    uint32_t &rightOf(uint32_t n) { return nodes[n].right; }
    uint32_t colorOf(uint32_t n) { return n ? nodes[n].color : 1u; }
    void rotateLeft(uint32_t x)
    {
        const uint32_t y = rightOf(x);
        rightOf(x) = leftOf(y);
        if (leftOf(y))
            nodes[leftOf(y)].parent = x;
        nodes[y].parent = nodes[x].parent;
        if (x == root())
            root() = y;
        else if (x == leftOf(nodes[x].parent))
            leftOf(nodes[x].parent) = y;
        else
            rightOf(nodes[x].parent) = y;
        leftOf(y) = x;
        nodes[x].parent = y;
    }
    void rotateRight(uint32_t x)
    {
        const uint32_t y = leftOf(x);
        leftOf(x) = rightOf(y);
        if (rightOf(y))
            nodes[rightOf(y)].parent = x;
        nodes[y].parent = nodes[x].parent;
        if (x == root())
            root() = y;
        else if (x == rightOf(nodes[x].parent))
            rightOf(nodes[x].parent) = y;
        else
            leftOf(nodes[x].parent) = y;
        rightOf(y) = x;
        nodes[x].parent = y;
    }
    void insert(uint32_t z, uint32_t parent, bool left, const K &key)
    {
        nodes[z] = Node{0u, parent, 0u, 0u};
        keys[z] = key;
        if (left)
        {
            leftOf(parent) = z;
            if (parent == header)
            {
                root() = z;
                rightmost() = z;
            }
            else if (parent == leftmost())
                leftmost() = z;
        }
        else
        {
            rightOf(parent) = z;
            if (parent == rightmost())
                rightmost() = z;
        }
        uint32_t x = z;
        while (x != root() && nodes[nodes[x].parent].color == 0u)
        {
            const uint32_t p = nodes[x].parent, g = nodes[p].parent;
            if (p == leftOf(g))
            {
                const uint32_t u = rightOf(g);
                if (colorOf(u) == 0u)
                {
                    nodes[p].color = 1u;
                    nodes[u].color = 1u;
                    nodes[g].color = 0u;
                    x = g;
                }
                else
                {
                    if (x == rightOf(p))
                    {
                        x = p;
                        rotateLeft(x);
                    }
                    nodes[nodes[x].parent].color = 1u;
                    nodes[nodes[nodes[x].parent].parent].color = 0u;
                    rotateRight(nodes[nodes[x].parent].parent);
                }
            }
            else
            {
                const uint32_t u = leftOf(g);
                if (colorOf(u) == 0u)
                {
                    nodes[p].color = 1u;
                    nodes[u].color = 1u;
                    nodes[g].color = 0u;
                    x = g;
                }
                else
                {
                    if (x == leftOf(p))
                    {
                        x = p;
                        rotateRight(x);
                    }
                    nodes[nodes[x].parent].color = 1u;
                    nodes[nodes[nodes[x].parent].parent].color = 0u;
                    rotateLeft(nodes[nodes[x].parent].parent);
                }
            }
        }
        nodes[root()].color = 1u;
    }
    uint32_t find(const K &key, bool &left)
    {
        uint32_t y = header, x = root();
        left = true;
        while (x)
        {
            y = x;
            left = key < keys[x];
            x = left ? leftOf(x) : rightOf(x);
        }
        return y;
    }
};


}

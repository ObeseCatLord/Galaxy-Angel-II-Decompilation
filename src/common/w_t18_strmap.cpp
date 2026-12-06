// Lookups in a red-black tree keyed by C strings (wave t18), the shape of a std::map<const char *, ...> (SGI STL): the tree
// object holds the header node at +4; the header's +4 is the root; a node has its left child at +8, its right child at +0xc
// and the key string at +0x10 (the string bytes start there). Each function stores an iterator (the node address) in the
// word `out` points to and returns `out`. The area is the one the file tag of the clustering gives (gap/common); the five
// clusters are byte-identical in pairs and triples (different callers), so each keeps its own function.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // The descent of std::map::lower_bound: returns the first node whose key is not less than `key` (the header when none),
    // calling strcmp(node key, key) once per visited node.
    uint32_t lowerBound(gptr<void> tree, gptr<const char> key)
    {
        const uint32_t header = field<uint32_t>(tree, 4);
        uint32_t candidate = header;
        uint32_t node = field<uint32_t>(gptr<void>(header), 4);
        while (node != 0u)
        {
            if (Libc_strcmp(gptr<const char>(node + 0x10u), key) < 0)
            {
                node = field<uint32_t>(gptr<void>(node), 0xC);
            }
            else
            {
                candidate = node;
                node = field<uint32_t>(gptr<void>(node), 8);
            }
        }
        return candidate;
    }

    // std::map::find: lower_bound, then the header unless key >= the candidate's key (strcmp(key, candidate key) >= 0).
    gptr<void> find(gptr<void> out, gptr<void> tree, gptr<const char> key)
    {
        const uint32_t candidate = lowerBound(tree, key);
        uint32_t result = field<uint32_t>(tree, 4);
        if (candidate != result)
        {
            if (Libc_strcmp(key, gptr<const char>(candidate + 0x10u)) >= 0)
                result = candidate;
            else
                result = field<uint32_t>(tree, 4);
        }
        field<uint32_t>(out, 0) = result;
        return out;
    }
}

// orig zettai 0x002827b8, mugen-1 0x0029e318, mugen-2 0x00284278, eigou-1 0x002ab098, eigou-2 0x0029f398; cluster C06166
// find: stores the node whose key equals the string (the header node when there is none); returns out.
gptr<void> Common_StrMapFind_C06166(gptr<void> out, gptr<void> tree, gptr<const char> key)
{
    return find(out, tree, key);
}

// orig zettai 0x00282870, mugen-1 0x0029e3d0, mugen-2 0x00284330, eigou-1 0x002ab150, eigou-2 0x0029f450; cluster C06167
// Byte-identical to Common_StrMapFind_C06166 (another instantiation, another caller).
gptr<void> Common_StrMapFind_C06167(gptr<void> out, gptr<void> tree, gptr<const char> key)
{
    return find(out, tree, key);
}

// orig zettai 0x00282928, mugen-1 0x0029e488, mugen-2 0x002843e8, eigou-1 0x002ab208, eigou-2 0x0029f508; cluster C06168
// lower_bound: stores the first node whose key is not less than the string (the header node when none); returns out.
gptr<void> Common_StrMapLowerBound_C06168(gptr<void> out, gptr<void> tree, gptr<const char> key)
{
    field<uint32_t>(out, 0) = lowerBound(tree, key);
    return out;
}

// orig zettai 0x00282ba8, mugen-1 0x0029e708, mugen-2 0x00284668, eigou-1 0x002ab488, eigou-2 0x0029f788; cluster C06170
// Byte-identical to Common_StrMapLowerBound_C06168 (another instantiation, another caller).
gptr<void> Common_StrMapLowerBound_C06170(gptr<void> out, gptr<void> tree, gptr<const char> key)
{
    field<uint32_t>(out, 0) = lowerBound(tree, key);
    return out;
}
GA2_END_DISC_NS

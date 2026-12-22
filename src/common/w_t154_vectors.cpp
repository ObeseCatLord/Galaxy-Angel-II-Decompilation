// Wave t154, common: instances of the program's std::vector / std::map templates in the RA_* repalloc containers
// (common/repalloc.h line 0x86): vector assignment, insert, fill insert and red-black node insertion. Names are
// descriptive; label pointers and file strings are per disc (data_addr_wave_t154.h).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "ga2/w_t36_readable.h"
#include "heap_words.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint32_t allocate154(uint32_t bytes, uint32_t label, uint32_t file)
    {
        return C00022(gptr<void>(kData_Heap_Default_t154), bytes, 0x10u, gptr<const char>(load<uint32_t>(label)),
                      gptr<const char>(file), 0x7bu).addr;
    }
    void release154(uint32_t block, uint32_t file)
    {
        (void)C00024(gptr<void>(kData_Heap_Default_t154), gptr<void>(block),
                     static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(file))), 0x86u);
    }

    // One record of 0x24 or 0x28 bytes: four unaligned doublewords loaded, then stored, then the tail.
    void copyRecord154(uint32_t dst, uint32_t src, uint32_t rec)
    {
        uint64_t part[4];
        for (uint32_t i = 0; i < 4u; ++i)
            part[i] = ::ga2::loadHeapWord(src + 8u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::storeHeapWord(dst + 8u * i, part[i]);
        if (rec == 0x24u)
            store<uint32_t>(dst + 0x20u, load<uint32_t>(src + 0x20u));
        else
            ::ga2::storeHeapWord(dst + 0x20u, ::ga2::loadHeapWord(src + 0x20u));
    }

    // vector<record>::operator=. The element count of a byte distance is (d >> shift) * magic (the exact division of the
    // listing). `uninitCopy(first, last, dest)` constructs records in raw storage.
    template <class Uninit>
    uint64_t assignRecords154(uint64_t self64, uint64_t other64, uint32_t rec, uint32_t shift, uint32_t magic, uint32_t label,
                              uint32_t file, Uninit uninitCopy)
    {
        ::ga2::GuestFrame frame(0x40u);
        if (other64 == self64)
            return self64;
        const uint32_t self = static_cast<uint32_t>(self64), other = static_cast<uint32_t>(other64);
        const auto units = [&](uint32_t bytes) { return static_cast<uint32_t>(static_cast<int32_t>(bytes) >> shift); };
        const auto count = [&](uint32_t bytes) { return units(bytes) * magic; };
        const uint32_t otherEnd = load<uint32_t>(other + 8u);
        const uint32_t otherBegin = load<uint32_t>(other + 4u);
        const uint32_t selfBegin = load<uint32_t>(self + 4u);
        const uint32_t n = count(otherEnd - otherBegin);
        if (count(load<uint32_t>(self + 0xCu) - selfBegin) < n)
        {
            const uint32_t buffer = n ? allocate154(units(otherEnd - otherBegin) << shift, label, file) : 0u;
            uninitCopy(otherBegin, otherEnd, buffer);
            const uint32_t old = load<uint32_t>(self + 4u);
            if (old != 0u)
                release154(old, file);
            store<uint32_t>(self + 4u, buffer);
            store<uint32_t>(self + 0xCu, buffer + n * rec);
        }
        else
        {
            const uint32_t size = count(load<uint32_t>(self + 8u) - selfBegin);
            const bool fits = !(size < n);
            const int32_t assigned = static_cast<int32_t>(fits ? n : size);
            uint32_t source = otherBegin, dest = selfBegin;
            for (int32_t i = 0; i < assigned; ++i, source += rec, dest += rec)
                copyRecord154(dest, source, rec);
            if (!fits)
            {
                const uint32_t first = load<uint32_t>(other + 4u);
                const uint32_t last = load<uint32_t>(other + 8u);
                const uint32_t begin = load<uint32_t>(self + 4u);
                const uint32_t end = load<uint32_t>(self + 8u);
                uninitCopy(first + (units(end - begin) << shift), last, end);
            }
        }
        store<uint32_t>(self + 8u, load<uint32_t>(self + 4u) + n * rec);
        return self64;
    }

    // std::map<...>::_M_insert(x, y, v) of a `Value` byte value in (0x10 + Value) byte nodes, signed first-word key. The
    // value is copied in doublewords (the listing's aligned and unaligned loops give the same bytes).
    template <uint32_t Value>
    uint64_t insertNode154(uint32_t label, uint32_t file, uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent,
                           gptr<const void> key)
    {
        namespace rd = ::ga2::t36::rd;
        ::ga2::GuestFrame frame(0x30u);
        const uint64_t header = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(rd::ld32(tree.addr + 4u))));
        const bool isHeader = parent == header;
        const bool insertLeft = isHeader || left != 0u ||
                                static_cast<int32_t>(rd::ld32(key.addr)) <
                                    static_cast<int32_t>(rd::ld32(static_cast<uint32_t>(parent) + 0x10u));
        const uint32_t node = rd::rbInsert(tree.addr, parent, isHeader, insertLeft, [&] {
            const uint32_t made = C00022(gptr<void>(kData_Heap_Default_t154), 0x10u + Value, 0x10u,
                                         gptr<const char>(load<uint32_t>(label)), gptr<const char>(file), 0x7bu).addr;
            if (made + 0x10u)
                for (uint32_t o = 0; o < Value; o += 8u)
                    ::ga2::storeHeapWord(made + 0x10u + o, ::ga2::loadHeapWord(key.addr + o));
            return made;
        });
        rd::st32(static_cast<uint32_t>(result), node);
        return result;
    }
}

// orig zettai 0x0028eda8, mugen-1 0x002ab2e0, mugen-2 0x002908b8, eigou-1 0x002b9308, eigou-2 0x002ac360; cluster C06454
// vector<T>::insert_aux(position, value): 0x14 byte records on zettai and mugen-2 (copy C06228), 0x18 elsewhere (C06441).
void Game_RecordVectorInsertAux_C06454(gptr<void> self, gptr<void> position, gptr<const void> value)
{
    ::ga2::GuestFrame frame(0x70u);
    const auto allocate = [](uint32_t bytes) { return allocate154(bytes, kData_Label_Vec_C06454_t154, kData_Str_File_C06454_t154); };
    const auto release = [](uint32_t block) { release154(block, kData_Str_File_C06454_t154); };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::t36::rd::vectorInsertAux<0x14u>(self.addr, position.addr, value.addr, allocate, release,
                                           [](uint32_t first, uint32_t last, uint32_t dest) {
                                               return Game_UninitCopy14_C06228(first, last, dest).addr;
                                           });
#else
    ::ga2::t36::rd::vectorInsertAux<0x18u>(self.addr, position.addr, value.addr, allocate, release,
                                           [](uint32_t first, uint32_t last, uint32_t dest) {
                                               return Game_UninitCopy18_C06441(first, last, dest).addr;
                                           });
#endif
}

// orig zettai 0x00295ae0, mugen-1 0x002b1f98, mugen-2 0x002975f0, eigou-1 0x002bffe0, eigou-2 0x002b3018; cluster C06617
// vector<8 byte element>::insert(position, count, value); count is a whole register.
void Game_PairVectorFillInsert_C06617(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    ::ga2::GuestFrame frame(0x70u);
    ::ga2::t36::rd::vectorFillInsert<8u>(
        self.addr, static_cast<uint32_t>(position), count, value.addr,
        [](uint32_t bytes) { return allocate154(bytes, kData_Label_Vec_C06617_t154, kData_Str_File_C06617_t154); },
        [](uint32_t block) { release154(block, kData_Str_File_C06617_t154); });
}

// orig zettai 0x002928c8, mugen-1 0x002aed78, mugen-2 0x002943d8, eigou-1 0x002bcdc0, eigou-2 0x002afdf8; cluster C06546
// vector<0x24 byte record>::operator=; raw storage is filled by C06550. Returns self.
uint64_t Common_AssignRecordVector36_C06546(uint64_t self, uint64_t other)
{
    return assignRecords154(self, other, 0x24u, 2u, 0x38E38E39u, kData_Label_Vec_C06546_t154, kData_Str_File_C06546_t154,
                            [](uint32_t first, uint32_t last, uint32_t dest) {
                                (void)Game_UninitCopyRecords24_C06550(first, last, dest);
                            });
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x002b2b18; cluster C06339
// vector<0x28 byte record>::operator= (only eigou-1); the raw copy is inline and skips a null destination. Returns self.
uint64_t Common_AssignRecordVector40_C06339(uint64_t self, uint64_t other)
{
    return assignRecords154(self, other, 0x28u, 3u, 0xCCCCCCCDu, kData_Label_Vec_C06339_t154, kData_Str_File_C06339_t154,
                            [](uint32_t first, uint32_t last, uint32_t dest) {
                                for (; first != last; first += 0x28u, dest += 0x28u)
                                    if (dest != 0u)
                                        copyRecord154(dest, first, 0x28u);
                            });
}
#endif

// orig zettai 0x0028f9e0, mugen-1 0x002abf10, mugen-2 0x002914f0, eigou-1 0x002b9f58, eigou-2 0x002acf90; cluster C06484
// Node insertion of a red-black tree with 8 byte values (same body as C06337, other label and file string).
uint64_t Game_PairTreeInsert_C06484(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent, gptr<const void> key)
{
    return insertNode154<8u>(kData_Label_Tree_C06484_t154, kData_Str_File_C06484_t154, result, tree, left, parent, key);
}

// orig zettai 0x00294db0, mugen-1 0x002b1260, mugen-2 0x002968c0, eigou-1 0x002bf2a8, eigou-2 0x002b22e0; cluster C06601
// The same node insertion for 0x108 byte values (0x118 byte nodes).
uint64_t Game_RecordTreeInsert_C06601(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent, gptr<const void> key)
{
    return insertNode154<0x108u>(kData_Label_Tree_C06601_t154, kData_Str_File_C06601_t154, result, tree, left, parent, key);
}

GA2_END_DISC_NS

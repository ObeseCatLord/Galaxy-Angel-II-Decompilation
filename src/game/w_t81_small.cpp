// Small functions of the game proper (wave t81): the text entry reset of a child object C01896, the row slot layout C01220, the
// matrix transform of the last live entry C02352, the phase / vector setter C06900 (zettai and mugen-2 only) and the find of a
// tree keyed by signed ints C06483. Names are descriptive (no symbols); every number that differs between the discs is taken
// from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t81.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (addiu / lw) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
}

// orig zettai 0x0016ccc8, mugen-1 0x00177668, mugen-2 0x0016e768, eigou-1 0x0017b330, eigou-2 0x00178188; cluster C01896
// Game_ResetTextEntries on the object the word +0x164 of self points to.
void Game_ResetTextEntriesOfChild_C01896(gptr<void> self)
{
    Game_ResetTextEntries(field<gptr<void>>(self, 0x164));
}

// orig zettai 0x00147a10, mugen-1 0x0014a7b8, mugen-2 0x001482b8, eigou-1 0x0014bae8, eigou-2 0x0014b380; cluster C01220
// Lays out the row slots of self: the count word, the float and the record array pointer are at +0x40 / +0x48 / +0x58 (+0xc0 /
// +0xc8 / +0xd8 on mugen-1 and eigou-2, +0xe0 / +0xe8 / +0xf8 on eigou-1). Each of the count records (0x7c bytes, 0x8c on mugen-1,
// eigou-1 and eigou-2) gets the float `start - float` (then plus the step for each following record) in its Y word and a constant
// in its X word: +0x5c / +0x58 (+0x6c / +0x68). start 103.0f, constant 22.0f, step 50.0f (95.0f, 15.0f, 46.0f on mugen-1,
// eigou-1 and eigou-2). Nothing is read past the float and count when the count is not positive.
void Game_LayoutRowSlots_C01220(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCount = 0x40u, kFloat = 0x48u, kArray = 0x58u, kStride = 0x7Cu, kYOffset = 0x5Cu, kXOffset = 0x58u;
    constexpr uint32_t kStart = 0x42CE0000u, kConstant = 0x41B00000u, kStep = 0x42480000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 0xE0u, kFloat = 0xE8u, kArray = 0xF8u, kStride = 0x8Cu, kYOffset = 0x6Cu, kXOffset = 0x68u;
    constexpr uint32_t kStart = 0x42BE0000u, kConstant = 0x41700000u, kStep = 0x42380000u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kCount = 0xC0u, kFloat = 0xC8u, kArray = 0xD8u, kStride = 0x8Cu, kYOffset = 0x6Cu, kXOffset = 0x68u;
    constexpr uint32_t kStart = 0x42BE0000u, kConstant = 0x41700000u, kStep = 0x42380000u;
#endif
    const float offset = field<float>(self, kFloat);
    int32_t count = field<int32_t>(self, kCount);
    float value = ::ga2::floatFromBits(kStart) - offset;
    if (count <= 0)
        return;
    uint32_t record = field<uint32_t>(self, kArray);
    do
    {
        count = count - 1;
        field<float>(gptr<void>(record), kYOffset) = value;
        field<uint32_t>(gptr<void>(record), kXOffset) = kConstant;
        record = record + kStride;
        value = value + ::ga2::floatFromBits(kStep);
    } while (count != 0);
}

// orig zettai 0x001905d8, mugen-1 0x0019dca0, mugen-2 0x00192078, eigou-1 0x001a3140, eigou-2 0x0019e828; cluster C02352
// Searches the entries at the pointer table (the word +8 of self, re-read each turn) from `index` downward for the first whose
// count word +0x8c is positive and stores the product of its matrix (4 quadwords at the word +8 of the entry, plus 0x90) with the
// vector at entry +0xd0 (vmulax / vmadday / vmaddaz / vmaddw: the matrix columns scaled by the vector lanes) at out. Returns the
// index found (the whole register, as passed on the first turn), -1 when index is negative or no entry qualifies. vf4..vf9 and ACC
// are left as the last evaluation leaves them; nothing of them changes when nothing qualifies.
int64_t Game_TransformByEntryMatrix_C02352(gptr<void> self, gptr<void> out, int64_t index)
{
    namespace vu0 = ::ga2::vu0;
    if (index < 0)
        return -1;
    for (;;)
    {
        const uint32_t table = field<uint32_t>(self, 8);
        const uint32_t entry = at<uint32_t>(table + (static_cast<uint32_t>(index) << 2));
        if (field<int32_t>(gptr<void>(entry), 0x8C) > 0)
        {
            const uint32_t matrix = field<uint32_t>(gptr<void>(entry), 8) + 0x90u;
            const vu0::Vec vf4 = vu0::lqc2(matrix);
            const vu0::Vec vf5 = vu0::lqc2(matrix + 0x10u);
            const vu0::Vec vf6 = vu0::lqc2(matrix + 0x20u);
            const vu0::Vec vf7 = vu0::lqc2(matrix + 0x30u);
            const vu0::Vec vf8 = vu0::lqc2(entry + 0xD0u);
            vu0::Vec acc = vu0::acc();
            vu0::Vec vf9 = vu0::reg(9);
            acc = vu0::mula<vu0::XYZW>(acc, vf4, vu0::bc<vu0::x>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf5, vu0::bc<vu0::y>(vf8));
            acc = vu0::madda<vu0::XYZW>(acc, vf6, vu0::bc<vu0::z>(vf8));
            vf9 = vu0::madd<vu0::XYZW>(vf9, acc, vf7, vu0::bc<vu0::w>(vf8));
            vu0::sqc2(out.addr, vf9);
            vu0::set(4, vf4);
            vu0::set(5, vf5);
            vu0::set(6, vf6);
            vu0::set(7, vf7);
            vu0::set(8, vf8);
            vu0::set(9, vf9);
            vu0::setAcc(acc);
            return index;
        }
        index = static_cast<int64_t>(widen(static_cast<uint32_t>(index) - 1u));
        if (index < 0)
            return -1;
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001816e8, mugen-2 0x00183188; cluster C06900
// Sets the scene phase: the word +0x2f8 of self takes phase, the floats +0x310 / +0x314 / +0x318 take x / y / z, the words +0x5ec,
// +0x1fc, +0x304 and +0x2fc are cleared. With the word +0x168 equal to 3 the record Game_GetTableWord174(game, game word +0x544)
// of the game object (the global pointer) has its word +0x9b4 cleared (the record is not checked for zero). Ends with
// Game_StepSceneState_C06889(self).
void Game_SetPhaseAndVector_C06900(gptr<void> self, uint32_t phase, float x, float y, float z)
{
    field<uint32_t>(self, 0x2F8) = phase;
    const int32_t kind = field<int32_t>(self, 0x168);
    field<float>(self, 0x310) = x;
    field<float>(self, 0x314) = y;
    field<float>(self, 0x318) = z;
    field<uint32_t>(self, 0x5EC) = 0;
    field<uint32_t>(self, 0x1FC) = 0;
    field<uint32_t>(self, 0x304) = 0;
    field<uint32_t>(self, 0x2FC) = 0;
    if (kind == 3)
    {
        const gptr<void> game(at<uint32_t>(kData_Game_Ptr_C06900_t81));
        const uint32_t record = Game_GetTableWord174(game, field<int32_t>(game, 0x544));
        field<uint32_t>(gptr<void>(record), 0x9B4) = 0;
    }
    Game_StepSceneState_C06889(self);
}
#endif

// orig zettai 0x0028f968, mugen-1 0x002abe98, mugen-2 0x00291478, eigou-1 0x002b9ee0, eigou-2 0x002acf18; cluster C06483
// find in a tree keyed by signed ints (key word at +0x10 of a node; header node = the word +4 of the tree object, root = the
// word +4 of the header, left +8, right +0xc): the lower bound of *key is searched (the key is read once when the tree is not
// empty); stores the node whose key equals it, the header node when there is none, in the word out points to. Returns out (the
// whole register).
uint64_t Game_IntMapFindNode_C06483(uint64_t out, gptr<void> tree, gptr<const int32_t> key)
{
    const uint32_t header = field<uint32_t>(tree, 4);
    uint32_t candidate = header;
    uint32_t node = field<uint32_t>(gptr<void>(header), 4);
    if (node != 0u)
    {
        const int32_t wanted = *key;
        do
        {
            if (field<int32_t>(gptr<void>(node), 0x10) < wanted)
            {
                node = field<uint32_t>(gptr<void>(node), 0xC);
            }
            else
            {
                candidate = node;
                node = field<uint32_t>(gptr<void>(node), 8);
            }
        } while (node != 0u);
    }
    uint32_t result = header;
    if (candidate != header && !(*key < field<int32_t>(gptr<void>(candidate), 0x10)))
        result = candidate;
    at<uint32_t>(static_cast<uint32_t>(out)) = result;
    return out;
}
GA2_END_DISC_NS

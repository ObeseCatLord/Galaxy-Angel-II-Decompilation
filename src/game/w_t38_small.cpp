// Small functions of the game proper (wave t38): the AdvMode resource database lookups, two object initialisers, the Cg list
// switch by game mode, the LOD model list constructor and two static-object stubs. Names are descriptive (no symbols); every
// number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t38.h"
#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    // The AdvMode resource database object: the pointer at kData_Ptr_2d4820, a 0x154 byte heap object that is allocated and
    // initialised (Game_InitAdvModeResourceDB_C03221) on first use.
    gptr<void> advResourceDb()
    {
        uint32_t db = at<uint32_t>(kData_Ptr_2d4820);
        if (db == 0u)
        {
            db = C00059(0x154u).addr;
            Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
            at<uint32_t>(kData_Ptr_2d4820) = db;
        }
        return gptr<void>(db);
    }
}

// orig zettai 0x00148aa0, mugen-1 0x0014b938, mugen-2 0x00149308, eigou-1 0x0014cc80, eigou-2 0x0014c4c0; cluster C01252
// File-level static initialiser entry: Game_StaticInitAndDestroy_C01239 with initialize 1 and priority 0xffff.
void Game_StaticInitPriorityFFFF_C01252()
{
    Game_StaticInitAndDestroy_C01239(1, 0xFFFF);
}

// orig zettai 0x001f2f10, mugen-1 0x0020c338, mugen-2 0x001f49c8, eigou-1 0x00218960, eigou-2 0x0020d098; cluster C03899
// Releases the heap list object held at +0x1640 (Game_DestroyHeapListObject_C03881 with flags 3) and clears the word; nothing
// when the word is 0.
void Game_ReleaseListAt1640_C03899(gptr<void> self)
{
    const uint32_t list = field<uint32_t>(self, 0x1640);
    if (list != 0u)
    {
        Game_DestroyHeapListObject_C03881(gptr<void>(list), 3u);
        field<uint32_t>(self, 0x1640) = 0u;
    }
}

// orig zettai 0x001f0e30, mugen-1 0x0020a258, mugen-2 0x001f28e8, eigou-1 0x00216880, eigou-2 0x0020afb8; cluster C03886
// Initialiser of the object whose release is C03899: four blocks of sixteen 0x58 byte records from +0x10 (words +4 and +8 set
// to -1, +0x18, +0x3c and +0x54 cleared), then +0x1640, +0x1744, +0x161c, +0x1614 and +0x1618 cleared and a new heap list
// object (a 0x10 byte allocation initialised by Game_InitHeapListObject_C03880) stored at +0x1640.
void Game_InitRecordBlocksAndList_C03886(gptr<void> self)
{
    for (uint32_t block = 0; block < 4u; ++block)
    {
        const uint32_t base = self.addr + 0x10u + block * 0x580u;
        for (uint32_t i = 0; i < 16u; ++i)
        {
            const gptr<void> record(base + i * 0x58u);
            field<int32_t>(record, 0x4) = -1;
            field<int32_t>(record, 0x8) = -1;
            field<uint32_t>(record, 0x18) = 0u;
            field<uint32_t>(record, 0x3C) = 0u;
            field<uint32_t>(record, 0x54) = 0u;
        }
    }
    field<uint32_t>(self, 0x1640) = 0u;
    field<uint32_t>(self, 0x1744) = 0u;
    field<uint32_t>(self, 0x161C) = 0u;
    field<uint32_t>(self, 0x1614) = 0u;
    field<uint32_t>(self, 0x1618) = 0u;
    const gptr<void> list = C00059(0x10u);
    Game_InitHeapListObject_C03880(list);
    field<uint32_t>(self, 0x1640) = list.addr;
}

// orig zettai 0x001d2e60, mugen-1 0x001eb090, mugen-2 0x001d4900, eigou-1 0x001f5080, eigou-2 0x001ebc70; cluster C03345
// Looks up the element idx (0x28 byte elements, Game_ElementAddr28) of record 2 (Game_AddressOfRecord38) of the AdvMode
// resource database; returns 1 when it exists and its first byte is not 0, else 0.
int32_t Game_IsAdvResourceElementNonEmpty_C03345(int32_t idx)
{
    const gptr<void> db = advResourceDb();
    const gptr<void> record = Game_AddressOfRecord38(db, 2u);
    const gptr<void> element = Game_ElementAddr28(record, idx);
    if (element.addr == 0u)
        return 0;
    return field<int8_t>(element, 0) != 0 ? 1 : 0;
}

// orig zettai 0x001de1f0, mugen-1 0x001f66a8, mugen-2 0x001dfc98, eigou-1 0x00200af8, eigou-2 0x001f7288; cluster C03587
// Fills the text buffer dst for the entry key of the AdvMode resource database (Game_FindIntMapValue3236). Without an entry
// dst[0] is 0 and the result 0. Otherwise the result is 1: with bit 4 of flags set the seven bytes of the program string
// kData_String_2e50d0 are copied to dst, else the string of entry (flags & 0xf) of the node (Game_GetEntry40OrDefault) is
// copied (Libc_strcpy) when it is shorter than 0x32 bytes.
int32_t Game_CopyAdvResourceText_C03587(gptr<char> dst, int32_t key, uint32_t flags)
{
    const gptr<void> db = advResourceDb();
    const gptr<void> node(Game_FindIntMapValue3236(db, key));
    if (node.addr == 0u)
    {
        field<int8_t>(dst, 0) = 0;
        return 0;
    }
    if ((flags & 0x10u) != 0u)
    {
        const gptr<void> src(kData_String_2e50d0);
        const uint32_t head = field<uint32_t>(src, 0);
        const int8_t b4 = field<int8_t>(src, 4);
        const int8_t b5 = field<int8_t>(src, 5);
        field<uint32_t>(dst, 0) = head;
        field<int8_t>(dst, 4) = b4;
        field<int8_t>(dst, 5) = b5;
        field<int8_t>(dst, 6) = field<int8_t>(src, 6);
        return 1;
    }
    const gptr<void> entry = Game_GetEntry40OrDefault(node, flags & 0xFu);
    const int32_t length = static_cast<int32_t>(Libc_strlen(gptr<const char>(entry.addr)));
    if (length < 0x32)
        Libc_strcpy(dst, gptr<const char>(entry.addr));
    return 1;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001ddce8, mugen-2 0x001df790; cluster C07211
// With Game_GetGlobalWord_2cda28 non-zero the lookup key becomes 900 and the sub key is reduced modulo 100 (signed). Finds the
// node of the AdvMode resource database for the key (Game_FindIntMapValue3236) and the string of the sub key in it
// (Game_FindFixString30ByKey_C03219, fallback 1). Returns the string, or 0 when there is no node or no string or the string
// is empty.
gptr<void> Game_GetAdvResourceString_C07211(int32_t key, int32_t subKey)
{
    if (Game_GetGlobalWord_2cda28() != 0u)
    {
        subKey = subKey % 100;
        key = 900;
    }
    const gptr<void> db = advResourceDb();
    const gptr<void> node(Game_FindIntMapValue3236(db, key));
    if (node.addr == 0u)
        return gptr<void>(0u);
    const gptr<void> text = Game_FindFixString30ByKey_C03219(node, static_cast<uint32_t>(subKey), 1u);
    if (text.addr == 0u)
        return gptr<void>(0u);
    return field<int8_t>(text, 0) == 0 ? gptr<void>(0u) : text;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0019a5a0, eigou-1 0x0019fd00, eigou-2 0x0019b128; cluster C02328
// Constructor of the LOD model list object (Game_ResetLodModelList_C02330 resets it): vtable at +0, the members +0x8 .. +0x1c,
// +0x20 .. +0x30, +0x50 .. +0x58 and +0x70 cleared, +0x6c set to 1, the global word kData_Word_C02328 cleared, the words
// from +0x88 (+0x90 on eigou-1) down to +0x74 cleared (the original's loop counter starts at 5, 7 on eigou-1, and the loop
// runs while it is not negative: 6 words, 8 on eigou-1), 20.0 stored at +0xbc (+0xd4 on eigou-1), then the reset.
void Game_ConstructLodModelList_C02328(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLastWord = 0x90, kScale = 0xD4;
#else
    constexpr uint32_t kLastWord = 0x88, kScale = 0xBC;
#endif
    field<uint32_t>(self, 0x0) = kData_Vtbl_C02328;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0x8) = 0u;
    field<uint32_t>(self, 0xC) = 0u;
    for (uint32_t off = 0x14; off <= 0x30; off += 4)
        field<uint32_t>(self, off) = 0u;
    field<uint32_t>(self, 0x50) = 0u;
    field<uint32_t>(self, 0x54) = 0u;
    field<uint32_t>(self, 0x58) = 0u;
    at<uint32_t>(kData_Word_C02328) = 0u;
    field<uint32_t>(self, 0x6C) = 1u;
    field<uint32_t>(self, 0x70) = 0u;
    for (uint32_t off = kLastWord; off >= 0x74; off -= 4)
        field<uint32_t>(self, off) = 0u;
    field<float>(self, kScale) = floatFromBits(0x41A00000u); // 20.0
    Game_ResetLodModelList_C02330(self);
}
#endif

// orig zettai 0x001a62b0, mugen-1 0x001b3c78, mugen-2 0x001a7d50, eigou-1 0x001b9730, eigou-2 0x001b4810; cluster C02645
// Switch on the mode word of the game object (Game_GetWord448 on zettai and mugen-2, the word +0x450, +0x4f0 on eigou-1, on
// the others; jump table of five entries read on every disc): mode 0 hides the Cg lists at +0x60, +0x84 and +0xa8 and shows
// those at +0xcc and +0xf0, mode 1 hands over to Game_UpdateBlinkPhase_C02644 (with dt), the modes 2, 3 and 4 hide all five,
// larger modes do nothing.
void Game_UpdateCgListsByMode_C02645(float dt, gptr<void> self)
{
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t mode = Game_GetWord448(game);
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t mode = field<uint32_t>(game, 0x4F0);
#else
    const uint32_t mode = field<uint32_t>(game, 0x450);
#endif
    if (mode >= 5u)
        return;
    if (mode == 1u)
    {
        Game_UpdateBlinkPhase_C02644(dt, self);
        return;
    }
    for (uint32_t i = 0; i < 5u; ++i)
    {
        const gptr<void> list(self.addr + 0x60u + 0x24u * i);
        const int32_t visible = (mode == 0u && i >= 3u) ? 1 : 0;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_SetCgListVisibleW458(list, visible);
#else
        Game_SetCgListVisible(list, visible);
#endif
    }
}
GA2_END_DISC_NS

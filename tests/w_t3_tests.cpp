// Art-free tests of the wave t3 natives (compiled once per disc): accessors, table lookups, the Cg list functions against Cg
// objects the Cg_ setters accept, and the float / vector functions against hand-built objects. Per-disc offsets below are
// read from the instruction listings of each disc (not from the sources under test); expected values are computed here
// independently.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t3.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kList = 0x00810000u;
        constexpr uint32_t kObjs = 0x00820000u;
        constexpr uint32_t kGame = 0x00850000u;
        constexpr uint32_t kMgr = 0x00860000u;
        constexpr uint32_t kRec = 0x00870000u;
        constexpr uint32_t kOut = 0x00890000u;
        constexpr uint32_t kObjStride = 0x100;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }

        // ----------------------------------------------------------------------------------------------- accessors
        void testAccessors()
        {
            installArena();
            // C01632: (end - begin) >> 2 (arithmetic)
            if constexpr (kOnDisc_Game_GetListEntryCount)
            {
                W32(kObj + 4, 0x1000u);
                W32(kObj + 8, 0x1000u + 12u);
                GA2T_CHECK(Game_GetListEntryCount(gptr<void>(kObj)) == 3);
                W32(kObj + 8, 0x1000u);
                GA2T_CHECK(Game_GetListEntryCount(gptr<void>(kObj)) == 0);
                W32(kObj + 8, 0x1000u - 8u);
                GA2T_CHECK(Game_GetListEntryCount(gptr<void>(kObj)) == -2);
                W32(kObj + 4, 0x80000000u);
                W32(kObj + 8, 0x7ffffff0u);
                GA2T_CHECK(Game_GetListEntryCount(gptr<void>(kObj)) == (static_cast<int32_t>(0x7ffffff0u - 0x80000000u) >> 2));
            }
            // C01742: idx when the table word is non-zero
            if constexpr (kOnDisc_Game_GetIndexIfWord71C)
            {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t kT = 0xBC0;
#elif GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kT = 0xDAC;
#else
                constexpr uint32_t kT = 0x71C;
#endif
                for (uint32_t i = 0; i < 6; ++i)
                    W32(kObj + kT + i * 4, (i & 1u) ? 0x10u + i : 0u);
                W32(kObj + kT - 4, 0x80000000u);
                for (int32_t i = 0; i < 6; ++i)
                    GA2T_CHECK(Game_GetIndexIfWord71C(gptr<void>(kObj), i) == ((i & 1) ? i : 0));
                GA2T_CHECK(Game_GetIndexIfWord71C(gptr<void>(kObj), -1) == -1);
                GA2T_CHECK(Game_GetIndexIfWord71C(gptr<void>(kObj), 0) == 0);
            }
            if constexpr (kOnDisc_Game_GetWord2F4)
            {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t kW = 0x334;
#elif GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kW = 0x354;
#else
                constexpr uint32_t kW = 0x2F4;
#endif
                W32(kObj + kW, 0x8badf00du);
                GA2T_CHECK(Game_GetWord2F4(gptr<void>(kObj)) == 0x8badf00du);
            }
            if constexpr (kOnDisc_Game_GetBit0OfWord48Dup)
            {
                W32(kObj + 0x48, 0xfffffffeu);
                GA2T_CHECK(Game_GetBit0OfWord48Dup(gptr<void>(kObj)) == 0u);
                W32(kObj + 0x48, 0x00000001u);
                GA2T_CHECK(Game_GetBit0OfWord48Dup(gptr<void>(kObj)) == 1u);
                W32(kObj + 0x48, 0x80000003u);
                GA2T_CHECK(Game_GetBit0OfWord48Dup(gptr<void>(kObj)) == 1u);
            }
            if constexpr (kOnDisc_Game_GetBit4OfWord0)
            {
                W32(kObj + 0, 0xffffffefu);
                GA2T_CHECK(Game_GetBit4OfWord0(gptr<void>(kObj)) == 0u);
                W32(kObj + 0, 0x00000010u);
                GA2T_CHECK(Game_GetBit4OfWord0(gptr<void>(kObj)) == 1u);
                W32(kObj + 0, 0x80000010u);
                GA2T_CHECK(Game_GetBit4OfWord0(gptr<void>(kObj)) == 1u);
                W32(kObj + 0, 0x8000000fu);
                GA2T_CHECK(Game_GetBit4OfWord0(gptr<void>(kObj)) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------- record table lookups
        // Game table word reader as the listings use it: word idx of the table at +0x178 (the zettai/mugen-2 reader reads
        // +0x174; the functions below exist on the other discs only).
        void testSlotLookups()
        {
#if GA2_FAMILY_IS(C)
            constexpr uint32_t kCheck = 0x3EC, kTabA = 0x76C, kTabB = 0x790;
#else
            constexpr uint32_t kCheck = 0x3BC, kTabA = 0x6A8, kTabB = 0x6CC;
#endif
            if constexpr (kOnDisc_Game_IsSlotFlagA && kOnDisc_Game_IsSlotFlagB)
            {
                installArena();
                W32(kData_GamePtr_2cca6c, kGame);
                for (uint32_t idx = 0; idx < 3; ++idx)
                    W32(kGame + 0x178 + idx * 4, 0u);
                W32(kGame + 0x178 + 4, kRec);
                // no record
                GA2T_CHECK(Game_IsSlotFlagA(gptr<void>(kObj), 0) == 0);
                GA2T_CHECK(Game_IsSlotFlagB(gptr<void>(kObj), 0) == 0);
                // record without its check word
                W32(kRec + kCheck, 0u);
                W32(kObj + 0x174, 2u);
                W32(kRec + 0x174, 5u);
                const uint32_t slot = kGame + ((2u * 3u + 5u) * 4u);
                W32(slot + kTabA, 7u);
                W32(slot + kTabB, 8u);
                GA2T_CHECK(Game_IsSlotFlagA(gptr<void>(kObj), 1) == 0);
                GA2T_CHECK(Game_IsSlotFlagB(gptr<void>(kObj), 1) == 0);
                W32(kRec + kCheck, 1u);
                GA2T_CHECK(Game_IsSlotFlagA(gptr<void>(kObj), 1) == 1);
                GA2T_CHECK(Game_IsSlotFlagB(gptr<void>(kObj), 1) == 1);
                // the other index has no record
                GA2T_CHECK(Game_IsSlotFlagA(gptr<void>(kObj), 2) == 0);
                W32(slot + kTabA, 0u);
                GA2T_CHECK(Game_IsSlotFlagA(gptr<void>(kObj), 1) == 0);
                GA2T_CHECK(Game_IsSlotFlagB(gptr<void>(kObj), 1) == 1);
                W32(slot + kTabB, 0u);
                GA2T_CHECK(Game_IsSlotFlagB(gptr<void>(kObj), 1) == 0);
                // another slot (self +0x174 = 0, record +0x174 = 1)
                W32(kObj + 0x174, 0u);
                W32(kRec + 0x174, 1u);
                W32(kGame + 4u * 1u + kTabA, 0x80000000u);
                GA2T_CHECK(Game_IsSlotFlagA(gptr<void>(kObj), 1) == 1);
                GA2T_CHECK(Game_IsSlotFlagB(gptr<void>(kObj), 1) == 0);
            }
            // C02339
            if constexpr (kOnDisc_Game_GetSlotResult)
            {
                installArena();
#if GA2_FAMILY_IS(A)
                constexpr uint32_t chk = 0x364, peer = 0x2FC, res = 0xAAC, tab = 0x174;
#elif GA2_FAMILY_IS(C)
                constexpr uint32_t chk = 0x3EC, peer = 0x360, res = 0xD74, tab = 0x178;
                constexpr uint32_t idxOff = 0x5FC;
#else
                constexpr uint32_t chk = 0x3BC, peer = 0x340, res = 0xC74, tab = 0x178;
                constexpr uint32_t idxOff = 0x554;
#endif
                constexpr uint32_t kPeer = 0x00880000u;
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(0u)) == 0u);
                W32(kData_GamePtr_2cca6c, kGame);
#if GA2_FAMILY_IS(A)
                W32(kGame + 0x544, 3u);
#else
                W32(kGame + idxOff, 3u);
#endif
                W32(kGame + tab + 3 * 4, kRec);
                W32(kRec + chk, 1u);
                W32(kRec + peer, kPeer);
                W32(kPeer + chk, 5u);
                W32(kRec + res, 0x12345678u);
                // peer is not self
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kObj)) == 0u);
                // peer is self
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0x12345678u);
                // the peer's check word is 0
                W32(kPeer + chk, 0u);
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0u);
                W32(kPeer + chk, 1u);
                // no peer
                W32(kRec + peer, 0u);
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0u);
                W32(kRec + peer, kPeer);
                // the record's own check word is 0
                W32(kRec + chk, 0u);
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0u);
                W32(kRec + chk, 1u);
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0x12345678u);
                // no record
                W32(kGame + tab + 3 * 4, 0u);
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0u);
                W32(kGame + tab + 3 * 4, kRec);
#if !GA2_FAMILY_IS(A)
                // an index that is not positive: no record is looked up (the table word of index 0 / -1 stays unread)
                W32(kGame + tab + 0 * 4, kRec);
                W32(kGame + idxOff, 0u);
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0u);
                W32(kGame + idxOff, 0xffffffffu);
                W32(kGame + tab - 4, kRec);
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0u);
                W32(kGame + idxOff, 3u);
                GA2T_CHECK(Game_GetSlotResult(gptr<void>(kPeer)) == 0x12345678u);
#endif
            }
        }

        // ------------------------------------------------------------------------------------------------ Cg lists
        // A Cg object of a kind the setters accept (0), flags zero; its address.
        uint32_t cgObj(uint32_t i, uint32_t kind)
        {
            const uint32_t a = kObjs + i * kObjStride;
            W32(a + 8, kind);
            return a;
        }

        // The global pointer and the manager word of the game object, as the listings of the disc place them.
        void setupGame(uint32_t n, uint32_t idx)
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t mgrOff = 0x458;
#elif GA2_FAMILY_IS(C)
            constexpr uint32_t mgrOff = 0x500;
#else
            constexpr uint32_t mgrOff = 0x460;
#endif
            W32(kData_GamePtr_2cca6c, kGame);
            W32(kGame + mgrOff, kMgr);
            W32(kObj + 4, kList);
            W32(kObj + 8, kList + n * 4);
            W32(kObj + 0x10, idx);
            for (uint32_t i = 0; i < n; ++i)
                W32(kList + i * 4, cgObj(i, 0));
        }

        void testSelectEntry()
        {
            if constexpr (!kOnDisc_Game_SelectCgListEntry)
                return;
            installArena();
            setupGame(3, 0);
            W32(kObj + 0x1C, 0xffffffffu);
            for (uint32_t i = 0; i < 3; ++i)
                W32(kObjs + i * kObjStride + 0x10, 0x20000000u);
            // already selected: nothing happens
            Game_SelectCgListEntry(gptr<void>(kObj), 0);
            for (uint32_t i = 0; i < 3; ++i)
                GA2T_CHECK(R32(kObjs + i * kObjStride + 0x10) == 0x20000000u);
            // select 2: all hidden, entry 2 shown (flag bit 0 of +0x1c is set)
            Game_SelectCgListEntry(gptr<void>(kObj), 2);
            GA2T_CHECK(R32(kObjs + 0 * kObjStride + 0x10) == 0u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x10) == 0u);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == 0x20000000u);
            GA2T_CHECK(R32(kObj + 0x10) == 2u);
            // select 1 with the visibility bit clear: all hidden, 1 stays hidden
            W32(kObj + 0x1C, 0xfffffffeu);
            Game_SelectCgListEntry(gptr<void>(kObj), 1);
            for (uint32_t i = 0; i < 3; ++i)
                GA2T_CHECK(R32(kObjs + i * kObjStride + 0x10) == 0u);
            GA2T_CHECK(R32(kObj + 0x10) == 1u);
            // an index beyond the last entry (3 >u 2) and a negative one change nothing
            W32(kObj + 0x1C, 1u);
            for (uint32_t i = 0; i < 3; ++i)
                W32(kObjs + i * kObjStride + 0x10, 0x20000000u);
            Game_SelectCgListEntry(gptr<void>(kObj), 3);
            Game_SelectCgListEntry(gptr<void>(kObj), -1);
            GA2T_CHECK(R32(kObj + 0x10) == 1u);
            for (uint32_t i = 0; i < 3; ++i)
                GA2T_CHECK(R32(kObjs + i * kObjStride + 0x10) == 0x20000000u);
            // the last entry is allowed (idx == count - 1)
            Game_SelectCgListEntry(gptr<void>(kObj), 2);
            GA2T_CHECK(R32(kObj + 0x10) == 2u);
            GA2T_CHECK(R32(kObjs + 0 * kObjStride + 0x10) == 0u && R32(kObjs + 1 * kObjStride + 0x10) == 0u);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == 0x20000000u);
        }

        void testCgListW458()
        {
            if constexpr (!kOnDisc_Game_SetCgListVisibleW458)
                return;
            // ---- visible
            installArena();
            setupGame(3, 1);
            W32(kObj + 0x1C, 0xf0u);
            Game_SetCgListVisibleW458(gptr<void>(kObj), 5);
            GA2T_CHECK(R32(kObj + 0x1C) == 0xf1u);
            GA2T_CHECK(R32(kObjs + 0 * kObjStride + 0x10) == 0u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x10) == 0x20000000u);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == 0u);
            W32(kObjs + 1 * kObjStride + 0x10, 0xffffffffu);
            Game_SetCgListVisibleW458(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObj + 0x1C) == 0xf0u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x10) == 0xdfffffffu);
            W32(kObj + 0x1C, 0xffffffffu);
            Game_SetCgListVisibleW458(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObj + 0x1C) == 0xfffffffeu);
            W32(kObj + 0x10, 2);
            W32(kObjs + 2 * kObjStride + 0x10, 0x20000000u);
            W32(kObjs + 1 * kObjStride + 0x10, 0x20000000u);
            Game_SetCgListVisibleW458(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == 0u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x10) == 0x20000000u);
            W32(kObj + 8, kList);
            W32(kObj + 0x1C, 0u);
            W32(kObjs + 0x10, 0u);
            Game_SetCgListVisibleW458(gptr<void>(kObj), 1);
            GA2T_CHECK(R32(kObj + 0x1C) == 1u);
            GA2T_CHECK(R32(kObjs + 0x10) == 0u && R32(kObjs + 1 * kObjStride + 0x10) == 0x20000000u);

            // ---- positions
            installArena();
            setupGame(3, 0);
            WF(kObj + 0x14, 1.5f);
            WF(kObj + 0x18, -2.0f);
            Game_SetCgListPositionsW458(gptr<void>(kObj), 10.0f, 0.25f);
            for (uint32_t i = 0; i < 3; ++i)
            {
                GA2T_CHECK(RF(kObjs + i * kObjStride + 0x3c) == 8.5f);
                GA2T_CHECK(RF(kObjs + i * kObjStride + 0x40) == 2.25f);
            }
            W32(kObj + 8, kList);
            W32(kObjs + 2 * kObjStride + 0x3c, 0u);
            Game_SetCgListPositionsW458(gptr<void>(kObj), 7.0f, 7.0f);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x3c) == 0u);

            // ---- floats at +0x54: (0, 0, value)
            installArena();
            setupGame(2, 0);
            for (uint32_t i = 0; i < 2; ++i)
            {
                WF(kObjs + i * kObjStride + 0x54, 9.0f);
                WF(kObjs + i * kObjStride + 0x58, 9.0f);
            }
            Game_SetCgListFloats54W458(gptr<void>(kObj), 0.625f);
            for (uint32_t i = 0; i < 2; ++i)
            {
                GA2T_CHECK(R32(kObjs + i * kObjStride + 0x54) == 0u);
                GA2T_CHECK(R32(kObjs + i * kObjStride + 0x58) == 0u);
                GA2T_CHECK(RF(kObjs + i * kObjStride + 0x5c) == 0.625f);
            }
            W32(kObj + 8, kList);
            WF(kObjs + 0x5c, 3.0f);
            Game_SetCgListFloats54W458(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObjs + 0x5c) == 3.0f);

            // ---- colour
            installArena();
            setupGame(3, 2);
            W32(kObjs + 2 * kObjStride + 0x38, 0x44112233u);
            for (uint32_t i = 0; i < 4; ++i)
                *mem(kOut + i) = 0xee;
            GA2T_CHECK(Game_GetCgListColorW458(gptr<void>(kObj), gptr<uint8_t>(kOut)) == 1u);
            GA2T_CHECK(*mem(kOut + 3) == 0x44 && *mem(kOut + 0) == 0x11 && *mem(kOut + 1) == 0x22 && *mem(kOut + 2) == 0x33);
            W32(kObj + 0x10, 0);
            W32(kList, 0u);
            GA2T_CHECK(Game_GetCgListColorW458(gptr<void>(kObj), gptr<uint8_t>(kOut)) == 0u);

            installArena();
            setupGame(3, 0);
            W32(kList + 4, cgObj(1, 5));
            W32(kObjs + 1 * kObjStride + 0x38, 0x01020304u);
            Game_SetCgListColorW458(gptr<void>(kObj), 0x44332211u);
            GA2T_CHECK(R32(kObjs + 0 * kObjStride + 0x38) == 0x44112233u);
            GA2T_CHECK(R32(kObjs + 1 * kObjStride + 0x38) == 0x01020304u);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x38) == 0x44112233u);
            W32(kObj + 8, kList);
            W32(kObjs + 0x38, 0x0badc0deu);
            Game_SetCgListColorW458(gptr<void>(kObj), 0x01010101u);
            GA2T_CHECK(R32(kObjs + 0x38) == 0x0badc0deu);
        }

        void testThreeLists()
        {
            if constexpr (!kOnDisc_Game_SetThreeCgListsVisible)
                return;
            installArena();
#if GA2_FAMILY_IS(C)
            constexpr uint32_t offs[3] = {0x998, 0x9BC, 0x9E0};
            constexpr uint32_t mgrOff = 0x500;
#else
            constexpr uint32_t offs[3] = {0x890, 0x8B4, 0x8D8};
            constexpr uint32_t mgrOff = 0x460;
#endif
            W32(kData_GamePtr_2cca6c, kGame);
            W32(kGame + mgrOff, kMgr);
            for (uint32_t l = 0; l < 3; ++l)
            {
                const uint32_t list = kObj + offs[l];
                const uint32_t arr = kList + l * 0x100u;
                W32(list + 4, arr);
                W32(list + 8, arr + 4);
                W32(list + 0x10, 0u);
                W32(list + 0x1C, 0xf0u);
                W32(arr, cgObj(l, 0));
                W32(kObjs + l * kObjStride + 0x10, 0u);
            }
            Game_SetThreeCgListsVisible(gptr<void>(kObj), 7);
            for (uint32_t l = 0; l < 3; ++l)
            {
                GA2T_CHECK(R32(kObj + offs[l] + 0x1C) == 0xf1u);
                GA2T_CHECK(R32(kObjs + l * kObjStride + 0x10) == 0x20000000u);
            }
            Game_SetThreeCgListsVisible(gptr<void>(kObj), 0);
            for (uint32_t l = 0; l < 3; ++l)
            {
                GA2T_CHECK(R32(kObj + offs[l] + 0x1C) == 0xf0u);
                GA2T_CHECK(R32(kObjs + l * kObjStride + 0x10) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------------ points
        void vec(uint32_t a, float x, float y, float z, float w)
        {
            WF(a, x);
            WF(a + 4, y);
            WF(a + 8, z);
            WF(a + 12, w);
        }
        bool eq4Bits(uint32_t a, float x, float y, float z, float w)
        {
            return R32(a) == bitsOf(x) && R32(a + 4) == bitsOf(y) && R32(a + 8) == bitsOf(z) && R32(a + 12) == bitsOf(w);
        }

        constexpr uint32_t kInner = 0x00830000u, kEntries = 0x00831000u, kEntry = 0x00832000u, kTable = 0x00833000u,
                           kRecord = 0x00834000u, kObject = 0x00835000u, kX = 0x00836000u, kSubRec = 0x00840000u;

        // The Common_CurrentRecordWord4 chain of the object's word `innerWord`: ends at an object (+0x20 -> kX).
        void buildChain(uint32_t innerWord)
        {
            W32(kObj + innerWord, kInner);
            W32(kInner + 0x44, kEntries);
            W32(kInner + 0x50, 2);
            W32(kEntries + 2 * 4, kEntry);
            W32(kEntry, 3);
            W32(kInner + 0x24, kTable);
            W32(kTable + 3 * 4, kRecord);
            W32(kRecord + 4, kObject);
            W32(kObject + 0x20, kX);
            vec(kX + 0x18, 0.5f, -1.25f, 8.0f, 0.0f);
            WF(kX + 0x24, 12.5f);
        }

        // The six planes at game + 0x460 and the global game pointer.
        void setupPlanes()
        {
            W32(kData_GamePtr_2cca6c, kGame);
            for (uint32_t p = 0; p < 6; ++p)
                vec(kGame + 0x460 + p * 0x10, 0.0f, 0.0f, 0.0f, 0.0f);
        }

        void testPointsB()
        {
            if constexpr (!kOnDisc_Game_ComputeObjectPoint)
                return;
#if GA2_FAMILY_IS(A)
            return;
#else
#if GA2_FAMILY_IS(C)
            constexpr uint32_t kState = 0x14, kSub = 0x790, kRecW = 0x76C, kMat = 0x870;
#else
            constexpr uint32_t kState = 0xA, kSub = 0x6B0, kRecW = 0x68C, kMat = 0x780;
#endif
            installArena();
            R5900Context &c = installContext();
            (void)c;
            // state 10: Game_ComputeWorldPoint of the embedded object (matrix rows of the record: identity, no w row)
            W32(kObj + 0x16C, kState);
            W32(kObj + kSub + 0x58, kSubRec);
            vec(kObj + kSub + 0x40, 1.0f, 2.0f, 3.0f, 4.0f);
            vec(kSubRec + kMat + 0x00, 1.0f, 0.0f, 0.0f, 0.0f);
            vec(kSubRec + kMat + 0x10, 0.0f, 1.0f, 0.0f, 0.0f);
            vec(kSubRec + kMat + 0x20, 0.0f, 0.0f, 1.0f, 0.0f);
            vec(kSubRec + kMat + 0x30, 0.0f, 0.0f, 0.0f, 0.0f);
            vec(kSubRec + 0x190, 10.0f, 20.0f, 30.0f, 40.0f);
            vec(kOut, 99.0f, 99.0f, 99.0f, 99.0f);
            Game_ComputeObjectPoint(gptr<void>(kObj), gptr<void>(kOut));
            GA2T_CHECK(eq4Bits(kOut, 11.0f, 22.0f, 33.0f, 1.0f));
            // another state: vector at +0x190 plus the translation of the record object's object
            buildChain(kRecW);
            vec(kObj + 0x190, 100.0f, 200.0f, 300.0f, 400.0f);
            vec(kOut, 99.0f, 99.0f, 99.0f, 99.0f);
            for (uint32_t s : {0u, 1u, kState + 1u, kState - 1u, 0x80000000u + kState})
            {
                W32(kObj + 0x16C, s);
                vec(kOut, 99.0f, 99.0f, 99.0f, 99.0f);
                Game_ComputeObjectPoint(gptr<void>(kObj), gptr<void>(kOut));
                GA2T_CHECK(eq4Bits(kOut, 100.5f, 198.75f, 308.0f, 1.0f));
            }
#endif
        }

        void testPointsA()
        {
            if constexpr (!kOnDisc_Game_ComputeObjectPointByRange)
                return;
#if !GA2_FAMILY_IS(A)
            return;
#else
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(0x01f00000);
            setupPlanes();
            buildChain(0x62C);
            W32(kObj + 0x650 + 0x58, kSubRec);
            vec(kObj + 0x650 + 0x40, 1.0f, 2.0f, 3.0f, 4.0f);
            vec(kSubRec + 0x180, 10.0f, 20.0f, 30.0f, 40.0f);
            vec(kObj + 0x180, 100.0f, 200.0f, 300.0f, 400.0f);
            WF(kObj + 0x680, -7.25f);
            // the range base of the word at +0x168: 10..49 -> 10 selects the embedded object; others the record chain
            for (int32_t v = -2; v < 100; ++v)
            {
                W32(kObj + 0x168, static_cast<uint32_t>(v));
                const bool ten = v >= 10 && v <= 49;
                vec(kOut, 99.0f, 99.0f, 99.0f, 99.0f);
                Game_ComputeObjectPointByRange(gptr<void>(kObj), gptr<void>(kOut));
                if (ten)
                    GA2T_CHECK(eq4Bits(kOut, 11.0f, 22.0f, 33.0f, 1.0f));
                else
                    GA2T_CHECK(eq4Bits(kOut, 100.5f, 198.75f, 308.0f, 1.0f));
                GA2T_CHECK(Game_GetFloatByRange168(gptr<void>(kObj)) == (ten ? -7.25f : 12.5f));
            }
            // the plane test: all planes zero -> 1 when limit >= 0; plane 3 = x: the point's x (11 or 100.5) against the limit
            vec(kGame + 0x460 + 3 * 0x10, 1.0f, 0.0f, 0.0f, 0.0f);
            W32(kObj + 0x168, 20u); // range base 10: limit -7.25, point x = 11
            GA2T_CHECK(Game_TestObjectInPlanes(gptr<void>(kObj)) == 0);
            WF(kObj + 0x680, 11.0f);
            GA2T_CHECK(Game_TestObjectInPlanes(gptr<void>(kObj)) == 1);
            WF(kObj + 0x680, 10.9375f);
            GA2T_CHECK(Game_TestObjectInPlanes(gptr<void>(kObj)) == 0);
            W32(kObj + 0x168, 5u); // other: limit 12.5 (record object float), point x = 100.5
            GA2T_CHECK(Game_TestObjectInPlanes(gptr<void>(kObj)) == 0);
            vec(kGame + 0x460 + 3 * 0x10, 0.0f, 0.0f, 0.0f, 0.0f);
            GA2T_CHECK(Game_TestObjectInPlanes(gptr<void>(kObj)) == 1);
            vec(kGame + 0x460 + 5 * 0x10, 0.0f, 1.0f, 0.0f, 0.0f); // plane 5: y = 198.75 > 12.5
            GA2T_CHECK(Game_TestObjectInPlanes(gptr<void>(kObj)) == 0);
            vec(kGame + 0x460 + 5 * 0x10, 0.0f, 0.0f, 0.0f, 1.0f); // plane 5: w of the point is 1.0 <= 12.5
            GA2T_CHECK(Game_TestObjectInPlanes(gptr<void>(kObj)) == 1);
#endif
        }

        // ------------------------------------------------------------------------------------- range transitions
        void testRangeTransition()
        {
            if constexpr (!kOnDisc_Game_CheckRange168Transition)
                return;
            installArena();
            W32(kData_GamePtr_2cca6c, kGame);
            constexpr int32_t kId = 5;
            // representative words of each range base (0, 1, 10, 50, 51, 60, 70, -1)
            struct Rep { uint32_t word; int32_t base; };
            const Rep reps[] = {{0, 0}, {3, 1}, {20, 10}, {50, 50}, {52, 51}, {65, 60}, {75, 70}, {100, -1}};
            W32(kGame + 0x174 + kId * 4, kRec);
            W32(kRec + 0x364, 1u);
            for (uint32_t flag = 0; flag < 2; ++flag)
                for (const Rep &own : reps)
                    for (const Rep &tgt : reps)
                    {
                        W32(kGame + 0x54C, flag * 7u);
                        W32(kObj + 0x168, own.word);
                        W32(kRec + 0x168, tgt.word);
                        int32_t expect;
                        if (flag == 0)
                        {
                            const bool special = own.base == 1 || own.base == 60 || own.base == 0 || own.base == 50 || own.base == 51;
                            expect = special ? (tgt.base == 10) : (tgt.base != 10);
                        }
                        else if (own.base == 1 || own.base == 0)
                        {
                            expect = tgt.base == 50 ? 1 : (tgt.base == 51);
                        }
                        else
                        {
                            expect = tgt.base == 1 ? 1 : (tgt.base == 0);
                        }
                        GA2T_CHECK(Game_CheckRange168Transition(gptr<void>(kObj), kId) == expect);
                    }
            // the object already has that word value
            W32(kGame + 0x54C, 0u);
            W32(kObj + 0x168, static_cast<uint32_t>(kId));
            W32(kRec + 0x168, 20u);
            GA2T_CHECK(Game_CheckRange168Transition(gptr<void>(kObj), kId) == 0);
            // no record for the id, and a record whose +0x364 is zero
            W32(kObj + 0x168, 0u);
            GA2T_CHECK(Game_CheckRange168Transition(gptr<void>(kObj), kId) == 1);
            GA2T_CHECK(Game_CheckRange168Transition(gptr<void>(kObj), kId + 1) == 0);
            W32(kRec + 0x364, 0u);
            GA2T_CHECK(Game_CheckRange168Transition(gptr<void>(kObj), kId) == 0);
        }

        // ------------------------------------------------------------------------------------------- pair animation
        void testPairAnim()
        {
            if constexpr (!kOnDisc_Game_StepCgPairAnim)
                return;
            installArena();
            W32(kData_GamePtr_2cca6c, kGame);
            auto setup = [&](float time, float dur, uint32_t idx) {
                installArena();
                WF(kObj + 0x84, time);
                WF(kObj + 0x80, dur);
                WF(kObj + 0x70, 10.0f);
                WF(kObj + 0x74, 20.0f);
                WF(kObj + 0x78, 30.0f);
                WF(kObj + 0x7C, 60.0f);
                W32(kObj + 0x9C, idx);
                W32(kObj + 0x4C, kMgr);
                WF(kObj + 0x88, 100.0f);
                WF(kObj + 0x8C, 200.0f);
                W32(kObj + 0xA4, 0u);
                W32(kObj + 0x50, cgObj(0, 0));
                W32(kObj + 0x54, cgObj(1, 0));
                WF(kObj + 0x58, 1.0f); // slot 0
                WF(kObj + 0x5C, 2.0f);
                WF(kObj + 0x60, 3.0f); // slot 1
                WF(kObj + 0x64, 4.0f);
            };
            // blend: time 0 + 0.5 over a duration of 2: fraction 0.25 into slot 1 (0x60, 0x64): 10*0.25 + 30*0.75, 20*0.25 + 60*0.75
            setup(0.0f, 2.0f, 1);
            Game_StepCgPairAnim(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObj + 0x84) == 0.5f);
            GA2T_CHECK(RF(kObj + 0x60) == 25.0f && RF(kObj + 0x64) == 50.0f);
            GA2T_CHECK(RF(kObj + 0x58) == 1.0f && RF(kObj + 0x5C) == 2.0f);
            GA2T_CHECK(RF(kObjs + 0x3c) == 101.0f && RF(kObjs + 0x40) == 202.0f);
            GA2T_CHECK(RF(kObjs + kObjStride + 0x3c) == 125.0f && RF(kObjs + kObjStride + 0x40) == 250.0f);
            // slot 0 and the clamped time: 1.8 + 0.5 > 2, the fraction is 1: slot 0 = (10, 20), time 2
            setup(1.8f, 2.0f, 0);
            Game_StepCgPairAnim(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObj + 0x84) == 2.0f);
            GA2T_CHECK(RF(kObj + 0x58) == 10.0f && RF(kObj + 0x5C) == 20.0f);
            GA2T_CHECK(RF(kObjs + 0x3c) == 110.0f && RF(kObjs + 0x40) == 220.0f);
            GA2T_CHECK(RF(kObjs + kObjStride + 0x3c) == 103.0f && RF(kObjs + kObjStride + 0x40) == 204.0f);
            // time already at the duration, or a delta that is not positive: no blend, the positions are still applied
            const float cases[][3] = {{2.0f, 2.0f, 0.5f}, {3.0f, 2.0f, 0.5f}, {1.0f, 2.0f, 0.0f}, {1.0f, 2.0f, -0.5f}};
            for (const auto &cs : cases)
            {
                setup(cs[0], cs[1], 1);
                Game_StepCgPairAnim(gptr<void>(kObj), cs[2]);
                GA2T_CHECK(RF(kObj + 0x84) == cs[0]);
                GA2T_CHECK(RF(kObj + 0x58) == 1.0f && RF(kObj + 0x60) == 3.0f);
                GA2T_CHECK(RF(kObjs + 0x3c) == 101.0f && RF(kObjs + 0x40) == 202.0f);
                GA2T_CHECK(RF(kObjs + kObjStride + 0x3c) == 103.0f && RF(kObjs + kObjStride + 0x40) == 204.0f);
            }
            // a zero entry is skipped
            setup(2.0f, 2.0f, 1);
            W32(kObj + 0x50, 0u);
            Game_StepCgPairAnim(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(R32(kObjs + 0x3c) == 0u);
            GA2T_CHECK(RF(kObjs + kObjStride + 0x3c) == 103.0f);
#if GA2_FAMILY_IS(C)
            // eigou-1: with the word at +0xa4 equal to 6 the slot other than the +0x9c one is recomputed from it first:
            // (slot_idx + (+0x70, +0x74)) - (+0x78, +0x7c)
            setup(2.0f, 2.0f, 1);
            W32(kObj + 0xA4, 6u);
            Game_StepCgPairAnim(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObj + 0x58) == 3.0f + 10.0f - 30.0f && RF(kObj + 0x5C) == 4.0f + 20.0f - 60.0f);
            GA2T_CHECK(RF(kObjs + 0x3c) == 100.0f + (3.0f + 10.0f - 30.0f) && RF(kObjs + 0x40) == 200.0f + (4.0f + 20.0f - 60.0f));
            GA2T_CHECK(RF(kObjs + kObjStride + 0x3c) == 103.0f);
            setup(2.0f, 2.0f, 1);
            W32(kObj + 0xA4, 5u);
            Game_StepCgPairAnim(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObj + 0x58) == 1.0f && RF(kObjs + 0x3c) == 101.0f);
#endif
        }

        // -------------------------------------------------------------------------------------------- swing
        void testSwing()
        {
            if constexpr (!kOnDisc_Game_StepSwingRotation)
                return;
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kPos = 0x1BC, kTarget = 0x1C0, kVel = 0x1C4, kMat = 0x750, kAxis = 0x190;
#elif GA2_FAMILY_IS(C)
            constexpr uint32_t kPos = 0x1CC, kTarget = 0x1D0, kVel = 0x1D4, kMat = 0x8B0, kAxis = 0x1A0;
#else
            constexpr uint32_t kPos = 0x1CC, kTarget = 0x1D0, kVel = 0x1D4, kMat = 0x7C0, kAxis = 0x1A0;
#endif
            const float piHalf = fromBits(0x3FC90FDAu);
            struct Case { float pos, target, vel, dt; };
            // each case's expectation is derived by hand in the comments of the checks below
            auto run = [&](const Case &c, float expectPos, float expectVel, bool rebuilt) {
                installArena();
                R5900Context &ctx = installContext();
                ctx.r[29] = _mm_cvtsi64_si128(0x01f00000);
                WF(kObj + kPos, c.pos);
                WF(kObj + kTarget, c.target);
                WF(kObj + kVel, c.vel);
                vec(kObj + kAxis, 0.0f, 0.0f, 1.0f, 0.0f);
                for (uint32_t i = 0; i < 16; ++i)
                    WF(kObj + kMat + i * 4, 77.0f);
                Game_StepSwingRotation(gptr<void>(kObj), c.dt);
                GA2T_CHECK(R32(kObj + kPos) == bitsOf(expectPos));
                GA2T_CHECK(R32(kObj + kVel) == bitsOf(expectVel));
                if (!rebuilt)
                {
                    for (uint32_t i = 0; i < 16; ++i)
                        GA2T_CHECK(RF(kObj + kMat + i * 4) == 77.0f);
                    return;
                }
                // the matrix: identity rows, with the 3x3 part replaced by the quaternion's matrix (library functions)
                const uint32_t q = 0x008a0000u, em = 0x008a1000u;
                vec(em, 1.0f, 0.0f, 0.0f, 0.0f);
                vec(em + 0x10, 0.0f, 1.0f, 0.0f, 0.0f);
                vec(em + 0x20, 0.0f, 0.0f, 1.0f, 0.0f);
                vec(em + 0x30, 0.0f, 0.0f, 0.0f, 1.0f);
                vec(kOut, 0.0f, 0.0f, 1.0f, 0.0f);
                Axl_QuatIdentity(gptr<float>(q));
                Axl_AxisAngleToQuat(gptr<float>(q), gptr<float>(kOut), RF(kObj + kPos));
                Axl_QuatToMatrix(gptr<float>(em), gptr<float>(q));
                for (uint32_t i = 0; i < 16; ++i)
                    GA2T_CHECK(R32(kObj + kMat + i * 4) == R32(em + i * 4));
            };
            // already at the target (|p - t| <= 1e-4): nothing happens
            run({0.5f, 0.50005f, 0.25f, 0.5f}, 0.5f, 0.25f, false);
            // p = 0.125, t = 0 (not below 0): p < t * 0.5 is false, so the acceleration is -dt: v = 0 - 0.5, step = -0.25,
            // p = -0.125; the step crossed zero: v halves to -0.25 (not below 0.1)
            run({0.125f, 0.0f, 0.0f, 0.5f}, -0.125f, -0.25f, true);
            // p = 2, t = 8: 2 < 4: +dt; v = 0.5 + 1 = 1.5, step = 1.5, p = 3.5 > 1.0996 so v = 1.5 - 15 = -13.5; clamped to +pi/2
            run({2.0f, 8.0f, 0.5f, 1.0f}, piHalf, -13.5f, true);
            // p = -2, t = -8: t < 0; -2 < -4 is false: -dt; v = 0 - 1, step = -1, p = -3 -> v = -1 + 10 = 9; clamped to -pi/2
            run({-2.0f, -8.0f, 0.0f, 1.0f}, -piHalf, 9.0f, true);
            // p = -6, t = -8: t < 0 and -6 < -4 is true: +dt; v = 1, step = 1, p = -5 -> v = 1 - 10 = -9; clamped to -pi/2
            run({-6.0f, -8.0f, 0.0f, 1.0f}, -piHalf, -9.0f, true);
            // t >= 0 with p >= t * 0.5: -dt (t = 1, p = 1: 1 < 0.5 false): v = 0.25 - 0.5 = -0.25, step = -0.125, p = 0.875
            run({1.0f, 1.0f + 0.001f, 0.25f, 0.5f}, 0.875f, -0.25f, true);
            // small speed after a zero crossing: p = 0.001, t = 0: -dt (0.1): v = -0.1, step = -0.01, p = -0.009 (crossed): v = -0.05
            // (below 0.1): p = v = 0
            run({0.001f, 0.0f, 0.0f, 0.1f}, 0.0f, 0.0f, true);
        }

        // ------------------------------------------------------------------------------------------- rotation damping
        void testDamping()
        {
            if constexpr (!kOnDisc_Game_DampRotationSpeeds)
                return;
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kFlag = 0x2C0, kA = 0x2C4, kVecOff = 0x2E0, kMat = 0x790;
#elif GA2_FAMILY_IS(C)
            constexpr uint32_t kFlag = 0x320, kA = 0x324, kVecOff = 0x340, kMat = 0x8F0;
#else
            constexpr uint32_t kFlag = 0x30C, kA = 0x310, kVecOff = 0x320, kMat = 0x800;
#endif
            auto setup = [&](float a, float b, float c, float d, uint32_t flag) {
                installArena();
                R5900Context &ctx = installContext();
                ctx.r[29] = _mm_cvtsi64_si128(0x01f00000);
                W32(kObj + kFlag, flag);
                WF(kObj + kA, a);
                WF(kObj + kA + 4, b);
                WF(kObj + kA + 8, c);
                WF(kObj + kA + 12, d);
                vec(kObj + kVecOff, 1.0f, 2.0f, 3.0f, 4.0f);
                vec(kObj + kMat, 1.0f, 0.0f, 0.0f, 0.0f);
                vec(kObj + kMat + 0x10, 0.0f, 1.0f, 0.0f, 0.0f);
                vec(kObj + kMat + 0x20, 0.0f, 0.0f, 1.0f, 0.0f);
                vec(kObj + kMat + 0x30, 0.0f, 0.0f, 0.0f, 1.0f);
            };
            // flag clear: nothing changes
            setup(0.8f, 0.4f, 0.2f, 0.6f, 0u);
            Game_DampRotationSpeeds(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObj + kA) == 0.8f && RF(kObj + kA + 12) == 0.6f && R32(kObj + kFlag) == 0u);
            // k = 0.5: every value halves; the matrix is rotated by Z (c * k), X (a * k), Y (b * k) in this order
            setup(0.8f, 0.4f, 0.2f, 0.6f, 1u);
            Game_DampRotationSpeeds(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObj + kA) == 0.4f && RF(kObj + kA + 4) == 0.2f && RF(kObj + kA + 8) == 0.1f && RF(kObj + kA + 12) == 0.3f);
            GA2T_CHECK(R32(kObj + kFlag) == 1u);
            {
                const uint32_t em = 0x008a1000u;
                vec(em, 1.0f, 0.0f, 0.0f, 0.0f);
                vec(em + 0x10, 0.0f, 1.0f, 0.0f, 0.0f);
                vec(em + 0x20, 0.0f, 0.0f, 1.0f, 0.0f);
                vec(em + 0x30, 0.0f, 0.0f, 0.0f, 1.0f);
                sceVu0RotMatrixZ(gptr<float>(em), gptr<float>(em), 0.1f * 0.5f);
                sceVu0RotMatrixX(gptr<float>(em), gptr<float>(em), 0.4f * 0.5f);
                sceVu0RotMatrixY(gptr<float>(em), gptr<float>(em), 0.2f * 0.5f);
                for (uint32_t i = 0; i < 16; ++i)
                    GA2T_CHECK(R32(kObj + kMat + i * 4) == R32(em + i * 4));
            }
            // k = 0: values stay; small b and c are zeroed (|v| < 0.01), the sum |b| + |b| + |c| + |d| = 0.08 < 0.1 clears the flag
            // (the first value does not count), and the matrix is untouched
            setup(5.0f, 0.02f, 0.02f, 0.02f, 3u);
            Game_DampRotationSpeeds(gptr<void>(kObj), 0.0f);
            GA2T_CHECK(R32(kObj + kFlag) == 0u);
            GA2T_CHECK(RF(kObj + kA) == 5.0f && RF(kObj + kA + 4) == 0.02f && RF(kObj + kA + 8) == 0.02f && RF(kObj + kA + 12) == 0.02f);
            GA2T_CHECK(RF(kObj + kMat) == 1.0f && RF(kObj + kMat + 0x14) == 1.0f);
            setup(0.005f, 0.005f, 0.005f, 0.5f, 1u);
            Game_DampRotationSpeeds(gptr<void>(kObj), 0.0f);
            GA2T_CHECK(R32(kObj + kA) == 0u && R32(kObj + kA + 4) == 0u && R32(kObj + kA + 8) == 0u);
            GA2T_CHECK(RF(kObj + kA + 12) == 0.5f && R32(kObj + kFlag) == 1u); // sum = 0 + 0 + 0 + 0.5: continues
            // the sum counts the second value twice: b = 0.04, c = d = 0 -> 0.08 < 0.1 clears the flag; b = 0.06 -> 0.12 keeps it
            setup(0.0f, 0.04f, 0.0f, 0.0f, 1u);
            Game_DampRotationSpeeds(gptr<void>(kObj), 0.0f);
            GA2T_CHECK(R32(kObj + kFlag) == 0u);
            setup(0.0f, 0.06f, 0.0f, 0.0f, 1u);
            Game_DampRotationSpeeds(gptr<void>(kObj), 0.0f);
            GA2T_CHECK(R32(kObj + kFlag) == 1u);
            // the first value is not part of the sum
            setup(9.0f, 0.0f, 0.0f, 0.0f, 1u);
            Game_DampRotationSpeeds(gptr<void>(kObj), 0.0f);
            GA2T_CHECK(R32(kObj + kFlag) == 0u);
        }

        // -------------------------------------------------------------------------------------------- balloon blend
        void testBalloon()
        {
            if constexpr (!kOnDisc_AdvMode_CBalloonWin_vfn_2)
                return;
#if GA2_FAMILY_IS(C)
            constexpr uint32_t S = 0x18;
#else
            constexpr uint32_t S = 0;
#endif
            const uint32_t kDesc = 0x008b0000u;
            auto setup = [&](float t, float dur, int32_t idx, uint32_t objKind) {
                installArena();
                installContext();
                W32(kObj + 0x48, kMgr);
                WF(kObj + 0x1A4 + S, t);
                WF(kObj + 0x1A0 + S, dur);
                W32(kObj + 0xE0 + S, static_cast<uint32_t>(idx));
                W32(kObj + 0x128 + S, 5u);
                for (uint32_t i = 0; i < 8; ++i)
                {
                    WF(kObj + 0x104 + S + 4 + i * 4, 1.0f + i);              // start record floats
                    WF(kObj + 0x128 + S + 4 + i * 4, 11.0f + 3.0f * i);      // end record floats
                    WF(kObj + 0xE0 + S + 4 + i * 4, -1.0f);
                }
                for (uint32_t i = 0; i < 7; ++i)
                {
                    WF(kObj + 0x168 + S + i * 4, 100.0f + i);
                    WF(kObj + 0x184 + S + i * 4, 200.0f + 5.0f * i);
                    WF(kObj + 0x14C + S + i * 4, -2.0f);
                }
                for (uint32_t i = 0; i < 4; ++i)
                {
                    const uint32_t a = kObjs + i * kObjStride;
                    W32(a + 8, objKind);
                    W32(a + 0x28, kDesc);
                    W32(kObj + 0x50 + i * 4, a);
                }
                W32(kDesc + 0xC, 120u);
                W32(kDesc + 0xE - 2, 120u << 16 | 120u); // halfwords at +0xc and +0xe
                for (uint32_t i = 0; i < 100; ++i)
                {
                    const int16_t sample = static_cast<int16_t>(i * 40);
                    std::memcpy(mem(kData_CurveTable + (600u + i) * 2u), &sample, 2);
                }
            };
            // t < 0: the blend is not touched; index 1, float at +0x100 is 0 (R7 = 0): a visible object is hidden
            setup(-1.0f, 2.0f, 1, 0);
            WF(kObj + 0x100 + S, 0.0f);
            W32(kObjs + kObjStride + 0x10, 0x20000000u);
            AdvMode_CBalloonWin_vfn_2(gptr<void>(kObj), 0.25f);
            GA2T_CHECK(RF(kObj + 0x1A4 + S) == -1.0f);
            GA2T_CHECK(RF(kObj + 0xE4 + S) == -1.0f && RF(kObj + 0x14C + S) == -2.0f);
            GA2T_CHECK(R32(kObjs + kObjStride + 0x10) == 0u);
            // an invisible object stays as it is
            W32(kObjs + kObjStride + 0x10, 0x00000040u);
            AdvMode_CBalloonWin_vfn_2(gptr<void>(kObj), 0.25f);
            GA2T_CHECK(R32(kObjs + kObjStride + 0x10) == 0x40u);
            // a negative index does nothing at the end
            setup(-1.0f, 2.0f, -1, 0);
            WF(kObj + 0x100 + S, 0.0f);
            W32(kObjs + 0x10, 0x20000000u);
            W32(kObjs + kObjStride + 0x10, 0x20000000u);
            AdvMode_CBalloonWin_vfn_2(gptr<void>(kObj), 0.25f);
            GA2T_CHECK(R32(kObjs + 0x10) == 0x20000000u && R32(kObjs + kObjStride + 0x10) == 0x20000000u);
            // t = 0.25 + 0.25 = 0.5 of 2: x = 0.25; each blended float is start + (end - start) * f
            for (float t0 : {0.25f, 0.0f})
            {
                setup(t0, 2.0f, 2, 0);
                WF(kObj + 0x124 + S, 0.0f); // start record float 7 = 0 and end float 7 = 0: R7 stays 0
                WF(kObj + 0x148 + S, 0.0f);
                const float dt = t0 == 0.0f ? 0.0f : 0.25f;
                W32(kObjs + 2 * kObjStride + 0x10, 0x20000000u);
                AdvMode_CBalloonWin_vfn_2(gptr<void>(kObj), dt);
                const float f = Cg_SampleCurve((t0 + dt) / 2.0f, 6);
                GA2T_CHECK(f != 0.0f || t0 == 0.0f);
                GA2T_CHECK(RF(kObj + 0x1A4 + S) == t0 + dt);
                for (uint32_t i = 0; i < 7; ++i)
                {
                    const float a = 1.0f + i, b = 11.0f + 3.0f * i;
                    GA2T_CHECK(RF(kObj + 0xE4 + S + i * 4) == a + (b - a) * f);
                }
                GA2T_CHECK(RF(kObj + 0x100 + S) == 0.0f);
                for (uint32_t i = 0; i < 7; ++i)
                {
                    const float a = 100.0f + i, b = 200.0f + 5.0f * i;
                    GA2T_CHECK(RF(kObj + 0x14C + S + i * 4) == a + (b - a) * f);
                }
                GA2T_CHECK(R32(kObj + 0xE0 + S) == 2u);
                GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == 0u); // index 2, float 0: hidden
            }
            // finished: t + dt >= duration: t = -1, the blend records are copies of the end records; float 7 = 17 (end) != 0:
            // index 5 (the end record's index word) names the object at +0x50 + 4 * 5, which holds no object (0)
            setup(1.9f, 2.0f, 1, 0);
            AdvMode_CBalloonWin_vfn_2(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(kObj + 0x1A4 + S) == -1.0f);
            GA2T_CHECK(R32(kObj + 0xE0 + S) == 5u);
            for (uint32_t i = 0; i < 8; ++i)
                GA2T_CHECK(RF(kObj + 0xE4 + S + i * 4) == 11.0f + 3.0f * i);
            for (uint32_t i = 0; i < 7; ++i)
                GA2T_CHECK(RF(kObj + 0x14C + S + i * 4) == 200.0f + 5.0f * i);
            // the end record's index 2 and float 7 != 0: a hidden object is shown, its (kind 4) time = duration * float 7
            setup(1.9f, 2.0f, 1, 4);
            W32(kObj + 0x128 + S, 2u);
            W32(kObjs + 2 * kObjStride + 0x10, 0u);
            AdvMode_CBalloonWin_vfn_2(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == (0x20000000u | 0x800u));
            const float dur = static_cast<float>(120) * fromBits(0x3c888888u);
            GA2T_CHECK(RF(kObjs + 2 * kObjStride + 0x30) == dur); // the stored time is limited to the duration (dur * 32 > dur)
            // already visible: stays visible, time still set
            W32(kObjs + 2 * kObjStride + 0x10, 0x20000000u);
            WF(kObjs + 2 * kObjStride + 0x30, 0.0f);
            setup(1.9f, 2.0f, 1, 4);
            W32(kObj + 0x128 + S, 2u);
            W32(kObjs + 2 * kObjStride + 0x10, 0x20000000u);
            AdvMode_CBalloonWin_vfn_2(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(R32(kObjs + 2 * kObjStride + 0x10) == (0x20000000u | 0x800u));
        }
    } // namespace

    int runWt3Points()
    {
        installArena();
        const int before = counters().failures;
        testPointsB();
        testPointsA();
        testRangeTransition();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt3Points);

    int runWt3Anim()
    {
        installArena();
        const int before = counters().failures;
        installContext();
        testPairAnim();
        testSwing();
        testDamping();
        testBalloon();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt3Anim);

    int runWt3Accessors()
    {
        installArena();
        const int before = counters().failures;
        testAccessors();
        testSlotLookups();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt3Accessors);

    int runWt3CgList()
    {
        installArena();
        const int before = counters().failures;
        testSelectEntry();
        testCgListW458();
        testThreeLists();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt3CgList);
} // namespace tests
GA2_END_DISC_NS

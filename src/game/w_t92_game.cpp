// Small functions of the game proper (wave t92): the scene object reset from a script record C02931 (eigou-1 only), the in-order
// walk of the map at +8 that applies C03220 to every value, C03225, and the sound channel helpers C04396 / C04397. Names are
// descriptive (the sound ones from the strings they print).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t88.h"
#include "ga2/data_addr_wave_t92.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c9060; cluster C02931
// Resets a scene object from the script record self: the object slot is the table word Game_GetTableWord174(game, index) where index
// is the first byte-pair value Common_GetIndexedByte2B(self, 0) when it is not negative; for a negative one the game's word +0x5fc
// is the index when positive, and with no slot (0) otherwise. The game pointer (the global kData_GamePtr_2cca6c_t92) is read where the
// listing reads it. The three floats Common_GetTableFloat(self, 0 / 1 / 2) are x / y / z of Game_ResetSceneObject_C02172(x, y, z,
// slot, 1). Returns 0.
int32_t Game_ResetSceneObjectFromScript_C02931(gptr<void> self)
{
    const int32_t index = Common_GetIndexedByte2B(self, 0u);
    uint32_t slot;
    if (index >= 0)
    {
        slot = Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c_t92)), index);
    }
    else
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c_t92));
        const int32_t fallback = field<int32_t>(game, 0x5FC);
        slot = fallback > 0 ? Game_GetTableWord174(game, fallback) : 0u;
    }
    const float x = Common_GetTableFloat(gptr<uint32_t>(self.addr), 0);
    const float y = Common_GetTableFloat(gptr<uint32_t>(self.addr), 1);
    const float z = Common_GetTableFloat(gptr<uint32_t>(self.addr), 2);
    Game_ResetSceneObject_C02172(x, y, z, gptr<void>(slot), 1u);
    return 0;
}
#endif

// orig zettai 0x001cbc90, mugen-1 0x001e3798, mugen-2 0x001cd730, eigou-1 0x001ed6d8, eigou-2 0x001e4378; cluster C03225
// Walks the red-black tree whose header is the word +8 of self (the usual std::map node layout: left +8 / parent +4 / right +0xc,
// the leftmost node is the header's +8) from the leftmost node to the header (the successor step is _Rb_tree_increment) and calls
// Game_SkipVectorElementLoops_C03220 with the word +0x14 of every node. The iterator and the end node live in two stack words of the
// original; nothing else is written.
void Game_ForEachNodeSkipVectorElementLoops_C03225(gptr<void> self)
{
    const uint32_t header = field<uint32_t>(self, 8);
    uint32_t node = field<uint32_t>(gptr<void>(header), 8);
    while (node != header)
    {
        Game_SkipVectorElementLoops_C03220(gptr<void>(field<uint32_t>(gptr<void>(node), 0x14)));
        uint32_t next = field<uint32_t>(gptr<void>(node), 0xC);
        if (next != 0u)
        {
            node = next;
            while (field<uint32_t>(gptr<void>(node), 8) != 0u)
                node = field<uint32_t>(gptr<void>(node), 8);
        }
        else
        {
            uint32_t parent = field<uint32_t>(gptr<void>(node), 4);
            if (node == field<uint32_t>(gptr<void>(parent), 0xC))
            {
                do
                {
                    node = parent;
                    parent = field<uint32_t>(gptr<void>(node), 4);
                } while (node == field<uint32_t>(gptr<void>(parent), 0xC));
            }
            if (field<uint32_t>(gptr<void>(node), 0xC) != parent)
                node = parent;
        }
    }
}

// orig zettai 0x00216b00, mugen-1 0x00230330, mugen-2 0x002185b0, eigou-1 0x0023d030, eigou-2 0x002313a0; cluster C04396
// SOUND_GetChannelSPUVolume (the first printed string, "SOUND_GetChannelSPUVolume\n"): the channel is a whole unsigned register that
// must be below 0x30. Above it the diagnostic lines of kData_Str_2e8080_t92, "SPU Channel %d out of range\n" (with the channel) and
// "Must range from 0-47\n" are printed (unused argument registers as 0) and 0x5a5a5a5a is returned. Otherwise the result is the signed
// halfword of the first table (kData_Table_2ce190_t88) at channel * 2 shifted left by 16, or-ed with the sign-extended halfword of the
// second table (kData_Table_2ce1f0_t88) (a negative low halfword sets all upper bits: the listing's OR is not masked).
int32_t Game_SoundGetChannelSpuVolume_C04396(uint64_t channel)
{
    if (!(channel < 0x30u))
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e8080_t92), 0, 0, 0, 0, 0, 0, 0);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e80a0_t92), channel, 0, 0, 0, 0, 0, 0);
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6da0_t92), 0, 0, 0, 0, 0, 0, 0);
        return 0x5A5A5A5A;
    }
    const uint32_t offset = static_cast<uint32_t>(channel) << 1;
    const int32_t high = static_cast<int16_t>(at<uint16_t>(kData_Table_2ce190_t88 + offset));
    const int32_t low = static_cast<int16_t>(at<uint16_t>(kData_Table_2ce1f0_t88 + offset));
    return static_cast<int32_t>((static_cast<uint32_t>(high) << 16) | static_cast<uint32_t>(low));
}

// orig zettai 0x00216d10, mugen-1 0x00230540, mugen-2 0x002187c0, eigou-1 0x0023d240, eigou-2 0x002315b0; cluster C04397
// Searches the streams first..last (whole signed registers) for the first whose Game_SoundGetStreamInfo_C04258 record has the byte
// +0x11 equal to 1 and the word +0x18 (sign-extended, compared with the whole register fileId) equal to fileId, and returns its
// number. Errors: last below first -4, first negative -2, last negative -3, a stream the info call rejects (-1) prints three
// diagnostic lines (the strings ">>>>> Error: SOUND_SetFindStreamFile_ID\n", "Stream Channel (%d) out of range\n" with last, and
// "Call SOUND_SetMaxStreamLimit to allow more\n"; the unused argument registers are passed as 0) and gives -3; no match gives -1.
// The name comes from the first string. The record lives in the original's stack frame (0x80 bytes, record at +0). The original
// returns the stream counter as a whole register, hence the 64-bit result.
int64_t Game_SoundSetFindStreamFileId_C04397(int64_t first, int64_t last, int64_t fileId)
{
    if (last < first)
        return -4;
    if (first < 0)
        return -2;
    if (last < 0)
        return -3;
    ::ga2::GuestFrame frame(0x80); // the original's frame size
    const gptr<void> record(frame.ptr<uint8_t>(0).addr);
    int64_t stream = first;
    do
    {
        if (Game_SoundGetStreamInfo_C04258(stream, record) == -1)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e81f0_t92), 0, 0, 0, 0, 0, 0, 0);
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e7108_t92), static_cast<uint64_t>(last), 0, 0, 0, 0, 0,
                                                      0);
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_2e6c18_t92), 0, 0, 0, 0, 0, 0, 0);
            return -3;
        }
        if (field<uint8_t>(record, 0x11) == 1u &&
            static_cast<int64_t>(static_cast<int32_t>(field<uint32_t>(record, 0x18))) == fileId)
            return stream;
        stream += 1;
    } while (!(last < stream));
    return -1;
}
GA2_END_DISC_NS

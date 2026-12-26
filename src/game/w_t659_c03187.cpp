#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace
{
constexpr uint32_t kReaderSlot[5] = {0u, 0x005093f4u, 0u, 0x00517c84u, 0x0050a874u};
constexpr uint32_t kIdxPath[5] = {0u, 0x003018b0u, 0u, 0x0030ff20u, 0x00302ce0u};
constexpr uint32_t kSection[5] = {0u, 0x003018c8u, 0u, 0x0030ff38u, 0x00302cf8u};
constexpr uint32_t kModelKey[5] = {0u, 0x003018d8u, 0u, 0x0030ff48u, 0x00302d08u};
constexpr uint32_t kChildKey0[5] = {0u, 0x003018e8u, 0u, 0x0030ff58u, 0x00302d18u};
constexpr uint32_t kChildKey1[5] = {0u, 0x00301900u, 0u, 0x0030ff70u, 0x00302d30u};
constexpr uint32_t kChildKey2[5] = {0u, 0x00301918u, 0u, 0x0030ff88u, 0x00302d48u};
constexpr uint32_t kNodeKey0[5] = {0u, 0x002acdb0u, 0u, 0x002b9df8u, 0x002ade30u};
constexpr uint32_t kNodeKey1[5] = {0u, 0x002ace28u, 0u, 0x002b9e70u, 0x002adea8u};
constexpr uint32_t kFinalKey[5] = {0u, 0x00301930u, 0u, 0x0030ffa0u, 0x00302d60u};
}

// orig mugen-1 0x1e0158, eigou-1 0x1ea048, eigou-2 0x1e0cf0; cluster C03187
// Initialize the model collision resource cache and its indexed display objects.
void C03187(gptr<void> self, uint32_t owner, uint32_t obj)
{
    ::ga2::GuestFrame frame(0x60u);
    for (unsigned i = 0; i < 8; ++i)
        w114::save(frame, 0x10u + 8u * i, 16u + i);
    w114::save(frame, 0x50u, w114::kRa);

    store<uint32_t>(self.addr + 0x48u, owner);
    store<uint32_t>(self.addr + 0x4cu, obj);
    for (uint32_t outer = 0; outer < 4u; ++outer)
    {
        const uint32_t row = self.addr + outer * 0x27u * 0x20u;
        for (uint32_t inner = 0; inner < 0x27u; ++inner)
        {
            const uint32_t a = row + inner * 0x20u;
            store<uint32_t>(a + 0x7cu, 0u);
            store<uint32_t>(a + 0x80u, 0u);
            store<uint32_t>(a + 0x84u, 0u);
            store<uint32_t>(a + 0x88u, 0u);
            store<uint32_t>(a + 0x8cu, 0u);
            store<uint32_t>(a + 0x90u, 0u);
            store<uint32_t>(a + 0x94u, 0u);
        }
    }
    for (uint32_t i = 0; i < 4u; ++i)
    {
        store<uint32_t>(self.addr + 0x13f8u + i * 4u, 0u);
        store<uint32_t>(self.addr + 0x1678u + i * 4u, 0u);
    }

    const auto readerMem = C00059(0x14u);
    const gptr<CIdxRead> reader(readerMem.addr);
    CIdxRead_CIdxRead(gptr<void>(reader.addr));
    store<uint32_t>(kReaderSlot[GA2_DISC], reader.addr);
    (void)C00234(gptr<void>(reader.addr), gptr<const char>(kIdxPath[GA2_DISC]), 0u);
    (void)CIdxRead_OpenSection(reader, gptr<const char>(kSection[GA2_DISC]));
    const auto modelPath = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kModelKey[GA2_DISC]), gptr<const char>(0u));
    const auto model = C00546(gptr<void>(owner), modelPath, 0u, 0xdu);
    store<uint32_t>(self.addr + 0x50u, model.addr);
    const auto node0 = Common_AllocSortedNode(gptr<void>(owner), kNodeKey0[GA2_DISC], self.addr, 0u, 0xbu);
    store<uint32_t>(self.addr + 0x54u, node0.addr);
    const auto node1 = Common_AllocSortedNode(gptr<void>(owner), kNodeKey1[GA2_DISC], self.addr, 0u, 0xdu);
    store<uint32_t>(self.addr + 0x58u, node1.addr);
    const auto path1 = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kChildKey0[GA2_DISC]), gptr<const char>(0u));
    store<uint32_t>(self.addr + 0x5cu, C00546(gptr<void>(owner), path1, 0u, 0xeu).addr);

    for (uint32_t i = 0; i < 2u; ++i)
    {
        const auto pathA = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kChildKey1[GA2_DISC]), gptr<const char>(0u));
        store<uint32_t>(self.addr + 0x60u + i * 4u, C00546(gptr<void>(owner), pathA, 0u, 0xeu).addr);
        const auto pathB = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kChildKey2[GA2_DISC]), gptr<const char>(0u));
        store<uint32_t>(self.addr + 0x68u + i * 4u, C00546(gptr<void>(owner), pathB, 0u, 0xeu).addr);
    }

    const auto rect = gptr<float>(frame.addr());
    (void)Cg_GetRect(gptr<void>(owner), gptr<void>(load<uint32_t>(self.addr + 0x6cu)), rect);
    const float dx = (load<float>(rect.addr + 8u) - load<float>(rect.addr)) * 0.5f;
    const float dy = (load<float>(rect.addr + 12u) - load<float>(rect.addr + 4u)) * 0.5f;
    (void)Common_SetPairIfStateBelow2(gptr<void>(owner), gptr<void>(load<uint32_t>(self.addr + 0x6cu)), dx, dy);
    (void)Cg_SetFloats54(0.0f, 0.0f, ::ga2::floatFromBits(0x40490fdau), gptr<void>(owner), gptr<void>(load<uint32_t>(self.addr + 0x6cu)));

    const auto finalPath = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kFinalKey[GA2_DISC]), gptr<const char>(0u));
    store<uint32_t>(self.addr + 0x70u, C00546(gptr<void>(owner), finalPath, 0u, 0xcu).addr);
    store<uint32_t>(self.addr + 0x74u, 0u);
    store<uint32_t>(self.addr + 0x16a4u, 0u);
    store<uint32_t>(self.addr + 0x1688u, 0u);
    store<uint32_t>(self.addr + 0x1698u, 0u);
    store<uint32_t>(self.addr + 0x1694u, 0u);
    store<uint32_t>(self.addr + 0x16a0u, 0u);
    store<uint32_t>(self.addr + 0x169cu, 0u);
}
GA2_END_DISC_NS

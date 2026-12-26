#include "ga2gen.h"

#include "ga2/field.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x287648, mugen-1 0x2a3858, mugen-2 0x289158, eigou-1 0x2b07c8, eigou-2 0x2a48d8; cluster C06323
// Find an existing index by its bounded fixed-string key, or load and return a new one.
gptr<void> Game_LoadIdxLookupByKey_C06323(gptr<void> self, uint64_t pathRegister)
{
    const gptr<const char> path(static_cast<uint32_t>(pathRegister));
    ::ga2::GuestFrame frame(0xb0u);
    w114::save(frame, 0x80u, 16u);
    w114::save(frame, 0x88u, 17u);
    w114::save(frame, 0x90u, 18u);
    w114::save(frame, 0x98u, 19u);
    w114::save(frame, 0xa0u, 31u);
    const uint32_t sp = frame.addr();
    Common_FixString64_Init(gptr<void>(sp));

    if (pathRegister == 0u)
    {
        field<uint8_t>(gptr<void>(sp), 0u) = 0u;
        field<uint8_t>(gptr<void>(sp), 0x41u) = 0u;
    }
    else
    {
        const uint32_t length = Libc_strlen(path);
        const uint8_t copied = static_cast<uint8_t>(length < 0x41u ? length : 0x40u);
        field<uint8_t>(gptr<void>(sp), 0x41u) = copied;
        Libc_memcpy(gptr<void>(sp), path.cast<const void>(), copied);
        field<uint8_t>(gptr<void>(sp), copied) = 0u;
    }

    Game_StrMapFind_C06336(gptr<void>(sp + 0x60u), gptr<void>(self.addr + 4u), gptr<const char>(sp));
    const uint32_t node = field<uint32_t>(gptr<void>(sp + 0x60u), 0u);
    const uint32_t head = field<uint32_t>(self, 8u);
    field<uint32_t>(gptr<void>(sp + 0x70u), 0u) = head;
    field<uint32_t>(gptr<void>(sp + 0x50u), 0u) = node;
    if (node != head)
    {
        const uint32_t object = field<uint32_t>(gptr<void>(node), 0x58u);
        C06179(gptr<void>(sp), 2u);
        return gptr<void>(object);
    }

    C06179(gptr<void>(sp), 2u);
    return Game_LoadIdxReadByKey_C06335(self, path);
}
GA2_END_DISC_NS

// Wave t188, sdk: the memory card library calls (SDK symbol database matches). Each checks the bound flag (-100), polls the
// library semaphore (-200), fills a parameter block and sends one no-wait RPC; on success the function number is stored as the
// pending operation (0), else the semaphore is signalled again (-91). An empty name is -210.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t sx188(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // Offsets in the client block.
    constexpr uint32_t kBound188 = 0x24u, kPointers188 = 0x28u, kParams188 = 0x80u, kNameParams188 = 0xb0u,
                       kReadEnds188 = 0x500u, kPassword188 = 0x5c0u, kResult188 = 0x15c0u;

    // The end functions lie in the gaps before two named ones, at the same distance on every disc.
    constexpr uint32_t kEndInfo188 = kAddr_Sce_mceIntrReadFixAlign_C05349 + 0x408u;  // zettai 0x259748
    constexpr uint32_t kEndPlain188 = kAddr_Sce_mceIntrReadFixAlign_C05349 - 0x490u; // zettai 0x258eb0

    struct Save188
    {
        uint32_t offset;
        unsigned number;
    };
    template <unsigned N>
    void save188(const ::ga2::GuestFrame &frame, const Save188 (&saves)[N])
    {
        for (const Save188 &s : saves)
            w114::save(frame, s.offset, s.number);
    }

    bool bound188() { return at<uint32_t>(kData_McClient_t188 + kBound188) != 0u; }
    int32_t poll188()
    {
#if GA2_DISC_IS(EIGOU_2)
        return PollSema_C07394(sx188(at<uint32_t>(kData_Word_McSema_t188)));
#else
        return PollSema_C05772(sx188(at<uint32_t>(kData_Word_McSema_t188)));
#endif
    }
    void signal188() { (void)SignalSema(sx188(at<uint32_t>(kData_Word_McSema_t188))); }

    // The call and its result: `frame` receives the ninth argument, as the original's stack does.
    int32_t send188(const ::ga2::GuestFrame &frame, uint32_t function, uint32_t params, uint32_t size, uint32_t end,
                    uint32_t endParameter)
    {
        ::ga2::store<uint32_t>(frame.addr(), endParameter);
        const int32_t sent = sceSifCallRpc(gptr<void>(kData_McClient_t188), function, 1u, sx188(params),
                                           static_cast<int64_t>(size), sx188(kData_McClient_t188 + kResult188), 4, sx188(end),
                                           endParameter);
        if (sent == 0)
        {
            at<uint32_t>(kData_Word_McPending_t188) = function;
            return 0;
        }
        signal188();
        return -91;
    }

    // The name test shared by the calls that take a path: the whole register, then its first byte.
    bool emptyName188(uint64_t name)
    {
        return name == 0u || at<int8_t>(static_cast<uint32_t>(name)) == 0;
    }
}

// orig zettai 0x2593f0, mugen-1 0x272ff0, mugen-2 0x25aea0, eigou-1 0x27fd70, eigou-2 0x274060; cluster C05350
// sceMcRead: fd, buffer and size; the data caches of the buffer and of the area for the unaligned ends are written back.
int32_t sceMcRead(uint32_t fd, gptr<void> buffer, int64_t size)
{
    ::ga2::GuestFrame frame(0x90u);
    const Save188 saves[]{{0x60, 21u}, {0x50, 20u}, {0x40, 19u}, {0x30, 18u}, {0x80, 31u}, {0x70, 22u}, {0x20, 17u}, {0x10, 16u}};
    save188(frame, saves);
    if (!bound188())
        return -100;
    if (poll188() < 0)
        return -200;
    const uint32_t params = kData_McClient_t188 + kParams188;
    const uint32_t ends = kData_McClient_t188 + kReadEnds188;
    at<uint32_t>(params) = fd;
    at<uint32_t>(params + 0x18u) = buffer.addr;
    at<uint32_t>(params + 0xcu) = static_cast<uint32_t>(size);
    at<uint32_t>(params + 0x1cu) = ends;
    Sce_SifWriteBackDCache(buffer, size);
    Sce_SifWriteBackDCache(gptr<void>(ends), 0xc0);
    return send188(frame, 5u, params, 0x30u, kAddr_Sce_mceIntrReadFixAlign_C05349, ends);
}

// orig zettai 0x259508, mugen-1 0x273108, mugen-2 0x25afb8, eigou-1 0x27fe88, eigou-2 0x274178; cluster C05351
// sceMcWrite: up to 16 bytes travel in the parameter block itself; a longer write sends the bytes up to the next quadword
// boundary there and the rest by address. size is compared as a whole register.
int32_t sceMcWrite(uint32_t fd, gptr<const void> buffer, int64_t size)
{
    ::ga2::GuestFrame frame(0x80u);
    const Save188 saves[]{{0x50, 20u}, {0x30, 18u}, {0x20, 17u}, {0x10, 16u}, {0x70, 31u}, {0x60, 21u}, {0x40, 19u}};
    save188(frame, saves);
    if (!bound188())
        return -100;
    if (poll188() < 0)
        return -200;
    const uint32_t params = kData_McClient_t188 + kParams188;
    const uint32_t data = buffer.addr;
    at<uint32_t>(params) = fd;
    if (size < 17)
    {
        at<uint32_t>(params + 0x14u) = static_cast<uint32_t>(size);
        at<uint32_t>(params + 0x18u) = 0u;
        at<uint32_t>(params + 0xcu) = 0u;
    }
    else
    {
        const uint32_t head = ((data - 1u) & 0xfffffff0u) - (data - 0x10u);
        const uint32_t rest = static_cast<uint32_t>(size) - head;
        at<uint32_t>(params + 0x18u) = data + head;
        at<uint32_t>(params + 0xcu) = rest;
        at<uint32_t>(params + 0x14u) = head;
    }
    if (at<uint32_t>(params + 0x14u) != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const uint8_t byte = at<uint8_t>(data + i);
            const uint32_t slot = params + i;
            ++i;
            at<uint8_t>(slot + 0x20u) = byte;
        } while (i < at<uint32_t>(params + 0x14u));
    }
    (void)FlushCache(0u);
    return send188(frame, 6u, params, 0x30u, kEndPlain188, 0u);
}

// orig zettai 0x2597a0, mugen-1 0x2733a0, mugen-2 0x25b250, eigou-1 0x280120, eigou-2 0x274410; cluster C05353
// sceMcGetInfo: the three out pointers are kept in the client block for the end function; each nonzero one (the whole
// register) asks for that value.
int32_t sceMcGetInfo(uint32_t port, uint32_t slot, uint64_t type, uint64_t freeSpace, uint64_t format)
{
    ::ga2::GuestFrame frame(0xa0u);
    const Save188 saves[]{{0x70, 22u}, {0x60, 21u}, {0x50, 20u}, {0x40, 19u}, {0x30, 18u},
                          {0x10, 16u}, {0x90, 31u}, {0x80, 23u}, {0x20, 17u}};
    save188(frame, saves);
    if (!bound188())
        return -100;
    if (poll188() < 0)
        return -200;
    const uint32_t params = kData_McClient_t188 + kParams188;
    const uint32_t ends = kData_McClient_t188 + kReadEnds188;
    at<uint32_t>(params + 4u) = port;
    at<uint32_t>(params + 8u) = slot;
    at<uint32_t>(params + 0x1cu) = ends;
    at<uint32_t>(params + 0x14u) = type != 0u ? 1u : 0u;
    at<uint32_t>(params + 0x10u) = freeSpace != 0u ? 1u : 0u;
    at<uint32_t>(params + 0xcu) = format != 0u ? 1u : 0u;
    const uint32_t pointers = kData_McClient_t188 + kPointers188;
    at<uint32_t>(pointers) = static_cast<uint32_t>(type);
    at<uint32_t>(pointers + 4u) = static_cast<uint32_t>(freeSpace);
    at<uint32_t>(pointers + 8u) = static_cast<uint32_t>(format);
    Sce_SifWriteBackDCache(gptr<void>(ends), 0xc0);
    return send188(frame, 1u, params, 0x30u, kEndInfo188, ends);
}

// orig zettai 0x259990, mugen-1 0x273590, mugen-2 0x25b440, eigou-1 0x280310, eigou-2 0x274600; cluster C05355
// sceMcGetDir: port, slot, path, mode, maximum entries (signed, the whole register; a negative one writes nothing back) and
// the table of 64 byte entries.
int32_t sceMcGetDir(uint32_t port, uint32_t slot, uint64_t name, uint32_t mode, int64_t maxEntries, uint32_t table)
{
    ::ga2::GuestFrame frame(0xa0u);
    const Save188 saves[]{{0x80, 23u}, {0x70, 22u}, {0x50, 20u}, {0x40, 19u}, {0x30, 18u},
                          {0x20, 17u}, {0x10, 16u}, {0x90, 31u}, {0x60, 21u}};
    save188(frame, saves);
    if (!bound188())
        return -100;
    if (poll188() < 0)
        return -200;
    if (emptyName188(name))
    {
        signal188();
        return -210;
    }
    const uint32_t params = kData_McClient_t188 + kNameParams188;
    at<uint32_t>(params) = port;
    at<uint32_t>(params + 4u) = slot;
    at<uint32_t>(params + 8u) = mode;
    at<uint32_t>(params + 0xcu) = static_cast<uint32_t>(maxEntries);
    at<uint32_t>(params + 0x10u) = table;
    (void)Libc_strncpy(gptr<char>(params + 0x14u), gptr<const char>(static_cast<uint32_t>(name)), 0x3ffu);
    at<uint8_t>(params + 0x413u) = 0u;
    if (maxEntries >= 0)
        Sce_SifWriteBackDCache(gptr<void>(table),
                               static_cast<int32_t>(static_cast<uint32_t>(maxEntries) << 6));
    return send188(frame, 0xdu, params, 0x414u, kEndPlain188, 0u);
}

// orig zettai 0x259b70, mugen-1 0x273770, mugen-2 0x25b620, eigou-1 0x2804f0, eigou-2 0x2747e0; cluster C05357
// sceMcChdir: the end function copies the current directory from the client's area to `previous`.
int32_t sceMcChdir(uint32_t port, uint32_t slot, uint64_t name, uint32_t previous)
{
    ::ga2::GuestFrame frame(0xa0u);
    const Save188 saves[]{{0x80, 23u}, {0x70, 22u}, {0x60, 21u}, {0x50, 20u}, {0x30, 18u},
                          {0x90, 31u}, {0x40, 19u}, {0x20, 17u}, {0x10, 16u}};
    save188(frame, saves);
    if (!bound188())
        return -100;
    if (poll188() < 0)
        return -200;
    if (emptyName188(name))
    {
        signal188();
        return -210;
    }
    const uint32_t params = kData_McClient_t188 + kNameParams188;
    const uint32_t area = kData_McClient_t188 + kPassword188;
    at<uint32_t>(params) = port;
    at<uint32_t>(params + 4u) = slot;
    at<uint32_t>(params + 0x10u) = area;
    (void)Libc_strncpy(gptr<char>(params + 0x14u), gptr<const char>(static_cast<uint32_t>(name)), 0x3ffu);
    at<uint8_t>(params + 0x413u) = 0u;
    Sce_SifWriteBackDCache(gptr<void>(area), 0x400);
    return send188(frame, 0xcu, params, 0x414u, kAddr_Sce_mceStorePwd_C05356, previous);
}

// orig zettai 0x259d80, mugen-1 0x273980, mugen-2 0x25b830, eigou-1 0x280700, eigou-2 0x2749f0; cluster C05359
// sceMcDelete: the name is copied before the other parameters are stored.
int32_t sceMcDelete(uint32_t port, uint32_t slot, uint64_t name)
{
    ::ga2::GuestFrame frame(0x80u);
    const Save188 saves[]{{0x60, 21u}, {0x50, 20u}, {0x40, 19u}, {0x20, 17u}, {0x70, 31u}, {0x30, 18u}, {0x10, 16u}};
    save188(frame, saves);
    if (!bound188())
        return -100;
    if (poll188() < 0)
        return -200;
    if (emptyName188(name))
    {
        signal188();
        return -210;
    }
    const uint32_t params = kData_McClient_t188 + kNameParams188;
    (void)Libc_strncpy(gptr<char>(params + 0x14u), gptr<const char>(static_cast<uint32_t>(name)), 0x3ffu);
    at<uint32_t>(params) = port;
    at<uint32_t>(params + 4u) = slot;
    at<uint8_t>(params + 0x413u) = 0u;
    at<uint32_t>(params + 8u) = 0u;
    return send188(frame, 0xfu, params, 0x414u, kEndPlain188, 0u);
}

// orig zettai 0x25a358, mugen-1 0x273f58, mugen-2 0x25be08, eigou-1 0x280cd8, eigou-2 0x274fc8; cluster C05364
// sceMcGetEntSpace.
int32_t sceMcGetEntSpace(uint32_t port, uint32_t slot, uint64_t name)
{
    ::ga2::GuestFrame frame(0x70u);
    const Save188 saves[]{{0x50, 20u}, {0x40, 19u}, {0x30, 18u}, {0x10, 16u}, {0x60, 31u}, {0x20, 17u}};
    save188(frame, saves);
    if (!bound188())
        return -100;
    if (poll188() < 0)
        return -200;
    if (emptyName188(name))
    {
        signal188();
        return -210;
    }
    const uint32_t params = kData_McClient_t188 + kNameParams188;
    at<uint32_t>(params) = port;
    at<uint32_t>(params + 4u) = slot;
    (void)Libc_strncpy(gptr<char>(params + 0x14u), gptr<const char>(static_cast<uint32_t>(name)), 0x3ffu);
    at<uint8_t>(params + 0x413u) = 0u;
    return send188(frame, 0x12u, params, 0x414u, kEndPlain188, 0u);
}
GA2_END_DISC_NS

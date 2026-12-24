// Wave 73: path loading, movie state, and file cache operations.
#include "common/w_t114_frame.h"
#include <cstring>
#include "ga2gen.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
uint64_t sx293(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
void saves293(const ::ga2::GuestFrame &f, uint32_t off, unsigned n, uint32_t ra)
{
    for (unsigned i = 0; i < n; ++i)
        w114::save(f, off + 8u * i, 16u + i);
    w114::save(f, ra, 31u);
}
uint32_t round293(uint32_t n)
{
    uint32_t a = n + 63u;
    if (static_cast<int32_t>(a) < 0)
        a = n + 126u;
    return static_cast<uint32_t>(static_cast<int32_t>(a) >> 6) << 6;
}
constexpr uint32_t heaps293[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
constexpr uint32_t files293[]{0x2dbcd8u, 0x2f84e8u, 0x2dd858u, 0x306768u, 0x2f95e8u};
constexpr uint32_t tables293[]{0x4e90f8u, 0x506c78u, 0x4ead78u, 0x5154f8u, 0x5080f8u};
constexpr uint32_t handles293[]{0x4e88a8u, 0x506428u, 0x4ea528u, 0x514ca8u, 0x5078a8u};
constexpr uint32_t allocNames293[]{0x2da1b8u, 0x2f69c8u, 0x2dbd38u, 0x304c48u, 0x2f7ac8u};
constexpr uint32_t cacheNames293[]{0x2dbcc8u, 0x2f84d8u, 0x2dd848u, 0x306758u, 0x2f95d8u};
constexpr uint32_t loadNames293[]{0x2d9608u, 0x2f5e18u, 0x2db188u, 0x304098u, 0x2f6f18u};
constexpr uint32_t callbacks293[]{0x10dad8u, 0x10db40u, 0x10db58u, 0x10db40u, 0x10db40u};
} // namespace
// orig zettai 0x107d98, mugen-1 0x107df8, mugen-2 0x107e20, eigou-1 0x107df8, eigou-2 0x107df8; cluster C00150
int64_t Common_ReadWholePath_C00150(gptr<const char> path, gptr<void> buffer, int64_t length)
{
    ::ga2::GuestFrame f(0x430u);
    saves293(f, 0x400u, 4u, 0x420u);
    const int64_t size = Common_GetPathFileSize_C00162(path);
    if (size < 0)
        return -1;
    if (length > size)
        length = size;
    Sjis_NormalizePath(f.ptr<char>(0), path, 0x400);
    const gptr<const char> name(f.addr());
    if (Sjis_EndsWithPathSeparator(name))
        return -1;
    Common_WaitFileRequests_C00167();
    const int32_t handle = Common_FindOrOpenMsFile_C00147(name, 0, gptr<uint32_t>(0u));
    if (!handle)
        return -1;
    if (length)
    {
        const uint32_t n = static_cast<uint32_t>(length);
        do
        {
            (void)Sce_InvalidateDataCacheRange(sx293(buffer.addr), sx293(buffer.addr + n - 1u));
        } while (!AxlMsFileRead(sx293(static_cast<uint32_t>(handle)), sx293(buffer.addr), 0u, n, 0u));
    }
    bool cached = false;
    for (uint32_t i = 0; i < 16u; ++i)
        if (load<uint32_t>(handles293[GA2_DISC] + i * 0x84u) == static_cast<uint32_t>(handle))
        {
            cached = true;
            break;
        }
    if (!cached)
        (void)AxlMsFileClose(sx293(static_cast<uint32_t>(handle)));
    return length;
}
// orig zettai 0x11a980, mugen-1 0x11a810, mugen-2 0x11aa00, eigou-1 0x11a810, eigou-2 0x11a810; cluster C00485
void C00485(gptr<void> self, uint64_t value)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0u, 16u);
    w114::save(f, 8u, 17u);
    w114::save(f, 0x10u, 31u);
    uint32_t savedF20;
    std::memcpy(&savedF20, &::ga2::g_env.ctx->f[20], sizeof(savedF20));
    store<uint32_t>(f.addr() + 0x18u, savedF20);
    if (!value && load<uint32_t>(self.addr + 8u))
    {
        ::ga2::g_env.ctx->f[20] = 0.0f;
        store<uint32_t>(self.addr + 0xcu, 0u);
        store<uint32_t>(self.addr + 0x10u, 0u);
        C00634(sx293(load<uint32_t>(self.addr + 4u)), 0);
        if (load<uint32_t>(self.addr + 8u))
        {
            store<uint32_t>(self.addr + 0x14u, 0u);
            C00635(sx293(load<uint32_t>(self.addr + 4u)), 0u);
        }
    }
    store<uint32_t>(self.addr + 8u, static_cast<uint32_t>(value));
    std::memcpy(&::ga2::g_env.ctx->f[20], &savedF20, sizeof(savedF20));
}
// orig zettai 0x11b370, mugen-1 0x11b588, mugen-2 0x11b3f0, eigou-1 0x11b588, eigou-2 0x11b588; cluster C00518
uint32_t C00518(gptr<uint32_t> self, gptr<const char> path)
{
    ::ga2::GuestFrame f(0x30u);
    w114::save(f, 0u, 16u);
    w114::save(f, 8u, 17u);
    w114::save(f, 0x10u, 18u);
    w114::save(f, 0x18u, 19u);
    w114::save(f, 0x20u, 31u);
    const uint32_t old = load<uint32_t>(self.addr);
    if (old)
        (void)C00060(gptr<void>(old));
    store<uint32_t>(self.addr, 0u);
    const int32_t size = C00153(path);
    uint32_t data = 0u;
    if (size > 0)
    {
        data = C00022(gptr<void>(heaps293[GA2_DISC]), sx293(round293(static_cast<uint32_t>(size))), 64u,
                      gptr<const char>(allocNames293[GA2_DISC]), gptr<const char>(allocNames293[GA2_DISC] + 8u), 0x48u)
                   .addr;
        (void)Common_StartFileLoad_C00157(path, data, size, 0u, 0u);
        Common_StepFileRequest_C00155();
        Common_WaitFileRequests_C00163();
    }
    store<uint32_t>(self.addr, data);
    return 1u;
}
// orig zettai 0x122c20, mugen-1 0x122e38, mugen-2 0x122ca0, eigou-1 0x122e38, eigou-2 0x122e38; cluster C00625
void C00625()
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, 31u);
    store<uint32_t>(0x10000810u, 0x83u);
    store<uint32_t>(0x10000800u, 0u);
    (void)Common_LoadIopModules_C00624(1u, 0u, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Common_InitControllerPads_C06695();
#else
    Common_InitControllerPads_C00630();
#endif
}
// orig zettai 0x12a230, mugen-1 0x12aaa8, mugen-2 0x12a8f0, eigou-1 0x12ac08, eigou-2 0x12aaa8; cluster C00734
void C00734(gptr<void> heap, uint64_t flags)
{
    {
        ::ga2::GuestFrame f(0x20u);
        w114::save(f, 0u, 16u);
    w114::save(f, 8u, 17u);
    w114::save(f, 0x10u, 31u);
        C00729(heap);
        const uint32_t owner = load<uint32_t>(heap.addr + 0x74u);
        if (owner)
            (void)C00024(gptr<void>(owner), gptr<void>(load<uint32_t>(heap.addr + 0x70u)), files293[GA2_DISC], 0x227u);
    }
    if (flags & 1u)
        (void)C00060(heap);
}
// orig zettai 0x10d3f8, mugen-1 0x10d460, mugen-2 0x10d478, eigou-1 0x10d460, eigou-2 0x10d460; cluster C00214
// Retain an existing slot or allocate and load
// a path, optionally queuing the load.
int32_t Common_LoadCachedPath_C00214(gptr<const char> path, gptr<void> heap, uint64_t async, uint64_t queued)
{
    ::ga2::GuestFrame f(0x60u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(f, 0x10u + 8u * i, 16u + i);
    w114::save(f, 0x50u, 31u);
    if (!heap.addr)
        heap = gptr<void>(heaps293[GA2_DISC]);
    const uint32_t table = tables293[GA2_DISC];
    for (uint32_t i = 0; i < 8u; ++i)
    {
        const uint32_t slot = table + 40u * i, p = load<uint32_t>(slot);
        if ((!path.addr && !p) || (path.addr && p && Libc_strcmp(gptr<const char>(load<uint32_t>(p)), path) == 0))
        {
            store<uint32_t>(slot + 0x10u, load<uint32_t>(slot + 0x10u) + 1u);
            return static_cast<int32_t>(i);
        }
    }
    const uint32_t desc = Common_FindEntryByName(path).addr;
    if (!desc)
        return -1;
    for (uint32_t i = 0; i < 8u; ++i)
    {
        const uint32_t slot = table + 40u * i;
        if (load<uint32_t>(slot))
            continue;
        store<uint32_t>(slot, desc);
        store<uint32_t>(slot + 0x10u, 1u);
        store<uint32_t>(slot + 4u, 0u);
        store<uint32_t>(slot + 8u, 0u);
        store<uint32_t>(slot + 0x14u, heap.addr);
        store<uint32_t>(slot + 0x20u, 0u);
        const uint32_t size = load<uint32_t>(desc + 0xcu), need = round293(size);
        const gptr<const char> tag(loadNames293[GA2_DISC]), file(loadNames293[GA2_DISC] + 0x10u);
        const uint32_t data = async ? C00023(heap, sx293(need), 64u, tag, file, 0x1b9u).addr
                                    : C00022(heap, sx293(need), 64u, tag, file, 0x1bbu).addr;
        store<uint32_t>(slot + 0xcu, data);
        if (queued)
        {
            store<uint32_t>(slot + 0x24u, 0u);
            store<uint32_t>(slot + 0x1cu, 0u);
            (void)Common_QueuePathEntry(gptr<const char>(load<uint32_t>(desc + 4u)), data, load<uint32_t>(desc + 8u),
                                        load<uint32_t>(desc + 0xcu), callbacks293[GA2_DISC], slot);
        }
        else
        {
            const uint64_t start = Axl_GetState64();
            (void)Common_ReadPathFile_C00161(gptr<const char>(load<uint32_t>(desc + 4u)), gptr<void>(data),
                                             load<uint32_t>(desc + 8u), size);
            const uint64_t end = Axl_GetState64();
            store<uint32_t>(slot + 0x20u, static_cast<uint32_t>(end - start - (end < start ? 1u : 0u)));
            store<uint32_t>(slot + 0x24u, 1u);
            store<uint32_t>(slot + 0x1cu, size);
            if (load<uint32_t>(data) == 0x53545346u)
            {
                const uint32_t count = load<uint32_t>(data + 4u), offset = load<uint32_t>(data + 8u);
                const uint32_t base = data + load<uint32_t>(data + 0xcu);
                uint32_t p = data + offset;
                for (uint32_t j = 0; j < count; ++j, p += 16u)
                    store<uint32_t>(p, load<uint32_t>(p) + base);
                store<uint32_t>(slot + 8u, data + offset);
                store<uint32_t>(slot + 4u, data);
            }
        }
        return static_cast<int32_t>(i);
    }
    return -1;
}
// orig zettai 0x128fd0, mugen-1 0x129848, mugen-2 0x129690, eigou-1 0x1299a8, eigou-2 0x129848; cluster C00721
// Allocate a cache record, evicting eligible
// records when the heap has no fitting block.
gptr<void> C00721(gptr<void> heap, gptr<const char> name, uint64_t size, uint64_t pitch, gptr<uint32_t> out,
                  uint32_t user, uint32_t async, uint64_t callback, uint32_t arg9, uint32_t arg10)
{
    ::ga2::GuestFrame f(0x70u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(f, 0x20u + 8u * i, 16u + i);
    w114::save(f, 0x60u, 30u);
    w114::save(f, 0x68u, 31u);
    store<uint32_t>(f.addr(), name.addr);
    store<uint32_t>(f.addr() + 4u, static_cast<uint32_t>(size));
    store<uint32_t>(f.addr() + 8u, static_cast<uint32_t>(pitch));
    store<uint32_t>(f.addr() + 0xcu, out.addr);
    store<uint32_t>(f.addr() + 0x10u, user);
    store<uint32_t>(f.addr() + 0x14u, async);
    const uint64_t selected = pitch ? pitch : size;
    const uint32_t need = ((static_cast<uint32_t>(selected) + 63u) & ~63u) + 0xc0u;
    const uint32_t room = static_cast<uint32_t>(Common_RegionAlignedRemainder(heap, 64u));
    const uint32_t head = heap.addr + 0x78u;
    bool ok = need <= room;
    if (ok)
    {
        uint32_t link = load<uint32_t>(head);
        while (link != head)
        {
            if (Common_HeapFindBlockA_C00028(heap, need, 64u))
                break;
            while (link != head && (load<uint32_t>(link + 8u) & 2u))
                link = load<uint32_t>(link);
            if (link == head)
            {
                ok = false;
                break;
            }
            const uint32_t victim = link - 0x88u;
            link = load<uint32_t>(link);
            C00730(heap, gptr<void>(victim));
            if (link == head)
            {
                ok = false;
                break;
            }
        }
    }
    if (!ok)
    {
        if (callback)
            ::ga2::call<uint64_t(uint64_t, uint64_t, uint32_t, uint64_t, uint64_t)>(
                static_cast<uint32_t>(callback), sx293(heap.addr), 0u, 3u, sx293(arg9), sx293(arg10));
        return gptr<void>(0u);
    }
    const uint32_t node = C00022(heap, sx293(need), 64u, gptr<const char>(cacheNames293[GA2_DISC]),
                                 gptr<const char>(files293[GA2_DISC]), 0xd5u)
                              .addr;
    const uint32_t prev = load<uint32_t>(heap.addr + 0x7cu);
    store<uint32_t>(node + 0x8cu, prev);
    store<uint32_t>(node + 0x88u, head);
    store<uint32_t>(prev, node + 0x88u);
    store<uint32_t>(heap.addr + 0x7cu, node + 0x88u);
    store<uint32_t>(node + 0x80u, static_cast<uint32_t>(size));
    store<uint32_t>(node + 0x84u, static_cast<uint32_t>(pitch));
    store<uint32_t>(node + 0x90u, async ? 2u : 0u);
    store<uint32_t>(node + 0x94u, user);
    (void)Libc_strncpy(gptr<char>(node), name, 0x80u);
    store<uint8_t>(node + 0x7fu, 0u);
    store<uint32_t>(node + 0xa0u, static_cast<uint32_t>(callback));
    store<uint32_t>(node + 0xa4u, arg9);
    store<uint32_t>(node + 0xa8u, arg10);
    store<uint32_t>(node + 0x9cu, heap.addr);
    if (out.addr)
        store<uint32_t>(out.addr, static_cast<uint32_t>(selected));
    store<uint32_t>(heap.addr + 0x80u, load<uint32_t>(heap.addr + 0x80u) + 1u);
    return gptr<void>(node);
}
GA2_END_DISC_NS

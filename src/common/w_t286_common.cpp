// t286: path file access, file cache removal, Scream bank and controller initialization.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t40.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t signedWord286(uint32_t x)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));
    }
    void save286(const ::ga2::GuestFrame &f, uint32_t off, unsigned count, uint32_t ra)
    {
        for (unsigned i = 0; i < count; ++i)
            w114::save(f, off + 8u * i, 16u + i);
        w114::save(f, ra, 31u);
    }
    bool cached286(uint32_t handle)
    {
        for (unsigned i = 0; i < 16u; ++i)
            if (load<uint32_t>(kData_Table_MsNames_t237 + 0x80u + i * 0x84u) == handle)
                return true;
        return false;
    }
    constexpr uint32_t cacheStrings286[] = {0x2dbcd8u, 0x2f84e8u, 0x2dd858u, 0x306768u, 0x2f95e8u};
    constexpr uint32_t bankStrings286[] = {0x2dbdf8u, 0x2f8608u, 0x2dd978u, 0x306888u, 0x2f9708u};
    constexpr uint32_t bankHeaps286[] = {0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    uint64_t callback286(uint32_t node, uint32_t event)
    {
        const uint32_t fn = load<uint32_t>(node + 0xa0u);
        if (!fn) return 0u;
        return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
            fn, signedWord286(load<uint32_t>(node + 0x9cu)), signedWord286(node), event,
            signedWord286(load<uint32_t>(node + 0xa4u)), signedWord286(load<uint32_t>(node + 0xa8u)));
    }
    void remove286(uint32_t cache, uint32_t node)
    {
        const uint32_t next = load<uint32_t>(node + 0x88u);
        const uint32_t prev = load<uint32_t>(node + 0x8cu);
        store<uint32_t>(prev, next);
        store<uint32_t>(next + 4u, prev);
        (void)C00024(gptr<void>(cache), gptr<void>(node), cacheStrings286[GA2_DISC], 0x105u);
        store<uint32_t>(cache + 0x80u, load<uint32_t>(cache + 0x80u) - 1u);
    }
    void notifyRemove286(uint32_t node)
    {
        store<uint32_t>(node + 0x90u, load<uint32_t>(node + 0x90u) | 8u);
        (void)callback286(node, 2u);
        if (load<uint32_t>(node + 0x90u) & 1u)
            (void)Common_CancelFileRequest_C00154(static_cast<int32_t>(load<uint32_t>(node + 0x98u)));
    }
    void initPads286()
    {
        (void)Axl_PadInitSlots_C05010();
        (void)Axl_PadOpenSlot_C05008(0u, 0u);
        (void)Axl_PadOpenSlot_C05008(1u, 0u);
        (void)Axl_ExchangeSlotValue(0u, 0u, 1u);
        (void)Axl_ExchangeSlotValue(1u, 0u, 1u);
    }
}

// orig zettai 0x109a48, mugen-1 0x109aa8, mugen-2 0x109ac8, eigou-1 0x109aa8, eigou-2 0x109aa8; cluster C00161
// Read a normalized path, retrying a rejected read and closing uncached handles.
int64_t Common_ReadPathFile_C00161(gptr<const char> path, gptr<void> buffer, uint32_t offset, uint64_t length)
{
    ::ga2::GuestFrame f(0x430u);
    save286(f, 0x400u, 5u, 0x428u);
    Sjis_NormalizePath(f.ptr<char>(0), path, 0x400);
    const gptr<const char> name(f.addr());
    if (Sjis_EndsWithPathSeparator(name)) return -1;
    Common_WaitFileRequests_C00167();
    const int32_t handle = Common_FindOrOpenMsFile_C00147(name, 0, gptr<uint32_t>(0u));
    if (!handle) return -1;
    if (length != 0u)
    {
        const uint32_t size = static_cast<uint32_t>(length);
        do
        {
            (void)Sce_InvalidateDataCacheRange(signedWord286(buffer.addr), signedWord286(buffer.addr + size - 1u));
        } while (!AxlMsFileRead(signedWord286(static_cast<uint32_t>(handle)), signedWord286(buffer.addr), offset, size, 0u));
    }
    if (!cached286(static_cast<uint32_t>(handle)))
        (void)AxlMsFileClose(signedWord286(static_cast<uint32_t>(handle)));
    return static_cast<int64_t>(length);
}

// orig zettai 0x109b78, mugen-1 0x109bd8, mugen-2 0x109bf8, eigou-1 0x109bd8, eigou-2 0x109bd8; cluster C00162
// Query the size of a normalized path, closing handles not retained in the name table.
int64_t Common_GetPathFileSize_C00162(gptr<const char> path)
{
    ::ga2::GuestFrame f(0x420u);
    save286(f, 0x400u, 2u, 0x410u);
    Sjis_NormalizePath(f.ptr<char>(0), path, 0x400);
    const gptr<const char> name(f.addr());
    if (Sjis_EndsWithPathSeparator(name)) return -1;
    Common_WaitFileRequests_C00167();
    const int32_t handle = Common_FindOrOpenMsFile_C00147(name, 0, gptr<uint32_t>(0u));
    if (!handle) return -1;
    const uint32_t size = AxlMsFileGetSize(static_cast<uint32_t>(handle));
    if (!cached286(static_cast<uint32_t>(handle)))
        (void)AxlMsFileClose(signedWord286(static_cast<uint32_t>(handle)));
    return static_cast<int64_t>(signedWord286(size));
}

// orig zettai 0x129798, mugen-1 0x12a010, mugen-2 0x129e58, eigou-1 0x12a170, eigou-2 0x12a010; cluster C00724
// Walk the intrusive list, notifying marked entries and removing those requesting cancellation.
void Common_CancelMarkedFiles_C00724(gptr<void> cache)
{
    ::ga2::GuestFrame f(0x40u);
    save286(f, 0u, 7u, 0x38u);
    const uint32_t sentinel = cache.addr + 0x78u;
    uint32_t link = load<uint32_t>(sentinel);
    while (link != sentinel)
    {
        const uint32_t node = link - 0x88u;
        const uint32_t next = load<uint32_t>(link);
        if (load<uint32_t>(node + 0x90u) & 4u)
        {
            uint64_t answer = 0u;
            if (load<uint32_t>(node + 0xa0u))
            {
                answer = callback286(node, 1u);
                const uint32_t flags = load<uint32_t>(node + 0x90u);
                store<uint32_t>(node + 0x90u, answer == 1u ? flags | 4u : flags & ~4u);
            }
            if (answer == 2u)
            {
                notifyRemove286(node);
                remove286(cache.addr, node);
            }
        }
        link = next;
    }
}

// orig zettai 0x129dd8, mugen-1 0x12a650, mugen-2 0x12a498, eigou-1 0x12a7b0, eigou-2 0x12a650; cluster C00728
// Remove the first entry with the given name, if present.
uint32_t Common_CancelNamedFile_C00728(gptr<void> cache, gptr<const char> name)
{
    ::ga2::GuestFrame f(0x30u);
    save286(f, 0u, 5u, 0x28u);
    const uint32_t sentinel = cache.addr + 0x78u;
    uint32_t link = load<uint32_t>(sentinel);
    while (link != sentinel)
    {
        const uint32_t node = link - 0x88u;
        if (Libc_strcmp(gptr<const char>(node), name) == 0)
        {
            notifyRemove286(node);
            remove286(cache.addr, node);
            return 1u;
        }
        link = load<uint32_t>(link);
    }
    return 0u;
}

// orig zettai 0x12d400, mugen-1 0x12dc78, mugen-2 0x12dac0, eigou-1 0x12ddd8, eigou-2 0x12dc78; cluster C00787
// Drain active records before releasing the bank and optionally its owner.
void Common_ReleaseScreamBank_C00787(gptr<void> bank, uint64_t flags)
{
    ::ga2::GuestFrame f(0x50u);
    save286(f, 0x10u, 6u, 0x40u);
    const uint32_t end = load<uint32_t>(bank.addr + 8u);
    uint32_t p = load<uint32_t>(bank.addr + 4u);
    store<uint32_t>(f.addr(), p);
    if (p != end)
    {
        do
        {
            uint32_t state = load<uint32_t>(p);
            while (state == 1u || state == 2u || state == 4u)
            {
                Common_StepFileRequest_C00155();
                Common_WaitFileRequests_C00163();
                (void)Sce_ScreamPollCallbacks_C05375();
                state = load<uint32_t>(p);
            }
            const uint32_t command = load<uint32_t>(p + 4u);
            if (command) (void)Sce_ScreamCommand4_C05390(command);
            const uint32_t payload = load<uint32_t>(p + 0x14u);
            if (payload)
            {
                (void)C00062(gptr<void>(payload));
                store<uint32_t>(p + 0x14u, 0u);
            }
            p += 0x11cu;
        } while (p != end);
    }
    p = load<uint32_t>(bank.addr + 4u);
    if (p) (void)C00024(gptr<void>(bankHeaps286[GA2_DISC]), gptr<void>(p), bankStrings286[GA2_DISC], 0x86u);
    if (flags & 1u) (void)C00060(bank);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai -, mugen-1 0x123a50, mugen-2 -, eigou-1 0x123a50, eigou-2 0x123a50; cluster C00630
void Common_InitControllerPads_C00630()
{
    {
        ::ga2::GuestFrame f(0x10u);
        w114::save(f, 0u, 31u);
        initPads286();
    }
    Common_ResetControllerSlots_C00629();
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x123708, mugen-1 -, mugen-2 0x123788, eigou-1 -, eigou-2 -; cluster C06695
void Common_InitControllerPads_C06695()
{
    {
        ::ga2::GuestFrame f(0x10u);
        w114::save(f, 0u, 31u);
        initPads286();
    }
    ::ga2::GuestFrame f(0x40u);
    save286(f, 0u, 6u, 0x30u);
    for (int32_t i = 0; i < 2; ++i)
    {
        const uint32_t block = kData_Obj_C00629_block + static_cast<uint32_t>(i) * 0x20u;
        store<uint32_t>(block, 0xffffffffu);
        (void)Libc_memset(gptr<void>(block + 4u), 0x80, 4u);
        (void)Libc_memset(gptr<void>(block + 8u), 0, 0x18u);
        Common_ResetControllerSlot(i);
    }
}
#endif
GA2_END_DISC_NS

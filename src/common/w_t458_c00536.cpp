#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kCallbackSlot[5] = {0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kAllocatorType[5] = {0x002da1f0u, 0x002f6a00u, 0x002dbd70u, 0x00304c80u, 0x002f7b00u};
constexpr uint32_t kAllocatorName[5] = {0x002da1d8u, 0x002f69e8u, 0x002dbd58u, 0x00304c68u, 0x002f7ae8u};
constexpr uint32_t kReleaseType[5] = {0x002da290u, 0x002f6aa0u, 0x002dbe10u, 0x00304d20u, 0x002f7ba0u};
constexpr unsigned kDisc = GA2_DISC;
constexpr uint64_t sx32c00536(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
int32_t shiftRightSixC00536(int32_t value)
{
    const uint32_t bits = static_cast<uint32_t>(value);
    return static_cast<int32_t>((bits >> 6u) | (value < 0 ? 0xfc000000u : 0u));
}
int32_t alignedSizeC00536(int32_t length)
{
    int32_t adjusted = static_cast<int32_t>(static_cast<uint32_t>(length) + 0x3fu);
    if (adjusted < 0)
        adjusted = static_cast<int32_t>(static_cast<uint32_t>(length) + 0x7eu);
    return static_cast<int32_t>(static_cast<uint32_t>(shiftRightSixC00536(adjusted)) << 6u);
}
}

// orig zettai 0x11e4f8, mugen-1 0x11e710, mugen-2 0x11e578, eigou-1 0x11e710, eigou-2 0x11e710; cluster C00536
// Split and load a common resource, then construct its owner record from the supplied metadata.
gptr<void> C00536(gptr<const char> path, uint64_t name, uint32_t extra, uint32_t key, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x140u);
    w114::save(frame, 0x100u, 16u);
    w114::save(frame, 0x108u, 17u);
    w114::save(frame, 0x110u, 18u);
    w114::save(frame, 0x118u, 19u);
    w114::save(frame, 0x120u, 20u);
    w114::save(frame, 0x128u, 21u);
    w114::save(frame, 0x130u, 22u);
    w114::save(frame, 0x138u, 31u);

    if (Axl_SplitPathParts(path, gptr<char>(0u), frame.ptr<char>(0u), gptr<char>(0u),
                           frame.ptr<char>(0x80u), gptr<char>(0u), 0x80) == 0)
        return gptr<void>(0u);

    const int32_t length = C00153(path);
    const int32_t allocationSize = alignedSizeC00536(length);
    if (length < 0)
        return gptr<void>(0u);

    const uint32_t callbackObject = load<uint32_t>(kCallbackSlot[kDisc]);
    const uint32_t allocator = load<uint32_t>(callbackObject + 4u);
    const uint64_t allocated = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        allocator, sx32c00536(load<uint32_t>(callbackObject)), sx32c00536(static_cast<uint32_t>(allocationSize)),
        0x40u, sx32c00536(kAllocatorType[kDisc]), sx32c00536(kAllocatorName[kDisc]), 0xdeu);
    const uint32_t owner = static_cast<uint32_t>(allocated);
    if (owner == 0u)
        return gptr<void>(0u);

    // UNVERIFIED: positive allocation through C00535 and its failure cleanup require the owner-pool fixture.
    (void)Common_ReadPath_C00151(path, gptr<void>(owner), static_cast<int64_t>(allocationSize));
    const gptr<void> result = C00535(gptr<void>(owner), frame.addr(), name, extra, key, flags);
    if (result.addr != 0u)
        return result;

    const uint32_t releaseObject = load<uint32_t>(kCallbackSlot[kDisc]);
    const uint32_t release = load<uint32_t>(releaseObject + 8u);
    ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t)>(
        release, sx32c00536(load<uint32_t>(releaseObject)), sx32c00536(owner), sx32c00536(kReleaseType[kDisc]), 0x4dau);
    return gptr<void>(0u);
}
GA2_END_DISC_NS

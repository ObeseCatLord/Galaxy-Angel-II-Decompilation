#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/bits.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
constexpr uint32_t kPool[]{0x002b6690u, 0x002d2b90u, 0x002b8190u, 0x002e0c10u, 0x002d3c10u};
constexpr uint32_t kCallback[]{0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kDefault[]{0x002da2b0u, 0x002f6ac0u, 0x002dbe30u, 0x00304d40u, 0x002f7bc0u};
constexpr uint32_t kArgA[]{0x002da2c8u, 0x002f6ad8u, 0x002dbe48u, 0x00304d58u, 0x002f7bd8u};
constexpr uint32_t kArgB[]{0x002da290u, 0x002f6aa0u, 0x002dbe10u, 0x00304d20u, 0x002f7ba0u};
constexpr uint32_t kKinds[5][6] = {{0x002da2e0u, 0x002da2e8u, 0x002da2f0u, 0x002da2f8u, 0x002da300u, 0x002da308u},
                                   {0x002f6af0u, 0x002f6af8u, 0x002f6b00u, 0x002f6b08u, 0x002f6b10u, 0x002f6b18u},
                                   {0x002dbe60u, 0x002dbe68u, 0x002dbe70u, 0x002dbe78u, 0x002dbe80u, 0x002dbe88u},
                                   {0x00304d70u, 0x00304d78u, 0x00304d80u, 0x00304d88u, 0x00304d90u, 0x00304d98u},
                                   {0x002f7bf0u, 0x002f7bf8u, 0x002f7c00u, 0x002f7c08u, 0x002f7c10u, 0x002f7c18u}};

} // namespace

// orig zettai 0x11e0a0, mugen-1 0x11e2b8, mugen-2 0x11e120, eigou-1 0x11e2b8, eigou-2 0x11e2b8; cluster C00535
// Allocate and populate the owner's linked entries from its 0x40-byte source records.
gptr<void> C00535(gptr<void> owner, uint64_t path, uint64_t name, uint32_t extra, uint32_t key, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x200u);
    w114::save(frame, 0x1a0u, w114::kS0);
    w114::save(frame, 0x1a8u, w114::kS1);
    w114::save(frame, 0x1b0u, w114::kS2);
    w114::save(frame, 0x1b8u, w114::kS3);
    w114::save(frame, 0x1c0u, w114::kS4);
    w114::save(frame, 0x1c8u, w114::kS5);
    w114::save(frame, 0x1d0u, 22u);
    w114::save(frame, 0x1d8u, 23u);
    w114::save(frame, 0x1e0u, 30u);
    w114::save(frame, 0x1e8u, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x1f0u, ::ga2::g_env.ctx->f[20]);
    ::ga2::store<float>(frame.addr() + 0x1f8u, ::ga2::g_env.ctx->f[21]);
    const uint32_t sp = frame.addr();
    const uint32_t prefix = path == 0u ? kDefault[GA2_DISC] : static_cast<uint32_t>(path);
    const uint32_t source = name == 0u ? kDefault[GA2_DISC] : static_cast<uint32_t>(name);
    field<uint32_t>(gptr<void>(sp + 0x190u), 0u) = prefix;
    field<uint32_t>(gptr<void>(sp + 0x194u), 0u) = extra;
    field<uint32_t>(gptr<void>(sp + 0x198u), 0u) = flags;

    const uint32_t entry = AxlFixedMemPool_Alloc(gptr<void>(kPool[GA2_DISC])).addr;
    if (entry == 0u)
        return gptr<void>(0u);
    uint32_t count = field<uint32_t>(owner, 0x14u);
    field<uint32_t>(gptr<void>(entry), 8u) = 4u;
    field<uint32_t>(gptr<void>(entry), 0x10u) = 0x40000000u;
    field<uint32_t>(gptr<void>(entry), 0x0cu) = key;
    field<uint32_t>(gptr<void>(entry), 0x14u) = 0u;
    const uint32_t records = owner.addr + 0x18u;
    field<uint32_t>(gptr<void>(sp + 0x19cu), 0u) = records;
    (void)Libc_strncpy(gptr<char>(entry + 0x18u), gptr<const char>(source), 0x0fu);
    field<uint8_t>(gptr<void>(entry), 0x27u) = 0u;
    field<uint32_t>(gptr<void>(entry), 0x28u) = owner.addr;

    const uint32_t callbackObject = field<uint32_t>(gptr<void>(kCallback[GA2_DISC]), 0u);
    const uint32_t table = field<uint32_t>(gptr<void>(callbackObject), 0u);
    const uint32_t callback = field<uint32_t>(gptr<void>(callbackObject), 4u);
    const uint32_t byteCount32 = field<uint32_t>(owner, 0x14u) << 2u;
    const uint64_t byteCount = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(byteCount32)));
    const uint64_t array = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        callback, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(table))), byteCount, 0x10u,
        kArgA[GA2_DISC], kArgB[GA2_DISC], 0x456u);
    field<uint32_t>(gptr<void>(entry), 0x30u) = 0u;
    field<uint32_t>(gptr<void>(entry), 0x2cu) = static_cast<uint32_t>(array);
    field<uint32_t>(gptr<void>(entry), 0x34u) = 0u;
    field<uint32_t>(gptr<void>(entry), 0x38u) = 0u;
    field<uint32_t>(gptr<void>(entry), 0x3cu) = 0u;
    field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(entry), 0x28u)), 0u) = 1u;

    uint32_t callbackRecord = records + (count << 6u);
    uint32_t record = records;
    count = field<uint32_t>(owner, 0x14u);
    auto *ctx = ::ga2::g_env.ctx;
    if (count)
    {
        ctx->f[21] = ::ga2::floatFromBits(0x3c23d70au);
        ctx->f[20] = ::ga2::floatFromBits(0x3c8efa34u);
    }
    for (uint32_t i = 0u; i < count; ++i, record += 0x40u)
    {
        const uint32_t extension = sp + 0x100u;
        (void)Axl_SplitPathParts(gptr<const char>(record), gptr<char>(0u), gptr<char>(0u), gptr<char>(sp),
                                 gptr<char>(extension), gptr<char>(0u), 0x80);
        // The reserved prefix is copied from guest data before the seven-byte comparison.
        ::ga2::store<uint64_t>(sp + 0x180u, ::ga2::load<uint64_t>(kDefault[GA2_DISC] + 0x28u));
        const bool process = Libc_strncmp(gptr<const uint8_t>(sp), gptr<const uint8_t>(sp + 0x180u), 7u) != 0;
        if (process)
        {
            const uint32_t built = sp + 0x80u;
            (void)Libc_strcpy(gptr<char>(built), gptr<const char>(prefix));
            (void)Libc_strcat(gptr<char>(built), gptr<const char>(sp));
            uint32_t object = 0u;
            bool recognized = false;
            for (uint32_t kind = 0u; kind < 4u; ++kind)
            {
                if (Libc_strcmp(gptr<const char>(extension), gptr<const char>(kKinds[GA2_DISC][kind])) == 0)
                {
                    (void)Libc_strcat(gptr<char>(built), gptr<const char>(kKinds[GA2_DISC][0]));
                    const uint64_t extra64 = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(extra)));
                    object =
                        C00541(gptr<void>(flags), gptr<void>(built), gptr<const char>(sp), extra64,
                               field<uint32_t>(gptr<void>(record), 0x38u), field<uint32_t>(gptr<void>(record), 0x28u))
                            .addr;
                    recognized = true;
                    break;
                }
            }
            if (!recognized && Libc_strcmp(gptr<const char>(extension), gptr<const char>(kKinds[GA2_DISC][4])) == 0)
            {
                (void)Libc_strcat(gptr<char>(built), gptr<const char>(kKinds[GA2_DISC][5]));
                object = static_cast<uint32_t>(ReturnConstant_C00579());
                recognized = true;
            }
            field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(entry), 0x2cu) + i * 4u), 0u) = object;

            if (object != 0u)
            {
                const uint32_t base = field<uint32_t>(gptr<void>(object), 0x10u);
                field<uint32_t>(gptr<void>(object), 0x34u) = field<uint32_t>(gptr<void>(record), 0x2cu);
                field<float>(gptr<void>(object), 0x44u) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(record), 0x30u)));
                field<float>(gptr<void>(object), 0x48u) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(record), 0x34u)));
                field<uint32_t>(gptr<void>(object), 0x68u) = callbackRecord;
                field<uint32_t>(gptr<void>(object), 0x6cu) = entry;
                field<uint32_t>(gptr<void>(object), 0x10u) = base | 0x10000000u;
                const uint32_t option = field<uint32_t>(gptr<void>(record), 0x3cu);
                if ((option & 2u) != 0u)
                    field<uint32_t>(gptr<void>(object), 0x10u) = base | 0x10000010u;
                else if ((option & 8u) != 0u)
                    field<uint32_t>(gptr<void>(object), 0x10u) = base | 0x10000020u;
                const uint32_t packed = field<uint32_t>(gptr<void>(callbackRecord + 0x0cu), 0u);
                const uint32_t small = field<uint8_t>(gptr<void>(callbackRecord), 0x0eu);
                field<uint32_t>(gptr<void>(object), 0x38u) =
                    ((small & 0xffu) << 16u) | (packed & 0xff000000u) | (packed & 0xffffu);
                const float hundredth = ::ga2::floatFromBits(0x3c23d70au);
                const float radians = ::ga2::floatFromBits(0x3c8efa34u);
                field<float>(gptr<void>(object), 0x60u) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(callbackRecord), 0x1cu))) *
                    hundredth;
                field<float>(gptr<void>(object), 0x64u) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(callbackRecord), 0x20u))) *
                    hundredth;
                field<float>(gptr<void>(object), 0x54u) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(callbackRecord), 0x14u))) *
                    radians;
                field<float>(gptr<void>(object), 0x58u) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(callbackRecord), 0x10u))) *
                    radians;
                field<float>(gptr<void>(object), 0x5cu) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(callbackRecord), 0x18u))) *
                    radians;
                field<float>(gptr<void>(object), 0x3cu) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(callbackRecord), 0x28u)));
                field<float>(gptr<void>(object), 0x40u) =
                    static_cast<float>(static_cast<int32_t>(field<uint32_t>(gptr<void>(callbackRecord), 0x2cu)));
            }
        }
        const uint32_t stride = field<uint32_t>(gptr<void>(callbackRecord), 4u);
        callbackRecord += stride * 0x2cu + 8u;
        count = field<uint32_t>(owner, 0x14u);
    }

    // Resolve record references after every entry pointer has been stored.
    for (uint32_t i = 0u; i < count; ++i)
    {
        const uint32_t object = field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(entry), 0x2cu) + i * 4u), 0u);
        if (object == 0u)
            continue;
        const int32_t reference = field<int32_t>(gptr<void>(records + 0x20u + i * 0x40u), 0u);
        if (reference < 0 || reference >= static_cast<int32_t>(count))
            continue;
        const uint32_t target = field<uint32_t>(
            gptr<void>(field<uint32_t>(gptr<void>(entry), 0x2cu) + static_cast<uint32_t>(reference) * 4u), 0u);
        field<uint32_t>(gptr<void>(object), 0x14u) = target;
    }
    ctx->f[20] = ::ga2::load<float>(sp + 0x1f0u);
    ctx->f[21] = ::ga2::load<float>(sp + 0x1f8u);
    return gptr<void>(entry);
}
GA2_END_DISC_NS

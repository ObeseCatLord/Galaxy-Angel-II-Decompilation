#include "ga2gen.h"
#include "runtime/ee_scheduler.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
constexpr uint32_t starts781[] = {0x263ff8u, 0x27fc00u, 0x265aa8u, 0x28c980u, 0x280c70u};
constexpr uint32_t entry781 = starts781[GA2_DISC];
uint64_t word781(unsigned reg)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg]));
}
void put781(unsigned reg, uint64_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value);
}
uint64_t wide781(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
} // namespace
// orig zettai 0x263ff8, mugen-1 0x27fc00, mugen-2 0x265aa8, eigou-1 0x28c980, eigou-2 0x280c70; cluster C05596
// Check the permitted exception types. An unexpected handler may itself throw,
// in which case the landing pads check the replacement and then bad_exception.
void Libc_CheckExceptionSpec_C05596(int64_t count, gptr<const uint32_t> allowed)
{
    constexpr uint32_t vtables[] = {0x2d6768u, 0x2f2f80u, 0x2d82b0u, 0x3011c0u, 0x2f4040u};
    constexpr uint32_t cleanup[] = {0x298928u, 0x2b4de0u, 0x29a438u, 0x2c2e50u, 0x2b5e60u};
    constexpr uint32_t cursors[] = {0x4e6388u, 0x503f08u, 0x4e8008u, 0x512788u, 0x505388u};
    const auto sp = static_cast<uint32_t>(word781(29)) - 0x60u;
    put781(29, sp);
    for (unsigned i = 0; i < 7u; ++i)
        store<uint64_t>(sp + 0x20u + 8u * i, word781(16u + i));
    store<uint64_t>(sp + 0x58u, word781(31));
    put781(20, static_cast<uint64_t>(count));
    put781(21, allowed.addr);
    uint32_t record = load<uint32_t>(Libc_GetEhInfo_C05520());
    put781(18, record);
    const auto matches = [&](uint32_t type) {
        if (count <= 0)
            return false;
        uint32_t address = allowed.addr;
        int64_t remaining = count;
        do
        {
            put781(17, address);
            put781(16, static_cast<uint64_t>(remaining));
            if (Common_TypeMatch_C05608(wide781(load<uint32_t>(address)), wide781(type),
                                        wide781(load<uint32_t>(record + 8u)), gptr<void>(sp)))
                return true;
            address += 4u;
            remaining = static_cast<int32_t>(static_cast<uint32_t>(remaining) - 1u);
        } while (remaining != 0);
        return false;
    };
    const auto propagate = [](uint32_t next) {
        (void)Libc_TakeCaughtException_C05595();
        put781(31, entry781 + next);
        Libc_Throw_C05539();
    };
    uint32_t phase = 0;
    for (;;)
    {
        try
        {
            switch (phase)
            {
            case 0:
                if (count > 0 && matches(load<uint32_t>(record + 12u)))
                    propagate(0x6cu);
                put781(31, entry781 + 0x80u);
                Libc_StdUnexpected_C05588();
                return;
            case 0x80u:
                store<uint32_t>(static_cast<uint32_t>(word781(17)), vtables[GA2_DISC] + 32u);
                put781(31, entry781 + 0x98u);
                Libc_Rethrow_C05540(cursors[GA2_DISC] + 16u);
                return;
            case 0x98u:
                Libc_EndCatch_C05594(word781(19));
                put781(31, entry781 + 0xacu);
                Libc_Rethrow_C05540(cursors[GA2_DISC] + 32u);
                return;
            case 0xacu:
                put781(31, entry781 + 0xb8u);
                Libc_Rethrow_C05540(cursors[GA2_DISC]);
                return;
            case 0xb8u: {
                const auto caught = Libc_EnterExceptionInfo_C05591();
                put781(19, caught);
                if (record != caught && count > 0)
                {
                    record = caught;
                    put781(18, record);
                    if (matches(load<uint32_t>(record + 12u)))
                        propagate(0x10cu);
                }
                const auto type = Common_DerivedTypeInfo_C06671();
                put781(22, type.addr);
                if (matches(type.addr))
                {
                    put781(17, sp + 16u);
                    store<uint32_t>(sp + 16u, vtables[GA2_DISC]);
                    const auto object = __eh_alloc(4u);
                    store<uint32_t>(object.addr, vtables[GA2_DISC]);
                    const auto replacement = Common_DerivedTypeInfo_C06671();
                    (void)Libc_PushExceptionInfo_C05593(object.addr, replacement.addr, cleanup[GA2_DISC]);
                    put781(31, entry781 + 0x190u);
                    Libc_Throw_C05539();
                }
                Libc_StdTerminate_C05586();
                return;
            }
            default:
                Libc_StdTerminate_C05586();
                return;
            }
        }
        catch (const EeDispatcherTransfer &)
        {
            phase = ::ga2::g_env.ctx->pc - entry781;
            if (phase != 0x80u && phase != 0x98u && phase != 0xacu && phase != 0xb8u && phase != 0x1a0u)
                throw;
        }
    }
}
// orig zettai 0x2641a0, mugen-1 0x27fda8, mugen-2 0x265c50, eigou-1 0x28cb28, eigou-2 0x280e18; cluster C05597
void Libc_EmptyExceptionSpec_C05597()
{
    const auto sp = static_cast<uint32_t>(word781(29)) - 16u;
    put781(29, sp);
    store<uint64_t>(sp, word781(31));
    put781(31, entry781 + 0x1bcu);
    Libc_CheckExceptionSpec_C05596(0, gptr<const uint32_t>(0u));
    put781(31, load<uint64_t>(sp));
    put781(29, sp + 16u);
}
GA2_END_DISC_NS

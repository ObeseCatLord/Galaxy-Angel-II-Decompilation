#include "ga2gen.h"
#include "runtime/ee_scheduler.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
constexpr uint32_t entry778[] = {0x2641c0u, 0x27fdc8u, 0x265c70u, 0x28cb48u, 0x280e38u};
constexpr uint32_t type778[] = {0x2d6730u, 0x2f2f48u, 0x2d8278u, 0x301188u, 0x2f4008u};
constexpr uint32_t cleanup778[] = {0x298440u, 0x2b48f8u, 0x299f50u, 0x2c2968u, 0x2b5978u};
constexpr uint32_t cursor778[] = {0x4e63d8u, 0x503f58u, 0x4e8058u, 0x5127d8u, 0x5053d8u};
void set778(unsigned reg, uint32_t word)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg],
                             static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))));
}
uint64_t reg778(unsigned reg)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg]));
}
template <bool Second> void raise778()
{
    constexpr uint32_t start = entry778[GA2_DISC] + (Second ? 0x68u : 0u);
    constexpr uint32_t vtable = type778[GA2_DISC] - (Second ? 0x20u : 0u);
    const auto sp = static_cast<uint32_t>(reg778(29)) - 0x30u;
    set778(29, sp);
    store<uint64_t>(sp + 0x18u, reg778(17));
    store<uint64_t>(sp + 0x10u, reg778(16));
    store<uint64_t>(sp + 0x20u, reg778(31));
    set778(17, vtable);
    store<uint32_t>(sp, vtable);
    bool local = false;
    try
    {
        set778(31, start + 0x24u);
        const auto object = __eh_alloc(4u);
        set778(16, object.addr);
        store<uint32_t>(object.addr, vtable);
        set778(31, start + 0x30u);
        const auto type = Second ? Common_DerivedTypeInfo_C06659() : Common_DerivedTypeInfo_C06656();
        set778(31, start + 0x44u);
        (void)Libc_PushExceptionInfo_C05593(object.addr, type.addr, cleanup778[GA2_DISC] + (Second ? 0x98u : 0u));
        set778(31, start + 0x4cu);
        Libc_Throw_C05539();
    }
    catch (const EeDispatcherTransfer &)
    {
        if (::ga2::g_env.ctx->pc != start + 0x4cu)
            throw;
        local = true;
    }
    if (local)
    {
        store<uint32_t>(sp, type778[GA2_DISC] + 0x58u);
        set778(31, start + 0x64u);
        Libc_Rethrow_C05540(cursor778[GA2_DISC] + (Second ? 16u : 0u));
    }
}
} // namespace
// orig zettai 0x2641c0, mugen-1 0x27fdc8, mugen-2 0x265c70, eigou-1 0x28cb48, eigou-2 0x280e38; cluster C05598
void Libc_RaiseType_C05598()
{
    raise778<false>();
}
// orig zettai 0x264228, mugen-1 0x27fe30, mugen-2 0x265cd8, eigou-1 0x28cbb0, eigou-2 0x280ea0; cluster C05599
void Libc_RaiseType_C05599()
{
    raise778<true>();
}
// orig zettai 0x2642c8, mugen-1 0x27fed0, mugen-2 0x265d78, eigou-1 0x28cc50, eigou-2 0x280f40; cluster C05601
uint32_t Libc_TypeWord_C05601(uint64_t object)
{
    const auto sp = static_cast<uint32_t>(reg778(29)) - 16u;
    set778(29, sp);
    store<uint64_t>(sp, reg778(31));
    uint32_t result;
    if (object)
    {
        const auto method = load<uint32_t>(load<uint32_t>(static_cast<uint32_t>(object)) + 4u);
        result = ::ga2::call<uint32_t(uint64_t)>(method, object);
    }
    else
    {
        set778(31, entry778[GA2_DISC] + 0x138u);
        Libc_RaiseType_C05599();
        result = static_cast<uint32_t>(reg778(2));
    }
    const auto word = load<uint32_t>(result);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], load<uint64_t>(sp));
    set778(29, sp + 16u);
    return word;
}
GA2_END_DISC_NS

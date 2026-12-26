#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::load;
using ::ga2::store;
using ::ga2::gptr;
namespace
{
inline uint64_t handleImmediate504_sx(uint32_t word)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}

inline int32_t handleImmediate504_error(uint32_t object, uint32_t status)
{
    ::ga2::store<uint32_t>(object + 0x2cu, status);
    ::ga2::store<uint32_t>(object + 0x30u, 2u);
    return -3;
}

inline bool handleImmediate504_read4(uint32_t object, uint32_t sp, uint32_t &value)
{
    const uint32_t cursor = ::ga2::load<uint32_t>(object + 0x20u);
    const uint32_t last = cursor + 3u;
    if (static_cast<int32_t>(last) < 0)
        return false;
    const uint32_t context = ::ga2::load<uint32_t>(object + 0x1cu);
    const uint32_t descriptor = ::ga2::load<uint32_t>(context + 0x24u);
    if (!(last < ::ga2::load<uint32_t>(descriptor + 0x30u)))
        return false;
    const uint32_t bytes = ::ga2::load<uint32_t>(descriptor + 0x2cu) + cursor;
    value = static_cast<uint32_t>(::ga2::load<uint8_t>(bytes)) |
            (static_cast<uint32_t>(::ga2::load<uint8_t>(bytes + 1u)) << 8) |
            (static_cast<uint32_t>(::ga2::load<uint8_t>(bytes + 2u)) << 16) |
            (static_cast<uint32_t>(::ga2::load<uint8_t>(bytes + 3u)) << 24);
    ::ga2::store<uint32_t>(object + 0x20u, cursor + 4u);
    (void)sp;
    return true;
}

inline int32_t handleImmediate504_push(uint32_t object, uint32_t value, int32_t resume = -4)
{
    const uint32_t current = ::ga2::load<uint32_t>(object + 0x0cu);
    const uint32_t next = current + 4u;
    const uint32_t limit = ::ga2::load<uint32_t>(object + 4u) + ::ga2::load<uint32_t>(object + 8u);
    if (limit < next)
        return handleImmediate504_error(object, 0x0bu);

    const uint32_t previousMinimum = ::ga2::load<uint32_t>(object + 0x10u);
    ::ga2::store<uint32_t>(current, value);
    if (current < previousMinimum)
        ::ga2::store<uint32_t>(object + 0x10u, current);
    ::ga2::store<uint32_t>(object + 0x0cu, next);
    if (::ga2::load<uint32_t>(object + 0x18u) < next)
        ::ga2::store<uint32_t>(object + 0x18u, next);
    return resume;
}
}

// Immediate values, indexed locals, callback results and stack operations.
int32_t handleImmediate504(uint32_t object, uint32_t sp, uint32_t op)
{
    if (op == 1u)
    {
        uint32_t value = 0u;
        if (!handleImmediate504_read4(object, sp, value))
            return handleImmediate504_error(object, 9u);
        ::ga2::store<uint32_t>(sp + 0x20u, value);
        ::ga2::store<uint32_t>(sp, value);
        return handleImmediate504_push(object, value);
    }
    if (op == 2u)
    {
        const uint32_t cursor = ::ga2::load<uint32_t>(object + 0x20u);
        if (static_cast<int32_t>(cursor) < 0)
            return handleImmediate504_error(object, 9u);
        const uint32_t context = ::ga2::load<uint32_t>(object + 0x1cu);
        const uint32_t descriptor = ::ga2::load<uint32_t>(context + 0x24u);
        if (!(cursor < ::ga2::load<uint32_t>(descriptor + 0x30u)))
            return handleImmediate504_error(object, 9u);
        const uint32_t index = ::ga2::load<uint8_t>(::ga2::load<uint32_t>(descriptor + 0x2cu) + cursor);
        ::ga2::store<uint32_t>(object + 0x20u, cursor + 1u);
        const int16_t count = ::ga2::load<int16_t>(context + 0x2au);
        if (static_cast<int32_t>(index) >= static_cast<int32_t>(count))
            return handleImmediate504_error(object, 2u);
        const uint32_t value = ::ga2::load<uint32_t>(context + 0x30u + (index << 2));
        ::ga2::store<uint32_t>(sp, value);
        return handleImmediate504_push(object, value);
    }
    if (op == 3u || op == 4u)
    {
        uint32_t key = 0u;
        if (!handleImmediate504_read4(object, sp, key))
            return handleImmediate504_error(object, 9u);
        const uint32_t resultSlot = sp + (op == 3u ? 4u : 8u);
        const uint32_t fn = ::ga2::load<uint32_t>(object + (op == 3u ? 0x88u : 0x90u));
        const uint32_t arg3 = ::ga2::load<uint32_t>(object + 0x28u);
        const uint64_t returned = ::ga2::call<uint64_t(::ga2::gptr<void>, uint64_t, ::ga2::gptr<void>, uint64_t)>(
            fn, ::ga2::gptr<void>(object), handleImmediate504_sx(key), ::ga2::gptr<void>(resultSlot), handleImmediate504_sx(arg3));
        // The callback returns a success flag and writes its value through a2.
        if (returned == 0u) return handleImmediate504_error(object, 3u);
        const uint32_t value = ::ga2::load<uint32_t>(resultSlot);
        ::ga2::store<uint32_t>(sp, value);
        return handleImmediate504_push(object, value, -1);
    }
    if (op == 5u)
    {
        const uint32_t value = ::ga2::load<uint32_t>(object + 0x24u);
        ::ga2::store<uint32_t>(sp, value);
        return handleImmediate504_push(object, value);
    }
    if (op == 6u)
    {
        const uint32_t context = ::ga2::load<uint32_t>(object + 0x1cu);
        const int32_t count = ::ga2::load<int16_t>(context + 0x2au);
        const uint32_t end = context + 0x34u + (static_cast<uint32_t>(count) << 2);
        const uint32_t current = ::ga2::load<uint32_t>(object + 0x0cu);
        if (current < end)
            return handleImmediate504_error(object, 0x0cu);
        const uint32_t previous = current - 4u;
        const uint32_t value = ::ga2::load<uint32_t>(previous);
        ::ga2::store<uint32_t>(object + 0x0cu, previous);
        ::ga2::store<uint32_t>(sp, value);
        return -4;
    }
    return -2;
}

// Store a popped or immediate word, or update an existing local or external value.
int32_t handleLocal504(uint32_t object, uint32_t sp, uint32_t op)
{
    const bool local=op==7u || op==10u || op==13u || op==14u;
    const auto fail=[object](uint32_t code) { return handleImmediate504_error(object,code); };
    uint32_t key=0;
    if (local) {
        const uint32_t ip=load<uint32_t>(object+0x20u);
        if (static_cast<int32_t>(ip)<0) return fail(9);
        const uint32_t context=load<uint32_t>(object+0x1cu);
        const uint32_t image=load<uint32_t>(context+0x24u);
        if (ip>=load<uint32_t>(image+0x30u)) return fail(9);
        key=load<uint8_t>(load<uint32_t>(image+0x2cu)+ip);
        store<uint32_t>(object+0x20u,ip+1u);
    } else if (!handleImmediate504_read4(object,sp,key)) return fail(9);

    const uint32_t context=load<uint32_t>(object+0x1cu);
    const int32_t count=load<int16_t>(context+0x2au);
    const uint32_t slot=context+0x30u+4u*key;
    uint32_t value=0;
    if (op<=9u) {
        const uint32_t top=load<uint32_t>(object+0xcu);
        const uint32_t floor=context+0x34u+4u*static_cast<uint32_t>(count);
        if (top<floor) return fail(12);
        value=load<uint32_t>(top-4u);
        store<uint32_t>(object+0xcu,top-4u);
    } else if (op<=12u) {
        if (!handleImmediate504_read4(object,sp,value)) return fail(9);
        store<uint32_t>(sp+0x24u+4u*(op-10u),value);
    } else {
        if (local) {
            if (static_cast<int32_t>(key)>=count) return fail(2);
            value=load<uint32_t>(slot);
        } else {
            const uint32_t output=sp+(op==15u?0xcu:0x10u);
            const uint64_t ok=::ga2::call<uint64_t(gptr<void>,uint64_t,gptr<void>,uint64_t)>(
                load<uint32_t>(object+0x88u),gptr<void>(object),handleImmediate504_sx(key),
                gptr<void>(output),handleImmediate504_sx(load<uint32_t>(object+0x28u)));
            if (!ok) return fail(3);
            value=load<uint32_t>(output);
        }
        store<uint32_t>(sp,value);
        value+=(op==13u || op==15u)?1u:0xffffffffu;
    }
    store<uint32_t>(sp,value);
    if (local) {
        if (static_cast<int32_t>(key)>=count) return fail(2);
        const uint32_t minimum=load<uint32_t>(object+0x10u);
        store<uint32_t>(slot,value);
        if (slot<minimum) store<uint32_t>(object+0x10u,slot);
        return -4;
    }
    const bool boolean=op==9u || op==12u;
    const uint64_t ok=::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t,uint64_t)>(
        load<uint32_t>(object+(boolean?0x8cu:0x84u)),gptr<void>(object),handleImmediate504_sx(key),
        boolean?static_cast<uint64_t>(value!=0u):handleImmediate504_sx(value),
        handleImmediate504_sx(load<uint32_t>(object+0x28u)));
    return ok ? -1 : fail(3);
}


// C04494 +0xeb0..+0x1e97, identical on all five discs. The VM stack grows upward.
// -4 resumes at +0x2c04 with the existing t7; -3 returns the stored error state.
int32_t arithmetic504(uint32_t object, uint32_t sp, uint32_t op)
{
    const auto error = [object](uint32_t code) {
        store<uint32_t>(object + 0x2cu, code);
        store<uint32_t>(object + 0x30u, 2u);
        return -3;
    };
    const uint32_t header = load<uint32_t>(object + 0x1cu);
    const auto limit = [header]() {
        const auto slots = static_cast<int32_t>(load<int16_t>(header + 0x2au));
        return header + 0x34u + (static_cast<uint32_t>(slots) << 2);
    };
    uint32_t top = load<uint32_t>(object + 0xcu);
    if (top < limit()) return error(12);
    const uint32_t first = load<uint32_t>(top - 4u);
    store<uint32_t>(object + 0xcu, top - 4u);
    store<uint32_t>(sp, first);
    if (op != 18 && op != 26) {
        const uint32_t minTop = limit();
        top = load<uint32_t>(object + 0xcu);
        if (top < minTop) return error(12);
        store<uint32_t>(object + 0xcu, top - 4u);
        store<uint32_t>(sp + 0x30u, load<uint32_t>(top - 4u));
    }

    const auto push = [object](uint32_t at, uint32_t base, uint32_t offset) {
        const uint32_t next = at + 4u;
        if (base + load<uint32_t>(object + 8u) < next) return false;
        const uint32_t low = load<uint32_t>(object + 0x10u);
        store<uint32_t>(at, load<uint32_t>(offset));
        if (at < low) store<uint32_t>(object + 0x10u, at);
        store<uint32_t>(object + 0xcu, next);
        if (load<uint32_t>(object + 0x18u) < next) store<uint32_t>(object + 0x18u, next);
        return true;
    };
    if (op == 17) {
        const uint32_t at = load<uint32_t>(object + 0xcu);
        const uint32_t base = load<uint32_t>(object + 4u);
        if (!push(at, base, sp)) return error(11);
        if (!push(load<uint32_t>(object + 0xcu), base, sp + 0x30u)) return error(11);
        return -4;
    }
    const uint32_t rhs = load<uint32_t>(sp);
    const uint32_t lhs = (op == 18 || op == 26) ? 0u : load<uint32_t>(sp + 0x30u);
    const int64_t left = static_cast<int32_t>(lhs);
    const int64_t right = static_cast<int32_t>(rhs);
    uint32_t result;
    switch (op) {
    case 18: result = 0u - rhs; break;
    case 19: result = lhs + rhs; break;
    case 20: result = lhs - rhs; break;
    case 21: result = lhs * rhs; break;
    case 22:
        if (!rhs) return error(10);
        result = static_cast<uint32_t>(left / right);
        break;
    case 23:
        if (!rhs) return error(10);
        result = static_cast<uint32_t>(left % right);
        break;
    case 24: result = lhs && rhs; break;
    case 25: result = lhs || rhs; break;
    case 26: result = !rhs; break;
    case 27: result = lhs == rhs; break;
    case 28: result = lhs != rhs; break;
    case 29: result = left < right; break;
    case 30: result = left > right; break;
    case 31: result = left <= right; break;
    case 32: result = left >= right; break;
    default: __builtin_unreachable();
    }
    store<uint32_t>(sp, result);
    const uint32_t at = load<uint32_t>(object + 0xcu);
    return push(at, load<uint32_t>(object + 4u), sp) ? -4 : error(11);
}


inline int32_t handleBranch504(uint32_t object, uint32_t sp, uint32_t op)
{
    using ::ga2::load;
    using ::ga2::store;

    const auto fail = [object](uint32_t status) -> int32_t {
        store<uint32_t>(object + 0x2cu, status);
        store<uint32_t>(object + 0x30u, 2u);
        return -3;
    };
    const uint32_t program = load<uint32_t>(object + 0x1cu);
    const uint32_t image = load<uint32_t>(program + 0x24u);
    const uint32_t imageLength = load<uint32_t>(image + 0x30u);
    const int16_t tableCount = load<int16_t>(program + 0x2au);
    const uint32_t tableEnd = program + 0x34u +
        static_cast<uint32_t>(static_cast<int32_t>(tableCount) * 4);

    const auto readWord = [object, image, imageLength](uint32_t &word) -> bool {
        const uint32_t cursor = load<uint32_t>(object + 0x20u);
        const uint32_t last = cursor + 3u;
        if (static_cast<int32_t>(last) < 0 || last >= imageLength)
            return false;
        const uint32_t bytes = load<uint32_t>(image + 0x2cu) + cursor;
        word = static_cast<uint32_t>(load<uint8_t>(bytes)) |
               (static_cast<uint32_t>(load<uint8_t>(bytes + 1u)) << 8u) |
               (static_cast<uint32_t>(load<uint8_t>(bytes + 2u)) << 16u) |
               (static_cast<uint32_t>(load<uint8_t>(bytes + 3u)) << 24u);
        store<uint32_t>(object + 0x20u, cursor + 4u);
        return true;
    };
    const auto popWord = [object, sp, tableEnd](uint32_t &value) -> bool {
        const uint32_t cursor = load<uint32_t>(object + 0x0cu);
        if (cursor < tableEnd)
            return false;
        const uint32_t poppedAt = cursor - 4u;
        value = load<uint32_t>(poppedAt);
        store<uint32_t>(object + 0x0cu, poppedAt);
        store<uint32_t>(sp, value);
        return true;
    };

    if (op == 33u)
    {
        uint32_t index = 0u;
        if (!readWord(index)) return fail(9u);
        if (static_cast<int32_t>(index) < 0 || index >= imageLength) return fail(9u);
        store<uint32_t>(object + 0x20u, index);
        return -4; // 0x21ee8c reaches the shared flags/continuation tail.
    }

    if (op == 34u)
    {
        uint32_t popped = 0u;
        if (!popWord(popped)) return fail(12u);
        uint32_t index = 0u;
        if (!readWord(index)) return fail(9u);
        if (popped != 0u)
            return -4; // the operand is consumed, then 0x21ef60 skips its validation.
        if (static_cast<int32_t>(index) < 0 || index >= imageLength) return fail(9u);
        store<uint32_t>(object + 0x20u, index);
        return -4;
    }

    if (op == 35u)
    {
        uint32_t popped = 0u;
        if (!popWord(popped)) return fail(12u);
        uint32_t index = 0u;
        if (!readWord(index)) return fail(9u);
        if (popped == 0u)
            return -4; // False condition consumes the immediate without jumping.

        if (static_cast<int32_t>(index) < 0 || index >= imageLength) return fail(9u);
        store<uint32_t>(object + 0x20u, index);
        return -4;
    }

    if (op == 36u)
    {
        const uint32_t cursor = load<uint32_t>(object + 0x20u);
        if (static_cast<int32_t>(cursor) < 0 || cursor >= imageLength)
            return fail(9u);
        const uint32_t byte = load<uint8_t>(load<uint32_t>(image + 0x2cu) + cursor);
        store<uint32_t>(object + 0x20u, cursor + 1u);

        uint32_t popped = 0u;
        if (!popWord(popped)) return fail(12u);
        store<uint32_t>(sp + 0x38u, popped);
        uint32_t lastCandidate = load<uint32_t>(sp + 0x34u);
        uint32_t selected = load<uint32_t>(sp + 0x18u);
        for (uint32_t i = 0u; i < byte; ++i)
        {
            uint32_t candidate = 0u;
            if (!readWord(candidate)) return fail(9u);
            store<uint32_t>(sp + 0x34u, candidate);
            // movn keeps the new candidate when popped == i; otherwise it
            // carries forward the previous +0x18 frame local.
            if (popped == i)
                selected = candidate;
            else
                selected = load<uint32_t>(sp + 0x18u);
            store<uint32_t>(sp + 0x18u, selected);
            lastCandidate = candidate;
        }

        // The listing chooses the final decoded value for a negative or
        // out-of-range selector; an in-range selector uses the matched local.
        if (static_cast<int32_t>(popped) < 0 || popped >= byte)
        {
            selected = lastCandidate;
            store<uint32_t>(sp + 0x18u, selected);
        }
        else
            selected = load<uint32_t>(sp + 0x18u);

        if (static_cast<int32_t>(selected) < 0 || selected >= imageLength)
            return fail(9u);
        store<uint32_t>(object + 0x20u, selected);
        return -4; // 0x21f258 reaches the shared flags/continuation tail.
    }

    return -2;
}

// Resolve a direct record or a name in another script, then replace or extend the VM frame.
int32_t handleRecord504(uint32_t object, uint32_t sp, uint32_t op)
{
    const bool named=op==38u || op==40u;
    const bool nested=op>=39u;
    const auto fail=[object](uint32_t code) { return handleImmediate504_error(object,code); };
    uint32_t index=0,keyIndex=0,argc=0;
    if (!handleImmediate504_read4(object,sp,index)) return fail(9);
    if (named) {
        if (!handleImmediate504_read4(object,sp,keyIndex)) return fail(9);
        store<uint32_t>(sp+0x38u,keyIndex);
    }
    if (nested) {
        const uint32_t ip=load<uint32_t>(object+0x20u);
        if (static_cast<int32_t>(ip)<0) return fail(9);
        const uint32_t image=load<uint32_t>(load<uint32_t>(object+0x1cu)+0x24u);
        if (ip>=load<uint32_t>(image+0x30u)) return fail(9);
        argc=load<uint8_t>(load<uint32_t>(image+0x2cu)+ip);
        store<uint32_t>(sp+(named?0x3cu:0x38u),argc);
        store<uint32_t>(object+0x20u,ip+1u);
    }
    uint32_t image=load<uint32_t>(load<uint32_t>(object+0x1cu)+0x24u);
    uint32_t record=0;
    if (!named) {
        const int32_t i=static_cast<int32_t>(index);
        if (i<0 || i>=load<int32_t>(image+0x28u)) return fail(6);
        record=load<uint32_t>(image+0x24u)+20u*index;
    } else {
        const uint32_t lookupOnly=(load<uint32_t>(object)>>1u)&1u;
        const auto owner=Common_GetIndexedPtrBounded_C04458(gptr<void>(image),static_cast<int32_t>(index));
        const auto key=Common_GetIndexedPtrBounded(gptr<void>(image),static_cast<int32_t>(keyIndex));
        if (!owner.addr) return fail(14);
        const auto found=C04489(gptr<void>(object),gptr<const char>(owner.addr),lookupOnly);
        if (!found.addr) return fail(lookupOnly?15:13);
        image=load<uint32_t>(found.addr+8u);
        for (int32_t i=0;i<load<int32_t>(image+0x28u);++i) {
            const uint32_t offset=20u*static_cast<uint32_t>(i);
            const uint32_t entry=load<uint32_t>(image+0x24u)+offset;
            const auto name=Common_GetIndexedPtrBounded(gptr<void>(image),load<int32_t>(entry));
            if (Libc_strcmp(gptr<const char>(name),gptr<const char>(key))==0) {
                record=load<uint32_t>(image+0x24u)+offset;
                break;
            }
        }
        if (!record) return fail(14);
    }
    const uint32_t result=Common_StoreRecord(gptr<void>(object),gptr<void>(image),gptr<void>(record),
                                             static_cast<int32_t>(argc),nested?1u:0u);
    return result ? fail(result) : -1;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

constexpr uint32_t kAssertText[]{0x002e9420u, 0x00306bc0u, 0x002eb0c0u, 0x00315430u, 0x00308050u};
constexpr uint32_t kAssertFile[]{0x002e93e8u, 0x00306b20u, 0x002eb088u, 0x00315390u, 0x00307fb0u};

void report504(bool missingName)
{
    auto &ctx = *::ga2::g_env.ctx;
    ::ga2::abi::setScalarReg(ctx.r[4], kAssertText[GA2_DISC] + (missingName ? 0x28u : 0u));
    ::ga2::abi::setScalarReg(ctx.r[5], kAssertFile[GA2_DISC]);
    ::ga2::abi::setScalarReg(ctx.r[6], missingName ? 0x5cfu : 0x5bdu);
    Common_C04477();
}

// The listing's shared error tail writes these fields before returning through
// the normal frame epilogue (0x21fb48..0x21fb80 and disc-equivalent offsets).
int32_t error504(uint32_t object, uint32_t code)
{
    store<uint32_t>(object + 0x2cu, code);
    store<uint32_t>(object + 0x30u, 2u);
    return -3;
}

int32_t rewind504(uint32_t object, uint32_t sp, uint32_t op);

int32_t popReturnValue504(uint32_t object, uint32_t sp)
{
    const uint32_t current = load<uint32_t>(object + 0x1cu);
    const uint32_t cursor = load<uint32_t>(object + 0x0cu);
    const uint32_t count = static_cast<uint32_t>(load<int16_t>(current + 0x2au));
    const uint32_t lowerBound = current + (count << 2u) + 0x34u;
    if (cursor >= lowerBound)
    {
        const uint32_t newCursor = cursor - 4u;
        const uint32_t word = load<uint32_t>(newCursor);
        store<uint32_t>(object + 0x0cu, newCursor);
        store<uint32_t>(sp, word);
        store<uint32_t>(object + 0x24u, word);
        return rewind504(object, sp, 42u);
    }
    return error504(object, 12u);
}

// Shared record rewind/name-cache body used after opcode 41's handler returns
// result 2 and by opcodes 42/43. Return -3 only after the error fields are set.
int32_t rewind504(uint32_t object, uint32_t sp, uint32_t op)
{
    if (op != 42u) {
        store<uint32_t>(sp, 0u);
        store<uint32_t>(object + 0x24u, 0u);
    }
    uint32_t current = load<uint32_t>(object + 0x1cu);
    const uint32_t base = load<uint32_t>(object + 4u);

    if (current == base)
    {
        store<uint32_t>(object + 0x30u, 0u);
        return 0;
    }

    const uint32_t count = static_cast<uint32_t>(load<int16_t>(current + 0x28u));
    const uint32_t cursor = current - (count << 2u);
    store<uint32_t>(object + 0x0cu, cursor);
    if (cursor < base)
    {
        report504(false);
        current = load<uint32_t>(object + 0x1cu);
    }

    const uint32_t back = load<uint32_t>(current);
    const uint32_t previous = current - back;
    const uint32_t cached = load<uint32_t>(previous + 0x24u);
    store<uint32_t>(object + 0x20u, load<uint32_t>(current + 0x2cu));
    store<uint32_t>(object + 0x1cu, previous);
    if (cached == 0u)
    {
        const uint32_t lookupOnly = (load<uint32_t>(object) >> 1u) & 1u;
        const gptr<void> node = C04489(gptr<void>(object), gptr<const char>(previous + 4u), lookupOnly);
        if (node.addr == 0u && lookupOnly != 0u)
            return error504(object, 15u);
        if (node.addr == 0u)
            report504(true);
        store<uint32_t>(load<uint32_t>(object + 0x1cu) + 0x24u, load<uint32_t>(node.addr + 8u));
    }
    if (op == 41u && load<int32_t>(object + 0x5cu) >= 0) return -2;
    return -1;
}

int32_t fetch41AndDispatch504(uint32_t object, uint32_t sp)
{
    const int32_t start = load<int32_t>(object + 0x20u);
    const int32_t lastWordByte = static_cast<int32_t>(static_cast<uint32_t>(start) + 3u);
    if (lastWordByte < 0)
        return error504(object, 9u);

    const uint32_t program = load<uint32_t>(object + 0x1cu);
    const uint32_t image = load<uint32_t>(program + 0x24u);
    const uint32_t length = load<uint32_t>(image + 0x30u);
    if (static_cast<uint32_t>(lastWordByte) >= length)
        return error504(object, 9u);
    const uint32_t bytes = load<uint32_t>(image + 0x2cu);

    // Four explicit lbu-equivalent reads preserve the unaligned guest access
    // and the little-endian word assembled by 0x21f854..0x21f87c.
    const uint32_t at = bytes + static_cast<uint32_t>(start);
    const uint32_t operand = static_cast<uint32_t>(load<uint8_t>(at)) |
                             (static_cast<uint32_t>(load<uint8_t>(at + 1u)) << 8u) |
                             (static_cast<uint32_t>(load<uint8_t>(at + 2u)) << 16u) |
                             (static_cast<uint32_t>(load<uint8_t>(at + 3u)) << 24u);
    const int32_t afterWord = static_cast<int32_t>(static_cast<uint32_t>(start) + 4u);
    store<uint32_t>(object + 0x20u, static_cast<uint32_t>(afterWord));

    if (afterWord < 0 || static_cast<uint32_t>(afterWord) >= length)
        return error504(object, 9u);
    const uint32_t count = load<uint8_t>(bytes + static_cast<uint32_t>(afterWord));
    store<uint32_t>(sp + 0x38u, count);
    store<uint32_t>(object + 0x20u, static_cast<uint32_t>(afterWord) + 1u);
    const int32_t dispatched = Common_DispatchHandler_C04490(
        gptr<void>(object), handleImmediate504_sx(operand), load<uint32_t>(sp + 0x38u), static_cast<uint64_t>(sp + 0x14u));
    if (dispatched == 0)
        return error504(object, 5u);

    if (load<uint32_t>(sp + 0x14u) != 2u)
    {
        // bnel's delay slot reloads +0x5c, followed by the signed test and t7
        // delay-slot load at the shared continuation.
        return load<int32_t>(object + 0x5cu) < 0 ? -1 : -2;
    }
    return rewind504(object, sp, 41u);
}
}

int32_t handleReturn504(uint32_t object, uint32_t sp, uint32_t op)
{
    if (op == 41u)
        return fetch41AndDispatch504(object, sp);
    if (op == 42u)
        return popReturnValue504(object, sp);
    if (op == 43u)
        return rewind504(object, sp, op);
    return -5;
}
#endif

}
// orig zettai 0x21cf58, mugen-1 0x236950, mugen-2 0x21ea08, eigou-1 0x243650, eigou-2 0x2379c0; cluster C04494
// Execute the ASN VM from its byte cursor until it yields, stops or records an error.
int32_t C04494(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x90u);
    for (uint32_t i=0;i<8;++i) w114::save(frame,0x40u+8u*i,16u+i);
    w114::save(frame,0x80u,30u);
    w114::save(frame,0x88u,31u);
    const uint32_t object=self.addr, sp=frame.addr();
    const int32_t initial=load<int32_t>(object+0x30u);
    store<uint32_t>(sp+0x18u,0u);
    if (initial!=1 || load<uint32_t>(object+0x2cu)!=0u) return initial;
    const int32_t handled=C04491(self);
    int32_t state=load<int32_t>(object+0x30u);
    if (handled || state!=initial) return state;

    const auto fail=[object](uint32_t code) {
        store<uint32_t>(object+0x2cu,code);
        store<uint32_t>(object+0x30u,2u);
        return load<int32_t>(object+0x30u);
    };
    for (;;) {
        const int32_t cursor=load<int32_t>(object+0x20u);
        if (cursor<0) return fail(9u);
        const uint32_t header=load<uint32_t>(object+0x1cu);
        const uint32_t image=load<uint32_t>(header+0x24u);
        if (static_cast<uint32_t>(cursor)>=load<uint32_t>(image+0x30u))
            return fail(9u);
        const uint32_t program=load<uint32_t>(image+0x2cu);
        const uint32_t index=load<uint32_t>(object+0x20u);
        const uint32_t op=load<uint8_t>(program+index);
        store<uint32_t>(sp+0x1cu,op);
        store<uint32_t>(object+0x20u,index+1u);
        if (op>=45u) return fail(1u);
        if (op==44u) return state;
        int32_t action;
        if (op==0u) action=-1;
        else if (op<=6u) action=handleImmediate504(object,sp,op);
        else if (op<=16u) action=handleLocal504(object,sp,op);
        else if (op<=32u) action=arithmetic504(object,sp,op);
        else if (op<=36u) action=handleBranch504(object,sp,op);
        else if (op<=40u) action=handleRecord504(object,sp,op);
        else action=handleReturn504(object,sp,op);
        if (action>=0) return action;
        if (action==-2 || action==-3) return load<int32_t>(object+0x30u);
        if (action==-1) state=load<int32_t>(object+0x30u);
        if ((load<uint32_t>(object)&6u)==6u || state!=1) return state;
    }
}


GA2_END_DISC_NS

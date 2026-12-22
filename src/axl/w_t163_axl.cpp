// Wave t163, axl: the clump/atomic option allocators (C04860, C04861) and six accessors of the circular texture layer list at
// object + 0x50 (C04873, C04874, C04876-C04878) that report a missing layer. Names are descriptive; the string names come from
// the messages the functions print ("AxlAtomicSetOption", "AxlClumpSetOption", "l_AxlMatTexGetTextureMapping").
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t163.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    inline uint64_t sx163(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // printf with up to two consumed arguments (the other argument registers hold nothing the formats read).
    void print163(uint32_t format, uint64_t a1, uint64_t a2)
    {
        Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    void warnLayer163(uint32_t object, uint64_t n)
    {
        print163(kData_Str_Warning_t163, sx163(kData_Str_LayerFunc_t163), 0u);
        print163(kData_Str_LayerMissing_t163, n, sx163(::ga2::load<uint32_t>(object + 0x58u) - 1u));
    }

    // The element (list link at +0x10) that is n links after the first; 0 after the two warnings (empty list, n past the end).
    // n is compared as a whole register (sltu) with the sign-extended 32 bit counter.
    uint32_t layerElement163(uint32_t object, uint64_t n)
    {
        const uint32_t head = object + 0x50u;
        uint32_t node = ::ga2::load<uint32_t>(object + 0x50u);
        if (node == head)
        {
            warnLayer163(object, n);
            return 0u;
        }
        if (n != 0u)
        {
            uint32_t count = 0u;
            do
            {
                node = ::ga2::load<uint32_t>(node);
                if (node == head)
                {
                    warnLayer163(object, n);
                    return 0u;
                }
                ++count;
            } while (sx163(count) < n);
        }
        return node - 0x10u;
    }

    struct OptionWords163
    {
        uint32_t offset, size, base, arg1, arg2, arg3, name, message;
    };

    // The body C04860 and C04861 share (the two differ in their words and strings only). The registered size is compared as
    // a whole register with the sign-extended word.
    int32_t setOption163(const OptionWords163 &w, int64_t size, uint32_t a1, uint32_t a2, uint32_t a3)
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x20, w114::kS4);
        w114::save(frame, 0x28, w114::kRa);
        const int32_t current = static_cast<int32_t>(::ga2::load<uint32_t>(w.size));
        if (static_cast<int64_t>(current) != size)
        {
            if (current > 0)
            {
                print163(kData_Str_Warning_t163, sx163(w.name), 0u);
                print163(w.message, sx163(::ga2::load<uint32_t>(w.size)), 0u);
                const uint32_t registered = ::ga2::load<uint32_t>(w.size);
                const uint32_t total = ::ga2::load<uint32_t>(w.offset);
                ::ga2::store<uint32_t>(w.size, 0u);
                ::ga2::store<uint32_t>(w.offset, total - registered);
            }
            ::ga2::store<uint32_t>(w.size, static_cast<uint32_t>(size));
            const uint32_t total = ::ga2::load<uint32_t>(w.offset);
            const uint32_t next = total + static_cast<uint32_t>(size);
            ::ga2::store<uint32_t>(w.base, total);
            ::ga2::store<uint32_t>(w.offset, next);
        }
        const uint32_t base = ::ga2::load<uint32_t>(w.base);
        ::ga2::store<uint32_t>(w.arg1, a1);
        ::ga2::store<uint32_t>(w.arg2, a2);
        ::ga2::store<uint32_t>(w.arg3, a3);
        return static_cast<int32_t>(base);
    }
}

// orig zettai 0x00239c90, mugen-1 0x00253710, mugen-2 0x0023b740, eigou-1 0x00260410, eigou-2 0x00254780; cluster C04860
// descriptive name (the message names AxlAtomicSetOption): registers an atomic option of `size` bytes: a different size releases
// a positive registered one (two warnings) and takes `size` bytes at the running total; stores the three words; returns the
// option's offset.
int32_t Axl_AtomicSetOption_C04860(int64_t size, uint32_t a1, uint32_t a2, uint32_t a3)
{
    return setOption163({kData_Word_AtomicOffset_t163, kData_Word_AtomicSize_t163, kData_Word_AtomicBase_t163,
                         kData_Word_AtomicArg1_t163, kData_Word_AtomicArg2_t163, kData_Word_AtomicArg3_t163,
                         kData_Str_AtomicSetOption_t163, kData_Str_AtomicAlready_t163},
                        size, a1, a2, a3);
}

// orig zettai 0x00239d70, mugen-1 0x002537f0, mugen-2 0x0023b820, eigou-1 0x002604f0, eigou-2 0x00254860; cluster C04861
// descriptive name (the message names AxlClumpSetOption): C04860 for the clump option words.
int32_t Axl_ClumpSetOption_C04861(int64_t size, uint32_t a1, uint32_t a2, uint32_t a3)
{
    return setOption163({kData_Word_ClumpOffset_t163, kData_Word_ClumpSize_t163, kData_Word_ClumpBase_t163,
                         kData_Word_ClumpArg1_t163, kData_Word_ClumpArg2_t163, kData_Word_ClumpArg3_t163,
                         kData_Str_ClumpSetOption_t163, kData_Str_ClumpAlready_t163},
                        size, a1, a2, a3);
}

// orig zettai 0x0023a448, mugen-1 0x00253ec8, mugen-2 0x0023bef8, eigou-1 0x00260bc8, eigou-2 0x00254f38; cluster C04873
// descriptive name: the address 0x34 past the object the n-th layer's first word names; 0 for a zero word or a missing layer.
gptr<void> Axl_GetLayerWord0Plus34_C04873(gptr<void> object, uint64_t n)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t element = layerElement163(object.addr, n);
    if (element == 0u)
        return gptr<void>(0u);
    const uint32_t word = ::ga2::load<uint32_t>(element);
    return gptr<void>(word == 0u ? 0u : word + 0x34u);
}

// orig zettai 0x0023a520, mugen-1 0x00253fa0, mugen-2 0x0023bfd0, eigou-1 0x00260ca0, eigou-2 0x00255010; cluster C04874
// descriptive name: the word at +0xc of the n-th layer; 0 for a missing layer.
uint32_t Axl_GetLayerWordC_C04874(gptr<void> object, uint64_t n)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t element = layerElement163(object.addr, n);
    return element == 0u ? 0u : ::ga2::load<uint32_t>(element + 0xCu);
}

// orig zettai 0x0023a6d0, mugen-1 0x00254150, mugen-2 0x0023c180, eigou-1 0x00260e50, eigou-2 0x002551c0; cluster C04876
// descriptive name: the float at +8 of the n-th layer; -1.0 for a missing layer.
float Axl_GetLayerFloat8_C04876(gptr<void> object, uint64_t n)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t element = layerElement163(object.addr, n);
    return element == 0u ? -1.0f : ::ga2::load<float>(element + 8u);
}

// orig zettai 0x0023a7a0, mugen-1 0x00254220, mugen-2 0x0023c250, eigou-1 0x00260f20, eigou-2 0x00255290; cluster C04877
// descriptive name: stores the float at +8 of the n-th layer and returns 1; 0 for a missing layer.
int32_t Axl_SetLayerFloat8_C04877(gptr<void> object, uint64_t n, float value)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    ::ga2::store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t element = layerElement163(object.addr, n);
    if (element == 0u)
        return 0;
    ::ga2::store<float>(element + 8u, value);
    return 1;
}

// orig zettai 0x0023a880, mugen-1 0x00254300, mugen-2 0x0023c330, eigou-1 0x00261000, eigou-2 0x00255370; cluster C04878
// descriptive name: the low four bits of the word at +4 of the n-th layer; 0 for a missing layer.
uint32_t Axl_GetLayerFlagsLow4_C04878(gptr<void> object, uint64_t n)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t element = layerElement163(object.addr, n);
    return element == 0u ? 0u : ::ga2::load<uint32_t>(element + 4u) & 0xFu;
}
GA2_END_DISC_NS

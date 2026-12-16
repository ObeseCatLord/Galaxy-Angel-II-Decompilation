#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/ee.h"

#include <cstring>

GA2_BEGIN_DISC_NS
void Libc_BfreeGuestEffects();
void Libc_McmpGuestEffects();
void Libc_RatioGuestEffects();
void Libc_UlpGuestEffects();
void Libgcc_FixdfdiGuestEffects();
void Libgcc_Subdf3GuestEffects();
void Libgcc_Adddf3GuestEffects();
void Libgcc_Muldf3GuestEffects();
void Libgcc_Divdf3GuestEffects();
void Libgcc_Cmpdf2GuestEffects();
void Libgcc_FloatsidfGuestEffects();
void Libgcc_FloatdidfGuestEffects();

namespace
{
    using ::ga2::gptr;

    // C05677 (_strtod_r), shared scanner, approximation, and Bigint correction.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x00269398u, leadingTable = 0x004e5300u;
    constexpr uint32_t tens = 0x004e5690u, largePowers = 0x004e5758u,
                       tinyPowers = 0x004e5780u, overflowWord = 0x004e57a8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x00284fa0u, leadingTable = 0x00502ed0u;
    constexpr uint32_t tens = 0x00503260u, largePowers = 0x00503328u,
                       tinyPowers = 0x00503350u, overflowWord = 0x00503378u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x0026ae48u, leadingTable = 0x004e6fa0u;
    constexpr uint32_t tens = 0x004e7330u, largePowers = 0x004e73f8u,
                       tinyPowers = 0x004e7420u, overflowWord = 0x004e7448u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x00291d20u, leadingTable = 0x00511740u;
    constexpr uint32_t tens = 0x00511ad0u, largePowers = 0x00511b98u,
                       tinyPowers = 0x00511bc0u, overflowWord = 0x00511be8u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t entry = 0x00286010u, leadingTable = 0x00504360u;
    constexpr uint32_t tens = 0x005046f0u, largePowers = 0x005047b8u,
                       tinyPowers = 0x005047e0u, overflowWord = 0x00504808u;
#endif
    constexpr uint32_t roundingThreshold = leadingTable + 0xb8u;
    constexpr uint64_t fractionMask = 0x000fffffffffffffull;
    constexpr uint64_t maximumFinite = 0x7fefffffffffffffull;
    constexpr uint64_t half = 0x3fe0000000000000ull;
    constexpr uint64_t negativeOne = 0xbff0000000000000ull;
    constexpr uint64_t one = 0x3ff0000000000000ull;
    constexpr unsigned at = 1u;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned t0 = 8u, t1 = 9u, t2 = 10u;
    constexpr unsigned s0 = 16u, s1 = 17u, s2 = 18u, s3 = 19u, s4 = 20u, s5 = 21u, s6 = 22u, s7 = 23u;
    constexpr unsigned sp = 29u, fp = 30u, ra = 31u;

    struct Scanner
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        uint32_t frame{};

        uint64_t get(unsigned reg) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); }
        uint32_t word(unsigned reg) const { return static_cast<uint32_t>(get(reg)); }
        int64_t signedReg(unsigned reg) const { return static_cast<int64_t>(get(reg)); }
        void set(unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); }
        void setWord(unsigned reg, uint32_t value)
        {
            set(reg, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
        }
        void move(unsigned dest, unsigned src) { set(dest, get(src)); }
        void advance() { setWord(s6, word(s6) + 1u); }
        uint8_t byte() const { return ::ga2::load<uint8_t>(word(s6)); }
        void loadChar(unsigned reg) { setWord(reg, static_cast<uint32_t>(static_cast<int8_t>(byte()))); }
        void delay(uint32_t site) { ctx->branch_pc = entry + site; }

        void checkpoint(uint32_t target)
        {
            ctx->pc = entry + target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        }

        template <typename Effects>
        void call(uint32_t site, uint32_t target, Effects effects, bool hasDelay = false)
        {
            setWord(ra, entry + site + 8u);
            ctx->pc = target;
            ctx->in_delay_slot = false;
            if (hasDelay)
                delay(site);
            ::ga2::abi::spin(8u);
            effects();
            ctx = ::ga2::g_env.ctx;
        }

        void begin()
        {
            frame = word(sp) - 0xa0u;
            setWord(sp, frame);
            set(a3, 0u);
            set(t2, 0u);
            for (unsigned reg = s0; reg <= s7; ++reg)
                ::ga2::store<uint64_t>(frame + 0x50u + (reg - s0) * 8u, get(reg));
            ::ga2::store<uint64_t>(frame + 0x90u, get(fp));
            ::ga2::store<uint64_t>(frame + 0x98u, get(ra));
            ::ga2::store<uint32_t>(frame + 8u, word(a2));
            ::ga2::store<uint32_t>(frame + 0xcu, 0u);
            set(s3, 0u);
            move(s6, a1);
            move(fp, a0);
        }

        void finish(bool loadEndPointer)
        {
            if (loadEndPointer)
                setWord(v1, ::ga2::load<uint32_t>(frame + 8u));
            if (word(v1))
                ::ga2::store<uint32_t>(word(v1), word(s6));
            setWord(a0, ::ga2::load<uint32_t>(frame + 0xcu));
            move(v0, s3);
            set(s0, ::ga2::load<uint64_t>(frame + 0x50u));
            if (word(a0))
            {
                move(a1, v0);
                set(a0, 0u);
                delay(0xeccu);
                call(0xedcu, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            }
            for (unsigned reg = s0; reg <= s7; ++reg)
                set(reg, ::ga2::load<uint64_t>(frame + 0x50u + (reg - s0) * 8u));
            set(fp, ::ga2::load<uint64_t>(frame + 0x90u));
            set(ra, ::ga2::load<uint64_t>(frame + 0x98u));
            setWord(sp, frame + 0xa0u);
            delay(0xf0cu);
            ctx->pc = word(ra);
            ctx->in_delay_slot = false;
        }

        bool leading()
        {
            for (;;)
            {
                loadChar(v1);
                set(v0, get(v1) < 0x2eu);
                set(a0, byte());
                delay(0x50u);
                if (!word(v0))
                    break;
                setWord(v0, word(v1) << 2u);
                setWord(v1, ::ga2::load<uint32_t>(leadingTable + word(v0)));
                const uint32_t landing = word(v1) - entry;
                if (landing == 0x90u)
                {
                    advance();
                    delay(0x90u);
                    checkpoint(0x48u);
                    continue;
                }
                if (landing == 0x3f4u)
                {
                    move(s6, a1);
                    delay(0x3f4u);
                    return false;
                }
                if (landing == 0x70u)
                {
                    setWord(v0, 1u);
                    ::ga2::store<uint32_t>(frame + 0xcu, 1u);
                }
                else if (landing != 0x78u)
                    break;
                advance();
                loadChar(v0);
                set(a0, byte());
                delay(0x80u);
                if (!word(v0))
                {
                    move(s6, a1);
                    delay(0x88u);
                    return false;
                }
                break;
            }

            setWord(v1, '0');
            setWord(v0, word(a0) << 24u);
            delay(0xa4u);
            if (word(a0) != '0')
                return true;
            setWord(t2, 1u);
            for (;;)
            {
                advance();
                loadChar(v0);
                set(a0, byte());
                delay(0xc4u);
                if (word(v0) != '0')
                    break;
                checkpoint(0xb0u);
            }
            const bool more = word(v0) != 0;
            setWord(v0, word(a0) << 24u);
            delay(0xccu);
            return more;
        }

        void scanWhole()
        {
            ::ga2::store<uint32_t>(frame + 0x18u, word(s6));
            loadChar(a0);
            set(s1, 0u);
            ::ga2::store<uint32_t>(frame + 0x20u, 0u);
            set(t0, 0u);
            set(s2, 0u);
            delay(0xecu);
            for (;;)
            {
                const int32_t ch = static_cast<int32_t>(word(a0));
                setWord(v0, '.');
                delay(0x14cu);
                if (ch < '0')
                    break;
                const uint32_t count = word(s2);
                set(v0, count < 9u);
                delay(0x158u);
                if (ch > '9')
                    break;
                checkpoint(0xf8u);
                set(v0, count < 16u);
                delay(0xf8u);
                const uint32_t digit = word(a0) - '0';
                if (count < 9u)
                {
                    setWord(v1, ::ga2::load<uint32_t>(frame + 0x20u));
                    setWord(v0, word(v1) * 10u + digit);
                    ::ga2::store<uint32_t>(frame + 0x20u, word(v0));
                    delay(0x118u);
                }
                else if (count < 16u)
                {
                    set(v0, get(s1) * 10u + get(a0));
                    set(s1, get(v0) - '0');
                }
                else
                    delay(0x120u);
                advance();
                setWord(s2, count + 1u);
                loadChar(a0);
            }
        }

        bool beginFraction()
        {
            move(s7, s2);
            delay(0x164u);
            if (word(a0) != '.')
                return false;
            advance();
            loadChar(a0);
            delay(0x170u);
            if (word(s2))
            {
                setWord(a2, word(a0) - '0');
                delay(0x1d0u);
                return get(a2) < 10u;
            }

            setWord(v0, '0');
            if (word(a0) == '0')
            {
                do
                {
                    advance();
                    loadChar(a0);
                    setWord(a3, word(a3) + 1u);
                    delay(0x19cu);
                    if (word(a0) != '0')
                        break;
                    checkpoint(0x188u);
                } while (true);
            }
            else
                delay(0x17cu);
            delay(0x1acu);
            if (word(a0) - '1' >= 9u)
                return false;
            move(t0, a3);
            set(a3, 0u);
            setWord(a2, word(a0) - '0');
            ::ga2::store<uint32_t>(frame + 0x18u, word(s6));
            delay(0x1c0u);
            return true;
        }

        void scanFraction()
        {
            if (!beginFraction())
                return;
            for (;;)
            {
                setWord(a3, word(a3) + 1u);
                delay(0x1d8u);
                if (word(a2))
                {
                    setWord(a0, 1u);
                    setWord(t0, word(t0) + word(a3));
                    delay(0x1e8u);
                    if (word(a3) > 1u)
                    {
                        setWord(a0, word(a3) - 1u);
                        do
                        {
                            const uint32_t count = word(s2) + 1u;
                            set(v0, word(s2) < 9u);
                            setWord(s2, count);
                            delay(0x1fcu);
                            if (count <= 9u)
                            {
                                setWord(v1, ::ga2::load<uint32_t>(frame + 0x20u));
                                ::ga2::store<uint32_t>(frame + 0x20u, word(v1) * 10u);
                            }
                            else if (count < 17u)
                                set(s1, get(s1) * 10u);
                            setWord(a0, word(a0) - 1u);
                            move(v0, s2);
                            delay(0x23cu);
                            if (!word(a0))
                                break;
                            checkpoint(0x1f8u);
                        } while (true);
                    }
                    const uint32_t count = word(s2) + 1u;
                    setWord(s2, count);
                    delay(0x24cu);
                    if (count <= 9u)
                    {
                        setWord(a0, ::ga2::load<uint32_t>(frame + 0x20u));
                        setWord(v0, word(a0) * 10u + word(a2));
                        ::ga2::store<uint32_t>(frame + 0x20u, word(v0));
                        delay(0x268u);
                    }
                    else
                    {
                        set(v0, count < 17u);
                        delay(0x274u);
                        if (count < 17u)
                        {
                            set(v0, get(s1) * 10u);
                            set(s1, get(v0) + get(a2));
                        }
                    }
                    set(a3, 0u);
                }
                advance();
                loadChar(a0);
                setWord(v0, word(a0) - '0');
                move(a2, v0);
                set(v1, get(a2) < 10u);
                if (!word(v1))
                    break;
                checkpoint(0x1d8u);
            }
        }

        bool scanExponent()
        {
            ::ga2::store<uint64_t>(frame + 0x10u, 0u);
            delay(0x2b0u);
            setWord(v0, 'e');
            if (word(a0) != 'e')
            {
                setWord(v0, 'E');
                if (word(a0) != 'E')
                    return true;
            }
            if (!word(s2) && !word(a3) && !word(t2))
            {
                move(s6, a1);
                delay(0x2d4u);
                return false;
            }
            if (word(s2))
                delay(0x2c4u);
            else if (word(a3))
                delay(0x2ccu);
            move(a1, s6);
            advance();
            loadChar(a0);
            set(t1, 0u);
            delay(0x2ecu);
            if (word(a0) == '+' || word(a0) == '-')
            {
                if (word(a0) == '-')
                    setWord(t1, 1u);
                advance();
                loadChar(a0);
            }
            else
                delay(0x2f8u);
            if (word(a0) - '0' >= 10u)
            {
                move(s6, a1);
                delay(0x314u);
                return true;
            }

            if (word(a0) == '0')
            {
                setWord(v0, '0');
                advance();
                for (;;)
                {
                    loadChar(a0);
                    if (word(a0) != '0')
                        break;
                    advance();
                    delay(0x344u);
                    checkpoint(0x330u);
                }
            }
            else
                delay(0x320u);

            set(v0, word(a0) - '1' < 9u);
            if (!word(v0))
            {
                delay(0x354u);
                return true;
            }

            setWord(a0, word(a0) - '0');
            move(a2, s6);
            ::ga2::store<uint64_t>(frame + 0x10u, get(a0));
            advance();
            loadChar(a0);
            if (static_cast<int32_t>(word(a0)) < '0')
                delay(0x374u);
            else
            {
                while (static_cast<int32_t>(word(a0)) <= '9')
                {
                    const uint64_t digits = ::ga2::load<uint64_t>(frame + 0x10u) * 10u + get(a0) - '0';
                    advance();
                    loadChar(a0);
                    set(v0, digits);
                    set(v1, static_cast<int32_t>(word(a0)) < '0');
                    ::ga2::store<uint64_t>(frame + 0x10u, digits);
                    delay(0x3acu);
                    if (word(v1))
                        break;
                    checkpoint(0x37cu);
                }
                if (static_cast<int32_t>(word(a0)) > '9')
                    delay(0x380u);
            }

            const bool small = word(s6) - word(a2) < 9u;
            set(v0, small);
            setWord(v1, 9999999u);
            set(a0, small ? ::ga2::load<uint64_t>(frame + 0x10u) : get(v1));
            delay(0x3ccu);
            ::ga2::store<uint64_t>(frame + 0x10u, get(a0));
            if (word(t1))
            {
                set(a0, 0u - get(a0));
                ::ga2::store<uint64_t>(frame + 0x10u, get(a0));
            }
            return true;
        }

        void initialApproximation()
        {
            setWord(s4, 16u);
            setWord(a0, ::ga2::load<uint32_t>(frame + 0x20u));
            if (!word(s7))
                move(s7, s2);
            set(v0, get(v0) - get(t0));
            ::ga2::store<uint64_t>(frame + 0x10u, get(v0));
            set(v0, signedReg(s2) < 17);
            if (word(v0))
                move(s4, s2);
            setWord(v1, static_cast<uint32_t>(::ga2::load<uint64_t>(frame + 0x10u)));
            ::ga2::store<uint32_t>(frame + 0x48u, word(v1));
            call(0x428u, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);

            move(a0, v0);
            setWord(v0, ::ga2::load<uint32_t>(frame + 0x20u));
            setWord(s0, ::ga2::load<uint32_t>(frame + 0x48u));
            delay(0x438u);
            if (signedReg(v0) < 0)
            {
                set(a1, 0x41f0000000000000ull);
                call(0x448u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
                move(a0, v0);
            }

            const bool wide = signedReg(s4) >= 10;
            move(s3, a0);
            setWord(v0, word(s2) - word(s4));
            delay(0x45cu);
            if (wide)
            {
                setWord(v0, word(s4) << 3u);
                move(a1, a0);
                set(a0, ::ga2::load<uint64_t>(tens - 9u * 8u + word(v0)));
                call(0x478u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                move(s3, v0);

                if (signedReg(s1) < 0)
                {
                    delay(0x484u);
                    set(v0, get(s1) >> 1u);
                    set(a0, (get(s1) & 1u) | get(v0));
                    call(0x4a4u, kAddr_Libgcc_floatdidf, Libgcc_FloatdidfGuestEffects, true);
                    move(a0, v0);
                    move(a1, a0);
                    call(0x4b4u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
                }
                else
                {
                    move(a0, s1);
                    call(0x48cu, kAddr_Libgcc_floatdidf, Libgcc_FloatdidfGuestEffects, true);
                }

                move(a0, s3);
                move(a1, v0);
                call(0x4c4u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
                move(s3, v0);
                setWord(v0, word(s2) - word(s4));
            }
            setWord(s0, word(s0) + word(v0));
            ::ga2::store<uint32_t>(frame + 0x38u, 0u);
            delay(0x4d8u);
        }

        void smallScale(bool divide)
        {
            set(a0, word(s0) & 15u);
            const uint32_t index = word(a0);
            setWord(v0, index << 3u);
            delay(divide ? 0x640u : 0x4e4u);
            if (index)
            {
                const uint64_t power = ::ga2::load<uint64_t>(tens + word(v0));
                if (divide)
                {
                    move(a0, s3);
                    set(a1, power);
                    call(0x658u, kAddr_Libgcc_divdf3, Libgcc_Divdf3GuestEffects);
                }
                else
                {
                    move(a1, s3);
                    set(a0, power);
                    call(0x4fcu, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                }
                move(s3, v0);
            }
            setWord(v0, 0xfffffff0u);
            set(s0, get(s0) & get(v0));
        }

        void selectLastPower(bool tiny)
        {
            const uint32_t table = tiny ? tinyPowers : largePowers;
            const uint32_t loop = tiny ? 0x698u : 0x560u;
            const bool loopNeeded = signedReg(s0) >= 2;
            set(v0, !loopNeeded);
            set(s4, 0u);
            delay(tiny ? 0x684u : 0x550u);
            setWord(s5, table & 0xffff0000u);
            if (loopNeeded)
            {
                setWord(s1, table);
                for (;;)
                {
                    set(v0, word(s0) & 1u);
                    setWord(s0, static_cast<uint32_t>(static_cast<int32_t>(word(s0)) >> 1));
                    delay(loop + 4u);
                    if (word(v0))
                    {
                        set(a0, ::ga2::load<uint64_t>(word(s1)));
                        move(a1, s3);
                        call(loop + 0x14u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                        move(s3, v0);
                    }
                    setWord(s1, word(s1) + 8u);
                    set(v0, signedReg(s0) < 2);
                    setWord(s4, word(s4) + 1u);
                    delay(loop + 0x28u);
                    if (word(v0))
                        break;
                    checkpoint(loop);
                }
                delay(tiny ? 0x6c8u : 0x590u);
            }
            setWord(tiny ? v0 : a0, table);
        }

        void overflow()
        {
            setWord(v1, overflowWord & 0xffff0000u);
            ::ga2::store<uint32_t>(word(fp), word(v0));
            set(s3, ::ga2::load<uint64_t>(overflowWord));
            delay(0x534u);
            finish(true);
        }

        void underflow()
        {
            set(s3, 0u);
            ::ga2::store<uint32_t>(word(fp), word(v0));
            setWord(a0, ::ga2::load<uint32_t>(frame + 0x38u));
            delay(0x760u);
            finish(true);
        }

        void enterCorrection(bool loadDigits)
        {
            if (loadDigits)
                setWord(a1, ::ga2::load<uint32_t>(frame + 0x18u));
            move(a2, s7);
            ctx->pc = entry + 0x7a0u;
        }

        void positiveScale()
        {
            smallScale(false);
            const bool oversized = signedReg(s0) >= 309;
            set(v0, !oversized);
            delay(0x510u);
            if (!word(s0))
            {
                enterCorrection(true);
                return;
            }
            if (oversized)
            {
                setWord(v0, 34u);
                overflow();
                return;
            }

            setWord(s0, static_cast<uint32_t>(static_cast<int32_t>(word(s0)) >> 4));
            delay(0x518u);
            selectLastPower(false);
            const uint32_t high = static_cast<uint32_t>(get(s3) >> 32u);
            setWord(v1, word(a0) + (word(s4) << 3u));
            set(a0, ::ga2::load<uint64_t>(word(v1)));
            set(s0, 0xffffffffull);
            set(s3, get(s3) & get(s0));
            set(a1, (static_cast<uint64_t>(high + 0xfcb00000u) << 32u) | get(s3));
            call(0x5c8u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects, true);

            setWord(v1, 0x7ff00000u);
            move(s3, v0);
            setWord(a0, static_cast<uint32_t>(get(s3) >> 32u));
            set(s1, get(a0) & get(v1));
            const bool tooLarge = get(s1) > 0x7ca00000u;
            setWord(v0, 34u);
            delay(0x5e8u);
            if (tooLarge)
            {
                checkpoint(0x524u);
                overflow();
                return;
            }

            const bool clamp = get(s1) > 0x7c900000u;
            set(v0, clamp);
            set(s3, get(s3) & get(s0));
            delay(0x5f8u);
            if (clamp)
            {
                set(v0, 0x7fefffff00000000ull);
                set(s3, get(v0) | get(s0));
                delay(0x610u);
            }
            else
            {
                set(v0, static_cast<uint64_t>(word(a0) + 0x03500000u) << 32u);
                set(s3, get(s3) | get(v0));
                delay(0x624u);
            }
            enterCorrection(true);
        }

        void nonpositiveScale()
        {
            setWord(a1, ::ga2::load<uint32_t>(frame + 0x18u));
            delay(0x630u);
            if (!word(s0))
            {
                enterCorrection(false);
                return;
            }

            setWord(s0, 0u - word(s0));
            smallScale(true);
            const bool hasLargeFactors = word(s0) != 0u;
            setWord(s0, static_cast<uint32_t>(static_cast<int32_t>(word(s0)) >> 4));
            delay(0x66cu);
            if (!hasLargeFactors)
            {
                enterCorrection(true);
                return;
            }
            const bool beyondTable = signedReg(s0) >= 32;
            setWord(v0, 34u);
            delay(0x678u);
            if (beyondTable)
            {
                underflow();
                return;
            }

            selectLastPower(true);
            setWord(v1, word(v0) + (word(s4) << 3u));
            move(a1, s3);
            set(s0, ::ga2::load<uint64_t>(word(v1)));
            set(s1, 0u);
            move(s4, s3);
            move(a0, s0);
            call(0x6f4u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
            move(a1, s1);
            move(a0, v0);
            move(s3, v0);
            call(0x708u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            setWord(a1, ::ga2::load<uint32_t>(frame + 0x18u));
            delay(0x710u);
            if (word(v0))
            {
                enterCorrection(false);
                return;
            }

            move(a0, s4);
            move(a1, a0);
            call(0x720u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            move(a0, s0);
            move(a1, v0);
            call(0x730u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
            move(a1, s1);
            move(a0, v0);
            call(0x740u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            setWord(s3, 1u);
            delay(0x748u);
            if (word(v0))
                enterCorrection(true);
            else
            {
                setWord(v0, 34u);
                underflow();
            }
        }
        void loadFrame(unsigned reg, uint32_t offset)
        {
            setWord(reg, ::ga2::load<uint32_t>(frame + offset));
        }

        void saveFrame(uint32_t offset, unsigned reg)
        {
            ::ga2::store<uint32_t>(frame + offset, word(reg));
        }

        gptr<void> ptr(unsigned reg) const { return gptr<void>(word(reg)); }
        gptr<const void> inputPtr(unsigned reg) const { return gptr<const void>(word(reg)); }
        int32_t integer(unsigned reg) const { return static_cast<int32_t>(word(reg)); }

        void startCorrection()
        {
            loadFrame(t0, 0x20u);
            move(a3, s2);
            move(a0, fp);
            call(0x7a8u, kAddr_Libc_S2b_C05710, [&] {
                Libc_S2b_C05710(ptr(a0), gptr<const char>(word(a1)), integer(a2), integer(a3), word(t0));
            }, true);
            saveFrame(0x38u, v0);
            setWord(v0, word(v0) + 0xcu);
            saveFrame(0x44u, v0);
            delay(0x7b8u);
        }

        void compareCorrection()
        {
            loadFrame(v0, 0x38u);
            move(a0, fp);
            setWord(a1, ::ga2::load<uint32_t>(word(v0) + 4u));
            call(0xcacu, kAddr_Libc_Balloc_C05707, [&] { Libc_Balloc_C05707(ptr(a0), integer(a1)); }, true);
            saveFrame(0x34u, v0);
            setWord(a0, word(v0) + 0xcu);
            loadFrame(v1, 0x38u);
            loadFrame(a1, 0x44u);
            setWord(a2, (::ga2::load<uint32_t>(word(v1) + 0x10u) << 2u) + 8u);
            call(0xcccu, kAddr_Libc_memcpy, [&] { Libc_memcpy(ptr(a0), inputPtr(a1), word(a2)); }, true);

            move(a0, fp);
            move(a1, s3);
            move(a2, sp);
            setWord(a3, word(sp) + 4u);
            call(0xce0u, kAddr_Libc_D2b_C05722, [&] {
                Libc_D2b_C05722(ptr(a0), get(a1), gptr<int32_t>(word(a2)), gptr<int32_t>(word(a3)));
            }, true);
            move(a0, fp);
            set(a1, 1u);
            saveFrame(0x30u, v0);
            call(0xcf0u, kAddr_Libc_I2b_C05714, [&] { Libc_I2b_C05714(ptr(a0), 1); }, true);
            set(a0, ::ga2::load<uint64_t>(frame + 0x10u));
            saveFrame(0x3cu, v0);
            delay(0xcfcu);
            alignCorrectionPowers();
            scaleCorrectionBigints();

            move(a0, fp);
            loadFrame(a2, 0x34u);
            call(0xe34u, kAddr_Libc_BigintDifference_C05719, [&] {
                Libc_BigintDifference_C05719(ptr(a0), inputPtr(a1), inputPtr(a2));
            }, true);
            saveFrame(0x40u, v0);
            move(a0, v0);
            loadFrame(a1, 0x3cu);
            setWord(s5, ::ga2::load<uint32_t>(word(v0) + 0xcu));
            ::ga2::store<uint32_t>(word(a0) + 0xcu, 0u);
            call(0xe4cu, kAddr_Libc_mcmp, Libc_McmpGuestEffects, true);
        }

        void alignCorrectionPowers()
        {
            // Express the binary approximation, decimal input and comparison unit
            // with the same scale, then drop their common positive power of two.
            if (signedReg(a0) < 0)
            {
                loadFrame(v0, 0x48u);
                set(s7, 0u);
                set(s1, 0u);
                setWord(s2, 0u - word(v0));
                move(a2, s2);
            }
            else
            {
                loadFrame(s1, 0x48u);
                set(a2, 0u);
                set(s2, 0u);
                move(s7, s1);
                delay(0xd10u);
            }
            loadFrame(v0, 0u);
            if (signedReg(v0) < 0)
            {
                setWord(s1, word(s1) - word(v0));
                delay(0xd30u);
            }
            else
                setWord(s2, word(s2) + word(v0));

            loadFrame(a1, 4u);
            setWord(s4, word(v0) + 0x433u);
            setWord(v0, word(v0) + word(a1));
            setWord(a0, word(v0) - 1u);
            set(v1, signedReg(a0) < -0x3fe);
            move(s5, s2);
            delay(0xd50u);
            if (!word(v1))
                setWord(s4, 0x36u - word(a1));

            setWord(a0, word(s1) + word(s4));
            setWord(s2, word(s2) + word(s4));
            set(v1, signedReg(s2) < signedReg(a0));
            move(s1, a0);
            if (word(v1))
                move(a0, s2);
            set(v0, signedReg(s5) < signedReg(a0));
            if (word(v0))
                move(a0, s5);
            if (signedReg(a0) > 0)
            {
                setWord(s5, word(s5) - word(a0));
                setWord(s2, word(s2) - word(a0));
                setWord(s1, word(s1) - word(a0));
            }
        }

        void power5(uint32_t site)
        {
            move(a0, fp);
            call(site, kAddr_Libc_BigintPow5Mult_C05716, [&] {
                Libc_BigintPow5Mult_C05716(ptr(a0), ptr(a1), integer(a2));
            }, true);
        }

        void shiftBigint(uint32_t site, unsigned exponent, uint32_t dest)
        {
            move(a2, exponent);
            move(a0, fp);
            call(site, kAddr_Libc_BigintLshift_C05717, [&] {
                Libc_BigintLshift_C05717(ptr(a0), ptr(a1), integer(a2));
            }, true);
            saveFrame(dest, v0);
        }

        void scaleCorrectionBigints()
        {
            loadFrame(a1, 0x3cu);
            delay(0xd90u);
            if (signedReg(a2) > 0)
            {
                power5(0xd98u);
                move(a0, fp);
                loadFrame(a2, 0x30u);
                move(a1, v0);
                saveFrame(0x3cu, v0);
                call(0xdacu, kAddr_Libc_BigintMultiply_C05715, [&] {
                    Libc_BigintMultiply_C05715(ptr(a0), inputPtr(a1), inputPtr(a2));
                }, true);
                move(a0, fp);
                loadFrame(a1, 0x30u);
                move(s0, v0);
                call(0xdbcu, kAddr_Libc_Bfree, [&] {
                    Libc_BfreeGuestEffects();
                }, true);
                saveFrame(0x30u, s0);
            }
            loadFrame(a1, 0x30u);
            delay(0xdc8u);
            if (signedReg(s2) > 0)
                shiftBigint(0xdd4u, s2, 0x30u);

            loadFrame(a1, 0x34u);
            delay(0xde0u);
            if (signedReg(s7) > 0)
            {
                move(a2, s7);
                power5(0xdecu);
                saveFrame(0x34u, v0);
            }

            loadFrame(a1, 0x34u);
            delay(0xdf8u);
            if (signedReg(s1) > 0)
                shiftBigint(0xe04u, s1, 0x34u);

            loadFrame(a1, 0x30u);
            delay(0xe10u);
            if (signedReg(s5) > 0)
            {
                loadFrame(a1, 0x3cu);
                shiftBigint(0xe20u, s5, 0x3cu);
                loadFrame(a1, 0x30u);
            }
        }

        void freeBigint(uint32_t site)
        {
            move(a0, fp);
            call(site, kAddr_Libc_Bfree, [&] {
                Libc_BfreeGuestEffects();
            }, true);
        }

        void repeatCorrection()
        {
            freeBigint(0xc78u);
            loadFrame(a1, 0x34u);
            freeBigint(0xc84u);
            loadFrame(a1, 0x3cu);
            freeBigint(0xc90u);
            loadFrame(a1, 0x40u);
            freeBigint(0xc9cu);
        }

        void finishCorrection()
        {
            freeBigint(0xe80u);
            loadFrame(a1, 0x34u);
            freeBigint(0xe8cu);
            loadFrame(a1, 0x3cu);
            freeBigint(0xe98u);
            loadFrame(a1, 0x38u);
            freeBigint(0xea4u);
            loadFrame(a1, 0x40u);
            freeBigint(0xeb0u);
            finish(true);
        }

        void roundDownBinade()
        {
            setWord(v0, static_cast<uint32_t>(get(s3) >> 32u) & 0x7ff00000u);
            setWord(a0, 0xfff00000u);
            set(a1, 0xffffffffu);
            set(v0, static_cast<uint64_t>(word(v0) + word(a0)) << 32u);
            set(v1, 0x000fffff00000000ull | get(v0));
            set(s3, (get(s3) & get(a1)) | get(v1) | get(a1));
            delay(0x894u);
        }

        void roundBelowUnit()
        {
            loadFrame(a1, 0x30u);
            delay(0xe60u);
            if (word(s5))
                return;

            set(v0, get(s3) & fractionMask);
            const bool isBinade = !get(v0);
            loadFrame(a1, 0x40u);
            delay(0xe74u);
            if (isBinade)
            {
                checkpoint(0x7c0u);
                set(a2, 1u);
                shiftBigint(0x7c4u, a2, 0x40u);
                move(a0, v0);
                loadFrame(a1, 0x3cu);
                call(0x7d4u, kAddr_Libc_mcmp, Libc_McmpGuestEffects, true);
                loadFrame(a1, 0x30u);
                delay(0x7dcu);
                if (signedReg(v0) <= 0)
                    return;
                roundDownBinade();
            }
            loadFrame(a1, 0x30u);
        }

        void roundAtTie()
        {
            if (word(s5) && (get(s3) & fractionMask) == fractionMask)
            {
                const uint64_t nextHigh = ((get(s3) >> 32u) & 0x7ff00000u) + 0x00100000u;
                set(a0, 0x00100000u);
                set(v0, nextHigh << 32u);
                set(v1, 0xffffffff00000000ull);
                set(s3, get(v0));
                delay(0x840u);
            }
            else if (!word(s5) && !(get(s3) & fractionMask))
                roundDownBinade();
            else
            {
                set(v0, get(s3) & 1u);
                loadFrame(a1, 0x30u);
                delay(0x8acu);
                if (!word(v0))
                    return;
                if (word(s5))
                {
                    checkpoint(0x770u);
                    move(a0, s3);
                    call(0x774u, kAddr_Libc_ulp, Libc_UlpGuestEffects);
                    move(a1, s3);
                    move(a0, v0);
                    call(0x784u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
                    move(s3, v0);
                    delay(0x78cu);
                }
                else
                {
                    move(a0, s3);
                    call(0x8c0u, kAddr_Libc_ulp, Libc_UlpGuestEffects);
                    move(a0, s3);
                    move(a1, v0);
                    call(0x8d0u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
                    set(a1, 0u);
                    move(a0, v0);
                    move(s3, v0);
                    call(0x8e4u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                    loadFrame(a1, 0x30u);
                    delay(0x8ecu);
                    if (!word(v0))
                    {
                        checkpoint(0x750u);
                        correctionUnderflow();
                    }
                    return;
                }
            }
            loadFrame(a1, 0x30u);
        }

        void correctionUnderflow()
        {
            set(v0, 34u);
            set(s3, 0u);
            ::ga2::store<uint32_t>(word(fp), word(v0));
            loadFrame(a0, 0x38u);
            loadFrame(v1, 8u);
            delay(0x760u);
            loadFrame(a1, 0x30u);
            delay(0x768u);
        }

        bool selectRatioStep()
        {
            // The first comparison divides the error by the scaled rounding unit.
            loadFrame(a0, 0x40u);
            call(0x900u, kAddr_Libc_ratio, Libc_RatioGuestEffects, true);
            set(a1, 0x4000000000000000ull);
            move(s0, v0);
            move(a0, s0);
            call(0x918u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            if (signedReg(v0) > 0)
            {
                set(s2, half);
                move(a0, s0);
                move(a1, s2);
                call(0x9f0u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                move(s0, v0);
                move(s1, v0);
                if (!word(s5))
                {
                    set(a0, 0u);
                    move(a1, s0);
                    call(0xa10u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
                    move(s1, v0);
                }
                move(a0, s1);
                move(a1, s2);
                call(0xa24u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
                move(s1, v0);
                return true;
            }

            if (word(s5))
            {
                set(s0, one);
                move(s1, s0);
                return true;
            }
            set(v0, get(s3) & fractionMask);
            const bool isBinade = !get(v0);
            set(v0, 1u);
            delay(0x954u);
            if (!isBinade)
            {
                const bool minimum = get(s3) == 1u;
                set(v0, 34u);
                delay(0x95cu);
                if (minimum)
                {
                    checkpoint(0x754u);
                    correctionUnderflow();
                    return false;
                }
                set(s0, one);
                set(s1, negativeOne);
                return true;
            }

            set(a1, one);
            move(a0, s0);
            call(0x98cu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            if (signedReg(v0) < 0)
                set(s0, half);
            else
            {
                set(a1, half);
                move(a0, s0);
                call(0x9bcu, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                move(s0, v0);
            }
            set(a0, 0u);
            move(a1, s0);
            call(0x9d0u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            move(s1, v0);
            return true;
        }

        // Return true when the new approximation requires another Bigint comparison.
        bool applyRatioStep()
        {
            if (!selectRatioStep())
                return false;

            setWord(v1, static_cast<uint32_t>(get(s3) >> 32u));
            set(s7, 0x7ff00000u);
            set(a0, get(v1) & get(s7));
            set(v0, 0x7fe00000u);
            const bool nearOverflow = get(a0) == get(v0);
            saveFrame(0x20u, a0);
            delay(0xa40u);
            if (nearOverflow)
            {
                setWord(v0, word(v1) + 0xfcb00000u);
                set(s2, 0xffffffffu);
                move(s4, s3);
                set(v0, get(v0) << 32u);
                set(s3, (get(s3) & get(s2)) | get(v0));
                addRatioStep(0xa6cu);
                setWord(a0, static_cast<uint32_t>(get(s3) >> 32u));
                set(v0, get(a0) & get(s7));
                set(v1, 0x7c9fffffu < get(v0));
                set(s3, get(s3) & get(s2));
                delay(0xaacu);
                if (word(v1))
                {
                    set(v0, 34u);
                    delay(0xaccu);
                    if (get(s4) == maximumFinite)
                    {
                        checkpoint(0x524u);
                        setWord(v1, overflowWord & 0xffff0000u);
                        ::ga2::store<uint32_t>(word(fp), word(v0));
                        set(s3, ::ga2::load<uint64_t>(overflowWord));
                        loadFrame(v1, 8u);
                        delay(0x534u);
                        loadFrame(a1, 0x30u);
                        return false;
                    }
                    set(v0, maximumFinite & 0xffffffff00000000ull);
                    set(s3, maximumFinite);
                    delay(0xae4u);
                    loadFrame(a1, 0x30u);
                    return true;
                }
                set(v0, static_cast<uint64_t>(word(a0) + 0x03500000u) << 32u);
                set(s3, get(s3) | get(v0));
                delay(0xafcu);
            }
            else
            {
                loadFrame(v1, 0x20u);
                set(v0, 0x03400000u < get(v1));
                if (!word(v0))
                    quantizeSmallStep();
                addRatioStep(0xb84u);
            }
            return checkRatioResidue();
        }

        void quantizeSmallStep()
        {
            set(a1, one);
            move(a0, s0);
            call(0xb28u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            if (signedReg(v0) < 0)
                return;
            set(a1, half);
            move(a0, s0);
            call(0xb44u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            move(a0, v0);
            call(0xb50u, kAddr_Libgcc_dptoli, [&] {
                setWord(v0, static_cast<uint32_t>(Libgcc_dptoli(get(a0))));
            });
            move(a0, v0);
            call(0xb58u, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);
            move(s1, v0);
            if (!word(s5))
            {
                move(a1, s1);
                set(a0, 0u);
                call(0xb74u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
                move(s1, v0);
            }
        }

        void addRatioStep(uint32_t site)
        {
            move(a0, s3);
            call(site, kAddr_Libc_ulp, Libc_UlpGuestEffects);
            move(a0, s1);
            move(a1, v0);
            call(site + 0x10u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
            move(a1, s3);
            move(a0, v0);
            call(site + 0x20u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            move(s3, v0);
        }

        int64_t compareThreshold(uint32_t offset, uint32_t site, uint32_t branch)
        {
            const uint32_t address = roundingThreshold + offset;
            setWord(at, (address + 0x8000u) & 0xffff0000u);
            set(a1, ::ga2::load<uint64_t>(address));
            move(a0, s0);
            call(site, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            loadFrame(a1, 0x30u);
            delay(branch);
            return signedReg(v0);
        }

        bool checkRatioResidue()
        {
            loadFrame(a0, 0x20u);
            set(v0, word(a0));
            set(v1, 0x7ff00000u);
            setWord(a0, static_cast<uint32_t>(get(s3) >> 32u));
            set(s1, get(a0) & get(v1));
            loadFrame(a1, 0x30u);
            delay(0xbc8u);
            if (get(v0) != get(s1))
                return true;
            move(a0, s0);
            call(0xbd4u, kAddr_Libgcc_fixdfdi, Libgcc_FixdfdiGuestEffects);
            move(a0, v0);
            call(0xbdcu, kAddr_Libgcc_floatdidf, Libgcc_FloatdidfGuestEffects, true);
            move(a0, s0);
            move(a1, v0);
            call(0xbecu, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            move(s0, v0);
            if (!word(s5))
            {
                set(v0, get(s3) & fractionMask);
                if (!get(v0))
                    return compareThreshold(16u, 0xc64u, 0xc6cu) >= 0;
            }
            if (compareThreshold(0u, 0xc20u, 0xc28u) < 0)
                return false;
            return compareThreshold(8u, 0xc3cu, 0xc44u) <= 0;
        }

        void correctApproximation()
        {
            startCorrection();
            for (;;)
            {
                compareCorrection();
                move(a0, v0);
                if (signedReg(a0) < 0)
                    roundBelowUnit();
                else
                {
                    checkpoint(0x7f0u);
                    loadFrame(a1, 0x3cu);
                    delay(0x7f0u);
                    if (!word(a0))
                        roundAtTie();
                    else if (applyRatioStep())
                    {
                        repeatCorrection();
                        continue;
                    }
                }
                finishCorrection();
                return;
            }
        }

    };
}

// Leaves the live frame at the arithmetic entry, or finishes inputs with no significant digits.
void Libc_StrtodScanGuestEffects()
{
    Scanner scan;
    scan.begin();
    if (!scan.leading())
    {
        scan.finish(true);
        return;
    }
    scan.scanWhole();
    scan.scanFraction();
    if (!scan.scanExponent())
    {
        scan.finish(true);
        return;
    }
    scan.delay(0x3dcu);
    scan.set(v0, ::ga2::load<uint64_t>(scan.frame + 0x10u));
    if (scan.word(s2))
    {
        scan.ctx->pc = entry + 0x400u;
        return;
    }

    scan.delay(0x3e4u);
    scan.setWord(v1, ::ga2::load<uint32_t>(scan.frame + 8u));
    const bool sawDigit = scan.word(a3) || scan.word(t2);
    if (!sawDigit)
    {
        scan.move(s6, a1);
        scan.delay(0x3f4u);
    }
    scan.finish(!sawDigit);
}

void Libc_StrtodScaleGuestEffects()
{
    Libc_StrtodScanGuestEffects();
    Scanner scan;
    if (scan.ctx->pc != entry + 0x400u)
        return;

    scan.frame = scan.word(sp);
    scan.initialApproximation();
    if (scan.signedReg(s0) > 0)
        scan.positiveScale();
    else
        scan.nonpositiveScale();
}

// Leaves the live frame at the first comparison, before rounding or freeing the Bigints.
void Libc_StrtodCorrectionGuestEffects()
{
    Libc_StrtodScaleGuestEffects();
    Scanner scan;
    if (scan.ctx->pc != entry + 0x7a0u)
        return;
    scan.frame = scan.word(sp);
    scan.startCorrection();
    scan.compareCorrection();
}

namespace
{
    // The guest-entry bodies: they read their arguments from the guest registers and finish as the stock code does
    // (frame popped, ra, pc and branch_pc at the JR), so they are only valid for a call at the function's guest entry.
    uint64_t strtodRGuestEntry()
    {
        Libc_StrtodScaleGuestEffects();
        Scanner scan;
        if (scan.ctx->pc == entry + 0x7a0u)
        {
            scan.frame = scan.word(sp);
            scan.correctApproximation();
        }
        return scan.get(v0);
    }

    uint64_t strtodGuestEntry()
    {
        Scanner scan;
        const uint32_t stack = scan.word(sp);
        scan.setWord(sp, stack - 0x10u);
        scan.setWord(v0, (kData_ReentVar + 0x8000u) & 0xffff0000u);
        ::ga2::store<uint64_t>(scan.word(sp), scan.get(ra));
        scan.move(a2, a1);
        scan.move(a1, a0);
        scan.setWord(a0, ::ga2::load<uint32_t>(kData_ReentVar));
        scan.set(ra, ::ga2::load<uint64_t>(scan.word(sp)));
        scan.ctx->branch_pc = kAddr_Libc_strtod + 0x1cu;
        scan.ctx->in_delay_slot = false;
        scan.setWord(sp, stack);
        scan.ctx->pc = kAddr_Libc_strtod_r;
        return strtodRGuestEntry();
    }

    // A call from C++ (any pc but the function's entry): the argument registers and pc are set up as a guest caller
    // would leave them, the single guest-entry implementation runs on the caller's own sp and ra (so its frame and
    // memory writes are those of a guest call from the same state), and the caller's whole register file, hi/lo, pc,
    // branch_pc and delay-slot flag are put back afterwards. Only the scheduler time the scan spends (spin) remains.
    // Not restored when the call unwinds (a scheduler transfer): the frame is gone then.
    struct NativeEntry
    {
        R5900Context *ctx;
        __m128i regs[32];
        uint64_t hi, lo;
        uint32_t pc, branchPc;
        bool inDelaySlot;

        NativeEntry() : ctx(::ga2::g_env.ctx)
        {
            std::memcpy(regs, ctx->r, sizeof regs);
            hi = ctx->hi;
            lo = ctx->lo;
            pc = ctx->pc;
            branchPc = ctx->branch_pc;
            inDelaySlot = ctx->in_delay_slot;
        }
        void arg(unsigned reg, uint32_t value) const
        {
            ::ga2::abi::setScalarReg(ctx->r[reg], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
        }
        void enter(uint32_t target) const
        {
            ctx->pc = target;
            ctx->in_delay_slot = false;
        }
        void restore() const
        {
            R5900Context *now = ::ga2::g_env.ctx;
            std::memcpy(now->r, regs, sizeof regs);
            now->hi = hi;
            now->lo = lo;
            now->pc = pc;
            now->branch_pc = branchPc;
            now->in_delay_slot = inDelaySlot;
        }
    };

    bool atGuestEntry(uint32_t address)
    {
        const R5900Context *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == address;
    }
}

// orig zettai 0x269398, mugen-1 0x284fa0, mugen-2 0x26ae48, eigou-1 0x291d20, eigou-2 0x286010; cluster C05677
// Entered as the guest function (ctx->pc at its entry) it reads a0-a2 and finishes as the original; called from C++ it
// parses the typed arguments and leaves the caller's guest state as it was.
uint64_t Libc_strtod_r(gptr<void> reent, gptr<const char> text, gptr<uint32_t> end)
{
    if (atGuestEntry(kAddr_Libc_strtod_r))
        return strtodRGuestEntry();
    const NativeEntry saved;
    saved.arg(a0, reent.addr);
    saved.arg(a1, text.addr);
    saved.arg(a2, end.addr);
    saved.enter(kAddr_Libc_strtod_r);
    const uint64_t result = strtodRGuestEntry();
    saved.restore();
    return result;
}

// orig zettai 0x26a2b0, mugen-1 0x285eb8, mugen-2 0x26bd60, eigou-1 0x292c38, eigou-2 0x286f28; cluster C05678
// As Libc_strtod_r, with the default reentrancy struct loaded from the program's pointer.
uint64_t Libc_strtod(gptr<const char> text, gptr<uint32_t> end)
{
    if (atGuestEntry(kAddr_Libc_strtod))
        return strtodGuestEntry();
    const NativeEntry saved;
    saved.arg(a0, text.addr);
    saved.arg(a1, end.addr);
    saved.enter(kAddr_Libc_strtod);
    const uint64_t result = strtodGuestEntry();
    saved.restore();
    return result;
}

GA2_END_DISC_NS

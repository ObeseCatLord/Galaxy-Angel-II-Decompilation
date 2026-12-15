#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
void Libc_McmpGuestEffects();
void Libc_BfreeGuestEffects();
void Libc_Hi0bitsGuestEffects(uint32_t);
void Libgcc_Adddf3GuestEffects();
void Libgcc_Subdf3GuestEffects();
void Libgcc_Muldf3GuestEffects();
void Libgcc_Divdf3GuestEffects();
void Libgcc_Cmpdf2GuestEffects();
void Libgcc_FloatsidfGuestEffects();
void Libgcc_UmodGuestEffects_C06056();
void Libc_SinitGuestEffects_C05624();

namespace
{
    using ::ga2::gptr;

    // C05697 (_dtoa_r). The same entry and table layouts are relocated on each disc.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t entry = 0x0026c7d0u, infinityText = 0x004e55e0u;
    constexpr uint32_t vfprintfEntry = 0x0026a940u, localeData = 0x004e5638u, mbCurMax = 0x002d2508u;
    constexpr uint32_t printfDirectiveTable = 0x004e5470u;
    constexpr uint32_t streamFlushEntry = 0x00265528u, streamWalkEntry = 0x00266360u;
    constexpr uint32_t streamVectorWriter = 0x0026daf0u, streamVectorDrain = 0x0026a7c8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t entry = 0x002883d8u, infinityText = 0x005031b0u;
    constexpr uint32_t vfprintfEntry = 0x00286548u, localeData = 0x00503208u, mbCurMax = 0x002eeb08u;
    constexpr uint32_t printfDirectiveTable = 0x00503040u;
    constexpr uint32_t streamFlushEntry = 0x00281130u, streamWalkEntry = 0x00281f68u;
    constexpr uint32_t streamVectorWriter = 0x002896f8u, streamVectorDrain = 0x002863d0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t entry = 0x0026e280u, infinityText = 0x004e7280u;
    constexpr uint32_t vfprintfEntry = 0x0026c3f0u, localeData = 0x004e72d8u, mbCurMax = 0x002d4008u;
    constexpr uint32_t printfDirectiveTable = 0x004e7110u;
    constexpr uint32_t streamFlushEntry = 0x00266fd8u, streamWalkEntry = 0x00267e10u;
    constexpr uint32_t streamVectorWriter = 0x0026f5a0u, streamVectorDrain = 0x0026c278u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t entry = 0x00295158u, infinityText = 0x00511a20u;
    constexpr uint32_t vfprintfEntry = 0x002932c8u, localeData = 0x00511a78u, mbCurMax = 0x002fcc08u;
    constexpr uint32_t printfDirectiveTable = 0x005118b0u;
    constexpr uint32_t streamFlushEntry = 0x0028deb0u, streamWalkEntry = 0x0028ece8u;
    constexpr uint32_t streamVectorWriter = 0x00296478u, streamVectorDrain = 0x00293150u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t entry = 0x00289448u, infinityText = 0x00504640u;
    constexpr uint32_t vfprintfEntry = 0x002875b8u, localeData = 0x00504698u, mbCurMax = 0x002efbc8u;
    constexpr uint32_t printfDirectiveTable = 0x005044d0u;
    constexpr uint32_t streamFlushEntry = 0x002821a0u, streamWalkEntry = 0x00282fd8u;
    constexpr uint32_t streamVectorWriter = 0x0028a768u, streamVectorDrain = 0x00287440u;
#endif
    constexpr uint32_t nanText = infinityText + 0x10u, zeroText = infinityText + 0x18u;
    constexpr uint32_t estimateWords = infinityText + 0x20u, tens = infinityText + 0xb0u;
    constexpr uint32_t largePowers = tens + 0xc8u;
    constexpr uint64_t one = 0x3ff0000000000000ull;
    constexpr uint64_t half = 0x3fe0000000000000ull;
    constexpr uint64_t five = 0x4014000000000000ull;
    constexpr uint64_t ten = 0x4024000000000000ull;
    constexpr uint64_t fractionMask = 0x000fffffffffffffull;
    constexpr unsigned at = 1, v0 = 2, v1 = 3, a0 = 4, a1 = 5, a2 = 6, a3 = 7;
    constexpr unsigned t0 = 8, t1 = 9, t2 = 10, t3 = 11, t4 = 12, t5 = 13, t6 = 14;
    constexpr unsigned s0 = 16, s1 = 17, s2 = 18, s3 = 19, s4 = 20, s5 = 21, s6 = 22, s7 = 23;
    constexpr unsigned sp = 29, fp = 30, ra = 31;

    struct Format
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        uint32_t frame = word(sp) - 0xb0u;
        uint32_t callBase = entry;

        uint64_t get(unsigned reg) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); }
        uint32_t word(unsigned reg) const { return static_cast<uint32_t>(get(reg)); }
        int64_t signedReg(unsigned reg) const { return static_cast<int64_t>(get(reg)); }
        void set(unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); }
        void setWord(unsigned reg, uint32_t value) { set(reg, static_cast<int64_t>(static_cast<int32_t>(value))); }
        void move(unsigned dest, unsigned src) { set(dest, get(src)); }
        void loadFrame(unsigned reg, uint32_t offset) { setWord(reg, ::ga2::load<uint32_t>(frame + offset)); }
        void saveFrame(uint32_t offset, unsigned reg) { ::ga2::store<uint32_t>(frame + offset, word(reg)); }
        void delay(uint32_t site) { ctx->branch_pc = callBase + site; }

        void loadUpper(unsigned reg, uint32_t address)
        {
            setWord(reg, (address + 0x8000u) & 0xffff0000u);
        }

        template <typename Effects>
        void call(uint32_t site, uint32_t target, Effects effects, bool hasDelay = false)
        {
            setWord(ra, callBase + site + 8u);
            ctx->pc = target;
            ctx->in_delay_slot = false;
            if (hasDelay)
                delay(site);
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
            effects();
            ctx = ::ga2::g_env.ctx;
        }

        void begin()
        {
            setWord(sp, frame);
            for (unsigned reg = s0; reg <= s7; ++reg)
                ::ga2::store<uint64_t>(frame + 0x60u + (reg - s0) * 8u, get(reg));
            ::ga2::store<uint64_t>(frame + 0xa0u, get(fp));
            ::ga2::store<uint64_t>(frame + 0xa8u, get(ra));
            move(s0, t1);
            move(s4, a1);
            move(s7, a0);
            saveFrame(8u, a2);
            setWord(t3, ::ga2::load<uint32_t>(word(s7) + 0x40u));
            saveFrame(0xcu, a3);
            saveFrame(0x10u, t0);
            saveFrame(0x14u, t2);
            delay(0x48u);
            if (word(t3))
            {
                setWord(a2, ::ga2::load<uint32_t>(word(s7) + 0x44u));
                move(a1, t3);
                ::ga2::store<uint32_t>(word(t3) + 4u, word(a2));
                setWord(v0, ::ga2::load<uint32_t>(word(s7) + 0x44u));
                setWord(v1, 1u << (word(v0) & 31u));
                ::ga2::store<uint32_t>(word(t3) + 8u, word(v1));
                call(0x68u, kAddr_Libc_Bfree, Libc_BfreeGuestEffects, true);
                ::ga2::store<uint32_t>(word(s7) + 0x40u, 0u);
            }
        }

        void finishSpecial()
        {
            move(v0, s5);
            for (unsigned reg = s0; reg <= s7; ++reg)
                set(reg, ::ga2::load<uint64_t>(frame + 0x60u + (reg - s0) * 8u));
            set(fp, ::ga2::load<uint64_t>(frame + 0xa0u));
            set(ra, ::ga2::load<uint64_t>(frame + 0xa8u));
            setWord(sp, frame + 0xb0u);
            delay(0x125cu);
            ctx->pc = word(ra);
            ctx->in_delay_slot = false;
        }

        bool classify()
        {
            set(v0, get(s4) >> 32u);
            setWord(a0, word(v0));
            const bool negative = signedReg(a0) < 0;
            if (negative)
            {
                set(s4, get(s4) & 0x7fffffffffffffffull);
                set(v1, 1u);
                set(v0, get(s4) >> 32u);
            }
            else
                delay(0x80u);
            ::ga2::store<uint32_t>(word(s0), negative);
            setWord(s0, word(v0));
            set(v1, 0x7ff00000u);
            set(v0, word(s0) & word(v1));
            const bool nonfinite = word(v0) == word(v1);
            loadFrame(a0, 0x10u);
            delay(0xc4u);
            if (nonfinite)
            {
                const bool hasFraction = (get(s4) & fractionMask) != 0;
                ::ga2::store<uint32_t>(word(a0), 9999u);
                loadUpper(v0, hasFraction ? nanText : infinityText);
                setWord(s5, hasFraction ? nanText : infinityText);
                loadFrame(v0, 0x14u);
                setWord(v1, word(s5) + 8u);
                if (word(v0))
                {
                    setWord(v0, static_cast<int8_t>(::ga2::load<uint8_t>(word(s5) + 3u)));
                    setWord(a0, word(s5) + 3u);
                    if (!word(v0))
                        move(v1, a0);
                    loadFrame(a0, 0x14u);
                    ::ga2::store<uint32_t>(word(a0), word(v1));
                }
                finishSpecial();
                return false;
            }

            move(a0, s4);
            set(a1, 0u);
            call(0x128u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            move(a0, s7);
            delay(0x130u);
            if (word(v0))
                return true;
            loadFrame(a0, 0x10u);
            loadUpper(v1, zeroText);
            ::ga2::store<uint32_t>(word(a0), 1u);
            loadFrame(v0, 0x14u);
            setWord(s5, zeroText);
            if (word(v0))
            {
                loadFrame(v1, 0x14u);
                setWord(v0, zeroText + 1u);
                ::ga2::store<uint32_t>(word(v1), word(v0));
            }
            finishSpecial();
            return false;
        }

        void normalize()
        {
            move(a1, s4);
            move(a2, sp);
            setWord(a3, word(sp) + 4u);
            call(0x170u, kAddr_Libc_D2b_C05722, [&] {
                Libc_D2b_C05722(gptr<void>(word(a0)), get(a1), gptr<int32_t>(word(a2)), gptr<int32_t>(word(a3)));
            }, true);
            saveFrame(0x44u, v0);
            set(s3, (word(s0) >> 20u) & 0x7ffu);
            delay(0x184u);
            loadFrame(s2, 4u);
            if (word(s3))
            {
                set(s6, (get(s4) & fractionMask) | 0x3ff0000000000000ull);
                setWord(s3, word(s3) - 1023u);
                ::ga2::store<uint32_t>(frame + 0x40u, 0u);
                delay(0x1d0u);
                return;
            }

            loadFrame(v0, 0u);
            setWord(a0, word(s2) + word(v0));
            setWord(s3, word(a0) + 0x432u);
            const uint32_t shift = (0u - word(s3)) & 31u;
            delay(0x1ecu);
            if (signedReg(s3) < 33)
                setWord(s0, word(s4) << shift);
            else
            {
                setWord(a0, word(a0) + 0x412u);
                setWord(s0, (word(s0) << shift) | (word(s4) >> (word(a0) & 31u)));
                delay(0x20cu);
            }
            move(a0, s0);
            call(0x224u, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);
            if (signedReg(s0) < 0)
            {
                set(a1, 0x41f0000000000000ull);
                move(a0, v0);
                call(0x240u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            }
            set(s6, get(v0) + 0xfe10000000000000ull);
            set(a0, 1u);
            saveFrame(0x40u, a0);
            setWord(s3, word(s3) - 0x433u);
        }

        void loadEstimate(unsigned offset)
        {
            loadUpper(at, estimateWords + offset);
            set(a1, ::ga2::load<uint64_t>(estimateWords + offset));
        }

        void estimate()
        {
            move(a0, s6);
            set(a1, 0x3ff8000000000000ull);
            call(0x284u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            loadEstimate(0u);
            move(a0, v0);
            call(0x298u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
            loadEstimate(8u);
            move(a0, v0);
            call(0x2acu, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            move(s0, v0);
            move(a0, s3);
            call(0x2b8u, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);
            loadEstimate(16u);
            move(a0, v0);
            call(0x2ccu, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
            move(a0, s0);
            move(a1, v0);
            call(0x2dcu, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            move(s1, v0);
            move(a0, s1);
            call(0x2ecu, kAddr_Libgcc_dptoli, [&] {
                setWord(v0, static_cast<uint32_t>(Libgcc_dptoli(get(a0))));
            });
            move(a0, s1);
            set(a1, 0u);
            move(fp, v0);
            call(0x2fcu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects, true);
            set(v1, 1u);
            delay(0x304u);
            if (signedReg(v0) < 0)
            {
                move(a0, fp);
                call(0x30cu, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);
                move(a0, s1);
                move(a1, v0);
                call(0x31cu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                if (word(v0))
                    setWord(fp, word(fp) - 1u);
                set(v1, 1u);
            }
            set(v0, get(fp) < 23u);
            saveFrame(0x30u, v1);
            delay(0x334u);
            if (word(v0))
            {
                move(a0, s4);
                set(a1, ::ga2::load<uint64_t>(tens + word(fp) * 8u));
                ::ga2::store<uint32_t>(frame + 0x30u, 0u);
                call(0x350u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects, true);
                setWord(v1, word(fp) - 1u);
                set(v0, signedReg(v0) < 0);
                if (word(v0))
                    move(fp, v1);
            }
        }

        void preparePowers()
        {
            setWord(v0, word(s2) - word(s3));
            setWord(s0, word(v0) - 1u);
            if (signedReg(s0) < 0)
            {
                setWord(s0, 0u - word(s0));
                ::ga2::store<uint32_t>(frame + 0x38u, 0u);
                saveFrame(0x18u, s0);
            }
            else
            {
                saveFrame(0x38u, s0);
                ::ga2::store<uint32_t>(frame + 0x18u, 0u);
            }
            loadFrame(a0, 0x38u);
            delay(0x388u);
            if (signedReg(fp) >= 0)
            {
                ::ga2::store<uint32_t>(frame + 0x1cu, 0u);
                setWord(a0, word(a0) + word(fp));
                saveFrame(0x3cu, fp);
                saveFrame(0x38u, a0);
                delay(0x39cu);
            }
            else
            {
                loadFrame(v0, 0x18u);
                setWord(v1, 0u - word(fp));
                saveFrame(0x1cu, v1);
                setWord(v0, word(v0) - word(fp));
                ::ga2::store<uint32_t>(frame + 0x3cu, 0u);
                saveFrame(0x18u, v0);
            }
            ctx->pc = entry + 0x3c0u;
        }
        void chooseDigitLimit()
        {
            loadFrame(a0, 8u);
            set(s1, 1u);
            set(v1, get(a0) < 10u);
            if (!word(v1))
                set(a0, 0u);
            set(v0, signedReg(a0) < 6);
            saveFrame(8u, a0);
            delay(0x3d4u);
            if (!word(v0))
            {
                setWord(a0, word(a0) - 4u);
                set(s1, 0u);
                saveFrame(8u, a0);
            }
            loadFrame(v1, 8u);
            set(a0, 1u);
            saveFrame(0x34u, a0);
            set(v0, get(v1) < 6u);
            setWord(v1, UINT32_MAX);
            saveFrame(0x28u, v1);
            saveFrame(0x20u, v1);
            delay(0x400u);
            if (!word(v0))
                return;
            loadFrame(a0, 8u);
            const uint32_t mode = word(a0);
            setWord(v0, mode * 4u);
            setWord(v1, ::ga2::load<uint32_t>(infinityText + 0x40u + word(v0)));
            switch (mode)
            {
            case 0:
            case 1:
                set(s3, 18u);
                ::ga2::store<uint32_t>(frame + 0xcu, 0u);
                delay(0x42cu);
                break;
            case 2:
            case 4:
                if (mode == 2u)
                    ::ga2::store<uint32_t>(frame + 0x34u, 0u);
                loadFrame(v1, 0xcu);
                set(s3, 1u);
                set(v0, signedReg(v1) > 0);
                if (word(v0))
                    move(s3, v1);
                saveFrame(0xcu, s3);
                saveFrame(0x28u, s3);
                saveFrame(0x20u, s3);
                delay(0x454u);
                break;
            case 3:
            case 5:
                if (mode == 3u)
                    ::ga2::store<uint32_t>(frame + 0x34u, 0u);
                loadFrame(a0, 0xcu);
                setWord(v0, word(a0) + word(fp));
                set(a0, 1u);
                setWord(s3, word(v0) + 1u);
                saveFrame(0x28u, v0);
                set(v1, signedReg(s3) > 0);
                saveFrame(0x20u, s3);
                if (!word(v1))
                    move(s3, a0);
                break;
            }
        }

        void allocateResult()
        {
            set(v0, get(s3) < 24u);
            ::ga2::store<uint32_t>(word(s7) + 0x44u, 0u);
            set(s0, 4u);
            delay(0x48cu);
            if (!word(v0))
            {
                set(v1, 0u);
                for (;;)
                {
                    setWord(s0, word(s0) << 1u);
                    setWord(v0, word(s0) + 0x14u);
                    set(v0, get(s3) < get(v0));
                    setWord(v1, word(v1) + 1u);
                    delay(0x4acu);
                    if (word(v0))
                        break;
                    ctx->pc = entry + 0x498u;
                    ::ga2::abi::spin(32u);
                    ctx = ::ga2::g_env.ctx;
                }
                ::ga2::store<uint32_t>(word(s7) + 0x44u, word(v1));
            }
            setWord(a1, ::ga2::load<uint32_t>(word(s7) + 0x44u));
            move(a0, s7);
            call(0x4bcu, kAddr_Libc_Balloc_C05707, [&] {
                Libc_Balloc_C05707(gptr<void>(word(a0)), static_cast<int32_t>(word(a1)));
            }, true);
            saveFrame(0x54u, v0);
            loadFrame(v1, 0x20u);
            loadFrame(a0, 0x54u);
            set(v0, get(v1) < 15u);
            ::ga2::store<uint32_t>(word(s7) + 0x40u, word(a0));
            ctx->pc = entry + 0x4d8u;
        }

        void checkpoint(uint32_t branch, uint32_t target, bool hasDelay = true)
        {
            if (hasDelay)
                delay(branch);
            ctx->pc = callBase + target;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
        }

        void scaleByLargePowers(bool divide)
        {
            const unsigned tableReg = divide ? s2 : s1;
            const uint32_t loop = divide ? 0x548u : 0x5c8u;
            setWord(tableReg, largePowers);
            for (;;)
            {
                set(v0, word(s0) & 1u);
                if (word(v0))
                {
                    if (divide)
                    {
                        set(a1, ::ga2::load<uint64_t>(word(tableReg)));
                        move(a0, s1);
                    }
                    else
                    {
                        set(a0, ::ga2::load<uint64_t>(word(tableReg)));
                        move(a1, s4);
                    }
                    setWord(s3, word(s3) + 1u);
                    call(loop + 0x14u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects, true);
                    move(divide ? s1 : s4, v0);
                }
                setWord(s0, static_cast<uint32_t>(static_cast<int32_t>(word(s0)) >> 1));
                setWord(tableReg, word(tableReg) + 8u);
                delay(loop + 0x24u);
                if (!word(s0))
                    return;
                checkpoint(loop + 0x24u, loop);
            }
        }

        void quickScale()
        {
            set(s3, 2u);
            delay(0x4f4u);
            if (signedReg(fp) > 0)
            {
                set(v0, (word(fp) & 15u) * 8u);
                setWord(s0, word(fp) >> 4u);
                set(v1, word(s0) & 16u);
                set(s1, ::ga2::load<uint64_t>(tens + word(v0)));
                loadUpper(v0, largePowers + 0x20u);
                delay(0x518u);
                if (word(v1))
                {
                    move(a0, s4);
                    set(a1, ::ga2::load<uint64_t>(largePowers + 0x20u));
                    set(s0, word(s0) & 15u);
                    set(s3, 3u);
                    call(0x52cu, kAddr_Libgcc_divdf3, Libgcc_Divdf3GuestEffects, true);
                    move(s4, v0);
                }
                loadUpper(v0, largePowers);
                delay(0x538u);
                if (word(s0))
                    scaleByLargePowers(true);
                move(a0, s4);
                move(a1, s1);
                call(0x57cu, kAddr_Libgcc_divdf3, Libgcc_Divdf3GuestEffects);
                move(s4, v0);
                delay(0x584u);
                return;
            }

            setWord(s1, 0u - word(fp));
            set(v0, word(s1) & 15u);
            delay(0x594u);
            if (!word(s1))
                return;
            move(a1, s4);
            setWord(v0, word(v0) << 3u);
            set(a0, ::ga2::load<uint64_t>(tens + word(v0)));
            setWord(s0, word(s1) >> 4u);
            call(0x5b0u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects, true);
            move(s4, v0);
            delay(0x5b8u);
            if (word(s0))
            {
                loadUpper(v0, largePowers);
                scaleByLargePowers(false);
            }
        }

        bool adjustQuickScale()
        {
            loadFrame(v0, 0x30u);
            if (!word(v0))
                return true;
            set(a1, one);
            move(a0, s4);
            call(0x60cu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            loadFrame(v1, 0x20u);
            delay(0x614u);
            if (signedReg(v0) >= 0)
                return true;
            loadFrame(a0, 0x28u);
            delay(0x61cu);
            if (signedReg(v1) <= 0)
                return true;
            loadFrame(v0, 0x24u);
            delay(0x624u);
            if (signedReg(a0) <= 0)
                return false;
            loadFrame(v0, 0x28u);
            move(a1, s4);
            set(a0, ten);
            setWord(fp, word(fp) - 1u);
            saveFrame(0x20u, v0);
            setWord(s3, word(s3) + 1u);
            call(0x644u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects, true);
            move(s4, v0);
            return true;
        }

        void quickErrorBound()
        {
            move(a0, s3);
            call(0x650u, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);
            move(a1, s4);
            move(a0, v0);
            call(0x660u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
            set(a1, 0x401c000000000000ull);
            move(a0, v0);
            call(0x674u, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            set(a0, 0xffffffffu);
            setWord(v1, static_cast<uint32_t>((get(v0) >> 32u) + 0xfcc00000u));
            set(v1, get(v1) << 32u);
            set(s2, (get(v0) & get(a0)) | get(v1));
            setWord(v0, 0xfcc00000u);
        }

        void freeNode(uint32_t site)
        {
            move(a0, s7);
            call(site, kAddr_Libc_Bfree, Libc_BfreeGuestEffects, true);
        }

        void finishDigits()
        {
            loadFrame(a1, 0x44u);
            freeNode(0x120cu);
            ::ga2::store<uint8_t>(word(s5), 0u);
            setWord(v0, word(fp) + 1u);
            loadFrame(v1, 0x10u);
            ::ga2::store<uint32_t>(word(v1), word(v0));
            loadFrame(a0, 0x14u);
            if (word(a0))
                ::ga2::store<uint32_t>(word(a0), word(s5));
            loadFrame(s5, 0x54u);
            finishSpecial();
        }

        void roundDigitUp()
        {
            set(a1, '0');
            setWord(s5, word(s5) - 1u);
            for (;;)
            {
                const uint8_t digit = ::ga2::load<uint8_t>(word(s5));
                setWord(v0, static_cast<int8_t>(digit));
                set(a0, digit);
                delay(0xa64u);
                if (get(v0) != get(v1))
                    break;
                loadFrame(a0, 0x54u);
                if (get(s5) == get(a0))
                {
                    ::ga2::store<uint8_t>(word(a0), static_cast<uint8_t>(word(a1)));
                    move(a0, a1);
                    setWord(fp, word(fp) + 1u);
                    break;
                }
                setWord(s5, word(s5) - 1u);
                checkpoint(0xa7cu, 0xa60u);
            }
            setWord(v0, word(a0) + 1u);
            ::ga2::store<uint8_t>(word(s5), static_cast<uint8_t>(word(v0)));
            setWord(s5, word(s5) + 1u);
            finishDigits();
        }

        void trimQuickZeros()
        {
            set(v1, '0');
            setWord(s5, word(s5) - 1u);
            for (;;)
            {
                setWord(v0, static_cast<int8_t>(::ga2::load<uint8_t>(word(s5))));
                if (get(v0) != get(v1))
                    break;
                setWord(s5, word(s5) - 1u);
                checkpoint(0x8e4u, 0x8d0u);
            }
            setWord(s5, word(s5) + 1u);
            finishDigits();
        }

        bool roundWithoutDigits()
        {
            set(a1, five);
            move(a0, s4);
            ::ga2::store<uint32_t>(frame + 0x4cu, 0u);
            ::ga2::store<uint32_t>(frame + 0x50u, 0u);
            call(0x6bcu, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects, true);
            move(s0, v0);
            move(a1, s2);
            move(a0, s0);
            call(0x6d0u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            loadFrame(v1, 0x54u);
            delay(0x6d8u);
            if (signedReg(v0) > 0)
            {
                set(v0, '1');
                setWord(fp, word(fp) + 1u);
                setWord(s5, word(v1) + 1u);
                ::ga2::store<uint8_t>(word(v1), '1');
            }
            else
            {
                move(a1, s2);
                set(a0, 0u);
                call(0x6e8u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
                move(a0, s0);
                move(a1, v0);
                call(0x6f8u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                const bool negative = signedReg(v0) < 0;
                loadFrame(v0, 0x24u);
                delay(0x700u);
                if (!negative)
                    return false;
                loadFrame(v0, 0xcu);
                setWord(fp, ~word(v0));
            }
            // Both paths enter the common cleanup with the optional second node set to zero.
            loadFrame(a1, 0x50u);
            freeNode(0x11d0u);
            loadFrame(a0, 0x4cu);
            loadFrame(v0, 0x48u);
            finishDigits();
            return true;
        }

        template <bool Shortest>
        void emitQuickDigit()
        {
            constexpr uint32_t site = Shortest ? 0x780u : 0x834u;
            move(a0, s4);
            call(site, kAddr_Libgcc_dptoli, [&] {
                setWord(v0, static_cast<uint32_t>(Libgcc_dptoli(get(a0))));
            });
            move(s0, v0);
            move(a0, s0);
            call(site + 0xcu, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);
            move(a0, s4);
            move(a1, v0);
            call(site + 0x1cu, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            move(s1, v0);
            setWord(v0, word(s0) + '0');
            ::ga2::store<uint8_t>(word(s5), static_cast<uint8_t>(word(v0)));
        }

        bool quickShortestDigits()
        {
            set(a0, half);
            set(v0, word(v1) * 8u);
            set(a1, ::ga2::load<uint64_t>(tens - 8u + word(v0)));
            set(s3, 0u);
            call(0x730u, kAddr_Libgcc_divdf3, Libgcc_Divdf3GuestEffects, true);
            move(a1, s2);
            move(a0, v0);
            call(0x740u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            move(s2, v0);
            for (;;)
            {
                emitQuickDigit<true>();
                move(a1, s2);
                move(a0, s1);
                setWord(s5, word(s5) + 1u);
                call(0x7b8u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects, true);
                loadFrame(a1, 0x44u);
                delay(0x7c0u);
                if (signedReg(v0) < 0)
                {
                    finishDigits();
                    return true;
                }
                set(a0, one);
                move(a1, s1);
                call(0x7d4u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
                move(a1, s2);
                move(a0, v0);
                call(0x7e4u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                set(v1, '9');
                delay(0x7ecu);
                if (signedReg(v0) < 0)
                {
                    roundDigitUp();
                    return true;
                }
                loadFrame(a0, 0x20u);
                setWord(s3, word(s3) + 1u);
                set(v0, signedReg(s3) < signedReg(a0));
                loadFrame(v0, 0x24u);
                delay(0x800u);
                if (signedReg(s3) >= signedReg(a0))
                    return false;
                checkpoint(0x800u, 0x750u);
                set(a0, ten);
                move(a1, s2);
                call(0x75cu, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                set(a0, ten);
                move(a1, s1);
                move(s2, v0);
                call(0x770u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects, true);
                move(s4, v0);
            }
        }

        bool quickFixedDigits()
        {
            move(a1, s2);
            set(v0, word(v1) * 8u);
            set(a0, ::ga2::load<uint64_t>(tens - 8u + word(v0)));
            set(s3, 1u);
            call(0x824u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects, true);
            move(s2, v0);
            for (;;)
            {
                emitQuickDigit<false>();
                loadFrame(a0, 0x20u);
                setWord(s5, word(s5) + 1u);
                delay(0x868u);
                if (get(s3) == get(a0))
                    break;
                set(a0, ten);
                move(a1, s1);
                setWord(s3, word(s3) + 1u);
                call(0x904u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects, true);
                move(s4, v0);
                checkpoint(0x90cu, 0x830u);
            }

            set(a0, half);
            move(a1, s2);
            call(0x87cu, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            move(a0, s1);
            move(a1, v0);
            call(0x88cu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            set(v1, '9');
            delay(0x894u);
            if (signedReg(v0) > 0)
            {
                roundDigitUp();
                return true;
            }
            set(a0, half);
            move(a1, s2);
            call(0x8a8u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
            move(a0, s1);
            move(a1, v0);
            call(0x8b8u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            const bool uncertain = signedReg(v0) >= 0;
            loadFrame(v0, 0x24u);
            delay(0x8c0u);
            if (uncertain)
                return false;
            trimQuickZeros();
            return true;
        }

        void quickPath()
        {
            const bool tooManyDigits = !word(v0);
            loadFrame(s5, 0x54u);
            delay(0x4d8u);
            if (!tooManyDigits && word(s1))
            {
                move(s6, s4);
                saveFrame(0x2cu, fp);
                saveFrame(0x24u, v1);
                quickScale();
                if (adjustQuickScale())
                {
                    quickErrorBound();
                    loadFrame(v1, 0x20u);
                    loadFrame(a0, 0x34u);
                    delay(0x6a4u);
                    if (!word(v1))
                    {
                        if (roundWithoutDigits())
                            return;
                    }
                    else
                    {
                        loadFrame(v1, 0x20u);
                        delay(0x710u);
                        if (word(a0) ? quickShortestDigits() : quickFixedDigits())
                            return;
                    }
                }
                move(s4, s6);
                loadFrame(fp, 0x2cu);
                saveFrame(0x20u, v0);
                loadFrame(s5, 0x54u);
            }
            else if (!tooManyDigits)
                delay(0x4e0u);
            loadFrame(v1, 0u);
            ctx->pc = entry + 0x92cu;
        }

        void finishWithMargins()
        {
            loadFrame(a1, 0x50u);
            freeNode(0x11d0u);
            loadFrame(a0, 0x4cu);
            const bool hasMargin = word(a0) != 0;
            loadFrame(v0, 0x48u);
            delay(0x11dcu);
            if (hasMargin)
            {
                const bool hasSecondMargin = word(v0) != 0;
                loadFrame(a1, 0x4cu);
                delay(0x11e4u);
                if (hasSecondMargin)
                {
                    const bool distinct = get(v0) != get(a0);
                    move(a1, v0);
                    delay(0x11ecu);
                    if (distinct)
                        freeNode(0x11f4u);
                    loadFrame(a1, 0x4cu);
                }
                freeNode(0x1200u);
            }
            finishDigits();
        }

        void noFixedDigits()
        {
            loadFrame(v0, 0xcu);
            setWord(fp, ~word(v0));
            finishWithMargins();
        }

        void oneFixedDigit()
        {
            set(v0, '1');
            setWord(fp, word(fp) + 1u);
            setWord(s5, word(v1) + 1u);
            ::ga2::store<uint8_t>(word(v1), '1');
            finishWithMargins();
        }

        void integerDigits()
        {
            loadFrame(v1, 0xcu);
            setWord(v0, word(fp) * 8u);
            set(s1, ::ga2::load<uint64_t>(tens + word(v0)));
            set(s3, 1u);
            delay(0x950u);
            if (signedReg(v1) < 0)
            {
                loadFrame(a0, 0x20u);
                if (signedReg(a0) <= 0)
                {
                    ::ga2::store<uint32_t>(frame + 0x4cu, 0u);
                    ::ga2::store<uint32_t>(frame + 0x50u, 0u);
                    if (signedReg(a0) < 0)
                        noFixedDigits();
                    else
                    {
                        set(a1, five);
                        move(a0, s1);
                        call(0x97cu, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                        move(a0, s4);
                        move(a1, v0);
                        call(0x98cu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                        if (signedReg(v0) <= 0)
                            noFixedDigits();
                        else
                        {
                            loadFrame(v1, 0x54u);
                            oneFixedDigit();
                        }
                    }
                    return;
                }
            }

            for (;;)
            {
                move(a1, s1);
                move(a0, s4);
                call(0x9b0u, kAddr_Libgcc_divdf3, Libgcc_Divdf3GuestEffects);
                move(a0, v0);
                call(0x9bcu, kAddr_Libgcc_dptoli, [&] {
                    setWord(v0, static_cast<uint32_t>(Libgcc_dptoli(get(a0))));
                });
                move(s0, v0);
                move(a0, s0);
                call(0x9c8u, kAddr_Libgcc_floatsidf, Libgcc_FloatsidfGuestEffects, true);
                move(a1, s1);
                move(a0, v0);
                call(0x9d8u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                move(a0, s4);
                move(a1, v0);
                call(0x9e8u, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
                move(a1, v0);
                setWord(v0, word(s0) + '0');
                ::ga2::store<uint8_t>(word(s5), static_cast<uint8_t>(word(v0)));
                loadFrame(v0, 0x20u);
                setWord(s5, word(s5) + 1u);
                delay(0xa00u);
                if (get(s3) == get(v0))
                    break;

                set(a0, ten);
                call(0xaa8u, kAddr_Libgcc_muldf3, Libgcc_Muldf3GuestEffects);
                set(a1, 0u);
                move(a0, v0);
                move(s4, v0);
                call(0xabcu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                setWord(s3, word(s3) + 1u);
                delay(0xac4u);
                if (!word(v0))
                {
                    finishDigits();
                    return;
                }
                checkpoint(0xaccu, 0x9a8u);
            }

            move(a0, a1);
            call(0xa0cu, kAddr_Libgcc_adddf3, Libgcc_Adddf3GuestEffects);
            move(a1, s1);
            move(s2, v0);
            move(a0, s2);
            call(0xa20u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            set(v1, '9');
            delay(0xa28u);
            if (signedReg(v0) > 0)
            {
                roundDigitUp();
                return;
            }

            move(a0, s2);
            move(a1, s1);
            call(0xa38u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
            loadFrame(a1, 0x44u);
            delay(0xa40u);
            if (word(v0))
            {
                finishDigits();
                return;
            }
            set(v0, word(s0) & 1u);
            set(v1, '9');
            if (word(v0))
                roundDigitUp();
            else
                finishDigits();
        }

        void seedBigintMargin()
        {
            loadFrame(a0, 0x34u);
            loadFrame(s1, 0x18u);
            set(s6, signedReg(v0) < 2);
            loadFrame(s2, 0x1cu);
            ::ga2::store<uint32_t>(frame + 0x48u, 0u);
            ::ga2::store<uint32_t>(frame + 0x4cu, 0u);
            delay(0xaf0u);
            if (!word(a0))
                return;

            loadFrame(v1, 0x20u);
            if (word(s6))
            {
                loadFrame(v0, 0x40u);
                setWord(s3, word(v1) + 0x433u);
                if (!word(v0))
                {
                    loadFrame(v1, 4u);
                    setWord(s3, 54u - word(v1));
                }
            }
            else
            {
                loadFrame(a0, 0x1cu);
                setWord(s0, word(v1) - 1u);
                const bool small = signedReg(a0) < signedReg(s0);
                set(v0, small);
                setWord(s2, word(a0) - word(s0));
                delay(0xb2cu);
                if (small)
                {
                    loadFrame(v0, 0x1cu);
                    set(s2, 0u);
                    loadFrame(v1, 0x3cu);
                    setWord(s0, word(s0) - word(v0));
                    setWord(v0, word(v0) + word(s0));
                    setWord(v1, word(v1) + word(s0));
                    saveFrame(0x1cu, v0);
                    saveFrame(0x3cu, v1);
                }
                loadFrame(s3, 0x20u);
                if (signedReg(s3) < 0)
                {
                    loadFrame(a0, 0x18u);
                    setWord(s1, word(a0) - word(s3));
                    set(s3, 0u);
                }
            }
            loadFrame(v0, 0x38u);
            setWord(v0, word(v0) + word(s3));
            saveFrame(0x38u, v0);
            makeOne(0xb7cu);
            loadFrame(v1, 0x18u);
            saveFrame(0x4cu, v0);
            setWord(v1, word(v1) + word(s3));
            saveFrame(0x18u, v1);
        }

        void makeOne(uint32_t site)
        {
            move(a0, s7);
            set(a1, 1u);
            call(site, kAddr_Libc_I2b_C05714, [&] { Libc_I2b_C05714(gptr<void>(word(a0)), 1); }, true);
        }

        void powerOfFive(uint32_t site)
        {
            move(a0, s7);
            call(site, kAddr_Libc_BigintPow5Mult_C05716, [&] {
                Libc_BigintPow5Mult_C05716(gptr<void>(word(a0)), gptr<void>(word(a1)), static_cast<int32_t>(word(a2)));
            }, true);
        }

        void shiftBigint(uint32_t site, uint32_t field)
        {
            loadFrame(a1, field);
            move(a0, s7);
            call(site, kAddr_Libc_BigintLshift_C05717, [&] {
                Libc_BigintLshift_C05717(gptr<void>(word(a0)), gptr<void>(word(a1)), static_cast<int32_t>(word(a2)));
            }, true);
            saveFrame(field, v0);
        }

        void multiplyAddBigint(uint32_t site, uint32_t field, uint32_t factor)
        {
            loadFrame(a1, field);
            move(a0, s7);
            set(a2, factor);
            set(a3, 0u);
            call(site, kAddr_Libc_Multadd_C05709, [&] {
                Libc_Multadd_C05709(gptr<void>(word(a0)), gptr<void>(word(a1)), static_cast<int32_t>(word(a2)), 0);
            }, true);
            saveFrame(field, v0);
        }

        void scaleBigintNumerator()
        {
            loadFrame(v1, 0x1cu);
            delay(0xb94u);
            if (signedReg(s1) > 0)
            {
                loadFrame(a0, 0x38u);
                move(s3, a0);
                delay(0xba0u);
                if (signedReg(a0) > 0)
                {
                    set(v0, signedReg(s1) < signedReg(s3));
                    if (word(v0))
                        move(s3, s1);
                    loadFrame(v0, 0x18u);
                    setWord(a0, word(a0) - word(s3));
                    setWord(s1, word(s1) - word(s3));
                    setWord(v0, word(v0) - word(s3));
                    saveFrame(0x38u, a0);
                    saveFrame(0x18u, v0);
                }
            }

            if (signedReg(v1) <= 0)
                return;
            loadFrame(a0, 0x34u);
            loadFrame(a1, 0x44u);
            delay(0xbd8u);
            if (!word(a0))
            {
                loadFrame(a2, 0x1cu);
                powerOfFive(0xc4cu);
                saveFrame(0x44u, v0);
                return;
            }

            loadFrame(v0, 0x1cu);
            delay(0xbe0u);
            if (signedReg(s2) > 0)
            {
                loadFrame(a1, 0x4cu);
                move(a2, s2);
                powerOfFive(0xbf0u);
                move(a0, s7);
                loadFrame(a2, 0x44u);
                move(a1, v0);
                saveFrame(0x4cu, v0);
                call(0xc04u, kAddr_Libc_BigintMultiply_C05715, [&] {
                    Libc_BigintMultiply_C05715(gptr<void>(word(a0)), gptr<const void>(word(a1)),
                                               gptr<const void>(word(a2)));
                }, true);
                loadFrame(a1, 0x44u);
                move(s0, v0);
                freeNode(0xc14u);
                saveFrame(0x44u, s0);
                loadFrame(v0, 0x1cu);
            }
            setWord(s0, word(v0) - word(s2));
            if (word(s0))
            {
                loadFrame(a1, 0x44u);
                move(a2, s0);
                powerOfFive(0xc38u);
                saveFrame(0x44u, v0);
            }
        }

        void normalizeBigintRatio()
        {
            makeOne(0xc5cu);
            loadFrame(v1, 0x3cu);
            saveFrame(0x50u, v0);
            delay(0xc68u);
            if (signedReg(v1) > 0)
            {
                move(a1, v0);
                move(a2, v1);
                powerOfFive(0xc78u);
                saveFrame(0x50u, v0);
            }

            set(s0, 0u);
            delay(0xc84u);
            if (word(s6) && !(get(s4) & fractionMask) && (get(s4) & 0x7ff0000000000000ull))
            {
                set(s0, 1u);
                loadFrame(a0, 0x18u);
                loadFrame(v0, 0x38u);
                setWord(a0, word(a0) + 1u);
                setWord(v0, word(v0) + 1u);
                saveFrame(0x18u, a0);
                saveFrame(0x38u, v0);
            }
            loadFrame(v1, 0x3cu);
            loadFrame(a0, 0x50u);
            delay(0xcd0u);
            if (word(v1))
            {
                setWord(v0, ::ga2::load<uint32_t>(word(a0) + 0x10u) * 4u + word(a0));
                setWord(a0, ::ga2::load<uint32_t>(word(v0) + 0x10u));
                call(0xce4u, kAddr_Libc_hi0bits, [&] { Libc_Hi0bitsGuestEffects(word(a0)); }, true);
                loadFrame(v1, 0x38u);
                setWord(v0, word(v1) - word(v0));
                delay(0xcf0u);
            }
            else
            {
                loadFrame(a0, 0x38u);
                setWord(v0, word(a0) + 1u);
            }

            set(s3, word(v0) & 31u);
            if (word(s3))
                setWord(s3, 32u - word(s3));
            set(v0, word(s3) < 4u);
            if (word(s3) != 4u)
            {
                const bool addWord = word(s3) < 4u;
                setWord(s3, word(s3) + (addWord ? 28u : (0u - 4u)));
                loadFrame(a0, 0x38u);
                loadFrame(v1, 0x18u);
                setWord(s1, word(s1) + word(s3));
                setWord(a0, word(a0) + word(s3));
                setWord(v1, word(v1) + word(s3));
                saveFrame(0x38u, a0);
                saveFrame(0x18u, v1);
            }
            else
                loadFrame(v1, 0x18u);

            if (signedReg(v1) > 0)
            {
                move(a2, v1);
                shiftBigint(0xd7cu, 0x44u);
            }
            loadFrame(a0, 0x38u);
            if (signedReg(a0) > 0)
            {
                move(a2, a0);
                shiftBigint(0xd9cu, 0x50u);
            }
        }

        void finishBigintSetup()
        {
            loadFrame(v0, 0x30u);
            const bool checkEstimate = word(v0) != 0;
            loadFrame(a0, 0x44u);
            delay(0xdacu);
            if (checkEstimate)
            {
                loadFrame(a1, 0x50u);
                call(0xdb4u, kAddr_Libc_mcmp, Libc_McmpGuestEffects, true);
                if (signedReg(v0) < 0)
                {
                    multiplyAddBigint(0xdd0u, 0x44u, 10u);
                    setWord(fp, word(fp) - 1u);
                    loadFrame(v1, 0x34u);
                    delay(0xde0u);
                    if (word(v1))
                        multiplyAddBigint(0xdf4u, 0x4cu, 10u);
                    loadFrame(a0, 0x28u);
                    saveFrame(0x20u, a0);
                }
                else
                    delay(0xdbcu);
            }

            loadFrame(v0, 0x20u);
            loadFrame(a0, 0x34u);
            delay(0xe0cu);
            if (signedReg(v0) <= 0)
            {
                loadFrame(v1, 8u);
                set(v0, signedReg(v1) < 3);
                if (!word(v0))
                {
                    loadFrame(a0, 0x20u);
                    const bool negative = signedReg(a0) < 0;
                    loadFrame(a1, 0x50u);
                    delay(0xe28u);
                    if (!negative)
                    {
                        multiplyAddBigint(0xe38u, 0x50u, 5u);
                        loadFrame(a0, 0x44u);
                        move(a1, v0);
                        call(0xe48u, kAddr_Libc_mcmp, Libc_McmpGuestEffects, true);
                        if (signedReg(v0) > 0)
                        {
                            loadFrame(v1, 0x54u);
                            oneFixedDigit();
                            return;
                        }
                    }
                    noFixedDigits();
                    return;
                }
            }
            ctx->pc = entry + 0xe80u;
        }

        void slowPath()
        {
            const bool nonnegative = signedReg(v1) >= 0;
            set(v0, signedReg(fp) < 15);
            delay(0x92cu);
            if (nonnegative && word(v0))
            {
                integerDigits();
                return;
            }

            loadFrame(v0, 8u);
            seedBigintMargin();
            scaleBigintNumerator();
            normalizeBigintRatio();
            finishBigintSetup();
        }

        void carryBigintDigits()
        {
            setWord(s5, word(s5) - 1u);
            set(v1, '9');
            for (;;)
            {
                const uint8_t last = ::ga2::load<uint8_t>(word(s5));
                setWord(v0, static_cast<int8_t>(last));
                set(a0, last);
                delay(0x117cu);
                if (get(v0) != get(v1))
                {
                    setWord(v0, word(a0) + 1u);
                    ::ga2::store<uint8_t>(word(s5), static_cast<uint8_t>(word(v0)));
                    setWord(s5, word(s5) + 1u);
                    finishWithMargins();
                    return;
                }

                checkpoint(0x117cu, 0x1160u);
                loadFrame(v0, 0x54u);
                if (get(s5) == get(v0))
                {
                    loadFrame(v1, 0x54u);
                    oneFixedDigit();
                    return;
                }
                setWord(s5, word(s5) - 1u);
            }
        }

        void finishBigintRound()
        {
            set(a2, 1u);
            shiftBigint(0x1118u, 0x44u);
            loadFrame(a1, 0x50u);
            move(a0, v0);
            call(0x1128u, kAddr_Libc_mcmp, Libc_McmpGuestEffects, true);
            move(s0, v0);
            const int64_t compare = signedReg(s0);
            if (compare > 0)
            {
                carryBigintDigits();
                return;
            }
            set(v1, '0');
            if (!compare)
            {
                set(v0, word(s4) & 1u);
                if (word(v0))
                {
                    carryBigintDigits();
                    return;
                }
            }

            setWord(s5, word(s5) - 1u);
            for (;;)
            {
                setWord(v0, static_cast<int8_t>(::ga2::load<uint8_t>(word(s5))));
                if (get(v0) != get(v1))
                    break;
                setWord(s5, word(s5) - 1u);
                checkpoint(0x11c0u, 0x11acu);
            }
            setWord(s5, word(s5) + 1u);
            finishWithMargins();
        }

        void extractBigintDigit(uint32_t site)
        {
            loadFrame(a0, 0x44u);
            loadFrame(a1, 0x50u);
            call(site, kAddr_Libc_quorem, [&] {
                setWord(v0, Libc_quorem(gptr<void>(word(a0)), gptr<const void>(word(a1))));
            }, true);
            setWord(s4, word(v0) + '0');
        }

        void fixedBigintDigits()
        {
            for (;;)
            {
                extractBigintDigit(0x10f0u);
                loadFrame(a0, 0x20u);
                ::ga2::store<uint8_t>(word(s5), static_cast<uint8_t>(word(s4)));
                set(v1, signedReg(s3) < signedReg(a0));
                setWord(s5, word(s5) + 1u);
                delay(0x1108u);
                if (!word(v1))
                    break;
                checkpoint(0x1108u, 0x10d0u);
                multiplyAddBigint(0x10dcu, 0x44u, 10u);
                setWord(s3, word(s3) + 1u);
            }
            finishBigintRound();
        }

        void prepareBigintMargins()
        {
            loadFrame(v0, 0x4cu);
            if (signedReg(s1) > 0)
            {
                move(a2, s1);
                shiftBigint(0xe98u, 0x4cu);
                loadFrame(v0, 0x4cu);
            }
            saveFrame(0x48u, v0);
            delay(0xea8u);
            if (word(s0))
            {
                setWord(a1, ::ga2::load<uint32_t>(word(v0) + 4u));
                move(a0, s7);
                call(0xeb4u, kAddr_Libc_Balloc_C05707, [&] {
                    Libc_Balloc_C05707(gptr<void>(word(a0)), static_cast<int32_t>(word(a1)));
                }, true);
                loadFrame(v1, 0x48u);
                setWord(a0, word(v0) + 0xcu);
                saveFrame(0x4cu, v0);
                setWord(a1, word(v1) + 0xcu);
                setWord(a2, ::ga2::load<uint32_t>(word(v1) + 0x10u) * 4u + 8u);
                call(0xed4u, kAddr_Libc_memcpy, [&] {
                    Libc_memcpy(gptr<void>(word(a0)), gptr<const void>(word(a1)), word(a2));
                }, true);
                set(a2, 1u);
                shiftBigint(0xee4u, 0x4cu);
            }
            setWord(v0, word(s4));
            set(s3, 1u);
            set(s6, word(v0) & 1u);
            delay(0xefcu);
        }

        void measureBigintMargins()
        {
            // Compare the remainder with the lower margin and with divisor minus upper margin.
            extractBigintDigit(0xf84u);
            loadFrame(a0, 0x44u);
            loadFrame(a1, 0x48u);
            call(0xf94u, kAddr_Libc_mcmp, Libc_McmpGuestEffects, true);
            move(a0, s7);
            loadFrame(a1, 0x50u);
            move(s0, v0);
            loadFrame(a2, 0x4cu);
            call(0xfa8u, kAddr_Libc_BigintDifference_C05719, [&] {
                Libc_BigintDifference_C05719(gptr<void>(word(a0)), gptr<const void>(word(a1)), gptr<const void>(word(a2)));
            }, true);
            move(s2, v0);
            setWord(v0, ::ga2::load<uint32_t>(word(s2) + 0xcu));
            set(s1, 1u);
            delay(0xfb8u);
            if (!word(v0))
            {
                loadFrame(a0, 0x44u);
                move(a1, s2);
                call(0xfc4u, kAddr_Libc_mcmp, Libc_McmpGuestEffects, true);
                move(s1, v0);
            }
            move(a1, s2);
            freeNode(0xfd4u);
            loadFrame(v1, 8u);
            delay(0xfdcu);
        }

        void emitLastBigintDigit(unsigned reg)
        {
            ::ga2::store<uint8_t>(word(s5), static_cast<uint8_t>(word(reg)));
            setWord(s5, word(s5) + 1u);
            finishWithMargins();
        }

        void carryLastBigintNine()
        {
            set(a0, '9');
            ::ga2::store<uint8_t>(word(s5), '9');
            setWord(s5, word(s5) + 1u);
            carryBigintDigits();
        }

        void roundWithinLowerMargin()
        {
            if (signedReg(s1) <= 0)
            {
                emitLastBigintDigit(s4);
                return;
            }

            set(a2, 1u);
            shiftBigint(0x1038u, 0x44u);
            loadFrame(a1, 0x50u);
            move(a0, v0);
            call(0x1048u, kAddr_Libc_mcmp, Libc_McmpGuestEffects, true);
            move(s1, v0);
            if (signedReg(s1) <= 0)
            {
                if (word(s1))
                {
                    emitLastBigintDigit(s4);
                    return;
                }
                set(v0, word(s4) & 1u);
                if (!word(v0))
                {
                    emitLastBigintDigit(s4);
                    return;
                }
            }
            setWord(s4, word(s4) + 1u);
            set(v0, '9' + 1u);
            if (word(s4) == word(v0))
                carryLastBigintNine();
            else
                emitLastBigintDigit(s4);
        }

        void advanceBigintMargins()
        {
            multiplyAddBigint(0xf14u, 0x44u, 10u);
            loadFrame(a0, 0x48u);
            loadFrame(v0, 0x4cu);
            const bool distinct = get(a0) != get(v0);
            loadFrame(a1, 0x48u);
            delay(0xf28u);
            if (distinct)
            {
                multiplyAddBigint(0xf58u, 0x48u, 10u);
                loadFrame(a1, 0x4cu);
                move(a0, s7);
                set(a2, 10u);
                set(a3, 0u);
                call(0xf70u, kAddr_Libc_Multadd_C05709, [&] {
                    Libc_Multadd_C05709(gptr<void>(word(a0)), gptr<void>(word(a1)), 10, 0);
                }, true);
                saveFrame(0x4cu, v0);
            }
            else
            {
                multiplyAddBigint(0xf3cu, 0x4cu, 10u);
                saveFrame(0x48u, v0);
                delay(0xf48u);
            }
            setWord(s3, word(s3) + 1u);
        }

        void shortestBigintDigits()
        {
            prepareBigintMargins();
            for (;;)
            {
                measureBigintMargins();
                const bool closeEven = !word(v1) && !word(s6);
                if (!word(s1) && closeEven)
                {
                    set(a0, '9');
                    set(v0, signedReg(s1) < signedReg(s0));
                    delay(0xff4u);
                    if (word(s4) == '9')
                        carryLastBigintNine();
                    else
                    {
                        setWord(s4, word(s4) + word(v0));
                        emitLastBigintDigit(s4);
                    }
                    return;
                }

                if (signedReg(s0) >= 0)
                    loadFrame(v0, 8u);
                if (signedReg(s0) < 0 || (!word(s0) && closeEven))
                {
                    roundWithinLowerMargin();
                    return;
                }
                if (signedReg(s1) > 0)
                {
                    set(v1, '9');
                    setWord(v0, word(s4) + 1u);
                    delay(0x1094u);
                    if (word(s4) == '9')
                        carryLastBigintNine();
                    else
                        emitLastBigintDigit(v0);
                    return;
                }

                ::ga2::store<uint8_t>(word(s5), static_cast<uint8_t>(word(s4)));
                loadFrame(v0, 0x20u);
                setWord(s5, word(s5) + 1u);
                delay(0x10bcu);
                if (get(s3) == get(v0))
                {
                    finishBigintRound();
                    return;
                }
                checkpoint(0x10bcu, 0xf08u);
                advanceBigintMargins();
            }
        }

        void bigintDigits()
        {
            set(s3, 1u);
            delay(0xe80u);
            if (word(a0))
                shortestBigintDigits();
            else
                fixedBigintDigits();
        }

    };
}

void Libc_DtoaEntryGuestEffects()
{
    Format format;
    format.begin();
    if (format.classify())
    {
        format.normalize();
        format.estimate();
        format.preparePowers();
    }
}

void Libc_DtoaAllocateGuestEffects()
{
    Libc_DtoaEntryGuestEffects();
    Format format;
    if (format.ctx->pc == entry + 0x3c0u)
    {
        format.frame = format.word(sp);
        format.chooseDigitLimit();
        format.allocateResult();
    }
}

void Libc_DtoaQuickGuestEffects()
{
    Libc_DtoaAllocateGuestEffects();
    Format format;
    if (format.ctx->pc == entry + 0x4d8u)
    {
        format.frame = format.word(sp);
        format.quickPath();
    }
}

void Libc_DtoaSlowGuestEffects()
{
    Libc_DtoaQuickGuestEffects();
    Format format;
    if (format.ctx->pc == entry + 0x92cu)
    {
        format.frame = format.word(sp);
        format.slowPath();
    }
}

// orig zettai 0x26c7d0, mugen-1 0x2883d8, mugen-2 0x26e280, eigou-1 0x295158, eigou-2 0x289448; cluster C05697
gptr<char> Libc_dtoa_r(gptr<void>, uint64_t, int32_t, int32_t, gptr<int32_t>, gptr<int32_t>, gptr<uint32_t>)
{
    Libc_DtoaSlowGuestEffects();
    Format format;
    if (format.ctx->pc == entry + 0xe80u)
    {
        format.frame = format.word(sp);
        format.bigintDigits();
    }
    return gptr<char>(format.word(v0));
}

// orig zettai 0x26bfb0, mugen-1 0x287bb8, mugen-2 0x26da60, eigou-1 0x294938, eigou-2 0x288c28; cluster C05687
// Convert the binary64 argument to the digit span consumed by vfprintf.
gptr<char> Libc_PrintfConvertFloat_C05687(gptr<void>, uint64_t, int32_t, uint32_t, gptr<char>,
                                       gptr<int32_t>, int32_t, gptr<int32_t>)
{
    Format format;
    format.callBase = kAddr_Libc_PrintfConvertFloat_C05687;
    format.frame = format.word(sp) - 0x60u;
    auto *&ctx = format.ctx;
    const uint32_t frame = format.frame;
    format.setWord(sp, frame);
    for (unsigned reg = s0; reg <= s7; ++reg)
        ::ga2::store<uint64_t>(frame + 0x10u + (reg - s0) * 8u, format.get(reg));
    ::ga2::store<uint64_t>(frame + 0x50u, format.get(fp));
    ::ga2::store<uint64_t>(frame + 0x58u, format.get(ra));

    format.move(s0, t0);
    format.move(s1, t2);
    format.move(s2, a1);
    format.move(s3, a2);
    format.set(s4, 3u);
    format.move(s5, t1);
    format.move(s6, a0);
    format.move(s7, a3);
    format.move(fp, t3);
    const uint64_t specifier = format.get(s1);
    if (specifier != 'f')
    {
        format.set(s4, 2u);
        if (specifier == 'e' || specifier == 'E')
            format.setWord(s3, format.word(s3) + 1u);
    }

    format.setWord(v0, static_cast<uint32_t>(format.get(s2) >> 32u));
    if (format.signedReg(v0) < 0)
    {
        format.move(a1, s2);
        format.set(a0, 0u);
        format.call(0x8cu, kAddr_Libgcc_subdf3, Libgcc_Subdf3GuestEffects);
        format.move(s2, v0);
        format.set(v0, '-');
        ::ga2::store<uint8_t>(format.word(s0), '-');
    }
    else
    {
        format.delay(0x7cu);
        ::ga2::store<uint8_t>(format.word(s0), 0u);
    }

    format.move(a0, s6);
    format.move(a1, s2);
    format.move(a2, s4);
    format.move(a3, s3);
    format.move(t0, s5);
    format.move(t1, sp);
    format.setWord(t2, frame + 4u);
    format.call(0xb8u, kAddr_Libc_dtoa_r, [&] {
        Libc_dtoa_r(gptr<void>(format.word(a0)), format.get(a1),
                    static_cast<int32_t>(format.word(a2)), static_cast<int32_t>(format.word(a3)),
                    gptr<int32_t>(format.word(t0)), gptr<int32_t>(format.word(t1)), gptr<uint32_t>(format.word(t2)));
    }, true);
    format.move(s4, v0);

    const bool general = specifier == 'g' || specifier == 'G';
    if (!general || (format.word(s7) & 1u))
    {
        format.setWord(s0, format.word(s4) + format.word(s3));
        if (specifier == 'f')
        {
            format.setWord(v1, static_cast<int8_t>(::ga2::load<uint8_t>(format.word(s4))));
            format.set(v0, '0');
            if (format.word(v1) == '0')
            {
                format.move(a0, s2);
                format.set(a1, 0u);
                format.call(0x104u, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
                const bool magnitudeIsZero = !format.word(v0);
                format.set(v0, 1u);
                if (!magnitudeIsZero)
                {
                    format.setWord(v0, 1u - format.word(s3));
                    ::ga2::store<uint32_t>(format.word(s5), format.word(v0));
                }
            }
            format.setWord(v0, ::ga2::load<uint32_t>(format.word(s5)));
            format.setWord(s0, format.word(s0) + format.word(v0));
        }

        format.move(a0, s2);
        format.set(a1, 0u);
        format.call(0x12cu, kAddr_Libgcc_cmpdf2, Libgcc_Cmpdf2GuestEffects);
        format.loadFrame(v1, 4u);
        if (!format.word(v0))
            format.move(v1, s0);
        format.set(v0, format.get(v1) < format.get(s0));
        format.saveFrame(4u, v1);
        format.move(a0, v1);
        format.delay(0x148u);
        if (format.word(v0))
        {
            format.set(a1, '0');
            for (;;)
            {
                format.setWord(v1, format.word(a0) + 1u);
                ::ga2::store<uint8_t>(format.word(a0), '0');
                format.set(v0, format.get(v1) < format.get(s0));
                format.saveFrame(4u, v1);
                format.move(a0, v1);
                format.delay(0x16cu);
                if (!format.word(v0))
                    break;
                format.checkpoint(0x16cu, 0x158u);
            }
        }
    }
    else
        format.loadFrame(v1, 4u);

    format.setWord(v1, format.word(v1) - format.word(s4));
    format.move(v0, s4);
    ::ga2::store<uint32_t>(format.word(fp), format.word(v1));
    for (unsigned reg = s0; reg <= s7; ++reg)
        format.set(reg, ::ga2::load<uint64_t>(frame + 0x10u + (reg - s0) * 8u));
    format.set(fp, ::ga2::load<uint64_t>(frame + 0x50u));
    format.set(ra, ::ga2::load<uint64_t>(frame + 0x58u));
    format.setWord(sp, frame + 0x60u);
    format.delay(0x1b8u);
    ctx->pc = format.word(ra);
    ctx->in_delay_slot = false;
    return gptr<char>(format.word(v0));
}


GA2_END_DISC_NS

// t241: __frame_state_for (C05569), eh_context_initialize (C05522), eh_context_specific (C05524) and signal (C05658).
// Frame descriptions, heap and tables are built by hand as the listings read them.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ga2/data_addr_wave_t113.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t241.h"
#include "ga2/data_addr_wave_t54.h"
#include "ga2/data_addr_wave_t60.h"
#include "w_d1_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w241e
    {
        using namespace ::ga2test;
        using ::ga2::gptr;

        constexpr uint32_t kTop = 0x00a40000u, kCie = 0x00a32000u, kFde = 0x00a32100u, kObject = 0x00a33000u,
                           kTable = 0x00a33100u, kOut = 0x00a34000u, kReent = 0x00a36000u, kHandlers = 0x00a36800u;

        inline void put32(uint32_t at, uint32_t v) { std::memcpy(mem(at), &v, 4); }
        inline uint32_t get32(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        inline uint64_t get64(uint32_t at)
        {
            uint64_t v;
            std::memcpy(&v, mem(at), 8);
            return v;
        }
        inline void bytes(uint32_t at, const std::vector<uint8_t> &b) { std::memcpy(mem(at), b.data(), b.size()); }
        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        // ------------------------------------------------------------------------------------------- C05569
        struct Frames
        {
            d1::Rig rig;
            uint32_t begin = 0x1000u;

            // augmentation "" / "eh" / "z" / "q"; instructions of the description
            void build(const char *augmentation, const std::vector<uint8_t> &instructions, uint32_t first)
            {
                begin = first;
                std::memset(mem(kCie), 0, 0x200u);
                std::vector<uint8_t> cie(9u, 0u);
                cie[8] = 1u;
                for (const char *p = augmentation; *p; ++p)
                    cie.push_back(static_cast<uint8_t>(*p));
                cie.push_back(0u);
                if (std::strcmp(augmentation, "eh") == 0)
                    for (const uint8_t b : {0x78u, 0x56u, 0x34u, 0x12u})
                        cie.push_back(b);
                cie.push_back(1u);    // code alignment
                cie.push_back(0x7cu); // data alignment -4
                cie.push_back(31u);   // return column
                if (augmentation[0] == 'z')
                    cie.push_back(0u);
                // def_cfa r29 + 16, offset r31 at 1
                for (const uint8_t b : {0x0cu, 29u, 16u, 0x9fu, 1u})
                    cie.push_back(b);
                while (cie.size() % 4u != 0u)
                    cie.push_back(0u);
                bytes(kCie, cie);
                put32(kCie, static_cast<uint32_t>(cie.size()) - 4u);
                put32(kFde, 12u + static_cast<uint32_t>(instructions.size()));
                put32(kFde + 4u, kFde + 4u - kCie);
                put32(kFde + 8u, first);
                put32(kFde + 12u, 0x100u);
                bytes(kFde + 16u, instructions);
            }

            uint32_t run(uint64_t pc)
            {
                rig.f.enter(kAddr___frame_state_for);
                rig.f.ctx->in_delay_slot = false;
                readOnly();
                d1::seedNewlibHeap(kTop, 0x4000u);
                rig.armLock();
                const int sema = rig.f.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                put32(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
                put32(kData_Ptr_FrameObjects_t215, kObject);
                const uint32_t object[]{begin, begin + 0x100u, 0x00999000u, kTable, 1u, 0u};
                std::memcpy(mem(kObject), object, sizeof object);
                put32(kTable, kFde);
                std::memcpy(mem(kData_Str_CieAugEmpty), "", 1u);
                std::memcpy(mem(kData_Str_CieAugEh), "eh", 3u);
                std::memset(mem(kOut), 0x5a, 0x500u);
                std::memset(mem(t40::GEnv::kStack - 0x1000u), 0x77, 0x1000u);
                rig.f.set(4u, pc);
                rig.f.set(5u, kOut);
                ::ga2::abi::callin<&__frame_state_for, 0u>(::ga2::g_arena, rig.f.ctx, &rig.f.runtime);
                GA2T_CHECK(rig.f.ctx->pc == t40::GEnv::kReturn);
                GA2T_CHECK(rig.f.reg(29u) == t40::GEnv::kStack);
                GA2T_CHECK(get64(t40::GEnv::kStack - 0x10u) == t40::GEnv::kReturn);
                return static_cast<uint32_t>(rig.f.reg(2u));
            }
        };

        // the state the CIE leaves plus the offset rules of registers 16.. (count of them)
        void checkState(uint32_t count, uint32_t eh)
        {
            GA2T_CHECK(get32(kOut + 4u) == eh);
            GA2T_CHECK(get32(kOut + 8u) == 16u);
            GA2T_CHECK(*mem(kOut + 0x3f8u) == 29u && *mem(kOut + 0x3f9u) == 0u);
            GA2T_CHECK(*mem(kOut + 0x3fau) == 31u);
            GA2T_CHECK(get64(kOut + 0x20u + 8u * 31u) == ~3ull);
            GA2T_CHECK(*mem(kOut + 0x3fcu + 31u) == 1u);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t reg = 16u + i;
                const uint64_t value = static_cast<uint64_t>(-static_cast<int64_t>(4u * (i + 2u)));
                GA2T_CHECK(*mem(kOut + 0x3fcu + reg) == (i < count ? 1u : 0u));
                GA2T_CHECK(get64(kOut + 0x20u + 8u * reg) == (i < count ? value : 0u));
            }
            // 0x478 bytes are copied
            GA2T_CHECK(get64(kOut + 0x470u) == 0u);
            GA2T_CHECK(get64(kOut + 0x478u) == 0x5a5a5a5a5a5a5a5aull);
        }

        void frameStateCases()
        {
            // advance 4, save r16; advance 4, save r17; advance 4, save r18
            const std::vector<uint8_t> program{0x44u, 0x90u, 2u, 0x44u, 0x91u, 3u, 0x44u, 0x92u, 4u, 0u, 0u, 0u};
            Frames f;
            for (const char *augmentation : {"", "eh", "z"})
            {
                std::vector<uint8_t> instructions = program;
                if (augmentation[0] == 'z') // the description's augmentation data: two bytes to skip
                    instructions.insert(instructions.begin(), {2u, 0x91u, 0x92u});
                f.build(augmentation, instructions, 0x1000u);
                const uint32_t eh = augmentation[0] == 'e' ? 0x12345678u : 0u;
                struct Case
                {
                    uint32_t pc, count;
                };
                for (const Case &k : {Case{0x1000u, 0u}, Case{0x1003u, 0u}, Case{0x1004u, 1u}, Case{0x1008u, 2u},
                                      Case{0x100bu, 2u}, Case{0x100cu, 3u}, Case{0x10ffu, 3u}})
                {
                    GA2T_CHECK(f.run(k.pc) == kOut);
                    checkState(k.count, eh);
                }
            }
            // a description without instructions
            f.build("", {}, 0x1000u);
            GA2T_CHECK(f.run(0x1010u) == kOut);
            checkState(0u, 0u);
            // the location is compared sign-extended against the whole pc
            f.build("", program, 0x80000000u);
            GA2T_CHECK(f.run(0xffffffff80000004ull) == kOut);
            checkState(1u, 0u);
            // no description; a CIE with an unknown augmentation: 0 and nothing written
            f.build("", program, 0x1000u);
            GA2T_CHECK(f.run(0x2000u) == 0u && get32(kOut) == 0x5a5a5a5au);
            f.build("q", program, 0x1000u);
            GA2T_CHECK(f.run(0x1004u) == 0u && get32(kOut) == 0x5a5a5a5au);
        }

        // ------------------------------------------------------------------------------------------- C05522
        constexpr uint32_t kStub = 0x002bfb00u;
        inline int g_calls = 0;
        void stubContext(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_calls;
            ::ga2::abi::setScalarReg(ctx->r[2], 0x1122334455667788ull);
            ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        }

        void initializeCases()
        {
            for (const bool own : {true, false})
                for (const uint32_t ready : {0u, 1u})
                {
                    d1::Rig rig;
                    rig.f.enter(kAddr_eh_context_initialize);
                    rig.f.ctx->in_delay_slot = false;
                    const uint32_t slot = kData_Ptr_2d1cfc_t113;
                    put32(slot, own ? kAddr_eh_context_initialize : kStub);
                    put32(kData_Val_RegSizeReady, ready);
                    std::memset(mem(kData_Tbl_RegSize), 0, 0x80u);
                    rig.f.runtime.registerFunction(kStub, &stubContext);
                    rig.f.runtime.registerFunction(kAddr_Libgcc_EhContextStatic, &stubContext);
                    g_calls = 0;
                    ::ga2::abi::callin<&eh_context_initialize, 0u>(::ga2::g_arena, rig.f.ctx, &rig.f.runtime);
                    GA2T_CHECK(rig.f.ctx->pc == t40::GEnv::kReturn && rig.f.reg(29u) == t40::GEnv::kStack);
                    GA2T_CHECK(rig.f.reg(2u) == 0x1122334455667788ull && g_calls == 1);
                    GA2T_CHECK(get32(slot) == (own ? kAddr_Libgcc_EhContextStatic : kStub));
                    GA2T_CHECK(get32(kData_Val_RegSizeReady) == 1u);
                    bool filled = false;
                    for (uint32_t i = 0; i < 0x80u; ++i)
                        filled = filled || *mem(kData_Tbl_RegSize + i) != 0u;
                    GA2T_CHECK(filled == (ready == 0u));
                    GA2T_CHECK(get64(t40::GEnv::kStack - 8u) == t40::GEnv::kReturn);
                }
        }

        // ------------------------------------------------------------------------------------------- C05524
        void specificCases()
        {
            const uint32_t table = kData_Tbl_EhContextByThread_t241;
            d1::Rig rig;
            const auto prepare = [&](uint32_t top) {
                rig.f.enter(kAddr_eh_context_specific);
                rig.f.ctx->in_delay_slot = false;
                d1::seedNewlibHeap(top, 0x4000u);
                rig.armLock();
                return static_cast<uint32_t>(rig.f.runtime.eeScheduler().currentThreadId());
            };
            const auto call = [&] {
                ::ga2::abi::callin<&eh_context_specific, 0u>(::ga2::g_arena, rig.f.ctx, &rig.f.runtime);
                GA2T_CHECK(rig.f.ctx->pc == t40::GEnv::kReturn && rig.f.reg(29u) == t40::GEnv::kStack);
                GA2T_CHECK(get64(t40::GEnv::kStack - 0x10u) == t40::GEnv::kReturn);
                return static_cast<uint32_t>(rig.f.reg(2u));
            };

            // the thread has one
            std::memset(mem(table), 0, 0x40u);
            uint32_t thread = prepare(kTop);
            GA2T_CHECK(thread < 16u);
            put32(table + 4u * thread, 0x00123450u);
            GA2T_CHECK(call() == 0x00123450u);
            GA2T_CHECK(get32(kTop + 4u) == 0x4001u); // nothing was allocated

            // none yet: allocated and stored
            std::memset(mem(table), 0, 0x40u);
            thread = prepare(kTop);
            const uint32_t block = call();
            GA2T_CHECK(block == kTop + 8u);
            GA2T_CHECK(get32(table + 4u * thread) == block && get32(block + 4u) == block + 0xe0u);

            // an entry that is there after the allocation is freed first: the heap is placed so that the new block's
            // word +4 is the thread's entry. Compared with the written-out calls.
            const uint32_t top = table + 4u * thread - 0xcu;
            std::vector<uint8_t> images[2];
            for (const bool model : {false, true})
            {
                readOnly();
                std::memset(mem(0x800000u), 0, 0x50000u);
                std::memset(mem(table - 0x100u), 0, 0x400u);
                std::memset(mem(0u), 0, 0x100u);
                thread = prepare(top);
                if (!model)
                    GA2T_CHECK(call() == top + 8u);
                else
                {
                    rig.f.enter(0u);
                    rig.f.ctx->in_delay_slot = false;
                    rig.armLock();
                    const uint32_t context = Libc_NewEhContext_C05517().addr;
                    GA2T_CHECK(context == top + 8u && get32(table + 4u * thread) == context + 0xe0u);
                    rig.f.set(4u, context + 0xe0u);
                    Libc_Free(gptr<void>(context + 0xe0u));
                    put32(table + 4u * thread, context);
                }
                images[model ? 1 : 0].assign(mem(0u), mem(0u) + 0x00100000u);
                images[model ? 1 : 0].insert(images[model ? 1 : 0].end(), mem(top - 0x100u), mem(top + 0x1000u));
                GA2T_CHECK(get32(table + 4u * thread) == top + 8u);
            }
            // both leave the same heap and table
            GA2T_CHECK(images[0] == images[1]);
        }

        // ------------------------------------------------------------------------------------------- C05658
        void signalCases()
        {
            for (const uint64_t number : {uint64_t{2}, uint64_t{31}, uint64_t{32}, uint64_t{0x100000002ull}})
            {
                d1::Rig rig;
                rig.f.enter(kAddr_Libc_signal_C05658);
                rig.f.ctx->in_delay_slot = false;
                std::memset(mem(kReent), 0, 0x400u);
                std::memset(mem(kHandlers), 0, 0x100u);
                put32(kData_ReentVar, kReent);
                put32(kReent + 0x1d4u, kHandlers);
                put32(kHandlers + 4u * 2u, 0x00111110u);
                put32(kHandlers + 4u * 31u, 0x80000010u);
                rig.f.set(4u, number);
                rig.f.set(5u, 0x00222220u);
                ::ga2::abi::callin<&Libc_signal_C05658, 0u>(::ga2::g_arena, rig.f.ctx, &rig.f.runtime);
                GA2T_CHECK(rig.f.ctx->pc == t40::GEnv::kReturn && rig.f.reg(29u) == t40::GEnv::kStack);
                GA2T_CHECK(rig.f.reg(31u) == t40::GEnv::kReturn);
                // The tail-called C05654 reuses this slot for its saved s2.
                GA2T_CHECK(get64(t40::GEnv::kStack - 0x10u) == rig.f.seeded[18u]);
                if (number < 32u)
                {
                    const uint32_t previous = number == 2u ? 0x00111110u : 0x80000010u;
                    GA2T_CHECK(static_cast<uint32_t>(rig.f.reg(2u)) == previous);
                    GA2T_CHECK(get32(kHandlers + 4u * static_cast<uint32_t>(number)) == 0x00222220u);
                    GA2T_CHECK(get32(kReent) == 0u);
                }
                else
                {
                    GA2T_CHECK(rig.f.reg(2u) == ~0ull);
                    GA2T_CHECK(get32(kReent) == 0x16u && get32(kHandlers + 4u * 2u) == 0x00111110u);
                }
            }
        }
    }

    int runW241Eh()
    {
        using namespace w241e;
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        frameStateCases();
        initializeCases();
        specificCases();
        signalCases();
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW241Eh);
}
GA2_END_DISC_NS

// t206: the refusals and assertions of the stereo stream start C04430. Expected values come from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t206.h"
#include "w_t185_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t185test;

    namespace
    {
        constexpr uint32_t kSelfP = 0x00a00000u, kInfoP = 0x00a20000u, kHeaderP = 0x00a21000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kPlay = 0x00219be0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kPlay = 0x00233410u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPlay = 0x0021b690u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPlay = 0x00240110u;
#else
        constexpr uint32_t kPlay = 0x00234480u;
#endif

        void refusalCases()
        {
            enum class Path
            {
                Kind,
                Channels,
                Small,
                NoStream,
                BadChannel,
                NoHeader
            };
            for (const Path path :
                 {Path::Kind, Path::Channels, Path::Small, Path::NoStream, Path::BadChannel, Path::NoHeader})
            {
                Env env;
                GA2T_CHECK(env.ok);
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                seedStdout();
                putText(kData_Str_MsAssertFmt_t206, "A %s %d %s %s|");
                putText(kData_Str_MsAssertFile_t206, "file");
                putText(kData_Str_MsFunction_t206, "play");
                putText(kData_Str_MsExprStream_t206, "stream");
                putText(kData_Str_MsExprSlot_t206, "slot");
                putText(kData_Str_MsExprChannel_t206, "channel");
                putText(kData_Str_MsExprHeader_t206, "header");
                putText(kData_Str_MsWarnFmt_t206, "W:%s|");
                putText(kData_Str_MsNotOpened_t206, "NO|");
                putText(kData_Str_MsNot2ch_t206, "2CH|");
                putText(kData_Str_MsSmall_t206, "SMALL %d|");
                std::memset(mem(kSelfP), 0, 0x40u);
                put32(kSelfP + 4u, path == Path::Small ? 0x1fffu : 0x2000u);
                put32(kSelfP + 0x14u, 0x1234u);
                std::memset(mem(kInfoP), 0, 0x100u);
                put32(kInfoP + 0x94u, kHeaderP);
                const bool wrongKind = path == Path::Kind || path == Path::NoStream || path == Path::BadChannel ||
                                       path == Path::NoHeader;
                put32(kInfoP + 0x9cu, wrongKind ? 1u : 2u);
                std::memset(mem(kHeaderP), 0, 0x20u);
                put32(kHeaderP + 4u, 0x4000u << 8);
                put32(kHeaderP + 8u, path == Path::Channels ? 1u : 2u);
                put32(kHeaderP + 0x10u, 0x800u);
                if (path == Path::NoStream)
                    put32(kSelfP, 0xffffffffu);
                if (path == Path::BadChannel)
                    put32(kSelfP + 0x18u, 0x80000000u);
                if (path == Path::NoHeader)
                    put32(kInfoP + 0x94u, 0u);
                env.prepare();
                const int32_t result = Game_PlayStereoStream_C04430(gptr<void>(kSelfP), gptr<void>(kInfoP), 1u, 2u, 3u, 0u);
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(kSelfP + 0x14u) == 0x1234u);
                std::string want;
                uint32_t broke = 0u;
                if (path == Path::NoStream)
                    want = "A file 2855 play stream|", broke = 0x78u;
                if (path == Path::BadChannel)
                    want = "A file 2857 play channel|", broke = 0xe8u;
                if (path == Path::NoHeader)
                    want = "A file 2858 play header|", broke = 0x120u;
                want += "W:play|";
                want += path == Path::Channels ? "2CH|" : path == Path::Small ? "SMALL 8192|" : "NO|";
                GA2T_CHECK(printed() == want);
                if (broke != 0u)
                    GA2T_CHECK(brokeAt(env, kPlay + broke));
                else
                    GA2T_CHECK(env.ctx.cop0_cause == 0u);
            }
        }
    }

    int runW206Stream()
    {
        const int before = counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        refusalCases();
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW206Stream);
}
GA2_END_DISC_NS
